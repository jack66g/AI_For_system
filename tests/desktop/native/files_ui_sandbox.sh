#!/bin/sh
# The tests of the Files window change files. Each of them gets a tree of its
# own, made here and never under a shared temporary directory, in the way named
# on the command line:
#   tmpfs  on a temporary filesystem inside a user and mount namespace of the
#          user running the test (the kernel has to allow one): a window that
#          went further than its tree then finds nothing of anyone's there. In
#          there the user is root, so the permissions of the files do not
#          count: a test that reads them runs in dir.
#   dir    in a plain directory as the user running the test. The directory
#          must hold the trees of these tests and nothing else, and must be
#          neither a shared temporary directory nor directly in one, so that a
#          window above its tree finds no tree of another test. A test that
#          runs here has to look itself at what its next input could change.
# The tree is removed when the test passes, and kept, with its place printed,
# when the test fails.
# usage: files_ui_sandbox.sh tmpfs|dir <sandbox directory> <test> [argument...]
# The test is started as: <test> <argument...> <tree>
set -eu

mode=$1
sandbox=$2
shift 2
case "$mode" in
tmpfs|dir) ;;
*)
	echo "usage: $0 tmpfs|dir <sandbox directory> <test> [argument...]" >&2
	exit 95
	;;
esac
[ "$#" -ge 1 ] || {
	echo "usage: $0 tmpfs|dir <sandbox directory> <test> [argument...]" >&2
	exit 95
}
mkdir -p "$sandbox"
sandbox=$(cd "$sandbox" && pwd -P)

# The tree of a test that failed, and the decoy of test_files_ui.c's --leave
# demonstrations, are kept beside the trees, never in the source tree.
source=$(cd "$(dirname "$0")/../../.." && pwd -P)
case "$sandbox" in
"$source"|"$source"/*)
	echo "$0: $sandbox is in the source tree $source: the trees the Files window tests change, and what is kept of them, belong outside it" >&2
	exit 95
	;;
esac

if [ "$mode" = dir ]; then
	# Not where everyone else's temporary files are: neither the directory
	# itself nor its parent may be one (TMPDIR is the one the caller shares).
	for shared in "${TMPDIR:-}" /tmp /var/tmp /dev/shm; do
		[ -d "$shared" ] || continue
		shared=$(cd "$shared" && pwd -P)
		if [ "$sandbox" = "$shared" ] || [ "$(dirname "$sandbox")" = "$shared" ]; then
			echo "$0: $sandbox is the shared temporary directory $shared, or lies directly in it: a window that goes up out of its tree there is among the trees of other tests" >&2
			exit 95
		fi
	done
	# A directory of these trees alone.
	for entry in "$sandbox"/* "$sandbox"/.[!.]* "$sandbox"/..?*; do
		[ -e "$entry" ] || [ -L "$entry" ] || continue
		case "${entry##*/}" in
		tree.*|decoy-of-the-test) ;;
		*)
			echo "$0: $sandbox holds ${entry##*/}, which is not a tree of the Files window tests" >&2
			exit 95
			;;
		esac
	done
fi

inside='
sandbox=$1
shift
tree=$(mktemp -d "$sandbox/tree.XXXXXX") || exit 96
if "$@" "$tree"; then
	rc=0
else
	rc=$?
fi
if [ "$rc" -eq 0 ]; then
	chmod -R u+rwX "$tree" 2>/dev/null || true
	rm -rf "$tree"
else
	kept="$sandbox.kept.$$"
	if mkdir "$kept" && cp -a "$sandbox/." "$kept/"; then
		echo "The tree of the test is kept in $kept" >&2
	fi
fi
exit $rc'

if [ "$mode" = tmpfs ]; then
	if ! unshare -Urm true 2>/dev/null; then
		echo "$0: the kernel does not let this user have a mount namespace, so there is no tmpfs mode here" >&2
		exit 97
	fi
	INSIDE="$inside" exec unshare -Urm sh -c 'mount -t tmpfs none "$1" || exit 97; eval "$INSIDE"' sh "$sandbox" "$@"
fi
sh -c "$inside" sandbox "$sandbox" "$@"
