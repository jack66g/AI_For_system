#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
#
# tests/test_wiring.sh - 出厂接线件与源码的静态核对（x1r2 R3/R9/R1 的回归面）
#
# 用法：bash user/services/automount/tests/test_wiring.sh
#   任意身份可跑；不安装任何东西、不碰 /etc。临时物只在自己的 mktemp 目录，
#   退出即删。退出码：0=全过 / 1=有失败。
#
# 查什么：
#   - udev 规则只管 add|change、不再在 remove 上拉单元、不占 udev worker；
#   - 模板单元的拔盘清理链三件（RemainAfterExit / BindsTo / ExecStop）
#     与超时护栏，并且没有把 oneshot 不吃的 RuntimeMaxSec 写回去；
#   - 辅助程序源码：不读环境变量、没有 seteuid 降权分支（R9）、不在挂载点
#     上直接 open（R1）；
#   - 结果码（语言口径）：两个子命令函数的每条 return 都经 am_result()；
#     出厂件 stdout 恒一行 ASCII 码且与退出码相符（非 root 才实测）；
#     eject 码表与桌面侧 file_eject_result_text 一一对应（桌面没有这个
#     函数的基线上 SKIP）；
#   - 光驱弹出后的「允许取出介质」（LOCKDOOR 0、不吐盘、解锁失败不进
#     审计字段）与挂载点所有权标记、watch 启动扫 /media 的开机收口：
#     常量、八处「先摘标记再删目录」的统一入口、注入面三件都在位；
#   - systemd-analyze verify（有这条命令才做）：模板单元零告警。
#     udev 规则的语法检查在 udevadm 249 上没有不装也能跑的入口
#     （无 verify 子命令、test 要 root），留给真机验收脚本第 4 节。
#   - 出厂件 × 树里真正的出厂配置（上机返工二版 D1）：--check-conf 走的就是
#     mount 用的那条解析路径，第一版的解析器不认行尾注释、出厂配置原样
#     E_CONF，单测与 --selftest 都不加载这份文件，缺陷就这样出了厂；
#     坏值的点名（行号、键、值）也在出厂件上实测（D3）；
#   - 标准挂载选项不再写进选项串（上机返工二版 D2：内核 6.18 的 vfat 对
#     选项串里的 nosuid 回 EINVAL，6.8 的构建机测不出）；
#   - 出厂件不比源码旧：出厂件的用例查的必须是现有源码编出来的那一个
#     （`make -C tests automount` 过去不编出厂件，现在先 make all）；
set -u

HERE=$(cd "$(dirname "$0")" && pwd)
AM=$(cd "$HERE/../../../../user/services/automount" && pwd)
ROOT=$(cd "$AM/../../.." && pwd)
RULES=$ROOT/factory/etc/udev/rules.d/81-aik-automount.rules
UNIT=$ROOT/factory/etc/systemd/system/aik-automount@.service
CSRC=$AM/aik-automount.c
HSRC=$AM/aik_automount.h
BIN=$AM/aik-automount

TMPD=$(mktemp -d "${TMPDIR:-/tmp}/am-wiring-XXXXXX") || exit 2
trap 'rm -rf "$TMPD"' EXIT

pass=0
fail=0
skip=0
ok() { pass=$((pass + 1)); echo "PASS: $*"; }
bad() { fail=$((fail + 1)); echo "FAIL: $*"; }
skip() { skip=$((skip + 1)); echo "SKIP: $*"; }
# 出厂件必须是现有源码编出来的（上机返工二版）。`make -C tests automount` 过去只编单测、
# 不编出厂件，本检查里「出厂件：…」那些用例对着一份旧的出厂件也照样全过——查的不是
# 要交付的那一个。现在 tests/Makefile 先 make all 再查；这里再卡一道：旧了就是 FAIL。
# （没编出来照旧 SKIP：下面出厂件的用例本来就都跳过。）
if [ -x "$BIN" ]; then
	stale=
	for f in "$CSRC" "$HSRC" "$AM/../../shared/audit/audit_line.c" "$AM/Makefile"; do
		[ "$BIN" -ot "$f" ] && stale="$stale $f"
	done
	if [ -z "$stale" ]; then
		ok "出厂件不比源码旧（出厂件的用例查的就是现有源码编出来的那一个）"
	else
		bad "出厂件 $BIN 比源码旧：$stale —— 先 make -C user/services/automount all"
	fi
