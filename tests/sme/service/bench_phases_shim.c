/* SPDX-License-Identifier: GPL-2.0 */
/*
 * bench_phases_shim.c - MEM-09 测试链的 LD_PRELOAD 计时垫片（不进镜像）
 *
 * 配合 bench_phases.py 使用：把 aikd 进程里的 zlib 调用与落盘调用按墙钟
 * （CLOCK_MONOTONIC）计时，累计到一块由环境变量 AIK_PHASE_SHIM_OUT 指定的
 * mmap 文件里。脚本在请求前后读两次取差分，用来把「存盘 / 冷读」拆成
 * gzip、CRC、NPZ 写盘、快照写盘、目录 fsync、文件读取几段；垫片看不见的
 * 引擎内部代码（JSON DOM 构建与序列化、NPZ 内存拼装、线性查找等）由脚本
 * 用请求总耗时相减得到「余项」，要再细分得靠采样剖析。
 *
 * 只计时、不改行为：每个包装都原样转发参数、返回值与 errno。未设
 * AIK_PHASE_SHIM_OUT 时是纯透传。
 *
 * 包装的符号：deflate / inflate / crc32（libz 经 PLT 调用）、write、fsync、
 * fdatasync、rename、ftruncate、unlink、fread、open 族、fopen 族、close。
 * open 族只计次数不计时。glibc 内部走隐藏别名（如 stdio 落盘用的
 * __write）的调用不经这里，所以「write」只统计引擎自己直接 write() 的
 * 字节。
 *
 * 归类（按路径的 basename；AIK_PHASE_SHIM_SNAP 可改快照主干名）：
 *   npz   含 "engine.embeddings." 或 ".npz"
 *   wal   basename 以 "wal" 开头或含 ".wal"
 *   snap  含快照主干名（缺省 "engine.json"）
 *   dir   fd 是目录（rename 后的父目录 fsync）
 *   other 其余
 * 快照是 gzip 包装、NPZ 是 ZIP store，所以 inflate 一栏就是快照解压。
 *
 * 计数器文件布局（小端，全部 uint64）：
 *   头 5 个 u64：magic, version, n_ops, n_cls, name_len
 *   名称区：(n_ops + n_cls) * name_len 字节，\0 填充
 *   计数区：n_ops * n_cls 个单元，每单元 3 个 u64：calls, ns, bytes
 *
 * 单写者（aikd 单线程）、单读者（脚本），读写都用 relaxed 原子操作。
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

#define SHIM_MAGIC 0x4D485339304D454DULL	/* ASCII "MEM09SHM" 的小端读法 */
#define SHIM_VERSION 1
#define SHIM_NAME_LEN 16
#define FD_TABLE_LIMIT 65536

enum {
	OP_DEFLATE, OP_INFLATE, OP_CRC32, OP_WRITE, OP_FSYNC, OP_RENAME,
	OP_FTRUNCATE, OP_FREAD, OP_UNLINK, OP_OPEN, OP_MAX
};
enum { CLS_SNAP, CLS_NPZ, CLS_WAL, CLS_DIR, CLS_OTHER, CLS_MAX };

static const char op_names[OP_MAX][SHIM_NAME_LEN] = {
	"deflate", "inflate", "crc32", "write", "fsync", "rename",
	"ftruncate", "fread", "unlink", "open"
};
static const char cls_names[CLS_MAX][SHIM_NAME_LEN] = {
	"snap", "npz", "wal", "dir", "other"
};

struct shim_hdr {
	uint64_t magic, version, n_ops, n_cls, name_len;
};
struct shim_cell {
	_Atomic uint64_t calls, ns, bytes;
};

static struct shim_cell *cells;
static char snap_stem[96] = "engine.json";

/* fd -> 打开时的路径（fopen 的文件在 fopen 包装里登记） */
static char **fd_path;
static size_t n_fd;

#define RESOLVE(var, name)						\
	do {								\
		if (!(var))						\
			(var) = dlsym(RTLD_NEXT, (name));			\
	} while (0)

