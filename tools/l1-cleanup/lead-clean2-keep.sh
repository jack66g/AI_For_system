# lead-clean2-keep.sh - read only. The second part of the cleanup, step one.
# For every work tree named on the command line: each file git status lists
# (changed or untracked, not ignored) gets its blob id, and when no commit of
# the integration branch holds that id the file is written to
# <out dir>/<tree>.keep as  tree<TAB>path<TAB>sha256<TAB>size . These are the
# bytes that would go with the tree and that no commit holds: they are copied
# to the Windows side before anything is removed (lead-clean2-pack.sh).
# A tree whose head is not an ancestor of the integration branch is said so.
# usage: bash lead-clean2-keep.sh <out dir> <tree name>...
set -u
OUT=${1:?out dir}
shift
COMMON=$(git -C "$HOME/wt-gui-accept" rev-parse --git-common-dir 2>/dev/null)
case "$COMMON" in /*) ;; *) COMMON=$HOME/wt-gui-accept/$COMMON ;; esac
mkdir -p "$OUT" || exit 2
BLOBS=$(mktemp "$OUT/blobs.XXXXXX") || exit 2
git --git-dir="$COMMON" rev-list --objects gui-refresh-accept 2>/dev/null | awk '{print $1}' | LC_ALL=C sort -u > "$BLOBS"
echo "=== $(date '+%F %T') integration branch gui-refresh-accept = $(git -C "$HOME/wt-gui-accept" rev-parse --short gui-refresh-accept), $(wc -l < "$BLOBS") objects held"
tk=0; tb=0
for name in "$@"; do
	t=$HOME/aik-gui/wt/$name
	[ -d "$t" ] || { echo "$name ABSENT"; continue; }
	git -C "$t" rev-parse -q --verify HEAD >/dev/null 2>&1 || { echo "$name NO HEAD"; continue; }
	git -C "$t" merge-base --is-ancestor HEAD gui-refresh-accept 2>/dev/null || echo "$name: HEAD $(git -C "$t" rev-parse --short HEAD) IS NOT IN THE HISTORY OF THE INTEGRATION BRANCH"
	n=0; k=0; kb=0
	: > "$OUT/$name.keep"
	while IFS= read -r line; do
		p=${line:3}
		p=${p#\"}; p=${p%\"}
		[ -n "$p" ] || continue
		[ -f "$t/$p" ] && [ ! -L "$t/$p" ] || continue
		n=$((n + 1))
		h=$(git hash-object --no-filters "$t/$p" 2>/dev/null) || { echo "$name: not hashed: $p"; continue; }
		grep -q -x "$h" "$BLOBS" && continue
		s=$(stat -c %s "$t/$p") || continue
		printf '%s\t%s\t%s\t%s\n' "$name" "$p" "$(sha256sum "$t/$p" | cut -d' ' -f1)" "$s" >> "$OUT/$name.keep"
		k=$((k + 1)); kb=$((kb + s))
	done < <(git -C "$t" status --porcelain -uall 2>/dev/null)
	tk=$((tk + k)); tb=$((tb + kb))
	printf '%-14s head %s  listed %3d  not held by a commit %3d  %9d bytes\n' "$name" "$(git -C "$t" rev-parse --short HEAD)" "$n" "$k" "$kb"
done
rm -f "$BLOBS"
echo "=== $(date '+%F %T') end: $tk files not held by a commit, $tb bytes; lists in $OUT/<tree>.keep"
