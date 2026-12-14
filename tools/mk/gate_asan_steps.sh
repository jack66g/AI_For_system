#!/bin/bash
# gate_asan_steps.sh - the sanitizer steps the gate is missing, as functions
# the gate can call. NO step of acc4_gate.sh is changed here: the acceptor
# wires these in (see the CALLS block at the bottom for the exact lines).
#
# What is covered today by acc4_gate.sh under -fsanitize=address,undefined:
#   line 85 console session, line 93 seven desktop native targets, line 94
#   test-files-ui (leak check off). NOT covered: the OCC suite (39 programs +
#   the desktop drill), the console TUI suite (34 programs), the storage /
#   sme / lang unit tests, and the tests/Makefile category targets the gate
#   never runs (automount, media list, web-demo, api-act, ai-runtime).
# The sec4 RV2-01 stack overflow sat in the OCC suite - invisible to every
# sanitizer step the gate had.
#
# Findings this is based on (build machine, 2026-12-12, wt-asancov):
#   - OCC suite under ASAN+UBSAN: 39 programs + drill run in ~27 s after a
#     ~81 s build; 7 red, of which 2 are real memory-safety bugs
#     (occ_core/loop.c:977 stack-use-after-scope; occ_llm/provider.c:133
#     read_file mallocs st_size bytes straight from stat - a crafted model
#     file asks for 0x8000000000000000), 3 are leak-only reds (revert.c 60 B,
#     task.c col_strdup 474 B, test_read_tools harness 44.5 KB), 2 are
#     exit-behaviour artifacts of instrumented child processes.
#   - The OCC and TUI trees do not compile clean under -Werror with the
#     sanitizers at any -O level tried: gcc can no longer prove
#     non-truncation once instrumented (occ_settings.c:134 at -O1,
#     revert.c:1502 at -O2, tui_gate.c:501). Exactly two warning classes are
#     relaxed below; every other warning stays an error.
#
# Output format matches the gate's step() helper: "##### <name>" before,
# "##### <name> rc=<n>" after - when run through `step`, and the same markers
# with a fail count when this file is executed directly for a self-test.
set -u

ASAN_CFLAGS="-O2 -g -fsanitize=address,undefined -fno-omit-frame-pointer"
# The two classes gcc cannot prove under instrumentation (see header).
ASAN_NOWARN="-Wno-error=format-truncation -Wno-error=stringop-truncation"