static int (*real_deflate)(z_streamp, int);
static int (*real_inflate)(z_streamp, int);
static uLong (*real_crc32)(uLong, const Bytef *, uInt);
static ssize_t (*real_write)(int, const void *, size_t);
static int (*real_fsync)(int);
static int (*real_fdatasync)(int);
static int (*real_rename)(const char *, const char *);
static int (*real_ftruncate)(int, off_t);
static size_t (*real_fread)(void *, size_t, size_t, FILE *);
static int (*real_unlink)(const char *);
static int (*real_openat)(int, const char *, int, ...);
static int (*real_open)(const char *, int, ...);
static int (*real_open64)(const char *, int, ...);
static int (*real_openat64)(int, const char *, int, ...);
static FILE *(*real_fopen)(const char *, const char *);
static FILE *(*real_fopen64)(const char *, const char *);
static int (*real_close)(int);

static uint64_t now_ns(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static void cell_add(int op, int cls, uint64_t ns, uint64_t bytes)
{
	struct shim_cell *c;

	if (!cells)
		return;
	c = &cells[op * CLS_MAX + cls];
	atomic_fetch_add_explicit(&c->calls, 1, memory_order_relaxed);
	atomic_fetch_add_explicit(&c->ns, ns, memory_order_relaxed);
	atomic_fetch_add_explicit(&c->bytes, bytes, memory_order_relaxed);
}

static int cls_of_path(const char *path)
{
	const char *base;

	if (!path || !*path)
		return CLS_OTHER;
	base = strrchr(path, '/');
	base = base ? base + 1 : path;
	if (strstr(base, "engine.embeddings.") || strstr(base, ".npz"))
		return CLS_NPZ;
	if (strstr(base, ".wal") || strncmp(base, "wal", 3) == 0)
		return CLS_WAL;
	if (strstr(base, snap_stem))
		return CLS_SNAP;
	return CLS_OTHER;
}

static void fd_note(int fd, const char *path)
{
	if (fd < 0 || fd >= FD_TABLE_LIMIT || !path)
		return;
	if ((size_t)fd >= n_fd) {
		size_t next = n_fd ? n_fd * 2 : 256;
		char **grown;

		while (next <= (size_t)fd)
			next *= 2;
		grown = realloc(fd_path, next * sizeof(*grown));
		if (!grown)
			return;
		memset(grown + n_fd, 0, (next - n_fd) * sizeof(*grown));
		fd_path = grown;
		n_fd = next;
	}
	free(fd_path[fd]);
	fd_path[fd] = strdup(path);
}

static void fd_forget(int fd)
{
	if (fd < 0 || (size_t)fd >= n_fd)
		return;
	free(fd_path[fd]);
	fd_path[fd] = NULL;
}

/*
 * fd 的归类。先看它是不是目录（目录 fsync 一律记 dir，哪怕这个 fd 曾经
 * 被登记过文件路径——fclose 不经包装，登记项可能过期）；再查登记路径。
 */
static int cls_of_fd(int fd)
{
	struct stat st;

	if (fstat(fd, &st) == 0 && S_ISDIR(st.st_mode))
		return CLS_DIR;
	if (fd >= 0 && (size_t)fd < n_fd && fd_path[fd])
		return cls_of_path(fd_path[fd]);
	return CLS_OTHER;
}

/* ------------------------------------------------------------------ */
/* 包装（归类在计时之外做，只给真调用计时）                            */
/* ------------------------------------------------------------------ */
int deflate(z_streamp strm, int flush)
{
	uint64_t t0;
	int rc;

	RESOLVE(real_deflate, "deflate");
	t0 = now_ns();
	rc = real_deflate(strm, flush);
	cell_add(OP_DEFLATE, CLS_OTHER, now_ns() - t0, 0);
	return rc;
}

int inflate(z_streamp strm, int flush)
{
	uint64_t t0;
	int rc;

	RESOLVE(real_inflate, "inflate");
	t0 = now_ns();
	rc = real_inflate(strm, flush);
	cell_add(OP_INFLATE, CLS_OTHER, now_ns() - t0, 0);
	return rc;
}

uLong crc32(uLong crc, const Bytef *buf, uInt len)
{
	uint64_t t0;
	uLong rc;

	RESOLVE(real_crc32, "crc32");
	t0 = now_ns();
	rc = real_crc32(crc, buf, len);
	cell_add(OP_CRC32, CLS_OTHER, now_ns() - t0, len);
	return rc;
}

ssize_t write(int fd, const void *buf, size_t count)
{
	uint64_t t0;
	ssize_t rc;
	int cls = cls_of_fd(fd);

	RESOLVE(real_write, "write");
	t0 = now_ns();
	rc = real_write(fd, buf, count);
	cell_add(OP_WRITE, cls, now_ns() - t0, rc > 0 ? (uint64_t)rc : 0);
	return rc;
}

static int fsync_common(int (*real_fn)(int), int fd)
{
	uint64_t t0;
	int cls = cls_of_fd(fd);
	int rc;

	t0 = now_ns();
	rc = real_fn(fd);
	cell_add(OP_FSYNC, cls, now_ns() - t0, 0);
	return rc;
}

int fsync(int fd)
{
	RESOLVE(real_fsync, "fsync");
	return fsync_common(real_fsync, fd);
}

int fdatasync(int fd)
{
	RESOLVE(real_fdatasync, "fdatasync");
	return fsync_common(real_fdatasync, fd);
}

int rename(const char *oldpath, const char *newpath)
{
	uint64_t t0;
	int cls = cls_of_path(newpath);
	int rc;

	RESOLVE(real_rename, "rename");
	t0 = now_ns();
	rc = real_rename(oldpath, newpath);
	cell_add(OP_RENAME, cls, now_ns() - t0, 0);
	return rc;
}

int ftruncate(int fd, off_t length)
{
	uint64_t t0;
	int cls = cls_of_fd(fd);
	int rc;

	RESOLVE(real_ftruncate, "ftruncate");
	t0 = now_ns();
	rc = real_ftruncate(fd, length);
	cell_add(OP_FTRUNCATE, cls, now_ns() - t0, 0);
	return rc;
}

int unlink(const char *path)
{
	uint64_t t0;
	int cls = cls_of_path(path);
	int rc;

	RESOLVE(real_unlink, "unlink");
	t0 = now_ns();
	rc = real_unlink(path);
	cell_add(OP_UNLINK, cls, now_ns() - t0, 0);
	return rc;
}

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
	uint64_t t0;
	int cls = cls_of_fd(fileno(stream));
	size_t rc;

	RESOLVE(real_fread, "fread");
	t0 = now_ns();
	rc = real_fread(ptr, size, nmemb, stream);
	cell_add(OP_FREAD, cls, now_ns() - t0, rc * size);
	return rc;
}

