#!/bin/sh
# The frames of the desktop's two languages, with the commit of the tree that
# drew them: the gate of the desktop as it runs, language by language, keeping
# every frame the suites keep, and the frames of the walk of
# test_english_words.py. Run it again for a fresh set after the layout of a
# language changed; a set is never edited by hand. What the gate said is
# written beside the frames; the frames are kept whatever it said, and this
# script exits 0 once they are written.
# usage: capture_frames.sh <tree> <build directory> <frames directory>
set -eu
tree=${1:?tree}
build=${2:?build directory}
frames=${3:?frames directory}
case "$frames" in
/*) ;;
*)
	echo "usage: $0 <tree> <build directory> <absolute frames directory>" >&2
	exit 95
	;;
esac
[ -f "$tree/tests/Makefile" ] || {
	echo "$0: no tree at $tree" >&2
	exit 95
}
mkdir -p "$frames"
out=$(cd "$frames" && pwd -P)
cd "$tree"
{
	echo "commit: $(git rev-parse HEAD 2>/dev/null || echo unknown)"
	echo "subject: $(git log -1 --format=%s 2>/dev/null || true)"
	# What the tree has over its commit, if anything: a digest, so that a set
	# drawn from a tree with changes in it can be told from the commit's own.
	echo "changes-over-the-commit: $( (git diff HEAD; git ls-files --others --exclude-standard) | sha256sum | cut -d' ' -f1)"
	echo "files-changed-or-untracked: $(git status --short -uall | wc -l)"
	echo "drawn: $(date '+%F %T %z')"
	echo "host: $(hostname)"
	echo "build-directory: $build"
} > "$out/SOURCE.txt"

# One language of the gate, its frames under <frames>/<language>: the suites'
# in suites/, with their gate.log beside them.
run() {
	lang=$1
	target=$2
	directory=$3
	rc=0
	mkdir -p "$directory/suites"
	AIK_TEST_LANG=$lang AIK_DESKTOP_PROOF="$directory/suites" AIK_CANVAS_PROOF="$directory/suites" \
		AIK_CANVAS_DRAFT_PROOF="$directory/suites" AIK_APP_PROOF="$directory/suites" \
		make -C tests "$target" BUILD_DIR="$build" > "$directory/gate.log" 2>&1 || rc=$?
	echo "$lang: make -C tests $target rc=$rc; $(find "$directory" -name '*.png' | wc -l) frames; the log is $directory/gate.log"
}

# The walk of the English words keeps its frames, its tables and the glyph of
# the ellipsis under the build directory (tests/Makefile is not told where the
# set goes): they are copied beside the frames of the suites.
walk_frames() {
	directory=$1
	source=$build/english-words/out
	[ -d "$source/frames" ] || return 0
	mkdir -p "$directory/walk"
	cp -a "$source/frames/." "$directory/walk/"
	cp "$source/fit.tsv" "$source/cut-zh.tsv" "$source/ellipsis.tsv" "$source"/started-*.tsv \
		"$source"/switched-to-*.tsv "$directory/walk/"
	echo "en: $(find "$directory/walk" -name '*.png' | wc -l) frames of the walk, with its tables, in $directory/walk"
}

run zh desktop-zh "$out/zh" | tee -a "$out/SOURCE.txt"
run en desktop-en "$out/en" | tee -a "$out/SOURCE.txt"
walk_frames "$out/en" | tee -a "$out/SOURCE.txt"
echo "the frames are in $out; the commit that drew them is in $out/SOURCE.txt"
