/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_mem09.c - MEM-09 回归：记忆表 id 索引，与装载路径的线性性
 *
 * 背景：find_mem / engine_put 原先每次都把整张记忆表扫一遍，load_npz 的
 * 查重与 npz_row 取向量行也是逐条比对，导入与装载因此都是平方级。现在
 * 记忆表带一张「id → 下标」的开放寻址索引，装载路径用一张「id → 行号」
 * 表。本文件钉住两件事：
 *
 *   1) 语义不变：同 id 原地覆盖且保持首次位置，否则追加；删除后后面的
 *      前移一格；查找总是返回表序最前的那条——快照自身有重复 id 时也
 *      一样，删掉最前的一条后下一条接得上。NPZ 里 id 重复仍然报错，
 *      报错的是哪一条、文案都不变。
 *   2) 复杂度：导入与装载过程中的字符串比较次数是线性量级。
 *
 * 第 2 点不用耗时断言（机器有负载时会误报），而是数 strcmp 的调用次数：
 * 引擎库是静态链接进本测试程序的，这里自己定义一个 strcmp 截住它，只
 * 计数、结果照原样返回。8000 条时，平方级实现要约 3200 万次（导入）与
 * 6400 万次（装载）；线性实现远低于 N × STRCMP_PER_ROW。
 *
 * 数据全部由本文件合成，不需要对照向量。
 * 临时目录建在 $TMPDIR（缺省 /tmp）下，用完即删。
 * 输出：test_mem09: N checks, 0 failed（失败行 MISMATCH ...）。
 */
#define _POSIX_C_SOURCE 200809L

#include "engine/engine.h"
#include "smeconfig/config.h"
#include "store/store_gzip.h"
#include "store/store_npz_write.h"

#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DIM 8
#define N_LINEAR 8000
#define N_SHUFFLE 600
/* 每条记忆允许的 strcmp 次数上限；线性实现实测只有个位数 */
#define STRCMP_PER_ROW 64
/* 本文件自己做字符串比较时的长度上限：远大于任何 id 或正文 */
#define CMP_MAX ((size_t)1 << 30)

static int g_checks;
static int g_failed;
static unsigned long long g_strcmp;

/* 截住静态链接进来的引擎库对 strcmp 的调用：只计数，结果照原样返回 */
int strcmp(const char *a, const char *b)
{
	g_strcmp++;
	return strncmp(a, b, CMP_MAX);
}

static void check(int ok, const char *fmt, ...)
{
	va_list ap;

	g_checks++;
	if (ok)
		return;
	g_failed++;
	fputs("MISMATCH ", stderr);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
}

static void check_has(const char *name, const char *hay, const char *needle)
{
	check(hay && strstr(hay, needle) != NULL, "%s: '%s' not in '%s'",
	      name, needle ? needle : "(null)", hay ? hay : "(null)");
}

/* 测试自己的比较走 strncmp，不进计数 */
static int eq(const char *a, const char *b)
{
	return a && b && strncmp(a, b, CMP_MAX) == 0;
}

static double fixed_now(void *ud)
{
	(void)ud;
	return 1775000000.0;
}

static unsigned long long g_id_seq;

static int seq_id(void *ud, const char *prefix, char out[16])
{
	(void)ud;
	g_id_seq++;
	snprintf(out, 16, "%c_%012llx", prefix ? prefix[0] : 'x', g_id_seq);
	return 0;
}

static void set_json(aik_config *c, const char *path, aik_json *v)
{
	if (v) {
		(void)aik_config_set_dotted(c, path, v);
		aik_json_free(v);
	}
}

/* 关掉自动存盘与区域演化：只留记忆表与装载路径本身 */
static aik_engine *new_engine(const char *snapshot_path)
{
	aik_config *c = aik_config_defaults(NULL, 0);

	set_json(c, "embedding.dim", aik_json_new_int(DIM));
	set_json(c, "region.auto_evolve", aik_json_new_bool(0));
	set_json(c, "storage.autosave", aik_json_new_bool(0));
	set_json(c, "storage.path", aik_json_new_str(snapshot_path));
	return aik_engine_new(c, 1, fixed_now, NULL, seq_id, NULL, NULL, 0);
}

static char *path_join(const char *a, const char *b)
{
	size_t al = strlen(a);
	size_t bl = strlen(b);
	char *p = malloc(al + bl + 2);

	if (!p)
		return NULL;
	memcpy(p, a, al);
	p[al] = '/';
	memcpy(p + al + 1, b, bl + 1);
	return p;
}

