/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_sense_redact.c - SENSE 脱敏单测（产生侧；设计 SENSE-REDACT-DESIGN §6）
 *
 * 覆盖：
 *  1. 五档策略各 ≥1 精确断言（pass/hash/trunc/mask/drop）
 *  2. 三态开关：同一敏感样例 off（逐字节=基线冻结行）/soft/strict
 *     （§2.2 表逐字段期望）
 *  3. 未知字段：proc_id 非 uid/gid → 透传+unknown_pass 计数
 *  4. 前后对拍：soft/strict 输出中敏感原文零命中（泄漏扫描）
 *  5. decision_id 审计链例外：soft/strict 下原样
 *  6. 盐：同值加盐/不加盐 hash 不同；同盐稳定
 *  7. ev->pid 列（T8 parquet pid 源）：off=原值，hash 档=fnv 派生非零
 *  8. as_stats 渲染 sense_redact.* 段
 *  9. 缺省生效链：配置项缺失 → 生效值 soft（与出厂配置一致，
 *     2026-12-11 起）
 *
 * 敏感样例全部虚构（对拍用，非真实数据）。
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "as_conf.h"
#include "as_event.h"
#include "as_redact.h"
#include "as_stats.h"

static int fails;

#define CHECK(cond, msg) do { \
	if (!(cond)) { \
		printf("FAIL: %s\n", msg); \
		fails++; \
	} \
} while (0)

#define CHECK_LINE(ev, expect) do { \
	if (strcmp((ev)->line, expect) != 0) { \
		printf("FAIL: line mismatch\n  got:  [%s]\n  want: [%s]\n", \
		       (ev)->line, expect); \
		fails++; \
	} \
} while (0)

/* 敏感样例集（虚构；与 apic 侧 test_sense_redact 同集——两侧语义对拍） */
#define S_COMM		"chrome"
#define S_USER		"alice"
#define S_ADDR		"10.0.0.23"
#define S_DST		"192.168.1.0"
#define S_GW		"10.0.0.254"
#define S_UID		1000
#define S_PATH		"/devices/pci0000:00/serial42"
#define S_PREFIX	"DROP user-a"
#define S_MODEL		"mlp-v3-alice.bin"
#define S_DEV		"ttyS42"
#define S_PID		4242

static int contains_any(const char *hay, const char *const *needles, int n)
{
	for (int i = 0; i < n; i++)
		if (strstr(hay, needles[i]))
			return 1;
	return 0;
}

/* 无盐 hash 期望串（FNV-1a64 公式独立重算，不经 as_redact 代码） */
static void expect_hash(char *out, size_t cap, const char *v)
{
	uint64_t h = 1469598103934665603ULL;
	const char *p;

	h ^= 0x01;
	for (p = v; *p; p++) {
		h ^= (unsigned char)*p;
		h *= 1099511628211ULL;
	}
	snprintf(out, cap, "h:%016llx", (unsigned long long)h);
}

static int await_release(int fd)
{
	char unused;
	ssize_t n;

	do {
		n = read(fd, &unused, 1);
	} while (n < 0 && errno == EINTR);
	return n == 0;
}

