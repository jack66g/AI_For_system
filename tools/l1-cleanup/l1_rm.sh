#!/bin/bash
# Acceptance lead: remove paths on the build machine, from a list.
# Before anything goes: the listing and the digests of every regular file
# under the path go under ~/k10-evidence/eng13-inventory-<date>/; after the
# last one, df -h is recorded there too.
# A path is left alone (and said so) when it is outside the acceptance
# places, when a process of this user works under it (its working directory,
# an open file or its program), or when a tree does not pass its check.
# DRY=1 in the environment: the checks and the report, nothing removed.
# The acceptance places are ~/aik-gui/build/, ~/aik-gui/wt/wt-* and the
# blob lists an earlier run of this script left under ~/aik-gui/tmp/ (until
# 2026-12-12 the list was made inside a sub shell, which lost the name, so
# one file stayed behind per tree; the list is made once, before, now).
# usage (on the build machine): [DRY=1] l1_rm.sh <list file>
# A line of the list is one of:
#   path <~ or absolute path>            removed after the listing and the digests
#   build-except <prefix>...             every entry of ~/aik-gui/build/ whose
#                                        name starts with none of these
#   tree-clean <name>...                 ~/aik-gui/wt/<name>: the head is in the
#                                        integration history and git status is empty
#   tree-reconciled <name>...            ~/aik-gui/wt/<name>: the head is in the
#                                        integration history and every file git
#                                        status lists is the bytes of a blob the
#                                        repository already holds
# HEAD_REF is the integration head the tree checks compare with.
# ARCHIVE_SUMS=<sha256sum file> lets tree-reconciled pass a listed file whose
# bytes are a copy in that archive (paths under x/<tree>/ in the file).
set -u
LIST=${1:?list file}
HEAD_REF=${HEAD_REF:-gui-refresh-accept}
# ARCHIVE_SUMS: the sums file of an archive (sha256sum format, paths under
# x/<tree>/); with it, a listed file that is the bytes of a copy in the
# archive passes tree-reconciled too.
ARCHIVE_SUMS=${ARCHIVE_SUMS:-}
DRY=${DRY:-0}
EV=$HOME/k10-evidence/eng13-inventory-$(date +%F)
mkdir -p "$EV" || exit 2
STAMP=$(date +%H%M%S)
SUMMARY=$EV/rm-$STAMP.txt
[ "$DRY" = 1 ] && SUMMARY=/dev/null
COMMON=$(git -C "$HOME/wt-gui-accept" rev-parse --git-common-dir 2>/dev/null)
case "$COMMON" in /*) ;; *) COMMON=$HOME/wt-gui-accept/$COMMON ;; esac
say() { echo "$*" | tee -a "$SUMMARY"; }

inside() {	# is a process of this user under the path?
	local p=$1
	[ -n "$(find /proc/[0-9]*/cwd /proc/[0-9]*/root /proc/[0-9]*/exe /proc/[0-9]*/fd \
		-maxdepth 1 -type l -printf '%l\n' 2>/dev/null \
		| grep -a -F -x -e "$p" -e "$p/" | head -n 1)" ] && return 0
	[ -n "$(find /proc/[0-9]*/cwd /proc/[0-9]*/root /proc/[0-9]*/exe /proc/[0-9]*/fd \
		-maxdepth 1 -type l -printf '%l\n' 2>/dev/null \
		| grep -a -F -e "$p/" | head -n 1)" ]
}

in_history() {	# the head of the tree is the integration head or older than it
	git -C "$1" rev-parse -q --verify HEAD >/dev/null 2>&1 || return 1
	git -C "$1" merge-base --is-ancestor HEAD "$HEAD_REF" 2>/dev/null
}

