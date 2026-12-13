#!/usr/bin/env bash
# tools/test_doc_sync.sh - rerunnable self test for tools/doc_sync.sh.
# Only git, bash and the Python standard library are used; the fixture
# repositories are built inside a temp dir of this script's own, asserted
# to sit under that dir before any removal, and removed afterwards.
# Every fixture value is fake; no shape-scanner hit should ever fire on
# the fixtures or on this file itself (concatenated marker pieces).
#
# Usage:
#   bash tools/test_doc_sync.sh                     # six cases (green)
#   bash tools/test_doc_sync.sh --baseline <file>   # additionally run
#       case 5b against a pre-fix copy of doc_sync.sh: it must graft the
#       local branch onto the remote default branch (expected-red proof)
#
# Needs git >= 2.22 (branch --show-current) and bash >= 4 (process
# substitution). The gate script is looked up next to this file
# (tools/doc_gate.py) and can be overridden with AIK_SYNC_TEST_GATE_PY.
set -uo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SYNC="$HERE/doc_sync.sh"
[ -f "$SYNC" ] || { echo "missing $SYNC" >&2; exit 2; }
# The interpreter for this test and for the gate it runs: python3 where one
# answers (the build machine has no bare python), else python. A python3
# that prints nothing does not count (the store stub on Windows).
pick_python() {
  local c out
  for c in "${AIK_SYNC_TEST_PYTHON:-}" python3 python; do
    [ -n "$c" ] || continue
    out="$("$c" -I -X utf8 -c 'print(7 * 6)' 2>/dev/null)"
    [ "$out" = "42" ] && { printf '%s\n' "$c"; return 0; }
  done
  return 1
}
PY="$(pick_python)" || { echo "no working python3 or python on PATH" >&2; exit 2; }
BASELINE=""
if [ "${1:-}" = "--baseline" ]; then
  BASELINE="${2:-}"
  [ -n "$BASELINE" ] && [ -f "$BASELINE" ] || { echo "bad --baseline path" >&2; exit 2; }
fi

