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
# 用法：sh user/services/aikctl/tests/test_store_ensure_dir.sh；退出码 0=全过。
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

echo "test_store_ensure_dir: $n_ok ok, $n_fail fail (uid=$uid gid=$gid)"
[ "$n_fail" = 0 ] || exit 1
exit 0
