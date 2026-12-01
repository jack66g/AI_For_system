// SPDX-License-Identifier: GPL-2.0
/*
 * dtchat.c - 聊天主流程 C 化(T6c),对齐 server.py:181-413/2031-2150:
 *   - parse_intents:9 条正则意图表(码点级手写匹配器,语义对齐 Python re:
 *     re.I 只作用 ASCII、`.` 不跨 \n、`.{m,n}` 按码点、环视按 [A-Za-z0-9_]);
 *   - match_open_app:(?:打开|启动|运行|帮我开|launch|open)\s*(.{1,24}?)\s*
 *     [。.!]?\s*$ 惰性捕获 + _OPEN_STOP 泛指词拦截 + 19 组中文别名 +
 *     精确名/子串匹配;
 *   - call_llm(B5/W2 起):spawn `occ --desktop-chat <db> <ses> <dev:ino>`
 *     (与 console/native 同一个 OCC 大脑、同一会话库/审计),stdin 喂用户
 *     消息(≤4096B)、stdout 读 T/R 帧(occ_chat.h 协议),退出码逐项映射
 *     成人话。本文件不再直连模型端点、不再读 model.toml;
 *   - [[...]] 动作抽取:DOTALL 惰性首个 + json.loads 严格(trailing 拒绝)
 *     + sort_keys 签名去重 + 保持 LLM 键序 + 标签段剔除;
 *   - demo_reply:内置应答器(read_proc_stats 实况 + VM 关闭态固定文案);
 *   - POST /api/chat 与 GET /api/chat?fallback= 路由。
 * read_proc_stats/read_model_conf 自 desktopd.c 移入(T6b 向量锁定;
 * mem_used_pct 修正为 round 后的 NUM,原先 INT 被 stats 归一掩蔽)。
 */
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "desktop/dtapps.h"
#include "desktop/dtchat.h"
#include "desktop/dtcore.h"
#include "desktop/dtjson.h"
#include "desktop/dtstate.h"
#include "desktop/dtvm.h"
#include "desktop/occ_chat.h"
#include "desktop/occ_setup.h"

/* ---------------------------------------------------------------- 码点正则底座 */

/* Python re 对 str 按码点匹配;附字节偏移供捕获组回切原文 */
struct cptext {
	uint32_t *cp;  /* 码点序列 */
	size_t *off;   /* off[i] = 第 i 码点字节偏移;off[n] = 总字节数 */
	size_t n;
};

static size_t lit_cplen(const char *lit)
{
	size_t n = 0;

	for (const char *p = lit; *p;) {
		unsigned char c = (unsigned char)*p;

		if (c < 0x80)
			p += 1;
		else if ((c & 0xE0) == 0xC0)
			p += 2;
		else if ((c & 0xF0) == 0xE0)
			p += 3;
		else
			p += 4;
		n++;
	}
	return n;
}

static void cptext_free(struct cptext *t)
{
	free(t->cp);
	free(t->off);
	t->cp = NULL;
	t->off = NULL;
	t->n = 0;
}

static int cptext_init(struct cptext *t, const char *s)
{
	size_t len = strlen(s);

	t->cp = malloc((len + 1) * sizeof(uint32_t));
	t->off = malloc((len + 1) * sizeof(size_t));
	t->n = 0;
	if (!t->cp || !t->off) {
		cptext_free(t);
		return -1;
	}
	for (size_t i = 0; i < len;) {
		unsigned char c = (unsigned char)s[i];
		uint32_t v;
		size_t adv;

		if (c < 0x80) {
			v = c;
			adv = 1;
		} else if ((c & 0xE0) == 0xC0 && i + 1 < len &&
			   ((unsigned char)s[i + 1] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x1F) << 6) |
			    (uint32_t)((unsigned char)s[i + 1] & 0x3F);
			adv = 2;
		} else if ((c & 0xF0) == 0xE0 && i + 2 < len &&
			   ((unsigned char)s[i + 1] & 0xC0) == 0x80 &&
			   ((unsigned char)s[i + 2] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x0F) << 12) |
			    ((uint32_t)((unsigned char)s[i + 1] & 0x3F) << 6) |
			    (uint32_t)((unsigned char)s[i + 2] & 0x3F);
			adv = 3;
		} else if ((c & 0xF8) == 0xF0 && i + 3 < len &&
			   ((unsigned char)s[i + 1] & 0xC0) == 0x80 &&
			   ((unsigned char)s[i + 2] & 0xC0) == 0x80 &&
			   ((unsigned char)s[i + 3] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x07) << 18) |
			    ((uint32_t)((unsigned char)s[i + 1] & 0x3F) << 12) |
			    ((uint32_t)((unsigned char)s[i + 2] & 0x3F) << 6) |
			    (uint32_t)((unsigned char)s[i + 3] & 0x3F);
			adv = 4;
		} else {
			v = 0xFFFD; /* 坏序列按替换符(errors=replace 近似) */
			adv = 1;
		}
		t->off[t->n] = i;
		t->cp[t->n] = v;
		t->n++;
		i += adv;
	}
	t->off[t->n] = len;
	return 0;
}

/* Python re \s(str 模式:ASCII 空白 + \x1c-\x1f + \x85/\xa0/Unicode 空白) */
static int cp_is_space(uint32_t c)
{
	if (c == 0x09 || c == 0x0A || c == 0x0B || c == 0x0C || c == 0x0D ||
	    c == 0x1C || c == 0x1D || c == 0x1E || c == 0x1F || c == 0x20 ||
	    c == 0x85 || c == 0xA0 || c == 0x1680 || c == 0x2028 ||
	    c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000)
		return 1;
	if (c >= 0x2000 && c <= 0x200A)
		return 1;
	return 0;
}

/* [A-Za-z0-9_] */
static int cp_is_word(uint32_t c)
{
	return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
	       (c >= '0' && c <= '9') || c == '_';
}

/* re.I 相等:仅 ASCII 字母折叠大小写 */
static int cp_ci_eq(uint32_t a, uint32_t b)
{
	if (a == b)
		return 1;
	if (a < 128 && b < 128) {
		uint32_t la = (a >= 'A' && a <= 'Z') ? a + 32 : a;
		uint32_t lb = (b >= 'A' && b <= 'Z') ? b + 32 : b;

		return la == lb;
	}
	return 0;
}

/* ci 匹配 UTF-8 字面量 lit 于 t[i..);返回推进后的码点下标,失败 -1 */
static long lit_at(const struct cptext *t, size_t i, const char *lit)
{
	size_t k = i;
	size_t adv;

	for (const char *p = lit; *p; p += adv) {
		unsigned char c = (unsigned char)p[0];
		uint32_t v;

		if (c < 0x80) {
			v = c;
			adv = 1;
		} else if ((c & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x1F) << 6) |
			    (uint32_t)((unsigned char)p[1] & 0x3F);
			adv = 2;
		} else if ((c & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 &&
			   (p[2] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x0F) << 12) |
			    ((uint32_t)((unsigned char)p[1] & 0x3F) << 6) |
			    (uint32_t)((unsigned char)p[2] & 0x3F);
			adv = 3;
		} else {
			v = ((uint32_t)(c & 0x07) << 18) |
			    ((uint32_t)((unsigned char)p[1] & 0x3F) << 12) |
			    ((uint32_t)((unsigned char)p[2] & 0x3F) << 6) |
			    (uint32_t)((unsigned char)p[3] & 0x3F);
			adv = 4;
		}
		if (k >= t->n || !cp_ci_eq(t->cp[k], v))
			return -1;
		k++;
	}
	return (long)k;
}

/* 在 t[from..) 找 lit 首次出现(ci);返回起始码点下标或 -1 */
static long lit_find(const struct cptext *t, size_t from, const char *lit)
{
	for (size_t i = from; i < t->n; i++) {
		if (lit_at(t, i, lit) >= 0)
			return (long)i;
	}
	return -1;
}

static int any_lit(const struct cptext *t, const char **lits, size_t n)
{
	for (size_t i = 0; i < n; i++)
		if (lit_find(t, 0, lits[i]) >= 0)
			return 1;
	return 0;
}

/* (A|B|...).{0,gap}(C|D|...) 搜索;`.` 不跨 \n,按码点计 */
static int pair_rule(const struct cptext *t, const char **verbs, size_t nv,
		     const char **nouns, size_t nn, int gap)
{
	for (size_t i = 0; i < t->n; i++) {
		long e = -1;

		for (size_t v = 0; v < nv; v++) {
			e = lit_at(t, i, verbs[v]);
			if (e >= 0)
				break;
		}
		if (e < 0)
			continue;
		size_t j = (size_t)e;

		for (int k = 0; k <= gap; k++) {
			for (size_t m = 0; m < nn; m++)
				if (lit_at(t, j, nouns[m]) >= 0)
					return 1;
			if (k == gap || j >= t->n || t->cp[j] == 0x0A)
				break;
			j++;
		}
	}
	return 0;
}

/* ---------------------------------------------------------------- 意图规则表 */

static const char *INTENT_NAMES[] = {
	"set_theme_pink", "set_theme_dark", "set_theme_light", "show_apps",
	"switch_desktop", "switch_ai", "sandbox_view", "get_vm_status",
	"get_status"
};

static int rx_pink(const struct cptext *t)
{
	static const char *lits[] = { "变粉", "粉色", "粉色主题", "粉红",
				      "粉系", "pink" };

	return any_lit(t, lits, 6);
}

static int rx_dark(const struct cptext *t)
{
	static const char *lits[] = { "暗色", "深色", "夜间模式", "黑夜",
				      "变暗", "dark" };

	/* dark(\s*mode)?:组可选 → 任意 dark 即命中 */
	return any_lit(t, lits, 6);
}

static int rx_light(const struct cptext *t)
{
	static const char *lits[] = { "亮色", "浅色", "白天模式", "变亮",
				      "light" };

	return any_lit(t, lits, 5);
}

static int rx_show_apps(const struct cptext *t)
{
	{
		static const char *verbs[] = { "显示", "列出", "看看", "打开",
					       "罗列" };
		static const char *nouns[] = { "app", "应用", "软件", "程序" };

		if (pair_rule(t, verbs, 5, nouns, 4, 8))
			return 1;
	}
	{
		static const char *verbs[] = { "app", "应用", "软件" };
		static const char *nouns[] = { "清单", "列表", "抽屉", "网格" };

		if (pair_rule(t, verbs, 3, nouns, 4, 6))
			return 1;
	}
	{ /* show\s*apps? */
		for (size_t i = 0; i < t->n; i++) {
			long e = lit_at(t, i, "show");

			if (e < 0)
				continue;
			size_t j = (size_t)e;

			while (j < t->n && cp_is_space(t->cp[j]))
				j++;
			if (lit_at(t, j, "app") >= 0)
				return 1;
		}
	}
	return 0;
}

static int rx_switch_desktop(const struct cptext *t)
{
	static const uint32_t v1[] = { 0x5207, 0x56DE, 0x53BB, 0x8FDB,
				       0x6362 }; /* 切回去进换 */

	for (size_t i = 0; i < t->n; i++) {
		size_t e = 0;
		int hit = 0;

		for (size_t v = 0; v < 5; v++)
			if (t->cp[i] == v1[v]) {
				e = i + 1;
				hit = 1;
				break;
			}
		if (!hit && lit_at(t, i, "进入") >= 0) {
			e = i + 2;
			hit = 1;
		}
		if (!hit)
			continue;
		for (int k = 0; k <= 4; k++) {
			size_t j = e + (size_t)k;

			if (j > t->n)
				break;
			/* (传统)?桌面 */
			if (lit_at(t, j, "传统") >= 0 &&
			    lit_at(t, j + 2, "桌面") >= 0)
				return 1;
			if (lit_at(t, j, "桌面") >= 0)
				return 1;
			if (k == 4 || j >= t->n || t->cp[j] == 0x0A)
				break;
		}
	}
	/* 传统桌面|desktop(\s*mode)?|图标网格模式 */
	if (lit_find(t, 0, "传统桌面") >= 0)
		return 1;
	if (lit_find(t, 0, "desktop") >= 0)
		return 1;
	if (lit_find(t, 0, "图标网格模式") >= 0)
		return 1;
	return 0;
}

static int rx_switch_ai(const struct cptext *t)
{
	static const uint32_t v1[] = { 0x5207, 0x56DE, 0x8FD4 }; /* 切回返 */
	static const char *nouns[] = { "ai", "聊天", "对话" };

	for (size_t i = 0; i < t->n; i++) {
		size_t e = 0;
		int hit = 0;

		for (size_t v = 0; v < 3; v++)
			if (t->cp[i] == v1[v]) {
				e = i + 1;
				hit = 1;
				break;
			}
		if (!hit && lit_at(t, i, "回都") >= 0) {
			e = i + 2;
			hit = 1;
		}
		if (!hit)
			continue;
		for (int k = 0; k <= 4; k++) {
			size_t j = e + (size_t)k;

			if (j > t->n)
				break;
			for (size_t m = 0; m < 3; m++)
				if (lit_at(t, j, nouns[m]) >= 0)
					return 1;
			if (k == 4 || j >= t->n || t->cp[j] == 0x0A)
				break;
		}
	}
	/* ai\s*(模式|界面)|回到对话 */
	for (size_t i = 0; i < t->n; i++) {
		long e = lit_at(t, i, "ai");

		if (e < 0)
			continue;
		size_t j = (size_t)e;

		while (j < t->n && cp_is_space(t->cp[j]))
			j++;
		if (lit_at(t, j, "模式") >= 0 || lit_at(t, j, "界面") >= 0)
			return 1;
	}
	return lit_find(t, 0, "回到对话") >= 0;
}

static int rx_sandbox(const struct cptext *t)
{
	static const char *lits[] = { "隔离区", "沙箱", "sandbox" };

	return any_lit(t, lits, 3);
}

static int rx_vm(const struct cptext *t)
{
	/* (?<![A-Za-z0-9_])vm(?![A-Za-z0-9_])|真机|虚拟机|aikernel\s*api|生产机 */
	for (size_t i = 0; i < t->n; i++) {
		long e = lit_at(t, i, "vm");

		if (e < 0)
			continue;
		if (i > 0 && cp_is_word(t->cp[i - 1]))
			continue;
		if ((size_t)e < t->n && cp_is_word(t->cp[(size_t)e]))
			continue;
		return 1;
	}
	{
		static const char *lits[] = { "真机", "虚拟机", "生产机" };

		if (any_lit(t, lits, 3))
			return 1;
	}
	for (size_t i = 0; i < t->n; i++) {
		long e = lit_at(t, i, "aikernel");

		if (e < 0)
			continue;
		size_t j = (size_t)e;

		while (j < t->n && cp_is_space(t->cp[j]))
			j++;
		if (lit_at(t, j, "api") >= 0)
			return 1;
	}
	return 0;
}

static int rx_status(const struct cptext *t)
{
	/* (系统)?状态|负载|内存|占用|性能|健康|status|monitor */
	static const char *lits[] = { "状态", "负载", "内存", "占用", "性能",
				      "健康", "status", "monitor" };

	return any_lit(t, lits, 8);
}

static int (*const INTENT_RULES[])(const struct cptext *) = {
	rx_pink,   rx_dark,	  rx_light,	    rx_show_apps,
	rx_switch_desktop, rx_switch_ai, rx_sandbox, rx_vm,
	rx_status
};

/* ACTION_ALIASES(server.py:249-259,键序照抄) */
static aik_json *alias_action(const char *name)
{
	aik_json *a = dt_new_obj();

	if (strcmp(name, "set_theme_pink") == 0) {
		dt_put_str(a, "action", "set_theme");
		dt_put_str(a, "theme", "pink");
	} else if (strcmp(name, "set_theme_dark") == 0) {
		dt_put_str(a, "action", "set_theme");
		dt_put_str(a, "theme", "dark");
	} else if (strcmp(name, "set_theme_light") == 0) {
		dt_put_str(a, "action", "set_theme");
		dt_put_str(a, "theme", "light");
	} else if (strcmp(name, "show_apps") == 0) {
		dt_put_str(a, "action", "show_apps");
	} else if (strcmp(name, "switch_desktop") == 0) {
		dt_put_str(a, "action", "switch_mode");
		dt_put_str(a, "mode", "desktop");
	} else if (strcmp(name, "switch_ai") == 0) {
		dt_put_str(a, "action", "switch_mode");
		dt_put_str(a, "mode", "ai");
	} else if (strcmp(name, "get_vm_status") == 0) {
		dt_put_str(a, "action", "get_vm_status");
	} else if (strcmp(name, "sandbox_view") == 0) {
		dt_put_str(a, "action", "sandbox_view");
	} else if (strcmp(name, "get_status") == 0) {
		dt_put_str(a, "action", "get_status");
	} else {
		aik_json_free(a);
		return NULL;
	}
	return a;
}

aik_json *dt_parse_intents(const char *text)
{
	struct cptext t;
	aik_json *actions = dt_new_arr();

	if (!actions)
		return NULL;
	if (cptext_init(&t, text) != 0) {
		aik_json_free(actions);
		return NULL;
	}
	for (size_t r = 0; r < 9; r++) {
		if (aik_json_count(actions) >= 4)
			break; /* [:4] */
		if (INTENT_RULES[r](&t)) {
			aik_json *a = alias_action(INTENT_NAMES[r]);

			if (a)
				aik_json_arr_push(actions, a);
		}
	}
	cptext_free(&t);
	return actions;
}

/* ---------------------------------------------------------------- match_open_app */

static int open_stop_hit(const struct cptext *t)
{
	static const char *full[] = { "应用", "app", "软件", "程序", "抽屉",
				      "主题", "桌面", "系统", "模式", "状态",
				      "图标", "窗口" };
	static const char *sufs[] = { "抽屉", "主题", "桌面", "模式", "状态",
				      "图标", "窗口" };

	/* ^(...)$:整串等于某个泛指词 */
	for (size_t i = 0; i < 12; i++)
		if (lit_at(t, 0, full[i]) == (long)t->n && t->n > 0)
			return 1;
	/* 词$ :以泛指词结尾 */
	for (size_t i = 0; i < 7; i++) {
		size_t ln = lit_cplen(sufs[i]);

		if (t->n >= ln && lit_at(t, t->n - ln, sufs[i]) == (long)t->n)
			return 1;
	}
	return 0;
}

/* `\s*[。.!]?\s*$`(回溯存在性:全空白到尾,或 ws*+单个标点+全空白) */
static int tail_punct_end(const struct cptext *t, size_t p)
{
	size_t q = p;

	while (q < t->n && cp_is_space(t->cp[q]))
		q++;
	if (q == t->n)
		return 1;
	if (t->cp[q] == 0x3002 /* 。 */ || t->cp[q] == '.' || t->cp[q] == '!') {
		size_t q2 = q + 1;

		while (q2 < t->n && cp_is_space(t->cp[q2]))
			q2++;
		if (q2 == t->n)
			return 1;
	}
	return 0;
}

