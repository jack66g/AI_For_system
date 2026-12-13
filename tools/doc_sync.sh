#!/usr/bin/env bash
# GOV-03 文档同步通道脚本（随源码仓 tools/ 落仓，两端同款）。
# 使用条件：必须在仓根目录运行——门禁命令串与被扫根 docs/ 都按仓根
#   相对路径解释（2026-12-13 裁决 §18 第 2 条）。
# 用法:
#   doc_sync.sh pull  --remote <name> [--dry-run]
#   doc_sync.sh push  --remote <name> [--dry-run]
#   doc_sync.sh status --remote <name>
#   远端别名必须显式给出，本脚本不设缺省远端、不写死任何别名
#   （2026-12-13 裁决 §11：工作区旧脚本的缺省远端写死，不导入）。
# 连接参数全部经环境变量，本脚本不写死任何地址、用户名、主机名、URL：
#   AIK_SYNC_REMOTE_<NAME>_URL   远端别名对应的 URL；NAME 是别名的大写
#                                形式、连字符换成下划线（例: 别名 ab-cd
#                                对应 AIK_SYNC_REMOTE_AB_CD_URL）。未设
#                                该变量时退回同名 git remote 的地址。
#   AIK_SYNC_SSH_KEY             可选：该远端用的私钥路径（本版未接）。
#   AIK_SYNC_GATE                可选：门禁命令串（不是脚本路径），在仓根
#                                运行；缺省为
#                                python -I -X utf8 tools/doc_gate.py --root docs
#                                命令串按空格分词执行，不支持含空格或
#                                引号的参数。
# 规则（plan.md §3/§4；分叉处理按 2026-12-13 裁决 §18 第 1 条订正）:
#   pull = 只取远端 refs/heads/<当前分支> 这一个引用 + merge --ff-only
#     起步；远端没有同名分支时按「已是最新」返回 0（新仓首次推送的
#     情形）。快进不上（两端各有新提交）时:
#     - 两端自分叉点起的改动路径集合不相交 -> 把本地未推的提交变基到
#       远端头之后（历史保持直线、不出合并提交，已推出去的不动）；
#     - 路径集合相交 -> 停在动手之前，打印两边都改过的路径清单，
#       不自动合并；
#     - 动手（变基或任何改写）之前工作树必须干净。
#     注意：路径集合按文件名判定，纯改名只列新名——改名与对端改内容
#     撞上的情形靠变基自身的改名识别兜住内容（真撞 rename/rename 由
#     防御分支接住，仓留变基中途，git rebase --abort 可复原）。
#   push = 门禁命中 0 才放行 -> 先 pull（含上述分叉处理）-> 再 push；
#     不许 push -f，不许绕门禁推。
#   status = 对工作树只读，但会真的 fetch 远端当前分支的引用（更新
#     FETCH_HEAD 与对象库）；显示两端头、落后/领先几笔、docs/ 两端
#     各自分叉点起的差异路径。
set -euo pipefail

say() { printf '[doc_sync] %s\n' "$1"; }

usage() { grep -E '^#   doc_sync' "$0" >&2 || true; exit 2; }

mode="${1:-}"; case "$mode" in pull|push|status) ;; *) usage ;; esac
shift || true
remote=""; dry=0
while [ $# -gt 0 ]; do
  case "$1" in
    --remote) [ $# -ge 2 ] || usage; remote="$2"; shift 2 ;;
    --dry-run) dry=1; shift ;;
    *) usage ;;
  esac
done
[ -n "$remote" ] || usage
case "$remote" in
  *[!A-Za-z0-9_-]*) echo "invalid remote name: $remote" >&2; exit 2 ;;
esac

# 必须在仓根运行：不在仓根时门禁命令串与 --root docs 的相对解释都不可靠
prefix="$(git rev-parse --show-prefix 2>/dev/null)" || {
  echo "not inside a git repository" >&2; exit 2; }
if [ -n "$prefix" ]; then
  echo "run from the repository root, not under: $prefix" >&2
  exit 2
fi