static void test_concurrent_salt(const char *dir)
{
	enum { N = 6 };
	int start[2], ready[2], verify[2], children = 0;
	pid_t pids[N];

	if (pipe(start) != 0 || pipe(ready) != 0 || pipe(verify) != 0) {
		CHECK(0, "create salt test barriers");
		return;
	}
	for (int i = 0; i < N; i++) {
		pid_t pid = fork();

		if (pid == 0) {
			struct as_conf first, restart;
			char err[256];
			int ok;

			close(start[1]);
			close(ready[0]);
			close(verify[1]);
			as_conf_defaults(&first);
			as_conf_defaults(&restart);
			ok = await_release(start[0]) &&
			     as_conf_prepare_salt(&first, dir, err, sizeof(err)) == 0;
			close(start[0]);
			if (write(ready[1], "x", 1) != 1)
				_exit(1);
			close(ready[1]);
			ok = await_release(verify[0]) && ok &&
			     as_conf_prepare_salt(&restart, dir, err, sizeof(err)) == 0 &&
			     strlen(first.sense_redact_salt) == 64 &&
			     strcmp(first.sense_redact_salt, restart.sense_redact_salt) == 0;
			_exit(ok ? 0 : 1);
		}
		if (pid < 0)
			break;
		pids[children++] = pid;
	}
	CHECK(children == N, "fork competing salt starters");
	close(start[0]);
	close(start[1]);
	close(ready[1]);
	for (int i = 0; i < children; i++) {
		char unused;
		ssize_t n;

		do {
			n = read(ready[0], &unused, 1);
		} while (n < 0 && errno == EINTR);
		CHECK(n == 1, "concurrent salt starter reached verification");
	}
	close(ready[0]);
	close(verify[0]);
	close(verify[1]);
	for (int i = 0; i < children; i++) {
		int status;
		pid_t pid;

		do {
			pid = waitpid(pids[i], &status, 0);
		} while (pid < 0 && errno == EINTR);
		CHECK(pid == pids[i] && WIFEXITED(status) && WEXITSTATUS(status) == 0,
		      "concurrent starter reused the persisted winner");
	}
}

