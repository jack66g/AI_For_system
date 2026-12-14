#!/bin/bash
# 2026-12-13, the acceptance lead's landing driver for ready-made commit
# sets (a directory whose sub-directories are complete commit sets:
# files.txt, tree/, tree.md5, message.txt). It stops at the first criterion
# that fails and touches the shared tree only through the commit tool.
#   bash land_sets.sh preview <sets dir> <level>...   check and preview, commit nothing
#   bash land_sets.sh commit  <sets dir> <level>...   the same, then commit each level
# Besides what land.sh checks for the tools round, this driver refuses:
#   - a cache file (__pycache__ or *.pyc) anywhere under tree/;
#   - a file under tree/ that files.txt does not list, or a listed file that is missing;
#   - a digest row that does not match the bytes it carries;
#   - an account-name hit anywhere under tree/ (the shape gate reads account
#     names in ASCII only, so the lead's own scan runs next to it).
# Run from anywhere.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
GUI="$(cd "$HERE/../../../.." && pwd)"
REPO="$GUI/../wt-gui-refresh"
LIB="$HERE/land_lib.py"
BATCH="$GUI/accept/mk/commit_batch.py"
CHECK="$GUI/../governance/fullcheck-20261213/fc02-tool/check_commits.py"
SCAN="$GUI/accept/_verify/lead-rulings-1213/scratch/blindspot_scan.py"
LOG="${LAND_LOG:-$HERE/land_sets.log}"

log() { printf '%s %s\n' "$(date '+%H:%M:%S')" "$*" | tee -a "$LOG"; }
stop() { log "STOP: $*"; exit 1; }
g() { git --no-optional-locks -C "$REPO" "$@"; }

MODE="${1:-}"; shift || stop "usage: preview|commit <sets dir> <level>..."
SETS="${1:-}"; shift || stop "usage: preview|commit <sets dir> <level>..."
case "$MODE" in preview|commit) ;; *) stop "unknown mode $MODE" ;; esac
[ -d "$SETS" ] || stop "no such sets directory: $SETS"
SETS="$(cd "$SETS" && pwd)"
[ "$#" -ge 1 ] || stop "no levels given"
PORCELAIN="$(g status --porcelain | wc -l)"
[ "$PORCELAIN" = 0 ] || stop "the shared tree is not clean ($PORCELAIN status lines)"
[ -z "$(g ls-files --others --exclude-standard | head -n 1)" ] || stop "the shared tree has untracked files"