static char *make_tmpdir(void)
{
	const char *base = getenv("TMPDIR");
	char tmpl[256];

	if (!base || !*base)
		base = "/tmp";
	snprintf(tmpl, sizeof(tmpl), "%s/aik-mem09-XXXXXX", base);
	return mkdtemp(tmpl) ? strdup(tmpl) : NULL;
}

/* 递归删除本测试自建的临时目录 */
static void rm_rf(const char *path)
{
	DIR *d = opendir(path);
	struct dirent *ent;

	if (!d) {
		rmdir(path);
		return;
	}
	while ((ent = readdir(d)) != NULL) {
		char *sub;

		if (strncmp(ent->d_name, ".", 2) == 0 ||
		    strncmp(ent->d_name, "..", 3) == 0)
			continue;
		sub = path_join(path, ent->d_name);
		if (!sub)
			continue;
		if (unlink(sub) != 0)
			rm_rf(sub);
		free(sub);
	}
	closedir(d);
	rmdir(path);
}

/* ------------------------------------------------------------------ */
/* 合成数据                                                            */
/* ------------------------------------------------------------------ */
static double emb_value(size_t row, int col)
{
	return 0.1 * (double)((row * 3u + (size_t)col) % 7u + 1u);
}

static void id_of(char out[32], char prefix, size_t i)
{
	snprintf(out, 32, "%c%06zu", prefix, i);
}

static void text_of_row(char out[16], size_t i)
{
	snprintf(out, 16, "t%zu", i);
}

/* 置键；成功 0。失败时调用方负责释放尚未挂进去的值 */
static int put(aik_json *obj, const char *key, aik_json *v)
{
	return v && aik_json_obj_set(obj, key, v) == 0 ? 0 : -1;
}

/*
 * 一条导入项：显式 id、正文、DIM 维向量都给足，引擎不必再算哈希嵌入，
 * 导入耗时就只剩记忆表本身。
 */
static aik_json *make_item(const char *id, const char *text, size_t row)
{
	aik_json *obj = aik_json_new_obj();
	aik_json *emb = aik_json_new_arr();
	int ok = obj != NULL && emb != NULL;
	int j;

	for (j = 0; ok && j < DIM; j++)
		ok = aik_json_arr_push(emb,
				       aik_json_new_num(emb_value(row, j))) == 0;
	ok = ok && put(obj, "id", aik_json_new_str(id)) == 0 &&
	     put(obj, "text", aik_json_new_str(text)) == 0 &&
	     put(obj, "embedding", emb) == 0;
	if (!ok) {
		aik_json_free(emb);
		aik_json_free(obj);
		return NULL;
	}
	return obj;
}

static long long run_import(aik_engine *e, aik_json *items, size_t want)
{
	long long count = 0;
	int rc = items ? aik_engine_import(e, items, &count, NULL, 0) : -1;

	aik_json_free(items);
	return rc == 0 && count == (long long)want ? count : -1;
}

/* 导入一条（显式 id）；成功返回 1，失败返回 -1 */
static long long import_one(aik_engine *e, const char *id, const char *text,
			    size_t row)
{
	aik_json *items = aik_json_new_arr();
	aik_json *item = make_item(id, text, row);

	if (!items || !item || aik_json_arr_push(items, item) != 0) {
		aik_json_free(item);
		aik_json_free(items);
		return -1;
	}
	return run_import(e, items, 1);
}

/* 导入 n 条：id 为 prefix + 6 位序号，正文见 text_of_row；成功返回 n */
static long long import_bulk(aik_engine *e, size_t n, char prefix)
{
	aik_json *items = aik_json_new_arr();
	char id[32];
	char text[16];
	size_t i;
	int ok = items != NULL;

	for (i = 0; ok && i < n; i++) {
		aik_json *item;

		id_of(id, prefix, i);
		text_of_row(text, i);
		item = make_item(id, text, i);
		if (!item || aik_json_arr_push(items, item) != 0) {
			aik_json_free(item);
			ok = 0;
		}
	}
	if (!ok) {
		aik_json_free(items);
		return -1;
	}
	return run_import(e, items, n);
}

static const char *id_at(const aik_engine *e, size_t i)
{
	const aik_memory *m = aik_engine_memory_at(e, i);

	return m && m->id ? m->id : "";
}

