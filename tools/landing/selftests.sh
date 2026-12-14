#!/bin/bash
# 2026-12-13, the acceptance lead's pre-gate readings for the tools round on
# its gate tree: the standalone self-tests of the new tools on the build
# machine's Python 3.10, the digest list of the asset group, the two tree
# gates and the two test-catalog targets of the gate. Each command's output
# goes to a log under the tag's own temporary directory; only the name and
# the exit status are printed.
#   bash selftests.sh <tag>      (the gate tree is ~/aik-gui/wt/wt-<tag>)
TAG="${1:?tag}"
cd ~/aik-gui/wt/wt-"$TAG" || exit 2
T=~/aik-gui/tmp/tools-selftest
mkdir -p "$T"
export TMPDIR="$T"
run() {
	name=$1
	shift
	"$@" > "$T/$name.log" 2>&1
	echo "##### $name rc=$?"
}
run audit-capabilities python3 tools/test_audit_capabilities.py
run make-map python3 -I -X utf8 tools/test_make_map.py
run inventory python3 tools/test_inventory.py
run docs-lint python3 tools/test_docs_lint.py
run size-threshold python3 tools/test_check_size_threshold.py
run doc-sync bash tools/test_doc_sync.sh
run gen-archive-index python3 tools/test_gen_archive_index.py
run image-manifest python3 tests/packaging/test_image_manifest.py
run aikctl-help python3 user/services/aikctl/aikctl --help
run catalog make -C tests catalog
run packaging make -C tests packaging
run check-tree bash tools/check_tree.sh
run occ-check python3 tools/audit_occ_capabilities.py --check
LC_ALL=C grep -a "SUMMARY" "$T/check-tree.log" | cut -c1-120
(
	cd user/desktop/native/assets/refresh-2026-12 || exit 2
	LC_ALL=C sha256sum -c SHA256SUMS > "$T/assets-sha.log" 2>&1
	echo "##### assets-sha rc=$? ok $(grep -c ': OK$' "$T/assets-sha.log") not-ok $(grep -vc ': OK$' "$T/assets-sha.log")"
)
LC_ALL=C sha256sum -c MANIFEST.sha256 > "$T/manifest-check.log" 2>&1
echo "##### manifest rc=$? rows $(wc -l < "$T/manifest-check.log") ok $(grep -c ': OK$' "$T/manifest-check.log") failed $(grep -c ': FAILED$' "$T/manifest-check.log")"
python3 --version