url_var="AIK_SYNC_REMOTE_$(printf '%s' "$remote" | tr '[:lower:]-' '[:upper:]_')_URL"
url="${!url_var:-}"
if [ -n "$url" ]; then
  remote_spec="$url"
else
  git remote get-url "$remote" >/dev/null 2>&1 || {
    echo "no url for remote '$remote' (set $url_var or add a git remote)" >&2
    exit 2; }
  remote_spec="$remote"
fi

# 当前分支是 pull/push/status 的对支依据（git >= 2.22 的 --show-current）
branch="$(git branch --show-current)"
case "$mode" in
  pull|push)
    [ -n "$branch" ] || {
      echo "not on a branch; $mode needs a current branch" >&2
      exit 1; } ;;
esac

ff_pull() {
  if [ "$dry" = 1 ]; then
    say "dry-run: would fetch refs/heads/$branch from $remote"
  else
    say "fetch $remote (refs/heads/$branch)"
  fi
  # 只认远端 refs/heads/<当前分支> 这一个引用：按 URL 拉取且不给引用
  # 规格时，git 只取远端缺省分支写进 FETCH_HEAD——本地分支会被静默
  # 嫁接到别的支上（2026-12-13 独立评审必须修 1）。远端没有同名分支
  # 按「已是最新」返回 0（新仓首次推送的情形）。
  remote_sha="$(git ls-remote --heads -- "$remote_spec" "refs/heads/$branch" 2>/dev/null)" || {
    say "cannot reach remote '$remote'; pull aborted"
    exit 1
  }
  if [ -z "$remote_sha" ]; then
    say "remote '$remote' has no branch named '$branch'; treating pull as already up to date"
    return 0
  fi
  if [ "$dry" = 1 ]; then
    # 干跑不 fetch：用本地缓存的上次 FETCH_HEAD 估算；缓存缺失就明说
    # 估算不了，不误报空远端。
    if ! git rev-parse -q --verify FETCH_HEAD >/dev/null 2>&1; then
      say "dry-run: no locally cached FETCH_HEAD; run without --dry-run to fetch refs/heads/$branch first"
      return 0
    fi
    say "dry-run: estimating against locally cached FETCH_HEAD; a real fetch may move the remote head"
  else
    # 先清掉上一次 fetch 留下的 FETCH_HEAD，避免旧值干扰
    rm -f "$(git rev-parse --git-path FETCH_HEAD)"
    git fetch -- "$remote_spec" "refs/heads/$branch"
  fi
  if ! git rev-parse -q --verify FETCH_HEAD >/dev/null 2>&1; then
    say "could not resolve FETCH_HEAD after fetch; pull aborted"
    exit 1
  fi
  base="$(git merge-base HEAD FETCH_HEAD 2>/dev/null || true)"
  if [ -z "$base" ]; then
    say "no common ancestor between HEAD and remote head; stopping before any rewrite"
    exit 1
  fi
  ahead="$(git rev-list --count "$base..HEAD")"
  behind="$(git rev-list --count "$base..FETCH_HEAD")"
  say "ahead $ahead commit(s), behind $behind commit(s)"
  if [ "$behind" -eq 0 ]; then
    say "already up to date"
    return 0
  fi
  if [ "$ahead" -eq 0 ]; then
    if [ "$dry" = 1 ]; then
      say "dry-run: would fast-forward to remote head"
      return 0
    fi
    if git merge --ff-only FETCH_HEAD; then
      say "fast-forwarded"
    else
      say "fast-forward failed; stopping before merge"
      exit 1
    fi
    return 0
  fi
  # 分叉（两端各有新提交）。改写之前工作树必须干净（裁决 §18 第 1 条 a）。
  dirty="$(git status --porcelain)"
  if [ -n "$dirty" ]; then
    say "working tree not clean; refusing to rewrite local commits. Uncommitted paths:"
    printf '%s\n' "$dirty"
    exit 1
  fi
  local_paths="$(git diff --name-only "$base" HEAD)"
  remote_paths="$(git diff --name-only "$base" FETCH_HEAD)"
  both=""
  if [ -n "$local_paths" ] && [ -n "$remote_paths" ]; then
    both="$(printf '%s\n' "$local_paths" | LC_ALL=C sort | comm -12 - \
      <(printf '%s\n' "$remote_paths" | LC_ALL=C sort))"
  fi
  if [ -n "$both" ]; then
    say "diverged and both sides touched the same paths; stopping before any rewrite. Paths touched on both sides:"
    printf '%s\n' "$both"
    say "resolve by hand: save local commits as patches, reset to the fork point, fast-forward, re-apply with the outcome written into one commit"
    exit 1
  fi
  say "diverged with disjoint path sets; rebasing unpushed local commits onto remote head"
  if [ "$dry" = 1 ]; then
    say "dry-run: would rebase onto remote head"
    return 0
  fi
  if ! git rebase FETCH_HEAD; then
    say "rebase stopped unexpectedly; the repository is left mid-rebase"
    say "resolve by hand, or run git rebase --abort to restore the pre-pull state"
    exit 1
  fi
  say "rebased; the next push carries both sides onto the remote"
}

