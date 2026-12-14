#!/usr/bin/env bash
# On the build machine, in the gate tree, after the preparation and before the
# gate builds (the gate's build recompiles three tracked binaries in place, so
# the list is checked first). Reads only; writes nothing anywhere.
#   bash check_manifest_on_tree.sh <gate work tree> <tag>
set -euo pipefail
WT=${1:?gate work tree}
TAG=${2:?tag}
# byte order everywhere: comm judges its input by the order of the locale
export LC_ALL=C
cd "$WT"
g() { git --no-optional-locks "$@"; }
echo "== tree $TAG"
echo "head            $(g rev-parse HEAD)"
echo "status lines    $(g status --porcelain | wc -l)   (changed paths laid over the base)"
echo "list entries    $(wc -l < MANIFEST.sha256)"
echo "== the list against the files"
if sha256sum --quiet -c MANIFEST.sha256; then echo "sha256sum -c    OK (every listed file matches)"; else echo "sha256sum -c    FAILED"; exit 1; fi
listed() { sed -E 's/^[0-9a-f]{64}  //' MANIFEST.sha256 | sort; }
tracked() { g ls-files | sort; }
links() { g ls-files -s | awk '$1 == "120000" {sub(/^[^\t]*\t/, ""); print}' | sort; }
echo "symlinks tracked: $(links | wc -l)   (never in the list)"
echo "-- tracked, not in the list (expect: the symlinks and the list itself)"
comm -23 <(tracked) <(listed) | comm -23 - <(links)
echo "-- in the list, not tracked (expect: the new files of this batch only; they are added by the commits)"
comm -13 <(tracked) <(listed)
echo "-- symlinks that are in the list (expect: none)"
comm -12 <(links) <(listed)
echo "== counts"
echo "tracked regular files: $(( $(tracked | wc -l) - $(links | wc -l) ))   list entries: $(listed | wc -l)"
echo "== a changed path must not be absent from the list (the list itself is the one exception)"
# the list is read through a process substitution, not a pipe: grep -q stops at
# its first match, and under pipefail the writer's broken pipe would count as a miss
g status --porcelain | sed -E 's/^.{3}//' | while IFS= read -r p; do
  if [ -f "$p" ] && [ ! -L "$p" ] && [ "$p" != MANIFEST.sha256 ] && ! grep -qxF -- "$p" < <(listed); then echo "CHANGED BUT NOT LISTED: $p"; fi
done
echo "check done"