static const char *const OPEN_VERBS[] = { "打开", "启动", "运行", "帮我开",
					  "launch", "open" };

static char *app_field_str(const aik_json *app, const char *key)
{
	const aik_json *v = dt_get(app, key);

	if (v && aik_json_typeof(v) == AIK_JSON_STR)
		return strdup(aik_json_str(v));
	return NULL;
}

static aik_json *make_open_action(const aik_json *app)
{
	char *id = app_field_str(app, "id");
	char *name = app_field_str(app, "name");
	char *name_zh = app_field_str(app, "name_zh");
	const char *display = (name_zh && *name_zh) ? name_zh
			     : (name && *name)  ? name
						: "";
	aik_json *a;

	if (!id || !*id || !*display) {
		free(id);
		free(name);
		free(name_zh);
		return NULL; /* 缺 id/name → 参考侧 KeyError;向量不覆盖 */
	}
	a = dt_new_obj();
	dt_put_str(a, "action", "open_app");
	dt_put_str(a, "app", id);
	dt_put_str(a, "name", display);
	free(id);
	free(name);
	free(name_zh);
	return a;
}

aik_json *dt_match_open_app(const char *text, const aik_json *apps)
{
	struct cptext t;
	char *target = NULL;

	if (!apps || aik_json_typeof(apps) != AIK_JSON_ARR)
		return NULL;
	if (cptext_init(&t, text) != 0)
		return NULL;

	/* re.search(r"(?:打开|启动|运行|帮我开|launch|open)\s*(.{1,24}?)\s*
	 * [。.!]?\s*$", text, re.I):最左动词位优先,`\s*` 从最大回给,
	 * 组惰性扩张(≥1 码点,不跨 \n) */
	for (size_t i = 0; i < t.n && !target; i++) {
		long e = -1;

		for (size_t v = 0; v < 6; v++) {
			e = lit_at(&t, i, OPEN_VERBS[v]);
			if (e >= 0)
				break;
		}
		if (e < 0)
			continue;
		size_t maxw = 0;

		while ((size_t)e + maxw < t.n && cp_is_space(t.cp[e + maxw]))
			maxw++;
		for (size_t w = maxw + 1; w-- > 0 && !target;) {
			size_t s = (size_t)e + w;

			for (size_t g = 1; g <= 24 && !target; g++) {
				if (s + g > t.n)
					break;
				if (t.cp[s + g - 1] == 0x0A)
					break; /* `.` 不跨 \n */
				if (!tail_punct_end(&t, s + g))
					continue;
				target = strndup(text + t.off[s],
						 t.off[s + g] - t.off[s]);
				break;
			}
		}
	}
	if (!target) {
		cptext_free(&t);
		return NULL;
	}
	{ /* target.strip() */
		char *stripped = dt_strip(target);

		free(target);
		if (!stripped) {
			cptext_free(&t);
			return NULL;
		}
		target = stripped;
	}
	if (!*target) { /* not target → None */
		free(target);
		cptext_free(&t);
		return NULL;
	}
	{ /* _OPEN_STOP.search(target) */
		struct cptext tc;
		int stop;

		if (cptext_init(&tc, target) != 0) {
			free(target);
			cptext_free(&t);
			return NULL;
		}
		stop = open_stop_hit(&tc);
		cptext_free(&tc);
		if (stop) {
			free(target);
			cptext_free(&t);
			return NULL;
		}
	}
	{ /* re.sub(r"^系统|^全部|^一下|^个","",target).lower() */
		static const char *prefs[] = { "系统", "全部", "一下", "个" };
		char *t2 = target;

		for (size_t i = 0; i < 4; i++) {
			size_t ln = strlen(prefs[i]);

			if (strncmp(t2, prefs[i], ln) == 0) {
				char *moved = strdup(t2 + ln);

				free(t2);
				if (!moved) {
					cptext_free(&t);
					return NULL;
				}
				t2 = moved;
				break;
			}
		}
		target = dt_utf8_lower(t2);
		free(t2);
		if (!target) {
			cptext_free(&t);
			return NULL;
		}
	}

	{
		aik_json *out = NULL;
		size_t napps = aik_json_count(apps);
		/* 1) 别名表(口语词 → id 子串;server.py:283-303) */
		static const struct {
			const char *kw;
			const char *subs[4];
		} aliases[] = {
			{ "设置", { "control-center", "settings", NULL, NULL } },
			{ "浏览器", { "firefox", "chrom", "browser", NULL } },
			{ "上网", { "firefox", "chrom", "browser", NULL } },
			{ "文件管理", { "nautilus", "files", "pcmanfm", NULL } },
			{ "文件", { "nautilus", "files", "pcmanfm", NULL } },
			{ "终端", { "terminal", "console", "xterm", NULL } },
			{ "命令行", { "terminal", "console", "xterm", NULL } },
			{ "计算器", { "calculator", NULL, NULL, NULL } },
			{ "文本编辑",
			  { "gedit", "texteditor", "text-editor", NULL } },
			{ "编辑器",
			  { "gedit", "texteditor", "text-editor", NULL } },
			{ "记事本", { "gedit", "texteditor", NULL, NULL } },
			{ "日历", { "calendar", NULL, NULL, NULL } },
			{ "邮件", { "thunderbird", "evolution", "mail", NULL } },
			{ "音乐", { "rhythmbox", "music", NULL, NULL } },
			{ "视频", { "totem", "video", NULL, NULL } },
			{ "截图", { "screenshot", NULL, NULL, NULL } },
			{ "系统监视", { "monitor", "usage", NULL, NULL } },
			{ "磁盘", { "disk", NULL, NULL, NULL } },
			{ "软件", { "software", "snap-store", NULL, NULL } },
		};

		for (size_t a = 0; a < 19 && !out; a++) {
			if (!strstr(target, aliases[a].kw))
				continue;
			for (size_t s = 0; s < 4 && aliases[a].subs[s] && !out;
			     s++) {
				for (size_t k = 0; k < napps; k++) {
					const aik_json *app =
						aik_json_at(apps, k);
					char *id = app_field_str(app, "id");

					if (id) {
						char *id_low =
							dt_utf8_lower(id);

						if (id_low && strstr(id_low,
								     aliases[a]
									     .subs
										     [s]))
							out = make_open_action(
								app);
						free(id_low);
					}
					free(id);
					if (out)
						break;
				}
			}
		}
		/* 2) 精确名(name/name_en/id/name_zh) */
		for (size_t k = 0; k < napps && !out; k++) {
			static const char *keys[4] = { "name", "name_en",
						       "id", "name_zh" };
			const aik_json *app = aik_json_at(apps, k);
			char *fields[4];

			for (int f = 0; f < 4; f++)
				fields[f] = app_field_str(app, keys[f]);
			for (int f = 0; f < 4 && !out; f++) {
				if (!fields[f] || (f == 3 && !*fields[3]))
					continue;
				{
					char *low = dt_utf8_lower(fields[f]);

					if (low && strcmp(low, target) == 0)
						out = make_open_action(app);
					free(low);
				}
			}
			for (int f = 0; f < 4; f++)
				free(fields[f]);
		}
		/* 3) 子串(len(t)>=2) */
		if (!out && dt_utf8_cplen(target, strlen(target)) >= 2) {
			for (size_t k = 0; k < napps && !out; k++) {
				static const char *keys[4] = {
					"name", "name_en", "id", "name_zh"
				};
				const aik_json *app = aik_json_at(apps, k);
				char *fields[4];

				for (int f = 0; f < 4; f++)
					fields[f] = app_field_str(app,
								  keys[f]);
				for (int f = 0; f < 4 && !out; f++) {
					if (!fields[f] ||
					    (f == 3 && !*fields[3]))
						continue;
					{
						char *low = dt_utf8_lower(
							fields[f]);

						if (low && strstr(low, target))
							out = make_open_action(
								app);
						free(low);
					}
				}
				for (int f = 0; f < 4; f++)
					free(fields[f]);
			}
		}
		free(target);
		cptext_free(&t);
		return out;
	}
}

/* ---------------------------------------------------------------- canon 签名 */

static const char SIG_HEXD[] = "0123456789abcdef";

/* ensure_ascii=False 转义(与 dtjson put_str 同规则;单射,判等用) */
static void sig_put_str(struct dt_sbuf *b, const char *s)
{
	size_t n = strlen(s);

	dt_sb_putc(b, '"');
	for (size_t i = 0; i < n; i++) {
		unsigned char c = (unsigned char)s[i];

		switch (c) {
		case '"':
			dt_sb_puts(b, "\\\"", 2);
			break;
		case '\\':
			dt_sb_puts(b, "\\\\", 2);
			break;
		case '\b':
			dt_sb_puts(b, "\\b", 2);
			break;
		case '\f':
			dt_sb_puts(b, "\\f", 2);
			break;
		case '\n':
			dt_sb_puts(b, "\\n", 2);
			break;
		case '\r':
			dt_sb_puts(b, "\\r", 2);
			break;
		case '\t':
			dt_sb_puts(b, "\\t", 2);
			break;
		default:
			if (c < 0x20) {
				char esc[6];

				esc[0] = '\\';
				esc[1] = 'u';
				esc[2] = '0';
				esc[3] = '0';
				esc[4] = SIG_HEXD[c >> 4];
				esc[5] = SIG_HEXD[c & 0x0F];
				dt_sb_puts(b, esc, 6);
			} else {
				dt_sb_putc(b, (char)c);
			}
			break;
		}
	}
	dt_sb_putc(b, '"');
}

static int keycmp(const void *a, const void *b)
{
	return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static void sig_value(struct dt_sbuf *b, const aik_json *v)
{
	switch (aik_json_typeof(v)) {
	case AIK_JSON_NULL:
		dt_sb_putstr(b, "null");
		break;
	case AIK_JSON_BOOL:
		dt_sb_putstr(b, aik_json_bool(v) ? "true" : "false");
		break;
	case AIK_JSON_INT: {
		char tmp[32];

		snprintf(tmp, sizeof(tmp), "%lld", aik_json_int(v));
		dt_sb_putstr(b, tmp);
		break;
	}
	case AIK_JSON_NUM: {
		char tmp[40];

		aik_json_dtoa(aik_json_num(v), tmp, sizeof(tmp));
		dt_sb_putstr(b, tmp);
		break;
	}
	case AIK_JSON_STR:
		sig_put_str(b, aik_json_str(v));
		break;
	case AIK_JSON_ARR: {
		size_t n = aik_json_count(v);

		dt_sb_putc(b, '[');
		for (size_t i = 0; i < n; i++) {
			if (i)
				dt_sb_puts(b, ", ", 2);
			sig_value(b, aik_json_at(v, i));
		}
		dt_sb_putc(b, ']');
		break;
	}
	case AIK_JSON_OBJ: {
		size_t n = aik_json_count(v);
		const char **keys = malloc((n ? n : 1) * sizeof(char *));

		if (!keys) {
			b->bad = 1;
			return;
		}
		for (size_t i = 0; i < n; i++)
			keys[i] = aik_json_key_at(v, i);
		qsort(keys, n, sizeof(char *), keycmp);
		dt_sb_putc(b, '{');
		for (size_t i = 0; i < n; i++) {
			if (i)
				dt_sb_puts(b, ", ", 2);
			sig_put_str(b, keys[i]);
			dt_sb_puts(b, ": ", 2);
			/* 值按键取(键已排序,原下标不再对位) */
			sig_value(b, dt_get(v, keys[i]));
		}
		dt_sb_putc(b, '}');
		free(keys);
		break;
	}
	}
}

char *dt_canon_sig(const aik_json *v)
{
	struct dt_sbuf b;

	dt_sb_init(&b);
	sig_value(&b, v);
	return dt_sb_finish(&b);
}

/* ---------------------------------------------------------------- [[...]] 抽取 */

int dt_chat_extract_tag(char *reply, size_t *plen, aik_json *actions)
{
	size_t len = *plen;

	for (size_t i = 0; i + 1 < len; i++) {
		if (reply[i] != '[' || reply[i + 1] != '[')
			continue;
		size_t j = i + 2;

		/* 惰性 (.+?):group ≥1 码点,首个其后紧跟 ]] 处结束 */
		for (size_t k = j + 1; k + 1 < len; k++) {
			if (reply[k] != ']' || reply[k + 1] != ']')
				continue;
			/* 候选 = [j, k);json.loads 严格(trailing 拒绝) */
			aik_json *inner = dt_parse(reply + j, k - j);

			if (inner) {
				size_t cnt = 0;

				if (aik_json_typeof(inner) == AIK_JSON_ARR) {
					cnt = aik_json_count(inner);
				} else if (aik_json_typeof(inner) ==
					   AIK_JSON_OBJ) {
					cnt = 1; /* dict → 单元素列表 */
				}
				for (size_t c = 0; c < cnt; c++) {
					/* dict 单元素即 inner 本体;数组逐个 */
					const aik_json *a =
						aik_json_typeof(inner) ==
								AIK_JSON_OBJ
							? inner
							: aik_json_at(inner,
								      c);

					if (aik_json_typeof(a) != AIK_JSON_OBJ)
						continue;
					if (!dt_get(a, "action"))
						continue;
					{
						char *sig = dt_canon_sig(a);
						int dup = 0;

						for (size_t x = 0;
						     x < aik_json_count(
								actions) &&
						     !dup;
						     x++) {
							char *xs =
								dt_canon_sig(
									aik_json_at(
										actions,
										x));

							if (xs && sig &&
							    strcmp(xs, sig) ==
								    0)
								dup = 1;
							free(xs);
						}
						free(sig);
						if (!dup)
							dt_arr_push_copy(
								actions, a);
					}
				}
				aik_json_free(inner);
			}
			/* 标签段剔除:[i, k+2) */
			memmove(reply + i, reply + k + 2, len - (k + 2));
			*plen = len - (k + 2 - i);
			return 1;
		}
	}
	return 0;
}

/* ---------------------------------------------------------------- 读侧(T6b 移入) */

static char *dup_range(const char *s, size_t n)
{
	char *p = malloc(n + 1);

	if (!p)
		return NULL;
	memcpy(p, s, n);
	p[n] = '\0';
	return p;
}

double dt_py_round1(double x)
{
	return (double)(long long)nearbyint(x * 10.0) / 10.0;
}

char *dt_utf8_lower(const char *s)
{
	char *out = strdup(s);

	if (!out)
		return NULL;
	for (char *p = out; *p; p++)
		if (*p >= 'A' && *p <= 'Z')
			*p = (char)(*p - 'A' + 'a');
	return out;
}

aik_json *dt_read_proc_stats(void)
{
	aik_json *st = dt_new_obj();
	double load1 = 0.0, load5 = 0.0;
	long long cores = 1;
	long long mem_total = 0;
	double mem_used_pct = 0.0;
	double uptime_h = 0.0;
	struct utsname un;

	if (dt_is_file("/proc/loadavg")) {
		size_t n = 0;
		char *t = dt_read_file("/proc/loadavg", &n);

		if (t) {
			char *sp = strchr(t, ' ');

			if (sp) {
				*sp = '\0';
				load1 = strtod(t, NULL);
				{
					char *sp2 = strchr(sp + 1, ' ');

					if (sp2) {
						*sp2 = '\0';
						load5 = strtod(sp + 1, NULL);
					}
				}
			}
			free(t);
		}
		{
			long ncpu = sysconf(_SC_NPROCESSORS_ONLN);

			cores = ncpu > 0 ? ncpu : 1;
		}
	} else {
		load1 = load5 = 0.0;
		cores = 1;
	}
	if (dt_is_file("/proc/meminfo")) {
		size_t n = 0;
		char *t = dt_read_file("/proc/meminfo", &n);
		long long total = -1, avail = -1;

		if (t) {
			char *save = NULL;

			for (char *line = strtok_r(t, "\n", &save); line;
			     line = strtok_r(NULL, "\n", &save)) {
				char *colon = strchr(line, ':');

				if (!colon)
					continue;
				*colon = '\0';
				{
					long long v = strtoll(colon + 1, NULL,
							      10);

					if (strcmp(line, "MemTotal") == 0)
						total = v;
					else if (strcmp(line, "MemAvailable") ==
						 0)
						avail = v;
				}
			}
			free(t);
		}
		if (total > 0 && avail >= 0) {
			mem_total = total / 1024;
			mem_used_pct = dt_py_round1(
				100.0 * (double)(total - avail) /
				(double)total);
		}
	}
	if (dt_is_file("/proc/uptime")) {
		size_t n = 0;
		char *t = dt_read_file("/proc/uptime", &n);

		if (t) {
			uptime_h = dt_py_round1(strtod(t, NULL) / 3600.0);
			free(t);
		}
	}
	dt_put_num(st, "load1", load1);
	dt_put_num(st, "load5", load5);
	dt_put_int(st, "cores", cores);
	dt_put_int(st, "mem_total_mb", mem_total);
	dt_put_num(st, "mem_used_pct", mem_used_pct);
	dt_put_num(st, "uptime_h", uptime_h);
	uname(&un);
	dt_put_str(st, "kernel", un.release);
	dt_put_str(st, "arch", un.machine);
	return st;
}

void dt_read_model_conf(aik_json *conf)
{
	size_t n = 0;
	char *txt;

	dt_put_null(conf, "base_url");
	dt_put_null(conf, "api_key");
	dt_put_null(conf, "model_name");
	txt = dt_read_file(g_cfg.model_toml, &n);
	if (!txt) {
		dt_log("model.toml 读取失败: FileNotFoundError");
		return;
	}
	{
		/* re.search(r"\[models\.cloud\]([^\[]*)", txt, re.S) */
		const char *seg = txt;
		const char *hit = strstr(txt, "[models.cloud]");
		const char *seg_end;

		if (hit) {
			seg = hit + strlen("[models.cloud]");
			seg_end = strchr(seg, '[');
		} else {
			seg_end = NULL;
		}
		if (!seg_end)
			seg_end = txt + strlen(txt);
		{
			static const char *keys[3] = { "base_url", "api_key",
						       "model_name" };

			for (int k = 0; k < 3; k++) {
				size_t klen = strlen(keys[k]);
				const char *lp = seg;

				while (lp < seg_end) {
					const char *le = memchr(
						lp, '\n',
						(size_t)(seg_end - lp));
					size_t ln = le
							    ? (size_t)(le -
								       lp)
							    : (size_t)(seg_end -
								       lp);
					size_t iv = 0, jv;

					while (iv < ln && (lp[iv] == ' ' ||
							   lp[iv] == '\t'))
						iv++;
					if (iv + klen <= ln &&
					    strncmp(lp + iv, keys[k], klen) ==
						    0) {
						jv = iv + klen;
						while (jv < ln &&
						       (lp[jv] == ' ' ||
							lp[jv] == '\t'))
							jv++;
						if (jv < ln && lp[jv] == '=') {
							jv++;
							while (jv < ln &&
							       (lp[jv] ==
									' ' ||
								lp[jv] ==
									'\t'))
								jv++;
							if (jv < ln &&
							    (lp[jv] == '"' ||
							     lp[jv] == '\''))
								jv++;
							{
								size_t vend =
									jv;

								while (vend <
								       ln &&
								       lp[vend] !=
									       '"' &&
								       lp[vend] !=
									       '\'' &&
								       lp[vend] !=
										       '#')
									vend++;
								{
									char *val =
										dup_range(
											lp +
												jv,
											vend -
												jv);

									if (val) {
										char *stripped =
											dt_strip(
												val);

										aik_json_obj_set(
											conf,
											keys[k],
											dt_new_str(
												stripped));
										free(stripped);
										free(val);
									}
									break; /* ^... 每键首个匹配 */
								}
							}
						}
					}
					lp = le ? le + 1 : seg_end;
				}
			}
		}
	}
	free(txt);
}

/* ---------------------------------------------------------------- LLM */

char *dt_llm_endpoint(const char *base_url)
{
	size_t n = strlen(base_url);
	char *out;

	while (n > 0 && base_url[n - 1] == '/')
		n--;
	out = malloc(n + 32);
	if (!out)
		return NULL;
	if (n >= 3 && strncmp(base_url + n - 3, "/v1", 3) == 0)
		snprintf(out, n + 32, "%.*s/chat/completions", (int)n,
			 base_url);
	else
		snprintf(out, n + 32, "%.*s/v1/chat/completions", (int)n,
			 base_url);
	return out;
}

/* ensure_ascii=True 转义(python json.dumps 默认;\uXXXX 小写、代理对) */
static void sb_put_str_ascii(struct dt_sbuf *b, const char *s)
{
	size_t n = strlen(s);

	dt_sb_putc(b, '"');
	for (size_t i = 0; i < n;) {
		unsigned char c = (unsigned char)s[i];
		uint32_t v;
		size_t adv;

		if (c < 0x80) {
			v = c;
			adv = 1;
		} else if ((c & 0xE0) == 0xC0 && i + 1 < n &&
			   ((unsigned char)s[i + 1] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x1F) << 6) |
			    (uint32_t)((unsigned char)s[i + 1] & 0x3F);
			adv = 2;
		} else if ((c & 0xF0) == 0xE0 && i + 2 < n &&
			   ((unsigned char)s[i + 1] & 0xC0) == 0x80 &&
			   ((unsigned char)s[i + 2] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x0F) << 12) |
			    ((uint32_t)((unsigned char)s[i + 1] & 0x3F) << 6) |
			    (uint32_t)((unsigned char)s[i + 2] & 0x3F);
			adv = 3;
		} else if ((c & 0xF8) == 0xF0 && i + 3 < n &&
			   ((unsigned char)s[i + 1] & 0xC0) == 0x80 &&
			   ((unsigned char)s[i + 2] & 0xC0) == 0x80 &&
			   ((unsigned char)s[i + 3] & 0xC0) == 0x80) {
			v = ((uint32_t)(c & 0x07) << 18) |
			    ((uint32_t)((unsigned char)s[i + 1] & 0x3F)
			     << 12) |
			    ((uint32_t)((unsigned char)s[i + 2] & 0x3F) << 6) |
			    (uint32_t)((unsigned char)s[i + 3] & 0x3F);
			adv = 4;
		} else {
			v = 0xFFFD;
			adv = 1;
		}
		i += adv;
		if (v == '"') {
			dt_sb_puts(b, "\\\"", 2);
			continue;
		}
		if (v == '\\') {
			dt_sb_puts(b, "\\\\", 2);
			continue;
		}
		if (v == '\b' || v == '\f' || v == '\n' || v == '\r' ||
		    v == '\t') {
			char e[2] = { '\\', '?' };

			e[1] = (v == '\b') ? 'b'
			       : (v == '\f') ? 'f'
			       : (v == '\n') ? 'n'
			       : (v == '\r') ? 'r'
					     : 't';
			dt_sb_puts(b, e, 2);
			continue;
		}
		if (v < 0x20) {
			char e[6];

			e[0] = '\\';
			e[1] = 'u';
			e[2] = '0';
			e[3] = '0';
			e[4] = SIG_HEXD[(v >> 4) & 0xF];
			e[5] = SIG_HEXD[v & 0xF];
			dt_sb_puts(b, e, 6);
			continue;
		}
		if (v < 0x80) {
			dt_sb_putc(b, (char)v);
			continue;
		}
		{
			uint32_t u = v > 0x10FFFF ? 0xFFFD : v;

			if (u >= 0x10000) {
				uint32_t pair[2];
				char e[6];

				pair[0] = 0xD800 + ((u - 0x10000) >> 10);
				pair[1] = 0xDC00 + ((u - 0x10000) & 0x3FF);
				for (int s = 0; s < 2; s++) {
					uint32_t x = pair[s];

					e[0] = '\\';
					e[1] = 'u';
					e[2] = SIG_HEXD[(x >> 12) & 0xF];
					e[3] = SIG_HEXD[(x >> 8) & 0xF];
					e[4] = SIG_HEXD[(x >> 4) & 0xF];
					e[5] = SIG_HEXD[x & 0xF];
					dt_sb_puts(b, e, 6);
				}
			} else {
				char e[6];

				e[0] = '\\';
				e[1] = 'u';
				e[2] = SIG_HEXD[(u >> 12) & 0xF];
				e[3] = SIG_HEXD[(u >> 8) & 0xF];
				e[4] = SIG_HEXD[(u >> 4) & 0xF];
				e[5] = SIG_HEXD[u & 0xF];
				dt_sb_puts(b, e, 6);
			}
		}
	}
	dt_sb_putc(b, '"');
}

