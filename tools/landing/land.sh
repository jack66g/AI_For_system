#!/bin/bash
# 2026-12-13, the acceptance lead's landing driver for the tools round: it
# follows the round's landing runbook (accept/tools2-prep/landing-runbook.md)
# one group at a time and stops at the first criterion that fails.
#   bash land.sh preview <组名>...    assemble the group's file set, put its
#                                   message in place, preview against the
#                                   shared tree, check modes, run the commit
#                                   checker. Nothing is committed.
#   bash land.sh commit  <组名>...   the same, then the commit; new files are
#                                   written into the working tree with the
#                                   committed bytes; then the head, the
#                                   changed paths and the status are checked.
#   bash land.sh manifest           the file list as its own commit, from the
#                                   final-state list of the gated package.
# Run from anywhere. The shared tree is touched only through these steps.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
GUI="$(cd "$HERE/../../../.." && pwd)"
REPO="$GUI/../wt-gui-refresh"
RESCUE="$(cd "$GUI/../.." && pwd)"
PREP="$GUI/accept/tools2-prep"
SETS="$GUI/accept/commits-tools2"
LIB="$HERE/land_lib.py"
BATCH="$GUI/accept/mk/commit_batch.py"
CHECK="$GUI/../governance/fullcheck-20261213/fc02-tool/check_commits.py"
PACKAGE_LIST="$GUI/accept/_stage/gov-tools2-20261213/tree/MANIFEST.sha256"
LOG="$HERE/land.log"
mkdir -p "$SETS"

log() { printf '%s %s\n' "$(date '+%H:%M:%S')" "$*" | tee -a "$LOG"; }
stop() { log "STOP: $*"; exit 1; }
g() { git --no-optional-locks -C "$REPO" "$@"; }
head_sha() { g rev-parse HEAD; }
group_rows() { awk -F'\t' -v g="$1" '$2==g && NF>=4 {n++} END{print n+0}' "$PREP/groups.tsv"; }

MODE="${1:-}"; shift || stop "usage: preview|commit <组名>... | manifest"
case "$MODE" in preview|commit|manifest) ;; *) stop "unknown mode $MODE" ;; esac
PORCELAIN="$(g status --porcelain | wc -l)"
[ "$PORCELAIN" = 0 ] || stop "the shared tree is not clean ($PORCELAIN status lines)"

one_group() {
	local grp=$1 before after tree
	log "== $grp ($MODE): head $(head_sha | cut -c1-10)"
	rm -rf "$SETS/$grp"
	local want
	want=$(group_rows "$grp")
	[ "$want" -ge 1 ] || stop "no rows for $grp in groups.tsv"
	( cd "$PREP" && python -I -X utf8 mk_commit_group.py groups.tsv "$grp" "$SETS/$grp" ) > "$SETS/$grp.assemble.log" 2>&1 \
		|| { tail -n 5 "$SETS/$grp.assemble.log"; stop "assembly failed: $grp"; }
	grep -q "FAIL" "$SETS/$grp.assemble.log" && { tail -n 5 "$SETS/$grp.assemble.log"; stop "assembly reports FAIL: $grp"; }
	local got
	got=$(grep -c . "$SETS/$grp/files.txt")
	log "   assembled $got files (rows in the table: $want)"
	[ "$got" = "$want" ] || stop "assembled $got files, the table has $want rows: $grp"
	cp "$PREP/messages/$grp.txt" "$SETS/$grp/message.txt"
	grep -q '{{' "$SETS/$grp/message.txt" && stop "a placeholder is left in the message of $grp"
	python -I -X utf8 "$CHECK" --message "$SETS/$grp/message.txt" --changed "$SETS/$grp/files.txt" --enforce > "$SETS/$grp.check.log" 2>&1 \
		|| { tail -n 6 "$SETS/$grp.check.log"; stop "the commit checker did not pass for $grp"; }
	log "   checker: $(grep -a -E 'fail=|register=' "$SETS/$grp.check.log" | tail -n 1 | cut -c1-90)"
	before=$(head_sha)
	COMMIT_BASE="$before" python -I -X utf8 "$BATCH" "$REPO" "$SETS" preview "$grp" > "$SETS/$grp.preview.log" 2>&1 \
		|| { tail -n 8 "$SETS/$grp.preview.log"; stop "preview failed: $grp"; }
	tree="$(GIT_INDEX_FILE="$SETS/private-index" g write-tree)"
	log "   preview: $(grep -a '^== ' "$SETS/$grp.preview.log" | cut -c1-80) ; tree ${tree:0:10}"
	python -I -X utf8 "$LIB" modes "$REPO" "$before" "$tree" "$SETS/$grp/files.txt" > "$SETS/$grp.modes.log" 2>&1 \
		|| { cat "$SETS/$grp.modes.log"; stop "a file mode is not as required: $grp"; }
	log "   modes: $(tail -n 1 "$SETS/$grp.modes.log")"
	[ "$MODE" = commit ] || return 0
	COMMIT_BASE="$before" python -I -X utf8 "$BATCH" "$REPO" "$SETS" commit "$grp" > "$SETS/$grp.commit.log" 2>&1 \
		|| { tail -n 12 "$SETS/$grp.commit.log"; stop "commit failed: $grp"; }
	grep -q "CONFLICT" "$SETS/$grp.commit.log" && { tail -n 12 "$SETS/$grp.commit.log"; stop "a conflict line in the commit log: $grp"; }
	after=$(head_sha)
	python -I -X utf8 "$LIB" materialize "$REPO" "$after" "$SETS/$grp" "$SETS/$grp/files.txt" >> "$SETS/$grp.commit.log" 2>&1 \
		|| { tail -n 8 "$SETS/$grp.commit.log"; stop "materializing the new files failed: $grp"; }
	python -I -X utf8 "$LIB" verify-commit "$REPO" "$before" "$SETS/$grp/files.txt" > "$SETS/$grp.verify.log" 2>&1 \
		|| { cat "$SETS/$grp.verify.log"; stop "the commit does not verify: $grp"; }
	log "   $(grep -a 'committed files' "$SETS/$grp.commit.log" | tail -n 1 | sed 's/^ *//')"
	log "   $(head -n 1 "$SETS/$grp.verify.log") ; $(tail -n 1 "$SETS/$grp.verify.log") ; $(tail -n 1 "$SETS/$grp.commit.log")"
}