gate() {
  gate_cmd="${AIK_SYNC_GATE:-python -I -X utf8 tools/doc_gate.py --root docs}"
  # 命令串由环境变量给出，shell 不展开其中的波浪号；首词以 ~ 开头时在
  # 这里显式展开（家目录不出现在任何文件里）。
  gate_head="${gate_cmd%% *}"; gate_rest=""
  case "$gate_cmd" in *" "*) gate_rest="${gate_cmd#* }" ;; esac
  case "$gate_head" in
    "~"*) gate_head="${gate_head/#\~/${HOME:-}}" ;;
  esac
  gate_cmd="$gate_head"
  [ -z "$gate_rest" ] || gate_cmd="$gate_cmd $gate_rest"
  masked="$gate_cmd"
  if [ -n "${HOME:-}" ]; then masked="${gate_cmd//${HOME:-}/\~}"; fi
  say "gate: $masked"
  if [ "$dry" != 1 ]; then
    $gate_cmd || { say "gate non-zero: push refused"; exit 1; }
  fi
}

status_flow() {
  say "head: $(git log --oneline -1)"
  say "remote: $remote"
  if [ -z "$branch" ]; then
    say "not on a branch; remote-side status unavailable"
    return 0
  fi
  remote_sha="$(git ls-remote --heads -- "$remote_spec" "refs/heads/$branch" 2>/dev/null)" || {
    say "cannot reach remote '$remote'; remote-side status unavailable"
    return 0
  }
  if [ -z "$remote_sha" ]; then
    say "remote '$remote' has no branch named '$branch'; nothing to compare"
    return 0
  fi
  # status 对工作树只读，但会真的 fetch 当前分支的引用
  # （更新 FETCH_HEAD 与对象库）。
  rm -f "$(git rev-parse --git-path FETCH_HEAD)"
  git fetch -- "$remote_spec" "refs/heads/$branch" >/dev/null 2>&1 || {
    say "fetch failed; remote-side status unavailable"
    return 0
  }
  base="$(git merge-base HEAD FETCH_HEAD 2>/dev/null || true)"
  if [ -n "$base" ]; then
    say "ahead $(git rev-list --count "$base..HEAD") commit(s), behind $(git rev-list --count "$base..FETCH_HEAD") commit(s)"
    say "docs/ changed locally since the fork point:"
    git diff --name-status "$base" HEAD -- docs/ | head -40 || true
    say "docs/ changed on remote since the fork point:"
    git diff --name-status "$base" FETCH_HEAD -- docs/ | head -40 || true
  else
    say "no common ancestor with remote refs/heads/$branch"
  fi
}

push_flow() {
  gate
  ff_pull
  if [ "$dry" = 1 ]; then
    say "dry-run: would push HEAD to $remote as refs/heads/$branch"
    exit 0
  fi
  git push -- "$remote_spec" "HEAD:refs/heads/$branch"
  say "pushed"
}

case "$mode" in
  status) status_flow ;;
  pull)   ff_pull ;;
  push)   push_flow ;;
esac
