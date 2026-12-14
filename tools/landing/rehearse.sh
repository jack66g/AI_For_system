#!/bin/bash
# rehearse.sh - the full MANIFEST.sha256 refresh rehearsal as actually run
# (work order manifest-rehearse, 2026-12-13, tree d0ea763, rehearsal commit
# e456a62aa447eca76965848abdfbcceeb917ee5a).
#
# Run the remote lines through the wrapper: from work/gui-refresh,
#   ./accept/bin/l1 'nice -n 5 bash -c "..."'      (one remote line at a time)
# Local-only steps (marked LOCAL) run in Git Bash on Windows.
# User/host/address never appear; $HOME below is the build machine's home.
#
# Findings that change the obvious command are marked PITFALL-n and match
# report.md section 2/3/6.

# ---- 1. clean checkout -----------------------------------------------------
# the common git dir, exactly as accept/acc4_prep.sh takes it (lines 23-27)
# l1 'nice -n 5 git -C $HOME/wt-gui-accept rev-parse --git-common-dir'
#   -> /home/<USER>/aikernel-repo-alpha11/.git
# create the tree, detached at the freeze commit, no branch name:
# l1 'nice -n 5 bash -c "mkdir -p $HOME/aik-gui/wt; COMMON=$(git -C $HOME/wt-gui-accept rev-parse --git-common-dir); git --git-dir=$COMMON worktree add --detach $HOME/aik-gui/wt/wt-manireh d0ea763"'
# cleanliness (must print 0) and head:
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git rev-parse HEAD && git status --porcelain -uall | wc -l"'
#   -> d0ea763afa59a0a77db703615c70c412f94d43a9, 0
# config lines about endings/quotes (only core.filemode=true was set;
# autocrlf/quotepath/core.eol/symlinks/safecrlf unset everywhere):
# l1 'nice -n 5 bash -c "git -C $HOME/aik-gui/wt/wt-manireh config -l | grep -Ei \"autocrlf|quotepath|core.eol|symlinks|filemode|safecrlf\""'
# .gitattributes headline (* text=auto eol=lf, then 20 binary extensions):
# l1 'nice -n 5 bash -c "git -C $HOME/aik-gui/wt/wt-manireh show HEAD:.gitattributes | head -n 3; git -C $HOME/aik-gui/wt/wt-manireh show HEAD:.gitattributes | wc -l"'
#   -> 23 lines

# ---- 2. the three ls-files pitfalls ----------------------------------------
# 2a quoting (no quoted paths, no spaces; plain == -z == quotepath=false == 2188):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git ls-files | wc -l && git ls-files -z | tr \"\0\" \"\n\" | wc -l && git ls-files | grep -c \"\\\"\" ; git ls-files | grep -c \" \" "
# PITFALL-1: a grep character class like [^ -~] lies under a UTF-8 locale;
#            prefix LC_ALL=C for byte classes.
# 2b mode bits (15 symlinks, 0 submodules, 0 skip-worktree/assume-unchanged):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git ls-files -s | awk \"{print \$1}\" | sort | uniq -c && git ls-files -v | grep -vc \"^H \""
# symlink targets (busybox x3, .so version links x8, user/ai-runtime -> executor/ x4):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git ls-files -s | awk \"\$1==\"\"120000\"\" {print \$4}\" | while IFS= read -r p; do echo \"$p -> $(git cat-file blob HEAD:$p)\"; done"
# PITFALL-2: sha256sum dereferences symlinks (target bytes) but the git blob of
#            a symlink is the target-path string; coreutils 8.32 has no
#            --no-dereference. A symlink row can never satisfy both readings.
#            The current manifest has ZERO symlink rows (set intersection).
# 2c worktree bytes vs blob bytes, all 2188 tracked paths (helper, LOCAL:
#    transfer with  ./accept/bin/l1 "nice -n 5 bash -c 'echo <base64> | base64 -d > $HOME/aik-gui/tmp/manireh/wt_vs_blob.py'"):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && python3 $HOME/aik-gui/tmp/manireh/wt_vs_blob.py"'
#   -> mismatches: 15, exactly the symlinks; regular files: 0
#    => sha256sum -c zero-fail AND audit stale-0 hold together on a clean,
#       unbuilt checkout.

