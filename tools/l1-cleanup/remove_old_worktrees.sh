#!/bin/bash
# 2026-12-14, the lead: remove the ten worktrees that predate this round on the
# build machine. None was touched after 2026-12-10. The five clean ones go
# directly (branches stay; the two detached heads are kept by refs/keep/*).
# The dirty ones were backed up first: the tracked changes as a patch and the
# untracked files as a tarball under the evidence directory, and that backup
# plus the four console evidence directories were pulled to Windows and read
# back file by file (132 files) before this script ran.
set -euo pipefail
B="$HOME/aik-gui/evidence-20261214/l1-cleanup"
EV="$HOME/aik-gui/evidence-20261214/l1-cleanup/worktree-backups"
test -s "$EV/wt-gui-refresh-1208.tracked.patch"
test -s "$EV/untracked/wt-gui-refresh-1208/untracked.tgz"
test -s "$B/../l1-cleanup/removal.txt" || true
DRIVER="$HOME/wt-gui-accept"

free_before=$(df -B1 --output=avail / | tail -n 1)
for w in wt-b7-frames wt-b7-login wt-con01-forensics wt-con01-w2 wt-con02-userns wt-con03-cred wt-con05-ops wt-docs-1202 wt-gui-accept wt-gui-refresh-1208; do
  p="$HOME/$w"
  [ -d "$p" ] || { echo "absent $w"; continue; }
  case "$p" in "$HOME"/wt-*) ;; *) echo "STOP unexpected path $w"; exit 1 ;; esac
  head=$(git -C "$p" rev-parse HEAD)
  br=$(git -C "$p" symbolic-ref --short -q HEAD || echo detached)
  reg=$(git -C "$DRIVER" worktree list --porcelain | grep -c "^worktree $p\$" || true)
  [ "$reg" = 1 ] || { echo "STOP $w is not a registered worktree"; exit 1; }
  size=$(du -sb "$p" | cut -f1)
  git -C "$DRIVER" worktree remove --force "$p"
  [ ! -e "$p" ] || { echo "STOP $w still there"; exit 1; }
  printf '%s\t%s\t%s\t%s\n' "$w" "$head" "$br" "$size" >> "$B/removed-worktrees.tsv"
  echo "removed $w ($br ${head:0:10}, $size bytes)"
done
free_after=$(df -B1 --output=avail / | tail -n 1)
echo "$(date '+%Y-%m-%d %H:%M:%S') removed 10 old worktrees; free before $free_before after $free_after" >> "$B/removal.txt"
echo "free bytes: $free_before -> $free_after"