char *dt_llm_body_build(const char *model, const aik_json *messages)
{
	struct dt_sbuf b;

	dt_sb_init(&b);
	dt_sb_putstr(&b, "{\"model\": ");
	sb_put_str_ascii(&b, model ? model : "");
	dt_sb_putstr(&b, ", \"messages\": [");
	if (messages && aik_json_typeof(messages) == AIK_JSON_ARR) {
		size_t n = aik_json_count(messages);

		for (size_t i = 0; i < n; i++) {
			const aik_json *m = aik_json_at(messages, i);
			const aik_json *role = dt_get(m, "role");
			const aik_json *content = dt_get(m, "content");

			if (i)
				dt_sb_putstr(&b, ", ");
			dt_sb_putstr(&b, "{\"role\": ");
			sb_put_str_ascii(&b,
					 role && aik_json_typeof(role) ==
							 AIK_JSON_STR
						 ? aik_json_str(role)
						 : "");
			dt_sb_putstr(&b, ", \"content\": ");
			sb_put_str_ascii(&b,
					 content &&
						 aik_json_typeof(content) ==
							 AIK_JSON_STR
						 ? aik_json_str(content)
						 : "");
			dt_sb_putc(&b, '}');
		}
	}
	dt_sb_putstr(&b,
		     "], \"temperature\": 0.6, \"max_tokens\": 500, "
		     "\"stream\": false}");
	return dt_sb_finish(&b);
}

/* ---------------------------------------------------------------- OCC 子进程 */

/* B5/W2：桌面聊天的唯一模型出口是以席位用户身份 spawn
 * `occ --desktop-chat`。帧协议见 desktop/occ_chat.h；这里只做进程托管与
 * 错误映射，不解析模型、不持有 key、不读 model.toml。 */

#define DT_OCC_DEFAULT_BIN "/usr/local/bin/occ"
#define DT_OCC_DEFAULT_TIMEOUT 120 /* 秒；AIK_DESKTOP_CHAT_TIMEOUT 可覆盖 */
#define DT_OCC_REPLY_MAX (256 * 1024)
#define DT_OCC_ERR_MAX 4096

static const char *occ_binary(void)
{
	const char *p = getenv("AIK_DESKTOP_OCC");

	return (p && *p) ? p : DT_OCC_DEFAULT_BIN;
}

static int occ_timeout_s(void)
{
	const char *v = getenv("AIK_DESKTOP_CHAT_TIMEOUT");
	char *end = NULL;
	long n;

	if (!v || !*v)
		return DT_OCC_DEFAULT_TIMEOUT;
	errno = 0;
	n = strtol(v, &end, 10);
	if (errno || !end || *end || n < 1 || n > 3600)
		return DT_OCC_DEFAULT_TIMEOUT;
	return (int)n;
}

/* ses_ + 32 个小写 hex（与 occ --desktop-chat 的 sid 校验同口径） */
static int occ_sid_valid(const char *sid)
{
	size_t n = strlen(sid);

	if (n != 36 || strncmp(sid, "ses_", 4) != 0)
		return 0;
	for (size_t i = 4; i < n; i++)
		if (!((sid[i] >= '0' && sid[i] <= '9') ||
		      (sid[i] >= 'a' && sid[i] <= 'f')))
			return 0;
	return 1;
}

/* <dev>:<ino>，与 occ chat_database() 的 %jx:%jx 同口径 */
static int occ_identity_valid(const char *id)
{
	const char *colon = strchr(id, ':');
	size_t a, b;

	if (!colon || colon == id || !colon[1])
		return 0;
	a = (size_t)(colon - id);
	b = strlen(colon + 1);
	for (size_t i = 0; i < a; i++)
		if (!((id[i] >= '0' && id[i] <= '9') ||
		      (id[i] >= 'a' && id[i] <= 'f')))
			return 0;
	for (size_t i = 1; i <= b; i++)
		if (!((colon[i] >= '0' && colon[i] <= '9') ||
		      (colon[i] >= 'a' && colon[i] <= 'f')))
			return 0;
	return 1;
}

static int occ_db_path(char *out, size_t cap)
{
	const char *home = getenv("HOME");

	if (!home || home[0] != '/')
		return -1; /* occ 只接受绝对会话库路径 */
	dt_path_join(out, cap, home, ".occ/sessions.db");
	return out[0] ? 0 : -1;
}

static int occ_db_identity(const char *db, char out[64])
{
	struct stat st;

	if (stat(db, &st) != 0 || !S_ISREG(st.st_mode))
		return -1;
	snprintf(out, 64, "%jx:%jx", (uintmax_t)st.st_dev, (uintmax_t)st.st_ino);
	return 0;
}

/* 子进程 env：继承其余变量，显式置三个 R 工具开关；删掉编排总闸与
 * confirm 旗的继承值（本进程按入口显式决定），绝不追加 --allow-w2
 * （写面保持 fail-closed）。OCC_DESKTOP_CONFIRM_TIMEOUT_MS 只给测试钩子，
 * 永不进入产品子进程。
 *
 * model_setup：再剔除 OCC_MODEL_TOML/OCC_PROVIDER_TOML/OCC_DB/OCC_DESKTOP_*，
 * 让 `occ --desktop-model` 按 $HOME/.aikernel 走真实落盘路径（带这些
 * 覆盖时它的 TEST 直接 UNSAFE）。 */
static int occ_env_skip(const char *entry)
{
	static const char *const keys[] = {
		"OCC_READ_TOOLS=", "OCC_RECALL_TOOL=", "OCC_NETCFG_TOOLS=",
		"OCC_ORCH_TOOLS=", "OCC_DESKTOP_CONFIRM=",
		"OCC_DESKTOP_SES_ALLOW=", "OCC_DESKTOP_CONFIRM_TIMEOUT_MS=",
	};

	for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++)
		if (!strncmp(entry, keys[i], strlen(keys[i])))
			return 1;
	return 0;
}

static int occ_env_skip_model(const char *entry)
{
	static const char *const keys[] = {
		"OCC_MODEL_TOML=", "OCC_PROVIDER_TOML=", "OCC_DB=",
		"OCC_DESKTOP_",
	};

	for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++)
		if (!strncmp(entry, keys[i], strlen(keys[i])))
			return 1;
	return 0;
}

static void occ_env_free(char **env)
{
	if (!env)
		return;
	for (size_t i = 0; env[i]; i++)
		free(env[i]);
	free(env);
}

struct occ_env_opts {
	int confirm;            /* 追加 OCC_DESKTOP_CONFIRM=1 */
	const char *ses_allow;  /* 非空时追加 OCC_DESKTOP_SES_ALLOW=<它> */
	int model_setup;        /* 剔除模型/DB/桌面覆盖，供 --desktop-model */
};

static char **occ_env_build(const struct occ_env_opts *opts)
{
	extern char **environ;
	/* B5.3 §4.2：桌面必须显式关 task——OCC_ORCH_TOOLS 缺省开后，
	 * 只剔除继承值不够，否则桌面工具表会“看见”一个桌面执行不了的
	 * task（--desktop-chat 无 .orch）。 */
	static const char *const add[] = {
		"OCC_READ_TOOLS=1", "OCC_RECALL_TOOL=1", "OCC_NETCFG_TOOLS=1",
		"OCC_ORCH_TOOLS=0",
	};
	size_t n = 0, k = 0;
	size_t extra = 4;
	char **env;

	if (opts && opts->confirm)
		extra++;
	if (opts && opts->ses_allow && opts->ses_allow[0])
		extra++;
	while (environ && environ[n])
		n++;
	env = calloc(n + extra + 1, sizeof(*env));
	if (!env)
		return NULL;
	for (size_t i = 0; i < n; i++) {
		if (occ_env_skip(environ[i]))
			continue;
		if (opts && opts->model_setup &&
		    occ_env_skip_model(environ[i]))
			continue;
		env[k] = strdup(environ[i]);
		if (!env[k])
			goto fail;
		k++;
	}
	for (size_t i = 0; i < 3; i++) {
		env[k] = strdup(add[i]);
		if (!env[k])
			goto fail;
		k++;
	}
	if (opts && opts->confirm) {
		env[k] = strdup("OCC_DESKTOP_CONFIRM=1");
		if (!env[k])
			goto fail;
		k++;
	}
	if (opts && opts->ses_allow && opts->ses_allow[0]) {
		char *one;
		size_t len = strlen("OCC_DESKTOP_SES_ALLOW=") +
			     strlen(opts->ses_allow) + 1;

		one = malloc(len);
		if (!one)
			goto fail;
		snprintf(one, len, "OCC_DESKTOP_SES_ALLOW=%s",
			 opts->ses_allow);
		env[k] = one;
		k++;
	}
	env[k] = NULL;
	return env;
fail:
	occ_env_free(env);
	return NULL;
}

/* ---------------------------------------------------------------- 确认注册表 */

/* 每 session 一个在飞 turn（≤8 槽）；C 帧登记 pending，POST 回 A 帧。
 * allow 表按 session 保留（进程内存 only；desktopd 退出即失）。 */
#define DT_CONFIRM_SLOTS 8
#define DT_CONFIRM_TURN_HEX 16
#define DT_CONFIRM_SESSION_MAX 64
#define DT_CONFIRM_KEY_MAX 47
#define DT_CONFIRM_ALLOW_MAX 8

struct dt_confirm_turn {
	int used;
	char session[DT_CONFIRM_SESSION_MAX + 1];
	char turn[DT_CONFIRM_TURN_HEX + 1];
	int fd; /* occ stdin/stdout（=-1 = 未绑定/已收） */
	int pending;
	int id;
	int ses_allow;
	char tool[48];
	char risk[8];
	char why[201];
	char digest[241];
	char key[DT_CONFIRM_KEY_MAX + 1];
};

struct dt_confirm_allow {
	int used;
	char session[DT_CONFIRM_SESSION_MAX + 1];
	char keys[DT_CONFIRM_ALLOW_MAX][DT_CONFIRM_KEY_MAX + 1];
	int n;
};

static struct dt_confirm_turn g_confirm_turns[DT_CONFIRM_SLOTS];
static struct dt_confirm_allow g_confirm_allow[DT_CONFIRM_SLOTS];
static pthread_mutex_t g_confirm_lock = PTHREAD_MUTEX_INITIALIZER;

/* ---- B7-4a：D/G 工具进度事件（每会话一槽，按 id 合并） ----
 * turn 结束不清事件（安全键仍在 turn 槽里清）：回复落定后客户端还能再取
 * 一次终态；同一会话下一轮开始时重置。事件里只有工具名与 rc 摘要，绝不
 * 保存工具参数或 prompt。 */
#define DT_TOOL_EV_MAX 8
#define DT_TOOL_STATE_MAX 7
#define DT_TOOL_UNIT_MAX 7
#define DT_TOOL_TITLE_MAX 64
#define DT_TOOL_DETAIL_MAX 240
#define DT_TOOL_NOTE_MAX 240

struct dt_tool_ev {
	int id;
	char state[DT_TOOL_STATE_MAX + 1];
	char title[DT_TOOL_TITLE_MAX + 1];
	char detail[DT_TOOL_DETAIL_MAX + 1];
	int current;
	int total;
	char unit[DT_TOOL_UNIT_MAX + 1];
	char note[DT_TOOL_NOTE_MAX + 1];
};

struct dt_tool_evs {
	int used;
	char session[DT_CONFIRM_SESSION_MAX + 1];
	char turn[DT_CONFIRM_TURN_HEX + 1];
	int n;
	struct dt_tool_ev ev[DT_TOOL_EV_MAX];
};

static struct dt_tool_evs g_tool_evs[DT_CONFIRM_SLOTS];

static struct dt_tool_evs *tool_evs_find_locked(const char *session)
{
	for (size_t i = 0; i < DT_CONFIRM_SLOTS; i++)
		if (g_tool_evs[i].used &&
		    strcmp(g_tool_evs[i].session, session) == 0)
			return &g_tool_evs[i];
	return NULL;
}

/* turn 开始：本会话事件归零并绑定新 turn（旧 turn 的 G 不再接受） */
static void tool_evs_reset_locked(const char *session, const char *turn)
{
	struct dt_tool_evs *e = tool_evs_find_locked(session);

	if (!e) {
		for (size_t i = 0; i < DT_CONFIRM_SLOTS; i++)
			if (!g_tool_evs[i].used) {
				e = &g_tool_evs[i];
				break;
			}
	}
	if (!e)
		return;			/* 槽满：事件面降级为零，不影响会话 */
	memset(e, 0, sizeof(*e));
	e->used = 1;
	snprintf(e->session, sizeof(e->session), "%s", session);
	snprintf(e->turn, sizeof(e->turn), "%s", turn);
}

