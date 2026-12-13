// SPDX-License-Identifier: GPL-2.0
/*
 * test_lease.c - W74 租约解析 / 存储安全 / scope / D0-D4 / 纯决策矩阵
 *
 * 不依赖网络/内核：全部在 mkdtemp 临时目录内完成；AIKERNEL_TRACE_ENABLED=0。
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

static void skip(const char *what)
{
	printf("SKIP: %s\n", what);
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

static int username(uid_t uid, char *buf, size_t n)
{
	FILE *fp = fopen("/etc/passwd", "r");
	char line[1024];

	if (!fp)
		return -1;
	while (fgets(line, sizeof(line), fp)) {
		char name[128];
		unsigned int u;

		if (sscanf(line, "%127[^:]:%*[^:]:%u:", name, &u) == 2 &&
		    (uid_t)u == uid) {
			snprintf(buf, n, "%s", name);
			fclose(fp);
			return 0;
		}
	}
	fclose(fp);
	return -1;
}

static const char *valid_json =
	"{\n"
	"  \"lease_id\": \"L-20261021-0001\",\n"
	"  \"principal\": \"%s\",\n"
	"  \"subject\": \"root-ai\",\n"
	"  \"scope\": [\"sysadmin\", \"fs:/var:write\", \"netsec:read\"],\n"
	"  \"risk_ceiling\": \"D3\",\n"
	"  \"mission\": \"排查并修复 nginx 启动失败\",\n"
	"  \"issued_at\": \"2026-10-01T09:00:00+08:00\",\n"
	"  \"expires_at\": \"2030-10-21T23:00:00+08:00\",\n"
	"  \"revocable\": true,\n"
	"  \"audit\": \"session-id\",\n"
	"  \"revoked\": false\n"
	"}\n";

/* 原地替换首个 old（new 长度可不同；调用方保证缓冲足够） */
static void replace_inplace(char *s, const char *old, const char *new)
{
	char *p = strstr(s, old);
	size_t ol = strlen(old), nl = strlen(new);

	if (!p)
		return;
	memmove(p + nl, p + ol, strlen(p + ol) + 1);
	memcpy(p, new, nl);
}

static char *make_lease(const char *principal)
{
	size_t n = strlen(valid_json) + strlen(principal) + 64;
	char *s = malloc(n);

	if (!s)
		return NULL;
	snprintf(s, n, valid_json, principal);
	return s;
}

static void make_action(struct ai_lease_action *a, const char *domains,
			const char *target, enum ai_danger d,
			enum ai_tool_risk r, int is_exec)
{
	memset(a, 0, sizeof(*a));
	a->tool = "test_tool";
	a->domain = domains;
	a->target = target;
	a->args_json = "{}";
	a->risk_str = r == AI_RISK_W2 ? "W2" : "W1";
	a->risk = r;
	a->danger = d;
	a->is_exec = is_exec;
}

static void make_ctx(struct ai_lease_ctx *ctx, uid_t uid,
		     const char *principal, const char *scope,
		     enum ai_danger ceiling, long long expires)
{
	memset(ctx, 0, sizeof(*ctx));
	ctx->mode = AI_LEASE_MODE_EXPLICIT;
	ctx->loaded = 1;
	ctx->file_owner = uid;
	snprintf(ctx->lease.lease_id, sizeof(ctx->lease.lease_id),
		 "L-TEST-0001");
	snprintf(ctx->lease.principal, sizeof(ctx->lease.principal), "%s",
		 principal);
	{
		char copy[AI_LEASE_SCOPE_LEN * 2];
		char *p, *tok;

		snprintf(copy, sizeof(copy), "%s", scope);
		p = copy;
		while ((tok = strsep(&p, ",")) != NULL &&
		       ctx->lease.scope_count < AI_LEASE_SCOPE_MAX) {
			if (!tok[0])
				continue;
			snprintf(ctx->lease.scope[ctx->lease.scope_count],
				 sizeof(ctx->lease.scope[0]), "%s", tok);
			ctx->lease.scope_count++;
		}
	}
	ctx->lease.risk_ceiling = ceiling;
	ctx->lease.expires_at = expires;
	ctx->lease.issued_at = expires - 3600;
	ctx->lease.has_issued_at = 1;
	snprintf(ctx->source, sizeof(ctx->source), "test");
}

static void test_parse(const char *me)
{
	struct ai_lease l;
	char err[AI_LEASE_ERR_MAX];
	char *json;
	long long now = 1795000000;	/* 2026-11-16，晚于 issued_at */

	json = make_lease(me);
	memset(&l, 0, sizeof(l));
	err[0] = '\0';
	expect(ai_lease_parse(json, strlen(json), now, &l, err,
			      sizeof(err)) == 0 &&
	       l.scope_count == 3 && l.risk_ceiling == AI_D3 &&
	       l.expires_at > now && strcmp(l.lease_id,
					    "L-20261021-0001") == 0,
	       "parse: 合法租约（3 scope/D3/带时区）");
	free(json);

	json = make_lease(me);
	replace_inplace(json,
		"  \"mission\": \"排查并修复 nginx 启动失败\",\n", "");
	expect(ai_lease_parse(json, strlen(json), now, &l, err,
			      sizeof(err)) != 0,
	       "parse: 缺 mission 拒绝");
	free(json);

	json = make_lease(me);
	replace_inplace(json, "\"risk_ceiling\": \"D3\"",
			"\"risk_ceiling\": \"D9\"");
	expect(ai_lease_parse(json, strlen(json), now, &l, err,
			      sizeof(err)) != 0,
	       "parse: 非法 risk_ceiling 拒绝");
	free(json);

	json = make_lease(me);
	replace_inplace(json, "2030-10-21T23:00:00+08:00",
			"2030-10-21T23:00:00");
	expect(ai_lease_parse(json, strlen(json), now, &l, err,
			      sizeof(err)) != 0,
	       "parse: expires_at 无时区拒绝");
	free(json);

	json = make_lease(me);
	replace_inplace(json, "2026-10-01T09:00:00+08:00",
			"2031-10-21T09:00:00+08:00");
	expect(ai_lease_parse(json, strlen(json), now, &l, err,
			      sizeof(err)) != 0,
	       "parse: issued_at 在未来（>60s）拒绝");
	free(json);

	json = make_lease(me);
	replace_inplace(json,
		"[\"sysadmin\", \"fs:/var:write\", \"netsec:read\"]", "[]");
	expect(ai_lease_parse(json, strlen(json), now, &l, err,
			      sizeof(err)) != 0,
	       "parse: scope 数组为空拒绝");
	free(json);

	json = make_lease(me);
	replace_inplace(json, "\"revocable\": true,",
			"\"revocable\": true,\n"
			"  \"unknown_field\": {\"x\": [1,2,3]},");
	expect(ai_lease_parse(json, strlen(json), now, &l, err,
			      sizeof(err)) == 0,
	       "parse: 未知字段忽略（向前兼容）");
	free(json);

	{
		long long t1, t2;

		expect(ai_lease_parse_time("2026-10-21T09:00:00+08:00", &t1) == 0
		       && ai_lease_parse_time("2026-10-21T01:00:00Z", &t2) == 0
		       && t1 == t2,
		       "time: +08:00 与 Z 表示同一时刻");
		expect(ai_lease_parse_time("2026-10-21T09:00:00", &t1) != 0,
		       "time: 无时区拒绝");
	}
}

