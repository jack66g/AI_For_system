#!/usr/bin/env bash
# One landing package out of frozen delivery directories, for a round that
# changes only documents and tools (the acceptance lead's own tool; run from
# work/gui-refresh).
#   bash accept/_verify/lead-gov-landing/build_pkg.sh <out name> <tag> <base commit> <frozen delivery dir>...
# <out name> goes under accept/_stage/ and must start with gov-; it and
# accept/_stage/<tag>.tar must not exist yet.
# The package is the deliveries laid over one another plus the top-level file
# list of the tree as it will stand (the base blobs with the deliveries over
# them), so that the list can be committed last, as its own commit.
set -euo pipefail
OUT="$1"; TAG="$2"; BASE="$3"; shift 3
DIRS=("$@")
case "$OUT" in gov-*) ;; *) echo "refusing: out name must start with gov-" >&2; exit 2 ;; esac
[ "${#DIRS[@]}" -ge 1 ] || { echo "refusing: no delivery given" >&2; exit 2; }
OUTDIR="accept/_stage/$OUT"
TAR="accept/_stage/$TAG.tar"
[ -e "$OUTDIR" ] && { echo "refusing: $OUTDIR exists" >&2; exit 2; }
[ -e "$TAR" ] && { echo "refusing: $TAR exists" >&2; exit 2; }
for d in "${DIRS[@]}"; do
  [ -f "$d/changes.md5" ] && [ -d "$d/tree" ] || { echo "refusing: $d is not a delivery directory" >&2; exit 2; }
  [ -e "$d/tree/MANIFEST.sha256" ] && { echo "refusing: $d carries MANIFEST.sha256 (the list is made here)" >&2; exit 2; }
done
git --no-optional-locks -C ../wt-gui-refresh cat-file -e "$BASE^{commit}"
mkdir -p "$OUTDIR"
date '+start %H:%M:%S'

python -I -X utf8 accept/mk/mk_combine.py "$OUTDIR" "${DIRS[@]}"
awk '!/^#/ && NF==3 {print $1"  "$3}' "$OUTDIR/combined.md5" > "$OUTDIR/changes.md5"
BEFORE=$(wc -l < "$OUTDIR/changes.md5")

GUI="$(pwd)"
( cd ../.. && python -I -X utf8 work/gui-refresh/accept/_verify/lead-manifest-local/mk_manifest_local.py \
    work/wt-gui-refresh "$BASE" "$GUI/$OUTDIR/tree/MANIFEST.sha256" "$GUI/$OUTDIR/tree" )
md5sum "$OUTDIR/tree/MANIFEST.sha256" | awk '{print $1"  MANIFEST.sha256"}' >> "$OUTDIR/changes.md5"
AFTER=$(wc -l < "$OUTDIR/changes.md5")
echo "changes: $BEFORE files + 1 list = $AFTER ; list entries $(wc -l < "$OUTDIR/tree/MANIFEST.sha256")"
[ "$AFTER" -eq "$((BEFORE + 1))" ] || { echo "refusing: changes.md5 has $AFTER rows" >&2; exit 2; }

python -I -X utf8 - "$OUTDIR" <<'PY'
import hashlib, os, sys
out = sys.argv[1]
rows = [l.split(None, 1) for l in open(os.path.join(out, 'changes.md5'), encoding='utf-8') if l.strip()]
bad = 0
for digest, path in rows:
    path = path.strip()
    f = os.path.join(out, 'tree', path)
    if not os.path.isfile(f) or hashlib.md5(open(f, 'rb').read()).hexdigest() != digest:
        print('BAD ROW', path); bad += 1
    data = open(f, 'rb').read()
    if b'\0' not in data[:8192]:
        assert b'\r' not in data and data.endswith(b'\n') and not data.startswith(b'\xef\xbb\xbf'), ('not clean LF text', path)
under = sum(len(names) for _r, _d, names in os.walk(os.path.join(out, 'tree')))
print('changes rows %d ; files under tree/ %d ; bad rows %d' % (len(rows), under, bad))
sys.exit(1 if bad or under != len(rows) else 0)
PY

python -I -X utf8 accept/mk/mk_stage.py "$OUTDIR" "$TAG" "$TAR"
sha256sum "$TAR" | awk '{print "tar sha256 " $1}'
wc -c < "$TAR" | awk '{print "tar bytes   " $1}'
tar -tf "$TAR" | wc -l | awk '{print "tar members " $1}'
date '+end   %H:%M:%S'
