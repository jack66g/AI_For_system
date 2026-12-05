// SPDX-License-Identifier: GPL-2.0
/*
 * test_confirm_store.c - CON-02(h) 确认存储按 uid 隔离（目录级）
 *
 * 覆盖（非 root 能做的部分 + root 扩展；全部 mkdtemp 夹具）：
 *   - pending 落点按调用 uid 解析（env 覆盖加 ".d/<uid>" 段）；
 *     文件 0600 属主=自己，JSON uid==目录 uid（H-2）；
 *   - 本人闭环：pending → 自批（approved 0600 属主自己、approved_by=本人、
 *     复制 uid）→ gate 带 AIKERNEL_CONFIRM_NONCE 单次消费（H-3）；
 *   - 他人 nonce 不可见：自己目录查无即拒（H-4 的 API 面）；
 *   - 外来 pending 植入自己目录（uid 字段=别人）→ 批准拒（挪目录无效）；
 *   - H-5：AIKERNEL_CONFIRM_DIR 指到不可预建处（/run/aikernel）时仍按
 *     自己 uid 加 ".d/<uid>" 段 → 目录缺席 → 确认面 DENY（fail-closed）；
 *   - root 扩展：双 uid 夹具下 pending_list 双模式（"<uid>/" 前缀）与
 *     代批流转（0640 root:<目标主组>）。
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "policy/ai_lease.h"
#include "policy/ai_user_policy.h"
#include "ai_json_util.h"

static int g_fail;
static int g_pass;

static void expect(int cond, const char *what)
{
	printf("%s: %s\n", cond ? "PASS" : "FAIL", what);
	if (cond)
		g_pass++;
	else
		g_fail++;
}

static int write_mode(const char *path, const char *s, mode_t mode)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
	size_t len = strlen(s), off = 0;

	if (fd < 0)
		return -1;
	while (off < len) {
		ssize_t w = write(fd, s + off, len - off);

		if (w < 0) {
			if (errno == EINTR)
				continue;
			close(fd);
			return -1;
		}
		off += (size_t)w;
	}
	close(fd);
	return 0;
}

static char *read_file(const char *path)
{
	FILE *fp = fopen(path, "r");
	char *buf;
	long sz;

	if (!fp)
		return NULL;
	fseek(fp, 0, SEEK_END);
	sz = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (sz < 0 || sz > 1024 * 1024) {
		fclose(fp);
		return NULL;
	}
	buf = malloc((size_t)sz + 1);
	if (!buf) {
		fclose(fp);
		return NULL;
	}
	if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
		free(buf);
		fclose(fp);
		return NULL;
	}
	buf[sz] = '\0';
	fclose(fp);
	return buf;
}

/* 合成动作直过 gate（不经 executor） */
static int gate_act(uid_t uid, const char *tool, const char *args,
		    enum ai_danger danger, char **out,
		    enum ai_lease_gate_result *res)
{
	struct ai_lease_action act;

	memset(&act, 0, sizeof(act));
	act.tool = tool;
	act.domain = "sysadmin";
	act.target = NULL;
	act.args_json = args;
	act.risk_str = danger >= AI_D2 ? "W2" : "W1";
	act.risk = danger >= AI_D2 ? AI_RISK_W2 : AI_RISK_W1;
	act.danger = danger;
	act.is_exec = 0;
	return ai_lease_gate(uid, &act, "confirm-store test", NULL, out, res);
}

/* 从 gate 输出 JSON 提取字段 */
static int field(const char *out, const char *key, char *buf, size_t n)
{
	const char *v;
	size_t vl;
	int vt;

	if (!out)
		return -1;
	if (ai_json_obj_get(out, strlen(out), key, &v, &vl, &vt) != 1)
		return -1;
	if (vt == AI_JSON_STR) {
		char *s = ai_json_strdup_str(v, vl);

		if (!s)
			return -1;
		snprintf(buf, n, "%s", s);
		free(s);
		return 0;
	}
	snprintf(buf, n, "%.*s", (int)vl, v);
	return 0;
}