static void test_ids(void)
{
	expect(ai_lease_id_valid("L-20261021-0001"), "id: 合法");
	expect(!ai_lease_id_valid("../etc/passwd"), "id: ../ 拒绝");
	expect(!ai_lease_id_valid("/etc/passwd"), "id: 绝对路径拒绝");
	expect(!ai_lease_id_valid(".."), "id: .. 拒绝");
	expect(!ai_lease_id_valid(""), "id: 空拒绝");
	expect(!ai_lease_id_valid("a/b"), "id: 含 / 拒绝");
	{
		char ctl[8] = "ab\ncd";

		expect(!ai_lease_id_valid(ctl), "id: 控制字符拒绝");
	}
	{
		char big[80];

		memset(big, 'a', sizeof(big));
		big[sizeof(big) - 1] = '\0';
		expect(!ai_lease_id_valid(big), "id: 超长拒绝");
	}
}

static enum ai_danger cls(const char *tool, const char *risk,
			  const char *args)
{
	char *target = NULL;
	const char *why = NULL;
	enum ai_danger d = ai_danger_classify(tool, "sysadmin", risk, args,
					      &target, &why);

	free(target);
	return d;
}

static void test_danger_rules(void)
{
	/* W81 V3.1：网络规则下发/确认/回滚必须 D3（显式授权），
	 * 只读的编译与规则集摘要保持 D0。 */
	expect(cls("nft_intent_apply", "W2", "{}") == AI_D3,
	       "danger: nft_intent_apply 下发 → D3");
	expect(cls("nft_intent_confirm", "W2",
		   "{\"action\":\"confirm\"}") == AI_D3,
	       "danger: nft_intent_confirm 确认/回滚 → D3");
	expect(cls("nft_intent_compile", "R", "{}") == AI_D0,
	       "danger: nft_intent_compile 只读 → D0");
	expect(cls("nft_ruleset_summarize", "R", "{}") == AI_D0,
	       "danger: nft_ruleset_summarize 只读 → D0");
	/* W82 V5.1/V5.2：USB 身份只读 D0；绑定/解绑写驱动表 → D3；
	 * 按快照恢复收敛为 D2（W2 默认）。 */
	expect(cls("dev_list", "R", "{}") == AI_D0,
	       "danger: dev_list 只读 → D0");
	expect(cls("dev_identify", "R", "{\"device\":\"1-1\"}") == AI_D0,
	       "danger: dev_identify 只读 → D0");
	expect(cls("dev_bind", "W2", "{\"device\":\"1-1\"}") == AI_D3,
	       "danger: dev_bind 驱动绑定 → D3");
	expect(cls("dev_restore", "W2", "{\"device\":\"1-1\"}") == AI_D2,
	       "danger: dev_restore 按快照恢复 → D2");
	/* W82 V5.3/V5.4：四级递进适配同样会写驱动绑定表 → D3；
	 * dev_task 只做任务控制（status/cancel/log），定为 D1。 */
	expect(cls("dev_adapt", "W2", "{\"device\":\"1-1\",\"driver\":\"usbhid\"}")
		       == AI_D3,
	       "danger: dev_adapt 四级递进适配 → D3");
	expect(cls("dev_task", "W1", "{\"action\":\"status\"}") == AI_D1,
	       "danger: dev_task 任务控制 → D1");
	expect(cls("net_hit_watch", "W1", "{\"action\":\"status\"}") == AI_D0,
	       "danger: net_hit_watch status 只读 → D0");
	expect(cls("net_hit_watch", "W1",
		   "{\"action\":\"start\",\"level\":\"alert\"}") == AI_D1,
	       "danger: net_hit_watch start alert 只审计 → D1");
	expect(cls("net_hit_watch", "W1",
		   "{\"action\": \"start\", \"level\": \"escalate\", "
		   "\"escalate_src\": \"10.0.0.0/8\"}") == AI_D3,
	       "danger: net_hit_watch start escalate → D3");
	expect(cls("net_hit_watch", "W1",
		   "{\"action\":\"start\",\"level\":\"degrade\"}") == AI_D3,
	       "danger: net_hit_watch start degrade → D3");
	expect(cls("net_hit_watch", "W1", "{\"action\":\"start\"}") == AI_D1,
	       "danger: net_hit_watch start 默认 alert → D1");
	expect(cls("net_hit_watch", "W1", "{\"action\":\"stop\"}") == AI_D1,
	       "danger: net_hit_watch stop 清理 → D1");
	expect(cls("net_hit_policy", "W1", "{\"action\":\"get\"}") == AI_D0,
	       "danger: net_hit_policy get 只读 → D0");
	expect(cls("net_hit_policy", "W1",
		   "{\"action\":\"set\",\"threshold\":3}") == AI_D1,
	       "danger: net_hit_policy set 阈值 → D1");

	expect(cls("exec_run", "W2",
		   "{\"command\":\"date\",\"args\":[\"-s\",\"2026-01-01\"]}")
	       == AI_D3, "danger: date -s → D3");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"date\",\"args\":[\"--set=2026-01-01\"]}")
	       == AI_D3, "danger: date --set= → D3");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"date\",\"args\":[\"202601010000\"]}")
	       == AI_D3, "danger: date 位置参数 → D3");
	expect(cls("exec_run", "R",
		   "{\"command\":\"date\",\"args\":[\"+%s\"]}") == AI_D0,
	       "danger: date +format 只读 → D0");
	expect(cls("exec_run", "R",
		   "{\"command\":\"date\",\"args\":[\"-d\",\"2026-01-01\"]}")
	       == AI_D0, "danger: date -d 只读 → D0");

	expect(cls("exec_run", "R",
		   "{\"command\":\"hostname\",\"args\":[]}") == AI_D0,
	       "danger: hostname 无参只读 → D0");
	expect(cls("exec_run", "R",
		   "{\"command\":\"hostname\",\"args\":[\"-f\"]}") == AI_D0,
	       "danger: hostname -f 只读 → D0");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"hostname\",\"args\":[\"-F\",\"/tmp/x\"]}")
	       == AI_D3, "danger: hostname -F → D3");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"hostname\",\"args\":[\"newname\"]}")
	       == AI_D3, "danger: hostname 位置参数 → D3");

	expect(cls("exec_run", "R",
		   "{\"command\":\"dmesg\",\"args\":[]}") == AI_D0,
	       "danger: dmesg 只读 → D0");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"dmesg\",\"args\":[\"-c\"]}") == AI_D3,
	       "danger: dmesg -c → D3");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"dmesg\",\"args\":[\"-n\",\"3\"]}") == AI_D3,
	       "danger: dmesg -n → D3");

	expect(cls("exec_run", "R",
		   "{\"command\":\"smartctl\",\"args\":[\"-a\",\"/dev/sda\"]}")
	       == AI_D0, "danger: smartctl -a 只读 → D0");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"smartctl\",\"args\":[\"-t\",\"short\",\"/dev/sda\"]}")
	       == AI_D3, "danger: smartctl -t → D3");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"smartctl\",\"args\":[\"-s\",\"on\",\"/dev/sda\"]}")
	       == AI_D3, "danger: smartctl -s → D3");

	expect(cls("exec_run", "R",
		   "{\"command\":\"ss\",\"args\":[\"-tlnp\"]}") == AI_D0,
	       "danger: ss 只读 → D0");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"ss\",\"args\":[\"-K\"]}") == AI_D3,
	       "danger: ss -K → D3");
	expect(cls("exec_run", "W2",
		   "{\"command\":\"ss\",\"args\":[\"-K\",\"dst\",\"1.2.3.4\"]}")
	       == AI_D3, "danger: ss -K dst → D3");

	/* effective risk=R 但工具名/命令命中 D3/D4 仍必须升级 */
	expect(cls("netlink_act_sec_seccomp", "R", "{}") == AI_D4,
	       "danger: synthetic R + netlink_act_sec_seccomp → D4");
	expect(cls("exec_run", "R",
		   "{\"command\":\"systemctl\",\"args\":[\"status\",\"nginx\"]}")
	       == AI_D0, "danger: systemctl status + R → D0");
	expect(cls("exec_run", "R",
		   "{\"command\":\"systemctl\",\"args\":[\"restart\",\"nginx\"]}")
	       == AI_D3, "danger: systemctl restart + R → D3");

	/* SSH 私钥/认证配置 */
	expect(cls("exec_run", "W1",
		   "{\"command\":\"tee\",\"args\":[\"/root/.ssh/id_ed25519\"]}")
	       == AI_D4, "danger: tee SSH 私钥 → D4");
	expect(cls("exec_run", "W1",
		   "{\"command\":\"tee\",\"args\":[\"/etc/pam.d/x\"]}")
	       == AI_D4, "danger: tee /etc/pam.d → D4");
	expect(cls("exec_run", "W1",
		   "{\"command\":\"tee\",\"args\":[\"/etc/ssh/sshd_config\"]}")
	       == AI_D4, "danger: tee sshd_config → D4");
	expect(cls("exec_run", "W1",
		   "{\"command\":\"tee\",\"args\":[\"/root/.ssh/known_hosts\"]}")
	       != AI_D4, "danger: known_hosts 不升 D4");
	expect(cls("exec_run", "R",
		   "{\"command\":\"cat\",\"args\":[\"/root/.ssh/id_ed25519\"]}")
	       == AI_D0, "danger: 读 SSH 私钥仍 D0（全知）");
}

