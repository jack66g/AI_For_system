#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
#
# test_factory_wants.sh - B5-3 §5.3 出厂断言（宿主可跑，无 root）：
#   1) aikernel-api.service unit 在出厂树；
#   2) multi-user.target.wants/aikernel-api.service 不在（默认不 enable）；
#   3) unit 不写 AIK_API_ALLOW_WRITE（/act 出厂默认关，开启须 drop-in）；
#   4) unit 仍声明 WantedBy=multi-user.target（能力不删，只不默认启用）。
#
# 用法：
#   bash tests/packaging/test_factory_wants.sh
#   SEED_ROOT=$HOME/w7i-rootfs bash tests/packaging/test_factory_wants.sh
#     （主会话移除 seed 的 wants 软链后跑；不传则跳过 seed 两项检查，
#       本脚本不主动触碰出厂树）
#
# 退出码：0=全过（或有 SKIP）；1=有 FAIL。
set -u

root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
factory=${FACTORY_ROOT:-$root/factory}
seed=${SEED_ROOT:-}
pass=0
fail=0

check() {
	local name=$1
	local neg=0
	local rc

	shift
	if [ "${1:-}" = "!" ]; then
		neg=1
		shift
	fi
	if "$@"; then
		rc=0
	else
		rc=1
	fi
	if [ "$neg" -eq 1 ]; then
		rc=$((1 - rc))
	fi
	if [ "$rc" -eq 0 ]; then
		pass=$((pass + 1))
		echo "PASS  $name"
	else
		fail=$((fail + 1))
		echo "FAIL  $name"
	fi
}

unit_rel="etc/systemd/system/aikernel-api.service"
wants_rel="etc/systemd/system/multi-user.target.wants/aikernel-api.service"

# 只看生效行（注释里可以说明 AIK_API_ALLOW_WRITE）
unit_sets_allow_write() {
	grep -v '^[[:space:]]*#' "$factory/$unit_rel" |
		grep -q "AIK_API_ALLOW_WRITE"
}

check "factory unit exists" test -f "$factory/$unit_rel"
check "factory wants link absent" test ! -e "$factory/$wants_rel"
check "factory unit does not set AIK_API_ALLOW_WRITE" \
	! unit_sets_allow_write
check "factory unit still WantedBy=multi-user.target" \
	grep -q "^WantedBy=multi-user.target$" "$factory/$unit_rel"

if [ -n "$seed" ]; then
	check "seed unit exists" test -f "$seed/$unit_rel"
	check "seed wants link absent" test ! -e "$seed/$wants_rel"
else
	echo "SKIP  seed checks (SEED_ROOT not set)"
fi

echo "test_factory_wants: pass=$pass fail=$fail"
[ "$fail" -eq 0 ] || exit 1
exit 0