static void test_persistent_salt(void)
{
	const char *base = getenv("TMPDIR");
	char dir[512], a[544], b[544], file[608], other[608], config[544], link[544];
	char err[256];
	struct as_conf first, restart, legacy;
	struct stat st;
	FILE *f;
	int len;

	len = snprintf(dir, sizeof(dir), "%s/as-salt-test-XXXXXX",
		       base && base[0] ? base : "/tmp");
	if (len < 0 || (size_t)len >= sizeof(dir) || !mkdtemp(dir)) {
		CHECK(0, "create private salt fixture");
		return;
	}
	snprintf(a, sizeof(a), "%s/a", dir);
	snprintf(b, sizeof(b), "%s/b", dir);
	snprintf(file, sizeof(file), "%s/sense-redact.salt", a);
	snprintf(other, sizeof(other), "%s/sense-redact.salt", b);
	snprintf(config, sizeof(config), "%s/legacy.conf", dir);
	snprintf(link, sizeof(link), "%s/state-link", dir);
	if (mkdir(a, 0700) != 0 || mkdir(b, 0700) != 0) {
		CHECK(0, "create independent state directories");
		goto cleanup;
	}

	as_conf_defaults(&legacy);
	f = fopen(config, "w");
	if (!f) {
		CHECK(0, "open legacy config fixture");
		goto cleanup;
	}
	fputs("SENSE_REDACT=soft\n", f);
	fclose(f);
	CHECK(as_conf_load(&legacy, config, err, sizeof(err)) == 0 &&
	      as_conf_prepare_salt(&legacy, NULL, err, sizeof(err)) == 0 &&
	      !legacy.sense_redact_salt[0] && access(file, F_OK) != 0,
	      "legacy direct invocation loads without creating salt state");
	f = fopen(config, "w");
	if (!f) {
		CHECK(0, "open explicit config fixture");
		goto cleanup;
	}
	fputs("SENSE_REDACT=soft\nSENSE_REDACT_SALT=legacy-fixture\n", f);
	fclose(f);
	CHECK(as_conf_load(&legacy, config, err, sizeof(err)) == 0 &&
	      as_conf_prepare_salt(&legacy, a, err, sizeof(err)) == 0 &&
	      strcmp(legacy.sense_redact_salt, "legacy-fixture") == 0 &&
	      access(file, F_OK) != 0, "explicit configured salt wins without touching state");

	as_conf_defaults(&first);
	CHECK(as_conf_prepare_salt(&first, a, err, sizeof(err)) == 0 &&
	      strlen(first.sense_redact_salt) == 64 && first.sense_redact_level == AS_REDACT_SOFT,
	      "managed first boot creates a random salt while retaining the SOFT policy");
	CHECK(stat(file, &st) == 0 && (st.st_mode & 07777) == 0600 &&
	      st.st_uid == geteuid() && st.st_gid == getegid() &&
	      st.st_nlink == 1 && st.st_size == 65, "private persisted salt metadata");
	as_conf_defaults(&restart);
	CHECK(as_conf_prepare_salt(&restart, a, err, sizeof(err)) == 0 &&
	      strcmp(first.sense_redact_salt, restart.sense_redact_salt) == 0,
	      "restarted instance reuses salt");
	test_concurrent_salt(b);
	as_conf_defaults(&restart);
	CHECK(as_conf_prepare_salt(&restart, b, err, sizeof(err)) == 0 &&
	      strcmp(first.sense_redact_salt, restart.sense_redact_salt) != 0,
	      "independent state directories generate distinct salts");
	as_conf_defaults(&restart);
	CHECK(chmod(file, 0644) == 0 &&
	      as_conf_prepare_salt(&restart, a, err, sizeof(err)) != 0 &&
	      !restart.sense_redact_salt[0] &&
	      stat(file, &st) == 0 && (st.st_mode & 07777) == 0644,
	      "insecure file mode rejects without repairing or replacing it");
	CHECK(symlink(b, link) == 0 &&
	      as_conf_prepare_salt(&restart, link, err, sizeof(err)) != 0,
	      "state directory symlink denied");
	CHECK(unlink(file) == 0 && symlink(other, file) == 0 &&
	      as_conf_prepare_salt(&restart, a, err, sizeof(err)) != 0 &&
	      lstat(file, &st) == 0 && S_ISLNK(st.st_mode), "salt symlink denied and preserved");
	CHECK(unlink(file) == 0, "remove fixture symlink");
	f = fopen(file, "w");
	if (f) {
		fputs("bad", f);
		fclose(f);
		CHECK(chmod(file, 0600) == 0 &&
		      as_conf_prepare_salt(&restart, a, err, sizeof(err)) != 0 &&
		      stat(file, &st) == 0 && st.st_size == 3 && !restart.sense_redact_salt[0],
		      "corrupt salt denied without regeneration");
	} else {
		CHECK(0, "create corrupt salt fixture");
	}
	CHECK(chmod(a, 0755) == 0 &&
	      as_conf_prepare_salt(&restart, a, err, sizeof(err)) != 0,
	      "insecure state directory mode denied");
cleanup:
	unlink(link);
	unlink(config);
	unlink(file);
	unlink(other);
	rmdir(a);
	rmdir(b);
	rmdir(dir);
}