static void test_d4_nonroot(void)
{
	struct ai_lease_ctx ctx;
	struct ai_lease_action a;
	struct ai_lease_verdict v;
	long long now = (long long)time(NULL);

	if (getuid() == 0) {
		skip("decision: D4 + 非 root（当前即 root）");
		return;
	}
	memset(&ctx, 0, sizeof(ctx));
	ctx.mode = AI_LEASE_MODE_NONE;
	make_action(&a, "sysadmin", NULL, AI_D4, AI_RISK_W1, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "d4_requires_root") == 0,
	       "decision: D4 + 非 root → d4_requires_root");
}

static void test_io(const char *base, const char *me)
{
	char dir[512], path[640], err[AI_LEASE_ERR_MAX];
	struct ai_lease l;
	uid_t owner = 0;
	long long now = (long long)time(NULL);
	char *json;

	snprintf(dir, sizeof(dir), "%s/store", base);
	mkdir(dir, 0700);
	setenv("AIKERNEL_LEASE_DIR", dir, 1);
	json = make_lease(me);
	snprintf(path, sizeof(path), "%s/L-20261021-0001.json", dir);
	write_mode(path, json, 0600);
	err[0] = '\0';
	expect(ai_lease_load(dir, "L-20261021-0001", getuid(), now, &l,
			     &owner, err, sizeof(err)) == 0 &&
	       owner == getuid(),
	       "io: 0600/属主正确加载成功");

	chmod(path, 0644);
	expect(ai_lease_load(dir, "L-20261021-0001", getuid(), now, &l,
			     &owner, err, sizeof(err)) != 0,
	       "io: 文件 0644 拒绝");
	chmod(path, 0600);

	{
		char linkp[640];

		snprintf(linkp, sizeof(linkp), "%s/L-link.json", dir);
		unlink(linkp);
		if (symlink(path, linkp) == 0) {
			expect(ai_lease_load(dir, "L-link", getuid(), now, &l,
					     &owner, err,
					     sizeof(err)) != 0,
			       "io: 符号链接租约文件拒绝");
			unlink(linkp);
		}
	}

	chmod(dir, 0755);
	expect(ai_lease_load(dir, "L-20261021-0001", getuid(), now, &l,
			     &owner, err, sizeof(err)) != 0,
	       "io: 目录 0755 拒绝");
	chmod(dir, 0700);

	{
		char marker[640];

		snprintf(marker, sizeof(marker), "%s/L-20261021-0001.revoked",
			 dir);
		write_mode(marker, "{\"revoked\":true}\n", 0600);
		expect(ai_lease_load(dir, "L-20261021-0001", getuid(), now, &l,
				     &owner, err, sizeof(err)) != 0,
		       "io: .revoked 标记优先拒绝");
		unlink(marker);
	}

	/* 过期 */
	{
		char exp[640];

		snprintf(exp, sizeof(exp), "%s/L-expired.json", dir);
		json = make_lease(me);
		{
			char *p = strstr(json, "2030-10-21T23:00:00+08:00");

			if (p)
				memcpy(p, "2020-10-21T23:00:00+08:00", 25);
		}
		write_mode(exp, json, 0600);
		free(json);
		json = NULL;
		expect(ai_lease_load(dir, "L-expired", getuid(), now, &l,
				     &owner, err, sizeof(err)) != 0,
		       "io: 过期租约拒绝");
	}

	/* root principal + 非 root uid（跨用户） */
	{
		char rp[640];
		char *rootjson = make_lease("root");

		snprintf(rp, sizeof(rp), "%s/L-root.json", dir);
		write_mode(rp, rootjson, 0600);
		free(rootjson);
		if (getuid() != 0)
			expect(ai_lease_load(dir, "L-root", getuid(), now, &l,
					     &owner, err,
					     sizeof(err)) != 0,
			       "io: root 租约 + 非 root uid 拒绝");
		else
			skip("io: root principal 非 0 uid（当前即 root）");
	}

	/* 属主错误：仅在 root 下可安全 chown */
	if (getuid() == 0) {
		if (chown(path, 65534, 65534) != 0)
			fprintf(stderr, "chown 65534 failed: %s\n",
				strerror(errno));
		expect(ai_lease_load(dir, "L-20261021-0001", getuid(), now, &l,
				     &owner, err, sizeof(err)) != 0,
		       "io: 文件属主错误拒绝");
		if (chown(path, 0, 0) != 0)
			fprintf(stderr, "chown 0 failed: %s\n",
				strerror(errno));
	} else {
		skip("io: 文件属主错误（非 root 无法 chown；实现按 st_uid 校验）");
	}

	free(json);
}