if [ "$MODE" = manifest ]; then
	grp=MANIFEST
	[ -f "$PACKAGE_LIST" ] || stop "the gated package's file list is not at $PACKAGE_LIST"
	before=$(head_sha)
	log "== MANIFEST: head ${before:0:10}"
	python -I -X utf8 "$LIB" list-equals-tree "$REPO" "$before" "$PACKAGE_LIST" | tee -a "$LOG" | tail -n 3 \
		|| stop "the gated final-state list does not match the tree at the head"
	rm -rf "$SETS/$grp"
	python -I -X utf8 "$LIB" manifest-set "$PACKAGE_LIST" "$SETS/$grp" "$PREP/messages/MANIFEST.txt" | tee -a "$LOG" \
		|| stop "making the file list's commit set failed"
	python -I -X utf8 "$CHECK" --message "$SETS/$grp/message.txt" --changed "$SETS/$grp/files.txt" --enforce > "$SETS/$grp.check.log" 2>&1 \
		|| { tail -n 6 "$SETS/$grp.check.log"; stop "the commit checker did not pass for the file list"; }
	COMMIT_BASE="$before" python -I -X utf8 "$BATCH" "$REPO" "$SETS" preview "$grp" > "$SETS/$grp.preview.log" 2>&1 \
		|| { tail -n 8 "$SETS/$grp.preview.log"; stop "preview failed: the file list"; }
	tree="$(GIT_INDEX_FILE="$SETS/private-index" g write-tree)"
	log "   preview: $(grep -a '^== ' "$SETS/$grp.preview.log" | cut -c1-80) ; tree ${tree:0:10}"
	COMMIT_BASE="$before" python -I -X utf8 "$BATCH" "$REPO" "$SETS" commit "$grp" > "$SETS/$grp.commit.log" 2>&1 \
		|| { tail -n 12 "$SETS/$grp.commit.log"; stop "commit failed: the file list"; }
	after=$(head_sha)
	python -I -X utf8 "$LIB" verify-commit "$REPO" "$before" "$SETS/$grp/files.txt" > "$SETS/$grp.verify.log" 2>&1 \
		|| { cat "$SETS/$grp.verify.log"; stop "the file list's commit does not verify"; }
	log "   $(head -n 1 "$SETS/$grp.verify.log") ; $(tail -n 1 "$SETS/$grp.verify.log")"
	( cd "$GUI" && python -I -X utf8 accept/_verify/lead-gov-landing/verify_manifest_on_commit.py ../wt-gui-refresh "$after" ) | tail -n 3 | tee -a "$LOG"
	log "done: head $(head_sha | cut -c1-10)"
	exit 0
fi

for grp in "$@"; do
	one_group "$grp"
done
log "done ($MODE): head $(head_sha | cut -c1-10) ; status lines $(g status --porcelain | wc -l)"
