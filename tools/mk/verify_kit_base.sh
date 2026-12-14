#!/bin/bash
# Verification of the multilingual input kit's base: the head 73a99a7 with the
# post-commit shape over it (the integrated desktop Makefile, the merged
# shell.c, the merged tests/Makefile). Builds the desktop, runs the desktop
# language test, the broker modifier test, the pointer and dock wire tests,
# the text box and dock tip tests, the greeter test and the two gates dry.
# usage: verify_kit_base.sh
set -u
cd "$HOME" || exit 2
D=/run/qemu/promo-1208/disk/aik-deploy-gui
WT=$D/wt/wt-mk
B=$D/mk-build
K=$D/stage/i18n-kit
export TMPDIR=/tmp/aik-mk
mkdir -p "$TMPDIR" "$B"
chmod 700 "$TMPDIR"
echo "=== the kit base and the verification tree agree on every file"
n=0
bad=0
(cd "$K/base" && find . -type f | sort) > "$TMPDIR/kit.lst"
while read -r f; do
	n=$((n + 1))
	if ! cmp -s "$K/base/$f" "$WT/$f"; then
		echo "DIFFERS $f"
		bad=$((bad + 1))
	fi
done < "$TMPDIR/kit.lst"
echo "kit files $n, differing $bad"
echo "kit files carrying CR: $(grep -rlI $'\r' "$K/base" | wc -l)"
cd "$WT" || exit 2
fail=0
step() {
	local name=$1 rc
	shift
	echo
	echo "##### $name"
	"$@"
	rc=$?
	echo "##### $name rc=$rc"
	[ "$rc" -eq 0 ] || fail=$((fail + 1))
}
step "desktop build" make -C user/desktop/native BUILD_DIR="$B" -j1 all
step "desktop language test" make -C user/desktop/native BUILD_DIR="$B" -j1 test-desktop-lang
step "broker modifiers test" make -C user/desktop/native BUILD_DIR="$B" -j1 test-broker-modifiers
step "text boxes and dock tips" make -C user/desktop/native BUILD_DIR="$B" -j1 test-files-text test-dock-tip
step "pointer and dock wire" make -C user/desktop/native BUILD_DIR="$B" -j1 test-wire
step "seat terminal settings" make -C user/desktop/native BUILD_DIR="$B" -j1 test-prepare-input
step "console session" make -C user/console/session -j1 test
step "greeter" python3 tests/console/test_aik_greeter.py
step "table generator" python3 build/i18n/gen_desktop_lang.py --check
step "gates dry" sh -c "make -C tests -n console > /dev/null && make -C tests -n desktop BUILD_DIR='$B' > /dev/null"
echo
echo "RESULT fail=$fail"
