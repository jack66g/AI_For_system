#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
#
# CON-02(d) 非特权 user namespace 沙箱回归（非 root 跑；root 只 SKIP）。
# 覆盖：id/uid_map/gid_map、外层身份不变、工作区写回属主、宿主敏感面
# 不可见、--net none 只有 lo、默认网络 hostname=区名、非 root 拒绝
# disk/join/overlay/缺 --userns、超时/父死无残留、destroy 幂等、双区并发。
#
# 用法：make -C tests/ai-runtime/sandbox/tests && ./userns.sh
# 环境：SB_BIN 被测二进制（默认 ./aik-sandbox）
set -u

CDIR=$(cd "$(dirname "$0")" && pwd)
SB="${SB_BIN:-$CDIR/aik-sandbox}"
PASS=0
FAIL=0
SKIP=0

ok()  { PASS=$((PASS + 1)); echo "PASS: $*"; }
bad() { FAIL=$((FAIL + 1)); echo "FAIL: $*"; }
ck()  { local rc=$1; shift; if [ "$rc" = 0 ]; then ok "$*"; else bad "$*"; fi; }
say() { echo; echo "== $* =="; }

[ -x "$SB" ] || { echo "FAIL: 缺少可执行文件 $SB（先 make）"; exit 1; }
if [ "$(id -u)" = 0 ]; then
	echo "SKIP: 非 root userns 用例要求普通用户（当前 root）"
	echo "RESULT: PASS=0 FAIL=0 SKIP=1"
	exit 0
fi

OUTER_UID=$(id -u)
OUTER_GID=$(id -g)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/con02-userns.XXXXXX") || exit 1
BASE="$TMP/base"
WORK="$TMP/work"
WORK2="$TMP/work2"
HOME_T="$TMP/home"
XDG="$TMP/xdg"
mkdir -m 700 "$WORK" "$WORK2" "$HOME_T" "$XDG"
export AIKERNEL_SANDBOX_BASE="$BASE"
unset AIKERNEL_SANDBOX_ARTIFACTS

ZONES="u1 u2 u3 u4 u5 u6 u7 u8 c1 c2"
cleanup() {
	for z in $ZONES; do
		"$SB" destroy "$z" >/dev/null 2>&1
	done
	rm -rf "$TMP"
}
trap cleanup EXIT

# 通用：跑命令并断言非零退出 + 输出含指定片段
expect_fail() {
	local name=$1 pat=$2
	shift 2
	local out rc

	out=$("$@" 2>&1)
	rc=$?
	if [ "$rc" != 0 ] && printf '%s' "$out" | grep -q -- "$pat"; then
		ok "$name"
	else
		bad "$name（rc=$rc，期望非零且含 '$pat'）：$out"
	fi
}

# 从 run 输出里抽 [BEGIN,END) 区间；无标记返回空
between() {
	printf '%s\n' "$1" | sed -n "/$2/,/$3/p" | sed '1d;$d'
}

say "probe：--occ-probe 标识 --userns/--rw-path/--status-fd"
out=$("$SB" --occ-probe 2>&1); rc=$?
ck "$rc" "probe-rc=0"
case "$out" in *--userns*) ok "probe-userns";; *) bad "probe-userns：$out";; esac
case "$out" in *--rw-path*) ok "probe-rw-path";; *) bad "probe-rw-path";; esac
case "$out" in *--status-fd*) ok "probe-status-fd";; *) bad "probe-status-fd";; esac

say "基本身份：内层 uid 0、单行映射、外层不变"
out=$("$SB" create u1 2>&1); rc=$?
ck "$rc" "create-u1 rc=0"
out=$("$SB" run u1 --userns --no-cgroup -- /bin/sh -c \
	'echo "==U=="$(id -u); cat /proc/self/uid_map; echo "==G=="; cat /proc/self/gid_map; grep CapEff /proc/self/status; echo "==H=="$(hostname)' \
	2>&1); rc=$?
ck "$rc" "run-u1 rc=0"
[ "$(printf '%s\n' "$out" | sed -n 's/^==U==//p')" = 0 ] \
	&& ok "inner-uid=0" || bad "inner-uid 不是 0：$out"