static void test_issue_revoke(const char *base, const char *me)
{
	char dir[512], rdir[1024], err[AI_LEASE_ERR_MAX], id[AI_LEASE_ID_MAX];
	char path[640];
	struct ai_lease l;
	uid_t owner = 0;

	snprintf(dir, sizeof(dir), "%s/issue", base);
	setenv("AIKERNEL_LEASE_DIR", dir, 1);
	err[0] = '\0';
	id[0] = '\0';
	expect(ai_lease_issue("fs:/tmp:write,sysadmin", "D2", "w74 selftest",
			      600, getuid(), id, sizeof(id), path,
			      sizeof(path), err, sizeof(err)) == 0 &&
	       ai_lease_id_valid(id),
	       "issue: 生成合法租约并原子落盘");
	/* CON-02(h)：签发落点按调用 uid 解析（env 覆盖加 .d/<uid> 段），
	 * load 用解析后的目录 */
	ai_lease_store_dir(rdir, sizeof(rdir));
	expect(strstr(rdir, dir) == rdir,
	       "issue: 解析目录在覆盖基下");
	expect(ai_lease_load(rdir, id, getuid(), (long long)time(NULL), &l,
			     &owner, err, sizeof(err)) == 0 &&
	       l.risk_ceiling == AI_D2 && l.scope_count == 2,
	       "issue: 落盘后可加载且字段一致");
	expect(ai_lease_revoke(id, getuid(), err, sizeof(err)) == 0,
	       "revoke: 写撤销标记");
	expect(ai_lease_load(rdir, id, getuid(), (long long)time(NULL), &l,
			     &owner, err, sizeof(err)) != 0,
	       "revoke: 撤销后拒绝加载");
	(void)me;
}

static void test_scope_decide(const char *me)
{
	struct ai_lease_ctx ctx;
	struct ai_lease_action a;
	struct ai_lease_verdict v;
	long long now = (long long)time(NULL);
	long long exp = now + 3600;

	/* 精确域 / 路径边界 / write 覆盖 exec */
	make_ctx(&ctx, getuid(), me, "fs:/var:write", AI_D3, exp);
	make_action(&a, "fs,sysadmin", "/var/log/nginx/error.log", AI_D2,
		    AI_RISK_W2, 1);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW
	       && strcmp(v.reason, "lease_allow") == 0,
	       "scope: fs:/var:write 覆盖 /var/log（边界前缀）+ 多域命中");

	make_action(&a, "fs", "/various/x", AI_D2, AI_RISK_W2, 1);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "lease_scope_denied") == 0,
	       "scope: /var 不匹配 /various（边界前缀）");

	make_action(&a, "netsec", "/etc/x", AI_D1, AI_RISK_W1, 0);
	make_ctx(&ctx, getuid(), me, "netsec:read", AI_D3, exp);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY,
	       "scope: access=read 只允许 D0（D1 拒绝）");

	make_ctx(&ctx, getuid(), me, "netsec:read", AI_D3, exp);
	make_action(&a, "netsec", NULL, AI_D0, AI_RISK_W1, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "scope: access=read 允许 D0");

	/* ceiling */
	make_ctx(&ctx, getuid(), me, "sysadmin", AI_D2, exp);
	make_action(&a, "sysadmin", NULL, AI_D3, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "lease_ceiling_denied") == 0,
	       "ceiling: D2 租约遇到 D3 拒绝");

	/* D4 永不由租约自动放行：D3 ceiling → CONFIRM_D4（新口径）。
	 * D4 只能由 root 确认，纯函数测试用 uid 0 + root principal。 */
	make_ctx(&ctx, 0, "root", "netsec,sysadmin", AI_D3, exp);
	ctx.file_owner = 0;
	make_action(&a, "netsec", NULL, AI_D4, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, 0, &a, now, &v) ==
	       AI_LEASE_CONFIRM_D4,
	       "ceiling: D3 租约遇到 D4 只升级人工 D4（不自动放行）");

	/* 撤销优先 */
	make_ctx(&ctx, getuid(), me, "sysadmin", AI_D3, exp);
	ctx.lease.revoked = 1;
	make_action(&a, "sysadmin", NULL, AI_D2, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "lease_revoked") == 0,
	       "decision: revoked D2 拒绝");
	make_action(&a, "sysadmin", NULL, AI_D0, AI_RISK_W1, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "decision: revoked 不阻断 D0 读");

	/* 过期 */
	make_ctx(&ctx, getuid(), me, "sysadmin", AI_D3, now - 1);
	make_action(&a, "sysadmin", NULL, AI_D1, AI_RISK_W1, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "lease_expired") == 0,
	       "decision: 过期 D1 拒绝");
	make_action(&a, "sysadmin", NULL, AI_D0, AI_RISK_W1, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "decision: 过期不阻断 D0 读");

	/* 跨用户 principal */
	make_ctx(&ctx, getuid(), "someone-else", "sysadmin", AI_D3, exp);
	make_action(&a, "sysadmin", NULL, AI_D2, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "lease_principal_mismatch") == 0,
	       "decision: 跨用户 principal 拒绝");

	/* plan 优先 */
	make_ctx(&ctx, getuid(), me, "sysadmin", AI_D3, exp);
	make_action(&a, "sysadmin", NULL, AI_D1, AI_RISK_W1, 0);
	a.plan_mode = 1;
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "plan_read_only") == 0,
	       "decision: plan 拒绝 D1（租约不能绕过）");
	make_action(&a, "sysadmin", NULL, AI_D0, AI_RISK_W1, 0);
	a.plan_mode = 1;
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "decision: plan 允许 D0");

	/* worker */
	make_ctx(&ctx, getuid(), me, "sandbox", AI_D3, exp);
	make_action(&a, "sandbox", NULL, AI_D2, AI_RISK_W2, 1);
	a.worker = 1;
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_DENY
	       && strcmp(v.reason, "sandbox_child_d2") == 0,
	       "decision: worker + 父租约 D2 仍拒绝");
	make_action(&a, "sandbox", NULL, AI_D1, AI_RISK_W1, 1);
	a.worker = 1;
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "decision: worker D1 放行");
}

