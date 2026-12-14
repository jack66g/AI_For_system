#!/bin/sh
# test_store_ensure_dir.sh - CON-02(h) 合并审阅回归：ensure_dir 权限比对
#
# 背景（2026-12-06 合并审阅咬出）：aik-console 与 aik-user-store-init 的
# ensure_dir 曾把 `stat -c %a`（不带前导零：0750 → 750）与入参 "0750" 按
# 字符串比——已存在且形状正确的目录全被误报「形状不符」：登录 GC 与子
# 目录补建从此不跑，日志每次登录一行假警报。两处的 root 专属用例当时
# 全被 SKIP，所以没拦住。
#
# 本测试不需要 root：用当前 uid/gid 当「期望属主」，把两份脚本里的
# ensure_dir 原文抽出来跑（不复制实现——改了脚本这里跟着变）。
# 断言：
#   A 新建：rc=0、权限恰为入参、属主=入参
#   B 幂等（回归点）：同一调用再来一次 rc=0，且日志零新增行
#   C 三种入参（0711/0750/0700）对已存在的正确目录都 rc=0
#   D 形状不符：权限不对/属主期望不对 → rc=1 + 日志「形状不符」
#   E 符号链接 → rc=1 + 日志「符号链接」，目标目录零变化
#   F 缺父目录 → rc=1（不递归建、不报假形状）
#   G 登录热路径（v16）：形状全对、无待判文件时只起 1 个外部进程（回归点）；
#     缺/坏/符号链接走逐条兜底；过期清理口径不变（见文末 G 段）
# 用法：sh tests/services/aikctl/tests/test_store_ensure_dir.sh；退出码 0=全过。
set -u
LINENO=${LINENO:-0}			# dash 无 LINENO（bash 下照常显示行号）

REPO=$(cd "$(dirname "$0")/../../../.." && pwd)
CONSOLE=$REPO/user/console/session/aik-console
INIT=$REPO/factory/usr/local/sbin/aik-user-store-init
n_ok=0; n_fail=0
uid=$(id -u); gid=$(id -g)
TMP=$(mktemp -d /tmp/con01-ensure-XXXXXX) || { echo "FAIL mktemp"; exit 1; }
LOG=$TMP/ensure.log
: > "$LOG"
GATE_LOGF=$LOG
msg() { echo "$*" >> "$GATE_LOGF"; }

ok() { n_ok=$((n_ok+1)); }
bad() { n_fail=$((n_fail+1)); echo "FAIL $1 (line $2)"; }
ck() { if eval "$3"; then ok; else bad "$1" "$2"; fi; }

cleanup() { rm -rf "$TMP"; }
trap cleanup EXIT INT TERM

# 抽出 ensure_dir 原文（从函数头到第一个顶格 }）
extract() {
	awk '/^ensure_dir\(\) \{/{f=1} f{print} f&&/^\}/{exit}' "$1"
}

