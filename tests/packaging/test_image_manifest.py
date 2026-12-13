#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Self-test for image_manifest.py and image_collect.sh (workorder V).

Everything runs on small synthetic fixtures inside a temporary directory:
no ISO, no xorriso and no machine is needed.
"""
import hashlib
import fnmatch
import io
import os
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
TOOL = HERE / "image_manifest.py"
COLLECTOR = HERE / "image_collect.sh"
# keep the worktree clean: importing the tools must not leave __pycache__
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))
import compare_rootfs
import image_manifest as manifest

checks = 0
fails = 0


def check(cond, msg):
    global checks, fails
    checks += 1
    if not cond:
        fails += 1
        print("FAIL %s" % msg)


def make_tar(path, entries, uid, gid):
    with tarfile.open(path, "w") as tar:
        for name, spec in sorted(entries.items()):
            kind = spec.get("kind", "file")
            info = tarfile.TarInfo(name)
            info.mode = spec.get("mode", 0o644)
            info.uid = uid
            info.gid = gid
            info.size = 0
            info.type = tarfile.REGTYPE
            if kind == "file":
                raw = spec["data"]
                info.size = len(raw)
                tar.addfile(info, io.BytesIO(raw))
            elif kind == "dir":
                info.type = tarfile.DIRTYPE
                tar.addfile(info)
            elif kind == "symlink":
                info.type = tarfile.SYMTYPE
                info.mode = 0o777
                info.linkname = spec["link"]
                tar.addfile(info)
            elif kind == "hardlink":
                info.type = tarfile.LNKTYPE
                info.mode = spec.get("mode", 0o644)
                info.linkname = spec["link"]
                tar.addfile(info)


def build_tree(root, entries):
    for name, spec in sorted(entries.items()):
        kind = spec.get("kind", "file")
        full = root / name
        full.parent.mkdir(parents=True, exist_ok=True)
        if kind == "dir":
            full.mkdir(exist_ok=True)
            os.chmod(full, spec.get("mode", 0o755))
        elif kind == "file":
            full.write_bytes(spec["data"])
            os.chmod(full, spec.get("mode", 0o644))
        elif kind == "symlink":
            os.symlink(spec["link"], full)
        elif kind == "hardlink":
            os.link(root / spec["link"], full)
            os.chmod(full, spec.get("mode", 0o644))


# One fixture used by the tar table, the tree table and the collector:
# a directory, regular files, a symlink, a hard link, and secret files
# of every class (installer token, password database, TLS keys, the AI
# runtime state tree, the OCC session store).
ENTRIES = {
    "etc": {"kind": "dir", "mode": 0o755},
    "etc/hostname": {"data": b"factory\n"},
    "etc/motd": {"data": b"welcome\n"},
    "etc/shadow": {"data": b"root:!:19000:0:99999:7:::\n"},
    "etc/aikernel": {"kind": "dir", "mode": 0o755},
    "etc/aikernel/api-token": {"data": b"0123456789abcdef0123456789abcdef\n"},
    "usr": {"kind": "dir", "mode": 0o755},
    "usr/bin": {"kind": "dir", "mode": 0o755},
    "usr/bin/tool": {"data": b"#!/bin/sh\necho tool\n", "mode": 0o755},
    "usr/bin/tool-link": {"kind": "symlink", "link": "tool"},
    "var": {"kind": "dir", "mode": 0o755},
    "var/blob": {"data": b"payload-bytes\n" * 4},
    "var/blob-alias": {"kind": "hardlink", "link": "var/blob"},
    "var/ai": {"kind": "dir", "mode": 0o755},
    "var/ai/work": {"kind": "dir", "mode": 0o755},
    # the secret classes added after the acceptance review: TLS keys, the
    # AI runtime state tree, and the OCC session store with its snapshots
    "etc/aikernel/tls": {"kind": "dir", "mode": 0o700},
    "etc/aikernel/tls/server.key": {"data": b"fixture-not-a-key\n"},
    "root": {"kind": "dir", "mode": 0o750},
    "root/.aikernel": {"kind": "dir", "mode": 0o700},
    "root/.aikernel/config.toml": {"data": b"[provider]\napi_key=k\n"},
    "root/.occ": {"kind": "dir", "mode": 0o700},
    "root/.occ/store.db": {"data": b"occ-session-store\n"},
    "home": {"kind": "dir", "mode": 0o755},
    "home/admin": {"kind": "dir", "mode": 0o750},
    "home/admin/.aikernel": {"kind": "dir", "mode": 0o700},
    "home/admin/.aikernel/token": {"data": b"desktop-seat-token\n"},
    "home/admin/.occ": {"kind": "dir", "mode": 0o700},
    "home/admin/.occ/snapshot": {"data": b"whole-file-snapshot\n"},
}

with tempfile.TemporaryDirectory() as td:
    tmp = Path(td)
    uid, gid = os.getuid(), os.getgid()

    tar_path = tmp / "rootfs.tar"
    make_tar(tar_path, ENTRIES, uid, gid)
    tree = tmp / "tree"
    build_tree(tree, ENTRIES)

    # -- table producers ----------------------------------------------------
    # 1) the tar gauge: compare_rootfs reuse, columns and encoding
    check(manifest.compare_rootfs is compare_rootfs,
          "image_manifest reuses compare_rootfs (one gauge)")
    check(manifest.HEADER == "path\t" + "\t".join(compare_rootfs.FIELDS),
          "header is path plus the seven FIELDS columns")
    records = manifest.table_from_tar(tar_path)
    check(records["etc/hostname"] == {
        "type": "file", "mode": 0o644, "uid": uid, "gid": gid,
        "link": "", "size": 8,
        "sha256": hashlib.sha256(b"factory\n").hexdigest()},
        "regular file record matches the gauge")
    check(records["etc"]["type"] == "dir" and records["etc"]["size"] == 0
          and records["etc"]["sha256"] == "",
          "directory carries size 0 and no digest")
    check(records["usr/bin/tool-link"]["type"] == "symlink"
          and records["usr/bin/tool-link"]["link"] == "tool"
          and records["usr/bin/tool-link"]["size"] == 0,
          "symlink carries its target and size 0")
    check(records["var/blob-alias"]["type"] == "hardlink"
          and records["var/blob-alias"]["link"] == "var/blob"
          and records["var/blob-alias"]["size"] == 0
          and records["var/blob-alias"]["sha256"] == "",
          "hardlink points at the first path and carries no digest")

    # 2) the tree gauge produces the same records
    tree_records, stats = manifest.table_from_tree(tree)
    check(tree_records == records,
          "collect --root and the tar gauge agree on the same fixture")
    check(stats["unreadable_files"] == 0 and stats["unlistable_dirs"] == 0,
          "fixture is fully readable")

    # 3) byte-identical tables over two runs
    out1, out2 = tmp / "a1.tsv", tmp / "a2.tsv"
    manifest.write_table(records, out1)
    manifest.write_table(manifest.table_from_tar(tar_path), out2)
    check(out1.read_bytes() == out2.read_bytes(),
          "two tar runs are byte-identical")
    out3, out4 = tmp / "c1.tsv", tmp / "c2.tsv"
    manifest.write_table(manifest.table_from_tree(tree)[0], out3)
    manifest.write_table(manifest.table_from_tree(tree)[0], out4)
    check(out3.read_bytes() == out4.read_bytes(),
          "two tree runs are byte-identical")

    # 4) secret paths: sha256 column "-", content never hashed
    check(records["etc/shadow"]["sha256"] == "-",
          "password database carries no digest in the tar table")
    check(records["etc/aikernel/api-token"]["sha256"] == "-",
          "api token carries no digest in the tar table")
    check(records["etc/aikernel/tls/server.key"]["sha256"] == "-",
          "TLS private key carries no digest in the tar table")
    check(records["root/.aikernel/config.toml"]["sha256"] == "-"
          and records["home/admin/.aikernel/token"]["sha256"] == "-",
          "AI runtime state tree carries no digest in the tar table")
    check(records["root/.occ/store.db"]["sha256"] == "-"
          and records["home/admin/.occ/snapshot"]["sha256"] == "-",
          "OCC session store and snapshot carry no digest in the tar table")
    check(tree_records["etc/shadow"]["sha256"] == "-"
          and tree_records["etc/aikernel/api-token"]["sha256"] == "-"
          and tree_records["etc/aikernel/tls/server.key"]["sha256"] == "-"
          and tree_records["root/.aikernel/config.toml"]["sha256"] == "-"
          and tree_records["root/.occ/store.db"]["sha256"] == "-"
          and tree_records["home/admin/.aikernel/token"]["sha256"] == "-"
          and tree_records["home/admin/.occ/snapshot"]["sha256"] == "-",
          "secret paths of every class carry no digest in the tree table")
    check(records["etc/shadow"]["size"] == len(b"root:!:19000:0:99999:7:::\n"),
          "secret files still carry their size")
    check(records["etc/hostname"]["sha256"] != "",
          "non-secret files keep their digest")

    # 5) escaping round-trip
    weird_dir = tmp / "esc"
    (weird_dir / "we\tird\\name").parent.mkdir(parents=True)
    (weird_dir / "we\tird\\name").write_bytes(b"x\n")
    weird_records, _ = manifest.table_from_tree(weird_dir)
    weird_out = tmp / "esc.tsv"
    manifest.write_table(weird_records, weird_out)
    back = manifest.load_table(weird_out)
    check("we\tird\\name" in back and back["we\tird\\name"]["sha256"]
          == __import__("hashlib").sha256(b"x\n").hexdigest(),
          "tab and backslash in a path survive the table round-trip")

    # -- compare ------------------------------------------------------------
    # 6) the four difference classes are each reported once
    a = manifest.load_table(out1)
    b = {k: dict(v) for k, v in a.items()}
    del b["etc/motd"]                                   # only-a
    b["var/extra"] = {"type": "file", "mode": 0o644, "uid": 0, "gid": 0,
                      "link": "", "size": 4,
                      "sha256": "0" * 64}               # only-b
    b["etc/hostname"]["mode"] = 0o600                   # meta
    b["var/blob"] = dict(b["var/blob"], sha256="f" * 64)  # content
    b["usr/bin/tool-link"] = dict(b["usr/bin/tool-link"],
                                  link="other")         # link
    tab_a, tab_b = tmp / "ta.tsv", tmp / "tb.tsv"
    manifest.write_table(a, tab_a)
    manifest.write_table(b, tab_b)
    diffs = manifest.diff_tables(a, b)
    classes = sorted(item["class"] for item in diffs)
    check(classes == ["content", "link", "meta", "only-a", "only-b"],
          "each of the four classes is reported: %r" % classes)
    by_class = {item["class"]: item["path"] for item in diffs}
    check(by_class["only-a"] == "etc/motd" and by_class["only-b"] == "var/extra"
          and by_class["meta"] == "etc/hostname"
          and by_class["content"] == "var/blob"
          and by_class["link"] == "usr/bin/tool-link",
          "each difference names its path")

    # 7) rules table: every difference ruled -> rc 0; write the rules in the
    # shipped format and exercise first-match-wins
    rules_path = tmp / "rules.tsv"
    rules_path.write_text(
        "# comment lines are skipped\n"
        "etc/motd\tonly-a\tfirst-boot\tfixture-evidence:1\n"
        "var/extra\tonly-b\tinstaller\tfixture-evidence:2\n"
        "etc/hostname\tmeta\tinstaller\tfixture-evidence:3\n"
        "var/blob\tcontent\tfirst-boot\tfixture-evidence:4\n"
        "usr/bin/tool-link\tlink\tinstaller\tfixture-evidence:5\n",
        encoding="utf-8")
    rules = manifest.load_rules(rules_path)
    check(len(rules) == 5, "rules loader skips comments")
    check(all(manifest.rule_for(item, rules) for item in diffs),
          "every fixture difference matches its rule")
    proc = subprocess.run(
        [sys.executable, "-B", str(TOOL), "compare", str(tab_a), str(tab_b),
         "--expect", str(rules_path), "--out-txt", str(tmp / "r.txt"),
         "--out-tsv", str(tmp / "r.tsv")],
        capture_output=True, text=True)
    check(proc.returncode == 0, "all differences ruled -> rc 0")
    check("RESULT PASS" in proc.stdout, "ruled run reports PASS")
    tsv_rows = (tmp / "r.tsv").read_text(encoding="utf-8").splitlines()
    check(len(tsv_rows) == 6 and tsv_rows[0].startswith("path\t"),
          "differences TSV has one row per difference plus header")
    ruled_row = [row for row in tsv_rows[1:]
                 if row.split("\t")[0] == "var/blob"][0].split("\t")
    check(ruled_row[4] == "first-boot" and ruled_row[5] == "fixture-evidence:4",
          "ruled row carries reason and evidence")
    check((tmp / "r.txt").read_text(encoding="utf-8") == proc.stdout,
          "the report file equals the stdout report")

    # 8) without a matching rule the comparison fails closed
    empty_rules = tmp / "empty-rules.tsv"
    empty_rules.write_text("# nothing but comments\n", encoding="utf-8")
    proc = subprocess.run(
        [sys.executable, "-B", str(TOOL), "compare", str(tab_a), str(tab_b),
         "--expect", str(empty_rules)],
        capture_output=True, text=True)
    check(proc.returncode == 1, "unruled differences fail (rc %d)"
          % proc.returncode)
    check("RESULT FAIL" in proc.stdout and "unruled=5" in proc.stdout,
          "unruled differences fail the comparison")
    check("UNRULED etc/motd only-a" in proc.stdout,
          "the unruled list names path and class")

    # 9) the shipped rules file parses and its classes are valid
    shipped = manifest.load_rules(manifest.DEFAULT_RULES)
    check(len(shipped) >= 60, "shipped rules table loads (%d rules)"
          % len(shipped))
    check(all(rule["class"] in manifest.DIFF_CLASSES + ("*",)
              for rule in shipped), "shipped rule classes are valid")
    check(all(rule["evidence"] and rule["evidence"] != "-"
              for rule in shipped), "every shipped rule carries evidence")

    # 9b) the 2026-12-13 additions: the shipped table gained an addition
    # block (proposals P1..P25 of the manifest-20261213 attribution, in the
    # review-narrowed forms) and a separate bench-expectation table holds
    # the bench injections, so the main table stays fail closed on them.
    bench_path = HERE / "image_manifest_bench_expect.tsv"
    check(bench_path.is_file(), "bench-expect table exists")
    if not bench_path.is_file():
        bench_path = tmp / "missing-bench.tsv"
        bench_path.write_text("", encoding="utf-8")
    bench = manifest.load_rules(bench_path)
    check(len(bench) >= 40, "bench-expect table loads (%d rules)"
          % len(bench))
    check(all(rule["class"] in manifest.DIFF_CLASSES + ("*",)
              for rule in bench), "bench-expect rule classes are valid")
    check(all(rule["reason"] == "bench" and rule["evidence"]
              for rule in bench),
          "every bench-expect row carries reason=bench and evidence")

    # 9c) the added rows must not widen: a match without any directory
    # separator (a bare top-level name) or a wildcard/empty match would
    # silence a whole subtree, so widening a rule must turn this test red.
    marker = "# --- added 2026-12-13"
    main_text = manifest.DEFAULT_RULES.read_text(encoding="utf-8")
    check(marker in main_text,
          "main table carries the 2026-12-13 addition block")
    tail = main_text[main_text.index(marker):] if marker in main_text else ""
    added_file = tmp / "added-rules.tsv"
    added_file.write_text(tail, encoding="utf-8")
    added = manifest.load_rules(added_file)
    check(len(added) >= 30, "addition block loads (%d rules)" % len(added))
    widened = [rule["match"] for rule in added + bench
               if "/" not in rule["match"]
               or rule["match"] in ("", "*", "/", ".")]
    check(not widened, "no whole-tree rows among the additions: %r"
          % widened)
    wildcard = [rule["match"] for rule in added + bench
                if any(ch in rule["match"] for ch in "*?[")]
    check(not wildcard, "no wildcard characters in added matches: %r"
          % wildcard)

    # 9d) end to end on synthetic tables: a bench injection alone stays red
    # under the main table and passes only once the bench table is
    # appended; a product file changed in neither table stays red in both
    # runs.
    iso_tbl = tmp / "bench-iso.tsv"
    bench_tbl = tmp / "bench-machine.tsv"
    prod_tbl = tmp / "bench-machine-prod.tsv"
    bench_records = dict(a)
    bench_records["root/bat.sh"] = {"type": "file", "mode": 0o700,
                                    "uid": 0, "gid": 0, "link": "",
                                    "size": 4, "sha256": "a" * 64}
    prod_records = dict(bench_records)
    prod_records["etc/motd"] = dict(a["etc/motd"], sha256="b" * 64)
    manifest.write_table(a, iso_tbl)
    manifest.write_table(bench_records, bench_tbl)
    manifest.write_table(prod_records, prod_tbl)
    merged_path = tmp / "merged-expect.tsv"
    merged_path.write_text(
        main_text + bench_path.read_text(encoding="utf-8"), encoding="utf-8")

    def run_compare(expect_path, machine_tbl):
        return subprocess.run(
            [sys.executable, "-B", str(TOOL), "compare", str(iso_tbl),
             str(machine_tbl), "--expect", str(expect_path)],
            capture_output=True, text=True)

    base_run = run_compare(manifest.DEFAULT_RULES, bench_tbl)
    check(base_run.returncode == 1
          and "UNRULED root/bat.sh only-b" in base_run.stdout,
          "bench injection stays unruled under the main table alone")
    merged_run = run_compare(merged_path, bench_tbl)
    check(merged_run.returncode == 0 and "RESULT PASS" in merged_run.stdout,
          "bench injection passes once the bench table is appended")
    prod_run = run_compare(merged_path, prod_tbl)
    check(prod_run.returncode == 1
          and "UNRULED etc/motd content" in prod_run.stdout
          and "UNRULED root/bat.sh" not in prod_run.stdout,
          "a product content change in neither table still fails after "
          "the merge")

    # -- collector ----------------------------------------------------------
    # 10) image_collect.sh --root produces the same table as collect --root
    col_out = tmp / "collect.tsv"
    proc = subprocess.run([sys.executable, "-B", str(TOOL), "collect",
                           "--root", str(tree), "--out", str(col_out)],
                          capture_output=True, text=True)
    check(proc.returncode == 0, "collect --root runs (rc %d)" % proc.returncode)
    sh_out = tmp / "shell.tsv"
    with open(sh_out, "wb") as sink:
        proc = subprocess.run(["sh", str(COLLECTOR), "--root", str(tree)],
                              stdout=sink, stderr=subprocess.PIPE, text=True)
    check(proc.returncode == 0,
          "image_collect.sh --root runs (rc %d, %s)"
          % (proc.returncode, proc.stderr.strip()))
    shell_table = manifest.load_table(sh_out)
    check(shell_table == manifest.load_table(col_out),
          "collector and collect --root yield the same table")
    check(sh_out.read_bytes() == col_out.read_bytes(),
          "collector output is byte-identical to the collect table")
    text = sh_out.read_text(encoding="utf-8")
    check(text.startswith(manifest.HEADER + "\n"),
          "collector emits the shared header")
    lines = text.splitlines()[1:]
    check(lines == sorted(lines), "collector output is sorted by path")

    # 11) the collector keeps the secret list of the Python tool
    sample = tmp / "secrets"
    build_tree(sample, ENTRIES)
    secrets_out = tmp / "secrets.tsv"
    with open(secrets_out, "wb") as sink:
        subprocess.run(["sh", str(COLLECTOR), "--root", str(sample)],
                       stdout=sink, check=True)
    shell_records = manifest.load_table(secrets_out)
    check(shell_records["etc/shadow"]["sha256"] == "-"
          and shell_records["etc/aikernel/api-token"]["sha256"] == "-"
          and shell_records["etc/hostname"]["sha256"] != "",
          "collector records secret files as path and size only")
    check(shell_records["etc/aikernel/tls/server.key"]["sha256"] == "-",
          "collector records TLS private keys as path and size only")
    check(shell_records["root/.aikernel/config.toml"]["sha256"] == "-"
          and shell_records["home/admin/.aikernel/token"]["sha256"] == "-",
          "collector records the AI runtime state tree as path and size only")
    check(shell_records["root/.occ/store.db"]["sha256"] == "-"
          and shell_records["home/admin/.occ/snapshot"]["sha256"] == "-",
          "collector records the OCC session store as path and size only")
    probes = ("etc/aikernel/api-token", "etc/ssh/ssh_host_ed25519_key",
              "etc/aikernel/console-gate",
              "var/lib/aikernel/console-gate.last.vga",
              "root/.ssh/authorized_keys", "home/admin/.ssh/id_ed25519",
              "etc/shadow", "etc/shadow-", "etc/gshadow",
              "etc/gshadow-", "var/lib/ollama/.ollama/id_ed25519",
              "etc/aikernel/tls/server.key", "etc/aikernel/tls/server.crt",
              "root/.aikernel/config.toml", "home/admin/.aikernel/token",
              "root/.occ/store.db", "home/admin/.occ/snapshot")
    uncovered = [probe for probe in probes
                 if not any(fnmatch.fnmatchcase(probe, pattern)
                            for pattern in manifest.SECRET_PATTERNS)]
    check(not uncovered, "secret list covers the workorder classes: %r"
          % uncovered)

    # 12) usage errors
    proc = subprocess.run([sys.executable, "-B", str(TOOL), "collect",
                           "--root", str(tmp / "missing"), "--out",
                           str(tmp / "x.tsv")], capture_output=True, text=True)
    check(proc.returncode == 2, "missing --root fails with rc 2")
    check(not (tmp / "x.tsv").exists(), "failed run wrote no table")

print("test_image_manifest: %d checks, %s"
      % (checks, "FAIL" if fails else "all pass"))
sys.exit(1 if fails else 0)