else
	skip "出厂件未构建：出厂件的用例都跳过（先 make -C user/services/automount all）"
fi

# has <文件> <定串> <说明>；lacks 反之。定串按字面匹配，不当正则。
has() {
	if command grep -qF -- "$2" "$1"; then ok "$3"; else bad "$3（$1 缺：$2）"; fi
}
lacks() {
	if command grep -qF -- "$2" "$1"; then bad "$3（$1 不该有：$2）"; else ok "$3"; fi
}
# lacks_line <文件> <行首正则> <说明>：只看指令行本身，不把解释性注释算进去
lacks_line() {
	if command grep -qE -- "$2" "$1"; then bad "$3（$1 不该有：$2）"; else ok "$3"; fi
}

echo "wiring: ROOT=$ROOT"

# ---------------- udev 规则（R3 + 上机返工三版 D5b） ----------------
[ -f "$RULES" ] || { bad "udev 规则文件在位（$RULES）"; }
if [ -f "$RULES" ]; then
	has "$RULES" 'SUBSYSTEM!="block", GOTO="aik_end"' "规则：只管 block 子系统"
	has "$RULES" 'ACTION!="add|change", GOTO="aik_end"' "规则：只管 add|change"
	lacks "$RULES" 'ACTION=="remove"' "规则：没有 remove 分支"
	lacks "$RULES" 'SYSTEMD_WANTS}+=""' "规则：没有「清空 SYSTEMD_WANTS」那一行"
	lacks "$RULES" 'RUN+=' "规则：不在 udev worker 里干活（无 RUN+=）"
	lacks "$RULES" 'add|change|remove' "规则：动作集里没有 remove"
	has "$RULES" 'IMPORT{builtin}="blkid"' "规则：blkid 内置探测"
	has "$RULES" 'KERNEL=="sr[0-9]*"' "规则：光驱面"
	has "$RULES" 'ATTR{removable}=="1"' "规则：整盘要 removable=1"
	has "$RULES" 'ATTRS{removable}=="1"' "规则：分区上溯 removable=1"
	has "$RULES" 'ENV{ID_FS_USAGE}=="filesystem", TAG+="systemd", ENV{SYSTEMD_READY}="1", ENV{SYSTEMD_WANTS}+="aik-automount@%k.service"' \
		"规则：文件系统面置 SYSTEMD_READY=1 并拉起 aik-automount@<dev>（三版 D5b）"
	has "$RULES" 'ENV{ID_FS_USAGE}!="filesystem", GOTO="aik_ready0"' \
		"规则：白名单设备没有文件系统 → 翻 SYSTEMD_READY=0"
	has "$RULES" 'TAG+="systemd", ENV{SYSTEMD_READY}="0"' \
		"规则：介质不在 → 设备单元收进 inactive（249 才会重放 WANTS）"
	has "$RULES" 'LABEL="aik_ready0"' "规则：aik_ready0 分支在位"
	lacks "$RULES" 'TimeoutStartSec 由 RuntimeMaxSec 管' "规则：头注释里那句错的超时说明已改正"
	has "$RULES" 'TimeoutStartSec' "规则：头注释指向单元的 TimeoutStartSec"
	has "$RULES" 'BindsTo=dev-<dev>.device' "规则：头注释写明拔盘清理链"
	# 约束 C：SYSTEMD_READY 只许写给白名单设备——所有「指令行」里的
	# SYSTEMD_READY 必须在 LABEL="aik_fs" 之后（白名单三条 KERNEL 的 GOTO
	# 之后），白名单之外的设备（LVM 成员、加密盘、交换分区、普通盘）进不了
	# 这一段；头注释里的解释性文字不算
	if command grep -q 'LABEL="aik_fs"' "$RULES" &&
	   [ -z "$(awk '/LABEL="aik_fs"/{seen=1} !seen && /^[^#]/ && /SYSTEMD_READY/{print NR}' "$RULES")" ] &&
	   command grep -q '走到这里的只有上面三条白名单' "$RULES"; then
		ok "规则：SYSTEMD_READY 只写在白名单设备段里（其它设备碰不到，约束 C）"
	else
		bad "规则：SYSTEMD_READY 出现在白名单段之外（约束 C）"
	fi
fi