static const char *text_of(const aik_memory *m)
{
	return m && m->text ? m->text : "";
}

/* ------------------------------------------------------------------ */
/* 1) 索引语义：覆盖 / 追加 / 删除 / 乱序删光再插回                    */
/* ------------------------------------------------------------------ */
static void test_index_semantics(void)
{
	char *dir = make_tmpdir();
	char *snap;
	aik_engine *e;
	unsigned char *deleted;
	char id[32];
	size_t alive = 0;
	size_t i;
	size_t k;
	int bad = 0;

	if (!dir) {
		check(0, "index: mkdtemp failed");
		return;
	}
	snap = path_join(dir, "engine.json");
	check(snap != NULL, "index: path");
	e = snap ? new_engine(snap) : NULL;
	free(snap);
	check(e != NULL, "index: engine new");
	if (!e)
		goto out_dir;

	check(aik_engine_memory_count(e) == 0, "index: fresh count");
	check(import_one(e, "a", "A", 1) == 1, "index: import a");
	check(import_one(e, "b", "B", 2) == 1, "index: import b");
	check(import_one(e, "c", "C", 3) == 1, "index: import c");
	check(aik_engine_memory_count(e) == 3, "index: count 3");
	check(eq(id_at(e, 0), "a") && eq(id_at(e, 1), "b") &&
	      eq(id_at(e, 2), "c"), "index: order a,b,c");

	/* 同 id：原地覆盖，位置与条数不变 */
	check(import_one(e, "b", "B2", 4) == 1, "index: re-import b");
	check(aik_engine_memory_count(e) == 3, "index: overwrite keeps count");
	check(eq(id_at(e, 1), "b"), "index: overwrite keeps slot");
	check(eq(text_of(aik_engine_get(e, "b")), "B2"),
	      "index: overwrite content");
	check(eq(text_of(aik_engine_get(e, "a")), "A") &&
	      eq(text_of(aik_engine_get(e, "c")), "C"),
	      "index: others untouched");

	/* 删中间一条：后面的前移一格，仍找得到 */
	check(aik_engine_delete(e, "b", NULL, 0) == 0, "index: delete b");
	check(aik_engine_memory_count(e) == 2, "index: count 2");
	check(aik_engine_get(e, "b") == NULL, "index: b gone");
	check(eq(id_at(e, 1), "c"), "index: c shifted");
	check(eq(text_of(aik_engine_get(e, "c")), "C"),
	      "index: c found after shift");
	check(eq(text_of(aik_engine_get(e, "a")), "A"),
	      "index: a found after shift");
	check(aik_engine_delete(e, "b", NULL, 0) == 1,
	      "index: delete b again -> 1");

	/* 删首、删尾、空表再插 */
	check(aik_engine_delete(e, "a", NULL, 0) == 0, "index: delete a");
	check(eq(text_of(aik_engine_get(e, "c")), "C"),
	      "index: c after deleting head");
	check(aik_engine_memory_count(e) == 1, "index: count 1");
	check(aik_engine_delete(e, "c", NULL, 0) == 0, "index: delete c");
	check(aik_engine_memory_count(e) == 0, "index: count 0");
	check(aik_engine_get(e, "c") == NULL, "index: c gone");
	check(aik_engine_delete(e, "c", NULL, 0) == 1, "index: empty -> 1");
	check(import_one(e, "c", "C2", 5) == 1, "index: re-import c");
	check(eq(text_of(aik_engine_get(e, "c")), "C2"), "index: c back");
	check(aik_engine_delete(e, "c", NULL, 0) == 0, "index: delete c again");

	/*
	 * 乱序删光再插回：每删一条都确认它查不到；每删 20 条，把还活着的
	 * 全查一遍。探测链上的删除（后移法）或「后面的前移一格」出错时，
	 * 这里会漏查或错查。
	 */
	deleted = calloc(N_SHUFFLE, 1);
	check(deleted != NULL, "index: alloc");
	if (!deleted)
		goto out;
	check(import_bulk(e, N_SHUFFLE, 's') == (long long)N_SHUFFLE,
	      "index: bulk import");
	alive = N_SHUFFLE;
	/* 167 与 600 互质：k 取遍 0..599，访问顺序与表序无关 */
	for (k = 0; k < N_SHUFFLE && !bad; k++) {
		size_t j;

		i = (k * 167u) % N_SHUFFLE;
		id_of(id, 's', i);
		check(aik_engine_delete(e, id, NULL, 0) == 0,
		      "index: shuffle delete %s", id);
		deleted[i] = 1;
		alive--;
		if (aik_engine_memory_count(e) != alive) {
			check(0, "index: count %zu after delete, want %zu",
			      aik_engine_memory_count(e), alive);
			bad = 1;
		} else if (aik_engine_get(e, id) != NULL) {
			check(0, "index: deleted %s still found", id);
			bad = 1;
		}
		if (k % 20 != 19)
			continue;
		for (j = 0; j < N_SHUFFLE && !bad; j++) {
			if (deleted[j])
				continue;
			id_of(id, 's', j);
			if (aik_engine_get(e, id) == NULL) {
				check(0, "index: live %s not found at k=%zu", id, k);
				bad = 1;
			}
		}
	}
	check(!bad && alive == 0, "index: all deleted");
	free(deleted);
	if (bad)
		goto out;

	/* 插回每 7 条中的一条 */
	for (i = 0; i < N_SHUFFLE; i += 7) {
		char text[16];

		snprintf(text, sizeof(text), "r%zu", i);
		id_of(id, 's', i);
		check(import_one(e, id, text, i) == 1, "index: re-insert %s", id);
		check(eq(text_of(aik_engine_get(e, id)), text),
		      "index: re-insert found %s", id);
	}
	check(aik_engine_memory_count(e) == (N_SHUFFLE + 6) / 7,
	      "index: count after re-insert");

out:
	aik_engine_free(e);
out_dir:
	rm_rf(dir);
	free(dir);
}