static int do_open(int (*real_fn)(const char *, int, ...), const char *path,
		   int flags, mode_t mode)
{
	int fd = real_fn(path, flags, mode);

	if (fd >= 0) {
		fd_note(fd, path);
		cell_add(OP_OPEN, cls_of_path(path), 0, 0);
	}
	return fd;
}

static int do_openat(int (*real_fn)(int, const char *, int, ...), int dirfd,
		     const char *path, int flags, mode_t mode)
{
	int fd = real_fn(dirfd, path, flags, mode);

	if (fd >= 0) {
		fd_note(fd, path);
		cell_add(OP_OPEN, cls_of_path(path), 0, 0);
	}
	return fd;
}

static int has_mode(int flags)
{
	int need = O_CREAT;

#ifdef O_TMPFILE
	need |= O_TMPFILE;
#endif
	return (flags & need) != 0;
}

int open(const char *path, int flags, ...)
{
	va_list ap;
	int mode = 0;

	RESOLVE(real_open, "open");
	if (has_mode(flags)) {
		va_start(ap, flags);
		mode = va_arg(ap, int);
		va_end(ap);
	}
	return do_open(real_open, path, flags, (mode_t)mode);
}

int open64(const char *path, int flags, ...)
{
	va_list ap;
	int mode = 0;

	RESOLVE(real_open64, "open64");
	if (has_mode(flags)) {
		va_start(ap, flags);
		mode = va_arg(ap, int);
		va_end(ap);
	}
	return do_open(real_open64, path, flags, (mode_t)mode);
}

int openat(int dirfd, const char *path, int flags, ...)
{
	va_list ap;
	int mode = 0;

	RESOLVE(real_openat, "openat");
	if (has_mode(flags)) {
		va_start(ap, flags);
		mode = va_arg(ap, int);
		va_end(ap);
	}
	return do_openat(real_openat, dirfd, path, flags, (mode_t)mode);
}