u_line=$(printf '%s\n' "$out" | awk '/^[[:space:]]*0[[:space:]]+[0-9]+[[:space:]]+1[[:space:]]*$/ {print $1" "$2" "$3}' | head -1)
[ "$u_line" = "0 $OUTER_UID 1" ] && ok "uid_map=0 $OUTER_UID 1" \
	|| bad "uid_map 异常：'$u_line'（期望 '0 $OUTER_UID 1'）"
u_n=$(printf '%s\n' "$out" | sed -n '/==U==/,/==G==/p' | grep -cE '^[[:space:]]*0[[:space:]]+[0-9]+[[:space:]]+1[[:space:]]*$')
g_n=$(printf '%s\n' "$out" | sed -n '/==G==/,/==H==/p' | grep -cE '^[[:space:]]*0[[:space:]]+[0-9]+[[:space:]]+1[[:space:]]*$')
[ "$u_n" = 1 ] && [ "$g_n" = 1 ] && ok "uid_map/gid_map 各只有一行" \
	|| bad "映射行数异常：uid=$u_n gid=$g_n"
[ "$(printf '%s\n' "$out" | sed -n 's/^==H==//p')" = u1 ] \
	&& ok "hostname=区名 u1" || bad "hostname 不是 u1"
[ "$(id -u)" = "$OUTER_UID" ] && ok "外层 id -u 不变" \
	|| bad "外层 id 变了：$(id -u)"
g_line=$(printf '%s\n' "$out" | awk '/^[[:space:]]*0[[:space:]]+[0-9]+[[:space:]]+1[[:space:]]*$/ {print $1" "$2" "$3}' | tail -1)
[ "$g_line" = "0 $OUTER_GID 1" ] && ok "gid_map=0 $OUTER_GID 1" \
	|| bad "gid_map 异常：'$g_line'"
n=$(printf '%s\n' "$out" | grep -c "cgroup 自动关闭")
[ "$n" = 1 ] && ok "cgroup 自动关闭只提示一次" \
	|| bad "cgroup 提示次数=$n"
case "$out" in *资源限额降级*) ok "资源限额降级已声明";; *) bad "未声明资源限额降级";; esac
case "$out" in *2000*) ok "CapEff 只留 CAP_NET_RAW(0x2000)";; *) bad "CapEff 不是 0x2000：$out";; esac

say "工作区：可写 + 宿主回读属主=外层 uid"
out=$("$SB" run u1 --userns --no-cgroup --rw-path "$WORK" -- /bin/sh -c \
	"cd '$WORK' && pwd && echo con02data > f && stat -c %u f && cat f" 2>&1); rc=$?
ck "$rc" "workdir-run rc=0"
case "$out" in *"$WORK"*) ok "沙盒内 pwd=绑定工作区";; *) bad "pwd 不是 $WORK：$out";; esac
[ -f "$WORK/f" ] && ok "宿主工作区文件存在" || bad "宿主工作区无 f"
[ "$(cat "$WORK/f" 2>/dev/null)" = con02data ] && ok "文件内容回读一致" || bad "文件内容不一致"
[ "$(stat -c %u "$WORK/f" 2>/dev/null)" = "$OUTER_UID" ] \
	&& ok "宿主文件属主=外层 uid" || bad "宿主文件属主不是 $OUTER_UID"

say "隔离面：/etc/shadow、/home、宿主 /root 不可见"
out=$("$SB" run u1 --userns --no-cgroup -- /bin/sh -c \
	'echo HB; ls -A /home; echo HE; echo RB; ls -A /root; echo RE; echo IN=$(stat -c %d:%i /root); test -e /etc/shadow && echo SHADOW_YES || echo SHADOW_NO; test -e /home/$(id -un) && echo OTHER_YES || echo OTHER_NO; echo P=$(ls /proc | grep -c "^[0-9]")' \
	2>&1); rc=$?
ck "$rc" "isolation-run rc=0"
[ -z "$(between "$out" HB HE)" ] && ok "/home 为空" || bad "/home 非空：$(between "$out" HB HE)"
[ "$(between "$out" RB RE)" = .aikernel ] && ok "/root 只有沙盒 .aikernel" \
	|| bad "/root 内容异常：$(between "$out" RB RE)"