/* 严格 [A-Za-z0-9_-]{1,64}（query 参数不受 dt_regex_session 的尾 \n 宽容） */
static int confirm_session_valid(const char *s)
{
	size_t n;

	if (!s)
		return 0;
	n = strlen(s);
	if (n < 1 || n > DT_CONFIRM_SESSION_MAX)
		return 0;
	for (size_t i = 0; i < n; i++) {
		char c = s[i];

		if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
		      (c >= '0' && c <= '9') || c == '_' || c == '-'))
			return 0;
	}
	return 1;
}

/* 会话放行键：[A-Za-z0-9_-]{1,47}（与 occ w2_reason_key 输出同口径） */
static int confirm_key_valid(const char *k)
{
	size_t n;

	if (!k)
		return 0;
	n = strlen(k);
	if (n < 1 || n > DT_CONFIRM_KEY_MAX)
		return 0;
	for (size_t i = 0; i < n; i++) {
		char c = k[i];

		if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
		      (c >= '0' && c <= '9') || c == '_' || c == '-'))
			return 0;
	}
	return 1;
}

static int confirm_turn_token(char out[DT_CONFIRM_TURN_HEX + 1])
{
	static const char hex[] = "0123456789abcdef";
	unsigned char rnd[DT_CONFIRM_TURN_HEX / 2];
	int fd;
	size_t off = 0;

	fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	while (off < sizeof(rnd)) {
		ssize_t n = read(fd, rnd + off, sizeof(rnd) - off);

		if (n > 0) {
			off += (size_t)n;
			continue;
		}
		if (n < 0 && errno == EINTR)
			continue;
		close(fd);
		return -1;
	}
	close(fd);
	for (size_t i = 0; i < sizeof(rnd); i++) {
		out[2 * i] = hex[rnd[i] >> 4];
		out[2 * i + 1] = hex[rnd[i] & 0x0f];
	}
	out[DT_CONFIRM_TURN_HEX] = '\0';
	return 0;
}

static struct dt_confirm_turn *confirm_find_locked(const char *session)
{
	for (size_t i = 0; i < DT_CONFIRM_SLOTS; i++)
		if (g_confirm_turns[i].used &&
		    strcmp(g_confirm_turns[i].session, session) == 0)
			return &g_confirm_turns[i];
	return NULL;
}

static struct dt_confirm_allow *confirm_allow_find_locked(const char *session)
{
	for (size_t i = 0; i < DT_CONFIRM_SLOTS; i++)
		if (g_confirm_allow[i].used &&
		    strcmp(g_confirm_allow[i].session, session) == 0)
			return &g_confirm_allow[i];
	return NULL;
}

/* 开始一个 turn；-2 = 同 session 已有在飞 turn，-3 = 槽满，-1 = 取随机失败 */
static int confirm_turn_begin(const char *session, char turn[DT_CONFIRM_TURN_HEX + 1],
			      char *err, size_t errcap)
{
	struct dt_confirm_turn *slot = NULL;

	pthread_mutex_lock(&g_confirm_lock);
	if (confirm_find_locked(session)) {
		pthread_mutex_unlock(&g_confirm_lock);
		snprintf(err, errcap, "会话繁忙：该会话已有进行中的 OCC 回合");
		return -2;
	}
	for (size_t i = 0; i < DT_CONFIRM_SLOTS; i++)
		if (!g_confirm_turns[i].used) {
			slot = &g_confirm_turns[i];
			break;
		}
	if (!slot) {
		pthread_mutex_unlock(&g_confirm_lock);
		snprintf(err, errcap, "并发确认回合已满（%d）",
			 DT_CONFIRM_SLOTS);
		return -3;
	}
	if (confirm_turn_token(turn) != 0) {
		pthread_mutex_unlock(&g_confirm_lock);
		snprintf(err, errcap, "无法生成确认回合令牌（/dev/urandom）");
		return -1;
	}
	memset(slot, 0, sizeof(*slot));
	slot->used = 1;
	slot->fd = -1;
	snprintf(slot->session, sizeof(slot->session), "%s", session);
	snprintf(slot->turn, sizeof(slot->turn), "%s", turn);
	tool_evs_reset_locked(session, turn);	/* B7-4a：新一轮清旧事件 */
	pthread_mutex_unlock(&g_confirm_lock);
	return 0;
}

/* spawn 后把 occ fd 挂进槽（POST 线程据此写 A 帧） */
static void confirm_turn_bind(const char *session, const char *turn, int fd)
{
	pthread_mutex_lock(&g_confirm_lock);
	{
		struct dt_confirm_turn *slot = confirm_find_locked(session);

		if (slot && strcmp(slot->turn, turn) == 0)
			slot->fd = fd;
	}
	pthread_mutex_unlock(&g_confirm_lock);
}

/* turn 结束：清槽（allow 表保留）；fd 在这里统一关，避免 POST 写到复用号 */
static void confirm_turn_release(const char *session, const char *turn, int fd)
{
	int slot_fd = -1;

	pthread_mutex_lock(&g_confirm_lock);
	{
		struct dt_confirm_turn *slot = confirm_find_locked(session);

		if (slot && strcmp(slot->turn, turn) == 0) {
			slot_fd = slot->fd;
			slot->fd = -1;
			slot->pending = 0;
			slot->used = 0;
			explicit_bzero(slot, sizeof(*slot));
		}
	}
	pthread_mutex_unlock(&g_confirm_lock);
	if (slot_fd >= 0)
		close(slot_fd);
	if (fd >= 0 && fd != slot_fd)
		close(fd);
}

static void confirm_clear_pending_locked(struct dt_confirm_turn *slot)
{
	slot->pending = 0;
	slot->id = 0;
	explicit_bzero(slot->key, sizeof(slot->key));
}

/* C 帧 7 段：id\ttool\trisk\tses_allow\tkey\twhy\tdigest */
static int confirm_register_pending(const char *session, const char *turn,
				    const char *payload, size_t len)
{
	const char *field[7];
	size_t flen[7];
	size_t off = 0, fidx = 0;
	struct dt_confirm_turn in;
	int id = 0;
	long idv = 0;

	if (!len || memchr(payload, '\0', len))
		return -1;
	for (size_t i = 0; i < len; i++) {
		if (payload[i] != '\t')
			continue;
		if (fidx >= 6)
			return -1;
		field[fidx] = payload + off;
		flen[fidx] = i - off;
		fidx++;
		off = i + 1;
	}
	if (fidx != 6)
		return -1;
	field[6] = payload + off;
	flen[6] = len - off;
	for (size_t i = 0; i < 7; i++)
		if (i != 5 && !flen[i]) /* why 可为空（W1 域内写无 detail） */
			return -1;
	/* id 十进制 1..999999 */
	if (flen[0] > 6)
		return -1;
	for (size_t i = 0; i < flen[0]; i++) {
		if (field[0][i] < '0' || field[0][i] > '9')
			return -1;
		idv = idv * 10 + (field[0][i] - '0');
	}
	if (idv < 1 || idv > 999999)
		return -1;
	id = (int)idv;
	if (flen[1] > 47 || flen[3] > 1 || flen[4] > DT_CONFIRM_KEY_MAX ||
	    flen[5] > 200 || flen[6] > 240)
		return -1;
	memset(&in, 0, sizeof(in));
	if ((flen[2] != 2) ||
	    !((field[2][0] == 'W') && (field[2][1] == '1' || field[2][1] == '2')))
		return -1;
	if (!(flen[3] == 1 && (field[3][0] == '0' || field[3][0] == '1')))
		return -1;
	for (size_t i = 0; i < flen[1]; i++)
		if ((unsigned char)field[1][i] < 33 ||
		    (unsigned char)field[1][i] > 126)
			return -1;
	{
		char key[DT_CONFIRM_KEY_MAX + 1];

		memcpy(key, field[4], flen[4]);
		key[flen[4]] = '\0';
		if (!confirm_key_valid(key))
			return -1;
		snprintf(in.key, sizeof(in.key), "%s", key);
	}
	memcpy(in.tool, field[1], flen[1]);
	in.tool[flen[1]] = '\0';
	in.risk[0] = 'W';
	in.risk[1] = field[2][1];
	in.risk[2] = '\0';
	in.ses_allow = field[3][0] == '1';
	in.id = id;
	/* why/digest：C0/CR/LF 已由 occ 净化；这里再兜一层并拒绝 NUL */
	for (size_t f = 5; f < 7; f++) {
		char *dst = f == 5 ? in.why : in.digest;
		size_t cap = f == 5 ? sizeof(in.why) : sizeof(in.digest);

		if (flen[f] >= cap)
			return -1;
		for (size_t i = 0; i < flen[f]; i++) {
			unsigned char c = (unsigned char)field[f][i];

			dst[i] = (c < 0x20 || c == 0x7f) ? ' ' : (char)c;
		}
		dst[flen[f]] = '\0';
	}
	pthread_mutex_lock(&g_confirm_lock);
	{
		struct dt_confirm_turn *slot = confirm_find_locked(session);

		if (!slot || strcmp(slot->turn, turn) != 0) {
			pthread_mutex_unlock(&g_confirm_lock);
			return -1;
		}
		slot->pending = 1;
		slot->id = in.id;
		slot->ses_allow = in.ses_allow;
		snprintf(slot->tool, sizeof(slot->tool), "%s", in.tool);
		snprintf(slot->risk, sizeof(slot->risk), "%s", in.risk);
		snprintf(slot->why, sizeof(slot->why), "%s", in.why);
		snprintf(slot->digest, sizeof(slot->digest), "%s", in.digest);
		snprintf(slot->key, sizeof(slot->key), "%s", in.key);
	}
	pthread_mutex_unlock(&g_confirm_lock);
	return 0;
}

/* allow 表是否还能收入 key（已存在也算可收；用于先写 A 再入库） */
static int confirm_allow_has_room_locked(const char *session, const char *key)
{
	struct dt_confirm_allow *a = confirm_allow_find_locked(session);

	if (a) {
		for (int i = 0; i < a->n; i++)
			if (strcmp(a->keys[i], key) == 0)
				return 1;
		return a->n < DT_CONFIRM_ALLOW_MAX;
	}
	for (size_t i = 0; i < DT_CONFIRM_SLOTS; i++)
		if (!g_confirm_allow[i].used)
			return 1;
	return 0;
}

/* allow 表：去重、≤8；返回 0 = 已入表（或已存在），-1 = 非法/已满 */
static int confirm_allow_add_locked(const char *session, const char *key)
{
	struct dt_confirm_allow *a = confirm_allow_find_locked(session);

	if (!a) {
		for (size_t i = 0; i < DT_CONFIRM_SLOTS; i++)
			if (!g_confirm_allow[i].used) {
				a = &g_confirm_allow[i];
				break;
			}
		if (!a)
			return -1;
		memset(a, 0, sizeof(*a));
		a->used = 1;
		snprintf(a->session, sizeof(a->session), "%s", session);
	}
	for (int i = 0; i < a->n; i++)
		if (strcmp(a->keys[i], key) == 0)
			return 0;
	if (a->n >= DT_CONFIRM_ALLOW_MAX)
		return -1;
	snprintf(a->keys[a->n], sizeof(a->keys[a->n]), "%s", key);
	a->n++;
	return 0;
}

/* 给下次 spawn 的 OCC_DESKTOP_SES_ALLOW=k1,k2（无表则空串） */
static void confirm_allow_env(const char *session, char *out, size_t cap)
{
	size_t k = 0;

	out[0] = '\0';
	pthread_mutex_lock(&g_confirm_lock);
	{
		struct dt_confirm_allow *a = confirm_allow_find_locked(session);

		if (a) {
			for (int i = 0; i < a->n && k + 1 < cap; i++) {
				int n = snprintf(out + k, cap - k, "%s%s",
						 i ? "," : "", a->keys[i]);

				if (n < 0)
					break;
				k += (size_t)n;
				if (k >= cap) {
					k = cap - 1;
					break;
				}
			}
			out[k] = '\0';
		}
	}
	pthread_mutex_unlock(&g_confirm_lock);
}

/* ---- B7-4a：D/G 帧解析（严格，坏帧=协议错 → 502） ---- */

/* 十进制：1..max_digits 位，无符号/前导零不限，值 ≤ INT_MAX */
static int tool_dec(const char *s, size_t n, int max_digits, int *out)
{
	long v = 0;

	if (n < 1 || n > (size_t)max_digits)
		return -1;
	for (size_t i = 0; i < n; i++) {
		if (s[i] < '0' || s[i] > '9')
			return -1;
		v = v * 10 + (s[i] - '0');
		if (v > 0x7fffffff)
			return -1;
	}
	*out = (int)v;
	return 0;
}

/* 严格 UTF-8：拒裸续字节/overlong/代理区/超界/截断 */
static int tool_utf8_valid(const char *s, size_t n)
{
	size_t i = 0;

	while (i < n) {
		unsigned char c = (unsigned char)s[i];
		size_t need, k;

		if (c < 0x80) {
			i++;
			continue;
		}
		if (c >= 0xC2 && c <= 0xDF)
			need = 2;
		else if (c >= 0xE0 && c <= 0xEF)
			need = 3;
		else if (c >= 0xF0 && c <= 0xF4)
			need = 4;
		else
			return 0;
		if (i + need > n)
			return 0;
		for (k = 1; k < need; k++) {
			unsigned char cc = (unsigned char)s[i + k];

			if ((cc & 0xC0) != 0x80)
				return 0;
			if ((c == 0xE0 && k == 1 && cc < 0xA0) ||
			    (c == 0xED && k == 1 && cc > 0x9F) ||
			    (c == 0xF0 && k == 1 && cc < 0x90) ||
			    (c == 0xF4 && k == 1 && cc > 0x8F))
				return 0;
		}
		i += need;
	}
	return 1;
}

/* 文本字段：无 C0/DEL（TAB 已作分隔符）、合法 UTF-8 */
static int tool_text_ok(const char *s, size_t n)
{
	for (size_t i = 0; i < n; i++) {
		unsigned char c = (unsigned char)s[i];

		if (c < 0x20 || c == 0x7f)
			return 0;
	}
	return tool_utf8_valid(s, n);
}

/* 恰 5 段 TAB、无 NUL；字段可空 */
static int tool_split5(const char *p, size_t len, const char **f, size_t *fl)
{
	size_t off = 0;
	int idx = 0;

	if (!len || memchr(p, '\0', len))
		return -1;
	f[0] = p;
	for (size_t i = 0; i < len; i++) {
		if (p[i] != '\t')
			continue;
		if (idx >= 4)
			return -1;
		fl[idx] = i - off;
		f[++idx] = p + i + 1;
		off = i + 1;
	}
	fl[idx] = len - off;
	return idx == 4 ? 0 : -1;
}

static int tool_state_valid(const char *s, size_t n)
{
	return (n == 7 && !memcmp(s, "running", 7)) ||
	       (n == 4 && !memcmp(s, "done", 4)) ||
	       (n == 6 && !memcmp(s, "failed", 6));
}

static int tool_unit_valid(const char *s, size_t n)
{
	return (n == 5 && !memcmp(s, "items", 5)) ||
	       (n == 5 && !memcmp(s, "bytes", 5)) ||
	       (n == 7 && !memcmp(s, "percent", 7));
}

/* G 的 note 约定 rc=<int>：0=done，其余=failed（G 无 state 字段） */
static int tool_note_rc(const char *s, size_t n, int *rc)
{
	long v = 0;
	size_t i = 3;
	int neg = 0;

	if (n < 4 || memcmp(s, "rc=", 3) != 0)
		return 0;
	if (s[i] == '-') {
		neg = 1;
		i++;
	}
	if (i >= n)
		return 0;
	for (; i < n; i++) {
		if (s[i] < '0' || s[i] > '9')
			return 0;
		v = v * 10 + (s[i] - '0');
		if (v > 100000000)
			return 0;
	}
	*rc = (int)(neg ? -v : v);
	return 1;
}

/* D/G 共同入口：校验 + 按 id 合并进本会话事件槽。
 * 0=成功；-1=坏帧/无在飞 turn/G 无同 id D（调用方按协议错处理）。 */
static int tool_event_apply(const char *session, const char *turn,
			    const char *payload, size_t len, int desc)
{
	const char *f[5];
	size_t fl[5];
	struct dt_tool_evs *es;
	struct dt_tool_ev *ev = NULL;
	int id, cur = 0, tot = 0, rc = 0;

	if (tool_split5(payload, len, f, fl) != 0)
		return -1;
	if (tool_dec(f[0], fl[0], 6, &id) != 0 || id < 1)
		return -1;
	if (desc) {
		if (!tool_state_valid(f[1], fl[1]))
			return -1;
		if (fl[2] != 4 || memcmp(f[2], "tool", 4) != 0)
			return -1;
		if (fl[3] < 1 || fl[3] > DT_TOOL_TITLE_MAX ||
		    fl[4] > DT_TOOL_DETAIL_MAX)
			return -1;
		if (!tool_text_ok(f[3], fl[3]) ||
		    !tool_text_ok(f[4], fl[4]))
			return -1;
	} else {
		if (tool_dec(f[1], fl[1], 10, &cur) != 0 ||
		    tool_dec(f[2], fl[2], 10, &tot) != 0)
			return -1;
		if (!tool_unit_valid(f[3], fl[3]) ||
		    fl[4] > DT_TOOL_NOTE_MAX)
			return -1;
		if (!tool_text_ok(f[4], fl[4]))
			return -1;
	}

	pthread_mutex_lock(&g_confirm_lock);
	es = tool_evs_find_locked(session);
	if (!es || strcmp(es->turn, turn) != 0) {
		pthread_mutex_unlock(&g_confirm_lock);
		return -1;
	}
	for (int i = 0; i < es->n; i++)
		if (es->ev[i].id == id) {
			ev = &es->ev[i];
			break;
		}
	if (!ev && !desc) {
		pthread_mutex_unlock(&g_confirm_lock);
		return -1;		/* G 必须先有同 id 的 D */
	}
	if (!ev) {
		if (es->n >= DT_TOOL_EV_MAX) {
			memmove(&es->ev[0], &es->ev[1],
				sizeof(es->ev) - sizeof(es->ev[0]));
			es->n = DT_TOOL_EV_MAX - 1;
		}
		ev = &es->ev[es->n++];
		memset(ev, 0, sizeof(*ev));
		ev->id = id;
	}
	if (desc) {
		snprintf(ev->state, sizeof(ev->state), "%.*s", (int)fl[1],
			 f[1]);
		snprintf(ev->title, sizeof(ev->title), "%.*s", (int)fl[3],
			 f[3]);
		snprintf(ev->detail, sizeof(ev->detail), "%.*s", (int)fl[4],
			 f[4]);
	} else {
		ev->current = cur;
		ev->total = tot;
		snprintf(ev->unit, sizeof(ev->unit), "%.*s", (int)fl[3], f[3]);
		snprintf(ev->note, sizeof(ev->note), "%.*s", (int)fl[4], f[4]);
		if (tool_note_rc(f[4], fl[4], &rc))
			snprintf(ev->state, sizeof(ev->state), "%s",
				 rc == 0 ? "done" : "failed");
	}
	pthread_mutex_unlock(&g_confirm_lock);
	return 0;
}

