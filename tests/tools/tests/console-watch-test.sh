#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# Non-root regression test for tools/console-watch.sh.
#
# The test puts fake ssh/logger/notify programs on PATH. It never starts sshd,
# never uses sudo, and never touches the real network. It exercises the same
# state machine as the real drill:
#   healthy -> two failures -> third failure (UNREACHABLE) -> sustained
#   failures -> recovery (RECOVERED) -> healthy -> target change.
set -euo pipefail

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
watcher=${1:-$here/../../../tools/console-watch.sh}
if [[ ! -f $watcher ]]; then
    printf 'FAIL watcher not found: %s\n' "$watcher" >&2
    exit 1
fi
watcher=$(CDPATH= cd -- "$(dirname -- "$watcher")" && pwd)/$(basename -- "$watcher")

tmp=$(mktemp -d "${TMPDIR:-/tmp}/aik-console-watch-test.XXXXXX")
cleanup() { rm -rf -- "$tmp"; }
trap cleanup EXIT

pass=0
fail=0
check() {
    local desc=$1
    shift
    if "$@"; then
        pass=$((pass + 1))
        printf 'PASS %s\n' "$desc"
    else
        fail=$((fail + 1))
        printf 'FAIL %s\n' "$desc"
    fi
}

stdout=$tmp/stdout
stderr=$tmp/stderr
expected=$tmp/expected
rc=0

assert_rc() { [[ $rc -eq $1 ]]; }
assert_stdout_empty() { [[ ! -s $stdout ]]; }
assert_stdout_is() {
    printf '%s\n' "$1" > "$expected"
    cmp -s -- "$expected" "$stdout"
}
assert_state_is() {
    printf '%s\n%s\n' "$1" "$2" > "$expected"
    cmp -s -- "$expected" "$state_dir/state"
}
assert_mode() { [[ $(stat -c '%a' -- "$1") == "$2" ]]; }
assert_lines() { [[ $(wc -l < "$1") -eq $2 ]]; }
assert_contains() { grep -Fq -- "$2" "$1"; }
assert_line_is() {
    [[ $(sed -n "${1}p" -- "$2") == "$3" ]]
}

health_file=$tmp/health
ssh_log=$tmp/ssh.log
events=$tmp/events
notify_log=$tmp/notify.log
: > "$ssh_log"
: > "$events"
: > "$notify_log"
printf '0\n' > "$health_file"
export AIK_WATCH_TEST_HEALTH=$health_file
export AIK_WATCH_TEST_SSH_LOG=$ssh_log
export AIK_WATCH_TEST_EVENTS=$events
export AIK_WATCH_TEST_NOTIFY_LOG=$notify_log

mkdir -p "$tmp/bin"
cat > "$tmp/bin/ssh" <<'SH'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "$AIK_WATCH_TEST_SSH_LOG"
read -r health < "$AIK_WATCH_TEST_HEALTH" || health=1
[[ $health == 0 ]]
SH
cat > "$tmp/bin/logger" <<'SH'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "$AIK_WATCH_TEST_EVENTS"
SH
cat > "$tmp/bin/notify" <<'SH'
#!/usr/bin/env bash
printf '%s|%s|%s\n' "$#" "${1-}" "${2-}" >> "$AIK_WATCH_TEST_NOTIFY_LOG"
SH
cat > "$tmp/bin/notify-fail" <<'SH'
#!/usr/bin/env bash
exit 7
SH
chmod 700 "$tmp/bin/ssh" "$tmp/bin/logger" "$tmp/bin/notify" "$tmp/bin/notify-fail"
PATH=$tmp/bin:$PATH
export PATH

set_health() { printf '%s\n' "$1" > "$health_file"; }

# The watcher is always invoked through bash so the test works without an
# executable bit on the working copy.
run_watch() {
    local dest=$1 notify=${2-}
    if [[ -n $notify ]]; then
        if AIK_CONSOLE_WATCH_NOTIFY=$notify bash "$watcher" "$state_dir" "$dest" \
                >"$stdout" 2>"$stderr"; then
            rc=0
        else
            rc=$?
        fi
    else
        if env -u AIK_CONSOLE_WATCH_NOTIFY bash "$watcher" "$state_dir" "$dest" \
                >"$stdout" 2>"$stderr"; then
            rc=0
        else
            rc=$?
        fi
    fi
}

state_dir=$tmp/state
dest=watch-target
set_health 0

run_watch "$dest"
check "healthy/hook unset: exit 0" assert_rc 0
check "healthy/hook unset: no stdout" assert_stdout_empty
check "healthy/hook unset: state is destination/0" assert_state_is "$dest" 0
check "state directory mode 0700" assert_mode "$state_dir" 700
check "state file mode 0600" assert_mode "$state_dir/state" 600
check "healthy/hook unset: no logger event" assert_lines "$events" 0
check "healthy/hook unset: no notify call" assert_lines "$notify_log" 0

notify=$tmp/bin/notify
set_health 1
run_watch "$dest" "$notify"
check "failure 1: exit 0" assert_rc 0
check "failure 1: no event yet" assert_stdout_empty
check "failure 1: state is destination/1" assert_state_is "$dest" 1
check "failure 1: no logger event" assert_lines "$events" 0
check "failure 1: no notify call" assert_lines "$notify_log" 0

run_watch "$dest" "$notify"
check "failure 2: exit 0" assert_rc 0
check "failure 2: no event yet" assert_stdout_empty
check "failure 2: state is destination/2" assert_state_is "$dest" 2
check "failure 2: no logger event" assert_lines "$events" 0
check "failure 2: no notify call" assert_lines "$notify_log" 0