for src in "$CONSOLE" "$INIT"; do
	name=$(basename "$src")
	fn=$(extract "$src") || fn=
	case "$fn" in
		*ensure_dir*'$1'*'return 0'*) ;;
		*) bad "$name-extract" "$LINENO"; continue ;;
	esac
	eval "$fn"
	logn0=$(wc -l < "$LOG")

	# A 新建 + B 幂等
	mkdir "$TMP/a-$name"
	ensure_dir "$TMP/a-$name/d0750" 0750 "$uid" "$gid"; rc=$?
	ck "$name A1 新建 rc=0" "$LINENO" "[ $rc = 0 ]"
	ck "$name A2 新建权限 750" "$LINENO" \
		"[ \"\$(stat -c %a "$TMP/a-$name/d0750" 2>/dev/null)\" = 750 ]"
	ck "$name A3 新建属主" "$LINENO" \
		"[ \"\$(stat -c %u:%g "$TMP/a-$name/d0750" 2>/dev/null)\" = "$uid:$gid" ]"
	n1=$(wc -l < "$LOG")
	ensure_dir "$TMP/a-$name/d0750" 0750 "$uid" "$gid"; rc=$?
	ck "$name B1 幂等再来一次 rc=0（回归点）" "$LINENO" "[ $rc = 0 ]"
	ck "$name B2 幂等调用日志零新增（回归点）" "$LINENO" \
		"[ \"\$(wc -l < "$LOG")\" = "$n1" ] && [ "$n1" = "$logn0" ]"

	# C 三种入参对已存在正确目录
	for m in 0711 0700; do
		mkdir -m "$m" "$TMP/a-$name/d$m"
		ensure_dir "$TMP/a-$name/d$m" "$m" "$uid" "$gid"; rc=$?
		ck "$name C 入参 $m 对已存在目录 rc=0" "$LINENO" "[ $rc = 0 ]"
	done
	ck "$name C 上述调用日志仍零新增" "$LINENO" "[ \"\$(wc -l < "$LOG")\" = "$logn0" ]"

	# D 形状不符：权限不对 / 属主期望不对
	mkdir -m 0700 "$TMP/a-$name/wrongmode"
	ensure_dir "$TMP/a-$name/wrongmode" 0750 "$uid" "$gid"; rc=$?
	n2=$(wc -l < "$LOG")
	ck "$name D1 权限不符 rc=1" "$LINENO" "[ $rc = 1 ]"
	ck "$name D2 权限不符记一行形状不符" "$LINENO" \
		"[ $((n2-logn0)) = 1 ] && grep -q '形状不符' "$LOG""
	ensure_dir "$TMP/a-$name/d0750" 0750 "$((uid+1))" "$gid" >/dev/null 2>&1; rc=$?
	ck "$name D3 属主期望不符 rc=1" "$LINENO" "[ $rc = 1 ]"

	# E 符号链接：拒，目标零变化
	mkdir -m 0700 "$TMP/a-$name/target"
	echo keep > "$TMP/a-$name/target/canary"
	sum0=$(cat "$TMP/a-$name/target/canary")
	ln -s "$TMP/a-$name/target" "$TMP/a-$name/link"
	n3=$(wc -l < "$LOG")
	ensure_dir "$TMP/a-$name/link" 0700 "$uid" "$gid"; rc=$?
	ck "$name E1 符号链接 rc=1" "$LINENO" "[ $rc = 1 ]"
	ck "$name E2 符号链接记日志" "$LINENO" \
		"[ $(( $(wc -l < "$LOG") - n3 )) = 1 ] && tail -n 1 "$LOG" | grep -q '符号链接'"
	ck "$name E3 目标目录零变化" "$LINENO" \
		"[ \"\$(cat "$TMP/a-$name/target/canary")\" = "$sum0" ] && [ \"\$(stat -c %a "$TMP/a-$name/target")\" = 700 ]"

	# F 缺父目录：rc=1、不报假形状
	n4=$(wc -l < "$LOG")
	ensure_dir "$TMP/a-$name/nope/child" 0700 "$uid" "$gid" >/dev/null 2>&1; rc=$?
	ck "$name F1 缺父目录 rc=1" "$LINENO" "[ $rc = 1 ]"
	ck "$name F2 缺父目录不落形状日志" "$LINENO" "[ \"\$(wc -l < "$LOG")\" = "$n4" ]"
	[ -e "$TMP/a-$name/nope" ] && bad "$name F3 不得递归建父目录" "$LINENO" || ok
done

# ---------------------------------------------------------------------------
# G 登录热路径（v16，基线复测咬出）：每次非 root 登录都核对 8 个条目。v15
# 逐条 ensure_dir 加内联清理要起约 30 个进程，在纯软件模拟的验收客机上
# 约 1.5 秒。把 store_shape_ok / store_confirm_gc / store_prebuild 原文抽出
# 跑：两个存储根换成临时目录；root 专属的期望值（.d 两层 root:root、租约
# 目录 root 属主）换成当前 uid/gid（非 root 建不出 root 属主；root 跑时
# 替换前后相同）。外部进程经 PATH 垫片计数。
#   G1 首次：8 个条目按形状建齐
#   G2 形状全对、无待判文件：外部进程数 = 1（回归点）
#   G3 缺子目录：补建后回到快路径
#   G4 子目录权限被改：只核对不定权，记形状不符
#   G5 <uid>/pending 是符号链接：不替换，目标零变化
#   G6 过期 pending 删除、未过期保留、符号链接文件拒删
#   G7 <uid> 层形状不对：过期文件不清（整户跳过）
extract_fn() { # <name> <file>
	awk -v f="$1" 'index($0, f "() {") == 1 {p=1} p{print} p && /^\}/{exit}' "$2"
}
SHIM=$TMP/shim; CNT=$TMP/procs
mkdir "$SHIM"
for c in stat readlink date sed mkdir chown rm chmod cat; do
	real=$(command -v "$c") || continue
	printf '#!/bin/sh\necho "%s" >> "%s"\nexec "%s" "$@"\n' "$c" "$CNT" "$real" \
		> "$SHIM/$c"
	chmod 755 "$SHIM/$c"
done
G=$TMP/g; LD=$G/ld; CD=$G/cd
mkdir -m 0711 "$G"
mkdir -m 0711 "$LD" "$CD"			# .d 两层（生产归 root；这里归当前号）
fn_store=$(for f in store_shape_ok store_confirm_gc store_prebuild; do
		extract_fn "$f" "$CONSOLE"; echo; done |
	sed -e "s|/var/lib/aikernel/leases.d|$LD|g" \
	    -e "s|/run/aikernel/confirm.d|$CD|g" \
	    -e "s|0 0 711\$|$uid $gid 711|" \
	    -e "s|^0 \$2 750\$|$uid \$2 750|")
case "$fn_store" in
	*store_shape_ok*store_confirm_gc*store_prebuild*) eval "$fn_store" ;;
	*) bad "G0 抽不出 store_* 三件" "$LINENO" ;;
esac
PATH=$SHIM:$PATH
proccount() { wc -l < "$CNT" 2>/dev/null | tr -d ' '; }
shp() { stat -c '%u %g %a' "$1" 2>/dev/null; }