case "$out" in *SHADOW_NO*) ok "/etc/shadow 不可见";; *) bad "/etc/shadow 可见";; esac
case "$out" in *OTHER_NO*) ok "其他家目录不可见";; *) bad "其他家目录可见";; esac
host_ino=$(stat -c %d:%i /root)
in_ino=$(printf '%s\n' "$out" | sed -n 's/^IN=//p')
[ -n "$in_ino" ] && [ "$in_ino" != "$host_ino" ] \
	&& ok "沙盒 /root inode 与宿主不同" || bad "沙盒 /root 与宿主同 inode（$in_ino/$host_ino）"
p=$(printf '%s\n' "$out" | sed -n 's/^P=//p')
[ -n "$p" ] && [ "$p" -le 5 ] && ok "procfs 只列本 PID ns（$p 个进程）" \
	|| bad "procfs 进程数异常：$p"

say "--net none：只有 lo；新 sysfs 视图也只有 lo"
out=$("$SB" run u1 --userns --no-cgroup --net none -- /bin/sh -c \
	'echo NB; cat /proc/net/dev; echo NE; echo SB; ls /sys/class/net; echo SE' 2>&1); rc=$?
ck "$rc" "netnone-run rc=0"
ifs=$(between "$out" NB NE | awk -F: 'NF>1 {gsub(/ /,"",$1); print $1}')
[ "$ifs" = lo ] && ok "/proc/net/dev 只有 lo" || bad "/proc/net/dev 接口：$ifs"
sifs=$(between "$out" SB SE | tr '\n' ' ' | sed 's/ *$//')
[ "$sifs" = lo ] && ok "/sys/class/net 只有 lo" || bad "/sys/class/net：$sifs"

say "非 root 能力面：诚实拒绝"
expect_fail "reject-backing-disk" "backing=disk" \
	"$SB" run u1 --userns --backing=disk:"$TMP/x.img" -- true
expect_fail "reject-net-join" "join" \
	"$SB" run u1 --userns --net join:nope -- true
expect_fail "reject-usr-overlay" "usr-overlay" \
	"$SB" run u1 --userns --usr-overlay -- true
expect_fail "reject-missing-userns" "需要 root 或 --userns" \
	"$SB" run u1 -- true
expect_fail "reject-create-userns" "--userns 仅 run" \
	"$SB" create u2 --userns
expect_fail "reject-create-backing" "backing=disk" \
	"$SB" create u2 --backing=disk:"$TMP/x.img"
out=$(AIKERNEL_SANDBOX_BASE=/tmp "$SB" create u3 2>&1); rc=$?
[ "$rc" != 0 ] && printf '%s' "$out" | grep -q "属主" \
	&& ok "reject-public-base（/tmp）" || bad "public base 未拒：rc=$rc $out"
out=$(AIKERNEL_SANDBOX_ARTIFACTS=/tmp "$SB" create u4 2>&1); rc=$?
[ "$rc" != 0 ] && printf '%s' "$out" | grep -q "AIKERNEL_SANDBOX_ARTIFACTS" \
	&& ok "reject-public-artifacts（/tmp）" || bad "artifacts 未拒：rc=$rc $out"

say "私有基目录：XDG 优先 / HOME 回退 / 过宽权限收紧"
mkdir -m 755 "$TMP/wide"
out=$(AIKERNEL_SANDBOX_BASE="$TMP/wide" "$SB" create u5 2>&1); rc=$?
ck "$rc" "wide-base create rc=0（收紧后可用）"
[ "$(stat -c %a "$TMP/wide")" = 700 ] && ok "0755 基目录收紧到 0700" \
	|| bad "基目录权限=$(stat -c %a "$TMP/wide")"
AIKERNEL_SANDBOX_BASE="$TMP/wide" "$SB" destroy u5 >/dev/null 2>&1

unset AIKERNEL_SANDBOX_BASE
out=$(HOME="$HOME_T" XDG_RUNTIME_DIR= "$SB" create u6 2>&1); rc=$?
ck "$rc" "HOME-fallback create rc=0"
[ -d "$HOME_T/.cache/aik-sandbox/u6" ] && ok "HOME 回退 ~/.cache/aik-sandbox" \
	|| bad "HOME 回退路径缺失：$out"