/* ------------------------------------------------------------------ */
/* 2) 线性性：导入与装载的 strcmp 次数                                  */
/* ------------------------------------------------------------------ */
static void test_linear(void)
{
	char *dir = make_tmpdir();
	char *snap;
	char *snap_gz;
	aik_engine *e;
	aik_engine *e2 = NULL;
	unsigned long long used_import;
	unsigned long long used_load;
	unsigned long long limit =
		(unsigned long long)N_LINEAR * STRCMP_PER_ROW;
	char id[32];
	char text[16];
	char err[512];
	size_t i;
	int j;
	int rc;

	if (!dir) {
		check(0, "linear: mkdtemp failed");
		return;
	}
	snap = path_join(dir, "engine.json");
	snap_gz = path_join(dir, "engine.json.gz");
	check(snap != NULL && snap_gz != NULL, "linear: paths");
	e = snap && snap_gz ? new_engine(snap) : NULL;
	check(e != NULL, "linear: engine new");
	if (!e)
		goto out;

	g_strcmp = 0;
	check(import_bulk(e, N_LINEAR, 'm') == (long long)N_LINEAR,
	      "linear: import %d", N_LINEAR);
	used_import = g_strcmp;
	check(used_import < limit,
	      "linear: import used %llu strcmp, want < %llu", used_import,
	      limit);

	err[0] = '\0';
	check(aik_engine_save(e, NULL, err, sizeof(err)) == 0,
	      "linear: save (%s)", err);
	aik_engine_free(e);
	e = NULL;

	e2 = new_engine(snap);
	check(e2 != NULL, "linear: second engine");
	if (!e2)
		goto out;
	err[0] = '\0';
	g_strcmp = 0;
	rc = aik_engine_load(e2, snap_gz, err, sizeof(err));
	used_load = g_strcmp;
	check(rc == 0, "linear: load (%s)", err);
	check(aik_engine_memory_count(e2) == N_LINEAR, "linear: loaded count");
	check(used_load < limit, "linear: load used %llu strcmp, want < %llu",
	      used_load, limit);

	/* 读回的内容不变：抽样比对正文、维数与向量 */
	for (i = 0; rc == 0 && i < N_LINEAR; i += 97) {
		aik_memory *m;
		int same;

		id_of(id, 'm', i);
		text_of_row(text, i);
		m = aik_engine_get(e2, id);
		if (!m || !eq(m->text, text) || m->dim != DIM) {
			check(0, "linear: %s text/dim mismatch after load", id);
			continue;
		}
		same = 1;
		for (j = 0; j < DIM; j++)
			same = same && m->embedding[j] == emb_value(i, j);
		check(same, "linear: %s embedding mismatch after load", id);
	}
	printf("test_mem09: strcmp calls for %d rows: import %llu, load %llu "
	       "(limit %llu)\n", N_LINEAR, used_import, used_load, limit);

out:
	aik_engine_free(e);
	aik_engine_free(e2);
	free(snap);
	free(snap_gz);
	rm_rf(dir);
	free(dir);
}