static void test_decision_matrix(const char *me)
{
	struct ai_lease_ctx ctx;
	struct ai_lease_action a;
	struct ai_lease_verdict v;
	long long now = (long long)time(NULL);
	long long exp = now + 3600;
	enum ai_danger d;

	/* NONE */
	memset(&ctx, 0, sizeof(ctx));
	ctx.mode = AI_LEASE_MODE_NONE;
	for (d = AI_D0; d <= AI_D4; d++) {
		enum ai_lease_decision want;

		if (d == AI_D0 || d == AI_D1)
			want = AI_LEASE_ALLOW;
		else if (d == AI_D4)
			want = AI_LEASE_CONFIRM_D4;
		else
			want = AI_LEASE_CONFIRM;
		make_action(&a, "sysadmin", NULL, d,
			    d >= AI_D2 ? AI_RISK_W2 : AI_RISK_W1, 0);
		/* D4 只能由 root 确认；矩阵用 uid 0 模拟 root AI 进程 */
		expect(ai_lease_decide(&ctx, d == AI_D4 ? 0 : getuid(), &a,
				       now, &v) == want,
		       d == AI_D0 ? "matrix NONE D0 ALLOW" :
		       d == AI_D1 ? "matrix NONE D1 ALLOW" :
		       d == AI_D2 ? "matrix NONE D2 CONFIRM" :
		       d == AI_D3 ? "matrix NONE D3 CONFIRM" :
				    "matrix NONE D4 CONFIRM_D4");
	}

	/* EPHEMERAL */
	memset(&ctx, 0, sizeof(ctx));
	ctx.mode = AI_LEASE_MODE_EPHEMERAL;
	ctx.loaded = 1;
	snprintf(ctx.lease.lease_id, sizeof(ctx.lease.lease_id),
		 "L-EPHEMERAL-test");
	snprintf(ctx.lease.scope[0], sizeof(ctx.lease.scope[0]), "*");
	ctx.lease.scope_count = 1;
	ctx.lease.risk_ceiling = AI_D2;
	ctx.lease.expires_at = exp;
	make_action(&a, "sysadmin", NULL, AI_D2, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW
	       && strcmp(v.confirmation, "ephemeral") == 0,
	       "matrix EPHEMERAL D2 ALLOW（-y 短租约）");
	make_action(&a, "sysadmin", NULL, AI_D3, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) ==
	       AI_LEASE_CONFIRM,
	       "matrix EPHEMERAL D3 CONFIRM");
	make_action(&a, "sysadmin", NULL, AI_D4, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, 0, &a, now, &v) ==
	       AI_LEASE_CONFIRM_D4,
	       "matrix EPHEMERAL D4 CONFIRM_D4（root）");
	/* ephemeral 过期 → 回落 NONE 语义（D1 自动，D2/D3 确认，D4 强确认） */
	ctx.lease.expires_at = now - 1;
	make_action(&a, "sysadmin", NULL, AI_D0, AI_RISK_W1, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "matrix EPHEMERAL 过期 D0 ALLOW");
	make_action(&a, "sysadmin", NULL, AI_D1, AI_RISK_W1, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW
	       && strcmp(v.reason, "ephemeral_expired") == 0,
	       "matrix EPHEMERAL 过期 D1 ALLOW（回落 NONE）");
	make_action(&a, "sysadmin", NULL, AI_D2, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) ==
	       AI_LEASE_CONFIRM && strcmp(v.reason, "ephemeral_expired") == 0,
	       "matrix EPHEMERAL 过期 D2 CONFIRM");
	make_action(&a, "sysadmin", NULL, AI_D3, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) ==
	       AI_LEASE_CONFIRM,
	       "matrix EPHEMERAL 过期 D3 CONFIRM");
	make_action(&a, "sysadmin", NULL, AI_D4, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, 0, &a, now, &v) ==
	       AI_LEASE_CONFIRM_D4,
	       "matrix EPHEMERAL 过期 D4 CONFIRM_D4（root）");

	/* EXPLICIT D3 */
	make_ctx(&ctx, getuid(), me, "sysadmin,netsec", AI_D3, exp);
	make_action(&a, "sysadmin", NULL, AI_D3, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "matrix EXPLICIT D3 lease + D3 ALLOW");
	make_action(&a, "sysadmin", NULL, AI_D2, AI_RISK_W2, 0);
	expect(ai_lease_decide(&ctx, getuid(), &a, now, &v) == AI_LEASE_ALLOW,
	       "matrix EXPLICIT D3 lease + D2 ALLOW");
}

static void test_protected(void)
{
	expect(ai_lease_path_protected("/var/lib/aikernel/leases/x"),
	       "protected: /var/lib/aikernel/**");
	expect(ai_lease_path_protected("/run/aikernel/confirm/pending/x"),
	       "protected: /run/aikernel/**");
	expect(!ai_lease_path_protected("/var/lib/aikernelx"),
	       "protected: 前缀边界（aikernelx 不保护）");
	expect(ai_lease_path_protected("../var/lib/aikernel/leases/x"),
	       "protected: 相对 + .. 按受保护处理");
}

/* ===== CON-02(h)：按用户隔离存储 ===== */

