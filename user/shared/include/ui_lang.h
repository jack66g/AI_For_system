/* SPDX-License-Identifier: GPL-2.0 */
/*
 * ui_lang.h - 桌面/文字端共用的界面语言开关（P0 桌面多语言施工包 A 部）
 *
 * 一个开关管两端：桌面原生程序（user/desktop/native，经 desktop_lang.c
 * 包一层查表）与文字端 occ/TUI（occ_lang.c 的 tui_lang_init_env）都经
 * 本模块解析同一份语言设置。libc-only，零第三方依赖；两端各自链接。
 *
 * 生效优先级（两端逐字一致）：
 *   1. 进程启动时的环境变量 OCC_LANG（值经 ui_lang_normalize 合法才生效；
 *      只在进程启动时读一次并记住——之后程序自己 setenv 的 OCC_LANG
 *      不会被当成「用户覆盖」读回来）；
 *   2. 用户文件 ~/.aikernel/lang.conf（UI_LANG_USER_CONF 可覆盖路径）；
 *   3. 系统文件 /etc/aikernel/lang.conf（UI_LANG_CONF 可覆盖路径）；
 *   4. 缺省 zh。
 *
 * 两个文件同格式：文本，一行 `lang = zh|en`；解析容忍空行、`#` 注释、
 * 行首尾空白、未知键（忽略）；文件缺失/不可读/无合法值 → 落到下一级。
 * 超长行（≥511 字节，fgets 缓冲区装不下其换行）整行丢弃，从下一行
 * 继续——超长行的任何片段不得被当成配置。多个 lang 行以第一个合法
 * 值为准。出厂镜像不放系统文件 = 全中文（与既有行为逐字节一致）。
 *
 * 写入口（ui_lang_set_user/ui_lang_set_system）为原子写：同目录临时文件
 * （O_EXCL 0600）+ write + fsync + rename + 目录 fsync；失败清理临时
 * 文件、旧文件不动。文件落 0644；父目录缺失则补建（0755，只建缺的
 * 目录层），目录里别的东西一个不碰。同名残留临时文件（文件名含本
 * 进程 pid，活进程 pid 唯一，不可能属于别的活进程）一律视为上次
 * 崩溃的残留：凡遇 EEXIST 直接删掉重试一次，再失败如实上报。
 *
 * 错误契约（语言中立）：写入口返回原因码（UI_LANG_OK/ERR_*）；err
 * 只放诊断细节（路径、strerror(errno) 原文），不放任何整句——整句
 * 话术由调用方按自己的语言组织。
 *
 * 测试接缝：UI_LANG_CONF / UI_LANG_USER_CONF 环境变量覆盖两个文件路径
 * （单测把它们指到临时文件）；ui_lang_test_reset() 仅供单测复位快照
 * （生产代码不得调用）。
 */
#ifndef _UI_LANG_H
#define _UI_LANG_H

#include <stddef.h>

#define UI_LANG_ZH "zh"
#define UI_LANG_EN "en"

/* 写入口原因码：成功 0；失败为负，err（可为 NULL）只带诊断细节。 */
#define UI_LANG_OK		0
#define UI_LANG_ERR_VALUE	(-1)	/* 值不是 zh/en（没写盘，什么都没改） */
#define UI_LANG_ERR_PATH	(-2)	/* 定位不了文件（HOME 未设置/路径过长）；
					 * err = 出问题的路径，无路径可给时为
					 * "HOME" */
#define UI_LANG_ERR_DIR		(-3)	/* 目录建不出/不是目录；err =
					 * "<目录>: <strerror(errno)>" */
#define UI_LANG_ERR_WRITE	(-4)	/* 临时文件/写入/fsync/rename 失败，
					 * 旧文件完好；err =
					 * "<路径>: <strerror(errno)>" */

/* 归一语言值：跳过首尾空白后与 "zh"/"en" 不分大小写匹配，返回
 * "zh"/"en"（静态串）；其它（NULL/空/未知）返回 NULL。 */
const char *ui_lang_normalize(const char *value);

/* 读一个语言配置文件。文件给出合法值：返回 0 且 out 为 "zh"/"en"；
 * 文件缺失/不可读/解析不出合法值：返回 1，out 不动。cap 至少 3。
 * 多个 lang 行时以第一个合法值为准；超长行（≥511 字节）整行丢弃，
 * 其任何片段不参与解析。 */
int ui_lang_read_file(const char *path, char *out, size_t cap);

/* 读一次 OCC_LANG 快照并解析出生效语言（env > 用户文件 > 系统文件 >
 * zh）。幂等：只有第一次调用读环境/文件，之后全部走已记住的快照。 */
void ui_lang_init(void);

/* 生效语言写入 out（"zh"/"en"，恒 NUL 结尾）。未 init 则先隐式 init。
 * 返回 0；out/cap 非法或 cap 不足返回 -1（out 置空）。 */
int ui_lang_resolve(char *out, size_t cap);

/* 当前生效语言是否英文（resolve 的便捷面）。 */
int ui_lang_is_en(void);

/* 系统文件给出的默认语言（只读系统文件一级；缺失/非法 → "zh"）。
 * 返回 0；out/cap 非法或 cap 不足返回 -1。 */
int ui_lang_system_default(char *out, size_t cap);

/* 把 lang 持久化为调用者的用户文件（~/.aikernel/lang.conf；路径可被
 * UI_LANG_USER_CONF 覆盖）。lang 须为合法值（不分大小写、容忍首尾
 * 空白）。父目录不存在则补建（0755，只建缺的层）；文件不存在则整文件
 * 新建，存在则整体替换（原子写，单行 lang = <值>）。
 * 返回原因码（UI_LANG_OK / UI_LANG_ERR_*，见上方定义）。 */
int ui_lang_set_user(const char *lang, char *err, size_t errlen);

/* 把 lang 写入系统文件 /etc/aikernel/lang.conf（路径可被 UI_LANG_CONF
 * 覆盖）。lang 须为合法值。父目录缺失同样补建（0755）；权限不够
 * （非 root 写 /etc）如实返回 UI_LANG_ERR_WRITE（err 含
 * "<路径>: <strerror>"）。root 判定不在本模块——调用方（aikctl）
 * 自行先行判定，这里只如实反映文件系统结果。
 * 返回原因码（UI_LANG_OK / UI_LANG_ERR_*）。 */
int ui_lang_set_system(const char *lang, char *err, size_t errlen);

/* 仅单测：复位快照/生效档，让下一次 init 重新读环境与文件。
 * 生产代码不得调用（等效于「重启进程」）。 */
void ui_lang_test_reset(void);

#endif /* _UI_LANG_H */