/* ------------------------------------------------------------------ */
/* 3) NPZ 里 id 重复：装载失败，文案不变                                */
/* ------------------------------------------------------------------ */
static void test_npz_duplicate(void)
{
	char *dir = make_tmpdir();
	char *snap;
	char *snap_gz;
	char *npz = NULL;
	char gen[64];
	char err[512];
	aik_engine *e;
	aik_engine *e2 = NULL;
	const char *dup_ids[3] = { "a", "a", "c" };
	double matrix[DIM * 3];
	DIR *d;
	struct dirent *ent;
	size_t i;
	int rc;

	gen[0] = '\0';
	if (!dir) {
		check(0, "npz: mkdtemp failed");
		return;
	}
	snap = path_join(dir, "engine.json");
	snap_gz = path_join(dir, "engine.json.gz");
	check(snap != NULL && snap_gz != NULL, "npz: paths");
	e = snap && snap_gz ? new_engine(snap) : NULL;
	check(e != NULL, "npz: engine new");
	if (!e)
		goto out;

	check(import_one(e, "a", "A", 1) == 1 &&
	      import_one(e, "b", "B", 2) == 1 &&
	      import_one(e, "c", "C", 3) == 1, "npz: import");
	err[0] = '\0';
	check(aik_engine_save(e, NULL, err, sizeof(err)) == 0,
	      "npz: save (%s)", err);
	aik_engine_free(e);
	e = NULL;

	/* 找到刚写出的向量文件与它的代次名（文件名里 32 位十六进制那段） */
	d = opendir(dir);
	check(d != NULL, "npz: opendir");
	if (!d)
		goto out;
	while ((ent = readdir(d)) != NULL) {
		char *dot;

		if (strncmp(ent->d_name, "engine.embeddings.", 18) != 0)
			continue;
		free(npz);
		npz = path_join(dir, ent->d_name);
		snprintf(gen, sizeof(gen), "%s", ent->d_name + 18);
		dot = strrchr(gen, '.');
		if (dot)
			*dot = '\0';
	}
	closedir(d);
	check(npz != NULL && gen[0] != '\0', "npz: sidecar found");
	if (!npz || !gen[0])
		goto out;

	/* 用同一个代次名重写向量文件：把第二行的 id 改成与第一行相同 */
	for (i = 0; i < DIM * 3; i++)
		matrix[i] = 0.01 * (double)(i + 1);
	err[0] = '\0';
	check(aik_npz_write_embeddings(npz, gen, dup_ids, 3, matrix, DIM, err,
				       sizeof(err)) == 0,
	      "npz: rewrite (%s)", err);

	e2 = new_engine(snap);
	check(e2 != NULL, "npz: second engine");
	if (!e2)
		goto out;
	err[0] = '\0';
	rc = aik_engine_load(e2, snap_gz, err, sizeof(err));
	check(rc == -1, "npz: duplicate id must fail (rc=%d)", rc);
	check_has("npz dup", err, "engine: duplicate npz id 'a'");

out:
	aik_engine_free(e);
	aik_engine_free(e2);
	free(npz);
	free(snap);
	free(snap_gz);
	rm_rf(dir);
	free(dir);
}

/* 读整个文件到 malloc 缓冲；失败返回 NULL */
static unsigned char *read_all(const char *path, size_t *out_len)
{
	FILE *f = fopen(path, "rb");
	unsigned char *buf = NULL;
	size_t len = 0;

	if (!f)
		return NULL;
	for (;;) {
		unsigned char chunk[65536];
		size_t n = fread(chunk, 1, sizeof(chunk), f);
		unsigned char *grown;

		if (n == 0)
			break;
		grown = realloc(buf, len + n);
		if (!grown) {
			free(buf);
			fclose(f);
			return NULL;
		}
		buf = grown;
		memcpy(buf + len, chunk, n);
		len += n;
	}
	fclose(f);
	*out_len = len;
	return buf;
}