# ---------------- 模板单元（R3 + 上机返工三版 D4/D5b） ----------------
[ -f "$UNIT" ] || { bad "模板单元在位（$UNIT）"; }
if [ -f "$UNIT" ]; then
	has "$UNIT" 'Type=simple' "单元：Type=simple（主进程 watch 常驻）"
	lacks_line "$UNIT" '^Type=oneshot' "单元：不再用 oneshot（249 不重放 WANTS，换盘靠 watch）"
	lacks_line "$UNIT" '^RemainAfterExit=' "单元：不再用 RemainAfterExit"
	has "$UNIT" 'BindsTo=dev-%i.device' "单元：BindsTo=dev-%i.device（设备没了单元就停）"
	has "$UNIT" 'After=dev-%i.device' "单元：After=dev-%i.device"
	has "$UNIT" 'ExecStart=/usr/local/bin/aik-automount watch %i' "单元：ExecStart=watch %i"
	has "$UNIT" 'ExecStop=/usr/local/bin/aik-automount clean %i' "单元：ExecStop=clean %i（设备不在才清理）"
	lacks "$UNIT" 'aik-automount mount %i' "单元：ExecStop 不再跑 mount（弹出后 stop 不重挂，D5b F）"
	lacks_line "$UNIT" '^ExecStopPost=' "单元：不用 ExecStopPost（启动失败后它也会跑）"
	has "$UNIT" 'Restart=on-failure' "单元：主进程崩溃 Restart=on-failure（约束 B）"
	has "$UNIT" 'RestartSec=' "单元：RestartSec 带间隔"
	has "$UNIT" 'TimeoutStartSec=30' "单元：TimeoutStartSec=30"
	has "$UNIT" 'TimeoutStopSec=30' "单元：TimeoutStopSec=30"
	lacks_line "$UNIT" '^RuntimeMaxSec' "单元：没有 RuntimeMaxSec"
	lacks_line "$UNIT" '^Environment=' "单元：不向辅助程序传环境变量"
	has "$UNIT" 'ConditionPathExists=/etc/aikernel/automount.conf' "单元：conf 不在就不启动"
	has "$UNIT" 'NoNewPrivileges=false' "单元：必须真 root（setuid 内部再验）"
	# D4（上机返工三版）：任何会建私有挂载命名空间的选项都不许在——指令行
	# 按行首查，解释性注释里提到这些名字不算
	for opt in ProtectSystem ProtectHome PrivateTmp PrivateMounts \
		   PrivateDevices PrivateUsers ProtectKernelTunables \
		   ProtectKernelModules ProtectKernelLogs ProtectControlGroups \
		   ProtectProc ProtectClock ProtectHostname RootDirectory \
		   RootImage MountAPIVFS ExtensionImages ReadOnlyPaths \
		   InaccessiblePaths ReadWritePaths LogNamespace MountFlags; do
		lacks_line "$UNIT" "^$opt=" "单元：没有 $opt（建私有挂载命名空间，挂载传不到宿主；D4）"
	done
	lacks_line "$UNIT" '^WorkingDirectory' "单元：没有 WorkingDirectory（不许在挂载点下留当前目录；约束 F）"
	has "$UNIT" 'PrivateNetwork=true' "单元：PrivateNetwork=true（实测可见挂载的收紧项）"
	has "$UNIT" 'RestrictAddressFamilies=AF_UNIX' "单元：RestrictAddressFamilies=AF_UNIX"
	has "$UNIT" '内核 uevent' "单元：写明 PrivateNetwork 的前提（watch 只轮询 sysfs 与 udev 数据库；约束 D）"
	has "$UNIT" 'MS_SLAVE' "单元：写明 D4 的实测事实与手册依据"
	# ExecStop 必须排在 [Service] 段里
	if [ "$(command grep -n '^\[Service\]' "$UNIT" | cut -d: -f1)" -lt \
	     "$(command grep -n '^ExecStop=' "$UNIT" | cut -d: -f1)" ]; then
		ok "单元：ExecStop 在 [Service] 段内"
	else
		bad "单元：ExecStop 在 [Service] 段内"
	fi
fi