int openat64(int dirfd, const char *path, int flags, ...)
{
	va_list ap;
	int mode = 0;

	RESOLVE(real_openat64, "openat64");
	if (has_mode(flags)) {
		va_start(ap, flags);
		mode = va_arg(ap, int);
		va_end(ap);
	}
	return do_openat(real_openat64, dirfd, path, flags, (mode_t)mode);
}

static FILE *do_fopen(FILE *(*real_fn)(const char *, const char *),
		      const char *path, const char *mode)
{
	FILE *f = real_fn(path, mode);

	if (f) {
		fd_note(fileno(f), path);
		cell_add(OP_OPEN, cls_of_path(path), 0, 0);
	}
	return f;
}

FILE *fopen(const char *path, const char *mode)
{
	RESOLVE(real_fopen, "fopen");
	return do_fopen(real_fopen, path, mode);
}

FILE *fopen64(const char *path, const char *mode)
{
	RESOLVE(real_fopen64, "fopen64");
	return do_fopen(real_fopen64, path, mode);
}

int close(int fd)
{
	RESOLVE(real_close, "close");
	fd_forget(fd);
	return real_close(fd);
}

/* ------------------------------------------------------------------ */
/* 初始化                                                              */
/* ------------------------------------------------------------------ */

static void shim_init(void) __attribute__((constructor));

static void shim_init(void)
{
	const char *out = getenv("AIK_PHASE_SHIM_OUT");
	const char *stem;
	size_t names_bytes;
	size_t total;
	struct shim_hdr *h;
	char *p;
	int fd;
	void *map;
	int i;

	/* 先把全部真符号解出来，避免首次调用时 dlsym 重入包装 */
	RESOLVE(real_deflate, "deflate");
	RESOLVE(real_inflate, "inflate");
	RESOLVE(real_crc32, "crc32");
	RESOLVE(real_write, "write");
	RESOLVE(real_fsync, "fsync");
	RESOLVE(real_fdatasync, "fdatasync");
	RESOLVE(real_rename, "rename");
	RESOLVE(real_ftruncate, "ftruncate");
	RESOLVE(real_fread, "fread");
	RESOLVE(real_unlink, "unlink");
	RESOLVE(real_openat, "openat");
	RESOLVE(real_open, "open");
	RESOLVE(real_open64, "open64");
	RESOLVE(real_openat64, "openat64");
	RESOLVE(real_fopen, "fopen");
	RESOLVE(real_fopen64, "fopen64");
	RESOLVE(real_close, "close");

	stem = getenv("AIK_PHASE_SHIM_SNAP");
	if (stem && *stem)
		snprintf(snap_stem, sizeof(snap_stem), "%s", stem);
	if (!out || !*out || !real_openat || !real_ftruncate || !real_close)
		return;

	names_bytes = (OP_MAX + CLS_MAX) * SHIM_NAME_LEN;
	total = sizeof(*h) + names_bytes +
		(size_t)OP_MAX * CLS_MAX * sizeof(struct shim_cell);
	fd = real_openat(AT_FDCWD, out, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
	if (fd < 0)
		return;
	if (real_ftruncate(fd, (off_t)total) != 0) {
		real_close(fd);
		return;
	}
	map = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	real_close(fd);
	if (map == MAP_FAILED)
		return;
	h = map;
	h->magic = SHIM_MAGIC;
	h->version = SHIM_VERSION;
	h->n_ops = OP_MAX;
	h->n_cls = CLS_MAX;
	h->name_len = SHIM_NAME_LEN;
	p = (char *)(h + 1);
	memset(p, 0, names_bytes);
	for (i = 0; i < OP_MAX; i++)
		memcpy(p + (size_t)i * SHIM_NAME_LEN, op_names[i],
		       strlen(op_names[i]));
	for (i = 0; i < CLS_MAX; i++)
		memcpy(p + (size_t)(OP_MAX + i) * SHIM_NAME_LEN, cls_names[i],
		       strlen(cls_names[i]));
	cells = (struct shim_cell *)(p + names_bytes);
	memset(cells, 0,
	       (size_t)OP_MAX * CLS_MAX * sizeof(struct shim_cell));
}
