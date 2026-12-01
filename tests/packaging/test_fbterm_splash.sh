#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# B7-3: factory fbterm wrapper session splash / first-boot guide behavior.
# No root, no QEMU: the wrapper is copied with its paths rewritten to a
# throw-away directory and both /usr/bin/fbterm and the greeter are stubs.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SRC="$ROOT/factory/usr/local/bin/fbterm"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

sed -e "s|^GREETER=.*|GREETER=$TMP/greeter|" \
    -e "s|/usr/bin/fbterm|$TMP/real-fbterm|g" \
    -e "s|^GUIDE=.*|GUIDE=$TMP/guide.txt|" \
    -e "s|^GUIDE_MARKER=.*|GUIDE_MARKER=$TMP/seen|" \
    "$SRC" > "$TMP/fbterm"
chmod +x "$TMP/fbterm"

cat > "$TMP/real-fbterm" <<'STUB'
#!/bin/sh
printf 'REAL_FBTERM %s\n' "$*" >> "$STUB_LOG"
STUB
chmod +x "$TMP/real-fbterm"

cat > "$TMP/greeter" <<'STUB'
#!/bin/sh
printf 'GREETER %s\n' "$*" >> "$STUB_LOG"
STUB
chmod +x "$TMP/greeter"

printf 'AIKernel - first boot guide\nRuntime tools (26): read glob grep\n' \
    > "$TMP/guide.txt"
STUB_LOG="$TMP/stub.log"
export STUB_LOG
: > "$STUB_LOG"

fail() { echo "FAIL $*"; exit 1; }
ok() { echo "PASS $*"; }

run_tty() { # <ms-file> <command string>
    local ms=$1 start end rc=0
    start=$(date +%s%N)
    script -qec "$2" /dev/null || rc=$?
    end=$(date +%s%N)
    echo $(( (end - start) / 1000000 )) > "$ms"
    return "$rc"
}

# 1) first session: animation + guide + marker + real fbterm exec, <=3s.
run_tty "$TMP/ms1" "env -u AIK_CONSOLE_GATE_ONLY $TMP/fbterm -- /usr/bin/occ" \
    > "$TMP/out1" 2>&1 || fail "first session rc"
grep -q "AIKernel" "$TMP/out1" || fail "first session animation missing"
grep -q "first boot guide" "$TMP/out1" || fail "first session guide missing"
[ -f "$TMP/seen" ] || fail "first session marker missing"
grep -q "REAL_FBTERM -- /usr/bin/occ" "$STUB_LOG" \
    || fail "real fbterm not exec'd"
[ "$(cat "$TMP/ms1")" -lt 3000 ] || fail "first session took $(cat "$TMP/ms1")ms"
ok "first session: splash+guide, marker, exec ($(cat "$TMP/ms1")ms)"

# 2) second session: animation only, guide stays one-shot, still execs fbterm.
: > "$STUB_LOG"
run_tty "$TMP/ms2" "env -u AIK_CONSOLE_GATE_ONLY $TMP/fbterm -- /usr/bin/occ" \
    > "$TMP/out2" 2>&1 || fail "second session rc"
grep -q "AIKernel" "$TMP/out2" || fail "second session animation missing"
grep -q "first boot guide" "$TMP/out2" && fail "guide shown twice"
grep -q "REAL_FBTERM -- /usr/bin/occ" "$STUB_LOG" \
    || fail "second session did not exec fbterm"
[ "$(cat "$TMP/ms2")" -lt 2000 ] || fail "second session took $(cat "$TMP/ms2")ms"
ok "second session: animation only, exec ($(cat "$TMP/ms2")ms)"

# 3) any key inside the skip window ends the guide early.
rm -f "$TMP/seen"
{ sleep 0.2; printf x; } | script -qec \
    "env -u AIK_CONSOLE_GATE_ONLY $TMP/fbterm -- /usr/bin/occ" /dev/null \
    > "$TMP/out3" 2>&1 || fail "skip session rc"
grep -q "first boot guide" "$TMP/out3" || fail "skip session lost the guide"
[ -f "$TMP/seen" ] || fail "skip session did not consume the guide"
ok "skip window: keypress accepted"

# 4) gate branch: greeter when installed, no splash, wrapper untouched.
rm -f "$TMP/seen"
: > "$STUB_LOG"
run_tty "$TMP/ms4" "AIK_CONSOLE_GATE_ONLY=1 $TMP/fbterm -- /usr/bin/occ" \
    > "$TMP/out4" 2>&1 || fail "gate rc"
grep -q "GREETER -- /usr/bin/occ" "$STUB_LOG" || fail "greeter not exec'd"
grep -q "REAL_FBTERM" "$STUB_LOG" && fail "gate reached real fbterm"
grep -q "AIKernel - first boot guide" "$TMP/out4" && fail "gate showed guide"
[ -f "$TMP/seen" ] && fail "gate consumed the session guide"
ok "gate branch: greeter, no splash"

# 5) gate branch after Web uninstall: text fbterm, no splash.
chmod -x "$TMP/greeter"
: > "$STUB_LOG"
run_tty "$TMP/ms5" "AIK_CONSOLE_GATE_ONLY=1 $TMP/fbterm -- /usr/bin/occ" \
    > "$TMP/out5" 2>&1 || fail "text gate rc"
grep -q "REAL_FBTERM -- /usr/bin/occ" "$STUB_LOG" || fail "text gate no fbterm"
grep -q "AIKernel - first boot guide" "$TMP/out5" && fail "text gate showed guide"
ok "text gate: real fbterm, no splash"

# 6) non-interactive stdin: no splash, direct exec.
rm -f "$TMP/seen"
: > "$STUB_LOG"
env -u AIK_CONSOLE_GATE_ONLY "$TMP/fbterm" -- /usr/bin/occ \
    < /dev/null > "$TMP/out6" 2>&1 || fail "non-tty rc"
grep -q "REAL_FBTERM -- /usr/bin/occ" "$STUB_LOG" || fail "non-tty no fbterm"
grep -q "AIKernel" "$TMP/out6" && fail "non-tty printed a splash"
[ -f "$TMP/seen" ] && fail "non-tty consumed the guide"
ok "non-tty: direct exec, no splash"

echo "test_fbterm_splash: OK"