# ---------------- 辅助程序源码（R9 / R1） ----------------
[ -f "$CSRC" ] || { bad "源码在位（$CSRC）"; }
if [ -f "$CSRC" ]; then
	lacks "$CSRC" 'getenv(' "源码：不读任何环境变量（零 getenv）"
	lacks "$CSRC" 'seteuid(' "源码：没有 seteuid 降权分支（席位影子写已删）"
	lacks "$CSRC" 'am_home_ok' "源码：HOME 校验函数已删"
	lacks "$CSRC" '.aikernel' "源码：不再往用户目录写影子副本"
	lacks "$CSRC" 'open(mpath' "源码：不在挂载点路径上直接 open（R1）"
	lacks "$CSRC" 'am_seat_detect' "源码：旧的「探测不到兜底 uid=0」入口已删（三版 D5）"
	has "$CSRC" 'am_seat_resolve' "源码：席位六条来源经 am_seat_resolve（三版 D5）"
	has "$CSRC" 'reason=no-seat' "源码：没有席位就不挂并记审计 skip（三版 D5）"
	has "$CSRC" 'am_rec_forget' "源码：注销注册记录的单点（三版 D6：注销即发审计）"
	has "$CSRC" 'am_audit_remove' "源码：remove 审计行带谁/设备/挂载点/卸载者（D6 G）"
	has "$CSRC" 'am_eject_mark_write' "源码：「已弹出」标记落 /run 注册表（三版约束 A）"
	has "$CSRC" 'am_watch_run' "源码：watch 看守（等席位、等换盘；三版 D5b）"
	has "$CSRC" 'AM_WATCH_INLINE' "源码：挂载尝试可走子进程或 inline（单测）"
	has "$CSRC" 'AT_SYMLINK_NOFOLLOW' "源码：挂载点身份用 fstatat(…, AT_SYMLINK_NOFOLLOW) 取"
	has "$CSRC" 'AT_REMOVEDIR' "源码：删挂载点用 unlinkat(…, AT_REMOVEDIR)"
	has "$CSRC" 'mpdev=%llu' "源码：挂载点目录身份随注册记录落盘"
	has "$CSRC" 'fsid=%llx' "源码：介质身份随注册记录与弹出标记落盘（三版）"
	# D2：选项串里不许再出现标准挂载选项。只盯 C 字符串字面量的开头
	# （"nosuid,nodev…），注释里提到这几个词不算。
	lacks "$CSRC" '"nosuid,nodev' "源码：标准挂载选项不再写进选项串（D2）"
	# 约束 F：三个动词进门先 chdir("/")——不在挂载点下留当前目录
	if [ "$(command grep -c 'am_chdir_root();' "$CSRC")" -eq 3 ] &&
	   command grep -q 'chdir("/")' "$CSRC"; then
		ok "源码：mount/watch/clean 三个动词进门各 chdir(\"/\") 一次（约束 F）"
	else
		bad "源码：am_chdir_root() 调用应为 3 处（mount/watch/clean）"
	fi
	# 光驱弹出后的舱门解锁与关机残留的开机收口：目录建好先放标记；一切删
	# 目录的路径先摘标记；watch 启动扫一遍 /media；光驱只解锁不吐盘
	has "$CSRC" 'AM_MOUNT_MARKER' "源码：挂载点所有权标记常量在用（建、摘、开机收口认它）"
	if [ "$(command grep -c 'am_mp_rollback(mpath);' "$CSRC")" -eq 8 ]; then
		ok "源码：mount 流程八处收口（七处回滚 + 标记写不进那处）走同一个先摘标记再删目录的入口"
	else
		bad "源码：am_mp_rollback(mpath) 调用应为 8 处（七处回滚 + 标记写不进那处），实得 $(command grep -c 'am_mp_rollback(mpath);' "$CSRC")"
	fi
	# 删挂载点目录的系统调用入口数（数的是行数）：直接 rmdir 恰 3 处——
	# 回滚入口 am_mp_rollback 内部 2 处（主路径 + 路径组不出来时的纯删兜
	# 底）+ 开机收口 mp_sweep_entry 1 处；带 AT_REMOVEDIR 的 unlinkat 恰
	# 1 处（父目录 fd 面 am_mp_remove，eject/拔盘/陈旧收口共用）。这几处
	# 都有「摘标记、删失败补回」的保护；出现第 4 处 rmdir 或第 2 处
	# AT_REMOVEDIR 删目录 = 有人加了绕开统一入口的新删目录路径，必须进
	# 同款保护或在此登记理由，否则静默放过。
	if [ "$(command grep -c 'am_sys->rmdir(' "$CSRC")" -eq 3 ] &&
	   [ "$(command grep -c 'am_sys->unlinkat(' "$CSRC")" -eq 1 ]; then
		ok "源码：删目录的系统调用入口恰 3+1 处（rmdir 全在回滚/收口两个受保护入口；AT_REMOVEDIR 的 unlinkat 恰父目录 fd 面 1 处）"
	else
		bad "源码：删目录入口数变了（rmdir 实得 $(command grep -c 'am_sys->rmdir(' "$CSRC")、AT_REMOVEDIR 的 unlinkat 实得 $(command grep -c 'am_sys->unlinkat(' "$CSRC")）——新删目录路径必须进「先摘标记、删失败补回」的保护并在本钉登记"
	fi
	has "$CSRC" 'am_media_sweep_boot' "源码：watch 启动扫一遍 /media（开机收口，每个看守进程一次）"
	has "$CSRC" 'CDROM_LOCKDOOR' "源码：光驱弹出成功后发「允许取出介质」（LOCKDOOR 置 0）"
	lacks "$CSRC" 'CDROMEJECT' "源码：不吐盘（只解锁，不发吐盘命令）"
	lacks "$CSRC" 'unlock-failed' "源码：解锁失败不进审计字段（只写 stderr 人话）"
