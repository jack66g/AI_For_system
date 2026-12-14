#!/bin/bash
# 2026-12-13, the acceptance lead's cleaning of the tools-round gate tree
# before its gate starts: the pre-gate readings left build products behind
# (the storage library and its objects, the catalog test program with its
# objects, and python caches; the catalog target builds the first two kinds
# in the tree). Ignored paths only, tracked files are not touched. Every
# path is listed with its digest under the evidence directory first, and
# nothing is deleted unless the ignored set is exactly the seventeen paths
# named here.
set -u
E=~/k10-evidence/eng13-inventory-20261213
mkdir -p "$E" || exit 2
cd ~/aik-gui/wt/wt-tools2-20261213 || exit 2
git status --porcelain --ignored | LC_ALL=C grep "^!!" | LC_ALL=C cut -c4- > "$E/tools2-gate-tree-ignored-paths.txt"
cat > "$E/tools2-gate-tree-expected.txt" <<'EOF'
build/__pycache__/
packaging/iso/__pycache__/
tools/__pycache__/
user/services/aikctl/__pycache__/
user/shared/storage/libaikstore.a
user/shared/storage/libsqlite3.a
user/shared/storage/sqlite3.o
user/shared/storage/store_gzip.o
user/shared/storage/store_json.o
user/shared/storage/store_npz.o
user/shared/storage/store_npz_write.o
user/shared/storage/store_snapshot.o
user/shared/storage/store_sqlite.o
user/shared/storage/store_wal.o
user/ai-runtime/occ/obj/
user/ai-runtime/occ/tests/test_catalog
user/ai-runtime/occ/tests/test_catalog.d
EOF
{
  ls -la --time-style=long-iso build/__pycache__ packaging/iso/__pycache__ tools/__pycache__ user/services/aikctl/__pycache__
  ls -la --time-style=long-iso user/shared/storage/libaikstore.a user/shared/storage/libsqlite3.a user/shared/storage/sqlite3.o user/shared/storage/store_gzip.o user/shared/storage/store_json.o user/shared/storage/store_npz.o user/shared/storage/store_npz_write.o user/shared/storage/store_snapshot.o user/shared/storage/store_sqlite.o user/shared/storage/store_wal.o
  ls -la --time-style=long-iso user/ai-runtime/occ/obj user/ai-runtime/occ/tests/test_catalog user/ai-runtime/occ/tests/test_catalog.d
} > "$E/tools2-gate-tree-before-ls.txt" 2>&1
{
  find build/__pycache__ packaging/iso/__pycache__ tools/__pycache__ user/services/aikctl/__pycache__ user/ai-runtime/occ/obj -type f
  ls user/shared/storage/libaikstore.a user/shared/storage/libsqlite3.a user/shared/storage/sqlite3.o user/shared/storage/store_gzip.o user/shared/storage/store_json.o user/shared/storage/store_npz.o user/shared/storage/store_npz_write.o user/shared/storage/store_snapshot.o user/shared/storage/store_sqlite.o user/shared/storage/store_wal.o user/ai-runtime/occ/tests/test_catalog user/ai-runtime/occ/tests/test_catalog.d
} | LC_ALL=C sort | xargs sha256sum > "$E/tools2-gate-tree-before-sha256.txt" 2>&1
echo "ignored paths now: $(wc -l < "$E/tools2-gate-tree-ignored-paths.txt") ; files listed with a digest: $(wc -l < "$E/tools2-gate-tree-before-sha256.txt")"
if LC_ALL=C sort "$E/tools2-gate-tree-expected.txt" | cmp -s - "$E/tools2-gate-tree-ignored-paths.txt"; then
  rm -rf -- build/__pycache__ packaging/iso/__pycache__ tools/__pycache__ user/services/aikctl/__pycache__ user/ai-runtime/occ/obj
  rm -f -- user/shared/storage/libaikstore.a user/shared/storage/libsqlite3.a user/shared/storage/sqlite3.o user/shared/storage/store_gzip.o user/shared/storage/store_json.o user/shared/storage/store_npz.o user/shared/storage/store_npz_write.o user/shared/storage/store_snapshot.o user/shared/storage/store_sqlite.o user/shared/storage/store_wal.o
  rm -f -- user/ai-runtime/occ/tests/test_catalog user/ai-runtime/occ/tests/test_catalog.d
  echo "removed the seventeen paths"
else
  echo "NOT removed: the ignored set differs from the expected seventeen"
  LC_ALL=C comm -3 <(LC_ALL=C sort "$E/tools2-gate-tree-expected.txt") "$E/tools2-gate-tree-ignored-paths.txt"
fi
echo "ignored paths after: $(git status --porcelain --ignored | LC_ALL=C grep -c "^!!")"
echo "overlay entries (modified or untracked): $(git status --porcelain | LC_ALL=C grep -vc "^!!")"
echo "head: $(git rev-parse HEAD)"
df -h ~ | awk 'NR==2{print "disk: size "$2" used "$3" avail "$4" use "$5}' | tee -a "$E/tools2-gate-tree-after-df.txt"
echo "gate script sha256 prefix: $(sha256sum ~/accept/acc4_gate.sh | cut -c1-8)"