/* ".d/<uid>" 解析：uid==0 全局、uid>0 加段、env 覆盖同规则、尾斜杠剥离 */
static void test_resolution(void)
{
	char b1[600], b2[600], s1[600];
	uid_t u = getuid();

	setenv("AIKERNEL_LEASE_DIR", "/tmp/hz-lease-base", 1);
	setenv("AIKERNEL_CONFIRM_DIR", "/tmp/hz-confirm-base", 1);
	ai_lease_store_dir_for_uid(0, b1, sizeof(b1));
	expect(strcmp(b1, "/tmp/hz-lease-base") == 0,
	       "resolve: uid==0 → 全局根");
	ai_lease_store_dir_for_uid(1234, b2, sizeof(b2));
	expect(strcmp(b2, "/tmp/hz-lease-base.d/1234") == 0,
	       "resolve: 租约 uid>0 → <基>.d/<uid>");
	ai_lease_confirm_dir_for_uid(1234, b2, sizeof(b2));
	expect(strcmp(b2, "/tmp/hz-confirm-base.d/1234") == 0,
	       "resolve: 确认 uid>0 → <基>.d/<uid>");
	ai_lease_confirm_subdir_for_uid(1234, "pending", s1, sizeof(s1));
	expect(strcmp(s1, "/tmp/hz-confirm-base.d/1234/pending") == 0,
	       "resolve: confirm 子目录完整路径");
	setenv("AIKERNEL_LEASE_DIR", "/tmp/hz-slash/", 1);
	ai_lease_store_dir_for_uid(77, b1, sizeof(b1));
	expect(strcmp(b1, "/tmp/hz-slash.d/77") == 0,
	       "resolve: 基尾 '/' 剥离");
	ai_lease_store_dir(b1, sizeof(b1));
	if (u != 0)
		expect(strstr(b1, ".d/") != NULL,
		       "resolve: 当前 uid（非 root）自动带 .d 段");
	else
		expect(strstr(b1, ".d/") == NULL,
		       "resolve: root 当前目录为全局根");
	(void)b2;
}

/* 主组独占守卫（AIKERNEL_PASSWD 桩；生产读真 passwd） */
static void test_gid_guard(void)
{
	char pf[600], dir[512], err[AI_LEASE_ERR_MAX];
	FILE *fp;
	uid_t u = getuid();
	struct ai_lease items[4];
	int n = 0;

	snprintf(pf, sizeof(pf), "/tmp/hz-passwd-exclusive");
	fp = fopen(pf, "w");
	if (fp) {
		fprintf(fp, "me:x:%u:5555::/tmp:/bin/sh\n", (unsigned)u);
		fclose(fp);
	}
	setenv("AIKERNEL_PASSWD", pf, 1);
	expect(ai_lease_gid_exclusive(u) == 1, "gid-guard: 独占主组 → 1");

	snprintf(pf, sizeof(pf), "/tmp/hz-passwd-shared");
	fp = fopen(pf, "w");
	if (fp) {
		fprintf(fp, "me:x:%u:5555::/tmp:/bin/sh\n", (unsigned)u);
		fprintf(fp, "other:x:2222:5555::/tmp:/bin/sh\n");
		fclose(fp);
	}
	setenv("AIKERNEL_PASSWD", pf, 1);
	expect(ai_lease_gid_exclusive(u) == 0, "gid-guard: 共享主组 → 0");
	snprintf(dir, sizeof(dir), "/tmp/hz-listbase-%u", (unsigned)u);
	setenv("AIKERNEL_LEASE_DIR", dir, 1);
	err[0] = '\0';
	if (getuid() == 0) {
		/* root 走全局存储面，不受主组守卫约束：本条只对非 root 成立 */
		printf("SKIP: gid-guard: 共享组 store_list 人话 fail-closed"
		       "（当前即 root）\n");
	} else {
		expect(ai_lease_store_list(items, 4, &n, err, sizeof(err)) ==
		       -1 && strstr(err, "主组共享") != NULL,
		       "gid-guard: 共享组 store_list 人话 fail-closed");
	}

	snprintf(pf, sizeof(pf), "/tmp/hz-passwd-missing");
	fp = fopen(pf, "w");
	if (fp) {
		fprintf(fp, "someone:x:9999:5555::/tmp:/bin/sh\n");
		fclose(fp);
	}
	setenv("AIKERNEL_PASSWD", pf, 1);
	expect(ai_lease_gid_exclusive(u) == 0,
	       "gid-guard: 号缺失 → 0（fail-closed）");
	unsetenv("AIKERNEL_PASSWD");
	expect(ai_lease_gid_exclusive(u) == 1,
	       "gid-guard: 真 passwd 当前用户独占");
}

/*
 * 信任形状接受/拒绝矩阵。
 * 非 root（env 覆盖）：兼容形状过；0644/符号链接/宽目录拒；无 env 的
 *   生产形状下同一夹具被拒（fail-closed 等价今天"加载不了"）。
 * root：生产严格形状（父 0711 root + 目录 0750 root:目标主组 + 文件
 *   0640 root:目标主组）过；gid 不符拒；用户自植 0600 属主文件拒；
 *   父层 0700 拒；符号链接目录拒。
 */