fi
if [ -f "$HSRC" ]; then
	has "$HSRC" 'int (*open_dir)' "注入面：open_dir"
	has "$HSRC" 'int (*fstatat)' "注入面：fstatat"
	has "$HSRC" 'int (*unlinkat)' "注入面：unlinkat"
	has "$HSRC" 'int (*close)' "注入面：close"
	has "$HSRC" 'int (*create_file)' "注入面：create_file（所有权标记）"
	has "$HSRC" 'int (*dev_unlock)' "注入面：dev_unlock（允许取出介质）"
	has "$HSRC" 'int (*list_dir)' "注入面：list_dir（开机收口列目录）"
	lacks "$HSRC" '写影子副本前降权回真实 uid' "头文件：删掉与代码不符的「降权写」描述"
fi

# ---------------- systemd-analyze verify ----------------
# 出厂路径 /usr/local/bin/aik-automount 在构建机上不存在；把 Exec 路径改指
# 刚编出的出厂件再核，才是对单元文件本身的完整核对（改的只有路径）。
if ! command -v systemd-analyze >/dev/null 2>&1; then
	skip "systemd-analyze verify（本机没有 systemd-analyze）"
elif [ ! -x "$BIN" ]; then
	skip "systemd-analyze verify（出厂件未构建：先 make -C user/services/automount all）"
elif [ -f "$UNIT" ]; then
	cp "$UNIT" "$TMPD/aik-automount@.service"
	sed -i "s|/usr/local/bin/aik-automount|$BIN|g" "$TMPD/aik-automount@.service"
	systemd-analyze verify "$TMPD/aik-automount@.service" > "$TMPD/verify.out" 2>&1
	rc=$?
	# 主机自己的噪声（非 root 打不开 /run/systemd 下别的单元、别的单元的
	# 未知键）与被核单元无关：只认点名 aik-automount 的行
	if command grep -i 'aik-automount' "$TMPD/verify.out" >/dev/null 2>&1; then
		bad "systemd-analyze verify 对 aik-automount@.service 有话说："
		command grep -i 'aik-automount' "$TMPD/verify.out" | sed 's/^/    /'
	elif [ "$rc" -ne 0 ]; then
		bad "systemd-analyze verify 退出码 $rc（未点名本单元，原样贴出前 6 行）"
		head -n 6 "$TMPD/verify.out" | sed 's/^/    /'
	else
		ok "systemd-analyze verify：aik-automount@.service 零告警"
	fi
fi

# ---------------- 结果码（语言口径） ----------------
# 子命令函数是给调用方回码的唯一出口：每一条 return 都必须经 am_result()，
# 否则那条路径回的是上一次调用的码（或入口复位的 E_INTERNAL）。
for fn in am_cmd_mount am_cmd_eject am_cmd_check_conf am_cmd_clean am_cmd_seat; do
	read -r n_ret n_bad <<EOF
$(awk -v fn="$fn" -v re_ret='^[ \t]*return[ \t]' \
		-v re_ok='^[ \t]*return[ \t]+am_result\(' '
	index($0, "int " fn "(") == 1 { infn = 1 }
	infn && /^}/ { infn = 0 }
	infn && $0 ~ re_ret {
		n++
		if ($0 !~ re_ok)
			bad++
	}
	END { printf "%d %d\n", n + 0, bad + 0 }' "$CSRC")
