#!/bin/bash
# gen_manifest.sh - generate the new MANIFEST.sha256 OUTSIDE the tree
# (~/aik-gui/tmp/manireh/MANIFEST.new), verify its form, and dry-check it
# against the clean d0ea763 worktree BEFORE touching the tree.
#口径: regular blobs only (index mode 100644/100755) minus MANIFEST.sha256
# itself - symlinks (120000) are NOT covered, same as the current manifest.
set -u
export LC_ALL=C
WT=$(git rev-parse --show-toplevel) || exit 2
T=$HOME/aik-gui/tmp/manireh
mkdir -p "$T"
cd "$WT" || exit 2

echo "== corrected symlink-row check: set intersection (exact)"
comm -12 <(sort "$T/symlinks.txt") "$T/manifest-rows.txt" > "$T/symlink-in-manifest.txt"
printf 'symlink paths that really have a manifest row: %s\n' "$(wc -l < "$T/symlink-in-manifest.txt")"

echo "== ordering, corrected: manifest rows vs ls-files filtered to the same set"
LC_ALL=C comm -12 "$T/all-rows.txt" "$T/manifest-rows.txt" > "$T/common.txt"
grep -F -x -f "$T/common.txt" "$T/lsfiles-minus-manifest.txt" > /dev/null 2>&1 || true
git ls-files | grep -v -x 'MANIFEST.sha256' | LC_ALL=C grep -F -x -f "$T/common.txt" > "$T/lsfiles-common.txt" 2>/dev/null || git ls-files | LC_ALL=C grep -F -x -f "$T/common.txt" | grep -v -x 'MANIFEST.sha256' > "$T/lsfiles-common.txt"
if diff -q "$T/manifest-rows-raw.txt" "$T/lsfiles-common.txt" >/dev/null; then
    echo "IDENTICAL: the current manifest rows appear in the git ls-files order"
else
    echo "DIFFERS; first 10:"
    diff "$T/lsfiles-common.txt" "$T/manifest-rows-raw.txt" | head -n 10
fi

echo "== guard: paths starting with '-' (would be eaten as options by sha256sum)"
printf "paths starting with '-': %s\n" "$(git ls-files | grep -c '^-' || true)"

echo "== GENERATE (outside the tree)"
# NOTE: do not use awk printf "%s\0" to emit NUL separators - the awk on this
# machine is mawk, which does not honour \0 in printf (all paths got joined
# into one argument, 2026-12-13). awk prints LF-separated lines, tr converts.
git ls-files -s | awk '$1=="100644" || $1=="100755" {print $4}' | grep -v -x 'MANIFEST.sha256' | tr '\n' '\0' | xargs -0 sha256sum -- > "$T/MANIFEST.new" && echo GEN-OK || echo GEN-FAILED

echo "== form checks"
printf 'lines                        : %s (expect 2172 = 2173 regular blobs - MANIFEST.sha256 itself)\n' "$(wc -l < "$T/MANIFEST.new")"
printf 'rows naming MANIFEST.sha256  : %s (expect 0; the path is the LAST field, so anchor the tail)\n' "$(grep -c '  MANIFEST.sha256$' "$T/MANIFEST.new" || true)"
printf 'rows not <digest>##<path>    : %s (expect 0; ## = exactly two spaces)\n' "$(awk -F'  ' 'NF!=2 {bad++} END{print bad+0}' "$T/MANIFEST.new")"
printf 'non-hex digests              : %s (expect 0)\n' "$(awk '{d=substr($0,1,64)} substr($0,65,2)!="  " || d ~ /[^0-9a-f]/ {bad++} END{print bad+0}' "$T/MANIFEST.new")"
printf 'CR bytes                     : %s (expect 0)\n' "$(tr -cd '\r' < "$T/MANIFEST.new" | wc -c)"
printf 'first 3 bytes (hex)          : %s (expect NOT ef bb bf)\n' "$(head -c 3 "$T/MANIFEST.new" | od -An -tx1 | tr -d ' \n')"
printf 'last byte (hex)              : %s (expect 0a)\n' "$(tail -c 1 "$T/MANIFEST.new" | od -An -tx1 | tr -d ' \n')"
printf 'sha256 of MANIFEST.new       : %s\n' "$(sha256sum "$T/MANIFEST.new" | cut -d' ' -f1)"

echo "== DRY CHECK before touching the tree: verify the clean d0ea763 worktree against MANIFEST.new"
sha256sum -c "$T/MANIFEST.new" 2>"$T/dry-stderr.txt" | awk '/: OK$/{ok++} /: FAILED$/{fail++} END{printf "sha256sum -c (dry, vs worktree): OK %d, FAILED %d (expect OK 2172 FAILED 0)\n", ok+0, fail+0}'
printf 'stderr lines: %s\n' "$(wc -l < "$T/dry-stderr.txt")"
head -n 5 "$T/dry-stderr.txt"