# G1 首次
store_prebuild "$uid" "$gid"; rc=$?
ck "G1a 首次调用 rc=0" "$LINENO" "[ $rc = 0 ]"
for e in "$LD/$uid:$uid $gid 750" "$CD/$uid:$uid $gid 700" \
	"$CD/$uid/pending:$uid $gid 700" "$CD/$uid/approved:$uid $gid 700" \
	"$CD/$uid/consumed:$uid $gid 700" "$CD/$uid/denied:$uid $gid 700"; do
	p=${e%%:*}; want=${e#*:}
	ck "G1 ${p##*/g/} 形状 $want" "$LINENO" \
		"[ \"\$(shp "$p")\" = '$want' ]"
done

# G2 回归点：形状全对、没有待判文件 → 只起 1 个进程（一条 stat）
: > "$CNT"
store_prebuild "$uid" "$gid"
ck "G2a 形状全对+无待判文件：外部进程数=1（回归点）" "$LINENO" \
	"[ \"\$(proccount)\" = 1 ]"
ck "G2b 那一个进程是 stat" "$LINENO" \
	"[ \"\$(sort -u "$CNT")\" = stat ]"

# G3 缺子目录
rmdir "$CD/$uid/denied"
store_prebuild "$uid" "$gid"
ck "G3a 缺子目录被补建 0700" "$LINENO" \
	"[ \"\$(shp "$CD/$uid/denied")\" = '$uid $gid 700' ]"
: > "$CNT"
store_prebuild "$uid" "$gid"
ck "G3b 补建后回到快路径（进程数=1）" "$LINENO" "[ \"\$(proccount)\" = 1 ]"

# G4 子目录权限被改：只核对不定权
chmod 755 "$CD/$uid/pending"
store_prebuild "$uid" "$gid"
ck "G4a 子目录权限被改：保持 755（绝不按路径 chmod）" "$LINENO" \
	"[ \"\$(stat -c %a "$CD/$uid/pending")\" = 755 ]"
ck "G4b 记形状不符（提到该目录）" "$LINENO" \
	"tail -n 30 "$LOG" | grep -F -- "$CD/$uid/pending" | grep -q '形状不符'"
chmod 700 "$CD/$uid/pending"

# G5 <uid>/pending 是符号链接
rm -rf "$CD/$uid/pending"
mkdir -m 0700 "$G/target"; echo keep > "$G/target/canary"
ln -s "$G/target" "$CD/$uid/pending"
store_prebuild "$uid" "$gid"
ck "G5a <uid>/pending 符号链接不被替换" "$LINENO" "[ -L "$CD/$uid/pending" ]"
ck "G5b 目标目录零变化" "$LINENO" \
	"[ \"\$(ls -A "$G/target")\" = canary ] && [ \"\$(cat "$G/target/canary")\" = keep ]"
ck "G5c 记符号链接一行（提到该目录）" "$LINENO" \
	"tail -n 30 "$LOG" | grep -F -- "$CD/$uid/pending" | grep -q '符号链接'"

# G6 清理
rm "$CD/$uid/pending"			# 去掉符号链接本身（不跟入目标）
ck "G6 前置：符号链接目标仍在" "$LINENO" "[ -f "$G/target/canary" ]"
mkdir -m 0700 "$CD/$uid/pending"
printf '{"nonce":"g6exp","expires_at":1}\n' > "$CD/$uid/pending/exp.json"
printf '{"nonce":"g6keep","expires_at":9999999999}\n' > "$CD/$uid/pending/keep.json"
printf '{"nonce":"g6out","expires_at":1}\n' > "$G/outside.json"
ln -s "$G/outside.json" "$CD/$uid/pending/link.json"
: > "$CNT"
store_prebuild "$uid" "$gid"
ck "G6a 过期 pending 删除" "$LINENO" "[ ! -e "$CD/$uid/pending/exp.json" ]"
ck "G6b 未过期保留" "$LINENO" "[ -f "$CD/$uid/pending/keep.json" ]"
ck "G6c 符号链接文件拒删（链接与目标都在）" "$LINENO" \
	"[ -L "$CD/$uid/pending/link.json" ] && [ -f "$G/outside.json" ]"
ck "G6d 有待判文件时清理确实起进程" "$LINENO" "[ \"\$(proccount)\" -ge 3 ]"

# G7 <uid> 层形状不对：整户跳过清理
printf '{"nonce":"g7","expires_at":1}\n' > "$CD/$uid/denied/exp2.json"
chmod 755 "$CD/$uid"
store_prebuild "$uid" "$gid"
ck "G7a <uid> 层形状不对：过期文件不清" "$LINENO" "[ -f "$CD/$uid/denied/exp2.json" ]"
chmod 700 "$CD/$uid"
store_prebuild "$uid" "$gid"
ck "G7b 形状恢复后过期文件被清" "$LINENO" "[ ! -e "$CD/$uid/denied/exp2.json" ]"

echo "test_store_ensure_dir: $n_ok ok, $n_fail fail (uid=$uid gid=$gid)"
[ "$n_fail" = 0 ] || exit 1
exit 0
