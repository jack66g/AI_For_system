#!/bin/bash
# 2026-12-13, the acceptance lead's pre-gate readings for the batch-0 gate
# tree (gov07-01: the catalog count gate, the packaging no-tests gate, the
# six suite programs run_all never carried, the source-package target; plus
# the documentation-gate fix that lands in the same gate). Each command's
# output goes to a log under the tag's own temporary directory; only the
# name, the exit status and a few counts are printed. BUILD_DIR is passed
# to the make targets the gate passes it to, and it is outside the source tree.
#   bash selftests-gov01.sh <tag>      (the gate tree is ~/aik-gui/wt/wt-<tag>)
TAG="${1:?tag}"
cd ~/aik-gui/wt/wt-"$TAG" || exit 2
T=~/aik-gui/tmp/gov01-selftest
rm -rf "$T"
mkdir -p "$T/pkg"
export TMPDIR="$T"
B="$T/build"
run() {
	name=$1
	shift
	"$@" > "$T/$name.log" 2>&1
	echo "##### $name rc=$?"
}

echo "== head $(git rev-parse --short=10 HEAD) ; status lines $(git --no-optional-locks status --porcelain | wc -l)"
# the two new gates: self-test, run on the tree, red proof
run catalog-map-selftest python3 tools/test_catalog_map.py
run catalog-map-gate python3 tools/test_catalog_map.py --repo .
run catalog-map-red python3 tools/test_catalog_map.py --fixture-red
LC_ALL=C grep -a -E 'rows|delta' "$T/catalog-map-gate.log" | tail -n 2 | cut -c1-120
run no-tests-gate python3 tests/packaging/test_no_tests_in_image.py
run no-tests-red python3 tests/packaging/test_no_tests_in_image.py --poisoned-fixture
LC_ALL=C grep -a -E 'SKIP|FAIL|PASS|OK' "$T/no-tests-gate.log" | tail -n 4 | cut -c1-120
# the tool self-tests the first commit wires into make test / make check
run third-party-lock python3 build/third_party_lock.py --selftest
run build-repro-compare python3 build/build_repro_compare.py --selftest
run gen-catalog-snapshot python3 build/gen_catalog_snapshot.py --selftest
# the targets the gate passes BUILD_DIR to
run catalog-check make -C tests catalog-check
run catalog make -C tests catalog BUILD_DIR="$B/catalog"
run packaging make -C tests packaging BUILD_DIR="$B/packaging"
LC_ALL=C grep -a -E 'SKIP|no_tests_in_image|Error|error:' "$T/packaging.log" | tail -n 4 | cut -c1-120
# the source-package target (reads HEAD from the object database)
run source-package make source-package AIK_SOURCE_PKG_OUT="$T/pkg"
tar_name=$(ls "$T"/pkg/*.tar 2>/dev/null | head -n 1)
if [ -n "$tar_name" ]; then
	tar -tf "$tar_name" > "$T/pkg-members.txt"
	echo "source package: members $(wc -l < "$T/pkg-members.txt") ; top-level tests/ members $(grep -c '^tests/' "$T/pkg-members.txt") ; docs/ members $(grep -c '^docs/' "$T/pkg-members.txt") ; any tests segment $(grep -c -E '(^|/)tests/' "$T/pkg-members.txt")"
	echo "head tracked entries $(git ls-tree -r --name-only HEAD | wc -l) ; under tests/ $(git ls-tree -r --name-only HEAD -- tests | wc -l)"
else
	echo "source package: NO TAR PRODUCED"
fi
# the suite runner's array against the suite Makefile's TESTS
python3 - "$T" <<'PY'
import re, sys
t = sys.argv[1]
run = open('tests/ai-runtime/suite/run_all.sh', encoding='utf-8').read()
block = re.search(r'^tests=\(\n(.*?)^\)', run, re.S | re.M).group(1)
block = re.sub(r'#[^\n]*', '', block)
array = block.split()
mk = open('tests/ai-runtime/suite/Makefile', encoding='utf-8').read()
m = re.search(r'^TESTS\s*[:+]?=\s*(.*?)(?=\n[^\s\\])', mk, re.S | re.M)
tests = m.group(1).replace('\\\n', ' ').split()
tests = [x for x in tests if not x.startswith('#')]
missing = sorted(set(tests) - set(array)); extra = sorted(set(array) - set(tests))
print('suite Makefile TESTS %d ; run_all array %d ; built but not run %d %s ; run but not built %d %s'
      % (len(tests), len(array), len(missing), missing, len(extra), extra))
PY
# the documentation gate after the fix: its self-test, then the three classes
# that were blind to account names written in other scripts (the other
# classes have inherited hits in the tree, so the exit status is not a verdict)
run doc-gate-selftest python3 -I -B tools/test_doc_gate.py
run doc-gate-tree python3 -I -B tools/doc_gate.py --root . --factory-home-user aiuser --locations
LC_ALL=C grep -a '^TOTAL' "$T/doc-gate-tree.log" | cut -c1-200
LC_ALL=C grep -a -E '^(homedir|windir|userhost)' "$T/doc-gate-tree.log" | cut -c1-120 | head -n 10
echo "doc-gate self-test: $(LC_ALL=C grep -a -c -E 'ok|PASS|passed' "$T/doc-gate-selftest.log") ok-looking lines ; $(LC_ALL=C grep -a -c -i -E 'FAIL|Error' "$T/doc-gate-selftest.log") fail-looking lines"
# the tree checks
run check-tree bash tools/check_tree.sh
LC_ALL=C grep -a "SUMMARY" "$T/check-tree.log" | cut -c1-120
echo "== the working tree was not written to by the readings: status lines $(git --no-optional-locks status --porcelain | wc -l) ; pycache dirs under the tree $(find . -path ./.git -prune -o -type d -name __pycache__ -print | wc -l)"
python3 --version
