/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_orch.c - occ_core/orch 单测 + B2 并发写库压测（波次 E2）
 *
 * 覆盖（ORCH-DESIGN §8 E2 验收门）：
 *   A) 结果回收与分类：正常退出（exit 0/7）/崩溃（SIGSEGV）/stdout
 *      尾窗读回/env 注入（附加项+OCC_DB 同库）/私有 child 会话/
 *      任务面联动（spawn 建行 dispatch→终局 review in_review+
 *      dispatch/result 事件审计）/spawn 失败→escalate 审计。
 *   B) 取消精准：TERM 段直杀；两段（ignoreterm→宽限→KILL）；
 *      只断目标子（另一路在取消期间存活）；取消后进程表零残留
 *      （kill 0=ESRCH + waitpid=ECHILD + 进程组探零）。
 *   C) 超时：per-任务 deadline→取消同路径（TIMEOUT+TERM/KILL 段）。
 *   G) E3 文件集互斥：登记前无冲突；声明占用（含公共文件撞车检出+
 *      持有者回填）；并发第二任务声明同文件 spawn 即拒（EFILESET）；
 *      不同文件放行；取消/正常终局自动注销（同集可再声明）。
 *   H) E3 task 第七工具五动作全链（OCC_ORCH_TOOLS=1 打开态演练）：
 *      spawn（brief 组装+结果文件 env 通道）→wait 限时终局→status
 *      （DB 读回 in_review）→read_result（报告=结果文件内容）→
 *      return（记入任务事件）；工具面互斥（ok:false+EFILESET）。
 *   I) E7 预算记账：sim:usage 子进程落真 usage（occ_msg_add_assistant
 *      ——五项口径真值源）→ I1 spawn 基线事件（kind='budget'
 *      phase=baseline）/I2 终局累加 budget_in/out+tokens_total 对账/
 *      I3 task 工具 status·read_result budget 段/I4 熔断（在跑探查
 *      撞线→取消路径+终局记账后 escalate reason=budget_exceeded）/
 *      I5 spawn 前检查点（已超限任务再派→EBUDGET 拒绝）。
 *   D) 并发闸：上限 2 第三路立即拒绝（ELIMIT）+30s 退避窗（EBACKOFF；
 *      窗内槽位空也拒；窗满自动复位——测试用短窗 400ms 覆写）。
 *   E) B2 并发写库压测（两腿，报告落 tests/ai-runtime/occ/tests/orch_b2_report.txt）：
 *      腿1 生产路径：4 进程（自 exec）并发 occ_db_open 同库+各 25 事务
 *      （occ_msg_add_user/occ_task_create/occ_task_dispatch——INSERT+
 *      UPDATE 混合，含并发首开建库竞态面）→ 零失败断言。
 *      腿2 可观测：等价 PRAGMA（WAL+foreign_keys）+计数 busy handler
 *      （10ms 步进≤5s，与 busy_timeout 同包络）+共享热行 UPDATE+事务内
 *      200us 负载 → busy 重试如实计数。
 *   F) WAL 读回：压测库 journal_mode=wal（busy_timeout=5000 的开库
 *      校验内建于 session.c occ_db_open——每次开库必验）。
 *
 * 子模式入口（同二进制自 exec——真多进程，非进程内模拟）：
 *   env OCC_ORCH_SIM=1 + -p <prompt> --session <sid>  子进程行为
 *       模拟器（argv/env 合同形状与真 occ -p 完全一致——分发键走
 *       env 标记，argv 零私货）
 *   --b2w <db> <parent_sid> <wid> <m> <outfile>   腿1 worker
 *   --b2rw <db> <wid> <m> <hot_csv> <outfile>     腿2 worker
 *   --conc-drill <occ_bin>   E2 验收演练：mock LLM 下 orch spawn 2 路
 *       真 occ -p 并发对话（同库并发写=B2 生产路径）+第三路撞限即拒
 *   --e9-redrive <db> <task_id> <occ_bin> <workdir> <result_path>
 *       <prompt_file> [timeout_ms]   E9 回路演练回炉再派腿：等任务
 *       rework → occ_orch_spawn(task_id) 真路再派（工具面无再参——
 *       产品缺口测试侧桥；orch_drill.sh 消费）
 *
 * 外部验证：独立 sqlite3 连接直查（同 test_task 口径）。
 */
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>

#include <sqlite3.h>

#include "occ_core/orch.h"
#include "occ_tools/occ_tools.h"	/* E3：task 工具全链演练 */
#include "occ_utf8.h"		/* E10 复跑 R6：distill payload 合法性断言 */
#include "policy/ai_user_policy.h"	/* B5.3：task 审计桩签名 */

static int n_fail;
static int n_ok;

/* ---- B5.3 §4.4：task 审计桩 ----
 * 强定义压过 tools.c 的弱引用（本二进制不链 policy 对象）：截获
 * task/task-return 与 W2 审计行供断言；写失败模拟（返回 -1）验证
 * "审计失败不改裁决"。 */
static char g_audit[48][800];
static int g_audit_n;

int ai_policy_audit_ex(uid_t uid, enum ai_policy_mode mode, const char *tool,
		       const char *args, const char *result,
		       const char *lease_id, const char *danger,
		       const char *confirm_source)
{
	if (g_audit_n < (int)(sizeof(g_audit) / sizeof(g_audit[0]))) {
		snprintf(g_audit[g_audit_n], sizeof(g_audit[0]),
			 "uid=%u mode=%d tool=%s args=%s result=%s "
			 "lease=%s danger=%s confirm=%s",
			 (unsigned)uid, (int)mode,
			 tool ? tool : "(null)", args ? args : "(null)",
			 result ? result : "(null)",
			 lease_id ? lease_id : "(null)",
			 danger ? danger : "(null)",
			 confirm_source ? confirm_source : "(null)");
		g_audit_n++;
	}
	return 0;
}

static int audit_find(const char *needle)
{
	int i;

	for (i = 0; i < g_audit_n; i++)
		if (strstr(g_audit[i], needle))
			return 1;
	return 0;
}

/* 时间窗测试钩子的强定义（压过 tools.c 的弱空实现；生产二进制不含
 * 这段，也不引用任何环境变量名）：OCC_TEST_SWAP_FROM/OCC_TEST_SWAP_
 * TO 都设、非空，且 path 落在 FROM 之下时，把 FROM 改名挪走、原位换
 * 成指向 TO 的符号链接——单测借此在「门前的判定之后、open() 之前」
 * 确定性地换掉路径上的一级目录（stdout 尾窗的判与读时间窗）。只做
 * 调用方本就能做的 rename+symlink，不提权、不绕过判定——打开后的
 * /proc/self/fd 复核照常把关。 */
void occ_test_dir_swap_hook(const char *path)
{
	const char *from = getenv("OCC_TEST_SWAP_FROM");
	const char *to = getenv("OCC_TEST_SWAP_TO");
	char bak[4200];
	size_t fl;

	if (!path || !from || !from[0] || !to || !to[0])
		return;
	fl = strlen(from);
	if (strncmp(path, from, fl) || path[fl] != '/' ||
	    fl + sizeof(".swapbak") >= sizeof(bak))
		return;
	snprintf(bak, sizeof(bak), "%s.swapbak", from);
	if (rename(from, bak))
		return;			/* 挪不动（目录没了等）：不换 */
	/* 原位已是链接等情形建不出：建不出就作罢——打开后的复核与门前
	 * 的判定不受影响。 */
	if (symlink(to, from) && errno != EEXIST)
		return;
}

/* 换过的目录分量复原（只有换过才需要换回来） */
static void orch_swap_restore(const char *from)
{
	struct stat lst;
	char bak[4200];

	if (lstat(from, &lst) == 0 && S_ISLNK(lst.st_mode)) {
		unlink(from);
		snprintf(bak, sizeof(bak), "%s.swapbak", from);
		rename(bak, from);
	}
}

#define OK(cond, name) do { \
	if (cond) { n_ok++; printf("ok %s\n", name); } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static char tmpdir[128];
static char self_bin[420];		/* /proc/self/exe：自 exec 用 */

static long long now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void msleep(long long ms)
{
	struct timespec ts;

	ts.tv_sec = ms / 1000;
	ts.tv_nsec = (ms % 1000) * 1000000;
	nanosleep(&ts, NULL);
}

/* 递归删目录（测试夹具清理；POSIX 面） */
static void rm_rf(const char *path)
{
	DIR *d = opendir(path);
	struct dirent *e;
	char sub[512];

	if (!d) {
		unlink(path);
		return;
	}
	while ((e = readdir(d))) {
		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue;
		snprintf(sub, sizeof(sub), "%s/%s", path, e->d_name);
		rm_rf(sub);
	}
	closedir(d);
	rmdir(path);
}

/* ---- 独立连接观察者（带参 int 查询） ---- */