static void test_trust_matrix(const char *base, const char *me)
{
	char tmdir[600], dir[700], path[820], err[AI_LEASE_ERR_MAX];
	struct ai_lease l;
	uid_t owner = 0;
	long long now = (long long)time(NULL);
	char *json = make_lease(me);

	snprintf(tmdir, sizeof(tmdir), "%s/tm", base);
	(void)tmdir;

	/* 兼容形状（env 覆盖 + 非 root 夹具） */
	snprintf(dir, sizeof(dir), "%s/store", base);
	mkdir(dir, 0700);
	setenv("AIKERNEL_LEASE_DIR", dir, 1);
	snprintf(path, sizeof(path), "%s/L-TM1.json", dir);
	write_mode(path, json, 0600);
	err[0] = '\0';
	expect(ai_lease_load(dir, "L-TM1", getuid(), now, &l, &owner,
			     err, sizeof(err)) == 0,
	       "trust: env 覆盖下兼容形状（0700/0600 属主=自己）过");
	{
		char rdir[1024];

		ai_lease_store_dir(rdir, sizeof(rdir));
		expect(strstr(rdir, ".d/") != NULL || getuid() == 0,
		       "trust: 兼容夹具落在 .d/<uid> 段下");
	}
	chmod(path, 0644);
	expect(ai_lease_load(dir, "L-TM1", getuid(), now, &l, &owner,
			     err, sizeof(err)) != 0,
	       "trust: 文件 0644 拒");
	chmod(path, 0600);
	{
		char linkp[820];

		snprintf(linkp, sizeof(linkp), "%s/L-TM2.json", dir);
		unlink(linkp);
		if (symlink(path, linkp) == 0) {
			expect(ai_lease_load(dir, "L-TM2", getuid(), now, &l,
					     &owner, err,
					     sizeof(err)) != 0,
			       "trust: 符号链接租约文件拒");
			unlink(linkp);
		}
	}
	chmod(dir, 0755);
	expect(ai_lease_load(dir, "L-TM1", getuid(), now, &l, &owner,
			     err, sizeof(err)) != 0,
	       "trust: 目录 0755 拒");
	chmod(dir, 0700);

	/* 生产形状（无 env）：非 root 夹具被拒（等价今天的 fail-closed）；
	 * root 下构建严格形状矩阵 */
	unsetenv("AIKERNEL_LEASE_DIR");
	if (getuid() != 0) {
		expect(ai_lease_load(dir, "L-TM1", getuid(), now, &l,
				     &owner, err, sizeof(err)) != 0,
		       "trust: 生产形状（无 env）拒用户属主夹具");
	} else {
		char pdir[1024], udir[1200], upath[1400];
		/* 主组独占判定读 passwd：常见系统里 nogroup(65534) 是好几个
		 * 系统账号的主组，按设计不独占，该 uid 的租约面停用（合并
		 * 审阅 root 亲跑咬出）。本块只验存储形状，把判定用的 passwd
		 * 钉成只含 nobody 一行的夹具；块末还原。 */
		{
			char pfile[1200];
			FILE *pf;

			snprintf(pfile, sizeof(pfile), "%s/prod.passwd", base);
			pf = fopen(pfile, "w");
			if (pf) {
				fprintf(pf, "nobody:x:65534:65534:nobody:"
					"/nonexistent:/usr/sbin/nologin\n");
				fclose(pf);
			}
			setenv("AIKERNEL_PASSWD", pfile, 1);
		}
		char marker[1400];
		struct stat st;

		/* 严格形状：父 0711 root + dir 0750 root:65534 主组 + 文件
		 * 0640 root:65534（65534=nogroup，pgid 匹配） */
		snprintf(pdir, sizeof(pdir), "%s/prod.d", base);
		mkdir(pdir, 0711);
		chown(pdir, 0, 0);
		chmod(pdir, 0711);
		snprintf(udir, sizeof(udir), "%s/65534", pdir);
		mkdir(udir, 0750);
		chown(udir, 0, 65534);
		chmod(udir, 0750);
		{
			char *rj = make_lease("nobody");

			snprintf(upath, sizeof(upath), "%s/L-P1.json", udir);
			write_mode(upath, rj, 0640);
			free(rj);
		}
		chown(upath, 0, 65534);
		chmod(upath, 0640);
		err[0] = '\0';
		expect(ai_lease_load(udir, "L-P1", 65534, now, &l, &owner,
				     err, sizeof(err)) == 0,
		       "trust: 生产严格形状（0711/0750/0640 root:主组）过");
		chmod(upath, 0600);
		chown(upath, 65534, 65534);
		expect(ai_lease_load(udir, "L-P1", 65534, now, &l, &owner,
				     err, sizeof(err)) != 0,
		       "trust: 用户自植 0600 属主文件拒（自签不可能）");
		chown(upath, 0, 65534);
		chmod(upath, 0640);
		chmod(upath, 0644);
		expect(ai_lease_load(udir, "L-P1", 65534, now, &l, &owner,
				     err, sizeof(err)) != 0,
		       "trust: 0644 拒");
		chmod(upath, 0640);
		chown(upath, 0, 0);
		expect(ai_lease_load(udir, "L-P1", 65534, now, &l, &owner,
				     err, sizeof(err)) != 0,
		       "trust: 0640 但 gid 不符拒");
		chown(upath, 0, 65534);
		{
			char lp[1400];

			snprintf(lp, sizeof(lp), "%s/L-P2.json", udir);
			unlink(lp);
			if (symlink(upath, lp) == 0) {
				expect(ai_lease_load(udir, "L-P2", 65534,
						     now, &l, &owner, err,
						     sizeof(err)) != 0,
				       "trust: 符号链接拒");
				unlink(lp);
			}
		}
		chmod(udir, 0700);
		expect(ai_lease_load(udir, "L-P1", 65534, now, &l, &owner,
				     err, sizeof(err)) != 0,
		       "trust: 目录 0700 拒（须 0750 root:主组）");
		chmod(udir, 0750);
		chmod(pdir, 0700);
		expect(ai_lease_load(udir, "L-P1", 65534, now, &l, &owner,
				     err, sizeof(err)) != 0,
		       "trust: 父层 0700 拒（须 0711 root）");
		chmod(pdir, 0711);
		/* 撤销标记在用户目录内同样生效 */
		snprintf(marker, sizeof(marker), "%s/L-P1.revoked", udir);
		write_mode(marker, "{}\n", 0640);
		chown(marker, 0, 65534);
		expect(ai_lease_load(udir, "L-P1", 65534, now, &l, &owner,
				     err, sizeof(err)) != 0,
		       "trust: .revoked 标记优先拒");
		unlink(marker);
		unsetenv("AIKERNEL_PASSWD");
		(void)st;
	}
	/* 恢复 env 供后续用例 */
	setenv("AIKERNEL_LEASE_DIR", dir, 1);
	(void)json;
	free(json);
}

/* GC helper：过期 pending/denied 物理删除，未过期保留 */
static void test_gc(void)
{
	char cbase[600], pdir[940], path[1024];
	long long now = (long long)time(NULL);
	uid_t u = getuid();
	char mk[1100];

	snprintf(cbase, sizeof(cbase), "/tmp/hz-gc-%u", (unsigned)u);
	/* 先设 env 再解析（解析读 env）；落点与存储解析同一函数
	 * （uid==0 全局 / uid>0 .d/<uid>） */
	setenv("AIKERNEL_CONFIRM_DIR", cbase, 1);
	ai_lease_confirm_subdir_for_uid(u, "pending", pdir, sizeof(pdir));
	snprintf(mk, sizeof(mk), "mkdir -p -m 0700 '%s'", pdir);
	if (system(mk) != 0) {
		expect(0, "gc: 夹具目录创建");
		return;
	}
	snprintf(path, sizeof(path), "%s/expired1.json", pdir);
	{
		char j[256];

		snprintf(j, sizeof(j),
			 "{\"nonce\":\"expired1\",\"tool\":\"t\","
			 "\"args_json\":\"{}\",\"danger\":\"D1\","
			 "\"created_at\":%lld,\"expires_at\":%lld,"
			 "\"uid\":%u}\n", now - 600, now - 10,
			 (unsigned)u);
		write_mode(path, j, 0600);
	}
	snprintf(path, sizeof(path), "%s/valid1.json", pdir);
	{
		char j[256];

		snprintf(j, sizeof(j),
			 "{\"nonce\":\"valid1\",\"tool\":\"t\","
			 "\"args_json\":\"{}\",\"danger\":\"D1\","
			 "\"created_at\":%lld,\"expires_at\":%lld,"
			 "\"uid\":%u}\n", now, now + 300, (unsigned)u);
		write_mode(path, j, 0600);
	}
	{
		char vpath[1024], epath[1024];
		int removed;

		snprintf(vpath, sizeof(vpath), "%s/valid1.json", pdir);
		snprintf(epath, sizeof(epath), "%s/expired1.json", pdir);
		removed = ai_lease_confirm_gc(u, now, NULL, 0);
		expect(removed >= 1, "gc: 至少清 1 条过期 pending");
		expect(access(vpath, F_OK) == 0, "gc: 未过期 pending 保留");
		expect(access(epath, F_OK) != 0,
		       "gc: 过期 pending 物理删除");
	}
}