/* 写全：socket 上用 send 抑制 SIGPIPE；任何错误交给调用方清槽 */
static int confirm_write_all(int fd, const void *buf, size_t n)
{
	const char *p = buf;

	while (n) {
		ssize_t w = send(fd, p, n, MSG_NOSIGNAL);

		if (w > 0) {
			p += w;
			n -= (size_t)w;
			continue;
		}
		if (w < 0 && errno == EINTR)
			continue;
		return -1;
	}
	return 0;
}

/* A 帧：opcode + 2B BE len + "<id> <y|n|s>" */
static int confirm_write_answer(int fd, int id, char answer)
{
	char pkt[3 + 16];
	char payload[16];
	int n = snprintf(payload, sizeof(payload), "%d %c", id, answer);

	if (n < 3 || n >= (int)sizeof(payload))
		return -1;
	pkt[0] = AIK_CHAT_ANSWER;
	pkt[1] = (char)((n >> 8) & 0xff);
	pkt[2] = (char)(n & 0xff);
	memcpy(pkt + 3, payload, (size_t)n);
	return confirm_write_all(fd, pkt, 3 + (size_t)n);
}


struct dt_occ_io {
	char *out; /* 原始 stdout 帧流（plain 模式） */
	size_t out_len;
	struct dt_sbuf text; /* confirm 模式：增量 T/R 结果 */
	char tail[3 + AIK_CHAT_CHUNK_BYTES]; /* confirm 模式：不完整尾帧 */
	size_t tail_len;
	int proto_err; /* confirm 模式：坏帧 / EOF 残留半帧 */
	char err[DT_OCC_ERR_MAX + 1]; /* 有界 stderr，错误提示用 */
	size_t err_len;
	int exit_code; /* WEXITSTATUS（wait 成功且正常退出时有效） */
	int term_sig;  /* 非 0 = 被信号终止 */
	int timed_out;
	int too_big;
};

struct occ_run_mode {
	int confirm;           /* 1 = 发 P 帧、不 shutdown、增量解析 */
	const char *session;   /* C 帧归属的桌面会话 */
	const char *turn;      /* 本轮 turn token */
};

/* 单帧派发：T 追加（≤256KB）、R 清空、C 登记 pending；其余 = 协议错 */
static int confirm_frame(struct dt_occ_io *st, unsigned char op,
			 const char *payload, size_t len, const char *session,
			 const char *turn)
{
	switch (op) {
	case AIK_CHAT_RESET:
		if (len)
			return -1;
		st->text.n = 0;
		return 0;
	case AIK_CHAT_TEXT:
		if (!len)
			return -1;
		if (st->text.n + len > DT_OCC_REPLY_MAX) {
			st->too_big = 1;
			return -1;
		}
		dt_sb_puts(&st->text, payload, len);
		return st->text.bad ? -1 : 0;
	case AIK_CHAT_CONFIRM:
		return confirm_register_pending(session, turn, payload, len);
	/* B7-4a：D/G 增量帧——坏负载/坏长度按协议错（-1 → 502） */
	case AIK_CHAT_TOOL_DESC:
		return tool_event_apply(session, turn, payload, len, 1);
	case AIK_CHAT_PROGRESS:
		return tool_event_apply(session, turn, payload, len, 0);
	default:
		return -1;
	}
}

/* 增量解析：完整帧即时消费，不完整尾部留在 st->tail；坏尾 = -1 */
static int confirm_feed(struct dt_occ_io *st, const char *p, size_t n,
			const char *session, const char *turn)
{
	while (n) {
		size_t room = sizeof(st->tail) - st->tail_len;
		size_t take = n < room ? n : room;

		if (take == 0)
			return -1;
		memcpy(st->tail + st->tail_len, p, take);
		st->tail_len += take;
		p += take;
		n -= take;
		for (;;) {
			unsigned char op;
			size_t len;

			if (st->tail_len < 3)
				break;
			op = (unsigned char)st->tail[0];
			len = ((size_t)(unsigned char)st->tail[1] << 8) |
			      (unsigned char)st->tail[2];
			if (len > AIK_CHAT_CHUNK_BYTES)
				return -1;
			if (st->tail_len < 3 + len)
				break;
			if (confirm_frame(st, op, st->tail + 3, len,
					  session, turn) != 0)
				return -1;
			memmove(st->tail, st->tail + 3 + len,
				st->tail_len - 3 - len);
			st->tail_len -= 3 + len;
		}
	}
	return 0;
}


static long long occ_now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* 等待子进程 ≤ms；1=已收，0=超时，-1=无法收尸 */
static int occ_wait(pid_t pid, int *status, int ms)
{
	long long end = occ_now_ms() + ms;

	for (;;) {
		pid_t r = waitpid(pid, status, WNOHANG);

		if (r == pid)
			return 1;
		if (r < 0 && errno != EINTR)
			return -1;
		if (occ_now_ms() >= end)
			return 0;
		{
			struct timespec nap = { 0, 10 * 1000 * 1000 };

			(void)nanosleep(&nap, NULL);
		}
	}
}

/* stdin/stdout 走同一个 socketpair（occ 先读到 EOF 再往同一 fd 写帧），
 * stderr 单独一根管道；posix_spawn + SIGPIPE 复位（desktopd 自身 SIG_IGN）。 */
static int occ_spawn(char *const argv[], char **envp, pid_t *pid, int *io_fd,
		     int *err_fd)
{
	int io[2] = { -1, -1 }, ep[2] = { -1, -1 };
	posix_spawn_file_actions_t fa;
	posix_spawnattr_t at;
	int fa_ready = 0, at_ready = 0;
	sigset_t def;

	if (socketpair(AF_UNIX, SOCK_STREAM, 0, io) != 0)
		return -1;
	if (pipe(ep) != 0)
		goto out;
	if (io[0] < 3 || io[1] < 3 || ep[0] < 3 || ep[1] < 3)
		goto out;
	(void)fcntl(io[0], F_SETFD, FD_CLOEXEC);
	(void)fcntl(io[1], F_SETFD, FD_CLOEXEC);
	(void)fcntl(ep[0], F_SETFD, FD_CLOEXEC);
	(void)fcntl(ep[1], F_SETFD, FD_CLOEXEC);
	if (posix_spawn_file_actions_init(&fa) != 0)
		goto out;
	fa_ready = 1;
	if (posix_spawnattr_init(&at) != 0)
		goto out;
	at_ready = 1;
	if (posix_spawn_file_actions_adddup2(&fa, io[1], STDIN_FILENO) ||
	    posix_spawn_file_actions_adddup2(&fa, io[1], STDOUT_FILENO) ||
	    posix_spawn_file_actions_adddup2(&fa, ep[1], STDERR_FILENO) ||
	    posix_spawn_file_actions_addclose(&fa, io[0]) ||
	    posix_spawn_file_actions_addclose(&fa, io[1]) ||
	    posix_spawn_file_actions_addclose(&fa, ep[0]) ||
	    posix_spawn_file_actions_addclose(&fa, ep[1]))
		goto out;
	sigemptyset(&def);
	sigaddset(&def, SIGPIPE);
	if (posix_spawnattr_setsigdefault(&at, &def) != 0 ||
	    posix_spawnattr_setflags(&at, POSIX_SPAWN_SETSIGDEF) != 0)
		goto out;
	if (posix_spawn(pid, argv[0], &fa, &at, argv, envp) != 0)
		goto out;
	close(io[1]);
	io[1] = -1;
	close(ep[1]);
	ep[1] = -1;
	*io_fd = io[0];
	*err_fd = ep[0];
	return 0;
out:
	if (at_ready)
		posix_spawnattr_destroy(&at);
	if (fa_ready)
		posix_spawn_file_actions_destroy(&fa);
	for (int i = 0; i < 2; i++) {
		if (io[i] >= 0)
			close(io[i]);
		if (ep[i] >= 0)
			close(ep[i]);
	}
	return -1;
}

/* 跑一次子进程。返回 -1 = spawn/环境失败；0 = 已收（看 exit/signal/timeout）。
 * confirm 模式：写 P 帧且不 shutdown；stdout 增量解析，C 帧登记 pending。 */
static int dt_occ_run(char *const argv[], const char *input, size_t input_len,
		      struct dt_occ_io *st, const struct occ_run_mode *mode)
{
	char allow[DT_CONFIRM_SLOTS * (DT_CONFIRM_KEY_MAX + 1) +
		   DT_CONFIRM_SLOTS];
	struct occ_env_opts eopts;
	char **envp;
	pid_t pid = -1;
	int fd = -1, efd = -1, open_r = 1, open_e = 1, status = 0;
	int confirm = mode && mode->confirm;
	long long deadline;
	size_t cap = 0;
	char buf[4096];

	memset(st, 0, sizeof(*st));
	memset(&eopts, 0, sizeof(eopts));
	if (confirm) {
		confirm_allow_env(mode->session, allow, sizeof(allow));
		eopts.confirm = 1;
		eopts.ses_allow = allow[0] ? allow : NULL;
	}
	envp = occ_env_build(&eopts);
	if (!envp)
		return -1;
	if (occ_spawn(argv, envp, &pid, &fd, &efd) != 0) {
		occ_env_free(envp);
		return -1;
	}
	occ_env_free(envp);
	if (confirm)
		confirm_turn_bind(mode->session, mode->turn, fd);
	if (input && input_len) {
		if (confirm) {
			unsigned char hdr[3];

			hdr[0] = AIK_CHAT_PROMPT;
			hdr[1] = (unsigned char)((input_len >> 8) & 0xff);
			hdr[2] = (unsigned char)(input_len & 0xff);
			if (confirm_write_all(fd, hdr, 3) == 0)
				(void)confirm_write_all(fd, input, input_len);
		} else {
			size_t off = 0;

			while (off < input_len) {
				ssize_t n = write(fd, input + off,
						  input_len - off);

				if (n > 0) {
					off += (size_t)n;
					continue;
				}
				if (n < 0 && errno == EINTR)
					continue;
				break; /* EPIPE：子进程提前退出，退出码另行映射 */
			}
		}
	}
	if (!confirm)
		shutdown(fd, SHUT_WR);
	deadline = occ_now_ms() + (long long)occ_timeout_s() * 1000;
	while ((open_r || open_e) && !st->timed_out && !st->too_big) {
		struct pollfd p[2];
		int remain = (int)(deadline - occ_now_ms());
		int rc;

		if (remain <= 0) {
			st->timed_out = 1;
			break;
		}
		p[0].fd = open_r ? fd : -1;
		p[0].events = POLLIN;
		p[0].revents = 0;
		p[1].fd = open_e ? efd : -1;
		p[1].events = POLLIN;
		p[1].revents = 0;
		rc = poll(p, 2, remain < 1000 ? remain : 1000);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (rc == 0)
			continue;
		if (open_r && p[0].revents) {
			ssize_t n = read(fd, buf, sizeof(buf));

			if (n > 0) {
				if (confirm) {
					if (confirm_feed(st, buf, (size_t)n,
							 mode->session,
							 mode->turn) != 0) {
						st->proto_err = 1;
						break;
					}
					continue;
				}
				if (st->out_len + (size_t)n > DT_OCC_REPLY_MAX) {
					st->too_big = 1;
					break;
				}
				if (st->out_len + (size_t)n + 1 > cap) {
					size_t ncap = cap ? cap * 2 : 8192;
					char *q;

					while (ncap < st->out_len + (size_t)n + 1)
						ncap *= 2;
					q = realloc(st->out, ncap);
					if (!q) {
						st->too_big = 1;
						break;
					}
					st->out = q;
					cap = ncap;
				}
				memcpy(st->out + st->out_len, buf, (size_t)n);
				st->out_len += (size_t)n;
			} else if (n == 0) {
				open_r = 0;
			} else if (errno != EINTR && errno != EAGAIN) {
				open_r = 0;
			}
		}
		if (open_e && p[1].revents) {
			ssize_t n = read(efd, buf, sizeof(buf));

			if (n > 0) {
				size_t room = DT_OCC_ERR_MAX - st->err_len;

				if (room > (size_t)n)
					room = (size_t)n;
				memcpy(st->err + st->err_len, buf, room);
				st->err_len += room;
				st->err[st->err_len] = '\0';
			} else if (n == 0) {
				open_e = 0;
			} else if (errno != EINTR && errno != EAGAIN) {
				open_e = 0;
			}
		}
	}
	/* confirm 模式 EOF 时残留半帧 = 协议错（不静默截断） */
	if (confirm && !st->timed_out && !st->too_big && !st->proto_err &&
	    st->tail_len)
		st->proto_err = 1;
	if (confirm) {
		confirm_turn_release(mode->session, mode->turn, fd);
		fd = -1;
	} else {
		close(fd);
	}
	close(efd);
	if (!confirm && st->out)
		st->out[st->out_len] = '\0';
	if (st->timed_out || st->too_big) {
		kill(pid, SIGTERM);
		if (occ_wait(pid, &status, 2000) != 1) {
			kill(pid, SIGKILL);
			(void)occ_wait(pid, &status, 2000);
		}
	} else if (occ_wait(pid, &status, 2000) != 1) {
		kill(pid, SIGTERM);
		if (occ_wait(pid, &status, 2000) != 1) {
			kill(pid, SIGKILL);
			(void)occ_wait(pid, &status, 2000);
		}
	}
	if (WIFEXITED(status))
		st->exit_code = WEXITSTATUS(status);
	else if (WIFSIGNALED(status))
		st->term_sig = WTERMSIG(status);
	else
		st->exit_code = -1;
	return 0;
}

/* stderr → 单行摘要（不落 key/原文长文本） */
static void occ_err_tail(const struct dt_occ_io *st, char *out, size_t cap)
{
	size_t k = 0;

	for (size_t i = 0; i < st->err_len && k + 1 < cap; i++) {
		char c = st->err[i];

		if (c == '\n' || c == '\r' || c == '\t')
			c = ' ';
		out[k++] = c;
	}
	while (k > 0 && out[k - 1] == ' ')
		k--;
	out[k] = '\0';
}

/* 首次聊天：occ --desktop-session-new <db> → stdout "sid<TAB>dev:ino" */
static int occ_session_new(const char *db, char sid[40], char ident[64],
			   char *err, size_t errcap)
{
	char *argv[] = { (char *)occ_binary(), "--desktop-session-new",
			 (char *)db, NULL };
	struct dt_occ_io st;
	char line[256];
	char *tab;
	char tail[512];
	int rc;

	if (dt_occ_run(argv, NULL, 0, &st, NULL) != 0) {
		snprintf(err, errcap,
			 "无法启动 occ（%.300s）：请设置 AIK_DESKTOP_OCC 指向可执行文件",
			 occ_binary());
		return -1;
	}
	occ_err_tail(&st, tail, sizeof(tail));
	if (st.timed_out) {
		snprintf(err, errcap, "occ --desktop-session-new 超时（%ds）",
			 occ_timeout_s());
		rc = -1;
	} else if (st.term_sig) {
		snprintf(err, errcap, "occ --desktop-session-new 被信号 %d 终止",
			 st.term_sig);
		rc = -1;
	} else if (st.exit_code != 0) {
		snprintf(err, errcap,
			 "occ --desktop-session-new 失败（退出码 %d）%s%.400s",
			 st.exit_code, tail[0] ? "：" : "", tail);
		rc = -1;
	} else {
		snprintf(line, sizeof(line), "%.255s", st.out ? st.out : "");
		line[strcspn(line, "\r\n")] = '\0';
		tab = strchr(line, '\t');
		if (!tab) {
			snprintf(err, errcap,
				 "occ --desktop-session-new 输出格式不对（缺少 TAB）");
			rc = -1;
		} else {
			*tab = '\0';
			if (!occ_sid_valid(line) || !occ_identity_valid(tab + 1)) {
				snprintf(err, errcap,
					 "occ --desktop-session-new 输出格式不对（sid/dev:ino）");
				rc = -1;
			} else {
				char now[64];

				if (occ_db_identity(db, now) != 0 ||
				    strcmp(now, tab + 1) != 0) {
					snprintf(err, errcap,
						 "occ 会话库身份不匹配（%.300s）", db);
					rc = -1;
				} else {
					snprintf(sid, 40, "%.39s", line);
					snprintf(ident, 64, "%.63s", tab + 1);
					rc = 0;
				}
			}
		}
	}
	free(st.out);
	return rc;
}

/* 跑一轮 --desktop-chat（confirm 模式）；成功返回 0 并把文本放进 text。
 * dsid = 浏览器侧会话 id（确认卡按它归属），sid = OCC 的 ses_ 会话。 */