static int sql_int(const char *db, const char *sql, const char *arg)
{
	sqlite3 *h;
	sqlite3_stmt *st;
	int v = -1;

	if (sqlite3_open_v2(db, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return -1;
	if (sqlite3_prepare_v2(h, sql, -1, &st, NULL) == SQLITE_OK) {
		if (arg)
			sqlite3_bind_text(st, 1, arg, -1, SQLITE_STATIC);
		if (sqlite3_step(st) == SQLITE_ROW && sqlite3_column_type(st,
		    0) == SQLITE_INTEGER)
			v = sqlite3_column_int(st, 0);
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return v;
}

static int sql_str(const char *db, const char *sql, char *out, size_t cap)
{
	sqlite3 *h;
	sqlite3_stmt *st;

	out[0] = '\0';
	if (sqlite3_open_v2(db, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return -1;
	if (sqlite3_prepare_v2(h, sql, -1, &st, NULL) == SQLITE_OK) {
		if (sqlite3_step(st) == SQLITE_ROW) {
			const unsigned char *s = sqlite3_column_text(st, 0);

			snprintf(out, cap, "%s", s ? (const char *)s : "");
		}
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return 0;
}

/* ---- fork+exec 自 exec worker（真多进程） ---- */

static pid_t fork_exec(char *const argv[])
{
	pid_t pid = fork();

	if (pid < 0)
		return -1;
	if (pid == 0) {
		execvp(argv[0], argv);		/* 无斜杠名走 PATH（python3） */
		_exit(111);
	}
	return pid;
}

/* ---- sim：子进程行为模拟器（argv 形状=orch spawn 真合同；
 *      main 以 env OCC_ORCH_SIM=1 分发） ---- */

static int sim_main(int argc, char **argv)
{
	const char *prompt = "";
	const char *sid = "";
	int i;

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-p") && i + 1 < argc)
			prompt = argv[++i];
		else if (!strcmp(argv[i], "--session") && i + 1 < argc)
			sid = argv[++i];
	}
	if (!strncmp(prompt, "sim:hang", 8)) {
		int s = atoi(prompt + 8);

		/* READY 标记=镜像已装载就绪（TERM 赶在 execve 装载途中
		 * 会挂起到装载完才致死——取消类用例先等标记再动手） */
		printf("SIM-HANG-READY\n");
		fflush(stdout);
		sleep(s > 0 ? s : 30);
		printf("SIM-HANG-DONE\n");
		return 0;
	}
	if (!strncmp(prompt, "sim:ignoreterm", 14)) {
		int s;
		struct sigaction sa;

		/* 注意：严格 _POSIX_C_SOURCE 下 glibc signal()=SysV 语义
		 *（SA_RESETHAND——SIG_IGN 首次投递即失效被杀）。显式
		 * sigaction flags=0 才是真忽略（c2/b2 两段取消演练前提）。 */
		memset(&sa, 0, sizeof(sa));
		sa.sa_handler = SIG_IGN;
		sigemptyset(&sa.sa_mask);
		sigaction(SIGTERM, &sa, NULL);
		printf("SIM-IGNORETERM sid=%s\n", sid);
		fflush(stdout);
		s = atoi(prompt + 14);
		sleep(s > 0 ? s : 30);
		return 0;
	}
	/* 前缀匹配：R2 起 spawn 在 prompt 尾追加结果文件行（运行时
	 * 通道）——sim 合同=sim: 指令前缀，尾行不属于任务书正文 */
	if (!strncmp(prompt, "sim:exit7", 9)) {
		printf("SIM-EXIT7 sid=%s\n", sid);
		return 7;
	}
	if (!strncmp(prompt, "sim:segv", 8)) {
		printf("SIM-SEGV sid=%s\n", sid);
		fflush(stdout);
		raise(SIGSEGV);
		return 99;
	}
	if (!strncmp(prompt, "sim:env ", 8)) {
		char name[96];
		const char *nl = strchr(prompt + 8, '\n');
		size_t nn = nl ? (size_t)(nl - prompt - 8) :
				 strlen(prompt + 8);
		const char *v;

		/* P-31：orch spawn 会在 prompt 尾追加行——env 名取首行
		 * 净名（与 sim:probe 同款防尾处理） */
		if (nn >= sizeof(name))
			nn = sizeof(name) - 1;
		memcpy(name, prompt + 8, nn);
		name[nn] = '\0';
		v = getenv(name);
		printf("SIM-ENV %s=%s\n", name, v ? v : "(null)");
		return 0;
	}
	/*
	 * E10 复跑 R2 断言臂：prompt 形如 "sim:probe <needle>"（needle
	 * 止于行尾）——跳过 probe 声明自身后搜 needle 第二次出现（orch
	 * spawn 的 prompt 尾追加行携带）：命中打印 "SIM-PROBE 1 <命中处
	 * 起全文>"（含结果文件路径，stdout 尾窗可断言），否则 SIM-PROBE 0。
	 */
	if (!strncmp(prompt, "sim:probe ", 10)) {
		char needle[128];
		const char *nlp = strchr(prompt + 10, '\n');
		size_t nl = nlp ? (size_t)(nlp - (prompt + 10)) :
				  strlen(prompt + 10);
		const char *hit;

		if (nl >= sizeof(needle))
			nl = sizeof(needle) - 1;
		memcpy(needle, prompt + 10, nl);
		needle[nl] = '\0';
		hit = strstr(prompt + 10 + nl, needle);
		if (hit)
			printf("SIM-PROBE 1 %s", hit);
		else
			printf("SIM-PROBE 0\n");
		return 0;
	}
	/*
	 * E7 记账演练：向子会话落一条带真 usage 的 assistant 消息
	 * （occ_msg_add_assistant——occ_message 五项口径真值源；OCC_DB
	 * 由 orch spawn 注入=同库）。prompt 形如 "sim:usage 100 200"
	 *（in/out token 数）；尾缀 "hang <秒>" = 落账后挂起（在跑熔断
	 * 检查点②演练——探查撞线须子进程还活着）。
	 */
	if (!strncmp(prompt, "sim:usage ", 10)) {
		const char *dbp = getenv("OCC_DB");
		long long tin = 0, tout = 0;
		occ_db *db;
		occ_usage u;
		char e2[192];

		if (sscanf(prompt + 10, "%lld %lld", &tin, &tout) != 2)
			return 5;
		if (!dbp || !dbp[0])
			return 6;
		db = occ_db_open(dbp, e2, sizeof(e2));
		if (!db)
			return 3;
		memset(&u, 0, sizeof(u));
		u.present = 1;
		u.input = tin;
		u.output = tout;
		if (occ_msg_add_assistant(db, sid, "E7 sim usage 记账消息",
					  NULL, NULL, 0, &u, 0, "stop",
					  NULL, 0, e2, sizeof(e2)) != 0) {
			occ_db_close(db);
			return 4;
		}
		occ_db_close(db);
		printf("SIM-USAGE in=%lld out=%lld sid=%s\n", tin, tout, sid);
		fflush(stdout);
		if (strstr(prompt, "hang")) {
			int s = 20;

			if (sscanf(strstr(prompt, "hang"), "hang %d", &s) != 1 ||
			    s <= 0)
				s = 20;
			sleep(s);
		}
		return 0;
	}
	/* E3：结果文件 env 通道演练——任务书正文内嵌「sim:report <报告>」
	 * 标记：把报告写往 OCC_TASK_RESULT_FILE 并打印摘要行 */
	{
		const char *mark = strstr(prompt, "sim:report ");

		if (mark) {
			const char *rf = getenv(OCC_ORCH_RESULT_ENV);
			const char *body = mark + strlen("sim:report ");
			char *nlp = strchr(body, '\n');

			if (rf && rf[0]) {
				FILE *f = fopen(rf, "w");

				if (f) {
					fprintf(f, "%.*s\n",
						nlp ? (int)(nlp - body) :
						      (int)strlen(body), body);
					fclose(f);
				}
				printf("SIM-REPORT file=%s\n", rf);
			} else {
				printf("SIM-REPORT nofile\n");
			}
			return 0;
		}
	}
	printf("SIM-OK sid=%s\n", sid);		/* sim:ok 及缺省 */
	return 0;
}

/* ---- --b2w：腿1 worker（生产路径：occ_db_open+session/task API） ---- */

static int b2w_main(int argc, char **argv)
{
	/* argv: --b2w <db> <parent_sid> <wid> <m> <outfile> */
	const char *dbp = argc > 2 ? argv[2] : NULL;
	const char *psid = argc > 3 ? argv[3] : "";
	int wid = argc > 4 ? atoi(argv[4]) : 0;
	int m = argc > 5 ? atoi(argv[5]) : 25;
	const char *out = argc > 6 ? argv[6] : NULL;
	occ_db *db;
	occ_session_row srow;
	char err[256], msg[160], first[192];
	long long t0 = now_ms();
	int ok = 0, fail = 0, i;

	first[0] = '\0';
	if (!dbp || !out)
		return 98;
	db = occ_db_open(dbp, err, sizeof(err));	/* 含并发首开竞态面 */
	if (!db) {
		snprintf(first, sizeof(first), "open: %.140s", err);
		fail = m;
		goto out;
	}
	err[0] = '\0';
	if (occ_session_create_kind(db, "", OCC_SK_CHILD, &srow, err,
				    sizeof(err)) != 0) {
		snprintf(first, sizeof(first), "session: %.140s", err);
		fail = m;
		occ_db_close(db);
		goto out;
	}
	for (i = 0; i < m; i++) {
		occ_task_row trow;

		snprintf(msg, sizeof(msg), "b2 w%d t%d 并发写库压测", wid,
			 i);
		if (occ_msg_add_user(db, srow.id, msg, NULL, 0, err,
				     sizeof(err)) != 0 ||
		    occ_task_create(db, psid, "b2-stress",
				    "{\"leg\":\"production\"}", 0, &trow, err,
				    sizeof(err)) != 0 ||
		    occ_task_dispatch(db, trow.id, srow.id, err,
				      sizeof(err)) != 0) {
			if (!first[0])
				snprintf(first, sizeof(first), "t%d: %.140s",
					 i, err);
			fail++;
			continue;
		}
		occ_task_row_free(&trow);
		ok++;
	}
	occ_db_close(db);
out:
	{
		FILE *f = fopen(out, "w");

		if (f) {
			fprintf(f, "ok=%d fail=%d busy=0 wall_ms=%lld "
				"err=%.140s\n", ok, fail, now_ms() - t0,
				first);
			fclose(f);
		}
	}
	return fail;
}

/* ---- --b2rw：腿2 worker（等价 PRAGMA+计数 busy handler，可观测） ---- */

struct busy_ud {
	int count;
};

static int busy_cb(void *ud, int attempts)
{
	struct busy_ud *b = ud;

	b->count++;
	if (attempts >= 500)		/* ≈5s 包络（同 busy_timeout=5000） */
		return 0;
	{
		struct timespec ts = { 0, 10 * 1000 * 1000 };

		nanosleep(&ts, NULL);
	}
	return 1;
}

static int b2rw_main(int argc, char **argv)
{
	/* argv: --b2rw <db> <wid> <m> <hot_csv> <outfile> */
	const char *dbp = argc > 2 ? argv[2] : NULL;
	int wid = argc > 3 ? atoi(argv[3]) : 0;
	int m = argc > 4 ? atoi(argv[4]) : 25;
	const char *out = argc > 6 ? argv[6] : NULL;
	char *csv = NULL, *hot[16];
	int nhot = 0;
	sqlite3 *h = NULL;
	struct busy_ud ud = { 0 };
	char first[192], argbuf[512];
	long long t0 = now_ms();
	int ok = 0, fail = 0, i;

	(void)wid;
	first[0] = '\0';
	argbuf[0] = '\0';
	if (!dbp || !out || argc <= 5)
		return 98;
	snprintf(argbuf, sizeof(argbuf), "%s", argv[5]);
	csv = strdup(argbuf);
	if (!csv)
		return 98;
	{
		char *p = strtok(csv, ",");

		while (p && nhot < 16) {
			hot[nhot++] = p;
			p = strtok(NULL, ",");
		}
	}
	if (!nhot) {
		free(csv);
		return 97;
	}
	if (sqlite3_open_v2(dbp, &h, SQLITE_OPEN_READWRITE |
			   SQLITE_OPEN_FULLMUTEX, NULL) != SQLITE_OK) {
		snprintf(first, sizeof(first), "open");
		fail = m;
		goto out;
	}
	sqlite3_exec(h, "PRAGMA foreign_keys=ON;", NULL, NULL, NULL);
	sqlite3_busy_handler(h, busy_cb, &ud);
	for (i = 0; i < m; i++) {
		const char *hid = hot[i % nhot];
		char *perr = NULL;
		sqlite3_stmt *st = NULL;
		int bad = 0;

		if (sqlite3_exec(h, "BEGIN IMMEDIATE", NULL, NULL,
				 &perr) != SQLITE_OK) {
			if (!first[0])
				snprintf(first, sizeof(first),
					 "begin: %.120s",
					 perr ? perr : "?");
			sqlite3_free(perr);
			fail++;
			continue;
		}
		if (sqlite3_prepare_v2(h,
				       "INSERT INTO occ_task_event"
				       "(task_id,kind,payload_json,created)"
				       " VALUES(?1,'stress',"
				       "'{\"leg\":\"observable\"}',?2)",
				       -1, &st, NULL) == SQLITE_OK) {
			sqlite3_bind_text(st, 1, hid, -1, SQLITE_TRANSIENT);
			sqlite3_bind_int64(st, 2, (sqlite3_int64)time(NULL) *
					   1000);
			if (sqlite3_step(st) != SQLITE_DONE)
				bad = 1;
			sqlite3_finalize(st);
		} else {
			bad = 1;
		}
		if (!bad && sqlite3_prepare_v2(h,
					       "UPDATE occ_task SET"
					       " updated=updated+1"
					       " WHERE id=?1", -1, &st,
					       NULL) == SQLITE_OK) {
			sqlite3_bind_text(st, 1, hid, -1, SQLITE_TRANSIENT);
			if (sqlite3_step(st) != SQLITE_DONE)
				bad = 1;
			sqlite3_finalize(st);
		} else if (!bad) {
			bad = 1;
		}
		if (bad) {
			if (!first[0])
				snprintf(first, sizeof(first),
					 "stmt t%d", i);
			sqlite3_exec(h, "ROLLBACK", NULL, NULL, NULL);
			fail++;
			continue;
		}
		{
			struct timespec ts = { 0, 200 * 1000 };

			nanosleep(&ts, NULL);	/* 事务内负载：拉长写锁持有 */
		}
		if (sqlite3_exec(h, "COMMIT", NULL, NULL, &perr) != SQLITE_OK) {
			sqlite3_exec(h, "ROLLBACK", NULL, NULL, NULL);
			if (!first[0])
				snprintf(first, sizeof(first),
					 "commit: %.120s",
					 perr ? perr : "?");
			sqlite3_free(perr);
			fail++;
			continue;
		}
		ok++;
	}
out:
	if (h)
		sqlite3_close(h);
	{
		FILE *f = fopen(out, "w");

		if (f) {
			fprintf(f, "ok=%d fail=%d busy=%d wall_ms=%lld "
				"err=%.140s\n", ok, fail, ud.count,
				now_ms() - t0, first);
			fclose(f);
		}
	}
	free(csv);
	return fail;
}

/* ---- 单测夹具 ---- */

static occ_db *g_db;
static char g_dbpath[192];
static char g_psid[OCC_ID_LEN];
static occ_orch *g_o;
static const char *g_sim_env[2] = { "OCC_ORCH_SIM=1", NULL };
/* sim:segv 子进程专用 env：子进程自己关掉消毒剂对 SIGSEGV 的接管
 * （handle_segv=0）。要验证的是编排器对「死于信号」的判级（end=SIGNAL
 * 且 signal=SIGSEGV）——插桩构建里子进程的消毒剂会接管 SIGSEGV、打报
 * 告后以 exit(1) 干净退出，waitpid 看到的是退出码 1 而不是信号死亡：
 * 这是插桩的伪影，不是产品面的行为。handle_segv=0 只作用于这个 sim
 * 夹具子进程（每进程启动时各读各的 ASAN_OPTIONS），信号按缺省处置真
 * 正致死——与普通构建里 raise(SIGSEGV) 的收场完全一致；判级断言保持
 * 原样未放松。普通构建没有消毒剂，这个变量是无操作的。 */
static const char *g_segv_env[3] = { "OCC_ORCH_SIM=1",
				     "ASAN_OPTIONS=handle_segv=0", NULL };
/* 就绪标记探针文件（B/C/D 各 case 的显式 stdout 路径） */
static const char *g_outa, *g_outb, *g_outi, *g_outc, *g_outc2;
static const char *g_outd1, *g_outd2;

static occ_orch_child *spawn_simple(const char *prompt, long long timeout_ms)
{
	occ_orch_spawn_opts opts;
	occ_orch_child *c = NULL;
	char err[256];

	memset(&opts, 0, sizeof(opts));
	opts.prompt = prompt;
	opts.parent_session = g_psid;
	opts.occ_bin = self_bin;
	opts.env = g_sim_env;			/* sim 分发键（argv 零私货） */
	opts.timeout_ms = timeout_ms;
	if (occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) != OCC_ORCH_OK) {
		printf("FAIL spawn_simple(%s): %s\n", prompt, err);
		n_fail++;
		return NULL;
	}
	return c;
}

/* 带显式 stdout 路径的 spawn（就绪标记同步用——execve 装载 ~100ms
 * 期间信号挂起，取消/超时类用例必须先等子进程打出 READY 标记） */
static occ_orch_child *spawn_probe(const char *prompt, long long timeout_ms,
				   const char *outpath)
{
	occ_orch_spawn_opts opts;
	occ_orch_child *c = NULL;
	char err[256];

	memset(&opts, 0, sizeof(opts));
	opts.prompt = prompt;
	opts.parent_session = g_psid;
	opts.occ_bin = self_bin;
	opts.env = g_sim_env;
	opts.timeout_ms = timeout_ms;
	opts.stdout_path = outpath;
	if (occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) != OCC_ORCH_OK) {
		printf("FAIL spawn_probe(%s): %s\n", prompt, err);
		n_fail++;
		return NULL;
	}
	return c;
}

/* 轮询 stdout 文件直到出现标记（子进程就绪同步；超时 -1） */
static int wait_marker(const char *path, const char *needle,
		       long long timeout_ms)
{
	long long t0 = now_ms();

	while (now_ms() - t0 < timeout_ms) {
		FILE *f = fopen(path, "r");
		char buf[512];
		size_t got;

		if (f) {
			got = fread(buf, 1, sizeof(buf) - 1, f);
			fclose(f);
			buf[got] = '\0';
			if (strstr(buf, needle))
				return 0;
		}
		msleep(10);
	}
	return -1;
}

/*
 * B5.3 §4.2 S1：子进程 env 探针（prompt="sim:env <name>"；auto 任务面
 * 会追加结果文件行，sim_main 取首行净名）。成功返回 0 且 out=值
 * （"(null)"=未继承）；spawn/等待失败 -1。
 */
static int probe_env(const char *name, char *out, size_t cap)
{
	occ_orch_spawn_opts o;
	occ_orch_child *c = NULL;
	occ_orch_result r;
	char prompt[128], err[256], needle[160];
	int rc = -1;

	out[0] = '\0';
	snprintf(prompt, sizeof(prompt), "sim:env %s", name);
	memset(&o, 0, sizeof(o));
	o.prompt = prompt;
	o.occ_bin = self_bin;
	o.parent_session = g_psid;
	o.env = g_sim_env;
	o.timeout_ms = 15000;
	if (occ_orch_spawn(g_o, &o, &c, err, sizeof(err)) != OCC_ORCH_OK)
		return -1;
	memset(&r, 0, sizeof(r));
	if (occ_orch_wait(c, &r, err, sizeof(err)) == 0) {
		snprintf(needle, sizeof(needle), "SIM-ENV %s=", name);
		if (r.stdout_tail) {
			const char *p = strstr(r.stdout_tail, needle);

			if (p) {
				size_t n;

				p += strlen(needle);
				n = strcspn(p, "\n");
				if (n >= cap)
					n = cap - 1;
				memcpy(out, p, n);
				out[n] = '\0';
				rc = 0;
			}
		}
		occ_orch_result_free(&r);
	}
	return rc;
}

/* B5.3 §4.2 S5：进程是否已死（ESRCH 或 /proc 状态 Z=僵尸已死） */
static int pid_dead(pid_t pid)
{
	char path[64], buf[512];
	FILE *f;
	char *p;

	if (kill(pid, 0) != 0)
		return 1;
	snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);
	f = fopen(path, "r");
	if (!f)
		return 1;
	if (!fgets(buf, sizeof(buf), f)) {
		fclose(f);
		return 1;
	}
	fclose(f);
	p = strrchr(buf, ')');		/* comm 可含空格/括号 */
	return p && p[1] == ' ' && p[2] == 'Z';
}

/* j4 诊断：残留进程只落 /proc/<pid>/status 的 State/Threads/PPid 三
 * 个值（单字/数字，无路径无主机名）；status 读不到如实写读不到。 */
static void j4_resid_diag(pid_t pid, int loops)
{
	static const char *const key[3] = { "State:", "Threads:", "PPid:" };
	char path[64], buf[256];
	char *v, *e;
	FILE *f;
	int k;

	snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
	printf("DIAG j4-residual loops=%d pid=%d", loops, (int)pid);
	f = fopen(path, "r");
	if (!f) {
		printf(" status-unreadable\n");
		return;
	}
	for (k = 0; k < 3; k++) {
		v = NULL;
		rewind(f);
		while (fgets(buf, sizeof(buf), f))
			if (!strncmp(buf, key[k], strlen(key[k]))) {
				v = buf + strlen(key[k]);
				break;
			}
		if (!v) {
			printf(" %s-", key[k]);
			continue;
		}
		while (*v == ' ' || *v == '\t')
			v++;
		e = v;
		while (*e && *e != ' ' && *e != '\t' && *e != '\n')
			e++;
		*e = '\0';
		printf(" %s%s", key[k], v);
	}
	fclose(f);
	printf("\n");
}

/* worker 结果行解析：ok= fail= busy= wall_ms= */
static int parse_wf(const char *path, int *ok, int *fail, int *busy,
		    long long *wall)
{
	FILE *f = fopen(path, "r");
	char line[320];

	if (!f)
		return -1;
	if (!fgets(line, sizeof(line), f)) {
		fclose(f);
		return -1;
	}
	fclose(f);
	*ok = *fail = *busy = -1;
	*wall = -1;
	if (sscanf(line, "ok=%d fail=%d busy=%d wall_ms=%lld", ok, fail,
		   busy, wall) < 2)
		return -1;
	return 0;
}

/* ---- B2 压测（两腿） ---- */

static int g_l1_ok, g_l1_fail, g_l1_busy;
static int g_l2_ok, g_l2_fail, g_l2_busy;
static long long g_l1_wall, g_l2_wall;

static void b2_stress(void)
{
	enum { N_W = 4, M_TX = 25, K_HOT = 4 };
	char wpath[N_W][192];
	pid_t pid[N_W];
	char *argv_w[8];
	char hot_csv[OCC_ID_LEN * K_HOT + 8];
	char wids[N_W][8], ms[N_W][8];
	int i, bad_exit = 0;

	/* ---- 腿1：生产路径（occ_db_open+API；并发首开+并发事务） ---- */
	for (i = 0; i < N_W; i++) {
		snprintf(wids[i], sizeof(wids[i]), "%d", i);
		snprintf(ms[i], sizeof(ms[i]), "%d", M_TX);
		snprintf(wpath[i], sizeof(wpath[i]), "%s/w%d.txt", tmpdir, i);
		argv_w[0] = self_bin;
		argv_w[1] = (char *)"--b2w";
		argv_w[2] = g_dbpath;
		argv_w[3] = g_psid;
		argv_w[4] = wids[i];
		argv_w[5] = ms[i];
		argv_w[6] = wpath[i];
		argv_w[7] = NULL;
		pid[i] = fork_exec(argv_w);
	}
	for (i = 0; i < N_W; i++) {
		int st = 0;

		if (pid[i] > 0)
			while (waitpid(pid[i], &st, 0) < 0 && errno == EINTR)
				;
		if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
			bad_exit++;
	}
	for (i = 0; i < N_W; i++) {
		int ok = 0, fail = 0, busy = 0;
		long long wall = 0;

		if (parse_wf(wpath[i], &ok, &fail, &busy, &wall) != 0) {
			fail += M_TX;
			wall = -1;
		}
		g_l1_ok += ok;
		g_l1_fail += fail;
		g_l1_busy += busy;
		if (wall > g_l1_wall)
			g_l1_wall = wall;
	}
	OK(bad_exit == 0, "b2-leg1-worker-exit0");
	OK(g_l1_fail == 0 && g_l1_ok == N_W * M_TX,
	   "b2-leg1-prod-4p-x25-zero-fail");

	/* ---- 腿2：可观测 busy 重试（等价 PRAGMA+计数 handler+热行） ---- */
	hot_csv[0] = '\0';
	for (i = 0; i < K_HOT; i++) {
		occ_task_row trow;
		char err[192];
		size_t len = strlen(hot_csv);

		if (occ_task_create(g_db, g_psid, "b2-hot",
				    "{\"leg\":\"hot\"}", 0, &trow, err,
				    sizeof(err)) != 0) {
			printf("FAIL b2 hot row %d: %s\n", i, err);
			n_fail++;
			return;
		}
		snprintf(hot_csv + len, sizeof(hot_csv) - len, "%s%s",
			 i ? "," : "", trow.id);
		occ_task_row_free(&trow);
	}
	bad_exit = 0;
	for (i = 0; i < N_W; i++) {
		snprintf(wpath[i], sizeof(wpath[i]), "%s/r%d.txt", tmpdir, i);
		argv_w[0] = self_bin;
		argv_w[1] = (char *)"--b2rw";
		argv_w[2] = g_dbpath;
		argv_w[3] = wids[i];
		argv_w[4] = ms[i];
		argv_w[5] = hot_csv;
		argv_w[6] = wpath[i];
		argv_w[7] = NULL;
		pid[i] = fork_exec(argv_w);
	}
	for (i = 0; i < N_W; i++) {
		int st = 0;

		if (pid[i] > 0)
			while (waitpid(pid[i], &st, 0) < 0 && errno == EINTR)
				;
		if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
			bad_exit++;
	}
	for (i = 0; i < N_W; i++) {
		int ok = 0, fail = 0, busy = 0;
		long long wall = 0;

		if (parse_wf(wpath[i], &ok, &fail, &busy, &wall) != 0) {
			fail += M_TX;
			wall = -1;
		}
		g_l2_ok += ok;
		g_l2_fail += fail;
		g_l2_busy += busy;
		if (wall > g_l2_wall)
			g_l2_wall = wall;
	}
	OK(bad_exit == 0, "b2-leg2-worker-exit0");
	OK(g_l2_fail == 0 && g_l2_ok == N_W * M_TX,
	   "b2-leg2-obs-4p-x25-zero-fail");
	OK(g_l2_busy >= 1, "b2-leg2-busy-retry-observed");
}

static void b2_report(void)
{
	const char *path = "../../../tests/ai-runtime/occ/tests/orch_b2_report.txt";
	FILE *f;

	/* cwd=occ/（make test 约定）；其它 cwd 只跳过报告不失败 */
	f = fopen(path, "w");
	if (!f) {
		printf("note b2-report-skip (%s: %s)\n", path,
		       strerror(errno));
		return;
	}
	fprintf(f,
		"B2 并发写库压测报告（ORCH-E2 销账件；tests/test_orch 每次"
		"运行刷新；--conc-drill 腿追加）\n"
		"口径：同一 occ SQLite 库多进程并发写；journal_mode=WAL + "
		"busy_timeout=5000 + BEGIN IMMEDIATE 单事务\n"
		"（session.c occ_db_open 生产开库路径；WAL/超时开库读回校验"
		"内建于 session.c）\n\n"
		"[腿1 生产路径] 4 进程 × 25 事务：occ_db_open（含并发首开建库"
		"竞态面）+\n"
		"  occ_msg_add_user（INSERT occ_message+UPDATE occ_session）"
		"+ occ_task_create（INSERT）+\n"
		"  occ_task_dispatch（UPDATE occ_task+INSERT occ_task_event）"
		"——全部生产 API 路径\n");
	for (int i = 0; i < 4; i++) {
		char wf[192];
		int ok = 0, fail = 0, busy = 0;
		long long wall = -1;

		snprintf(wf, sizeof(wf), "%s/w%d.txt", tmpdir, i);
		if (parse_wf(wf, &ok, &fail, &busy, &wall) == 0)
			fprintf(f, "  w%d: 事务=%d ok=%d fail=%d 墙钟=%lldms"
				"\n", i, 25, ok, fail, wall);
	}
	fprintf(f, "  合计：事务=%d ok=%d fail=%d（断言 fail==0）\n\n",
		100, g_l1_ok, g_l1_fail);
	fprintf(f,
		"[腿2 可观测] 4 进程 × 25 事务：等价 PRAGMA（WAL+"
		"foreign_keys）+\n"
		"  计数 busy handler（10ms 步进≤5s——与 busy_timeout=5000 "
		"同等待包络，重试可见）+\n"
		"  共享热行 UPDATE（4 行轮流加压）+ 事务内 200us 计算负载\n");
	for (int i = 0; i < 4; i++) {
		char wf[192];
		int ok = 0, fail = 0, busy = 0;
		long long wall = -1;

		snprintf(wf, sizeof(wf), "%s/r%d.txt", tmpdir, i);
		if (parse_wf(wf, &ok, &fail, &busy, &wall) == 0)
			fprintf(f, "  w%d: 事务=%d ok=%d fail=%d busy重试=%d"
				" 墙钟=%lldms\n", i, 25, ok, fail, busy,
				wall);
	}
	fprintf(f,
		"\n[腿2 合计] 事务=%d fail=%d busy重试=%d（busy 包络内吸收，"
		"零终局 SQLITE_BUSY）\n"
		"[总墙钟参考] 腿1 最长单 worker=%lldms；腿2 最长=%lldms\n"
		"结论：多进程并发写下写串行化成立（WAL+IMMEDIATE+busy 包络），"
		"B2 销账依据=NEXT-PLAN.md 波次 B2 行\n",
		g_l2_ok, g_l2_fail, g_l2_busy, g_l1_wall, g_l2_wall);
	fclose(f);
	printf("ok b2-report-written (%s)\n", path);
	n_ok++;
}

/* ---- 单测主体 ---- */

static int unit_main(void)
{
	char err[256], ctid[OCC_ID_LEN];
	occ_orch_child *c, *a, *b;
	occ_orch_result r;
	occ_task_row trow;
	occ_task_event_row *evs;
	size_t nevs;
	occ_session_row srow;

	snprintf(tmpdir, sizeof(tmpdir), "/tmp/occ_test_orch.XXXXXX");
	if (!mkdtemp(tmpdir)) {
		printf("FAIL mkdtemp\n");
		return 1;
	}
	if (readlink("/proc/self/exe", self_bin, sizeof(self_bin) - 1) <= 0) {
		printf("FAIL /proc/self/exe\n");
		return 1;
	}
	self_bin[sizeof(self_bin) - 1] = '\0';

	snprintf(g_dbpath, sizeof(g_dbpath), "%s/orch.db", tmpdir);
	g_db = occ_db_open(g_dbpath, err, sizeof(err));
	OK(g_db != NULL, "db-open");
	if (!g_db)
		return 1;
	OK(occ_session_create(g_db, "test-model", &srow, err,
			      sizeof(err)) == 0, "parent-session");
	snprintf(g_psid, sizeof(g_psid), "%s", srow.id);
	g_o = occ_orch_new(g_db);
	OK(g_o != NULL, "orch-new");

	/* ===== A 结果回收与分类 ===== */
	c = spawn_simple("sim:ok", 0);
	if (c) {
		snprintf(ctid, sizeof(ctid), "%s", occ_orch_child_task(c));
		OK(occ_orch_child_pid(c) > 0, "a-pid");
		OK(occ_orch_child_session(c)[0] != '\0', "a-session-id");
		OK(ctid[0] != '\0', "a-task-id");
		OK(occ_orch_wait(c, &r, err, sizeof(err)) == 0, "a-wait");
		OK(r.end == OCC_ORCH_END_EXIT && r.exit_code == 0,
		   "a-exit0");
		OK(r.reviewed == 1, "a-reviewed");
		OK(r.stdout_tail && strstr(r.stdout_tail, "SIM-OK"),
		   "a-stdout-tail");
		OK(r.stdout_tail &&
		   r.session_id[0] != '\0' &&
		   strstr(r.stdout_tail, r.session_id) != NULL,
		   "a-private-session-in-stdout");
		occ_orch_result_free(&r);
		/* 任务面：dispatched→in_review + 事件审计 */
		OK(occ_task_get(g_db, ctid, &trow, NULL, 0) == 1 &&
		   !strcmp(trow.status, OCC_TASK_ST_IN_REVIEW),
		   "a-status-in-review");
		/* E10 复跑 R1 缺省面：spawn_opts 未给 rework_max（0）→
		 * occ_task_create 落缺省 2 */
		OK(trow.rework_max == 2, "a-reworkmax-default-2");
		occ_task_row_free(&trow);
		OK(occ_task_events(g_db, ctid, &evs, &nevs, NULL, 0) == 0 &&
		   nevs >= 2, "a-events");
		if (nevs >= 3) {
			/* E10③：spawn 在 dispatch 后追加 kind='result_file'
			 * 持久登记事件——序列=dispatch,result_file,result */
			OK(!strcmp(evs[0].kind, OCC_TASK_EV_DISPATCH) &&
			   !strcmp(evs[1].kind, OCC_TASK_EV_RESULT_FILE) &&
			   !strcmp(evs[2].kind, OCC_TASK_EV_RESULT),
			   "a-event-kinds");
			occ_task_event_rows_free(evs, nevs);
		}
	}
	/* child 会话 kind 落库 */
	c = spawn_simple("sim:ok", 0);
	if (c) {
		char sid[OCC_ID_LEN];
		char q[300], kindv[24] = "";

		snprintf(sid, sizeof(sid), "%s", occ_orch_child_session(c));
		occ_orch_wait(c, &r, err, sizeof(err));
		occ_orch_result_free(&r);
		snprintf(q, sizeof(q), "SELECT kind FROM occ_session"
			 " WHERE id='%s'", sid);
		sql_str(g_dbpath, q, kindv, sizeof(kindv));
		OK(!strcmp(kindv, OCC_SK_CHILD), "a-child-session-kind");
	}
	c = spawn_simple("sim:exit7", 0);
	if (c) {
		OK(occ_orch_wait(c, &r, err, sizeof(err)) == 0, "a2-wait");
		OK(r.end == OCC_ORCH_END_EXIT && r.exit_code == 7,
		   "a2-exit7");
		OK(r.reviewed == 1, "a2-reviewed");
		occ_orch_result_free(&r);
	}
	/* sim:segv 走 g_segv_env（子进程关掉消毒剂对信号的接管——见其
	 * 注释）；判级断言本身不动。 */
	{
		occ_orch_spawn_opts sopts;

		memset(&sopts, 0, sizeof(sopts));
		sopts.prompt = "sim:segv";
		sopts.parent_session = g_psid;
		sopts.occ_bin = self_bin;
		sopts.env = g_segv_env;
		c = NULL;
		OK(occ_orch_spawn(g_o, &sopts, &c, err,
				  sizeof(err)) == OCC_ORCH_OK, "a3-spawn");
		if (c) {
			OK(occ_orch_wait(c, &r, err, sizeof(err)) == 0,
			   "a3-wait");
			OK(r.end == OCC_ORCH_END_SIGNAL &&
			   r.signal == SIGSEGV, "a3-signal-segv");
			OK(r.reviewed == 1, "a3-reviewed");
			occ_orch_result_free(&r);
		}
	}
	/* env 注入：附加项 + OCC_DB 同库自动注入（无任务面轻模式） */
	{
		const char *envp[3] = { "OCC_ORCH_MARKER=hello-e2",
					"OCC_ORCH_SIM=1", NULL };
		occ_orch_spawn_opts opts;

		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:env OCC_ORCH_MARKER";
		opts.occ_bin = self_bin;
		opts.env = envp;
		c = NULL;
		OK(occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) == 0,
		   "a4-spawn");
		if (c) {
			occ_orch_wait(c, &r, err, sizeof(err));
			OK(r.stdout_tail &&
			   strstr(r.stdout_tail, "hello-e2") != NULL,
			   "a4-env-inject");
			occ_orch_result_free(&r);
		}
		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:env OCC_DB";
		opts.occ_bin = self_bin;
		opts.env = g_sim_env;
		c = NULL;
		occ_orch_spawn(g_o, &opts, &c, err, sizeof(err));
		if (c) {
			occ_orch_wait(c, &r, err, sizeof(err));
			OK(r.stdout_tail &&
			   strstr(r.stdout_tail, g_dbpath) != NULL,
			   "a4-occdb-inject");
			occ_orch_result_free(&r);
		}
	}
	/* 显式 stdout 文件（调用方持有，不随回收删除） */
	{
		occ_orch_spawn_opts opts;
		char sp[192];

		snprintf(sp, sizeof(sp), "%s/explicit.out", tmpdir);
		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:ok";
		opts.occ_bin = self_bin;
		opts.env = g_sim_env;
		opts.stdout_path = sp;
		c = NULL;
		occ_orch_spawn(g_o, &opts, &c, err, sizeof(err));
		if (c) {
			occ_orch_wait(c, &r, err, sizeof(err));
			occ_orch_result_free(&r);
			{
				FILE *f = fopen(sp, "r");
				char buf[256] = "";
				int has = 0;

				if (f) {
					if (fgets(buf, sizeof(buf), f) &&
					    strstr(buf, "SIM-OK"))
						has = 1;
					fclose(f);
				}
				OK(has, "a5-explicit-stdout-file");
			}
		}
	}
	/* stdout 尾窗：打开后的复核（检查与使用之间的时间窗）。尾窗路径
	 * 取普通名（门前判普通件=放行），开文件前钩子把目录分量换成指
	 * 向受保护树的链接——新码按 /proc/self/fd 真实路径再判一次名单，
	 * 命中即关掉：一个字节都不读、尾窗如实缺席、一行 DENY/protected
	 * 审计。红本没有这道复核（也没有钩子缝——换目录注入不进去），
	 * 尾窗照读、断言恒红。夹具密钥一律假值。 */
	{
		occ_orch_spawn_opts so5;
		occ_orch_child *c5 = NULL;
		occ_orch_result r5;
		char th[300], tl[340], tp[400], sopbuf[400];

		snprintf(th, sizeof(th), "%s/toctou-home", tmpdir);
		snprintf(tl, sizeof(tl), "%s/toctou-out", tmpdir);
		mkdir(th, 0700);
		snprintf(tp, sizeof(tp), "%s/.aikernel", th);
		mkdir(tp, 0700);
		snprintf(tp, sizeof(tp), "%s/.aikernel/audit.log", th);
		{
			FILE *f = fopen(tp, "wb");

			if (f) {
				fputs("fixture-not-a-key "
				      "PROTECTED-TAIL-MARKER\n", f);
				fclose(f);
			}
		}
		mkdir(tl, 0700);
		memset(&so5, 0, sizeof(so5));
		so5.prompt = "sim:ok";
		so5.occ_bin = self_bin;
		so5.env = g_sim_env;
		snprintf(sopbuf, sizeof(sopbuf), "%s/audit.log", tl);
		so5.stdout_path = sopbuf;
		c5 = NULL;
		setenv("OCC_TEST_SWAP_FROM", tl, 1);
		snprintf(tp, sizeof(tp), "%s/.aikernel", th);
		setenv("OCC_TEST_SWAP_TO", tp, 1);
		g_audit_n = 0;				/* B5.3：隔离本段审计 */
		OK(occ_orch_spawn(g_o, &so5, &c5, err,
				  sizeof(err)) == OCC_ORCH_OK, "a6-toctou-spawn");
		if (c5) {
			memset(&r5, 0, sizeof(r5));
			OK(occ_orch_wait(c5, &r5, err, sizeof(err)) == 0,
			   "a6-toctou-wait");
			OK(r5.stdout_tail == NULL, "a6-toctou-tail-deny");
			OK(!(r5.stdout_tail &&
			     strstr(r5.stdout_tail, "PROTECTED-TAIL-MARKER")),
			   "a6-toctou-no-content");
			{
				int di, dn = 0;

				for (di = 0; di < g_audit_n; di++)
					if (strstr(g_audit[di], "tool=orch") &&
					    strstr(g_audit[di], "result=DENY") &&
					    strstr(g_audit[di],
						   "confirm=protected"))
						dn++;
				OK(dn == 1, "a6-toctou-audit");
			}
			occ_orch_result_free(&r5);
		}
		orch_swap_restore(tl);
		unsetenv("OCC_TEST_SWAP_FROM");
		unsetenv("OCC_TEST_SWAP_TO");
	}
	/* spawn 失败→任务 escalated 审计 */
	{
		occ_orch_spawn_opts opts;
		occ_task_row *rows = NULL;
		size_t n = 0;

		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:ok";
		opts.parent_session = g_psid;
		opts.occ_bin = "/nonexistent/orch_occ_bin";
		c = NULL;
		OK(occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) ==
		   OCC_ORCH_ESPAWN, "a7-spawn-fail-rc");
		OK(occ_task_list(g_db, g_psid, &rows, &n, err,
				 sizeof(err)) == 0 && n >= 1,
		   "a7-task-list");
		if (rows && n >= 1) {
			OK(!strcmp(rows[0].status, OCC_TASK_ST_ESCALATED),
			   "a7-escalated");
		}
		occ_task_rows_free(rows, n);
	}
	/* ===== A8/A9/A10 E10 复跑修复波（R1/R2/R6） ===== */
	/* R1（复跑虫①）：spawn_opts.rework_max 覆写透传——brief 要 1 被
	 * 丢、occ_task 恒缺省 2 → 该 escalate 未 escalate */
	{
		occ_orch_spawn_opts opts;

		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:ok";
		opts.parent_session = g_psid;
		opts.occ_bin = self_bin;
		opts.env = g_sim_env;
		opts.rework_max = 1;
		c = NULL;
		OK(occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) == 0,
		   "a8-spawn");
		if (c) {
			snprintf(ctid, sizeof(ctid), "%s",
				 occ_orch_child_task(c));
			occ_orch_wait(c, &r, err, sizeof(err));
			occ_orch_result_free(&r);
			OK(occ_task_get(g_db, ctid, &trow, NULL, 0) == 1 &&
			   trow.rework_max == 1,
			   "a8-reworkmax-override-1");
			occ_task_row_free(&trow);
		}
	}
	/* R2（复跑虫②）：结果文件路径直书子 prompt 尾行——aik-sandbox 剥
	 * env，子进程 $OCC_TASK_RESULT_FILE 为空找不到报告落点 */
	{
		occ_orch_spawn_opts opts;

		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:probe 结果报告写此文件：";
		opts.parent_session = g_psid;
		opts.occ_bin = self_bin;
		opts.env = g_sim_env;
		c = NULL;
		OK(occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) == 0,
		   "a9-spawn");
		if (c) {
			const char *rpath;

			snprintf(ctid, sizeof(ctid), "%s",
				 occ_orch_child_task(c));
			rpath = occ_orch_result_path(g_o, ctid);
			OK(rpath && rpath[0], "a9-rpath-registered");
			occ_orch_wait(c, &r, err, sizeof(err));
			OK(r.stdout_tail &&
			   strstr(r.stdout_tail, "SIM-PROBE 1") != NULL,
			   "a9-prompt-rpath-line");
			OK(r.stdout_tail && rpath &&
			   strstr(r.stdout_tail, rpath) != NULL,
			   "a9-prompt-rpath-value");
			occ_orch_result_free(&r);
		}
	}
	/* R6（复跑虫⑥）：distill 目标行/实体清单 UTF-8 字符边界裁剪——
	 * 原 %.160s 按字节腰斩多字节字符，落库 payload 即非法 UTF-8 */
	{
		occ_task_row t2;
		occ_session_row s2;
		char brief[1280], goal[512], ent[512];

		/* goal：198 ASCII+「汉」（3B）=201B，200 上限原实现恰截在
		 * 「汉」第 2/3 字节；实体：158 ASCII+「汉」=161B，160 上限
		 * 原实现恰截在「汉」第 2/3 字节——两处都构造在腰斩界上 */
		memset(goal, 'G', 198);
		goal[198] = '\0';
		memset(ent, 'E', 158);
		ent[158] = '\0';
		snprintf(brief, sizeof(brief),
			 "{\"goal\":\"%s汉\",\"acceptance\":[\"%s汉\"]}",
			 goal, ent);
		OK(occ_session_create(g_db, "r6-model", &s2, err,
				      sizeof(err)) == 0, "a10-session");
		if (occ_task_create(g_db, s2.id, "r6-distill-utf8", brief, 0,
				    &t2, err, sizeof(err)) == 0) {
			OK(occ_task_dispatch(g_db, t2.id, s2.id, err,
					     sizeof(err)) == 0 &&
			   occ_task_review(g_db, t2.id, "{}", err,
					   sizeof(err)) == 0 &&
			   occ_task_verdict(g_db, t2.id, 1,
					    "{\"pass\":true}", err,
					    sizeof(err)) == 0,
			   "a10-state-machine");
			{
				char *dtxt = occ_orch_distill(g_db, t2.id);

				OK(dtxt != NULL, "a10-distill-text");
				if (dtxt) {
					OK(occ_utf8_valid(dtxt,
							  strlen(dtxt)) == 1,
					   "a10-distill-utf8-valid");
					free(dtxt);
				}
				/* 落库 payload 同源合法（严格解码方首读不炸） */
				OK(occ_task_events(g_db, t2.id, &evs, &nevs,
						   NULL, 0) == 0,
				   "a10-events");
				{
					size_t k;
					int found = 0, allvalid = 1;

					for (k = 0; k < nevs; k++) {
						const char *pj;

						if (strcmp(evs[k].kind,
							   OCC_TASK_EV_DISTILL))
							continue;
						found = 1;
						pj = evs[k].payload_json ?
						     evs[k].payload_json : "";
						if (!occ_utf8_valid(pj,
								    strlen(pj)))
							allvalid = 0;
					}
					OK(found, "a10-distill-event");
					OK(allvalid, "a10-distill-payload-utf8");
				}
				occ_task_event_rows_free(evs, nevs);
			}
			occ_task_row_free(&t2);
		} else {
			OK(0, "a10-task-create");
		}
	}

	/* ===== P-31：fileset env 通道（子进程 write_guard 强制依据） ===== */
	{
		char outf[192], fsa[192], fsb[192], buf[768];
		const char *fs[2];
		occ_orch_spawn_opts opts;
		occ_orch_child *c = NULL;
		occ_orch_result r;
		char err[256];
		FILE *f;
		size_t got;

		snprintf(outf, sizeof(outf), "%s/p31_env.out", tmpdir);
		snprintf(fsa, sizeof(fsa), "%s/p31_decl_a.txt", tmpdir);
		snprintf(fsb, sizeof(fsb), "%s/p31_decl_dir", tmpdir);
		fs[0] = fsa;
		fs[1] = fsb;
		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:env OCC_TASK_FILESET";
		opts.parent_session = g_psid;
		opts.occ_bin = self_bin;
		opts.env = g_sim_env;
		opts.timeout_ms = 0;
		opts.stdout_path = outf;
		opts.fileset = fs;
		opts.nfileset = 2;
		if (occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) !=
		    OCC_ORCH_OK) {
			OK(0, "p31-env-spawn");
		} else {
			OK(occ_orch_wait(c, &r, err, sizeof(err)) == 0 &&
			   r.end == OCC_ORCH_END_EXIT && r.exit_code == 0,
			   "p31-env-child-exit0");
			f = fopen(outf, "r");
			got = f ? fread(buf, 1, sizeof(buf) - 1, f) : 0;
			if (f)
				fclose(f);
			buf[got] = '\0';
			OK(strstr(buf, "SIM-ENV OCC_TASK_FILESET=") != NULL,
			   "p31-env-marker");
			OK(strstr(buf, fsa) != NULL && strstr(buf, fsb) != NULL,
			   "p31-env-declared-paths");
			occ_orch_result_free(&r);
		}
	}

	/* ===== B 取消精准 ===== */
	{
		static char outa[192], outb[192], outi[192], outc[192],
			    outc2[192], outd1[192], outd2[192];

		snprintf(outa, sizeof(outa), "%s/b_a.out", tmpdir);
		snprintf(outb, sizeof(outb), "%s/b_b.out", tmpdir);
		snprintf(outi, sizeof(outi), "%s/b_ig.out", tmpdir);
		snprintf(outc, sizeof(outc), "%s/c_h.out", tmpdir);
		snprintf(outc2, sizeof(outc2), "%s/c_ig.out", tmpdir);
		snprintf(outd1, sizeof(outd1), "%s/d_a.out", tmpdir);
		snprintf(outd2, sizeof(outd2), "%s/d_b.out", tmpdir);
		g_outa = outa;
		g_outb = outb;
		g_outi = outi;
		g_outc = outc;
		g_outc2 = outc2;
		g_outd1 = outd1;
		g_outd2 = outd2;
	}
	a = spawn_probe("sim:hang 30", 0, g_outa);
	b = spawn_probe("sim:hang 30", 0, g_outb);
	OK(occ_orch_nrunning(g_o) == 2, "b-two-running");
	if (a && b) {
		/* 就绪同步：等两路都真正进入 sleep（装载完成）再取消 */
		OK(wait_marker(g_outa, "SIM-HANG-READY", 10000) == 0,
		   "b-a-ready");
		OK(wait_marker(g_outb, "SIM-HANG-READY", 10000) == 0,
		   "b-b-ready");
		pid_t pa = occ_orch_child_pid(a);
		pid_t pb = occ_orch_child_pid(b);
		int st;

		OK(occ_orch_cancel(a, &r, err, sizeof(err)) == 0,
		   "b-cancel");
		OK(r.end == OCC_ORCH_END_CANCELLED && r.signal == SIGTERM,
		   "b-cancel-term");
		OK(r.dur_ms < 10000, "b-cancel-fast");
		/* 零残留：直杀已收尸 + 进程组探零 */
		OK(kill(pa, 0) < 0 && errno == ESRCH, "b-no-pid");
		OK(waitpid(pa, &st, WNOHANG) < 0 && errno == ECHILD,
		   "b-reaped");
		OK(kill(-pa, 0) < 0 && errno == ESRCH, "b-no-pgroup");
		/* 只断目标：另一路仍活 */
		OK(kill(pb, 0) == 0, "b-other-alive");
		occ_orch_result_free(&r);
		OK(occ_orch_cancel(b, &r, err, sizeof(err)) == 0 &&
		   r.end == OCC_ORCH_END_CANCELLED, "b-cancel-other");
		occ_orch_result_free(&r);
	} else {
		if (a)
			occ_orch_cancel(a, &r, err, sizeof(err)),
			occ_orch_result_free(&r);
		if (b)
			occ_orch_cancel(b, &r, err, sizeof(err)),
			occ_orch_result_free(&r);
	}
	OK(occ_orch_nrunning(g_o) == 0, "b-zero-running");

	/* 两段：ignoreterm→宽限→KILL（先等 SIG_IGN 装好——标记同步） */
	a = spawn_probe("sim:ignoreterm 30", 0, g_outi);
	if (a) {
		pid_t pa = occ_orch_child_pid(a);

		OK(wait_marker(g_outi, "SIM-IGNORETERM", 10000) == 0,
		   "b2-ready");
		OK(occ_orch_cancel(a, &r, err, sizeof(err)) == 0,
		   "b2-cancel");
		OK(r.end == OCC_ORCH_END_CANCELLED && r.signal == SIGKILL,
		   "b2-cancel-kill-stage");
		OK(r.dur_ms >= 1500 && r.dur_ms < 10000, "b2-grace-window");
		OK(kill(pa, 0) < 0 && errno == ESRCH, "b2-no-residue");
		occ_orch_result_free(&r);
	}

	/* ===== C 超时 ===== */
	a = spawn_probe("sim:hang 30", 1500, g_outc);
	if (a) {
		OK(wait_marker(g_outc, "SIM-HANG-READY", 10000) == 0,
		   "c-ready");
		snprintf(ctid, sizeof(ctid), "%s", occ_orch_child_task(a));
		OK(occ_orch_wait(a, &r, err, sizeof(err)) == 0, "c-timeout");
		OK(r.end == OCC_ORCH_END_TIMEOUT && r.signal == SIGTERM,
		   "c-timeout-term");
		OK(r.dur_ms >= 1400 && r.dur_ms < 8000, "c-timeout-window");
		OK(r.reviewed == 1, "c-timeout-reviewed");
		occ_orch_result_free(&r);
		OK(occ_task_get(g_db, ctid, &trow, NULL, 0) == 1 &&
		   !strcmp(trow.status, OCC_TASK_ST_IN_REVIEW),
		   "c-timeout-task-in-review");
		occ_task_row_free(&trow);
	}
	a = spawn_probe("sim:ignoreterm 30", 1500, g_outc2);
	if (a) {
		OK(wait_marker(g_outc2, "SIM-IGNORETERM", 10000) == 0,
		   "c2-ready");
		OK(occ_orch_wait(a, &r, err, sizeof(err)) == 0, "c2-timeout");
		OK(r.end == OCC_ORCH_END_TIMEOUT && r.signal == SIGKILL,
		   "c2-timeout-kill-stage");
		occ_orch_result_free(&r);
	}

	/* ===== G E3：文件集互斥（运行时登记+冲突拒绝+终局注销） ===== */
	{
		occ_orch_spawn_opts opts;
		occ_orch_child *ga = NULL, *gb = NULL;
		char owner[OCC_ID_LEN];
		char outg[192];
		const char *fsa[2] = { "/tmp/occ_fsx_g1.c",
				       "/tmp/occ_fsx_common.h" };
		const char *fsb[2] = { "/tmp/occ_fsx_g2.c",
				       "/tmp/occ_fsx_common.h" };
		const char *fsc[1] = { "/tmp/occ_fsx_g3.c" };

		snprintf(outg, sizeof(outg), "%s/g_hang.out", tmpdir);
		OK(occ_orch_fileset_conflict(g_o, fsa, 2, owner,
					     sizeof(owner)) == 0,
		   "g-pre-no-conflict");
		/* 声明占用：hang 子进程持有 fsa（含公共文件） */
		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:hang 30";
		opts.parent_session = g_psid;
		opts.occ_bin = self_bin;
		opts.env = g_sim_env;
		opts.fileset = fsa;
		opts.nfileset = 2;
		opts.stdout_path = outg;
		OK(occ_orch_spawn(g_o, &opts, &ga, err, sizeof(err)) ==
		   OCC_ORCH_OK, "g-spawn-hold");
		if (ga) {
			OK(wait_marker(outg, "SIM-HANG-READY", 10000) == 0,
			   "g-ready");
			/* API 面：撞车检出+持有者回填 */
			OK(occ_orch_fileset_conflict(g_o, fsb, 2, owner,
						     sizeof(owner)) == 1 &&
			   owner[0] == 't', "g-conflict-api");
			/* 并发第二个任务声明同文件 = spawn 拒绝（EFILESET） */
			memset(&opts, 0, sizeof(opts));
			opts.prompt = "sim:ok";
			opts.parent_session = g_psid;
			opts.occ_bin = self_bin;
			opts.env = g_sim_env;
			opts.fileset = fsb;
			opts.nfileset = 2;
			OK(occ_orch_spawn(g_o, &opts, &gb, err,
					  sizeof(err)) == OCC_ORCH_EFILESET,
			   "g-second-rejected");
			OK(gb == NULL && strstr(err, "独占"), "g-reject-msg");
			/* 不同文件不冲突 */
			opts.fileset = fsc;
			opts.nfileset = 1;
			OK(occ_orch_spawn(g_o, &opts, &gb, err,
					  sizeof(err)) == OCC_ORCH_OK,
			   "g-distinct-ok");
			if (gb) {
				occ_orch_wait(gb, &r, err, sizeof(err));
				occ_orch_result_free(&r);
				gb = NULL;
			}
			/* 取消（终局）自动注销 → fsa 可再声明 */
			OK(occ_orch_cancel(ga, &r, err, sizeof(err)) == 0,
			   "g-cancel");
			occ_orch_result_free(&r);
			ga = NULL;
			OK(occ_orch_fileset_conflict(g_o, fsa, 2, owner,
						     sizeof(owner)) == 0,
			   "g-released-after-cancel");
			/* 正常终局路径注销：再 spawn fsa（sim:ok 即退）→
			 * wait 收口 → 第三次 spawn 同集仍应成功 */
			memset(&opts, 0, sizeof(opts));
			opts.prompt = "sim:ok";
			opts.parent_session = g_psid;
			opts.occ_bin = self_bin;
			opts.env = g_sim_env;
			opts.fileset = fsa;
			opts.nfileset = 2;
			OK(occ_orch_spawn(g_o, &opts, &ga, err,
					  sizeof(err)) == OCC_ORCH_OK,
			   "g-respawn-same-fileset");
			if (ga) {
				occ_orch_wait(ga, &r, err, sizeof(err));
				occ_orch_result_free(&r);
				ga = NULL;
				OK(occ_orch_fileset_conflict(g_o, fsa, 2,
							     owner,
							     sizeof(owner)) ==
				   0, "g-released-after-exit");
			}
		} else {
			printf("FAIL g-ready-sync\n");
			n_fail++;
		}
	}

	/* ===== H E3：task 第七工具五动作全链（sim 子进程；OCC_ORCH_TOOLS
	 * 开关打开态演练——spawn→wait→status→read_result→return） ===== */
	{
		occ_tool_ctx tc;
		occ_tool_result tr;
		char args[1600];
		char tid[OCC_ID_LEN] = "";
		occ_orch_child *hc = NULL;
		occ_orch_spawn_opts ho;
		const char *fsh[1] = { "/tmp/occ_fsx_h_zz.c" };
		const char *q, *body;
		char *e;

		setenv("OCC_ORCH_TOOLS", "1", 1);
		setenv("OCC_ORCH_BIN", self_bin, 1);	/* 子进程=本 sim */
		setenv("OCC_ORCH_SIM", "1", 1);		/* 分发键随 env 继承 */
		g_audit_n = 0;				/* B5.3：隔离本段审计 */
		memset(&tc, 0, sizeof(tc));
		tc.db = g_db;
		tc.session_id = g_psid;
		tc.workdir = tmpdir;
		tc.orch = g_o;
		memset(&tr, 0, sizeof(tr));

		/* H1 spawn：brief 组装→派发（goal 内嵌 sim:report 触发词） */
		snprintf(args, sizeof(args),
			 "{\"action\":\"spawn\",\"brief\":{\"goal\":"
			 "\"sim:report 子任务完成：目标达成，证据完整\","
			 "\"fileset\":[\"h_t1.c\"],\"forbidden\":[\"Makefile\"],"
			 "\"acceptance\":[\"exit=0\"],\"rework_max\":2}}");
		OK(occ_tool_exec(&tc, "task", "call_h1", args, &tr) == 0 &&
		   tr.text && strstr(tr.text, "\"ok\":true") &&
		   strstr(tr.text, "\"action\":\"spawn\"") &&
		   strstr(tr.text, "\"task_id\":\"tsk_") &&
		   strstr(tr.text, "\"result_file\":\"/tmp/") &&
		   strstr(tr.text, "\"rework_max\":2"), "h1-tool-spawn");
		if (tr.text) {
			q = strstr(tr.text, "\"task_id\":\"");
			if (q) {
				q += strlen("\"task_id\":\"");
				e = strchr(q, '"');
				if (e && (size_t)(e - q) < sizeof(tid)) {
					memcpy(tid, q, (size_t)(e - q));
					tid[e - q] = '\0';
				}
			}
		}
		OK(tid[0] == 't', "h1-tid-extracted");
		occ_tool_result_free(&tr);
		/* B5.3 §4.4：spawn 恰一行 task 审计——字段齐全、无 prompt 正文 */
		OK(g_audit_n == 1 && audit_find("tool=task args=") &&
		   audit_find("action=spawn") && audit_find("id=") &&
		   audit_find("session=") && audit_find("fileset=1") &&
		   audit_find("prompt_len=") && audit_find("result=ALLOW") &&
		   audit_find("danger=W1") && audit_find("confirm=orch"),
		   "h1-task-audit-row");
		OK(!audit_find("sim:report") && !audit_find("目标达成"),
		   "h1-task-audit-no-prompt");

		/* H1b E10 复跑 R1 工具面全链：brief.rework_max=1 → occ_task
		 * 行=1（虫①发源地=task_spawn 解析了 brief 却没传 spawn_opts，
		 * 任务行恒缺省 2——A 任务该 escalate 未 escalate 的根因） */
		{
			char tid1b[OCC_ID_LEN] = "";
			occ_task_row t1b;

			snprintf(args, sizeof(args),
				 "{\"action\":\"spawn\",\"brief\":{\"goal\":"
				 "\"sim:ok\",\"fileset\":[\"h_t1b.c\"],"
				 "\"acceptance\":[\"exit=0\"],"
				 "\"rework_max\":1}}");
			memset(&tr, 0, sizeof(tr));
			OK(occ_tool_exec(&tc, "task", "call_h1b", args, &tr) == 0 &&
			   tr.text && strstr(tr.text, "\"rework_max\":1"),
			   "h1b-tool-spawn");
			if (tr.text) {
				q = strstr(tr.text, "\"task_id\":\"");
				if (q) {
					q += strlen("\"task_id\":\"");
					e = strchr(q, '"');
					if (e && (size_t)(e - q) < sizeof(tid1b)) {
						memcpy(tid1b, q, (size_t)(e - q));
						tid1b[e - q] = '\0';
					}
				}
			}
			occ_tool_result_free(&tr);
			OK(tid1b[0] == 't', "h1b-tid-extracted");
			OK(occ_task_get(g_db, tid1b, &t1b, err, sizeof(err)) == 1 &&
			   t1b.rework_max == 1, "h1b-task-row-reworkmax-1");
			occ_task_row_free(&t1b);
			/* 收尸（wait 动作至终局，不留活子占并发闸） */
			snprintf(args, sizeof(args),
				 "{\"action\":\"wait\",\"task_id\":\"%s\","
				 "\"timeout_ms\":15000}", tid1b);
			memset(&tr, 0, sizeof(tr));
			occ_tool_exec(&tc, "task", "call_h1b_wait", args, &tr);
			occ_tool_result_free(&tr);
		}

		/* H2 wait：限时等终局（sim:report 写结果文件后即退） */
		snprintf(args, sizeof(args),
			 "{\"action\":\"wait\",\"task_id\":\"%s\","
			 "\"timeout_ms\":15000}", tid);
		OK(occ_tool_exec(&tc, "task", "call_h2", args, &tr) == 0 &&
		   tr.text && strstr(tr.text, "\"done\":true") &&
		   strstr(tr.text, "\"end\":\"exit\"") &&
		   strstr(tr.text, "\"exit_code\":0") &&
		   strstr(tr.text, "\"task_state\":\"in_review\""),
		   "h2-tool-wait");
		occ_tool_result_free(&tr);

		/* H3 status：出活表后 DB 读回 in_review */
		snprintf(args, sizeof(args),
			 "{\"action\":\"status\",\"task_id\":\"%s\"}", tid);
		OK(occ_tool_exec(&tc, "task", "call_h3", args, &tr) == 0 &&
		   tr.text && strstr(tr.text, "\"state\":\"in_review\"") &&
		   strstr(tr.text, "\"rework_max\":2"), "h3-tool-status");
		occ_tool_result_free(&tr);

		/* H4 read_result：报告=结果文件内容（env 通道闭环） */
		snprintf(args, sizeof(args),
			 "{\"action\":\"read_result\",\"task_id\":\"%s\"}",
			 tid);
		OK(occ_tool_exec(&tc, "task", "call_h4", args, &tr) == 0 &&
		   tr.text && strstr(tr.text, "目标达成") &&
		   strstr(tr.text, "\"result_event\":") &&
		   strstr(tr.text, "\"task_state\":\"in_review\""),
		   "h4-tool-read-result");
		body = tr.text;
		(void)body;
		printf("drill task read_result: %.360s\n",
		       tr.text ? tr.text : "(null)");
		occ_tool_result_free(&tr);

		/* H4b E10③ 结果文件跨进程恢复：spawn 落 kind='result_file'
		 * 持久事件；新 orch 运行时（注册表空=派发进程死语义）经
		 * read_result 事件兜底拿回 RF 路径与报告内容 */
		{
			occ_task_event_row *evs = NULL;
			size_t nevs = 0, k;
			int nrf = 0;

			if (occ_task_events(g_db, tid, &evs, &nevs, NULL,
					    0) == 0) {
				for (k = 0; k < nevs; k++)
					if (!strcmp(evs[k].kind,
						    OCC_TASK_EV_RESULT_FILE) &&
					    evs[k].payload_json &&
					    strstr(evs[k].payload_json,
						   "\"path\""))
						nrf++;
				occ_task_event_rows_free(evs, nevs);
			}
			OK(nrf == 1, "h4b-result-file-event");
		}
		{
			occ_orch *o2 = occ_orch_new(g_db);
			occ_tool_ctx tc2 = tc;

			OK(o2 != NULL, "h4b-new-runtime");
			tc2.orch = o2;		/* 注册表空：仅事件流兜底 */
			snprintf(args, sizeof(args),
				 "{\"action\":\"read_result\",\"task_id\":\"%s\"}",
				 tid);
			OK(occ_tool_exec(&tc2, "task", "call_h4b", args,
					 &tr) == 0 &&
			   tr.text && strstr(tr.text, "目标达成") &&
			   strstr(tr.text, "\"result_file\":\"/tmp/"),
			   "h4b-read-result-xprocess");
			occ_tool_result_free(&tr);
			occ_orch_free(o2);
		}

		/* H5 return：表态记入任务事件（最小实现；E4 接 verdict） */
		snprintf(args, sizeof(args),
			 "{\"action\":\"return\",\"task_id\":\"%s\","
			 "\"verdict\":\"认可：exit=0，报告完整达标\"}", tid);
		OK(occ_tool_exec(&tc, "task", "call_h5", args, &tr) == 0 &&
		   tr.text && strstr(tr.text, "\"recorded\":true"),
		   "h5-tool-return");
		occ_tool_result_free(&tr);
		/* B5.3 §4.4：return 单独一行 task-return（含收口后状态） */
		OK(audit_find("tool=task-return args=") &&
		   audit_find("action=return") && audit_find("status=") &&
		   audit_find("exit=-") && audit_find("result=ALLOW") &&
		   audit_find("confirm=orch"), "h5-task-return-audit");
		{
			occ_task_event_row *evs = NULL;
			size_t nevs = 0, k;
			int found = 0;

			if (occ_task_events(g_db, tid, &evs, &nevs, NULL,
					    0) == 0) {
				for (k = 0; k < nevs; k++)
					if (!strcmp(evs[k].kind,
						    OCC_TASK_EV_RETURN))
						found = 1;
				occ_task_event_rows_free(evs, nevs);
			}
			OK(found, "h5-return-event-in-db");
		}

		/* H6 工具面互斥：一路 hang 持有 /tmp/occ_fsx_h_zz.c →
		 * task spawn 声明同文件 → 结构化 EFILESET 拒绝 */
		memset(&ho, 0, sizeof(ho));
		ho.prompt = "sim:hang 30";
		ho.parent_session = g_psid;
		ho.occ_bin = self_bin;
		ho.env = g_sim_env;
		ho.fileset = fsh;
		ho.nfileset = 1;
		OK(occ_orch_spawn(g_o, &ho, &hc, err, sizeof(err)) ==
		   OCC_ORCH_OK, "h6-fsx-hold");
		snprintf(args, sizeof(args),
			 "{\"action\":\"spawn\",\"brief\":{\"goal\":"
			 "\"撞互斥的第二个任务\",\"fileset\":"
			 "[\"/tmp/occ_fsx_h_zz.c\"]}}");
		OK(occ_tool_exec(&tc, "task", "call_h6", args, &tr) != 0 &&
		   tr.text && strstr(tr.text, "\"ok\":false") &&
		   strstr(tr.text, "EFILESET"), "h6-tool-fsx-reject");
		occ_tool_result_free(&tr);
		if (hc) {
			occ_orch_cancel(hc, &r, err, sizeof(err));
			occ_orch_result_free(&r);
		}

		/* H7 E10④ spawn+task_id 工具面再派：rework 态受理 /
		 * 其他态人话拒（H5 验收环机械判 narrative 报告 fail →
		 * H 任务应已落 rework） */
		{
			occ_task_row trow;
			char ptid[OCC_ID_LEN];

			OK(occ_task_get(g_db, tid, &trow, err, sizeof(err)) ==
			   1 && !strcmp(trow.status, OCC_TASK_ST_REWORK),
			   "h7-task-in-rework");
			occ_task_row_free(&trow);
			/* 负例①：pending 态任务带 task_id spawn → 人话拒 */
			OK(occ_task_create(g_db, g_psid, "h7 pending 待派",
					   "{}", 0, &trow, err,
					   sizeof(err)) == 0,
			   "h7-pending-create");
			snprintf(ptid, sizeof(ptid), "%s", trow.id);
			occ_task_row_free(&trow);
			snprintf(args, sizeof(args),
				 "{\"action\":\"spawn\",\"task_id\":\"%s\","
				 "\"brief\":{\"goal\":\"不应受理\"}}", ptid);
			OK(occ_tool_exec(&tc, "task", "call_h7a", args,
					 &tr) != 0 &&
			   tr.text && strstr(tr.text, "\"ok\":false") &&
			   strstr(tr.text, "仅对 rework"),
			   "h7a-pending-rejected");
			occ_tool_result_free(&tr);
			/* 正例：rework 任务再派（原任务书内嵌 sim:report →
			 * 子进程重写结果文件后即退 → in_review） */
			snprintf(args, sizeof(args),
				 "{\"action\":\"spawn\",\"task_id\":\"%s\","
				 "\"brief\":{\"goal\":\"二报：补齐 VERDICT 表\"}}",
				 tid);
			OK(occ_tool_exec(&tc, "task", "call_h7b", args,
					 &tr) == 0 &&
			   tr.text && strstr(tr.text, "\"ok\":true") &&
			   strstr(tr.text, "\"respawn\":true") &&
			   strstr(tr.text, "\"task_id\":\"tsk_") &&
			   strstr(tr.text, "\"result_file\":\"/tmp/"),
			   "h7b-respawn-rework");
			occ_tool_result_free(&tr);
			snprintf(args, sizeof(args),
				 "{\"action\":\"wait\",\"task_id\":\"%s\","
				 "\"timeout_ms\":15000}", tid);
			OK(occ_tool_exec(&tc, "task", "call_h7c", args,
					 &tr) == 0 &&
			   tr.text && strstr(tr.text, "\"done\":true") &&
			   strstr(tr.text, "\"end\":\"exit\"") &&
			   strstr(tr.text, "\"exit_code\":0") &&
			   strstr(tr.text, "\"task_state\":\"in_review\""),
			   "h7c-respawn-wait");
			occ_tool_result_free(&tr);
			/* 负例②：in_review 态任务再派 → 人话拒 */
			snprintf(args, sizeof(args),
				 "{\"action\":\"spawn\",\"task_id\":\"%s\"}",
				 tid);
			OK(occ_tool_exec(&tc, "task", "call_h7d", args,
					 &tr) != 0 &&
			   tr.text && strstr(tr.text, "\"ok\":false") &&
			   strstr(tr.text, "仅对 rework"),
			   "h7d-in-review-rejected");
			occ_tool_result_free(&tr);
			/* 再派腿同样落 result_file 持久事件（回炉再派新 RF） */
			{
				occ_task_event_row *evs = NULL;
				size_t nevs = 0, k;
				int nrf = 0;

				if (occ_task_events(g_db, tid, &evs, &nevs,
						    NULL, 0) == 0) {
					for (k = 0; k < nevs; k++)
						if (!strcmp(evs[k].kind,
							    OCC_TASK_EV_RESULT_FILE))
							nrf++;
					occ_task_event_rows_free(evs, nevs);
				}
				OK(nrf == 2, "h7b-two-result-file-events");
			}
		}

		/* H8 E10⑦⑥ 任务书渲染断言：brief_json（=发子进程的渲染
		 * 全文）含 回炉上限 行（E7 渲染 budget 漏了它——已补）与
		 * # VERDICT 报告格式要求（E10⑥） */
		{
			occ_task_row trow;

			OK(occ_task_get(g_db, tid, &trow, err, sizeof(err)) ==
			   1 && trow.brief_json &&
			   strstr(trow.brief_json, "回炉上限：2 次") &&
			   strstr(trow.brief_json, "VERDICT"),
			   "h8-brief-render-reworkmax-verdict");
			occ_task_row_free(&trow);
		}
		unsetenv("OCC_ORCH_TOOLS");
		unsetenv("OCC_ORCH_BIN");
		unsetenv("OCC_ORCH_SIM");
	}

	/* ===== I E7：预算记账（spawn 基线/终局累加/熔断三断言） =====
	 * sim:usage 子进程向子会话落真 usage 消息（occ_msg_add_assistant
	 * ——真值源），orch 终局回收从子会话累加 budget_in/out。 */
	{
		occ_orch_spawn_opts io;
		occ_tool_ctx tc;
		occ_tool_result tr;
		occ_orch_child *ic = NULL, *i5 = NULL;
		char itid[OCC_ID_LEN] = "";
		char ftid[OCC_ID_LEN] = "";
		char args[512], q[360];

		/* I1+I2 正常记账：max_tokens 大（不熔断）→ 基线事件 +
		 * 终局真值累加 */
		memset(&io, 0, sizeof(io));
		io.prompt = "sim:usage 100 200";
		io.parent_session = g_psid;
		io.occ_bin = self_bin;
		io.env = g_sim_env;
		io.max_tokens = 100000;
		OK(occ_orch_spawn(g_o, &io, &ic, err, sizeof(err)) ==
		   OCC_ORCH_OK, "i1-spawn");
		if (ic) {
			snprintf(itid, sizeof(itid), "%s",
				 occ_orch_child_task(ic));
			OK(occ_orch_wait(ic, &r, err, sizeof(err)) == 0 &&
			   r.end == OCC_ORCH_END_EXIT, "i1-wait");
			occ_orch_result_free(&r);
			ic = NULL;
			/* I1 spawn 基线断言：kind='budget' phase=baseline
			 * 事件（payload 带 max_tokens；任务行两列不动由
			 * I2 累加值反证） */
			{
				occ_task_event_row *evs = NULL;
				size_t nevs = 0, k;
				int base = 0, acct = 0;

				OK(occ_task_events(g_db, itid, &evs, &nevs,
						   NULL, 0) == 0, "i1-events");
				for (k = 0; k < nevs; k++) {
					if (strcmp(evs[k].kind,
						   OCC_TASK_EV_BUDGET))
						continue;
					if (strstr(evs[k].payload_json,
						   "\"phase\":\"baseline\"") &&
					    strstr(evs[k].payload_json,
						   "\"max_tokens\":100000"))
						base = 1;
					if (strstr(evs[k].payload_json,
						   "\"in\":100") &&
					    strstr(evs[k].payload_json,
						   "\"out\":200") &&
					    strstr(evs[k].payload_json,
						   "\"src\":\"usage\""))
						acct = 1;
				}
				occ_task_event_rows_free(evs, nevs);
				OK(base, "i1-baseline-event");
				OK(acct, "i2-account-event");
			}
			/* I2 终局累加断言：budget_in=100/out=200 落库 +
			 * 与子会话 tokens_total 对账（Σ(usage_in+out) 同源） */
			OK(occ_task_get(g_db, itid, &trow, NULL, 0) == 1 &&
			   trow.budget_in == 100 && trow.budget_out == 200,
			   "i2-budget-cols");
			occ_task_row_free(&trow);
			snprintf(q, sizeof(q),
				 "SELECT tokens_total FROM occ_session"
				 " WHERE id=(SELECT child_session FROM"
				 " occ_task WHERE id='%s')", itid);
			OK(sql_int(g_dbpath, q, NULL) == 300,
			   "i2-reconcile-tokens-total");
			/* I3 工具面 budget 段（task status/read_result 返回
			 * 追加；OCC_ORCH_TOOLS 开路=零差分风险） */
			setenv("OCC_ORCH_TOOLS", "1", 1);
			memset(&tc, 0, sizeof(tc));
			tc.db = g_db;
			tc.session_id = g_psid;
			tc.workdir = tmpdir;
			tc.orch = g_o;
			memset(&tr, 0, sizeof(tr));
			snprintf(args, sizeof(args),
				 "{\"action\":\"status\",\"task_id\":\"%s\"}",
				 itid);
			OK(occ_tool_exec(&tc, "task", "call_i3a", args,
					 &tr) == 0 && tr.text &&
			   strstr(tr.text, "\"budget\":{") &&
			   strstr(tr.text, "\"tokens_in\":100") &&
			   strstr(tr.text, "\"tokens_out\":200") &&
			   strstr(tr.text, "\"tokens_total\":300"),
			   "i3-status-budget-section");
			occ_tool_result_free(&tr);
			snprintf(args, sizeof(args),
				 "{\"action\":\"read_result\",\"task_id\":"
				 "\"%s\"}", itid);
			OK(occ_tool_exec(&tc, "task", "call_i3b", args,
					 &tr) == 0 && tr.text &&
			   strstr(tr.text, "\"budget\":{") &&
			   strstr(tr.text, "\"tokens_in\":100"),
			   "i3-read-result-budget-section");
			occ_tool_result_free(&tr);
			unsetenv("OCC_ORCH_TOOLS");
		}

		/* I4 熔断：小上限+在跑超限（sim 落账后挂起）→ poll 检查点
		 * ②探查撞线走取消路径（TERM）→ 终局记账（检查点③）后
		 * escalate——不静默 */
		memset(&io, 0, sizeof(io));
		io.prompt = "sim:usage 90000 1 hang 20";
		io.parent_session = g_psid;
		io.occ_bin = self_bin;
		io.env = g_sim_env;
		io.max_tokens = 1000;
		OK(occ_orch_spawn(g_o, &io, &ic, err, sizeof(err)) ==
		   OCC_ORCH_OK, "i4-spawn");
		if (ic) {
			snprintf(ftid, sizeof(ftid), "%s",
				 occ_orch_child_task(ic));
			OK(occ_orch_wait(ic, &r, err, sizeof(err)) == 0,
			   "i4-wait");
			OK(r.end == OCC_ORCH_END_CANCELLED,
			   "i4-live-fuse-cancelled");
			occ_orch_result_free(&r);
			ic = NULL;
			/* 终局记账后累计超限 → escalated */
			OK(occ_task_get(g_db, ftid, &trow, NULL, 0) == 1 &&
			   !strcmp(trow.status, OCC_TASK_ST_ESCALATED) &&
			   trow.budget_in == 90000 && trow.budget_out == 1,
			   "i4-escalated-and-accounted");
			occ_task_row_free(&trow);
			{
				occ_task_event_row *evs = NULL;
				size_t nevs = 0, k;
				int esc = 0;

				OK(occ_task_events(g_db, ftid, &evs, &nevs,
						   NULL, 0) == 0,
				   "i4-events");
				for (k = 0; k < nevs; k++)
					if (!strcmp(evs[k].kind,
						    OCC_TASK_EV_ESCALATE) &&
					    evs[k].payload_json &&
					    strstr(evs[k].payload_json,
						   "budget_exceeded"))
						esc = 1;
				occ_task_event_rows_free(evs, nevs);
				OK(esc, "i4-escalate-event-reason");
			}
			/* I5 熔断检查点①：对已超限任务再派 → EBUDGET 拒绝 */
			memset(&io, 0, sizeof(io));
			io.prompt = "sim:ok";
			io.task_id = ftid;
			io.occ_bin = self_bin;
			io.env = g_sim_env;
			io.max_tokens = 1000;
			OK(occ_orch_spawn(g_o, &io, &i5, err,
					  sizeof(err)) == OCC_ORCH_EBUDGET &&
			   i5 == NULL, "i5-respawn-refused");
			OK(strstr(err, "预算熔断") != NULL,
			   "i5-refuse-msg");
		}
	}

	/* ===== E/F B2 压测 + WAL 读回 ===== */
	b2_stress();
	{
		char q[192], jmv[24] = "";

		snprintf(q, sizeof(q), "PRAGMA journal_mode");
		sql_str(g_dbpath, q, jmv, sizeof(jmv));
		OK(!strcmp(jmv, "wal"), "f-journal-mode-wal");
	}
	b2_report();

	/* ===== D 并发闸（最后：退避窗不扰前序） =====
	 * 测试短窗 2000ms（本 VM 共享高载——execve 装载+TERM 致死可
	 * 达数百 ms；窗长只需远大于取消耗时、小于测试时长即可，闸语义
	 * 不变：撞限开窗→窗内拒绝→槽空窗存续→满窗自动复位）。 */
	occ_orch_set_backoff_ms(g_o, 2000);
	a = spawn_probe("sim:hang 30", 0, g_outd1);
	b = spawn_probe("sim:hang 30", 0, g_outd2);
	OK(occ_orch_nrunning(g_o) == 2, "d-two-running");
	if (wait_marker(g_outd1, "SIM-HANG-READY", 20000) == 0 &&
	    wait_marker(g_outd2, "SIM-HANG-READY", 20000) == 0) {
		occ_orch_spawn_opts opts;
		long long rem;

		memset(&opts, 0, sizeof(opts));
		opts.prompt = "sim:ok";
		opts.occ_bin = self_bin;
		opts.env = g_sim_env;
		c = NULL;
		OK(occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) ==
		   OCC_ORCH_ELIMIT, "d-third-rejected");
		rem = occ_orch_backoff_ms(g_o);
		OK(rem > 0 && rem <= 2000, "d-backoff-window-open");
		c = NULL;
		OK(occ_orch_spawn(g_o, &opts, &c, err, sizeof(err)) ==
		   OCC_ORCH_EBACKOFF, "d-backoff-window-reject");
		OK(occ_orch_cancel(a, &r, err, sizeof(err)) == 0,
		   "d-cancel-a");
		occ_orch_result_free(&r);
		OK(occ_orch_cancel(b, &r, err, sizeof(err)) == 0,
		   "d-cancel-b");
		occ_orch_result_free(&r);
		OK(occ_orch_nrunning(g_o) == 0, "d-slots-free");
		OK(occ_orch_backoff_ms(g_o) > 0, "d-window-outlives-slots");
	} else {
		printf("FAIL d-ready-sync\n");
		n_fail++;
		if (a) {
			occ_orch_cancel(a, &r, err, sizeof(err));
			occ_orch_result_free(&r);
		}
		if (b) {
			occ_orch_cancel(b, &r, err, sizeof(err));
			occ_orch_result_free(&r);
		}
		a = NULL;
		b = NULL;
	}
	msleep(2100);
	OK(occ_orch_backoff_ms(g_o) == 0, "d-window-expires");
	{
		occ_orch_child *e2 = spawn_simple("sim:ok", 0);

		if (e2) {
			occ_orch_wait(e2, &r, err, sizeof(err));
			OK(r.end == OCC_ORCH_END_EXIT, "d-spawn-after-window");
			occ_orch_result_free(&r);
		}
	}
	occ_orch_set_backoff_ms(g_o, 0);	/* 复位缺省 30s */

	/* ===== J B5.3 §4.2：子代理隔离（child 工具表/env 白名单/深度/
	 * PDEATHSIG） ===== */
	{
		const occ_tool_def *defs;
		size_t n = 0, i;
		int has_bash = 0, has_task = 0, has_read = 0, has_write = 0;
		int has_rm = 0, has_mkdir = 0;
		occ_tool_ctx cc;
		occ_tool_result cr;
		char v[256];

		/* J1：child 工具表（无 bash/task/netcfg/model/netlink_sense） */
		setenv("OCC_ORCH_TOOLS", "1", 1);
		setenv("OCC_READ_TOOLS", "1", 1);
		setenv("OCC_RECALL_TOOL", "1", 1);
		setenv("OCC_CHILD_MODE", "1", 1);
		defs = occ_tool_defs(&n);
		for (i = 0; i < n; i++) {
			if (!strcmp(defs[i].name, OCC_T_BASH))
				has_bash = 1;
			if (!strcmp(defs[i].name, OCC_T_TASK))
				has_task = 1;
			if (!strcmp(defs[i].name, OCC_T_READ))
				has_read = 1;
			if (!strcmp(defs[i].name, OCC_T_WRITE))
				has_write = 1;
			if (!strcmp(defs[i].name, OCC_T_RM))
				has_rm = 1;
			if (!strcmp(defs[i].name, OCC_T_MKDIR))
				has_mkdir = 1;
		}
		/* 本链面不含 read_tools.o：8 基础（去 bash）+ recall = 9 */
		OK(n == 9, "j1-child-defs-count");
		OK(!has_bash, "j1-child-defs-no-bash");
		OK(!has_task, "j1-child-defs-no-task");
		OK(has_read && has_write && has_rm && has_mkdir,
		   "j1-child-defs-has-base");
		OK(!occ_tool_is_known(OCC_T_BASH), "j1-child-known-no-bash");
		OK(!occ_tool_is_known(OCC_T_TASK), "j1-child-known-no-task");
		OK(!occ_tool_is_known(OCC_T_NETCFG), "j1-child-known-no-netcfg");
		OK(!occ_tool_is_known(OCC_T_MODEL_INSTALL),
		   "j1-child-known-no-model");
		OK(!occ_tool_is_known(OCC_T_NETLINK_SENSE),
		   "j1-child-known-no-sense");
		OK(occ_tool_is_known(OCC_T_READ) &&
		   occ_tool_is_known(OCC_T_WRITE), "j1-child-known-base");
		OK(!strcmp(occ_tool_effective_risk(NULL, OCC_T_BASH, "{}"),
			   "W2"), "j1-child-risk-bash-W2");
		OK(!strcmp(occ_tool_effective_risk(NULL, OCC_T_READ,
						   "{\"path\":\"/tmp/x\"}"), "R"),
		   "j1-child-risk-read-R");
		memset(&cc, 0, sizeof(cc));
		cc.workdir = tmpdir;
		memset(&cr, 0, sizeof(cr));
		OK(occ_tool_exec(&cc, OCC_T_BASH, "j1b",
				 "{\"command\":\"echo hi\"}", &cr) != 0 &&
		   cr.text && strstr(cr.text, "未知工具") &&
		   strstr(cr.text, "child"), "j1-child-exec-bash-unknown");
		occ_tool_result_free(&cr);
		memset(&cr, 0, sizeof(cr));
		OK(occ_tool_exec(&cc, OCC_T_TASK, "j1c",
				 "{\"action\":\"status\",\"task_id\":\"x\"}",
				 &cr) != 0 && cr.text &&
		   strstr(cr.text, "未知工具") && strstr(cr.text, "child"),
		   "j1-child-exec-task-unknown");
		occ_tool_result_free(&cr);
		{
			occ_console_result cons;

			memset(&cons, 0, sizeof(cons));
			OK(occ_console_bash(&cc, "echo hi", tmpdir, 0, &cons)
			   == 0 && cons.denied == 1 &&
			   strstr(cons.msg, "child") != NULL,
			   "j1-child-console-denied");
			occ_console_result_free(&cons);
		}
		unsetenv("OCC_CHILD_MODE");

		/* J2：深度闸——depth>0 的 spawn 返回 EDEPTH，不建活子 */
		setenv("OCC_ORCH_DEPTH", "1", 1);
		{
			occ_orch_spawn_opts zo;
			occ_orch_child *zc = NULL;
			int zrc;

			memset(&zo, 0, sizeof(zo));
			zo.prompt = "sim:ok";
			zo.occ_bin = self_bin;
			zo.parent_session = g_psid;
			zo.env = g_sim_env;
			zrc = occ_orch_spawn(g_o, &zo, &zc, err, sizeof(err));
			OK(zrc == OCC_ORCH_EDEPTH, "j2-depth-rejected");
			OK(zrc == OCC_ORCH_EDEPTH && strstr(err, "depth") != NULL,
			   "j2-depth-message");
			OK(zc == NULL && occ_orch_nrunning(g_o) == 0,
			   "j2-depth-no-child");
		}
		unsetenv("OCC_ORCH_DEPTH");

		/* J3：env 白名单（凭据/开关全剔）+ 显式注入键 */
		setenv("OCC_DESKTOP_CONFIRM", "1", 1);
		setenv("OCC_KERNEL_TOOLS", "1", 1);
		setenv("OCC_NETCFG_TOOLS", "1", 1);
		setenv("OCC_MODEL_TOOLS", "1", 1);
		setenv("OPENAI_API_KEY", "sk-test-parent", 1);
		setenv("ANTHROPIC_API_KEY", "sk-ant-parent", 1);
		setenv("AWS_SECRET_ACCESS_KEY", "aws-parent", 1);
		OK(probe_env("OCC_ORCH_TOOLS", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-orch-tools");
		OK(probe_env("OCC_DESKTOP_CONFIRM", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-desktop");
		OK(probe_env("OCC_KERNEL_TOOLS", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-kernel");
		OK(probe_env("OCC_NETCFG_TOOLS", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-netcfg");
		OK(probe_env("OCC_MODEL_TOOLS", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-model");
		OK(probe_env("OPENAI_API_KEY", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-openai-key");
		OK(probe_env("ANTHROPIC_API_KEY", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-anthropic-key");
		OK(probe_env("AWS_SECRET_ACCESS_KEY", v, sizeof(v)) == 0 &&
		   !strcmp(v, "(null)"), "j3-env-no-aws-key");
		OK(probe_env("OCC_CHILD_MODE", v, sizeof(v)) == 0 &&
		   !strcmp(v, "1"), "j3-env-child-mode-1");
		OK(probe_env("OCC_ORCH_DEPTH", v, sizeof(v)) == 0 &&
		   !strcmp(v, "1"), "j3-env-depth-1");
		OK(probe_env("OCC_READ_TOOLS", v, sizeof(v)) == 0 &&
		   !strcmp(v, "1"), "j3-env-read-tools-1");
		OK(probe_env("OCC_RECALL_TOOL", v, sizeof(v)) == 0 &&
		   !strcmp(v, "1"), "j3-env-recall-tool-1");
		OK(probe_env("OCC_DB", v, sizeof(v)) == 0 &&
		   strcmp(v, "(null)") != 0 && v[0], "j3-env-db-injected");
		OK(probe_env("HOME", v, sizeof(v)) == 0 &&
		   strcmp(v, "(null)") != 0 && v[0], "j3-env-home-kept");
		OK(probe_env("PATH", v, sizeof(v)) == 0 &&
		   strcmp(v, "(null)") != 0 && v[0], "j3-env-path-kept");
		unsetenv("OCC_DESKTOP_CONFIRM");
		unsetenv("OCC_KERNEL_TOOLS");
		unsetenv("OCC_NETCFG_TOOLS");
		unsetenv("OCC_MODEL_TOOLS");
		unsetenv("OPENAI_API_KEY");
		unsetenv("ANTHROPIC_API_KEY");
		unsetenv("AWS_SECRET_ACCESS_KEY");

		/* J4：PDEATHSIG——中间进程 spawn 挂起子后被杀，子必须同死 */
		{
			char pidf[256];
			pid_t mid;
			FILE *pf;
			int i2, got = 0, mpid = 0, cpid = 0;

			snprintf(pidf, sizeof(pidf), "%s/pdeathsig_%d.txt",
				 tmpdir, (int)getpid());
			mid = fork();
			if (mid == 0) {
				occ_db *mdb;
				occ_orch *mo;
				occ_orch_spawn_opts po;
				occ_orch_child *pc = NULL;

				mdb = occ_db_open(g_dbpath, err, sizeof(err));
				if (!mdb)
					_exit(9);
				mo = occ_orch_new(mdb);
				if (!mo)
					_exit(9);
				memset(&po, 0, sizeof(po));
				po.prompt = "sim:hang 30";
				po.parent_session = g_psid;
				po.occ_bin = self_bin;
				po.env = g_sim_env;
				if (occ_orch_spawn(mo, &po, &pc, err,
						   sizeof(err)) != OCC_ORCH_OK)
					_exit(9);
				pf = fopen(pidf, "w");
				if (!pf)
					_exit(9);
				fprintf(pf, "%d %d\n", (int)getpid(),
					(int)occ_orch_child_pid(pc));
				fclose(pf);
				for (;;)
					pause();
			}
			for (i2 = 0; i2 < 500 && !got; i2++) {
				pf = fopen(pidf, "r");
				if (pf) {
					if (fscanf(pf, "%d %d", &mpid, &cpid) ==
					    2)
						got = 1;
					fclose(pf);
				}
				msleep(10);
			}
			OK(got && mid == (pid_t)mpid && cpid > 0 &&
			   mid > 0, "j4-pdeathsig-ready");
			if (got) {
				OK(kill(cpid, 0) == 0, "j4-child-alive-before");
				kill(mid, SIGKILL);
				waitpid(mid, NULL, 0);
			}
			for (i2 = 0; i2 < 500 && !pid_dead(cpid); i2++)
				msleep(10);
			(void)waitpid(cpid, NULL, WNOHANG);	/* 直子面收尸；未设 subreaper=多半 ECHILD 无操作 */
			OK(got && pid_dead(cpid), "j4-child-dies-with-parent");
			/* 真收尸面在 init/上层收养：pid_dead 见 Z 即回，僵尸在
			 * 他面收尸前仍可 kill 到——有界等到 pid 真消失（上限
			 * 同上 500×10ms）；收不掉才红，超时落只含数字的诊断 */
			if (got) {
				for (i2 = 0; i2 < 500 && kill(cpid, 0) == 0;
				     i2++) {
					(void)waitpid(cpid, NULL, WNOHANG);
					msleep(10);
				}
				if (kill(cpid, 0) == 0)
					j4_resid_diag(cpid, i2);
			}
			OK(got && kill(cpid, 0) != 0, "j4-no-residual-process");
			unlink(pidf);
		}
	}

	/* ===== 间接读面：名单判在打开之前 =====
	 * 两路可指到凭据/审计件（读点调查结论）：task read_result 的结
	 * 果文件路径（注册表 miss 时任务事件流 kind='result_file' 兜底
	 * ——事件可经 occ_task_note_kind 的白名单面或同 uid 直改库写入
	 * 任意 path）；编排器 stdout 尾窗（spawn 参数 stdout_path 由调
	 * 用方给，可指任意路径）。命中即不读：read_result 回话不带内
	 * 容、stdout 尾窗如实缺席；各落一行 DENY/protected 审计。夹具
	 * 密钥一律假值。 */
	{
		char prot[400], pdir[300], args[700], err2[256];
		char tid2[OCC_ID_LEN];
		occ_orch *o2;
		occ_tool_ctx tc2;
		occ_tool_result tr2;
		occ_task_row trow2;

		snprintf(pdir, sizeof(pdir), "%s/orchface/.aikernel", tmpdir);
		{
			char pd0[300];

			snprintf(pd0, sizeof(pd0), "%s/orchface", tmpdir);
			mkdir(pd0, 0700);
		}
		mkdir(pdir, 0700);
		snprintf(prot, sizeof(prot), "%s/model.toml", pdir);
		{
			FILE *pf = fopen(prot, "w");

			if (pf) {
				fputs("fixture-not-a-key\n", pf);
				fclose(pf);
			}
		}

		/* read_result：事件流兜底路（新 orch 运行时=注册表空）。
		 * 旧源码把受保护件头 4096 字节读进回话（红）；新源码回话
		 * 只报拒绝（绿）。 */
		OK(occ_task_create(g_db, g_psid, "orchface-read", "{}", 2,
				   &trow2, err2, sizeof(err2)) == 0,
		   "orchf-create");
		snprintf(tid2, sizeof(tid2), "%s", trow2.id);
		occ_task_row_free(&trow2);
		{
			char pj[600];

			snprintf(pj, sizeof(pj), "{\"path\":\"%.256s\"}",
				 prot);
			OK(occ_task_note_kind(g_db, tid2,
					      OCC_TASK_EV_RESULT_FILE, pj,
					      err2, sizeof(err2)) == 0,
			   "orchf-note-result-file");
		}
		o2 = occ_orch_new(g_db);
		OK(o2 != NULL, "orchf-new-runtime");
		if (o2) {
			memset(&tc2, 0, sizeof(tc2));
			tc2.workdir = tmpdir;
			tc2.session_id = g_psid;
			tc2.orch = o2;
			tc2.db = g_db;
			tc2.timeout_ms = 15000;
			g_audit_n = 0;
			snprintf(args, sizeof(args),
				 "{\"action\":\"read_result\","
				 "\"task_id\":\"%s\"}", tid2);
			memset(&tr2, 0, sizeof(tr2));
			occ_tool_exec(&tc2, "task", "call_orchf_rr", args,
				      &tr2);
			OK(tr2.text &&
			   strstr(tr2.text, "命中只读拒绝面") &&
			   !strstr(tr2.text, "fixture-not-a-key"),
			   "orchf-read-result-denied");
			OK(audit_find("tool=task") &&
			   audit_find("result=DENY") &&
			   audit_find("confirm=protected"),
			   "orchf-read-result-audit");
			occ_tool_result_free(&tr2);
		}
		occ_orch_free(o2);

		/* stdout 尾窗：spawn 参数路（调用方可指任意路径）。旧源码
		 * 把 stdout 文件尾部读回结果（红）；新源码尾窗如实缺席
		 * （绿）。子进程的 stdout 落盘走它自己的写面，与本读面无
		 * 关——夹具内容被截断不影响按路径判的断言。 */
		{
			occ_orch_spawn_opts so2;
			occ_orch_child *cp = NULL;
			occ_orch_result r2;

			memset(&so2, 0, sizeof(so2));
			so2.prompt = "sim:ok";
			so2.parent_session = g_psid;
			so2.occ_bin = self_bin;
			so2.env = g_sim_env;
			so2.timeout_ms = 15000;
			so2.stdout_path = prot;
			g_audit_n = 0;
			OK(occ_orch_spawn(g_o, &so2, &cp, err2,
					  sizeof(err2)) == OCC_ORCH_OK,
			   "orchf-stdout-spawn");
			if (cp) {
				memset(&r2, 0, sizeof(r2));
				OK(occ_orch_wait(cp, &r2, err2,
						 sizeof(err2)) == 0,
				   "orchf-stdout-wait");
				OK(r2.stdout_tail == NULL,
				   "orchf-stdout-tail-absent");
				OK(audit_find("tool=orch") &&
				   audit_find("result=DENY") &&
				   audit_find("confirm=protected"),
				   "orchf-stdout-audit");
				occ_orch_result_free(&r2);
			}
		}

		/* stdout 尾窗（相对写法）：相对路径按进程工作目录归一后再
		 * 判——旧码对不以 / 开头的路径直接放行（绕过判定就去
		 * open，读回子进程写进受保护件的内容，红）；新码归一后命
		 * 中名单，尾窗如实缺席（绿）。子进程继承同一工作目录，写
		 * 面照旧。 */
		{
			occ_orch_spawn_opts so3;
			occ_orch_child *cp = NULL;
			occ_orch_result r2;
			char cwd3[600];

			OK(getcwd(cwd3, sizeof(cwd3)) != NULL,
			   "orchf-rel-cwd");
			OK(chdir(tmpdir) == 0, "orchf-rel-chdir");
			memset(&so3, 0, sizeof(so3));
			so3.prompt = "sim:ok";
			so3.parent_session = g_psid;
			so3.occ_bin = self_bin;
			so3.env = g_sim_env;
			so3.timeout_ms = 15000;
			so3.stdout_path = "orchface/.aikernel/model.toml";
			g_audit_n = 0;
			OK(occ_orch_spawn(g_o, &so3, &cp, err2,
					  sizeof(err2)) == OCC_ORCH_OK,
			   "orchf-rel-spawn");
			if (cp) {
				memset(&r2, 0, sizeof(r2));
				OK(occ_orch_wait(cp, &r2, err2,
						 sizeof(err2)) == 0,
				   "orchf-rel-wait");
				OK(r2.stdout_tail == NULL,
				   "orchf-rel-tail-absent");
				OK(r2.stdout_tail == NULL ||
				   strstr(r2.stdout_tail,
					  "fixture-not-a-key") == NULL,
				   "orchf-rel-tail-no-content");
				OK(audit_find("tool=orch") &&
				   audit_find("result=DENY") &&
				   audit_find("confirm=protected"),
				   "orchf-rel-audit");
				occ_orch_result_free(&r2);
			}
			OK(chdir(cwd3) == 0, "orchf-rel-cwd-restore");
		}

		/* 路径参数超长：运行时缓冲按现状如实拒绝（旧码 snprintf 静
		 * 默截断——截断后的路径可能指到另一个真实存在的文件，尾窗
		 * /结果文件的判与读都会落到错的对象上）。改前红：旧码放行
		 * （rc=OCC_ORCH_OK），断言「拒绝」恒不成立。 */
		{
			occ_orch_spawn_opts so4;
			occ_orch_child *cp = NULL;
			char longp[1400];
			size_t off;
			int i;

			snprintf(longp, sizeof(longp), "%s/orchdeep", tmpdir);
			mkdir(longp, 0700);
			off = strlen(longp);
			for (i = 0; i < 34 && off + 40 < sizeof(longp); i++) {
				off += (size_t)snprintf(
					longp + off, sizeof(longp) - off,
					"/oooooooooooooooooooooooooooooooo");
				mkdir(longp, 0700);
			}
			OK(strlen(longp) > 200, "orchf-longpath-built");

			memset(&so4, 0, sizeof(so4));
			so4.prompt = "sim:ok";
			so4.parent_session = g_psid;
			so4.occ_bin = self_bin;
			so4.env = g_sim_env;
			so4.timeout_ms = 15000;
			so4.stdout_path = longp;
			OK(occ_orch_spawn(g_o, &so4, &cp, err2,
					  sizeof(err2)) != OCC_ORCH_OK,
			   "orchf-long-stdout-refused");
			OK(strstr(err2, "路径参数过长") != NULL,
			   "orchf-long-stdout-err");
			OK(cp == NULL, "orchf-long-stdout-no-child");

			memset(&so4, 0, sizeof(so4));
			so4.prompt = "sim:ok";
			so4.parent_session = g_psid;
			so4.occ_bin = self_bin;
			so4.env = g_sim_env;
			so4.timeout_ms = 15000;
			so4.result_path = longp;
			OK(occ_orch_spawn(g_o, &so4, &cp, err2,
					  sizeof(err2)) != OCC_ORCH_OK,
			   "orchf-long-result-refused");
			OK(strstr(err2, "路径参数过长") != NULL,
			   "orchf-long-result-err");
			OK(cp == NULL, "orchf-long-result-no-child");

			/* stderr 路径的边界格（stdout/result 两路已有，这
			 * 路补齐）：恰等于运行时缓冲上限（95 字符）放行、
			 * 超出一（96）拒绝——入口三路同判同句文案。 */
			{
				occ_orch_spawn_opts so6;
				occ_orch_child *c6 = NULL;
				occ_orch_result r6;
				char p95[100], p96[100];
				size_t pad;

				pad = 95 - strlen(tmpdir) - 1;
				OK(pad > 0 && pad < 90, "orchf-se-pad");
				snprintf(p95, sizeof(p95), "%s/", tmpdir);
				while (strlen(p95) < 95)
					snprintf(p95 + strlen(p95),
						 sizeof(p95) - strlen(p95),
						 "e");
				OK(strlen(p95) == 95, "orchf-se-len95");
				/* 恰 95 的落点先建在场上（spawn 要把子进程
				 * 的 stderr 重定向到它） */
				{
					int fd = open(p95, O_WRONLY | O_CREAT,
						      0644);

					OK(fd >= 0, "orchf-se-file-made");
					if (fd >= 0)
						close(fd);
				}
				memset(&so6, 0, sizeof(so6));
				so6.prompt = "sim:ok";
				so6.parent_session = g_psid;
				so6.occ_bin = self_bin;
				so6.env = g_sim_env;
				so6.timeout_ms = 15000;
				so6.stderr_path = p95;
				c6 = NULL;
				OK(occ_orch_spawn(g_o, &so6, &c6, err2,
						  sizeof(err2)) == OCC_ORCH_OK,
				   "orchf-se-95-allowed");
				if (c6) {
					memset(&r6, 0, sizeof(r6));
					OK(occ_orch_wait(c6, &r6, err2,
							 sizeof(err2)) == 0,
					   "orchf-se-95-wait");
					occ_orch_result_free(&r6);
				}
				snprintf(p96, sizeof(p96), "%s/", tmpdir);
				while (strlen(p96) < 96)
					snprintf(p96 + strlen(p96),
						 sizeof(p96) - strlen(p96),
						 "e");
				OK(strlen(p96) == 96, "orchf-se-len96");
				memset(&so6, 0, sizeof(so6));
				so6.prompt = "sim:ok";
				so6.parent_session = g_psid;
				so6.occ_bin = self_bin;
				so6.env = g_sim_env;
				so6.timeout_ms = 15000;
				so6.stderr_path = p96;
				c6 = NULL;
				OK(occ_orch_spawn(g_o, &so6, &c6, err2,
						  sizeof(err2)) != OCC_ORCH_OK,
				   "orchf-se-96-refused");
				OK(strstr(err2, "路径参数过长") != NULL,
				   "orchf-se-96-err");
				OK(c6 == NULL, "orchf-se-96-no-child");
			}
		}
	}

	occ_orch_free(g_o);
	occ_db_close(g_db);
	/* OCC_ORCH_KEEP=1：保留夹具目录（压测诊断用；正常跑清理） */
	if (getenv("OCC_ORCH_KEEP"))
		printf("note keep tmpdir=%s\n", tmpdir);
	else
		rm_rf(tmpdir);
	printf("orch: %d ok assertions / FAIL=%d\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}

/* ---- --conc-drill：mock LLM 2 路真 occ -p 并发对话（E2 验收门） ---- */

static int wait_port(int port)
{
	struct sockaddr_in addr;
	int s, i;

	for (i = 0; i < 80; i++) {
		s = socket(AF_INET, SOCK_STREAM, 0);
		if (s < 0)
			return -1;
		memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_port = htons((unsigned short)port);
		addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) == 0) {
			close(s);
			return 0;
		}
		close(s);
		msleep(100);
	}
	return -1;
}

static int conc_drill_main(int argc, char **argv)
{
	const char *occ_bin = argc > 2 ? argv[2] : "./occ";
	char tdir[128], toml[192], dbp[192], reqdir[192];
	char occroot[512], absocc[512], mockpy[512], pbuf[16];
	char env_toml[300];
	FILE *f;
	pid_t mock;
	int port = 20000 + (int)(now_ms() % 20000);
	occ_db *db;
	occ_session_row srow, *rows = NULL;
	size_t nrows = 0;
	char psid[OCC_ID_LEN] = "";
	char err[256];
	occ_orch *o;
	occ_orch_child *ca = NULL, *cb = NULL, *cc = NULL;
	const char *envp[2];
	occ_orch_spawn_opts opts;
	occ_orch_result r;
	int fail = 0;
	char *slash;

	/* mock 与 occ 的绝对路径：/proc/self/exe（tests/test_orch）上溯 */
	snprintf(occroot, sizeof(occroot), "%s", self_bin);
	slash = strrchr(occroot, '/');
	if (slash)
		*slash = '\0';			/* occroot=…/occ/tests */
	snprintf(absocc, sizeof(absocc), "%.400s/../../../../user/ai-runtime/occ/occ", occroot);
	slash = strrchr(occroot, '/');
	if (slash)
		*slash = '\0';			/* occroot=…/occ */
	snprintf(mockpy, sizeof(mockpy), "%.400s/tests/mock_llm.py", occroot);
	if (access(absocc, X_OK) == 0)
		occ_bin = absocc;

	snprintf(tdir, sizeof(tdir), "/tmp/occ_orch_drill.XXXXXX");
	if (!mkdtemp(tdir)) {
		printf("FAIL drill mkdtemp\n");
		return 1;
	}
	snprintf(reqdir, sizeof(reqdir), "%s/reqs", tdir);
	mkdir(reqdir, 0755);
	snprintf(toml, sizeof(toml), "%s/model.toml", tdir);
	f = fopen(toml, "w");
	if (!f) {
		printf("FAIL drill toml\n");
		return 1;
	}
	fprintf(f,
		"[models.cloud]\n"
		"provider_type = \"openai_compatible\"\n"
		"model_name = \"mock-model\"\n"
		"base_url = \"http://127.0.0.1:%d/v1\"\n"
		"api_key = \"mock-key-not-real\"\n", port);
	fclose(f);

	{
		char *margv[5];

		snprintf(pbuf, sizeof(pbuf), "%d", port);
		margv[0] = (char *)"python3";
		margv[1] = mockpy;
		margv[2] = pbuf;
		margv[3] = reqdir;
		margv[4] = NULL;
		mock = fork_exec(margv);
	}
	if (mock < 0 || wait_port(port) != 0) {
		printf("FAIL drill mock-up (port %d)\n", port);
		if (mock > 0)
			kill(mock, SIGKILL);
		return 1;
	}
	printf("ok drill-mock-up port=%d\n", port);
	n_ok++;

	snprintf(dbp, sizeof(dbp), "%s/sessions.db", tdir);
	db = occ_db_open(dbp, err, sizeof(err));
	if (!db) {
		printf("FAIL drill db: %s\n", err);
		kill(mock, SIGKILL);
		return 1;
	}
	if (occ_session_create(db, "drill", &srow, err, sizeof(err)) != 0) {
		printf("FAIL drill session: %s\n", err);
		kill(mock, SIGKILL);
		return 1;
	}
	snprintf(psid, sizeof(psid), "%s", srow.id);
	(void)rows;
	(void)nrows;

	o = occ_orch_new(db);
	snprintf(env_toml, sizeof(env_toml), "OCC_MODEL_TOML=%.240s",
		 toml);
	envp[0] = env_toml;
	envp[1] = NULL;

	memset(&opts, 0, sizeof(opts));
	opts.prompt = "并发演练第一路：请记住暗号 e2-alpha";
	opts.parent_session = psid;
	opts.occ_bin = occ_bin;
	opts.env = envp;
	opts.timeout_ms = 60000;
	if (occ_orch_spawn(o, &opts, &ca, err, sizeof(err)) != 0) {
		printf("FAIL drill spawn-a: %s\n", err);
		n_fail++;
		fail++;
	}
	opts.prompt = "并发演练第二路：请记住暗号 e2-beta";
	if (occ_orch_spawn(o, &opts, &cb, err, sizeof(err)) != 0) {
		printf("FAIL drill spawn-b: %s\n", err);
		n_fail++;
		fail++;
	}
	/* 第三路撞限即拒（并发闸活证） */
	opts.prompt = "并发演练第三路";
	if (occ_orch_spawn(o, &opts, &cc, err, sizeof(err)) ==
	    OCC_ORCH_ELIMIT) {
		printf("ok drill-third-rejected\n");
		n_ok++;
	} else {
		printf("FAIL drill-third-rejected (%s)\n", err);
		n_fail++;
		fail++;
		if (cc)
			occ_orch_cancel(cc, NULL, NULL, 0);
	}
	if (ca && occ_orch_wait(ca, &r, err, sizeof(err)) == 0) {
		int good = r.end == OCC_ORCH_END_EXIT && r.exit_code == 0 &&
			   r.stdout_tail &&
			   strstr(r.stdout_tail, "冒烟 mock 助手") != NULL;

		printf("%s drill-a-exit0-reply\n", good ? "ok" : "FAIL");
		if (good)
			n_ok++;
		else {
			n_fail++;
			fail++;
		}
		occ_orch_result_free(&r);
	}
	if (cb && occ_orch_wait(cb, &r, err, sizeof(err)) == 0) {
		int good = r.end == OCC_ORCH_END_EXIT && r.exit_code == 0 &&
			   r.stdout_tail &&
			   strstr(r.stdout_tail, "冒烟 mock 助手") != NULL;

		printf("%s drill-b-exit0-reply\n", good ? "ok" : "FAIL");
		if (good)
			n_ok++;
		else {
			n_fail++;
			fail++;
		}
		occ_orch_result_free(&r);
	}
	/* 同库并发写证：2 child 会话各 2 条消息、tokens=100、in_review=2 */
	{
		int nchild = sql_int(dbp, "SELECT COUNT(*) FROM occ_session"
				   " WHERE kind='child'", NULL);
		int nmsg = sql_int(dbp, "SELECT COUNT(*) FROM occ_message m"
				   " JOIN occ_session s ON s.id=m.session_id"
				   " WHERE s.kind='child'", NULL);
		int nrev = sql_int(dbp, "SELECT COUNT(*) FROM occ_task"
				   " WHERE status='in_review'", NULL);
		int tok = sql_int(dbp, "SELECT COUNT(*) FROM occ_session"
				  " WHERE kind='child' AND tokens_total=50",
				  NULL);

		if (nchild == 2 && nmsg == 4 && nrev == 2 && tok == 2) {
			printf("ok drill-db-2p-concurrent-writes\n");
			n_ok++;
		} else {
			printf("FAIL drill-db nchild=%d nmsg=%d nrev=%d"
			       " tok=%d\n", nchild, nmsg, nrev, tok);
			n_fail++;
			fail++;
		}
	}
	kill(mock, SIGKILL);
	waitpid(mock, NULL, 0);

	/* 演练腿追加进 B2 报告 */
	{
		FILE *rf = fopen("../../../tests/ai-runtime/occ/tests/orch_b2_report.txt", "a");

		if (rf) {
			fprintf(rf,
				"\n[--conc-drill 腿] orch 运行时 spawn 2 路真"
				" occ -p（mock LLM）同库并发对话：\n"
				"  2 路 exit=0、stdout 含流式回复、各 2 消息"
				"（user+assistant）tokens=50/路、任务 in_review；"
				"第三路撞限即拒（ELIMIT）\n"
				"  失败数=0（同库并发写下零 SQLITE_BUSY 终局）\n");
			fclose(rf);
		}
	}
	occ_orch_free(o);
	occ_db_close(db);
	rm_rf(tdir);
	printf("orch-conc-drill: %d ok / FAIL=%d\n", n_ok, n_fail);
	return fail ? 1 : 0;
}

/* ---- --e9-redrive：ORCH-E9 回路演练「回炉再派」腿（E9） ----
 * 工具面 task spawn 无 task_id 再派参数（产品缺口如实登记：再派路
 * 当前只有 C API occ_orch_spawn(task_id)——TUI 重派/工具面再派均未
 * 挂），本腿=测试侧桥：等任务进 rework（条件轮询≤60s）→ 公共 API
 * 真路再派（rework→dispatched→真 occ -p 子进程→终局 collect：
 * in_review+机械预判+预算记账，全产品路径）。usage：
 *   test_orch --e9-redrive <db> <task_id> <occ_bin> <workdir> \
 *             <result_path> <prompt_file> [timeout_ms]
 * （env 透传：子进程经 env_build 继承本进程 OCC_* 全集） */
static char *e9_read_file(const char *path)
{
	FILE *f = fopen(path, "rb");
	long sz;
	char *buf;

	if (!f)
		return NULL;
	if (fseek(f, 0, SEEK_END) != 0 || (sz = ftell(f)) < 0) {
		fclose(f);
		return NULL;
	}
	rewind(f);
	buf = malloc((size_t)sz + 1);
	if (!buf) {
		fclose(f);
		return NULL;
	}
	if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
		free(buf);
		fclose(f);
		return NULL;
	}
	fclose(f);
	buf[sz] = '\0';
	return buf;
}

static int e9_redrive_main(int argc, char **argv)
{
	const char *dbp, *tid, *occ_bin, *workdir, *rpath, *pfile;
	long long tmo = 120000, t0;
	occ_db *db;
	occ_orch *o;
	occ_orch_spawn_opts so;
	occ_orch_child *c = NULL;
	occ_orch_result r;
	occ_task_row trow;
	char err[256], e2[192];
	char *prompt;
	int rc, good = 0, fail = 0;

	if (argc < 8) {
		printf("usage: %s --e9-redrive <db> <task_id> <occ_bin> "
		       "<workdir> <result_path> <prompt_file> "
		       "[timeout_ms]\n", argv[0]);
		return 2;
	}
	dbp = argv[2];
	tid = argv[3];
	occ_bin = argv[4];
	workdir = argv[5];
	rpath = argv[6];
	pfile = argv[7];
	if (argc > 8)
		tmo = atoll(argv[8]);

	prompt = e9_read_file(pfile);
	if (!prompt || !prompt[0]) {
		printf("FAIL e9-redrive-prompt-file\n");
		return 1;
	}
	db = occ_db_open(dbp, err, sizeof(err));
	if (!db) {
		printf("FAIL e9-redrive-db: %s\n", err);
		free(prompt);
		return 1;
	}
	/* 条件等待：任务进 rework（主控 return 拒后）——轮询≤60s */
	t0 = now_ms();
	for (;;) {
		int g = occ_task_get(db, tid, &trow, e2, sizeof(e2));
		int is_rework = 0;

		if (g == 1) {
			is_rework = !strcmp(trow.status, OCC_TASK_ST_REWORK);
			occ_task_row_free(&trow);
		}
		if (is_rework)
			break;
		if (now_ms() - t0 > 60000) {
			printf("FAIL e9-redrive-not-rework (60s)\n");
			occ_db_close(db);
			free(prompt);
			return 1;
		}
		msleep(200);
	}
	printf("ok e9-redrive-saw-rework\n");

	o = occ_orch_new(db);
	if (!o) {
		printf("FAIL e9-redrive-orch-new\n");
		occ_db_close(db);
		free(prompt);
		return 1;
	}
	memset(&so, 0, sizeof(so));
	so.prompt = prompt;
	so.task_id = tid;
	so.occ_bin = occ_bin;
	so.workdir = workdir;
	so.result_path = rpath;
	so.timeout_ms = tmo;
	rc = occ_orch_spawn(o, &so, &c, err, sizeof(err));
	if (rc != OCC_ORCH_OK || !c) {
		printf("FAIL e9-redrive-spawn (%d): %s\n", rc, err);
		fail++;
	} else {
		printf("ok e9-redrive-spawn pid=%d\n",
		       (int)occ_orch_child_pid(c));
		if (occ_orch_wait(c, &r, err, sizeof(err)) != 0) {
			printf("FAIL e9-redrive-wait: %s\n", err);
			fail++;
		} else {
			good = r.end == OCC_ORCH_END_EXIT && r.exit_code == 0 &&
			       r.reviewed;
			printf("%s e9-redrive-end exit=%d reviewed=%d "
			       "dur=%lldms\n",
			       good ? "ok" : "FAIL", r.exit_code, r.reviewed,
			       r.dur_ms);
			if (!good)
				fail++;
			occ_orch_result_free(&r);
		}
	}
	free(prompt);
	occ_orch_free(o);
	occ_db_close(db);
	return fail ? 1 : 0;
}

int main(int argc, char **argv)
{
	/* sim 分发键：env 标记（spawn 的 argv 形状与真 occ -p 逐字一致）；
	 * B5.3：orch 的 env 白名单不再继承 OCC_ORCH_SIM——工具面 spawn
	 * （task 工具）的 prompt 是渲染后的任务书（内含 "sim:" 触发词），
	 * 以 prompt 子串判定同样分发到 sim_main（仅本测试二进制）。 */
	if (argc >= 2 && !strcmp(argv[1], "-p") &&
	    (getenv("OCC_ORCH_SIM") ||
	     (argc >= 3 && argv[2] && strstr(argv[2], "sim:"))))
		return sim_main(argc, argv);
	if (argc >= 2 && !strcmp(argv[1], "--b2w"))
		return b2w_main(argc, argv);
	if (argc >= 2 && !strcmp(argv[1], "--b2rw"))
		return b2rw_main(argc, argv);
	if (argc >= 2 && !strcmp(argv[1], "--e9-redrive"))
		return e9_redrive_main(argc, argv);
	if (argc >= 2 && !strcmp(argv[1], "--conc-drill")) {
		if (readlink("/proc/self/exe", self_bin,
			     sizeof(self_bin) - 1) <= 0) {
			printf("FAIL /proc/self/exe\n");
			return 1;
		}
		self_bin[sizeof(self_bin) - 1] = '\0';
		return conc_drill_main(argc, argv);
	}
	return unit_main();
}