one_level() {
	local lvl=$1 before after tree dir="$SETS/$1"
	log "== $lvl ($MODE): head $(g rev-parse HEAD | cut -c1-10)"
	for f in files.txt tree.md5 message.txt; do
		[ -s "$dir/$f" ] || stop "$lvl: missing or empty $f"
	done
	# the working copies of the three side files must be LF text without a BOM
	python -I -B -X utf8 -c "
import sys
for p in sys.argv[1:]:
    d = open(p, 'rb').read()
    if b'\r' in d or d.startswith(b'\xef\xbb\xbf') or not d.endswith(b'\n'):
        sys.exit('not LF text with a final line end: ' + p)
" "$dir/files.txt" "$dir/tree.md5" "$dir/message.txt" || stop "$lvl: a side file is not LF text"
	# files.txt against the folder: exactly the listed files, no cache files
	python -I -B -X utf8 - "$dir" <<'PY' || stop "$lvl: the file list and the folder differ, or a cache file is there"
import hashlib, io, os, sys
d = sys.argv[1]
listed = [l.strip() for l in io.open(os.path.join(d, 'files.txt'), encoding='utf-8') if l.strip()]
assert len(listed) == len(set(listed)), 'a path is listed twice'
on_disk = []
for folder, _dirs, names in os.walk(os.path.join(d, 'tree')):
    for name in names:
        full = os.path.join(folder, name)
        rel = os.path.relpath(full, os.path.join(d, 'tree')).replace(os.sep, '/')
        on_disk.append(rel)
        if '__pycache__' in rel.split('/') or rel.endswith('.pyc'):
            print('CACHE FILE UNDER tree/: ' + rel)
extra = sorted(set(on_disk) - set(listed)); missing = sorted(set(listed) - set(on_disk))
if extra: print('under tree/ but not listed: ' + ', '.join(extra[:10]))
if missing: print('listed but not under tree/: ' + ', '.join(missing[:10]))
sys.exit(1 if extra or missing else 0)
PY
	# digest rows recomputed from the bytes they carry
	python -I -B -X utf8 - "$dir" <<'PY' || stop "$lvl: a digest row does not match its bytes"
import hashlib, io, os, sys
d = sys.argv[1]
bad = 0; n = 0
for line in io.open(os.path.join(d, 'tree.md5'), encoding='utf-8'):
    if not line.strip():
        continue
    n += 1
    digest, path = line.split(None, 1); path = path.strip()
    data = open(os.path.join(d, 'tree', path.replace('/', os.sep)), 'rb').read()
    if hashlib.md5(data).hexdigest() != digest.strip():
        print('DIGEST MISMATCH: ' + path); bad += 1
    if b'\r' in data or data.startswith(b'\xef\xbb\xbf'):
        print('NOT LF OR HAS A BOM: ' + path); bad += 1
print('digest rows %d ; mismatches %d' % (n, bad))
sys.exit(1 if bad else 0)
PY
	# the account-name scan (the lead's own, independent of the shape gate)
	python -I -B -X utf8 "$SCAN" dir "$dir/tree" > "$dir.scan.log" 2>&1 || { cat "$dir.scan.log"; stop "$lvl: the account scan did not run"; }
	grep -q 'account=' "$dir.scan.log" && { grep 'account=' "$dir.scan.log" | cut -c1-120; stop "$lvl: an account-name hit under tree/"; }
	# the message checker, then the commit tool's own preview
	python -I -B -X utf8 "$CHECK" --message "$dir/message.txt" --changed "$dir/files.txt" --enforce > "$dir.check.log" 2>&1 \
		|| { tail -n 6 "$dir.check.log"; stop "$lvl: the commit checker did not pass"; }
	log "   files $(grep -c . "$dir/files.txt") ; $(grep -a -E 'fail=|register=' "$dir.check.log" | tail -n 1 | cut -c1-90)"
	before=$(g rev-parse HEAD)
	COMMIT_BASE="$before" python -I -B -X utf8 "$BATCH" "$REPO" "$SETS" preview "$lvl" > "$dir.preview.log" 2>&1 \
		|| { tail -n 8 "$dir.preview.log"; stop "$lvl: preview failed"; }
	tree="$(GIT_INDEX_FILE="$SETS/private-index" g write-tree)"
	python -I -B -X utf8 "$LIB" modes "$REPO" "$before" "$tree" "$dir/files.txt" > "$dir.modes.log" 2>&1 \
		|| { cat "$dir.modes.log"; stop "$lvl: a file mode is not as required"; }
	log "   preview: $(grep -a '^== ' "$dir.preview.log" | cut -c1-80) ; tree ${tree:0:10} ; $(tail -n 1 "$dir.modes.log")"
	[ "$MODE" = commit ] || return 0
	COMMIT_BASE="$before" python -I -B -X utf8 "$BATCH" "$REPO" "$SETS" commit "$lvl" > "$dir.commit.log" 2>&1 \
		|| { tail -n 12 "$dir.commit.log"; stop "$lvl: commit failed"; }
	grep -q "CONFLICT" "$dir.commit.log" && { tail -n 12 "$dir.commit.log"; stop "$lvl: a conflict line in the commit log"; }
	after=$(g rev-parse HEAD)
	python -I -B -X utf8 "$LIB" materialize "$REPO" "$after" "$dir" "$dir/files.txt" >> "$dir.commit.log" 2>&1 \
		|| { tail -n 8 "$dir.commit.log"; stop "$lvl: materializing the new files failed"; }
	python -I -B -X utf8 "$LIB" verify-commit "$REPO" "$before" "$dir/files.txt" > "$dir.verify.log" 2>&1 \
		|| { cat "$dir.verify.log"; stop "$lvl: the commit does not verify"; }
	log "   $(grep -a 'committed files' "$dir.commit.log" | tail -n 1 | sed 's/^ *//')"
	log "   $(head -n 1 "$dir.verify.log") ; $(tail -n 1 "$dir.verify.log")"
}

for l in "$@"; do one_level "$l"; done
log "done ($MODE): head $(g rev-parse HEAD | cut -c1-10) ; status lines $(g status --porcelain | wc -l)"