[ "$(stat -c %a "$HOME_T/.cache/aik-sandbox")" = 700 ] && ok "HOME 回退基目录 0700" \
	|| bad "HOME 回退基目录权限异常"
HOME="$HOME_T" XDG_RUNTIME_DIR= "$SB" destroy u6 >/dev/null 2>&1

out=$(HOME="$HOME_T" XDG_RUNTIME_DIR="$XDG" "$SB" create u6 2>&1); rc=$?
ck "$rc" "XDG create rc=0"
[ -d "$XDG/aik-sandbox/u6" ] && ok "XDG 优先 $XDG/aik-sandbox" \
	|| bad "XDG 路径缺失：$out"
HOME="$HOME_T" XDG_RUNTIME_DIR="$XDG" "$SB" destroy u6 >/dev/null 2>&1
export AIKERNEL_SANDBOX_BASE="$BASE"

say "超时/父死：无残留进程/挂载；destroy 幂等"
cp "$(command -v sleep)" "$WORK/con02-hang-$$" || cp /bin/sleep "$WORK/con02-hang-$$"
"$SB" create u7 >/dev/null 2>&1
"$SB" run u7 --userns --no-cgroup --rw-path "$WORK" -- /bin/sh -c \
	"exec '$WORK/con02-hang-$$' 300" >"$TMP/hang.out" 2>&1 &
WP=$!
sleep 1
if pgrep -f "$WORK/con02-hang-$$" >/dev/null 2>&1; then
	ok "hang 进程已起"
else
	bad "hang 进程未起"
fi
kill -9 "$WP" 2>/dev/null
wait "$WP" 2>/dev/null
sleep 1
if pgrep -f "$WORK/con02-hang-$$" >/dev/null 2>&1; then
	bad "父死/超时后仍有残留进程"
else
	ok "父死/超时后无残留进程"
fi
out=$("$SB" destroy u7 2>&1); rc=$?
ck "$rc" "destroy u7 rc=0"
out=$("$SB" destroy u7 2>&1); rc=$?
ck "$rc" "destroy u7 幂等（第二次 rc=0）"
[ ! -e "$BASE/u7" ] && ok "destroy 后目录清净" || bad "destroy 后目录残留"
if grep -qF "$BASE/" /proc/self/mountinfo; then
	bad "宿主仍见沙盒挂载残留"
else
	ok "宿主无沙盒挂载残留"
fi

say "双区并发：同一用户互不串"
"$SB" create c1 >/dev/null 2>&1
"$SB" create c2 >/dev/null 2>&1
( "$SB" run c1 --userns --no-cgroup --rw-path "$WORK" -- /bin/sh -c \
	"cd '$WORK' && echo one > out && id -u && cat /proc/self/uid_map" \
	>"$TMP/c1.out" 2>&1; echo $? >"$TMP/c1.rc" ) &
( "$SB" run c2 --userns --no-cgroup --rw-path "$WORK2" -- /bin/sh -c \
	"cd '$WORK2' && echo two > out && id -u && cat /proc/self/uid_map" \
	>"$TMP/c2.out" 2>&1; echo $? >"$TMP/c2.rc" ) &
wait
[ "$(cat "$TMP/c1.rc")" = 0 ] && [ "$(cat "$TMP/c2.rc")" = 0 ] \
	&& ok "双区并发均 rc=0" || bad "双区并发 rc：$(cat "$TMP/c1.rc")/$(cat "$TMP/c2.rc")"
[ "$(cat "$WORK/out" 2>/dev/null)" = one ] && [ "$(cat "$WORK2/out" 2>/dev/null)" = two ] \
	&& ok "双区工作区互不串" || bad "双区工作区内容串了"
for f in "$TMP/c1.out" "$TMP/c2.out"; do
	[ "$(grep -cE '^[[:space:]]*0[[:space:]]+[0-9]+[[:space:]]+1[[:space:]]*$' "$f")" = 1 ] \
		&& ok "$(basename "$f") 映射独立且单行" || bad "$(basename "$f") 映射异常"
done
"$SB" destroy c1 >/dev/null 2>&1
"$SB" destroy c2 >/dev/null 2>&1

echo
echo "RESULT: PASS=$PASS FAIL=$FAIL SKIP=$SKIP"
[ "$FAIL" = 0 ]
