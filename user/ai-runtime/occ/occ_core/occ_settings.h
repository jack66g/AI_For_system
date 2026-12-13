/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_settings.h - OCC 用户行为开关持久化（B3，PL-3 §4.13）
 *
 * 只存/取/审计/解析，不引用 occ_ac/occ_sme 符号——生效由 occ.c 调
 * 绑定层 setter（occ_ac_set_auto_enabled / occ_sme_set_write_enabled）。
 *
 * 文件：OCC_SETTINGS_PATH 显式覆盖；否则 $HOME/.occ/settings.toml。
 * 格式（自有文件，新键；不碰 model.toml/[ui]）：
 *   # OCC 用户设置（/autocompact /memory /permission 写入）
 *   autocompact = true
 *   memory_write = true
 *   permission_mode = "auto"
 *
 * 解析容忍空行/#注释/空白/未知键（忽略）；文件缺失=缺省全 on + 档位
 * auto（新装默认）；文件存在但不可读、语法坏或 permission_mode 值
 * 非法=布尔项缺省全 on + 档位 readonly（最窄档——「缺=默认，坏=最窄」：
 * 主动选了 readonly 的用户文件损坏后不得被放宽）+ load_error 供
 * /status 如实展示。permission_mode 键缺失（旧版文件/新装）=auto。
 *
 * 写面：同目录临时文件（含 pid）O_WRONLY|O_CREAT|O_EXCL 0600 →
 * write → fsync → rename → fsync 目录。失败清理临时文件、旧文件不动、
 * 返回 -1；调用方不得改内存态/生效态。两个 setter 都整文件重写
 * （布尔项与档位互不丢键）。
 *
 * 审计：每次实际变更尝试追加 <设置目录>/settings.audit（缺省即
 * ~/.occ/settings.audit），O_APPEND|O_CREAT 0600，一行含
 *   ts=<epoch> uid=<uid> event=settings name=<name>
 *   old=on|off new=on|off source=<source> result=ok|write-failed
 * （permission_mode 行的 old/new 打档位串 readonly|auto|full。）
 * 值未变=无审计（status/no-op 不写）。
 */
#ifndef _OCC_SETTINGS_H
#define _OCC_SETTINGS_H

#include <stddef.h>

/* 设置项名（occ_settings_set 的 name；审计 name= 同值） */
#define OCC_SETTINGS_AUTOCOMPACT "autocompact"
#define OCC_SETTINGS_MEMORY_WRITE "memory_write"
#define OCC_SETTINGS_PERMISSION_MODE "permission_mode"

/* permission_mode 的合法值（LD-01 用户三档；审计 old/new 同串） */
#define OCC_SETTINGS_PERM_READONLY "readonly"
#define OCC_SETTINGS_PERM_AUTO     "auto"
#define OCC_SETTINGS_PERM_FULL     "full"

/*
 * occ_settings_init - 读设置文件并置内存态。
 * 返回 0=成功（含文件缺失/缺省）；-1=读/解析/目录错误（仍置缺省全 on，
 * 并在 load_error 留人话原因）。
 */
int occ_settings_init(char *err, size_t errlen);

int occ_settings_autocompact(void);
int occ_settings_memory_write(void);

/*
 * occ_settings_permission_mode - 解析后的用户档位（LD-01）。
 * out 恒填 "readonly"|"auto"|"full"（init 未跑/路径错/读失败/解析坏
 * → "readonly" 最窄；文件缺失/缺键 → "auto" 新装默认）。返回恒 0
 * （值合法性由本模块保证）。out==NULL 或 cap==0 时直接返回、不写
 * out——与其向过小缓冲截断写入（会产出非法 token 串），不动调用方
 * 缓冲更不易误用（R1-D2：现存全部调用方均传合法 out/cap，故只把
 * 注释改到与实现一致，不改行为）。
 */
int occ_settings_permission_mode(char *out, size_t cap);

/*
 * occ_settings_set_permission_mode - 切换用户档位并原子落盘（LD-01）。
 * mode 必须是 "readonly"|"auto"|"full" 精确串。与当前值相同 → 返回 1
 * （不写盘、不写审计——桌面每 turn 可能重放同档 S 帧）；成功 → 0 并
 * 写 settings.audit 一行（old/new 打档位串）；失败 → -1（旧文件不动）。
 */
int occ_settings_set_permission_mode(const char *mode, const char *source,
				     char *err, size_t errlen);

/* 无错返回 0；有错返回 -1 并填人话（buf 可为 NULL） */
int occ_settings_load_error(char *buf, size_t cap);

/* 设置加载错误句的统一容量。写侧 g_load_err 是 2*SET_PATH_MAX=2048
 * （occ_settings.c），读侧（occ.c 的显示句拼装）以本常量取齐：写侧
 * 放大而读侧不放大时，长路径的错误句到 /permission、/autocompact
 * 的显示句会被截到 255，路径尾可读的目标在显示面上落空。改容量时
 * 两处（含 lpart 的前缀余量）一起动。 */
#define OCC_SETTINGS_LOAD_ERR_MAX 2048

/*
 * occ_settings_fmt_local_ts - epoch 毫秒 → 本地时间 "YYYY-MM-DD HH:MM:SS"。
 * B 路 occ_ac_last_auto/occ_sme_last_write 的 *ts 是毫秒（见 occ_ac.h/
 * occ_sme.h），本函数负责 /1000；ms<=0 或格式化失败填 "未知时间"。
 * （单测 TZ 无关断言：ms=1700000000000 输出含 "2023"。）
 */
void occ_settings_fmt_local_ts(long long ms, char *buf, size_t cap);

/*
 * occ_settings_set - 改一项并原子落盘。
 * 返回 0=已改并落盘 1=值未变（无写无审计） -1=失败（旧值/旧文件保留）
 */
int occ_settings_set(const char *name, int on, const char *source,
		     char *err, size_t errlen);

/*
 * occ_settings_parse_autocompact - 解析 /autocompact 指令后余串。
 * *action: 0=status 1=on 2=off。arg 可为 NULL/空。非法返回 -1。
 */
int occ_settings_parse_autocompact(const char *arg, int *action, char *err,
				   size_t errlen);

/*
 * occ_settings_parse_memory - 解析 /memory 指令后余串。
 * *action: 0=status 1=write on 2=write off 3=明确拒绝 /memory off|on
 *          4=用法（/memory write 缺 on|off 或多余参数）。非法返回 -1。
 */
int occ_settings_parse_memory(const char *arg, int *action, char *err,
			      size_t errlen);

/* 单测复位静态态（生产勿调用） */
void occ_settings_test_reset(void);

#endif /* _OCC_SETTINGS_H */
