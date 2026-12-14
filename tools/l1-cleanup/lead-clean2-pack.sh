# lead-clean2-pack.sh - reads the work trees, writes only under its own folder.
# The second part of the cleanup, step two: the files that would go with the
# trees and that no commit of the integration branch holds (the lists of
# lead-clean2-keep.sh) are packed, under x/<tree>/<path>, together with the
# status list and the head of every tree that is to be removed. The pack and
# its digest list go to the Windows side and are checked there before
# anything is removed; the digest list then lets l1_rm.sh (ARCHIVE_SUMS=)
# pass exactly these files.
# usage: bash lead-clean2-pack.sh <keep dir> <trees to keep, space separated>
# writes <keep dir>/keep-<n>.tar.gz, SHA256SUMS, files.txt, status/<tree>.{status,head}
set -u
K=${1:?keep dir}
shift
W=$HOME/aik-gui/wt
cd "$W" || exit 2
[ -s "$K/all.keep" ] || { echo "no $K/all.keep"; exit 2; }
mkdir -p "$K/status" || exit 2
names=$(for n in $(ls -d wt-*); do keep=0; for k in "$@"; do [ "$n" = "$k" ] && keep=1; done; [ "$keep" = 0 ] && echo "$n"; done)
n=0
for t in $names; do
	git -C "$W/$t" status --porcelain -uall > "$K/status/$t.status" || exit 2
	git -C "$t" rev-parse HEAD > "$K/status/$t.head" || exit 2
	n=$((n + 1))
done
echo "trees to be removed: $n (kept: $*)"
# the keep lines of these trees only
: > "$K/pack.keep"
while IFS= read -r line; do
	t=${line%%$'\t'*}
	for k in "$@"; do [ "$t" = "$k" ] && continue 2; done
	printf '%s\n' "$line" >> "$K/pack.keep"
done < "$K/all.keep"
awk -F'\t' '{print $3 "  x/" $1 "/" $2}' "$K/pack.keep" | sort -u > "$K/SHA256SUMS"
awk -F'\t' '{print $1 "/" $2}' "$K/pack.keep" > "$K/files.txt"
echo "files packed: $(wc -l < "$K/files.txt"), $(awk -F'\t' '{s += $4} END{print s}' "$K/pack.keep") bytes; digest lines: $(wc -l < "$K/SHA256SUMS")"
# every file is re-read by digest now: a file that changed since the count stops the pack
bad=0
while IFS=$'\t' read -r t p s z; do
	[ "$(sha256sum -- "$W/$t/$p" | cut -d' ' -f1)" = "$s" ] && [ "$(stat -c %s -- "$W/$t/$p")" = "$z" ] || { echo "CHANGED SINCE THE COUNT: $t/$p"; bad=$((bad + 1)); }
done < "$K/pack.keep"
[ "$bad" -eq 0 ] || { echo "$bad files changed; nothing packed"; exit 2; }
OUT=$K/pack.tar.gz
rm -f "$OUT"
nice -n 10 ionice -c3 tar czf "$OUT" --no-recursion --transform 's,^,x/,' -T "$K/files.txt" || { echo "PACK FAILED"; exit 2; }
( cd "$K/status" && tar czf "$K/status.tar.gz" --no-recursion --transform 's,^,x/,' -T <(ls) ) || { echo "STATUS PACK FAILED"; exit 2; }
echo "pack: $(stat -c %s "$OUT") bytes, sha256 $(sha256sum "$OUT" | cut -d' ' -f1)"
echo "status pack: $(stat -c %s "$K/status.tar.gz") bytes, sha256 $(sha256sum "$K/status.tar.gz" | cut -d' ' -f1)"
echo "SHA256SUMS: $(sha256sum "$K/SHA256SUMS" | cut -d' ' -f1)"
tar tzf "$OUT" | wc -l