# --- gate_asan_occ_suite <work tree> <tag> ---------------------------------
# Builds the OCC suite in a sibling work tree (the OCC Makefile has no
# BUILD_DIR; building in place would clobber the gate's plain objects and
# rewrite the tracked occ anchor) and runs all 39 programs + the desktop
# drill one at a time under ASAN+UBSAN, like occ_each.sh does. Exits nonzero
# when a program is red or was not built. ~110 s build + ~30 s run (serial).
gate_asan_occ_suite() {
	local WT=${1:?work tree} TAG=${2:?tag}
	local H=$HOME/aik-gui
	local AW=$H/wt/wt-$TAG-occasan
	local L=$H/logs
	local P=$L/occ-asan-$TAG
	local COMMON BASE
	TMPDIR=${TMPDIR:-$H/tmp/$TAG}   # the caller's private TMPDIR, never /tmp
	# same fallback as gate_asan_tui_suite: the gate exports these (lines 51-54)
	export OCC_SANDBOX_BIN=${OCC_SANDBOX_BIN:-$WT/user/ai-runtime/aik-sandbox}
	export AIKERNEL_SANDBOX_BIN=${AIKERNEL_SANDBOX_BIN:-$OCC_SANDBOX_BIN}
	mkdir -p "$TMPDIR" "$L"
	# the sibling tree: same head, same overlay (the overlay is the diff)
	COMMON=$(git -C "$WT" rev-parse --git-common-dir)
	case "$COMMON" in /*) ;; *) COMMON=$WT/$COMMON ;; esac
	BASE=$(git -C "$WT" rev-parse HEAD)
	git --git-dir="$COMMON" worktree remove --force "$AW" 2>/dev/null
	git --git-dir="$COMMON" worktree prune
	git --git-dir="$COMMON" worktree add --detach "$AW" "$BASE" >/dev/null 2>&1 || return 2
	git -C "$WT" diff --binary HEAD | git -C "$AW" apply --whitespace=nowarn \
		|| { echo "overlay apply failed"; return 2; }
	# untracked third-party libraries and the sandbox binary carry over as-is
	# (they stay uninstrumented; the ASAN runtime is in every instrumented link)
	mkdir -p "$AW/third_party/mbedtls/library" "$AW/user/ai-runtime"
	cp -a "$WT/third_party/mbedtls/library/"libmbedtls.a \
	      "$WT/third_party/mbedtls/library/"libmbedx509.a \
	      "$WT/third_party/mbedtls/library/"libmbedcrypto.a \
	      "$AW/third_party/mbedtls/library/" 2>/dev/null
	cp -a "$WT/user/ai-runtime/aik-sandbox" "$AW/user/ai-runtime/" 2>/dev/null
	local SCFLAGS="-Wall -Wextra -Werror -std=c11 $ASAN_CFLAGS -I../../../user/shared/include"
	local OCFLAGS="-Wall -Wextra -Werror -std=c11 $ASAN_CFLAGS -MMD -MP $ASAN_NOWARN"
	nice -n 10 make -C "$AW/user/shared/storage" -j1 CFLAGS="$SCFLAGS" \
		libaikstore.a libsqlite3.a > "$P-build-storage.log" 2>&1 \
		|| { tail -n 5 "$P-build-storage.log"; git --git-dir="$COMMON" worktree remove --force "$AW"; return 2; }
	nice -n 10 make -C "$AW/user/ai-runtime/occ" -j1 CFLAGS="$OCFLAGS" \
		all tests/test_w2gate tests/test_plan_gate tests/test_netcfg tests/test_cli_rc \
		tests/test_net_timeout tests/test_lang tests/test_lang_tools \
		tests/test_models_chain tests/test_exit_marker_path \
		> "$P-build-occ.log" 2>&1 \
		|| { tail -n 5 "$P-build-occ.log"; git --git-dir="$COMMON" worktree remove --force "$AW"; return 2; }
	local red=0 n=0 t rc
	cd "$AW/user/ai-runtime/occ" || return 2
	: > "$P.txt"
	for t in test_provider test_openai_build test_anthropic_build test_sse_openai \
		test_sse_anthropic test_catalog test_registry test_models_chain \
		test_exit_marker_path test_session test_tokens test_loop test_tools \
		test_revert test_retry test_zoomrc test_sink test_tui_data test_sme \
		test_ac test_telemetry test_replay test_task test_orch test_review \
		test_w2gate test_plan_gate test_netcfg test_cli_rc test_net_timeout \
		test_lang test_lang_tools test_model_tools test_kernel_tools \
		test_read_tools test_settings test_desktop test_perms test_events; do
		[ -x "tests/$t" ] || { echo "$t NOT BUILT" >> "$P.txt"; red=$((red + 1)); continue; }
		n=$((n + 1))
		./tests/$t > "$P.$t.log" 2>&1
		rc=$?
		[ "$rc" -eq 0 ] || red=$((red + 1))
		echo "$t rc=$rc | $(grep -av '^[[:space:]]*$' "$P.$t.log" | tail -n 1 | cut -c1-110)" >> "$P.txt"
	done
	bash tests/desktop_drill.sh > "$P.drill.log" 2>&1
	rc=$?
	[ "$rc" -eq 0 ] || red=$((red + 1))
	echo "desktop_drill rc=$rc" >> "$P.txt"
	cat "$P.txt"
	echo "OCC asan: $n programs + drill, $red red"
	cd "$WT" || return 2
	git --git-dir="$COMMON" worktree remove --force "$AW"
	[ "$red" -eq 0 ]
}

# --- gate_asan_tui_suite <work tree> <tag> ---------------------------------
# The console TUI suite under ASAN+UBSAN, in place (every artifact it writes
# is gitignored: obj/ and the tests/console/tui/test_* binaries), with leak
# detection off: the suite pins the exit codes of the occ it spawns, and the
# leak checker overrides a leaking child's exit code (7 of 34 programs red
# with it on, 0 sanitizer findings among them - measured). Exits nonzero when
# a program is red or was not built. ~15 s build + ~120 s run (serial).
gate_asan_tui_suite() {
	local WT=${1:?work tree} TAG=${2:?tag}
	local L=$HOME/aik-gui/logs
	local P=$L/tui-asan-$TAG
	local TCFLAGS="-Wall -Wextra -Werror -std=c11 $ASAN_CFLAGS -MMD -MP -D_DEFAULT_SOURCE $ASAN_NOWARN"
	TMPDIR=${TMPDIR:-$HOME/aik-gui/tmp/$TAG}
	# the TUI programs exec the tree's occ and probe the bash tool's sandbox;
	# the gate exports both before its suites (lines 51-54) - a direct run
	# falls back to the tree's own sandbox so the /~ tests cannot silently skip
	export OCC_SANDBOX_BIN=${OCC_SANDBOX_BIN:-$WT/user/ai-runtime/aik-sandbox}
	export AIKERNEL_SANDBOX_BIN=${AIKERNEL_SANDBOX_BIN:-$OCC_SANDBOX_BIN}
	mkdir -p "$TMPDIR" "$L"
	nice -n 10 make -C "$WT/user/console/tui" -j1 CFLAGS="$TCFLAGS" all \
		> "$P-build.log" 2>&1 || { tail -n 5 "$P-build.log"; return 2; }
	local red=0 n=0 skips=0 t rc bin sk
	: > "$P.txt"
	for t in $(awk '/^TEST_SRCS :=/{f=1} f{print; if ($0 !~ /\\$/) exit}' "$WT/user/console/tui/Makefile" \
			  | grep -o 'test_[a-z0-9_]*\.c' | sed 's#\.c$##'); do
		bin="$WT/tests/console/tui/$t"
		[ -x "$bin" ] || { echo "$t NOT BUILT" >> "$P.txt"; red=$((red + 1)); continue; }
		n=$((n + 1))
		( cd "$WT/user/console/tui" && ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0} "$bin" \
			> "$P.$t.log" 2>&1 )
		rc=$?
		[ "$rc" -eq 0 ] || red=$((red + 1))
		sk=$(grep -ao '[0-9][0-9]* skipped' "$P.$t.log" | tail -n 1 | grep -o '[0-9][0-9]*')
		[ -n "$sk" ] || sk=0
		skips=$((skips + sk))
		echo "$t rc=$rc | $(grep -av '^[[:space:]]*$' "$P.$t.log" | tail -n 1 | cut -c1-110)" >> "$P.txt"
	done
	cat "$P.txt"
	echo "TUI asan: $n programs, $red red, $skips checks skipped"
	[ "$red" -eq 0 ]
}

# --- gate_asan_files_ui_leaks <work tree> <tag> <build dir> ----------------
# The gate runs test-files-ui with detect_leaks=0 (line 94) on the word that
# the wallpaper picker's fixture leaks on its own. This step runs the same
# target once with the leak check ON and keeps the report, so the gate can
# watch when a second leak appears in the Files window path. Exits 0 always
# when the target itself passes; the leak verdict is in the log for reading.
gate_asan_files_ui_leaks() {
	local WT=${1:?work tree} TAG=${2:?tag} BD=${3:?build dir}
	local L=$HOME/aik-gui/logs
	mkdir -p "$L" "$BD"
	nice -n 10 make -C "$WT/user/desktop/native" BUILD_DIR="$BD" \
		CFLAGS="-O2 -g -fsanitize=address,undefined -fno-omit-frame-pointer" \
		-j1 test-files-ui > "$L/files-ui-asan-leakson-$TAG.log" 2>&1
	local rc=$?
	grep -A 8 "Direct leak\|Indirect leak" "$L/files-ui-asan-leakson-$TAG.log" \
		> "$L/files-ui-asan-leakson-$TAG.leaks.txt" 2>/dev/null
	echo "files-ui with leaks on: rc=$rc, leak stacks in files-ui-asan-leakson-$TAG.leaks.txt"
	return "$rc"
}

# --- the category entries the gate never runs (no sanitizer involved) ------
# tests/Makefile registers them; acc4_gate.sh runs none of them, and neither
# make test nor make check does (they are run_all + mem gates + audit, and
# check_tree + audit). Cheap: python and small C.
gate_category_extras() {
	local WT=${1:?work tree} TAG=${2:?tag}
	local rc=0
	nice -n 10 make -C "$WT/user/services/automount" -j1 all test test-asan test-wiring || rc=1
	python3 "$WT/user/services/aikctl/tests/test_media_list.py" || rc=1
	nice -n 10 make -C "$WT/user/desktop/web-demo" -j1 all test || rc=1
	local t
	for t in test_occ_contract test_auth test_static_shell test_no_direct_model \
		test_confirm test_model_config test_mode_file; do
		python3 "$WT/tests/desktop/web-demo/$t.py" || rc=1
	done
	nice -n 10 make -C "$WT/tests" -j1 ai-runtime api-act || rc=1
	return "$rc"
}

##### 自测入口：直接执行本文件时，按上面的函数原样跑一遍并给 RESULT 行
if [ "${1:-}" = "--selftest" ]; then
	TAG=${2:?tag}
	WT=$HOME/aik-gui/wt/wt-$TAG
	fail=0
	run() { local n=$1; shift; echo; echo "##### $n"; "$@"; local r=$?; echo "##### $n rc=$r"; [ "$r" -eq 0 ] || fail=$((fail + 1)); }
	run "asan: the OCC suite, program by program" gate_asan_occ_suite "$WT" "$TAG"
	run "asan: the console TUI suite (leak check off)" gate_asan_tui_suite "$WT" "$TAG"
	echo
	echo "RESULT fail=$fail"
	exit "$fail"
fi

##### CALLS（接入 acc4_gate.sh：把本文件 source 进来，下面几行插在
##### asan 的文件窗口那步之后、make check 之前）：
# step "asan: the OCC suite, program by program (its own work tree)" gate_asan_occ_suite "$WT" "$TAG"
# step "asan: the console TUI suite (leak check off)" gate_asan_tui_suite "$WT" "$TAG"
# step "the category entries the gate never ran (automount, media list, web-demo, netlink, api)" \
# 	gate_category_extras "$WT" "$TAG"
# 可选（要查 Files 窗口的泄漏面时手工开）：
# step "asan: the Files window with the leak check on" gate_asan_files_ui_leaks "$WT" "$TAG" "$H/build/$TAG-asan-leakson"