run_watch "$dest" "$notify"
check "failure 3: exit 0" assert_rc 0
check "failure 3: one UNREACHABLE on stdout" \
    assert_stdout_is "UNREACHABLE $dest: three consecutive SSH probes failed"
check "failure 3: state is destination/3" assert_state_is "$dest" 3
check "failure 3: exactly one logger event" assert_lines "$events" 1
check "failure 3: logger tag and message" \
    assert_contains "$events" "aik-console-watch -- UNREACHABLE $dest"
check "failure 3: exactly one notify call" assert_lines "$notify_log" 1
check "failure 3: notify args are kind and destination" \
    assert_line_is 1 "$notify_log" "2|UNREACHABLE|$dest"

run_watch "$dest" "$notify"
run_watch "$dest" "$notify"
check "sustained failure: no repeated stdout" assert_stdout_empty
check "sustained failure: state remains 3" assert_state_is "$dest" 3
check "sustained failure: still one logger event" assert_lines "$events" 1
check "sustained failure: still one notify call" assert_lines "$notify_log" 1

set_health 0
run_watch "$dest" "$notify"
check "recovery: exit 0" assert_rc 0
check "recovery: one RECOVERED on stdout" \
    assert_stdout_is "RECOVERED $dest: SSH command completed"
check "recovery: state is destination/0" assert_state_is "$dest" 0
check "recovery: exactly two logger events" assert_lines "$events" 2
check "recovery: second logger event" \
    assert_line_is 2 "$events" "-t aik-console-watch -- RECOVERED $dest: SSH command completed"
check "recovery: exactly two notify calls" assert_lines "$notify_log" 2
check "recovery: notify args are kind and destination" \
    assert_line_is 2 "$notify_log" "2|RECOVERED|$dest"

run_watch "$dest" "$notify"
check "healthy after recovery: no event" assert_stdout_empty
check "healthy after recovery: still two logger events" assert_lines "$events" 2
check "healthy after recovery: still two notify calls" assert_lines "$notify_log" 2

ssh_before=$(wc -l < "$ssh_log")
run_watch other-target "$notify"
check "target change: exit 2" assert_rc 2
check "target change: mismatch on stderr" \
    assert_contains "$stderr" "does not match the requested SSH destination"
check "target change: state unchanged" assert_state_is "$dest" 0
check "target change: no probe was attempted" \
    bash -c '[[ $(wc -l < "$1") -eq $2 ]]' _ "$ssh_log" "$ssh_before"
check "target change: logger events unchanged" assert_lines "$events" 2
check "target change: notify calls unchanged" assert_lines "$notify_log" 2

printf '%s\n%s\n' "$dest" 9 > "$state_dir/state"
run_watch "$dest" "$notify"
check "corrupt state: exit 2" assert_rc 2
check "corrupt state: state bytes unchanged" assert_state_is "$dest" 9
check "corrupt state: no extra logger event" assert_lines "$events" 2
check "corrupt state: no extra notify call" assert_lines "$notify_log" 2

# Same state machine with the hook unset: output and state must remain the
# pre-hook behavior, and the hook log must stay empty.
: > "$events"
: > "$notify_log"
: > "$ssh_log"
state_dir=$tmp/state-unset
set_health 1
run_watch "$dest"
run_watch "$dest"
run_watch "$dest"
check "unset hook: UNREACHABLE still emitted" \
    assert_stdout_is "UNREACHABLE $dest: three consecutive SSH probes failed"
check "unset hook: state is destination/3" assert_state_is "$dest" 3
check "unset hook: one logger event" assert_lines "$events" 1
check "unset hook: no notify call" assert_lines "$notify_log" 0
set_health 0
run_watch "$dest"
check "unset hook: RECOVERED still emitted" \
    assert_stdout_is "RECOVERED $dest: SSH command completed"
check "unset hook: state is destination/0" assert_state_is "$dest" 0
check "unset hook: two logger events" assert_lines "$events" 2
check "unset hook: no notify call after recovery" assert_lines "$notify_log" 0

# A broken hook must not change the watcher's core behavior.
: > "$events"
: > "$notify_log"
state_dir=$tmp/state-bad-hook
set_health 1
run_watch "$dest" "$tmp/does-not-exist"
run_watch "$dest" "$tmp/does-not-exist"
run_watch "$dest" "$tmp/does-not-exist"
check "missing hook: exit 0" assert_rc 0
check "missing hook: UNREACHABLE still emitted" \
    assert_stdout_is "UNREACHABLE $dest: three consecutive SSH probes failed"
check "missing hook: state is destination/3" assert_state_is "$dest" 3
check "missing hook: warning on stderr" \
    assert_contains "$stderr" "not an executable absolute path"

: > "$events"
: > "$notify_log"
state_dir=$tmp/state-failing-hook
set_health 1
run_watch "$dest" "$tmp/bin/notify-fail"
run_watch "$dest" "$tmp/bin/notify-fail"
run_watch "$dest" "$tmp/bin/notify-fail"
check "failing hook: exit 0" assert_rc 0
check "failing hook: UNREACHABLE still emitted" \
    assert_stdout_is "UNREACHABLE $dest: three consecutive SSH probes failed"
check "failing hook: state is destination/3" assert_state_is "$dest" 3
check "failing hook: one logger event" assert_lines "$events" 1
check "failing hook: warning on stderr" \
    assert_contains "$stderr" "notification hook failed for UNREACHABLE"

printf '\nRESULT pass=%d fail=%d\n' "$pass" "$fail"
[[ $fail -eq 0 ]]
