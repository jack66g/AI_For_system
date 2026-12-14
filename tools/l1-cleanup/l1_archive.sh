#!/bin/bash
# Acceptance lead: the files the per-file reconciliation found nowhere else
# (accept/l1-cleanup/dirty/unique/unique-files.tsv), copied into one place
# before the trees that hold them go. Every file is checked against the
# git blob id the list names; the copies, their sums and the verdicts stay
# under the out directory. Nothing is removed here.
# usage (on the build machine): l1_archive.sh <list tsv> <out dir>
set -u
LIST=${1:?list tsv}
OUT=${2:?out dir}
W=$HOME/aik-gui/wt
mkdir -p "$OUT/x" || exit 2
: > "$OUT/verdict.tsv"
: > "$OUT/SHA256SUMS"
n=0; ok=0; changed=0; missing=0
while IFS=$'\t' read -r tree path status sha size mtime committed heads; do
	case "$tree" in ''|tree) continue ;; esac
	n=$((n + 1))
	src=$W/$tree/$path
	if [ ! -f "$src" ]; then
		missing=$((missing + 1))
		printf 'MISSING\t%s\t%s\t%s\n' "$tree" "$path" "$sha" >> "$OUT/verdict.tsv"
		continue
	fi
	h=$(git hash-object --no-filters "$src" 2>/dev/null)
	if [ "$h" = "$sha" ]; then
		ok=$((ok + 1)); v=SAME
	else
		changed=$((changed + 1)); v=CHANGED
	fi
	dst=$OUT/x/$tree/$path
	mkdir -p "${dst%/*}" || exit 2
	cp -p "$src" "$dst" || exit 2
	( cd "$OUT" && sha256sum "x/$tree/$path" ) >> "$OUT/SHA256SUMS"
	printf '%s\t%s\t%s\t%s\t%s\n' "$v" "$tree" "$path" "$sha" "$h" >> "$OUT/verdict.tsv"
done < "$LIST"
( cd "$OUT" && LC_ALL=C sort -o SHA256SUMS SHA256SUMS )
tar -cf "$OUT/../$(basename "$OUT").tar" -C "$OUT" x verdict.tsv SHA256SUMS
echo "listed $n: same as the list $ok, changed since the list $changed, missing $missing"
echo "copies: $(wc -l < "$OUT/SHA256SUMS") files, $(du -sh "$OUT/x" | cut -f1)"
( cd "$OUT/.." && sha256sum "$(basename "$OUT").tar" )
echo "distinct contents: $(awk -F'\t' '{print $4}' "$OUT/verdict.tsv" | sort -u | wc -l); distinct paths: $(awk -F'\t' '{print $3}' "$OUT/verdict.tsv" | sort -u | wc -l)"
