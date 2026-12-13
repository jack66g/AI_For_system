#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
#
# test_factory_wants.sh - B5-3 §5.3 出厂断言（宿主可跑，无 root）：
#   1) aikernel-api.service unit 在出厂树；
#   2) unit 不写 AIK_API_ALLOW_WRITE（/act 出厂默认关，开启须 drop-in）；
#   3) unit 声明 WantedBy=multi-user.target（服务随 boot 起，读面不减）；
#   4) 桌面 unit 在、ConditionPathExists 正确、wants 不在（B5 席位模型）；
#   5) SEED_ROOT 给出时：装进 seed 的 aikernel-api 二进制含写面闸
#      （B5-3 收口从“不启用”改为“启用但写面默认 403”，因为
#       boot_acceptance 断言 aikernel-api 必须 active）。
#
# 用法：
#   bash tests/packaging/test_factory_wants.sh
#   SEED_ROOT=$HOME/w7i-rootfs bash tests/packaging/test_factory_wants.sh
#     （主会话移除 seed 的 wants 软链后跑；不传则跳过 seed 两项检查，
#       本脚本不主动触碰出厂树）
#
# API 二进制的供给链：出厂清单把它列为现役刷新件（installer=refresh，
# 见 packaging/factory/factory_manifest.py），装机后的更新随 refresh 链走；
# 机上换过二进制后须 systemctl restart aikernel-api（Restart=always，
# 服务无状态，显式重启干净）。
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
check "factory unit does not set AIK_API_ALLOW_WRITE" \
	! unit_sets_allow_write
check "factory unit still WantedBy=multi-user.target" \
	grep -q "^WantedBy=multi-user.target$" "$factory/$unit_rel"

desktop_unit="etc/systemd/system/aik-desktop.service"
desktop_wants="etc/systemd/system/multi-user.target.wants/aik-desktop.service"
check "factory desktop unit exists" test -f "$factory/$desktop_unit"
check "factory desktop unit ConditionPathExists" grep -q "^ConditionPathExists=/opt/aikdesktop/desktopd$" "$factory/$desktop_unit"
check "factory desktop unit WantedBy=multi-user.target" grep -q "^WantedBy=multi-user.target$" "$factory/$desktop_unit"
check "factory desktop wants link absent" ! test -e "$factory/$desktop_wants"

seed_bin="$seed/usr/local/sbin/aikernel-api"
bin_has() { grep -a -q -F -e "$1" "$seed_bin"; }
if [ -n "$seed" ]; then
	check "seed unit exists" test -f "$seed/$unit_rel"
	check "seed API binary exists" test -x "$seed_bin"
	check "seed API binary has write gate" bin_has AIK_API_ALLOW_WRITE
	check "seed API binary has write_disabled" bin_has write_disabled
else
	echo "SKIP  seed checks (SEED_ROOT not set)"
fi

echo "test_factory_wants: pass=$pass fail=$fail"
[ "$fail" -eq 0 ] || exit 1
exit 0