# ---- 3. generate OUTSIDE the tree ------------------------------------------
T=$HOME/aik-gui/tmp/manireh
# l1 'nice -n 5 bash -c "mkdir -p $HOME/aik-gui/tmp/manireh"'
# PITFALL-3: mawk (the awk on this machine) does not honour printf "%s\0";
#            emit LF lines from awk and let tr make the NULs.
# PITFALL-4: grep out the manifest itself BEFORE hashing, and remember the
#            path is the LAST field, so the self-row check anchors the tail.
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git ls-files -s | awk \"\$1==\"\"100644\"\" || \$1==\"\"100755\"\" {print \$4}\" | grep -v -x MANIFEST.sha256 | tr \"\n\" \"\0\" | xargs -0 sha256sum -- > $T/MANIFEST.new"'
# (in practice this line ran from gen_manifest.sh, transferred by base64; that
#  also guards paths starting with "-" via the trailing --, count was 0)
# form checks (all clean):
#   lines 2172 | self-rows 0 (grep -c '  MANIFEST.sha256$') | two-space rows 0 bad
#   CR 0 | first-3 653034 (no BOM) | last byte 0a
#   sha256 204e0f7332b24a37bab74910a2a42f6e7407cbd0bfb42f93f93a4823677d860e, 235084 bytes
# dry check BEFORE touching the tree (OK 2172 FAILED 0):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && sha256sum -c $T/MANIFEST.new 2>/dev/null | awk \"/: OK\$/{ok++} /: FAILED\$/{fail++} END{print \\\"OK \\\" ok+0, \\\"FAILED \\\" fail+0}\""'

# ---- 4. self-review + the rehearsal commit ---------------------------------
# RED baseline first, current manifest against d0ea763 (audit helper, LOCAL
# transfer as above):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && python3 $T/manifest_audit.py . d0ea763 | head -n 3"'
#   -> same 1950, stale 118, missing 0   (= lead-iso probe, byte for byte)
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && sha256sum -c MANIFEST.sha256 2>/dev/null | awk \"/: OK\$/{ok++} /: FAILED\$/{fail++} END{print \\\"OK \\\" ok+0, \\\"FAILED \\\" fail+0}\""'
#   -> OK 1950 FAILED 118
# place the new manifest (only file changed):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && cp $T/MANIFEST.new MANIFEST.sha256 && git status --porcelain -uall"'
#   ->  M MANIFEST.sha256
# commit, detached, fake identity on the command line only, --no-verify
# (core.hooksPath is unset, samples are inert; belt and braces):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git add MANIFEST.sha256 && git -c user.name=manireh -c user.email=manireh@invalid commit --no-verify -m \"build: rehearse refreshing MANIFEST.sha256\" && git rev-parse HEAD && git status --porcelain -uall | wc -l"'
#   -> e456a62aa447eca76965848abdfbcceeb917ee5a, parent d0ea763, porcelain 0
#   -> 1 file changed, 222 insertions(+), 118 deletions(-)
# GREEN after the commit:
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && sha256sum -c MANIFEST.sha256 2>/dev/null | awk \"/: OK\$/{ok++} END{print \\\"OK \\\" ok+0}\"; python3 $T/manifest_audit.py . HEAD | head -n 3"'
#   -> OK 2172 FAILED 0 ; same 2172, stale 0, missing 0
# missing-row gap, regular-blob reading (0; the 15 symlinks are NOT gaps):
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git ls-files -s | awk \"\$1==\"\"100644\"\" || \$1==\"\"100755\"\" {print \$4}\" | grep -v -x MANIFEST.sha256 | sort | comm -23 - <(sed -n \"s/^.*  //p\" MANIFEST.sha256 | sort) | wc -l"'

# ---- 5. the two gates (no build needed, no build run) ----------------------
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && bash tools/check_tree.sh 2>&1 | tee $HOME/aik-gui/logs/manireh-check_tree.log | tail -n 3"'
#   -> SUMMARY: pass=9 fail=0 / ALL PASS
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && python3 tools/audit_occ_capabilities.py --check 2>&1 | tee $HOME/aik-gui/logs/manireh-audit_occ.log | tail -n 2; echo exit=$?"'
#   -> OCC CHECK PASS, exit 0
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && git status --porcelain -uall | wc -l"'
#   -> 0 (the gates left nothing behind)

# ---- 6. copy-back byte check (LOCAL, Git Bash) -----------------------------
# on the build machine take the digest of the committed file:
# l1 'nice -n 5 bash -c "cd $HOME/aik-gui/wt/wt-manireh && sha256sum MANIFEST.sha256 && wc -c MANIFEST.sha256"'
# LOCAL: pull the file back (base64 through the wrapper) and re-hash:
#   ./accept/bin/l1 'nice -n 5 base64 -w 76 $HOME/aik-gui/tmp/manireh/MANIFEST.new' > pulled.b64
#   base64 -d pulled.b64 > MANIFEST.sha256
#   sha256sum MANIFEST.sha256        # 204e0f73...d860e  (same reading, Git Bash)
#   wc -c MANIFEST.sha256            # 235084
#   tail -c 1 MANIFEST.sha256 | od -An -tx1   # 0a ; tr -cd '\r' | wc -c  -> 0
# the shared Windows tree work file is LF today (0 CR, ends 0a, 2068 lines);
# commit_batch.py sync would only write CRLF into a work file that ALREADY has
# it - keep the shared-tree MANIFEST.sha256 free of CR before any refresh.

# ---- 7. what was deliberately NOT run --------------------------------------
# no make, no acc4_gate.sh / acc4_prep.sh / occ_asan_each.sh, no full gate,
# no mk_stage.py / mk_commit_set.py / commit_batch.py execution (code read,
# form-gate conditions simulated), no VM. The tree and tmp dirs stay in place.