/* 本人读面：list 只见自己解析目录（env 桩；root 双模式聚合在 root 跑） */
static void test_list_self(const char *base, const char *me)
{
	char dir[600], rdir[1024], err[AI_LEASE_ERR_MAX];
	char path[1120];
	struct ai_lease items[8];
	int n = 0, i, found = 0;

	snprintf(dir, sizeof(dir), "%s/self", base);
	setenv("AIKERNEL_LEASE_DIR", dir, 1);
	ai_lease_store_dir(rdir, sizeof(rdir));
	{
		char mk[1200];

		snprintf(mk, sizeof(mk), "mkdir -p -m 0700 '%s'", rdir);
		if (system(mk) != 0) {
			expect(0, "list-self: 夹具目录创建");
			return;
		}
	}
	{
		char *json = make_lease(me);

		snprintf(path, sizeof(path), "%s/L-SELF1.json", rdir);
		write_mode(path, json, 0600);
		free(json);
	}
	err[0] = '\0';
	expect(ai_lease_store_list(items, 8, &n, err, sizeof(err)) == 0,
	       "list-self: 本人列出自己目录");
	for (i = 0; i < n; i++)
		/* JSON 内的 lease_id 来自夹具（L-20261021-0001） */
		if (strcmp(items[i].lease_id, "L-20261021-0001") == 0)
			found = 1;
	expect(found, "list-self: 自签租约可见");
	(void)err;
}

/* ===== 长基根（511 字节）下 .d/<uid> 拼装完整（真截断风险回归） =====
 * store_base_clean 只剥尾斜杠、把基根钳到 511；<基>.d 最坏 513、
 * <基>.d/<uid> 最坏 533——512 的局部量会把尾段截掉，而截断后的 dir
 * 恰为基根原名：签发会把租约静默落进共享基根，而不是按 uid 隔离
 * 的 .d/<uid> 段。非 root + AIKERNEL_LEASE_DIR 覆盖是仓里既定的
 * 测试面：断言签发落点与解析目录都带完整段。 */
static void test_store_longbase(const char *base)
{
	char lb[600], expdir[700], rdir[1024], err[AI_LEASE_ERR_MAX];
	char id[AI_LEASE_ID_MAX], out_path[900];
	struct ai_lease l;
	uid_t owner = 0;
	size_t n;

	/* 基根恰 511 字节，末段带标记（填充目录由签发路径的 mkdirs 建） */
	snprintf(lb, sizeof(lb), "%s/lb", base);
	while ((n = strlen(lb)) < 494) {
		char seg[24];

		snprintf(seg, sizeof(seg), "/%016lx", (unsigned long)n);
		strncat(lb, seg, sizeof(lb) - strlen(lb) - 1);
	}
	while (strlen(lb) < 502)
		strncat(lb, "a", sizeof(lb) - strlen(lb) - 1);
	strncat(lb, "/lmtail9z", sizeof(lb) - strlen(lb) - 1);
	expect(strlen(lb) == 511, "longbase: 基根恰为 511 字节");

	setenv("AIKERNEL_LEASE_DIR", lb, 1);
	ai_lease_store_dir(rdir, sizeof(rdir));
	snprintf(expdir, sizeof(expdir), "%s.d/%u", lb, (unsigned)getuid());
	expect(strcmp(rdir, expdir) == 0,
	       "longbase: 解析目录恰为 <基>.d/<uid>（拼装完整）");

	err[0] = id[0] = out_path[0] = 0;
	expect(ai_lease_issue("fs:/tmp:write", "D2", "longbase", 600,
			      getuid(), id, sizeof(id), out_path,
			      sizeof(out_path), err, sizeof(err)) == 0,
	       "longbase: 511 字节基根下签发成功");
	expect(strstr(out_path, ".d/") != NULL &&
	       strncmp(out_path, lb, strlen(lb)) == 0 &&
	       strstr(out_path, "lmtail9z") != NULL,
	       "longbase: 租约落点带完整 .d/<uid> 段（基根尾段未截）");
	err[0] = 0;
	expect(ai_lease_load(rdir, id, getuid(), (long long)time(NULL),
			     &l, &owner, err, sizeof(err)) == 0,
	       "longbase: 解析目录（<基>.d/<uid>）能读回租约");
	unsetenv("AIKERNEL_LEASE_DIR");
}

int main(void)
{
	char base[] = "/tmp/w74leaseXXXXXX";
	char me[128] = "";
	char home[600], pol[600], cfile[700];
	FILE *fp;

	if (!mkdtemp(base)) {
		perror("mkdtemp");
		return 2;
	}
	if (username(getuid(), me, sizeof(me)) != 0)
		snprintf(me, sizeof(me), "uid%u", (unsigned)getuid());

	snprintf(home, sizeof(home), "%s/home", base);
	mkdir(home, 0700);
	setenv("HOME", home, 1);
	setenv("AIKERNEL_TRACE_ENABLED", "0", 1);

	snprintf(pol, sizeof(pol), "%s/policy.conf", base);
	fp = fopen(pol, "w");
	if (!fp) {
		perror("policy.conf");
		return 2;
	}
	fprintf(fp, "[root]\nmode = privileged\n[default]\nmode = privileged\n");
	fclose(fp);
	setenv("AIKERNEL_POLICY", pol, 1);
	ai_policy_init(NULL);

	printf("== test_lease (uid=%u user=%s) ==\n", (unsigned)getuid(), me);
	test_parse(me);
	test_ids();
	test_danger_rules();
	test_d4_nonroot();
	test_io(base, me);
	test_issue_revoke(base, me);
	test_scope_decide(me);
	test_decision_matrix(me);
	test_protected();
	test_resolution();
	test_gid_guard();
	test_trust_matrix(base, me);
	test_gc();
	test_list_self(base, me);
	test_store_longbase(base);

	/* 清理 */
	snprintf(cfile, sizeof(cfile), "rm -rf '%s'", base);
	if (system(cfile) != 0)
		fprintf(stderr, "cleanup failed: %s\n", cfile);

	printf("== test_lease: %d PASS, %d FAIL ==\n", g_pass, g_fail);
	return g_fail ? 1 : 0;
}