static int occ_chat_turn(const char *sid, const char *dsid,
			 const char *message, struct dt_sbuf *text, int *status,
			 char *err, size_t errcap)
{
	char db[DT_CFG_PATH];
	char ident[64];
	char turn[DT_CONFIRM_TURN_HEX + 1];
	char *argv[6];
	struct occ_run_mode mode;
	struct dt_occ_io st;
	char tail[512];
	size_t len = strlen(message);
	int brc;

	*status = 502;
	if (!occ_sid_valid(sid)) {
		snprintf(err, errcap, "内部错误：非法 OCC 会话 id");
		return -1;
	}
	if (!confirm_session_valid(dsid))
		dsid = "default";
	if (len == 0) {
		*status = 400;
		snprintf(err, errcap, "empty message");
		return -1;
	}
	if (len > AIK_CHAT_PROMPT_BYTES) {
		*status = 400;
		snprintf(err, errcap,
			 "消息过长：%zu 字节，超过 occ --desktop-chat 的 %d 字节上限",
			 len, AIK_CHAT_PROMPT_BYTES);
		return -1;
	}
	if (occ_db_path(db, sizeof(db)) != 0) {
		*status = 503;
		snprintf(err, errcap, "没有 HOME，无法定位 OCC 会话库");
		return -1;
	}
	if (occ_db_identity(db, ident) != 0) {
		*status = 503;
		snprintf(err, errcap, "OCC 会话库不存在或不可读（%.300s）", db);
		return -1;
	}
	if (access(occ_binary(), X_OK) != 0) {
		*status = 503;
		snprintf(err, errcap,
			 "desktop AI 后端不可用：occ 不可执行（%.300s）；请检查 AIK_DESKTOP_OCC",
			 occ_binary());
		return -1;
	}
	/* 同 session 单 turn：这里先占槽，第二个 /api/chat 直接 409 */
	brc = confirm_turn_begin(dsid, turn, err, errcap);
	if (brc != 0) {
		*status = (brc == -2 || brc == -3) ? 409 : 502;
		return -1;
	}
	argv[0] = (char *)occ_binary();
	argv[1] = "--desktop-chat";
	argv[2] = db;
	argv[3] = (char *)sid;
	argv[4] = ident;
	argv[5] = NULL;
	memset(&mode, 0, sizeof(mode));
	mode.confirm = 1;
	mode.session = dsid;
	mode.turn = turn;
	if (dt_occ_run(argv, message, len, &st, &mode) != 0) {
		confirm_turn_release(dsid, turn, -1);
		*status = 503;
		snprintf(err, errcap,
			 "desktop AI 后端不可用：无法启动 occ（%.300s）",
			 occ_binary());
		return -1;
	}
	occ_err_tail(&st, tail, sizeof(tail));
	if (st.timed_out) {
		*status = 504;
		snprintf(err, errcap, "occ 超时（%ds）未返回", occ_timeout_s());
		free(st.text.p);
		return -1;
	}
	if (st.too_big) {
		*status = 502;
		snprintf(err, errcap, "occ 回复超过 %d 字节上限", DT_OCC_REPLY_MAX);
		free(st.text.p);
		return -1;
	}
	if (st.proto_err) {
		*status = 502;
		snprintf(err, errcap, "OCC 输出帧协议错误");
		free(st.text.p);
		return -1;
	}
	if (st.term_sig) {
		*status = 502;
		snprintf(err, errcap, "occ 被信号 %d 终止%s%.400s", st.term_sig,
			 tail[0] ? "：" : "", tail);
		free(st.text.p);
		return -1;
	}
	switch (st.exit_code) {
	case 0:
		break;
	case 3:
		*status = 503;
		snprintf(err, errcap,
			 "未配置模型：当前席位用户没有可用的模型配置（occ 退出码 3）；"
			 "请配置 ~/.aikernel/model.toml%s%.240s",
			 tail[0] ? "：" : "", tail);
		free(st.text.p);
		return -1;
	case 4:
		*status = 409;
		snprintf(err, errcap,
			 "会话繁忙：该 OCC 会话有正在进行的回合（occ 退出码 4），请稍后重试");
		free(st.text.p);
		return -1;
	case 130:
		*status = 502;
		snprintf(err, errcap, "本轮被中断（occ 退出码 130）");
		free(st.text.p);
		return -1;
	case 1:
		*status = 502;
		snprintf(err, errcap, "OCC 执行失败（退出码 1）%s%.400s",
			 tail[0] ? "：" : "", tail);
		free(st.text.p);
		return -1;
	case 2:
		*status = 502;
		snprintf(err, errcap, "OCC 协议/参数错误（退出码 2）%s%.400s",
			 tail[0] ? "：" : "", tail);
		free(st.text.p);
		return -1;
	default:
		*status = 502;
		snprintf(err, errcap, "OCC 异常退出（退出码 %d）%s%.400s",
			 st.exit_code, tail[0] ? "：" : "", tail);
		free(st.text.p);
		return -1;
	}
	/* confirm 模式的 T/R 已在读循环里增量拼接 */
	*text = st.text;
	memset(&st.text, 0, sizeof(st.text));
	if (!text->p || text->n == 0) {
		*status = 502;
		snprintf(err, errcap, "OCC 未返回文本");
		free(text->p);
		text->p = NULL;
		text->n = 0;
		text->cap = 0;
		return -1;
	}
	*status = 200;
	return 0;
}

/* chats/<sid>.json 里持久化的 occ_sid（旧版裸数组 = 没有）。调用者持锁。 */
static char *chat_occ_sid_read_locked(const char *sid)
{
	char *path = dt_chat_path(sid, ".json");
	aik_json *v;
	char *out = NULL;

	if (!path)
		return NULL;
	v = dt_read_json(path);
	free(path);
	if (!v)
		return NULL;
	if (aik_json_typeof(v) == AIK_JSON_OBJ) {
		const aik_json *s = dt_get(v, "occ_sid");

		if (s && aik_json_typeof(s) == AIK_JSON_STR &&
		    occ_sid_valid(aik_json_str(s)))
			out = strdup(aik_json_str(s));
	}
	aik_json_free(v);
	return out;
}

/* 写 occ_sid：旧数组格式就地升级为 {"occ_sid":…,"messages":[…]}，其余键保留 */
static int chat_occ_sid_store_locked(const char *sid, const char *occ_sid)
{
	char *path = dt_chat_path(sid, ".json");
	aik_json *v = NULL, *obj = NULL;
	int rc = -1;

	if (!path)
		return -1;
	v = dt_read_json(path);
	obj = dt_new_obj();
	if (!obj)
		goto out;
	if (v && aik_json_typeof(v) == AIK_JSON_OBJ) {
		aik_json_free(obj);
		obj = v;
		v = NULL;
	} else {
		aik_json *msgs;

		if (v && aik_json_typeof(v) == AIK_JSON_ARR) {
			msgs = v;
			v = NULL;
		} else {
			aik_json_free(v);
			v = NULL;
			msgs = dt_new_arr();
		}
		if (!msgs) {
			aik_json_free(obj);
			obj = NULL;
			goto out;
		}
		aik_json_obj_set(obj, "messages", msgs);
	}
	if (dt_put_str(obj, "occ_sid", occ_sid) != 0)
		goto out;
	rc = dt_write_json_default_atomic(path, obj);
out:
	aik_json_free(obj);
	aik_json_free(v);
	free(path);
	return rc;
}

/* 首条消息且无 occ_sid → 建 OCC 会话并落盘；之后复用。
 * 锁只护住“查-建-写”，不覆盖整轮聊天（并发第二轮由 occ turn_lock 回 4）。 */
static int dt_chat_ensure_occ_sid(const char *sid, char out[40],
				  int *status_out, char *err, size_t errcap)
{
	char *have;
	char new_sid[40];
	char ident[64];
	char db[DT_CFG_PATH];
	int rc = 0;

	*status_out = 502;
	pthread_mutex_lock(&g_lock_chat);
	have = chat_occ_sid_read_locked(sid);
	if (have) {
		snprintf(out, 40, "%.39s", have);
		free(have);
		pthread_mutex_unlock(&g_lock_chat);
		return 0;
	}
	if (access(occ_binary(), X_OK) != 0) {
		*status_out = 503;
		snprintf(err, errcap,
			 "desktop AI 后端不可用：occ 不可执行（%.300s）；请检查 AIK_DESKTOP_OCC",
			 occ_binary());
		rc = -1;
	} else if (occ_db_path(db, sizeof(db)) != 0) {
		snprintf(err, errcap, "没有 HOME，无法定位 OCC 会话库");
		rc = -1;
	} else if (occ_session_new(db, new_sid, ident, err, errcap) != 0) {
		rc = -1;
	} else if (chat_occ_sid_store_locked(sid, new_sid) != 0) {
		snprintf(err, errcap, "occ 会话 id 落盘失败（%.400s）",
			 g_cfg.chat_dir);
		rc = -1;
	} else {
		snprintf(out, 40, "%.39s", new_sid);
	}
	pthread_mutex_unlock(&g_lock_chat);
	return rc;
}

/* 聊天错误响应：与现有错误同形状（{"error": …}），状态码按 occ 语义 */
static int chat_error(struct dt_resp *r, int status, const char *msg)
{
	aik_json *o = dt_new_obj();

	if (!o)
		return -1;
	dt_put_str(o, "error", msg);
	dt_resp_json(r, status, o);
	aik_json_free(o);
	return 0;
}

/* 公开入口（dtchat.h 既有签名不动）：入参是本轮的
 * {"session": <occ sid>, "message": <用户原文>, 可选 "desktop_session": <浏览器会话>}；
 * 成功返回 {"text", "source":"occ"}，失败返回 {"error", "status"}。 */
aik_json *dt_call_llm(const aik_json *request)
{
	const aik_json *sv = request ? dt_get(request, "session") : NULL;
	const aik_json *mv = request ? dt_get(request, "message") : NULL;
	const aik_json *dv = request ? dt_get(request, "desktop_session") : NULL;
	const char *dsid;
	char err[512];
	int status = 502;
	struct dt_sbuf text;
	aik_json *out;

	if (!sv || aik_json_typeof(sv) != AIK_JSON_STR || !mv ||
	    aik_json_typeof(mv) != AIK_JSON_STR) {
		out = dt_new_obj();
		if (out) {
			dt_put_str(out, "error", "内部错误：聊天请求缺少会话或消息");
			dt_put_int(out, "status", 500);
		}
		return out;
	}
	dsid = (dv && aik_json_typeof(dv) == AIK_JSON_STR) ? aik_json_str(dv)
							  : aik_json_str(sv);
	dt_sb_init(&text);
	if (occ_chat_turn(aik_json_str(sv), dsid, aik_json_str(mv), &text,
			  &status, err, sizeof(err)) != 0) {
		char msg[600];

		free(text.p);
		snprintf(msg, sizeof(msg), "%s", err);
		out = dt_new_obj();
		if (out) {
			dt_put_str(out, "error", msg);
			dt_put_int(out, "status", status);
		}
		return out;
	}
	{
		char *fin = dt_sb_finish(&text);

		if (!fin) {
			out = dt_new_obj();
			if (out) {
				dt_put_str(out, "error", "内存不足：OCC 回复过长");
				dt_put_int(out, "status", 500);
			}
			return out;
		}
		out = dt_new_obj();
		if (out) {
			dt_put_str(out, "text", fin);
			dt_put_str(out, "source", "occ");
		}
		free(fin);
	}
	return out;
}


/* ---------------------------------------------------------------- 上下文组装 */

static const char CHAT_SYS_PROMPT[] =
	"你是 AIKernel 操作系统的内置 AI 助手,运行在 AI-first 桌面 Demo 上。"
	"用户消息可能是语音式命令,你可以控制界面:显示应用抽屉、切换主题"
	"(暗色/亮色/粉色)、切换到传统桌面或回到 AI 对话、报告系统状态。\n"
	"规则:用简体中文回答,不超过 120 字;若用户意图是控制界面,在回复"
	"最前面输出一行 JSON 动作标签,格式:[[{\"action\":\"...\"}]],"
	"支持的 action: show_apps; set_theme(带 theme=dark|light|pink); "
	"switch_mode(带 mode=ai|desktop); get_status; open_app(带 "
	"app=<应用id> 与 name=<应用名>)。"
	"注意:创建隔离区等写操作在演示阶段不开放,若用户要求创建,"
	"如实说明只演示只读查看,不要声称已创建、不要编造界面按钮。"
	"示例:用户说\"变粉\"→ 回复 [[{\"action\":\"set_theme\","
	"\"theme\":\"pink\"}]] 已切换为粉色主题。普通闲聊则不加标签。";

const char *dt_chat_sys_prompt(void)
{
	return CHAT_SYS_PROMPT;
}

/* {"role": h["role"], "content": str(h.get("content",""))[:800]} */
static aik_json *ctx_entry(const aik_json *h)
{
	const aik_json *role = dt_get(h, "role");
	const aik_json *content = dt_get(h, "content");
	aik_json *e;
	char *s, *head;

	if (!role || aik_json_typeof(role) != AIK_JSON_STR)
		return NULL;
	e = dt_new_obj();
	if (!e)
		return NULL;
	s = content ? dt_pystr(content) : strdup("");
	if (!s) {
		aik_json_free(e);
		return NULL;
	}
	head = dt_utf8_head(s, 800);
	free(s);
	if (!head) {
		aik_json_free(e);
		return NULL;
	}
	dt_put_str(e, "role", aik_json_str(role));
	dt_put_str(e, "content", head);
	free(head);
	return e;
}

aik_json *dt_chat_context(const char *sid, const aik_json *history,
			  const char *message, int *crash)
{
	aik_json *msgs = NULL;
	aik_json *stored = dt_new_arr();
	aik_json *chat = dt_load_chat(sid);

	*crash = 0;
	if (!stored)
		return NULL;
	if (chat && aik_json_typeof(chat) == AIK_JSON_ARR) {
		size_t n = aik_json_count(chat);

		for (size_t i = 0; i < n; i++) {
			const aik_json *m = aik_json_at(chat, i);
			const aik_json *role, *content;

			if (aik_json_typeof(m) != AIK_JSON_OBJ) {
				*crash = 1; /* m.get AttributeError */
				goto fail;
			}
			role = dt_get(m, "role");
			content = dt_get(m, "content");
			if (role &&
			    aik_json_typeof(role) == AIK_JSON_STR &&
			    (strcmp(aik_json_str(role), "user") == 0 ||
			     strcmp(aik_json_str(role), "assistant") == 0) &&
			    content && dt_truthy(content))
				dt_arr_push_copy(stored, m);
		}
	}
	aik_json_free(chat);
	chat = NULL;
	{ /* [-20:] */
		size_t n = aik_json_count(stored);

		if (n > 20) {
			aik_json *kept = dt_new_arr();

			if (!kept)
				goto fail;
			for (size_t i = n - 20; i < n; i++)
				dt_arr_push_copy(kept, aik_json_at(stored, i));
			aik_json_free(stored);
			stored = kept;
		}
	}
	msgs = dt_new_arr();
	if (!msgs)
		goto fail;
	{
		aik_json *sys = dt_new_obj();

		if (!sys)
			goto fail;
		dt_put_str(sys, "role", "system");
		dt_put_str(sys, "content", CHAT_SYS_PROMPT);
		aik_json_arr_push(msgs, sys);
	}
	if (aik_json_count(stored) > 0) {
		/* 服务端持久历史优先 */
		for (size_t i = 0; i < aik_json_count(stored); i++) {
			aik_json *e = ctx_entry(aik_json_at(stored, i));

			if (!e)
				goto fail;
			aik_json_arr_push(msgs, e);
		}
	} else if (history && dt_truthy(history)) {
		/* 客户端 history 末 6 条兜底 */
		aik_json_type ht = aik_json_typeof(history);

		if (ht != AIK_JSON_ARR && ht != AIK_JSON_STR) {
			*crash = 1; /* history[-6:] TypeError */
			goto fail;
		}
		if (ht == AIK_JSON_ARR) {
			size_t n = aik_json_count(history);
			size_t start = n > 6 ? n - 6 : 0;

			for (size_t i = start; i < n; i++) {
				const aik_json *h = aik_json_at(history, i);
				const aik_json *role;

				if (aik_json_typeof(h) != AIK_JSON_OBJ)
					continue;
				role = dt_get(h, "role");
				if (!role ||
				    aik_json_typeof(role) != AIK_JSON_STR)
					continue;
				if (strcmp(aik_json_str(role), "user") != 0 &&
				    strcmp(aik_json_str(role), "assistant") !=
					    0)
					continue;
				{
					aik_json *e = ctx_entry(h);

					if (!e)
						goto fail;
					aik_json_arr_push(msgs, e);
				}
			}
		}
	}
	{
		aik_json *u = dt_new_obj();

		if (!u)
			goto fail;
		dt_put_str(u, "role", "user");
		dt_put_str(u, "content", message);
		aik_json_arr_push(msgs, u);
	}
	aik_json_free(stored);
	return msgs;
fail:
	aik_json_free(stored);
	aik_json_free(chat);
	aik_json_free(msgs);
	return NULL;
}

/* ---------------------------------------------------------------- demo_reply */

static const char *stats_str(const aik_json *st, const char *k)
{
	const aik_json *v = dt_get(st, k);

	return (v && aik_json_typeof(v) == AIK_JSON_STR) ? aik_json_str(v) : "";
}

