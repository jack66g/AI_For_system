#!/bin/bash
# place_and_commit.sh - self-review with the new manifest inside the tree,
# then the rehearsal commit (detached HEAD, no branch name), then the GREEN
# readings after the commit. Run inside the checkout AFTER gen_manifest.sh.
set -u
export LC_ALL=C
WT=$(git rev-parse --show-toplevel) || exit 2
T=$HOME/aik-gui/tmp/manireh
cd "$WT" || exit 2

echo "== place the new manifest into the tree (the only file this step changes)"
cp "$T/MANIFEST.new" MANIFEST.sha256
git status --porcelain -uall

echo "== GREEN: sha256sum -c on the new manifest, before the commit"
sha256sum -c MANIFEST.sha256 2>"$T/green-pre-stderr.txt" | awk '/: OK$/{ok++} /: FAILED$/{fail++} END{printf "sha256sum -c (pre-commit): OK %d, FAILED %d\n", ok+0, fail+0}'
printf 'stderr lines: %s\n' "$(wc -l < "$T/green-pre-stderr.txt")"

echo "== missing/extra row accounting, regular-blob reading (symlinks excluded)"
git ls-files -s | awk '$1=="100644" || $1=="100755" {print $4}' | grep -v -x 'MANIFEST.sha256' | sort > "$T/want-rows.txt"
sed -n 's/^.*  //p' MANIFEST.sha256 | sort > "$T/have-rows.txt"
printf 'commit has, manifest lacks : %s (expect 0)\n' "$(comm -23 "$T/want-rows.txt" "$T/have-rows.txt" | wc -l)"
printf 'manifest lists, commit has not: %s (expect 0)\n' "$(comm -13 "$T/want-rows.txt" "$T/have-rows.txt" | wc -l)"
printf 'manifest lines             : %s (expect 2172)\n' "$(wc -l < "$T/have-rows.txt")"

echo "== the rehearsal commit (detached, fake identity on the command line only)"
git add MANIFEST.sha256
git -c user.name=manireh -c user.email=manireh@invalid commit --no-verify -m 'build: rehearse refreshing MANIFEST.sha256' | head -n 2
echo "REHEARSAL-COMMIT $(git rev-parse HEAD)"
printf 'porcelain lines after commit: %s (expect 0)\n' "$(git status --porcelain -uall | wc -l)"
printf 'HEAD parent: %s\n' "$(git rev-parse --short HEAD~1)"

echo "== GREEN after the commit: both readings"
sha256sum -c MANIFEST.sha256 2>"$T/green-post-stderr.txt" | awk '/: OK$/{ok++} /: FAILED$/{fail++} END{printf "sha256sum -c (post-commit): OK %d, FAILED %d\n", ok+0, fail+0}'
printf 'stderr lines: %s\n' "$(wc -l < "$T/green-post-stderr.txt")"
python3 "$T/manifest_audit.py" . HEAD
printf 'diff HEAD vs parent, names only:\n'
git diff-tree -r --name-only --no-commit-id HEAD