/* ------------------------------------------------------------------ */
/* 4) 快照自身有重复 id：删掉最前的，下一条接上                         */
/* ------------------------------------------------------------------ */
static void test_snapshot_duplicate(void)
{
	char *dir = make_tmpdir();
	char *snap;
	char *snap_gz;
	char *dup_path;
	char err[512];
	aik_engine *e;
	aik_engine *e2 = NULL;
	unsigned char *raw = NULL;
	unsigned char *text = NULL;
	size_t raw_len = 0;
	size_t text_len = 0;
	char *hit;
	FILE *f;
	int rc;

	if (!dir) {
		check(0, "snapdup: mkdtemp failed");
		return;
	}
	snap = path_join(dir, "engine.json");
	snap_gz = path_join(dir, "engine.json.gz");
	dup_path = path_join(dir, "dup.json");
	check(snap != NULL && snap_gz != NULL && dup_path != NULL,
	      "snapdup: paths");
	e = snap && snap_gz && dup_path ? new_engine(snap) : NULL;
	check(e != NULL, "snapdup: engine new");
	if (!e)
		goto out;

	check(import_one(e, "a", "A", 1) == 1 &&
	      import_one(e, "b", "B2", 2) == 1 &&
	      import_one(e, "c", "C", 3) == 1, "snapdup: import");
	err[0] = '\0';
	check(aik_engine_save(e, NULL, err, sizeof(err)) == 0,
	      "snapdup: save (%s)", err);
	aik_engine_free(e);
	e = NULL;

	/* 读出快照明文，把 b 的 id 改成 a，另存为明文 dup.json */
	raw = read_all(snap_gz, &raw_len);
	check(raw != NULL && raw_len > 0, "snapdup: read snapshot");
	if (!raw || !raw_len)
		goto out;
	err[0] = '\0';
	check(aik_gzip_inflate(raw, raw_len, &text, &text_len, err,
			       sizeof(err)) == 0, "snapdup: gunzip (%s)", err);
	if (!text)
		goto out;
	hit = strstr((char *)text, "\"id\":\"b\"");
	check(hit != NULL, "snapdup: find b in snapshot");
	if (!hit)
		goto out;
	memcpy(hit + 6, "a", 1);	/* "id":" 占 6 个字节 */
	f = fopen(dup_path, "wb");
	check(f != NULL, "snapdup: open dup.json");
	if (!f)
		goto out;
	fwrite(text, 1, text_len, f);
	check(fclose(f) == 0, "snapdup: write dup.json");

	e2 = new_engine(dup_path);
	check(e2 != NULL, "snapdup: second engine");
	if (!e2)
		goto out;
	err[0] = '\0';
	rc = aik_engine_load(e2, dup_path, err, sizeof(err));
	check(rc == 0, "snapdup: load (%s)", err);
	if (rc != 0)
		goto out;
	check(aik_engine_memory_count(e2) == 3, "snapdup: count 3");
	/* 查找返回表序最前的那条；原来那条保持自己的位置 */
	check(eq(text_of(aik_engine_get(e2, "a")), "A"), "snapdup: first wins");
	check(eq(id_at(e2, 1), "a") &&
	      eq(text_of(aik_engine_memory_at(e2, 1)), "B2"),
	      "snapdup: second keeps place");
	/* 删掉最前的，下一条接上 */
	check(aik_engine_delete(e2, "a", NULL, 0) == 0,
	      "snapdup: delete first a");
	check(aik_engine_memory_count(e2) == 2, "snapdup: count 2");
	check(eq(text_of(aik_engine_get(e2, "a")), "B2"),
	      "snapdup: next a found");
	check(eq(text_of(aik_engine_get(e2, "c")), "C"), "snapdup: c found");
	check(aik_engine_delete(e2, "a", NULL, 0) == 0,
	      "snapdup: delete second a");
	check(aik_engine_memory_count(e2) == 1, "snapdup: count 1");
	check(aik_engine_get(e2, "a") == NULL, "snapdup: a gone");
	check(eq(text_of(aik_engine_get(e2, "c")), "C"), "snapdup: c still there");
	check(aik_engine_delete(e2, "a", NULL, 0) == 1,
	      "snapdup: delete a again -> 1");

out:
	aik_engine_free(e);
	aik_engine_free(e2);
	free(text);
	free(raw);
	free(snap);
	free(snap_gz);
	free(dup_path);
	rm_rf(dir);
	free(dir);
}

int main(void)
{
	test_index_semantics();
	test_linear();
	test_npz_duplicate();
	test_snapshot_duplicate();
	printf("test_mem09: %d checks, %d failed\n", g_checks, g_failed);
	return g_failed ? 1 : 0;
}