char *dt_demo_reply(const char *message, const aik_json *actions,
		    long long apps_count)
{
	aik_json *st = dt_read_proc_stats();
	struct dt_sbuf b;
	size_t nact = (actions &&
		       aik_json_typeof(actions) == AIK_JSON_ARR)
			      ? aik_json_count(actions)
			      : 0;

	(void)message;
	dt_sb_init(&b);
	for (size_t i = 0; i < nact; i++) {
		const aik_json *a = aik_json_at(actions, i);
		const aik_json *av = dt_get(a, "action");
		const char *act = (av && aik_json_typeof(av) == AIK_JSON_STR)
					  ? aik_json_str(av)
					  : NULL;
		size_t mark = b.n;

		if (!act)
			continue;
		if (b.n)
			dt_sb_putc(&b, ' ');
		if (strcmp(act, "show_apps") == 0) {
			dt_sb_printf(&b,
				     "已为你打开应用抽屉:检测到 %lld 款已安装应用,顶部框可搜索。",
				     apps_count);
		} else if (strcmp(act, "set_theme") == 0) {
			const aik_json *tv = dt_get(a, "theme");
			const char *th = (tv && aik_json_typeof(tv) ==
						   AIK_JSON_STR)
						 ? aik_json_str(tv)
						 : NULL;
			const char *zh = NULL;

			if (th) {
				if (strcmp(th, "pink") == 0)
					zh = "粉色";
				else if (strcmp(th, "dark") == 0)
					zh = "暗色";
				else if (strcmp(th, "light") == 0)
					zh = "亮色";
			}
			if (!zh) {
				b.n = mark; /* 参考侧 KeyError;向量不覆盖 */
				continue;
			}
			dt_sb_printf(&b,
				     "已把整套系统切换为%s主题,聊天区、任务栏、壁纸一并变色。",
				     zh);
		} else if (strcmp(act, "switch_mode") == 0) {
			const aik_json *mv = dt_get(a, "mode");
			const char *md = (mv && aik_json_typeof(mv) ==
						   AIK_JSON_STR)
						 ? aik_json_str(mv)
						 : NULL;

			if (!md) {
				b.n = mark;
				continue;
			}
			if (strcmp(md, "desktop") == 0)
				dt_sb_putstr(&b, "已切换到传统桌面模式,壁纸、"
						 "图标网格与任务栏就绪;点左下"
						 "角 AI 按钮随时回来。");
			else
				dt_sb_putstr(&b, "已回到 AI 对话界面,我在。");
		} else if (strcmp(act, "get_status") == 0) {
			dt_sb_printf(&b,
				     "这是实时读取的系统态势:\n```\n$ uname -r\n%s (%s)\n$ uptime\nload %.2f / %lld cores, up %.1fh\n$ free\nmem used %.1f%% of %lld MB\n```",
				     stats_str(st, "kernel"),
				     stats_str(st, "arch"),
				     aik_json_num(dt_get(st, "load1")),
				     aik_json_int(dt_get(st, "cores")),
				     aik_json_num(dt_get(st, "uptime_h")),
				     aik_json_num(dt_get(st, "mem_used_pct")),
				     aik_json_int(dt_get(st, "mem_total_mb")));
		} else if (strcmp(act, "get_vm_status") == 0) {
			if (g_cfg.vm_enabled)
				dt_sb_putstr(&b, "正在经 SSH 隧道读取生产 "
						 "VM(127.0.0.1)的 "
						 "AIKernel 实况……");
			else
				dt_sb_putstr(&b, "当前是 factory 本地桌面演示"
						 "(AIK_DESKTOP_VM=0),不连"
						 "接 138:8761;生产实况请用"
						 " aikernel-api/ai 工具。");
		} else if (strcmp(act, "sandbox_view") == 0) {
			if (g_cfg.vm_enabled)
				dt_sb_putstr(&b, "正在经 SSH 只读读取 VM "
						 "/sandbox/ 隔离区实况(等价 "
						 "sandbox_status 工具,R "
						 "级)……");
			else
				dt_sb_putstr(&b, "factory 本地桌面演示不连接"
						 "生产 VM,隔离区视图不可"
						 "用。");
		} else if (strcmp(act, "open_app") == 0) {
			const aik_json *nv = dt_get(a, "name");
			const aik_json *pv;

			if (nv) {
				char *s = dt_pystr(nv);

				dt_sb_printf(&b,
					     "已为你定位「%s」,在应用抽屉中高亮显示(demo 不真正拉起进程)。",
					     s ? s : "?");
				free(s);
			} else if ((pv = dt_get(a, "app")) != NULL) {
				char *s = dt_pystr(pv);

				dt_sb_printf(&b,
					     "已为你定位「%s」,在应用抽屉中高亮显示(demo 不真正拉起进程)。",
					     s ? s : "?");
				free(s);
			} else {
				dt_sb_printf(&b,
					     "已为你定位「%s」,在应用抽屉中高亮显示(demo 不真正拉起进程)。",
					     "?");
			}
		} else {
			b.n = mark; /* 未知 action 无分句 */
		}
	}
	aik_json_free(st);
	if (!b.n)
		dt_sb_putstr(&b, "我在 AIKernel 演示应答模式(当前云端模型不"
				 "可达,但界面控制不受影响)。试试对我说:显"
				 "示我装的 app / 把系统变粉 / 切到桌面 / 系"
				 "统状态怎么样?");
	return dt_sb_finish(&b);
}

/* ---------------------------------------------------------------- 路由共用 */

/* parse_qs(query).get(key)(空值丢弃;unquote_plus 解码) */
static char *q_val(const char *query, const char *key)
{
	size_t qlen = strlen(query);
	size_t klen = strlen(key);
	size_t i = 0;

	while (i <= qlen) {
		size_t seg_end = i;
		const char *eq = NULL;

		while (seg_end < qlen && query[seg_end] != '&')
			seg_end++;
		for (size_t j = i; j < seg_end; j++)
			if (query[j] == '=') {
				eq = query + j;
				break;
			}
		if (eq) {
			size_t klen_q = (size_t)(eq - (query + i));
			int matched = 0;
			char *v = NULL;

			if (klen_q == klen &&
			    strncmp(query + i, key, klen) == 0) {
				matched = 1;
				{
					/* unquote_plus(v) */
					size_t vlen =
						seg_end - klen_q - 1 - i;
					struct dt_sbuf b;

					dt_sb_init(&b);
					for (size_t x = 0; x < vlen; x++) {
						char c = eq[1 + x];

						if (c == '+') {
							dt_sb_putc(&b, ' ');
							continue;
						}
						if (c == '%' && x + 2 < vlen) {
							int hi = -1, lo = -1;
							char h = eq[2 + x],
							     l = eq[3 + x];

							if (h >= '0' &&
							    h <= '9')
								hi = h - '0';
							else if (h >= 'a' &&
								 h <= 'f')
								hi = h - 'a' +
								     10;
							else if (h >= 'A' &&
								 h <= 'F')
								hi = h - 'A' +
								     10;
							if (l >= '0' &&
							    l <= '9')
								lo = l - '0';
							else if (l >= 'a' &&
								 l <= 'f')
								lo = l - 'a' +
								     10;
							else if (l >= 'A' &&
								 l <= 'F')
								lo = l - 'A' +
								     10;
							if (hi >= 0 && lo >= 0) {
								dt_sb_putc(
									&b,
									(char)((hi << 4) |
									       lo));
								x += 2;
								continue;
							}
						}
						dt_sb_putc(&b, c);
					}
					v = dt_sb_finish(&b);
				}
			}
			if (matched) {
				if (v && *v)
					return v;
				free(v);
			}
		}
		if (seg_end >= qlen)
			break;
		i = seg_end + 1;
	}
	return NULL;
}

static int actions_has(const aik_json *actions, const char *name)
{
	if (!actions || aik_json_typeof(actions) != AIK_JSON_ARR)
		return 0;
	for (size_t i = 0; i < aik_json_count(actions); i++) {
		const aik_json *a = aik_json_at(actions, i);
		const aik_json *av = dt_get(a, "action");

		if (av && aik_json_typeof(av) == AIK_JSON_STR &&
		    strcmp(aik_json_str(av), name) == 0)
			return 1;
	}
	return 0;
}

/* VM 实况终端块(get_vm_status 动作;server.py:2110-2125) */
static void append_vm_block(struct dt_sbuf *reply, const aik_json *actions)
{
	aik_json *snap;
	const aik_json *reach;

	if (!actions_has(actions, "get_vm_status"))
		return;
	snap = dt_vm_status_snapshot();
	reach = dt_get(snap, "reachable");
	if (reach && aik_json_bool(reach)) {
		const aik_json *st = dt_get(snap, "status");
		const aik_json *se = dt_get(snap, "sense");

		dt_sb_putstr(reply, "\n```\n[AIKernel VM 127.0.0.1 实况]\n");
		if (st && aik_json_typeof(st) == AIK_JSON_OBJ) {
			static const char *keys[] = { "uptime", "services",
						      "sandbox", "version",
						      "load" };

			for (size_t k = 0; k < 5; k++) {
				const aik_json *v = dt_get(st, keys[k]);

				if (!v)
					continue;
				{
					char *vs = dt_pystr(v);

					dt_sb_printf(reply, "%s: %s\n",
						     keys[k], vs ? vs : "");
					free(vs);
				}
			}
		}
		if (se && aik_json_typeof(se) == AIK_JSON_OBJ) {
			size_t n = aik_json_count(se);

			for (size_t i = 0; i < n; i++) {
				const char *k = aik_json_key_at(se, i);
				char *d = dt_json_dump_default(
					aik_json_val_at(se, i));

				if (d) {
					char *head = dt_utf8_head(d, 160);

					dt_sb_printf(reply, "%s: %s\n", k,
						     head ? head : "");
					free(head);
					free(d);
				}
			}
		}
		dt_sb_putstr(reply, "```");
	} else {
		const aik_json *ev = dt_get(snap, "error");
		const char *errs = (ev && aik_json_typeof(ev) == AIK_JSON_STR)
					   ? aik_json_str(ev)
					   : "?";

		dt_sb_printf(reply, "\n(VM 138 当前不可达:%s;已断开隧道)",
			     errs);
		dt_vm_close();
	}
	aik_json_free(snap);
}

/* sandbox 只读视图块(sandbox_view 动作;server.py:2127-2136) */
static void append_sandbox_block(struct dt_sbuf *reply,
				 const aik_json *actions)
{
	aik_json *snap;
	const aik_json *reach;

	if (!actions_has(actions, "sandbox_view"))
		return;
	snap = dt_vm_sandbox_snapshot();
	reach = dt_get(snap, "reachable");
	if (reach && aik_json_bool(reach)) {
		const aik_json *rawv = dt_get(snap, "raw");
		const char *raw = (rawv && aik_json_typeof(rawv) ==
					    AIK_JSON_STR)
					  ? aik_json_str(rawv)
					  : "";
		struct dt_sbuf body;

		dt_sb_init(&body);
		/* .replace("\n---MOUNTS---\n", ...).replace("\n---PROCS---\n",
		 * ...) */
		{
			const char *p = raw;

			while (*p) {
				if (p[0] == '\n' &&
				    strncmp(p, "\n---MOUNTS---\n", 15) ==
					    0) {
					dt_sb_putstr(&body,
						     "\n$ mount | grep sandbox\n");
					p += 15;
					continue;
				}
				if (p[0] == '\n' &&
				    strncmp(p, "\n---PROCS---\n", 14) == 0) {
					dt_sb_putstr(&body,
						     "\n$ ps | grep sandbox\n");
					p += 14;
					continue;
				}
				dt_sb_putc(&body, *p);
				p++;
			}
		}
		if (dt_truthy(dt_get(snap, "empty")))
			dt_sb_putstr(&body,
				     "(当前无任何隔离区;创建属 W1 写操作,GUI "
				     "演示阶段按红线不开放)");
		dt_sb_putstr(reply,
			     "\n```\n[sandbox_status @ VM 138 (R 只读)]\n$ ls "
			     "-la /sandbox/\n");
		if (body.p)
			dt_sb_putstr(reply, body.p);
		dt_sb_putstr(reply, "\n```");
		free(body.p);
	} else {
		const aik_json *ev = dt_get(snap, "error");
		const char *errs = (ev && aik_json_typeof(ev) == AIK_JSON_STR)
					   ? aik_json_str(ev)
					   : "?";

		dt_sb_printf(reply, "\n(隔离区读取失败:%s;已断开隧道)",
			     errs);
	}
	aik_json_free(snap);
}

/* ---------------------------------------------------------------- 路由 */

int dt_route_chat_post(struct dt_req *req, struct dt_resp *r)
{
	long long t0 = dt_time();
	aik_json *body = req->json;
	const aik_json *mv = body ? dt_get(body, "message") : NULL;
	char *message;
	char *sid;
	int force_fallback;
	aik_json *actions;
	const aik_json *apps;
	long long apps_count;
	char *reply_text = NULL;
	char *source = NULL; /* malloc(默认 "demo" 由下方落填) */
	aik_json *o;

	/* message = (body.get("message") or "").strip() */
	if (!mv || !dt_truthy(mv)) {
		message = strdup("");
		if (!message)
			return -1;
	} else if (aik_json_typeof(mv) == AIK_JSON_STR) {
		message = dt_strip(aik_json_str(mv));
		if (!message)
			return -1;
	} else {
		return -1; /* int.strip() AttributeError → 关连接 */
	}
	if (!*message) {
		o = dt_new_obj();
		dt_put_str(o, "error", "empty message");
		dt_resp_json(r, 400, o);
		aik_json_free(o);
		free(message);
		return 0;
	}
	{ /* len(message) > 2000 码点 → 静默截断 */
		size_t cpl = dt_utf8_cplen(message, strlen(message));

		if (cpl > 2000) {
			char *head = dt_utf8_head(message, 2000);

			free(message);
			if (!head)
				return -1;
			message = head;
		}
	}
	{ /* sid = str(body.get("session") or "default");非法回落 default */
		const aik_json *sv = body ? dt_get(body, "session") : NULL;

		if (!sv || !dt_truthy(sv)) {
			sid = strdup("default");
		} else {
			char *s = dt_pystr(sv);

			if (!s || !dt_regex_session(s)) {
				free(s);
				sid = strdup("default");
			} else {
				sid = s;
			}
		}
		if (!sid) {
			free(message);
			return -1;
		}
	}
	force_fallback = q_val(req->query, "fallback") != NULL;

	actions = dt_parse_intents(message);
	if (!actions) {
		free(message);
		free(sid);
		return -1;
	}
	apps = dt_get_apps(0);
	apps_count = (apps && aik_json_typeof(apps) == AIK_JSON_ARR)
			     ? (long long)aik_json_count(apps)
			     : 0;
	if (aik_json_count(actions) == 0) {
		aik_json *oa = dt_match_open_app(message, apps);

		if (oa)
			aik_json_arr_push(actions, oa);
	}

	if (!force_fallback) {
		char occ_sid[40];
		char oerr[512];

		/* 超长消息在建 OCC 会话之前就拒（occ --desktop-chat 只读 4096 字节） */
		if (strlen(message) > AIK_CHAT_PROMPT_BYTES) {
			char msg[160];

			aik_json_free(actions);
			snprintf(msg, sizeof(msg),
				 "消息过长：%zu 字节，超过 occ --desktop-chat 的 %d 字节上限",
				 strlen(message), AIK_CHAT_PROMPT_BYTES);
			free(message);
			free(sid);
			return chat_error(r, 400, msg);
		}
		aik_json *creq;
		aik_json *lr;
		const aik_json *ev;
		const aik_json *tv;
		size_t tlen;

		int ostatus = 502;

		if (dt_chat_ensure_occ_sid(sid, occ_sid, &ostatus, oerr,
					   sizeof(oerr)) != 0) {
			aik_json_free(actions);
			free(message);
			free(sid);
			return chat_error(r, ostatus, oerr);
		}
		creq = dt_new_obj();
		if (!creq) {
			aik_json_free(actions);
			free(message);
			free(sid);
			return -1;
		}
		dt_put_str(creq, "session", occ_sid);
		dt_put_str(creq, "message", message);
		dt_put_str(creq, "desktop_session", sid);
		lr = dt_call_llm(creq);
		aik_json_free(creq);
		if (!lr) {
			aik_json_free(actions);
			free(message);
			free(sid);
			return -1;
		}
		ev = dt_get(lr, "error");
		if (ev && aik_json_typeof(ev) == AIK_JSON_STR) {
			const aik_json *stv = dt_get(lr, "status");
			char msg[600];
			int status = 502;

			if (stv && aik_json_typeof(stv) == AIK_JSON_INT)
				status = (int)aik_json_int(stv);
			snprintf(msg, sizeof(msg), "%s", aik_json_str(ev));
			aik_json_free(lr);
			aik_json_free(actions);
			free(message);
			free(sid);
			return chat_error(r, status, msg);
		}
		ev = dt_get(lr, "source");
		tv = dt_get(lr, "text");
		source = strdup(ev && aik_json_typeof(ev) == AIK_JSON_STR
					? aik_json_str(ev)
					: "occ");
		reply_text = strdup(tv && aik_json_typeof(tv) == AIK_JSON_STR
					 ? aik_json_str(tv)
					 : "");
		aik_json_free(lr);
		if (!source) {
			source = strdup("occ");
			if (!source) {
				aik_json_free(actions);
				free(reply_text);
				free(message);
				free(sid);
				return -1;
			}
		}
		if (!reply_text) {
			aik_json_free(actions);
			free(message);
			free(sid);
			return -1;
		}
		tlen = strlen(reply_text);
		dt_chat_extract_tag(reply_text, &tlen, actions);
		reply_text[tlen] = '\0';
		{
			char *s2 = dt_strip(reply_text);

			free(reply_text);
			reply_text = s2;
			if (!reply_text) {
				aik_json_free(actions);
				free(message);
				free(sid);
				return -1;
			}
		}
	}
	/* 强制降级分支的预算日志:冻结时钟下恒不触发,略 */

	if (!reply_text) {
		reply_text = dt_demo_reply(message, actions, apps_count);
		free(source);
		source = strdup("demo");
		if (!reply_text || !source) {
			aik_json_free(actions);
			free(reply_text);
			free(message);
			free(sid);
			return -1;
		}
	}
	{
		/* VM 实况附加块(无论云端/demo 来源) */
		struct dt_sbuf full;

		dt_sb_init(&full);
		dt_sb_putstr(&full, reply_text);
		free(reply_text);
		reply_text = NULL;
		append_vm_block(&full, actions);
		append_sandbox_block(&full, actions);
		reply_text = dt_sb_finish(&full);
		if (!reply_text) {
			aik_json_free(actions);
			free(message);
			free(sid);
			return -1;
		}
	}
	{
		long long took = (dt_time() - t0) * 1000;
		char ts[32];
		aik_json *eu, *ea;

		dt_strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S");
		eu = dt_new_obj();
		dt_put_str(eu, "role", "user");
		dt_put_str(eu, "content", message);
		dt_put_str(eu, "ts", ts);
		if (dt_append_chat(sid, eu) != 0)
			dt_log("聊天持久化失败: OSError");
		ea = dt_new_obj();
		dt_put_str(ea, "role", "assistant");
		dt_put_str(ea, "content", reply_text);
		dt_put_str(ea, "ts", ts);
		dt_put_str(ea, "source", source);
		if (dt_append_chat(sid, ea) != 0)
			dt_log("聊天持久化失败: OSError");

		{ /* 日志(不进差分) */
			struct dt_sbuf lg;
			char *head40 = dt_utf8_head(message, 40);

			dt_sb_init(&lg);
			dt_sb_printf(&lg, "chat: src=%s acts=[", source);
			for (size_t i = 0; i < aik_json_count(actions); i++) {
				const aik_json *a = aik_json_at(actions, i);
				const aik_json *av = dt_get(a, "action");

				if (i)
					dt_sb_puts(&lg, ", ", 2);
				dt_sb_putstr(&lg,
					     av &&
						     aik_json_typeof(av) ==
							     AIK_JSON_STR
					     ? aik_json_str(av)
					     : "?");
			}
			dt_sb_printf(&lg, "] took=%lldms msg='%s'", took,
				     head40 ? head40 : "");
			dt_log("%s", lg.p ? lg.p : "chat");
			free(lg.p);
			free(head40);
		}

		o = dt_new_obj();
		dt_put_str(o, "reply", reply_text);
		aik_json_obj_put(o, "actions", actions); /* 所有权移交 */
		dt_put_str(o, "source", source);
		dt_put_int(o, "took_ms", took);
		dt_put_str(o, "session", sid);
		dt_resp_json(r, 200, o);
		aik_json_free(o);
	}
	free(reply_text);
	free(source);
	free(message);
	free(sid);
	return 0;
}