check_reconciled() {	# every file git status lists is the bytes of a blob a commit of the
			# integration history holds, or a tracked ELF program that a build
			# made again (the tree's own head holds an ELF at that path)
	local t=$1 line p h n=0 art=0 arch=0 magic
	while IFS= read -r line; do
		p=${line:3}
		p=${p#\"}; p=${p%\"}
		[ -f "$t/$p" ] && [ ! -L "$t/$p" ] || continue
		n=$((n + 1))
		h=$(git hash-object --no-filters "$t/$p" 2>/dev/null) || { echo "not hashed: $p"; return 1; }
		grep -q -x "$h" "$BLOBS" && continue
		[ -n "$ARCHIVE_SUMS" ] && [ -f "$ARCHIVE_SUMS" ] && \
			grep -q -F "  x/${t##*/}/$p" "$ARCHIVE_SUMS" && \
			grep -q -F "$(sha256sum "$t/$p" | cut -d' ' -f1)  x/${t##*/}/$p" "$ARCHIVE_SUMS" && {
				arch=$((arch + 1)); continue; }
		magic=$(git --git-dir="$COMMON" cat-file blob "$(git -C "$t" rev-parse HEAD):$p" 2>/dev/null | head -c 4 | od -An -c | tr -d ' \n')
		[ "$magic" = "177ELF" ] || { echo "bytes no commit of $HEAD_REF holds and not in the archive: $p"; return 1; }
		art=$((art + 1))
	done < <(git -C "$t" status --porcelain -uall 2>/dev/null)
	echo "$n listed files: $((n - art - arch)) held by the history, $arch in the archive, $art tracked ELF programs built again"
}

remove_one() {	# <path> <kind: dir|tree>
	local p=$1 kind=$2 n files bytes t0 rc
	files=$(find "$p" -type f 2>/dev/null | wc -l)
	bytes=$(du -sb "$p" 2>/dev/null | cut -f1)
	if [ "$DRY" = 1 ]; then
		say "would remove $p ($files files, $bytes bytes)"
		return
	fi
	n=$(wc -l < "$SUMMARY")
	t0=$(date +%s)
	find "$p" -printf '%M %u %g %8s %TY-%Tm-%Td %TH:%TM %p -> %l\n' > "$EV/rm-$STAMP.$n.ls" 2>&1
	if [ -d "$p" ]; then
		( cd "$p" && find . -type f -exec sha256sum {} + ) > "$EV/rm-$STAMP.$n.sha256" 2>&1
	else	# a single file (until 2026-12-12 its digest list came out empty)
		( cd "${p%/*}" && sha256sum -- "${p##*/}" ) > "$EV/rm-$STAMP.$n.sha256" 2>&1
	fi
	if [ "$kind" = tree ]; then
		git --git-dir="$COMMON" worktree remove --force "$p" >/dev/null 2>&1; rc=$?
	else
		rm -rf --one-file-system "$p"; rc=$?
	fi
	[ -e "$p" ] && rc=1
	say "removed rc=$rc $p ($files files, $bytes bytes, listing and digests rm-$STAMP.$n.*), $(( $(date +%s) - t0 )) s"
}

do_one() {	# <kind> <path>
	local kind=$1 p=$2 why=""
	p=${p%/}
	case "$p" in
		"$HOME"/aik-gui/build/*|"$HOME"/aik-gui/wt/wt-*) ;;
		"$HOME"/aik-gui/tmp/rm-blobs-[0-9][0-9][0-9][0-9][0-9][0-9].[A-Za-z0-9][A-Za-z0-9][A-Za-z0-9][A-Za-z0-9][A-Za-z0-9][A-Za-z0-9]) [ -f "$p" ] || { say "SKIP not a file: $p"; return; } ;;
		*) say "SKIP outside the acceptance places: $p"; return ;;
	esac
	[ -e "$p" ] || { say "absent: $p"; return; }
	if inside "$p"; then say "SKIP a process works under it: $p"; return; fi
	case $kind in
		dir) ;;
		tree-clean)
			in_history "$p" || { say "SKIP head not in the history of $HEAD_REF: $p"; return; }
			[ -z "$(git -C "$p" status --porcelain 2>/dev/null)" ] || { say "SKIP git status is not empty: $p ($(git -C "$p" status --porcelain | wc -l) lines)"; return; } ;;
		tree-reconciled)
			in_history "$p" || { say "SKIP head not in the history of $HEAD_REF: $p"; return; }
			why=$(check_reconciled "$p") || { say "SKIP a listed file is not held by the repository: $p ($why)"; return; } ;;
	esac
	[ -n "$why" ] && say "checked $p: $why"
	remove_one "$p" "$([ "$kind" = dir ] && echo dir || echo tree)"
}

say "=== $(date '+%F %T') $( [ "$DRY" = 1 ] && echo 'dry run: ' )list $LIST, integration head $HEAD_REF = $(git -C "$HOME/wt-gui-accept" rev-parse --short "$HEAD_REF" 2>/dev/null); free before: $(df -h "$HOME" | tail -n 1 | awk '{print $4}')"
# the list of every object the integration history holds, made once, here
mkdir -p "$HOME/aik-gui/tmp"
BLOBS=$(mktemp "$HOME/aik-gui/tmp/rm-blobs-$STAMP.XXXXXX") || exit 2
git --git-dir="$COMMON" rev-list --objects "$HEAD_REF" 2>/dev/null | awk '{print $1}' | LC_ALL=C sort -u > "$BLOBS"
[ -s "$BLOBS" ] || { say "no blob list of $HEAD_REF; nothing removed"; exit 2; }
while read -r kind rest; do
	case "$kind" in ''|'#'*) continue ;; esac
	case "$kind" in
		path) do_one dir "${rest/#\~/$HOME}" ;;
		build-except)
			# every entry of the build place whose name starts with none of these
			for d in "$HOME"/aik-gui/build/*; do
				keep=0
				for name in $rest; do
					case "${d##*/}" in "$name"*) keep=1 ;; esac
				done
				[ "$keep" = 1 ] && continue
				do_one dir "$d"
			done ;;
		tree-clean|tree-reconciled)
			for name in $rest; do do_one "$kind" "$HOME/aik-gui/wt/$name"; done ;;
		*) say "SKIP unknown line: $kind $rest" ;;
	esac
done < "$LIST"
if [ "$DRY" != 1 ]; then
	[ -n "$COMMON" ] && git --git-dir="$COMMON" worktree prune 2>/dev/null
	df -h "$HOME" > "$EV/rm-$STAMP.df.txt" 2>&1
	say "=== $(date '+%F %T') done; free after: $(tail -n 1 "$EV/rm-$STAMP.df.txt" | awk '{print $4}')"
	echo "EVIDENCE $EV"
else
	say "=== $(date '+%F %T') dry run done"
fi
[ -n "$BLOBS" ] && rm -f "$BLOBS"