int main(void)
{
	char tmpl[] = "/tmp/hzcsXXXXXX";
	char base[600], cbase[700], sub[900], path[1000];
	char pol[700], nonce[80], args[64];
	char err[AI_LEASE_ERR_MAX] = "";
	char *out = NULL, *j;
	struct stat st;
	enum ai_lease_gate_result res;
	FILE *fp;
	long long now = (long long)time(NULL);
	uid_t u = getuid();

	if (!mkdtemp(tmpl)) {
		perror("mkdtemp");
		return 2;
	}
	snprintf(base, sizeof(base), "%s", tmpl);
	snprintf(cbase, sizeof(cbase), "%s/confirm", base);
	setenv("AIKERNEL_CONFIRM_DIR", cbase, 1);
	setenv("AIKERNEL_TRACE_ENABLED", "0", 1);
	unsetenv("AIKERNEL_CONFIRM_NONCE");
	snprintf(pol, sizeof(pol), "%s/p.conf", base);
	fp = fopen(pol, "w");
	if (!fp) {
		perror("policy.conf");
		return 2;
	}
	fprintf(fp, "[root]\nmode = privileged\n[default]\nmode = privileged\n");
	fclose(fp);
	setenv("AIKERNEL_POLICY", pol, 1);
	ai_policy_init(NULL);
	ai_lease_ctx_reset();

	printf("== test_confirm_store (uid=%u) ==\n", (unsigned)u);

	/* H-2：pending 落点按 uid 解析 + 形状/归属 */
	ai_lease_ctx_init(NULL, 0, u, err, sizeof(err));
	snprintf(args, sizeof(args), "{\"value\":\"1\"}");
	{
		int rc = gate_act(u, "procfs_write_telemetry_reset", args,
				  AI_D2, &out, &res);

		expect(rc == 0 && res == AI_LGATE_CONFIRM_REQUIRED,
		       "h2: 非 TTY D2 → CONFIRM_REQUIRED");
	}
	expect(field(out, "nonce", nonce, sizeof(nonce)) == 0,
	       "h2: 取得 nonce");
	free(out);
	out = NULL;
	ai_lease_confirm_subdir_for_uid(u, "pending", sub, sizeof(sub));
	snprintf(path, sizeof(path), "%s/%s.json", sub, nonce);
	expect(stat(path, &st) == 0 && (st.st_mode & 0777) == 0600 &&
	       st.st_uid == u,
	       "h2: pending 0600 属主=自己，落在自己 .d/<uid>/pending");
	j = read_file(path);
	expect(j != NULL && strstr(j, "\"uid\":") != NULL,
	       "h2: pending JSON 带 uid 字段");
	free(j);
	if (u != 0)
		expect(strstr(sub, ".d/") != NULL,
		       "h2: 非 root 落点带 .d/<uid> 段");

	/* 本人 pending_list 只见自己 */
	{
		char buf[16384];

		err[0] = '\0';
		expect(ai_lease_confirm_pending_list(buf, sizeof(buf), err,
						     sizeof(err)) == 0 &&
		       strstr(buf, nonce) != NULL,
		       "h2: 本人 pending_list 可见自己 nonce");
	}

	/* H-3：本人自批 → 0600 属主自己 → 单次消费 */
	err[0] = '\0';
	expect(ai_lease_confirm_approve(nonce, 1, "yes", err,
					sizeof(err)) == 0,
	       "h3: 本人自批成功");
	ai_lease_confirm_subdir_for_uid(u, "approved", sub, sizeof(sub));
	snprintf(path, sizeof(path), "%s/%s.json", sub, nonce);
	expect(stat(path, &st) == 0 && (st.st_mode & 0777) == 0600 &&
	       (u == 0 || st.st_uid == u),
	       "h3: 自批 approved 0600 属主=自己");
	j = read_file(path);
	expect(j != NULL && strstr(j, "\"uid\":") != NULL,
	       "h3: approved 复制 uid 字段");
	expect(j != NULL && strstr(j, "approved_by") != NULL,
	       "h3: approved 记 approved_by");
	free(j);
	ai_lease_confirm_subdir_for_uid(u, "pending", sub, sizeof(sub));
	snprintf(path, sizeof(path), "%s/%s.json", sub, nonce);
	expect(access(path, F_OK) != 0, "h3: pending 已移除（单次）");
	setenv("AIKERNEL_CONFIRM_NONCE", nonce, 1);
	{
		int rc = gate_act(u, "procfs_write_telemetry_reset", args,
				  AI_D2, &out, &res);

		expect(rc == 1 && res == AI_LGATE_ALLOW,
		       "h3: 带 nonce 消费放行一次");
		free(out);
		out = NULL;
		rc = gate_act(u, "procfs_write_telemetry_reset", args,
			      AI_D2, &out, &res);
		expect(rc == 0 && res == AI_LGATE_DENY,
		       "h3: 同 nonce 重复消费 DENY（rename 单次）");
		free(out);
		out = NULL;
	}
	unsetenv("AIKERNEL_CONFIRM_NONCE");

	/* H-4（API 面）：他人 nonce 在自己目录查无即拒 */
	{
		char ghost[40];

		memset(ghost, 'a', sizeof(ghost) - 1);
		ghost[sizeof(ghost) - 1] = '\0';
		err[0] = '\0';
		expect(ai_lease_confirm_approve(ghost, 1, "yes", err,
						sizeof(err)) != 0,
		       "h4: 查无此 nonce → 拒（不探测他人目录）");
	}

	/* 挪目录无效：他人 uid 的 pending 植入自己目录 → 批准拒 */
	{
		char fake[1024];
		char fnonce[40];

		memset(fnonce, 'b', sizeof(fnonce) - 1);
		fnonce[sizeof(fnonce) - 1] = '\0';
		ai_lease_confirm_subdir_for_uid(u, "pending", sub,
						sizeof(sub));
		snprintf(path, sizeof(path), "%s/%s.json", sub, fnonce);
		snprintf(fake, sizeof(fake),
			 "{\"nonce\":\"%s\",\"tool\":\"t\",\"args_json\":\"{}\","
			 "\"danger\":\"D1\",\"lease_id\":null,"
			 "\"created_at\":%lld,\"expires_at\":%lld,"
			 "\"uid\":%u}\n", fnonce, now, now + 300,
			 (unsigned)(u ? u - 1 : 1));
		write_mode(path, fake, 0600);
		err[0] = '\0';
		expect(ai_lease_confirm_approve(fnonce, 1, "yes", err,
						sizeof(err)) != 0,
		       "h4: 挪入的他人 pending（uid 不符）批准拒");
		unlink(path);
	}

	/* H-5：env 指到不可预建处（真机语义：/run/aikernel/confirm.d 无
	 * 预建时 EACCES）→ 确认面 DENY（fail-closed） */
	if (u != 0) {
		int rc;

		setenv("AIKERNEL_CONFIRM_DIR", "/run/aikernel", 1);
		rc = gate_act(u, "procfs_write_telemetry_reset",
			      "{\"value\":\"2\"}", AI_D2, &out, &res);
		expect(rc == 0 && res == AI_LGATE_DENY,
		       "h5: env 覆盖仍加 .d/<uid> 段 → 目录缺席 DENY");
		free(out);
		out = NULL;
		unsetenv("AIKERNEL_CONFIRM_DIR");
		setenv("AIKERNEL_CONFIRM_DIR", cbase, 1);
	}

	/* root 扩展：双 uid 夹具 pending_list 双模式 + 代批流转（H-6） */
	if (u == 0) {
		char udir[1200], usub[1300], up[1400];
		char fake[1024];
		const char *tn = "cccc1111cccc1111cccc1111cccc1111";
		char buf[16384];

		/* 夹具按生产形状建全：.d 层 0711 root:root，<uid> 与四个子目录
		 * 0700 65534:65534——root 代批走目录 fd 通道，逐级核形状，
		 * 缺 approved/ 或父层不存在都会整体失败（合并审阅 root 亲跑
		 * 咬出：原夹具只建 pending/，且父层未必存在） */
		ai_lease_confirm_dir_for_uid(65534, udir, sizeof(udir));
		{
			char *dot = strstr(udir, ".d/");

			if (dot) {
				/* "<基>.d/<uid>" → 先建 "<基>.d" */
				snprintf(usub, sizeof(usub), "%.*s",
					 (int)(dot - udir) + 2, udir);
				(void)mkdir(usub, 0711);
				(void)chown(usub, 0, 0);
				(void)chmod(usub, 0711);
			}
		}
		(void)mkdir(udir, 0700);
		(void)chown(udir, 65534, 65534);
		(void)chmod(udir, 0700);
		{
			static const char *subs[] = { "pending", "approved",
						      "consumed", "denied" };
			size_t k;

			for (k = 0; k < 4; k++) {
				snprintf(usub, sizeof(usub), "%s/%s", udir,
					 subs[k]);
				(void)mkdir(usub, 0700);
				(void)chown(usub, 65534, 65534);
				(void)chmod(usub, 0700);
			}
		}
		snprintf(usub, sizeof(usub), "%s/pending", udir);
		snprintf(up, sizeof(up), "%s/%s.json", usub, tn);
		snprintf(fake, sizeof(fake),
			 "{\"nonce\":\"%s\",\"tool\":\"procfs_write_"
			 "telemetry_reset\",\"args_json\":\"{\\\"value\\\":"
			 "\\\"7\\\"}\",\"danger\":\"D2\",\"lease_id\":null,"
			 "\"created_at\":%lld,\"expires_at\":%lld,"
			 "\"uid\":65534}\n", tn, now, now + 300);
		write_mode(up, fake, 0600);
		(void)chown(up, 65534, 65534);
		err[0] = '\0';
		expect(ai_lease_confirm_pending_list(buf, sizeof(buf), err,
						     sizeof(err)) == 0 &&
		       strstr(buf, "65534/") != NULL,
		       "h6: root pending_list 带 <uid>/ 前缀列各用户");
		expect(ai_lease_confirm_approve(tn, 1, "yes", err,
						sizeof(err)) == 0,
		       "h6: root 代批 65534 的 pending 成功");
		snprintf(usub, sizeof(usub), "%s/approved", udir);
		snprintf(up, sizeof(up), "%s/%s.json", usub, tn);
		expect(stat(up, &st) == 0 && st.st_uid == 0 &&
		       (st.st_mode & 0777) == 0640 && st.st_gid == 65534,
		       "h6: 代批产物 0640 root:65534（可读不可改）");
		j = read_file(up);
		expect(j != NULL && strstr(j, "\"uid\":65534") != NULL &&
		       strstr(j, "\"approved_by\":\"root\"") != NULL,
		       "h6: 代批 JSON uid=65534 approved_by=root");
		free(j);
		unlink(up);
		snprintf(usub, sizeof(usub), "%s/pending", udir);
		snprintf(up, sizeof(up), "%s/%s.json", usub, tn);
		unlink(up);
	} else {
		printf("SKIP: h6 root 双 uid 夹具与代批流转（需 root，"
		       "列主会话亲跑清单）\n");
	}

	ai_lease_ctx_reset();
	{
		char cmd[1400];

		snprintf(cmd, sizeof(cmd), "rm -rf '%s'", base);
		if (system(cmd) != 0)
			fprintf(stderr, "cleanup failed\n");
	}

	printf("== test_confirm_store: %d PASS, %d FAIL ==\n", g_pass,
	       g_fail);
	return g_fail ? 1 : 0;
}