EOF
	case "$fn" in
	am_cmd_mount | am_cmd_eject) min=10 ;;
	am_cmd_clean) min=5 ;;
	am_cmd_seat) min=1 ;;
	*) min=3 ;;
	esac
	if [ "$n_ret" -ge "$min" ] && [ "$n_bad" -eq 0 ]; then
		ok "源码：$fn 的 $n_ret 条 return 全部经 am_result()（没有漏记结果码的路径）"
	else
		bad "源码：$fn 有 $n_bad/$n_ret 条 return 不经 am_result()"
	fi
done
# am_cmd_watch 的三条 return：两条 E_USAGE 经 am_result()，最后一条经
# am_watch_run()（它的每条 return 都经 am_result）；分别核形态
if [ "$(awk '/^int am_cmd_watch\(/{infn = 1} infn && /^}/{infn = 0} infn && /^[ \t]*return[ \t]/{n++; if ($0 !~ /return[ \t]+(am_result|am_watch_run)\(/) bad++} END{printf "%d %d\n", n + 0, bad + 0}' "$CSRC")" = "3 0" ] &&
   [ "$(awk '/^int am_watch_run\(/{infn = 1} infn && /^}/{infn = 0} infn && /^[ \t]*return[ \t]/{n++; if ($0 !~ /return[ \t]+am_result\(/) bad++} END{printf "%d\n", bad + 0}' "$CSRC")" = "0" ]; then
	ok "源码：am_cmd_watch 唯一出口是 am_watch_run，后者全部经 am_result()"
else
	bad "源码：am_cmd_watch / am_watch_run 的结果码出口不对"
fi
if command grep -q 'am_result_reset();' "$CSRC" &&
   [ "$(command grep -c 'am_result_reset();' "$CSRC")" -eq 6 ]; then
	ok "源码：六个子命令入口各复位一次结果码"
else
	bad "源码：子命令入口的结果码复位应为 6 处（mount/eject/check-conf/watch/clean/seat）"
fi

# 出厂件实测：对调用方的输出面。只在「非 root + 出厂件不带 setuid 位」时跑
# ——root 身份（或带 setuid 位）下 eject 会去开真实的注册表锁。
if [ ! -x "$BIN" ]; then
	skip "出厂件结果码实测（出厂件未构建：先 make -C user/services/automount all）"
elif [ "$(id -u)" -eq 0 ] || [ -u "$BIN" ]; then
	skip "出厂件结果码实测（root 身份或出厂件带 setuid 位，不在接线检查里跑）"