int dt_route_chat_fallback(struct dt_req *req, struct dt_resp *r)
{
	char *msg = q_val(req->query, "fallback");
	const aik_json *apps;
	long long apps_count;
	char *reply;
	aik_json *o;

	if (!msg) {
		msg = strdup("你好"); /* parse_qs 默认值,理论不可达 */
		if (!msg)
			return -1;
	}
	apps = dt_get_apps(0);
	apps_count = (apps && aik_json_typeof(apps) == AIK_JSON_ARR)
			     ? (long long)aik_json_count(apps)
			     : 0;
	reply = dt_demo_reply(msg, NULL, apps_count);
	free(msg);
	if (!reply)
		return -1;
	o = dt_new_obj();
	dt_put_str(o, "reply", reply);
	aik_json_obj_put(o, "actions", dt_new_arr());
	dt_put_str(o, "source", "demo");
	dt_resp_json(r, 200, o);
	aik_json_free(o);
	free(reply);
	return 0;
}

/* ---------------------------------------------------------------- B5.2 确认端点 */

static int confirm_resp_error(struct dt_resp *r, int status, const char *err)
{
	aik_json *o = dt_new_obj();

	if (!o)
		return -1;
	dt_put_bool(o, "ok", 0);
	dt_put_str(o, "error", err);
	dt_resp_json(r, status, o);
	aik_json_free(o);
	return 0;
}

/* GET /api/chat/confirm?session=<s> → {"pending":null|{…}}
 * B7-4a：本轮（或刚结束的上一轮）有 D/G 工具事件时再带 "events":[…]
 * （纯增量；没有事件时该字段不出现，旧响应逐字节不变）。 */
int dt_route_chat_confirm_get(struct dt_req *req, struct dt_resp *r)
{
	char *session = q_val(req->query, "session");
	struct dt_confirm_turn snap;
	struct dt_tool_evs evs;
	int have = 0, have_ev = 0;
	aik_json *o;

	if (!session || !confirm_session_valid(session)) {
		free(session);
		return confirm_resp_error(r, 400, "bad_session");
	}
	pthread_mutex_lock(&g_confirm_lock);
	{
		struct dt_confirm_turn *slot = confirm_find_locked(session);
		struct dt_tool_evs *es = tool_evs_find_locked(session);

		if (slot && slot->pending) {
			snap = *slot;
			have = 1;
		}
		if (es && es->n > 0) {
			evs = *es;
			have_ev = 1;
		}
	}
	pthread_mutex_unlock(&g_confirm_lock);
	free(session);
	o = dt_new_obj();
	if (!o)
		return -1;
	if (!have) {
		dt_put_null(o, "pending");
	} else {
		aik_json *p = dt_new_obj();

		if (!p) {
			aik_json_free(o);
			return -1;
		}
		dt_put_str(p, "turn", snap.turn);
		dt_put_int(p, "id", snap.id);
		dt_put_str(p, "tool", snap.tool);
		dt_put_str(p, "risk", snap.risk);
		dt_put_str(p, "why", snap.why);
		dt_put_str(p, "digest", snap.digest);
		dt_put_bool(p, "ses_allow", snap.ses_allow);
		if (aik_json_obj_put(o, "pending", p) != 0) {
			aik_json_free(p);
			aik_json_free(o);
			return -1;
		}
	}
	if (have_ev) {
		aik_json *arr = dt_new_arr();
		int ok = arr != NULL;

		for (int i = 0; ok && i < evs.n; i++) {
			const struct dt_tool_ev *e = &evs.ev[i];
			aik_json *eo = dt_new_obj();

			if (!eo) {
				ok = 0;
				break;
			}
			dt_put_int(eo, "id", e->id);
			dt_put_str(eo, "state", e->state);
			dt_put_str(eo, "kind", "tool");
			dt_put_str(eo, "title", e->title);
			dt_put_str(eo, "detail", e->detail);
			dt_put_int(eo, "current", e->current);
			dt_put_int(eo, "total", e->total);
			dt_put_str(eo, "unit", e->unit);
			dt_put_str(eo, "note", e->note);
			if (aik_json_arr_push(arr, eo) != 0) {
				aik_json_free(eo);
				ok = 0;
			}
		}
		if (ok && aik_json_obj_put(o, "events", arr) != 0)
			ok = 0;
		if (!ok) {
			aik_json_free(arr);
			aik_json_free(o);
			return -1;
		}
	}
	dt_resp_json(r, 200, o);
	aik_json_free(o);
	return 0;
}

/* POST /api/chat/confirm {"session","turn","id","answer":"y|n|s"} */
int dt_route_chat_confirm_post(struct dt_req *req, struct dt_resp *r)
{
	const aik_json *sv = req->json ? dt_get(req->json, "session") : NULL;
	const aik_json *tv = req->json ? dt_get(req->json, "turn") : NULL;
	const aik_json *iv = req->json ? dt_get(req->json, "id") : NULL;
	const aik_json *av = req->json ? dt_get(req->json, "answer") : NULL;
	const char *session, *turn, *answer;
	long long id;
	const char *err = NULL;
	int status = 409;
	aik_json *o;

	if (!sv || aik_json_typeof(sv) != AIK_JSON_STR ||
	    !tv || aik_json_typeof(tv) != AIK_JSON_STR ||
	    !iv || aik_json_typeof(iv) != AIK_JSON_INT ||
	    !av || aik_json_typeof(av) != AIK_JSON_STR)
		return confirm_resp_error(r, 400, "bad_request");
	session = aik_json_str(sv);
	turn = aik_json_str(tv);
	answer = aik_json_str(av);
	id = aik_json_int(iv);
	if (!confirm_session_valid(session) || strlen(turn) != DT_CONFIRM_TURN_HEX ||
	    id < 1 || id > 999999)
		return confirm_resp_error(r, 400, "bad_request");
	for (size_t i = 0; i < DT_CONFIRM_TURN_HEX; i++)
		if (!((turn[i] >= '0' && turn[i] <= '9') ||
		      (turn[i] >= 'a' && turn[i] <= 'f')))
			return confirm_resp_error(r, 400, "bad_request");
	if (strlen(answer) != 1 || !strchr("yns", answer[0]))
		return confirm_resp_error(r, 400, "bad_answer");

	pthread_mutex_lock(&g_confirm_lock);
	{
		struct dt_confirm_turn *slot = confirm_find_locked(session);
		int fd;

		if (!slot || strcmp(slot->turn, turn) != 0 || !slot->pending ||
		    slot->id != (int)id) {
			err = "no_pending";
			goto unlock;
		}
		if (answer[0] == 's') {
			if (!slot->ses_allow || !confirm_key_valid(slot->key) ||
			    !confirm_allow_has_room_locked(session, slot->key)) {
				err = "s_not_allowed";
				goto unlock;
			}
		}
		fd = slot->fd;
		if (fd < 0 || confirm_write_answer(fd, (int)id, answer[0]) != 0) {
			confirm_clear_pending_locked(slot);
			err = "no_pending";
			goto unlock;
		}
		/* 写成功后同一临界区入库：A 帧先到，放行键才生效 */
		if (answer[0] == 's' &&
		    confirm_allow_add_locked(session, slot->key) != 0) {
			confirm_clear_pending_locked(slot);
			err = "s_not_allowed";
			goto unlock;
		}
		confirm_clear_pending_locked(slot);
	}
unlock:
	pthread_mutex_unlock(&g_confirm_lock);
	if (err)
		return confirm_resp_error(r, status, err);
	o = dt_new_obj();
	if (!o)
		return -1;
	dt_put_bool(o, "ok", 1);
	dt_resp_json(r, 200, o);
	aik_json_free(o);
	return 0;
}

/* ---------------------------------------------------------------- 模型配置代理 */

static int model_field_plain(const char *s, size_t max)
{
	size_t n;

	if (!s)
		return 0;
	n = strlen(s);
	if (n < 1 || n >= max)
		return 0;
	for (const unsigned char *p = (const unsigned char *)s; *p; p++)
		if (*p < 33 || *p > 126)
			return 0;
	return 1;
}

static const char *model_result_name(unsigned result)
{
	switch (result) {
	case AIK_SETUP_APPLIED:
		return "applied";
	case AIK_SETUP_TESTED:
		return "tested";
	case AIK_SETUP_PROBE_FAILED:
		return "probe_failed";
	case AIK_SETUP_STALE:
		return "stale";
	case AIK_SETUP_UNSAFE:
		return "unsafe";
	case AIK_SETUP_WRITE_FAILED:
		return "write_failed";
	case AIK_SETUP_INVALID:
	default:
		return "invalid";
	}
}

static const char *model_result_text(unsigned result)
{
	switch (result) {
	case AIK_SETUP_INVALID:
		return "模型配置参数不合法（只允许可见 ASCII，且不得超长）";
	case AIK_SETUP_PROBE_FAILED:
		return "模型连通性测试失败：请检查 Base URL、模型名与 API Key";
	case AIK_SETUP_STALE:
		return "配置文件在测试期间被其他程序改动，请重试";
	case AIK_SETUP_WRITE_FAILED:
		return "写入 model.toml 失败（权限或磁盘）";
	case AIK_SETUP_UNSAFE:
		return "配置目录不安全：$HOME/.aikernel 必须属于当前用户且不可被他人写入";
	default:
		return "模型配置助手返回未知结果";
	}
}

static int model_result_status(unsigned result)
{
	switch (result) {
	case AIK_SETUP_INVALID:
		return 400;
	case AIK_SETUP_STALE:
		return 409;
	case AIK_SETUP_WRITE_FAILED:
		return 500;
	case AIK_SETUP_UNSAFE:
		return 503;
	case AIK_SETUP_PROBE_FAILED:
	default:
		return 502;
	}
}

/* OCC_DESKTOP_* 的 TEST 只接受同 UID 的 AF_UNIX+SOCK_SEQPACKET 于 fd0 */
static int model_setup_spawn(char *const argv[], char **envp, pid_t *pid,
			     int *fd_out)
{
	int fds[2] = { -1, -1 };
	posix_spawn_file_actions_t fa;
	int fa_ready = 0;
	int rc = -1;

	if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, fds) != 0)
		return -1;
	if (fds[0] < 3 || fds[1] < 3)
		goto out;
	if (posix_spawn_file_actions_init(&fa) != 0)
		goto out;
	fa_ready = 1;
	if (posix_spawn_file_actions_adddup2(&fa, fds[1], STDIN_FILENO) ||
	    posix_spawn_file_actions_addopen(&fa, STDOUT_FILENO, "/dev/null",
					     O_WRONLY, 0) ||
	    posix_spawn_file_actions_addopen(&fa, STDERR_FILENO, "/dev/null",
					     O_WRONLY, 0) ||
	    posix_spawn_file_actions_addclose(&fa, fds[0]) ||
	    posix_spawn_file_actions_addclose(&fa, fds[1]))
		goto out;
	if (posix_spawn(pid, argv[0], &fa, NULL, argv, envp) != 0)
		goto out;
	close(fds[1]);
	fds[1] = -1;
	*fd_out = fds[0];
	fds[0] = -1;
	rc = 0;
out:
	if (fa_ready)
		posix_spawn_file_actions_destroy(&fa);
	if (fds[0] >= 0)
		close(fds[0]);
	if (fds[1] >= 0)
		close(fds[1]);
	return rc;
}

static int model_setup_reply(int fd, struct aik_setup_reply *reply, int ms)
{
	long long deadline = occ_now_ms() + ms;

	for (;;) {
		struct pollfd p = { fd, POLLIN, 0 };
		long long remain = deadline - occ_now_ms();
		ssize_t n;
		int rc;

		if (remain <= 0)
			return -1;
		rc = poll(&p, 1, remain < 1000 ? (int)remain : 1000);
		if (rc < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (rc == 0)
			continue;
		n = recv(fd, reply, sizeof(*reply), MSG_TRUNC);
		if (n != (ssize_t)sizeof(*reply))
			return -1;
		if (reply->version != AIK_SETUP_VERSION)
			return -1;
		if (reply->result < AIK_SETUP_VIEW ||
		    reply->result > AIK_SETUP_WRITE_FAILED)
			return -1;
		if (!memchr(reply->model, 0, sizeof(reply->model)))
			return -1;
		return 0;
	}
}

static void model_setup_reap(pid_t pid)
{
	int status;

	if (occ_wait(pid, &status, 2000) == 1)
		return;
	kill(pid, SIGTERM);
	if (occ_wait(pid, &status, 2000) == 1)
		return;
	kill(pid, SIGKILL);
	(void)occ_wait(pid, &status, 2000);
}

static int model_resp_error(struct dt_resp *r, int status, const char *result,
			    const char *err)
{
	aik_json *o = dt_new_obj();

	if (!o)
		return -1;
	dt_put_bool(o, "ok", 0);
	dt_put_str(o, "result", result);
	dt_put_str(o, "error", err);
	dt_resp_json(r, status, o);
	aik_json_free(o);
	return 0;
}

/* POST /api/model/config {"protocol","model","url","api_key"} */
int dt_route_model_config(struct dt_req *req, struct dt_resp *r)
{
	const aik_json *pv = req->json ? dt_get(req->json, "protocol") : NULL;
	const aik_json *mv = req->json ? dt_get(req->json, "model") : NULL;
	const aik_json *uv = req->json ? dt_get(req->json, "url") : NULL;
	const aik_json *kv = req->json ? dt_get(req->json, "api_key") : NULL;
	const char *protocol;
	char *argv[3];
	char **envp = NULL;
	struct occ_env_opts eopts;
	struct aik_setup_request sreq;
	struct aik_setup_request apply;
	struct aik_setup_reply reply;
	const char *errmsg = NULL;
	unsigned result = AIK_SETUP_INVALID;
	char model_out[AIK_SETUP_MODEL_MAX];
	pid_t pid = -1;
	int fd = -1;
	int ok = 0;
	int status = 502;
	aik_json *o;

	memset(&sreq, 0, sizeof(sreq));
	memset(&apply, 0, sizeof(apply));
	memset(model_out, 0, sizeof(model_out));
	if (!pv || aik_json_typeof(pv) != AIK_JSON_STR ||
	    !mv || aik_json_typeof(mv) != AIK_JSON_STR ||
	    !uv || aik_json_typeof(uv) != AIK_JSON_STR ||
	    !kv || aik_json_typeof(kv) != AIK_JSON_STR)
		return model_resp_error(r, 400, "invalid", "bad_request");
	protocol = aik_json_str(pv);
	if (!strcmp(protocol, "openai"))
		sreq.protocol = AIK_SETUP_OPENAI;
	else if (!strcmp(protocol, "anthropic"))
		sreq.protocol = AIK_SETUP_ANTHROPIC;
	else
		return model_resp_error(r, 400, "invalid",
					"protocol 必须是 openai 或 anthropic");
	if (!model_field_plain(aik_json_str(mv), AIK_SETUP_MODEL_MAX) ||
	    !model_field_plain(aik_json_str(uv), AIK_SETUP_URL_MAX) ||
	    !model_field_plain(aik_json_str(kv), AIK_SETUP_KEY_MAX))
		return model_resp_error(
			r, 400, "invalid",
			"model/url/api_key 必须是可见 ASCII 且不超长（96/256/768）");
	sreq.version = AIK_SETUP_VERSION;
	sreq.operation = AIK_SETUP_TEST;
	snprintf(sreq.model, sizeof(sreq.model), "%s", aik_json_str(mv));
	snprintf(sreq.url, sizeof(sreq.url), "%s", aik_json_str(uv));
	snprintf(sreq.key, sizeof(sreq.key), "%s", aik_json_str(kv));

	/* key 只活在本函数：DOM 里的副本与原始 body 都就地清零 */
	explicit_bzero((char *)aik_json_str(kv), aik_json_strlen(kv));
	if (req->body)
		explicit_bzero(req->body, req->body_len);

	if (access(occ_binary(), X_OK) != 0) {
		result = AIK_SETUP_UNSAFE;
		errmsg = "desktop 模型配置助手不可用：occ 不可执行";
		goto respond;
	}
	memset(&eopts, 0, sizeof(eopts));
	eopts.model_setup = 1;
	envp = occ_env_build(&eopts);
	if (!envp) {
		result = AIK_SETUP_UNSAFE;
		errmsg = "无法构造模型配置助手的环境";
		goto respond;
	}
	argv[0] = (char *)occ_binary();
	argv[1] = "--desktop-model";
	argv[2] = NULL;
	if (model_setup_spawn(argv, envp, &pid, &fd) != 0) {
		result = AIK_SETUP_UNSAFE;
		errmsg = "desktop 模型配置助手不可用（occ --desktop-model）";
		goto respond;
	}
	if (send(fd, &sreq, sizeof(sreq), MSG_NOSIGNAL) !=
	    (ssize_t)sizeof(sreq)) {
		result = AIK_SETUP_UNSAFE;
		errmsg = "无法向模型配置助手发送请求";
		goto respond;
	}
	if (model_setup_reply(fd, &reply, 45000) != 0) {
		result = AIK_SETUP_PROBE_FAILED;
		errmsg = "模型连通性测试超时（45s）";
		goto respond;
	}
	if (reply.result != AIK_SETUP_TESTED) {
		result = reply.result;
		errmsg = model_result_text(result);
		goto respond;
	}
	/* TESTED → 空 APPLY（version + operation=APPLY） */
	apply.version = AIK_SETUP_VERSION;
	apply.operation = AIK_SETUP_APPLY;
	if (send(fd, &apply, sizeof(apply), MSG_NOSIGNAL) !=
	    (ssize_t)sizeof(apply)) {
		result = AIK_SETUP_WRITE_FAILED;
		errmsg = "模型配置助手连接中断";
		goto respond;
	}
	if (model_setup_reply(fd, &reply, 10000) != 0) {
		result = AIK_SETUP_WRITE_FAILED;
		errmsg = "写入配置超时（10s）";
		goto respond;
	}
	result = reply.result;
	if (result == AIK_SETUP_APPLIED) {
		ok = 1;
		snprintf(model_out, sizeof(model_out), "%s", reply.model);
	} else {
		errmsg = model_result_text(result);
	}
respond:
	if (fd >= 0)
		close(fd);
	if (pid > 0)
		model_setup_reap(pid);
	occ_env_free(envp);
	explicit_bzero(&sreq, sizeof(sreq));
	explicit_bzero(&apply, sizeof(apply));
	explicit_bzero(&reply, sizeof(reply));
	o = dt_new_obj();
	if (!o)
		return -1;
	if (ok) {
		status = 200;
		dt_put_bool(o, "ok", 1);
		dt_put_str(o, "result", "applied");
		dt_put_str(o, "model", model_out);
	} else {
		status = model_result_status(result);
		dt_put_bool(o, "ok", 0);
		dt_put_str(o, "result", model_result_name(result));
		dt_put_str(o, "error",
			   errmsg ? errmsg : model_result_text(result));
	}
	dt_log("%s %s -> %d", req->method, req->path, status);
	dt_resp_json(r, status, o);
	aik_json_free(o);
	return 0;
}