WORK="$(mktemp -d "${TMPDIR:-/tmp}/docsync-selftest.XXXXXX")"
safe_rm() {
  case "$1" in
    "$WORK"|"$WORK"/*) rm -rf -- "$1" ;;
    *) printf 'refuse to remove outside the temp dir: %s\n' "$1" >&2; return 1 ;;
  esac
}
cleanup() { safe_rm "$WORK" || true; }
trap cleanup EXIT

pass_count=0; fail_count=0
LOG="$WORK/test-log.txt"
: > "$LOG"

mask() {
  # Home dir may appear in several spellings (msys converts it to the
  # Windows form when a native interpreter inherits it); mask all forms,
  # then blank the temp dir path, before anything lands on stdout.
  local body
  body="$("$PY" -I -X utf8 -c '
import os, sys
h = os.environ.get("HOME") or os.path.expanduser("~")
base = h.replace("\\", "/")
cands = {h, base}
if len(base) > 2 and base[1] == ":":
    cands.add("/" + base[0].lower() + base[2:])
t = sys.stdin.read()
for c in sorted(cands, key=len, reverse=True):
    t = t.replace(c, "~")
sys.stdout.write(t)
')"
  printf '%s\n' "${body//$WORK/<tmp>}"
}

run() {  # run <dir> <command...>
  local dir="$1"; shift
  printf 'cd %s\n+ %s\n' "$dir" "$*" >> "$LOG"
  ( cd "$dir" && "$@" ) > "$WORK/.out" 2>&1
  local rc=$?
  cat "$WORK/.out" >> "$LOG"
  printf '[exit %d]\n' "$rc" >> "$LOG"
  return $rc
}
note() { printf '%s\n' "$1" >> "$LOG"; }

check_eq() {  # check_eq <desc> <expected> <actual>
  if [ "$2" = "$3" ]; then
    note "PASS: $1 (expected=$2 actual=$3)"
    pass_count=$((pass_count+1)); return 0
  else
    note "FAIL: $1 (expected=$2 actual=$3)"
    fail_count=$((fail_count+1)); return 1
  fi
}
check_contains() {  # check_contains <desc> <needle> <count-expected>
  local n
  n=$(/usr/bin/grep -cF -- "$2" "$LOG" || true)
  n=$((n))
  check_eq "$1" "$3" "$n"
}
check_line() {  # check_line <desc> <exact-line> <count-expected>
  # 整行精确匹配，避免跨情形的 diffstat 之类把同一字符串带进计数。
  local n
  n=$(/usr/bin/grep -cxF -- "$2" "$LOG" || true)
  n=$((n))
  check_eq "$1" "$3" "$n"
}
head_sha() { git -C "$1" rev-parse HEAD; }
merges_count() { git -C "$1" rev-list --merges --count HEAD; }

# 夹具：四份假文档（内容全部假值、零敏感形状）；文件名避开密钥名样式。
write_fixtures() {
  local d="$1"
  mkdir -p "$d"
  cat > "$d/README.md" <<'FIX1'
# 演练夹具 · 导航页
本目录是同步通道自测用的夹具文档集，内容全部为假值。
- 台账样例: docs/drill-ledger-sample.md
- 计划样例: docs/drill-plan-sample.md
- 架构笔记样例: docs/drill-notes-sample.md
FIX1
  cat > "$d/drill-ledger-sample.md" <<'FIX2'
# 演练夹具 · 台账样例
第一笔: 演练占位甲
第二笔: 演练占位乙
第三笔: 演练占位丙
FIX2
  cat > "$d/drill-plan-sample.md" <<'FIX3'
# 演练夹具 · 计划样例
- 步骤一: 占位内容甲
- 步骤二: 占位内容乙
FIX3
  cat > "$d/drill-notes-sample.md" <<'FIX4'
# 演练夹具 · 架构笔记样例
- 条目一: 占位说明
- 条目二: 占位说明
FIX4
}

# new_group <name>: remote.git（远端缺省支 main）+ A + B（fetch + reset 对齐
# 同一根提交）。setup 全部用原生 git，不经过被测脚本；身份用不带 at 符号
# 的假值；每个情形独立一组，互不串扰。
new_group() {
  local g="$WORK/$1"
  mkdir -p "$g"
  git init --bare -b main "$g/remote.git" >/dev/null 2>&1
  git init -b main "$g/A" >/dev/null 2>&1
  git init -b main "$g/B" >/dev/null 2>&1
  git -C "$g/A" config user.name "drill-a"
  git -C "$g/A" config user.email "drill-a-at-localhost"
  git -C "$g/A" config core.autocrlf false
  git -C "$g/B" config user.name "drill-b"
  git -C "$g/B" config user.email "drill-b-at-localhost"
  git -C "$g/B" config core.autocrlf false
  write_fixtures "$g/A/docs"
  git -C "$g/A" add docs >/dev/null
  git -C "$g/A" commit -q -m "fixtures: initial fixture set (4 fake files)"
  git -C "$g/A" push -q -- "$g/remote.git" HEAD:refs/heads/main
  git -C "$g/B" fetch -q -- "$g/remote.git" refs/heads/main
  git -C "$g/B" reset --hard FETCH_HEAD >/dev/null 2>&1
  export AIK_SYNC_REMOTE_R1_URL="$g/remote.git"
  GROUP_DIR="$g"
  note "group $1 ready (bare remote with default branch main, A and B aligned on the root commit; fake identity drill-a-at-localhost style)"
}

GATE_PY="${AIK_SYNC_TEST_GATE_PY:-$HERE/doc_gate.py}"
export AIK_SYNC_GATE="$PY -I -X utf8 $GATE_PY --root docs"
export GIT_EDITOR=true

note "== doc_sync self test =="
note "SYNC=$SYNC"
note "GATE=$GATE_PY"
if [ -n "$BASELINE" ]; then
  note "BASELINE=$BASELINE (case 5b will prove the pre-fix graft is real)"
else
  note "BASELINE=(none; case 5b skipped)"
fi
note ""

# ------------------------------------------------ 情形 1 · 连着推拉
note "== case 1 · straight push then pull =="
new_group case1
g="$GROUP_DIR"
printf '演练标记 case1: 假值行\n' >> "$g/A/docs/drill-ledger-sample.md"
run "$g/A" git add docs
run "$g/A" git commit -q -m "fixtures: ledger sample gains a fake marker line (case 1)"
run "$g/A" bash "$SYNC" push --remote r1; rc=$?
check_eq "case1 A push exits 0" "0" "$rc"
run "$g/B" bash "$SYNC" pull --remote r1; rc=$?
check_eq "case1 B pull exits 0" "0" "$rc"
check_eq "case1 heads equal" "$(head_sha "$g/A")" "$(head_sha "$g/B")"
run "$WORK" diff -r "$g/A/docs" "$g/B/docs"; rc=$?
check_eq "case1 docs/ byte-identical" "0" "$rc"
note ""

# ------------------------------------------------ 情形 2 · 不相交自动变基
note "== case 2 · disjoint divergence rebases automatically =="
new_group case2
g="$GROUP_DIR"
note "python writes two fake per-side fixture files (docs/drill-case2-a.md, docs/drill-case2-b.md)"
cat > "$g/A/docs/drill-case2-a.md" <<'EOF2A'
# 情形 2 · 甲端独有夹具
甲端断线期间写下的占位行。
EOF2A
cat > "$g/B/docs/drill-case2-b.md" <<'EOF2B'
# 情形 2 · 乙端独有夹具
乙端断线期间写下的占位行。
EOF2B
run "$g/A" git add docs
run "$g/A" git commit -q -m "fixtures: side-a only file (case 2)"
run "$g/B" git add docs
run "$g/B" git commit -q -m "fixtures: side-b only file (case 2)"
run "$g/B" bash "$SYNC" push --remote r1; rc=$?
check_eq "case2 B push first exits 0" "0" "$rc"
run "$g/A" bash "$SYNC" pull --remote r1; rc=$?
check_eq "case2 A pull exits 0 (auto rebase)" "0" "$rc"
check_contains "case2 rebase message printed" "diverged with disjoint path sets" "1"
check_eq "case2 history linear (merge commits = 0)" "0" "$(merges_count "$g/A")"
note "A full history after rebase (git log --oneline --graph):"
run "$g/A" git --no-pager log --oneline --graph
run "$g/A" bash "$SYNC" push --remote r1; rc=$?
check_eq "case2 A push after rebase exits 0" "0" "$rc"
run "$g/B" bash "$SYNC" pull --remote r1; rc=$?
check_eq "case2 B pull aligns exits 0" "0" "$rc"
check_eq "case2 heads equal" "$(head_sha "$g/A")" "$(head_sha "$g/B")"
run "$WORK" diff -r "$g/A/docs" "$g/B/docs"; rc=$?
check_eq "case2 docs/ byte-identical" "0" "$rc"
note ""

# ------------------------------------------------ 情形 3 · 相交即停
note "== case 3 · intersecting divergence stops before any rewrite =="
new_group case3
g="$GROUP_DIR"
note "python rewrites the same ledger line on both sides (side-a and side-b markers)"
"$PY" -I -X utf8 - "$g/A/docs/drill-ledger-sample.md" <<'PY3A'
import sys
p = sys.argv[1]
t = open(p, encoding="utf-8").read()
t = t.replace("第二笔: 演练占位乙", "第二笔: 演练占位乙（甲端改写 case3）")
open(p, "w", encoding="utf-8", newline="\n").write(t)
PY3A
"$PY" -I -X utf8 - "$g/B/docs/drill-ledger-sample.md" <<'PY3B'
import sys
p = sys.argv[1]
t = open(p, encoding="utf-8").read()
t = t.replace("第二笔: 演练占位乙", "第二笔: 演练占位乙（乙端改写 case3）")
open(p, "w", encoding="utf-8", newline="\n").write(t)
PY3B
run "$g/A" git add docs
run "$g/A" git commit -q -m "fixtures: side-a rewrites ledger line two (case 3)"
run "$g/B" git add docs
run "$g/B" git commit -q -m "fixtures: side-b rewrites ledger line two (case 3)"
pre_head="$(head_sha "$g/A")"
run "$g/B" bash "$SYNC" push --remote r1; rc=$?
check_eq "case3 B push first exits 0" "0" "$rc"
run "$g/A" bash "$SYNC" pull --remote r1; rc=$?
check_eq "case3 A pull stops with exit 1" "1" "$rc"
check_contains "case3 both-side path list printed" "Paths touched on both sides" "1"
check_line "case3 the shared path is named" "docs/drill-ledger-sample.md" "1"
n=$(git -C "$g/A" status --porcelain | wc -l); n=$((n))
check_eq "case3 A working tree untouched" "0" "$n"
check_eq "case3 A head unchanged" "$pre_head" "$(head_sha "$g/A")"
run "$g/A" bash "$SYNC" pull --remote r1; rc=$?
check_eq "case3 repeated pull still exits 1 (idempotent stop)" "1" "$rc"
note ""

# ------------------------------------------------ 情形 4 · 门禁拦推
note "== case 4 · gate refuses a push =="
new_group case4
g="$GROUP_DIR"
note "python writes docs/drill-guard-sample.md (fake key-like shapes built by concatenated pieces; not committed)"
"$PY" -I -X utf8 - "$g/A/docs/drill-guard-sample.md" <<'PY4'
import sys
marker = "-" * 5 + "BEGIN " + "DRILL" + " PRIVATE" + " KEY" + "-" * 5
sk = "sk-" + "d" * 24
path = sys.argv[1]
content = (
    "# 情形 4 · 门禁自测夹具\n"
    "本文件是自测夹具，下面两行是拼接构造的假样式，不是任何真实凭据。\n"
    + marker + "\n"
    + sk + "\n"
)
open(path, "w", encoding="utf-8", newline="\n").write(content)
PY4
run "$g/A" bash "$SYNC" push --remote r1; rc=$?
check_eq "case4 push refused with exit 1" "1" "$rc"
check_line "case4 gate printed file with privkey count" "drill-guard-sample.md	privkey	1" "1"
check_line "case4 gate printed file with skstring count" "drill-guard-sample.md	skstring	1" "1"
n=$(/usr/bin/grep -cE -- 'sk-d{10,}|BEGIN DRILL' "$LOG" || true); n=$((n))
check_eq "case4 gate printed no hit content" "0" "$n"
rm -f "$g/A/docs/drill-guard-sample.md"
note "fixture deleted; pushing again"
run "$g/A" bash "$SYNC" push --remote r1; rc=$?
check_eq "case4 push allowed after cleanup" "0" "$rc"
note ""

# ------------------------------------------------ 情形 5 · 当前分支不在远端
note "== case 5 · current branch has no same-name branch on the remote =="
new_group case5
g="$GROUP_DIR"
note "python writes docs/drill-case5-solo.md on B (new branch solo) and docs/drill-case5-main.md on A (main)"
git -C "$g/B" checkout -q -b solo
cat > "$g/B/docs/drill-case5-solo.md" <<'EOF5S'
# 情形 5 · solo 支独有夹具
solo 支断线期间写下的占位行。
EOF5S
run "$g/B" git add docs
run "$g/B" git commit -q -m "fixtures: solo-only file (case 5)"
cat > "$g/A/docs/drill-case5-main.md" <<'EOF5M'
# 情形 5 · main 侧新增夹具
main 支断线期间写下的占位行（远端独有）。
EOF5M
run "$g/A" git add docs
run "$g/A" git commit -q -m "fixtures: main-side only file (case 5)"
run "$g/A" bash "$SYNC" push --remote r1; rc=$?
check_eq "case5 A pushes main-side commit exits 0" "0" "$rc"
pre_head="$(head_sha "$g/B")"
run "$g/B" bash "$SYNC" pull --remote r1; rc=$?
check_eq "case5 pull of a missing branch exits 0" "0" "$rc"
check_contains "case5 missing-branch explanation printed" "has no branch named 'solo'" "1"
[ -f "$g/B/docs/drill-case5-main.md" ] && present=1 || present=0
check_eq "case5 no cross-branch graft (main-side file absent on solo)" "0" "$present"
check_eq "case5 solo head unchanged" "$pre_head" "$(head_sha "$g/B")"
note "solo history after the refused-graft pull (git log --oneline --graph):"
run "$g/B" git --no-pager log --oneline --graph
run "$g/B" bash "$SYNC" push --remote r1; rc=$?
check_eq "case5 first push of solo exits 0" "0" "$rc"
refs_out="$(git ls-remote --heads -- "$g/remote.git" "refs/heads/solo")"
note "ls-remote refs/heads/solo after the first push: $refs_out"
check_eq "case5 remote now carries refs/heads/solo" "1" "$(printf '%s\n' "$refs_out" | /usr/bin/grep -c 'refs/heads/solo')"
note ""

# ------------------------------------------------ 情形 5b · 修复前基线红证
if [ -n "$BASELINE" ]; then
  note "== case 5b · baseline (pre-fix) must graft: expected-red proof =="
  new_group case5b
  g="$GROUP_DIR"
  note "python writes docs/drill-case5b-solo.md on B (new branch solo) and docs/drill-case5b-main.md on A (main)"
  git -C "$g/B" checkout -q -b solo
  cat > "$g/B/docs/drill-case5b-solo.md" <<'EOF5BS'
# 情形 5b · solo 支独有夹具
solo 支断线期间写下的占位行。
EOF5BS
  run "$g/B" git add docs
  run "$g/B" git commit -q -m "fixtures: solo-only file (case 5b)"
  cat > "$g/A/docs/drill-case5b-main.md" <<'EOF5BM'
# 情形 5b · main 侧新增夹具
main 支断线期间写下的占位行（远端独有）。
EOF5BM
  run "$g/A" git add docs
  run "$g/A" git commit -q -m "fixtures: main-side only file (case 5b)"
  run "$g/A" bash "$SYNC" push --remote r1
  note "now the same scenario against the pre-fix baseline:"
  run "$g/B" bash "$BASELINE" pull --remote r1; rc=$?
  check_eq "case5b baseline pull exits 0 (silently rebases)" "0" "$rc"
  [ -f "$g/B/docs/drill-case5b-main.md" ] && present=1 || present=0
  if [ "$present" = "1" ]; then
    note "PASS: case5b RED-CONFIRMED (baseline grafted solo onto the remote default branch; the file from main is present on solo)"
    pass_count=$((pass_count+1))
  else
    note "FAIL: case5b red not reproduced (baseline did not graft; the baseline copy may not be the pre-fix one)"
    fail_count=$((fail_count+1))
  fi
  note "solo history under baseline (git log --oneline --graph):"
  run "$g/B" git --no-pager log --oneline --graph
  note ""
fi

# ------------------------------------------------ 情形 6 · 变基意外冲突
note "== case 6 · unexpected rebase conflict leaves the repo recoverable =="
new_group case6
g="$GROUP_DIR"
# 两端把同一文件改成两个不同新名：路径集合按文件名不相交，变基自身的
# 改名识别撞出 rename/rename 冲突（独立评审 T2b 构造）。
run "$g/A" git mv docs/drill-ledger-sample.md docs/drill-case6-aaa.md
run "$g/A" git commit -q -m "fixtures: side-a renames the ledger to aaa (case 6)"
run "$g/B" git mv docs/drill-ledger-sample.md docs/drill-case6-bbb.md
run "$g/B" git commit -q -m "fixtures: side-b renames the ledger to bbb (case 6)"
run "$g/B" bash "$SYNC" push --remote r1; rc=$?
check_eq "case6 B push exits 0" "0" "$rc"
pre_head="$(head_sha "$g/A")"
run "$g/A" bash "$SYNC" pull --remote r1; rc=$?
check_eq "case6 A pull exits 1 (unexpected conflict)" "1" "$rc"
check_contains "case6 defense message printed" "rebase stopped unexpectedly" "1"
check_contains "case6 mid-rebase hint printed" "repository is left mid-rebase" "1"
# git's wording, read in the C locale so the phrase below is found on any machine
st="$(LC_ALL=C git -C "$g/A" status 2>&1 || true)"
case "$st" in *"rebase in progress"*) mid=1 ;; *) mid=0 ;; esac
check_eq "case6 repository left mid-rebase (git status says rebase in progress)" "1" "$mid"
remote_head="$(git -C "$g/A" rev-parse FETCH_HEAD 2>/dev/null || true)"
check_eq "case6 HEAD moved onto the remote head during rebase" "$remote_head" "$(head_sha "$g/A")"
note "known behaviour while mid-rebase (documented, not asserted):"
run "$g/A" bash "$SYNC" pull --remote r1
note "restoring with git rebase --abort:"
git -C "$g/A" rebase --abort >/dev/null 2>&1
n=$(git -C "$g/A" status --porcelain | wc -l); n=$((n))
check_eq "case6 abort leaves a clean tree" "0" "$n"
check_eq "case6 abort restores the pre-pull head" "$pre_head" "$(head_sha "$g/A")"
[ -f "$g/A/docs/drill-case6-aaa.md" ] && aa=1 || aa=0
[ -f "$g/A/docs/drill-case6-bbb.md" ] && bb=1 || bb=0
check_eq "case6 abort keeps side-a rename and no side-b file" "1 0" "$aa $bb"
check_eq "case6 history still linear after abort" "0" "$(merges_count "$g/A")"
note ""

note "== totals: PASS=$pass_count FAIL=$fail_count =="
if [ "$fail_count" -gt 0 ]; then
  note "RESULT: FAIL"
else
  note "RESULT: ALL-PASS"
fi

# 日志整体经遮蔽后落到 stdout（真实家目录与临时目录路径不外泄）
mask < "$LOG"
safe_rm "$WORK" || true
[ "$fail_count" -gt 0 ] && exit 1
exit 0