int main(void)
{
	struct as_event ev;
	char buf[512];

	/* ---- 1. 五档策略精确断言（引擎直测） ---- */
	{
		char h[32], got[32];

		as_redact_str(buf, sizeof(buf), AS_R_PASS, S_COMM);
		CHECK(strcmp(buf, S_COMM) == 0, "pass identity");

		expect_hash(h, sizeof(h), S_COMM);
		as_redact_str(got, sizeof(got), AS_R_HASH, S_COMM);
		CHECK(strcmp(got, h) == 0, "hash fnv exact");

		as_redact_str(buf, sizeof(buf), AS_R_TRUNC,
			      "abcdef0123456789xyz");
		CHECK(strcmp(buf, "abcdef01~19") == 0, "trunc exact");

		as_redact_str(buf, sizeof(buf), AS_R_MASK, S_COMM);
		CHECK(strcmp(buf, "c***") == 0, "mask exact");
		as_redact_str(buf, sizeof(buf), AS_R_MASK, "");
		CHECK(strcmp(buf, "***") == 0, "mask empty");

		as_redact_str(buf, sizeof(buf), AS_R_DROP, S_COMM);
		CHECK(strcmp(buf, "-") == 0, "drop marker");
	}

	/* ---- 2. off：冻结基线逐字节（=test_event fixture 口径） ---- */
	as_redact_set(AS_REDACT_OFF, "");
	as_event_proc_comm(&ev, S_PID, S_COMM);
	CHECK_LINE(&ev, "[kern] proc comm pid=4242 comm=chrome");
	CHECK(ev.pid == S_PID, "off pid col passthrough");
	as_event_proc_fork(&ev, 1, 42);
	CHECK_LINE(&ev, "[kern] proc fork parent=1 child=42");

	/* ---- 3. soft：§2.2 表逐字段 ---- */
	as_redact_set(AS_REDACT_SOFT, "");
	{
		char hcomm[32], hpid[32], huid[32], h1001[32];

		expect_hash(hcomm, sizeof(hcomm), S_COMM);
		expect_hash(hpid, sizeof(hpid), "4242");
		expect_hash(huid, sizeof(huid), "1000");
		expect_hash(h1001, sizeof(h1001), "1001");

		as_event_proc_comm(&ev, S_PID, S_COMM);
		snprintf(buf, sizeof(buf),
			 "[kern] proc comm pid=%s comm=%s", hpid, hcomm);
		CHECK_LINE(&ev, buf);
		CHECK(ev.pid > 0 && ev.pid != S_PID, "soft pid col hashed");

		as_event_proc_id(&ev, "uid", S_PID, 1000, 1001);
		snprintf(buf, sizeof(buf),
			 "[kern] proc uid pid=%s ruid=%s euid=%s",
			 hpid, huid, h1001);
		CHECK_LINE(&ev, buf);

		as_event_net_addr(&ev, 1, "inet", S_ADDR, 24, 2);
		CHECK_LINE(&ev,
			   "[kern] net newaddr if=2 family=inet addr=1***/24");

		as_event_net_route(&ev, 1, "inet", S_DST, 24, 2, S_GW);
		CHECK_LINE(&ev,
			   "[kern] net newroute family=inet dst=1***/24 "
			   "oif=2 gw=1***");

		/* mask("/") = 斜杠 + ***（路径首字符是 '/'） */
		as_event_uevent(&ev, "add", S_PATH, "tty");
		CHECK_LINE(&ev, "[kern] uevent add dev=/*** subsystem=tty");

		as_event_nflog(&ev, 2, 0x64, S_PREFIX, 1, S_UID);
		snprintf(buf, sizeof(buf),
			 "[kern] nflog packet hook=2 mark=100 prefix=D*** "
			 "uid=%s", huid);
		CHECK_LINE(&ev, buf);

		as_event_ai_model(&ev, 7, 1, S_MODEL);
		CHECK_LINE(&ev, "[kern] event model id=7 op=load name=m***");

		as_event_ai_device(&ev, 0, S_DEV);
		CHECK_LINE(&ev, "[kern] event device action=probe dev=ttyS42");

		/* decision_id 例外：soft 下原样（K3-DESIGN §K3c） */
		as_event_ai_policy(&ev, 4711ULL, 2, NULL, "mm.swappiness");
		CHECK_LINE(&ev,
			   "[kern] event policy decision_id=4711 executed=2 "
			   "param=mm.swappiness");
		CHECK(ev.decision_id == 4711ULL && ev.has_decision_id,
		      "soft decision_id passthrough");
	}

	/* ---- 4. strict：drop 档 ---- */
	as_redact_set(AS_REDACT_STRICT, "");
	{
		char hpid[32];

		expect_hash(hpid, sizeof(hpid), "4242");

		as_event_proc_comm(&ev, S_PID, S_COMM);
		snprintf(buf, sizeof(buf),
			 "[kern] proc comm pid=%s comm=-", hpid);
		CHECK_LINE(&ev, buf);

		as_event_proc_id(&ev, "gid", S_PID, 1000, 1001);
		snprintf(buf, sizeof(buf),
			 "[kern] proc gid pid=%s rgid=- egid=-", hpid);
		CHECK_LINE(&ev, buf);

		as_event_net_addr(&ev, 1, "inet", S_ADDR, 24, 2);
		CHECK_LINE(&ev,
			   "[kern] net newaddr if=2 family=inet addr=-/24");

		as_event_uevent(&ev, "add", S_PATH, "tty");
		CHECK_LINE(&ev, "[kern] uevent add dev=- subsystem=tty");

		as_event_nflog(&ev, 2, 0x64, S_PREFIX, 1, S_UID);
		CHECK_LINE(&ev,
			   "[kern] nflog packet hook=2 mark=100 prefix=- "
			   "uid=-");

		as_event_ai_model(&ev, 7, 1, S_MODEL);
		CHECK_LINE(&ev, "[kern] event model id=7 op=load name=-");

		as_event_ai_device(&ev, 0, S_DEV);
		CHECK_LINE(&ev, "[kern] event device action=probe dev=t***");

		as_event_ai_policy(&ev, 4711ULL, 2, NULL, "mm.swappiness");
		CHECK_LINE(&ev,
			   "[kern] event policy decision_id=4711 executed=2 "
			   "param=mm.swappiness");

		as_event_outcome(&ev, 4711ULL, 1, -3, "sec.audit");
		CHECK(ev.decision_id == 4711ULL, "strict outcome decision_id");
	}

	/* ---- 5. 泄漏扫描：soft/strict 全构造器输出零命中敏感原文 ---- */
	{
		static const char *const needles[] = {
			S_COMM, S_USER, S_ADDR, S_DST, S_GW, S_PREFIX,
			S_MODEL, "serial42",
		};
		enum { N_NEE = 8 };

		as_redact_set(AS_REDACT_SOFT, "");
		as_event_proc_comm(&ev, S_PID, S_COMM);
		CHECK(!contains_any(ev.line, needles, N_NEE), "soft comm leak");
		as_event_net_addr(&ev, 1, "inet", S_ADDR, 24, 2);
		CHECK(!contains_any(ev.line, needles, N_NEE), "soft addr leak");
		as_event_net_route(&ev, 1, "inet", S_DST, 24, 2, S_GW);
		CHECK(!contains_any(ev.line, needles, N_NEE), "soft route leak");
		as_event_uevent(&ev, "add", S_PATH, "tty");
		CHECK(!contains_any(ev.line, needles, N_NEE), "soft uevent leak");
		as_event_nflog(&ev, 2, 0x64, S_PREFIX, 1, S_UID);
		CHECK(!contains_any(ev.line, needles, N_NEE), "soft nflog leak");
		as_event_ai_model(&ev, 7, 1, S_MODEL);
		CHECK(!contains_any(ev.line, needles, N_NEE), "soft model leak");

		as_redact_set(AS_REDACT_STRICT, "");
		as_event_proc_comm(&ev, S_PID, S_COMM);
		CHECK(!contains_any(ev.line, needles, N_NEE),
		      "strict comm leak");
		as_event_nflog(&ev, 2, 0x64, S_PREFIX, 1, S_UID);
		CHECK(!contains_any(ev.line, needles, N_NEE),
		      "strict nflog leak");
		as_event_uevent(&ev, "add", S_PATH, "tty");
		CHECK(!contains_any(ev.line, needles, N_NEE),
		      "strict uevent leak");
	}

	/* ---- 6. 未知字段：proc_id 非 uid/gid → 透传+计数 ---- */
	as_redact_set(AS_REDACT_SOFT, "");
	{
		long long before = as_redact_stats()->unknown_pass;
		char hpid[32];

		expect_hash(hpid, sizeof(hpid), "4242");
		as_event_proc_id(&ev, "sid", S_PID, 5, 6);
		snprintf(buf, sizeof(buf),
			 "[kern] proc sid pid=%s rsid=5 esid=6", hpid);
		CHECK_LINE(&ev, buf);
		CHECK(as_redact_stats()->unknown_pass == before + 1,
		      "unknown_pass counted");
	}

	/* ---- 7. 盐 ---- */
	{
		char none[32], salted[32];

		as_redact_set(AS_REDACT_SOFT, "");
		as_redact_str(none, sizeof(none), AS_R_HASH, S_COMM);
		as_redact_set(AS_REDACT_SOFT, "pepper");
		as_redact_str(salted, sizeof(salted), AS_R_HASH, S_COMM);
		CHECK(strcmp(none, salted) != 0, "salt changes hash");
		as_redact_str(buf, sizeof(buf), AS_R_HASH, S_COMM);
		CHECK(strcmp(buf, salted) == 0, "salted stable");
	}

	/* ---- 8. stats 渲染 sense_redact.* 段 ---- */
	{
		struct as_stats st;
		char *bp = NULL;
		size_t bl = 0;
		FILE *mm = open_memstream(&bp, &bl);

		memset(&st, 0, sizeof(st));
		CHECK(mm != NULL, "memstream open");
		if (mm) {
			as_stats_render(&st, 0, 0, mm);
			fclose(mm);
			CHECK(bp && strstr(bp, "sense_redact.applied=") != NULL,
			      "stats sense_redact.applied");
			CHECK(bp && strstr(bp, "sense_redact.unknown_pass=") !=
			      NULL, "stats sense_redact.unknown_pass");
			free(bp);
		}
	}

	/* ---- 9. 缺省生效链：配置项缺失 → 生效值 soft（与出厂配置一致，
	 *        2026-12-11 起）；显式值与坏值的解析口径见 test_conf 4b
	 *        ---- */
	{
		struct as_conf c;
		char err2[256];
		const char *base = getenv("TMPDIR");
		char dir[512], path[608], hpid[32], hcomm[32];
		FILE *f;

		as_conf_defaults(&c);
		CHECK(c.sense_redact_level == AS_REDACT_SOFT,
		      "built-in default level = soft");
		snprintf(dir, sizeof(dir), "%s/as-redact-default-XXXXXX",
			 base && base[0] ? base : "/tmp");
		if (!mkdtemp(dir)) {
			CHECK(0, "create missing-key fixture dir");
		} else {
			snprintf(path, sizeof(path), "%s/aistreamd.conf", dir);
			f = fopen(path, "w");
			if (!f) {
				CHECK(0, "write missing-key fixture");
			} else {
				/* 最小合法配置，不含 SENSE_REDACT 键
				 * （=配置文件丢失该项/被截断的形态） */
				fputs("RATE_PER_MIN=60\n", f);
				fclose(f);
				CHECK(as_conf_load(&c, path, err2,
						   sizeof(err2)) == 0 &&
				      c.sense_redact_level == AS_REDACT_SOFT,
				      "conf without the key loads soft");
				/* 生效链：conf 缺省 → as_redact_set → 引擎 */
				as_redact_set(c.sense_redact_level,
					      c.sense_redact_salt);
				CHECK(as_redact_level() == AS_REDACT_SOFT,
				      "effective engine level soft");
				expect_hash(hpid, sizeof(hpid), "4242");
				expect_hash(hcomm, sizeof(hcomm), S_COMM);
				as_event_proc_comm(&ev, S_PID, S_COMM);
				snprintf(buf, sizeof(buf),
					 "[kern] proc comm pid=%s comm=%s",
					 hpid, hcomm);
				CHECK_LINE(&ev, buf);
				CHECK(ev.pid > 0 && ev.pid != S_PID,
				      "default soft pid col hashed");
			}
			unlink(path);
			rmdir(dir);
		}
	}

	/* 收尾复位 off（本进程独占，防御性） */
	as_redact_set(AS_REDACT_OFF, "");
	test_persistent_salt();

	if (fails) {
		printf("test_sense_redact: %d FAIL(s)\n", fails);
		return 1;
	}
	printf("test_sense_redact: all checks passed\n");
	return 0;
}