else
	# bin_case <说明> <期望退出码> <期望 stdout> <argv...>
	bin_case() {
		bc_desc="$1" bc_rc="$2" bc_out="$3"
		shift 3
		"$BIN" "$@" >"$TMPD/o.txt" 2>"$TMPD/e.txt"
		bc_got_rc=$?
		bc_got_out=$(cat "$TMPD/o.txt")
		bc_lines=$(wc -l <"$TMPD/o.txt")
		bc_bad=$(tr -d '\n' <"$TMPD/o.txt" | LC_ALL=C command grep -c '[^ -~]')
		bc_err_code=$(command grep -cxE 'OK|E_[A-Z0-9_]+' "$TMPD/e.txt")
		if [ "$bc_got_rc" -eq "$bc_rc" ] && [ "$bc_got_out" = "$bc_out" ] &&
		   [ "$bc_lines" -eq 1 ] && [ "$bc_bad" -eq 0 ] &&
		   [ "$bc_err_code" -eq 0 ]; then
			ok "出厂件：$bc_desc → stdout 恰一行 $bc_out，退 $bc_rc"
		else
			bad "出厂件：$bc_desc → 期望 [$bc_out]/$bc_rc，实得 [$bc_got_out]/$bc_got_rc（行数 $bc_lines，非 ASCII $bc_bad，stderr 整行码 $bc_err_code）"
		fi
	}
	bin_case "eject <名>（未装 setuid）" 1 E_NOT_SETUID eject UDisk
	bin_case "eject <非净化名>" 2 E_USAGE eject ../escape
	bin_case "mount <dev>（非 root）" 2 E_USAGE mount sda1
	bin_case "watch <dev>（非 root）" 2 E_USAGE watch sda1
	bin_case "clean <dev>（非 root）" 2 E_USAGE clean sda1
	bin_case "watch <非设备名>" 2 E_USAGE watch ../escape
	bin_case "--seat（看席位；只读，stdout 恒一行 OK）" 0 OK --seat
	bin_case "无参数" 2 E_USAGE
	bin_case "未知子命令" 2 E_USAGE frobnicate x
	# 出厂件 × 树里真正的出厂配置（上机返工二版 D1）：--check-conf 走的就是
	# mount 用的那条解析路径。第一版的解析器不认行尾注释，出厂配置原样
	# E_CONF——单测与 --selftest 都不加载这份文件，缺陷就这样出了厂。
	bin_case "--check-conf（树里的出厂配置）" 0 OK --check-conf "$ROOT/factory/etc/aikernel/automount.conf"
	bin_case "--check-conf（不存在的路径）" 1 E_CONF --check-conf "$TMPD/absent.conf"
	printf 'enabled = 1\nnoexec = 2 # c\n' >"$TMPD/bad.conf"
	bin_case "--check-conf（坏值）" 1 E_CONF --check-conf "$TMPD/bad.conf"
	if command grep -q '第 2 行坏值：noexec = "2"' "$TMPD/e.txt"; then
		ok "出厂件：--check-conf 坏值点名（行号、键、值）"
	else
		bad "出厂件：--check-conf 坏值应点名「第 2 行坏值：noexec = \"2\"」（stderr：$(head -n 3 "$TMPD/e.txt" | tr '\n' '|')）"
	fi
	bin_case "--check-conf（多余参数）" 2 E_USAGE --check-conf a b
	if [ -s "$TMPD/e.txt" ]; then
		ok "出厂件：用法说明（人话）在 stderr 上，stdout 只有码"
	else
		bad "出厂件：用法说明应写在 stderr"
	fi
	"$BIN" --selftest >"$TMPD/o.txt" 2>"$TMPD/e.txt"
	if [ $? -eq 0 ] && tail -n 1 "$TMPD/o.txt" | command grep -q '^selftest: ALL PASS$' &&
	   [ "$(tr -d '\n' <"$TMPD/o.txt" | LC_ALL=C command grep -c '[^ -~]')" -eq 0 ]; then
		ok "出厂件：--selftest 全 PASS，输出纯 ASCII（$(command grep -c ' PASS$' "$TMPD/o.txt") 项）"
	else
		bad "出厂件：--selftest 未全过或输出含非 ASCII"
	fi
fi

# 与桌面侧交叉核对：辅助程序回的每个 eject 码，桌面 file_eject_result_text
# 都要有句子；桌面映射的每个码，辅助程序也必须真的会回。
DESKSRC=$ROOT/user/desktop/native/file_browser.c
if [ -f "$DESKSRC" ] && command grep -q '^const char \*file_eject_result_text(' "$DESKSRC"; then
	sed -n '/^#define AM_RESULT_CODES_EJECT(X)/,/[^\\]$/p' "$HSRC" |
		command grep -o 'X([A-Z0-9_]*,' | sed 's/^X(//; s/,$//' | sort >"$TMPD/codes-helper.txt"
	awk '/^const char \*file_eject_result_text\(/{f = 1} f && /^}/{f = 0} f' "$DESKSRC" |
		command grep -o 'strcmp(code, "[A-Z0-9_]*")' | sed 's/.*"\([A-Z0-9_]*\)")/\1/' |
		sort >"$TMPD/codes-desktop.txt"
	if [ -s "$TMPD/codes-helper.txt" ] && diff "$TMPD/codes-helper.txt" "$TMPD/codes-desktop.txt" >/dev/null; then
		ok "eject 结果码与桌面侧 file_eject_result_text 一一对应（$(wc -l <"$TMPD/codes-helper.txt") 个码）"
	else
		bad "eject 结果码与桌面侧映射不一致（< 辅助程序 > 桌面）："
		diff "$TMPD/codes-helper.txt" "$TMPD/codes-desktop.txt" | sed 's/^/    /'
	fi
else
	skip "eject 结果码与桌面侧映射的交叉核对（本基线的桌面没有 file_eject_result_text）"
fi

echo "wiring: pass=$pass fail=$fail skip=$skip"
if [ "$fail" -ne 0 ]; then
	echo "wiring: FAIL"
	exit 1
fi
echo "wiring: all passed"
exit 0
