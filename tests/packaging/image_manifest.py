#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Per-file manifest of an AIKernel image and reconciliation of two tables.

Workorder V: one entry point, three subcommands.

  image_manifest.py from-iso <iso> --out <tsv>
      Full per-file table of /rootfs-factory.tar inside the ISO.  The table
      is produced with compare_rootfs.extract_iso() and compare_rootfs.scan()
      (the edition-comparison gauge, not a second one) and carries the path
      plus the seven FIELDS columns, sorted by path.
  image_manifest.py collect --root <dir> --out <tsv>
      The same table from a directory tree (a staged root or the mounted
      disk of a suspended machine).  Read-only: nothing under --root is
      written or opened for writing.
  image_manifest.py compare <a.tsv> <b.tsv> [--expect <rules.tsv>]
                          [--out-txt <file>] [--out-tsv <file>]
      Four difference classes: only-a, only-b (path on one side), meta
      (type/mode/uid/gid changed), content (sha256 changed), link (link
      target changed).  Every difference must match a rule of the rules
      table; unmatched differences fail closed with exit 1 (same policy as
      compare_rootfs.py).  Rules default to
      tests/packaging/image_manifest_rules.tsv.

Gauge rules (workorder): no clock value and no machine path in any output,
so two runs over the same ISO or the same tree are byte-identical.  Secret
files (API token, SSH host keys, console gate credentials, user .ssh,
password databases, ollama identity key) are recorded as path and size
only: their sha256 column is "-" and their content is never hashed into
any output.
"""
import argparse
import fnmatch
import hashlib
import os
import stat as statmod
import sys
import tarfile
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compare_rootfs

HEADER = "path\t" + "\t".join(compare_rootfs.FIELDS)
DIFF_CLASSES = ("only-a", "only-b", "meta", "content", "link")
DEFAULT_RULES = Path(__file__).resolve().parent / "image_manifest_rules.tsv"

# Secret-class paths (relative, no leading slash).  The sha256 column is "-"
# for these and the content is never read into any output.  Keep in sync
# with image_collect.sh (its copy is authoritative on the machine); the
# test asserts the two lists agree.
#   etc/aikernel/api-token      installer token (aik-install-exec.sh:354-366)
#   etc/ssh/ssh_host_*          first-boot host keys (ssh-keygen.service:11)
#   etc/aikernel/console-gate   gate credentials 0640 root:aik-gate
#                               (user/console/tui/tui_gate.c:46)
#   var/lib/aikernel/...last*   per-seat login memory (tui_gate.c:471)
#   root/.ssh/*, home/*/.ssh/*  user key material (aik-install-infra.sh:56-62)
#   etc/shadow[-], gshadow[-]   password hashes (gate SETUP, admin account)
#   var/lib/ollama/.ollama/...  ollama first-start identity key
#                               (build/factory_tree_inventory.py:210-215)
#   etc/aikernel/tls*           TLS private keys: aik-cert-gen writes
#                               server.key (0600)
#                               (factory/usr/local/sbin/aik-cert-gen:48,51;
#                               factory/etc/systemd/system/aik-tls-gateway.service:11)
#   root/.aikernel/*,           AI runtime state tree (provider keys, audit
#   home/*/.aikernel/*          ledger, desktop seat tokens may land here;
#                               tests/packaging/edition_acceptance.py:27-33)
#   root/.occ/*,                session store and write-ahead snapshots,
#   home/*/.occ/*               which are whole-file copies and may embed
#                               key material (edition_acceptance.py:27-33)
SECRET_PATTERNS = (
    "etc/aikernel/api-token",
    "etc/ssh/ssh_host_*",
    "etc/aikernel/console-gate",
    "var/lib/aikernel/console-gate.last*",
    "root/.ssh/*",
    "home/*/.ssh/*",
    "etc/shadow", "etc/shadow-",
    "etc/gshadow", "etc/gshadow-",
    "var/lib/ollama/.ollama/id_ed25519*",
    "etc/aikernel/tls*",
    "root/.aikernel/*",
    "home/*/.aikernel/*",
    "root/.occ/*",
    "home/*/.occ/*",
)

SECRET_MARK = "-"


def is_secret(path):
    return any(fnmatch.fnmatchcase(path, pattern)
               for pattern in SECRET_PATTERNS)


# ---------------------------------------------------------------------------
# gauge: esc/unesc keep tab, newline and backslash out of the TSV columns
# ---------------------------------------------------------------------------
def esc(text):
    return (str(text).replace("\\", "\\\\")
            .replace("\t", "\\t").replace("\n", "\\n"))


def unesc(text):
    out = []
    index = 0
    while index < len(text):
        char = text[index]
        if char == "\\" and index + 1 < len(text):
            nxt = text[index + 1]
            if nxt == "t":
                out.append("\t")
                index += 2
                continue
            if nxt == "n":
                out.append("\n")
                index += 2
                continue
            if nxt == "\\":
                out.append("\\")
                index += 2
                continue
        out.append(char)
        index += 1
    return "".join(out)


# ---------------------------------------------------------------------------
# table producers
# ---------------------------------------------------------------------------
def table_from_tar(tar_path):
    """records from a rootfs tar via compare_rootfs.scan(); secret entries
    keep path and size only.  Non-file members carry size 0 in every
    producer of this gauge (a directory's st_size is filesystem dependent
    and would break ISO-vs-machine comparison)."""
    records, _ = compare_rootfs.scan(tar_path)
    for path, record in records.items():
        if record["type"] != "file":
            record["size"] = 0
        elif is_secret(path):
            # the "-" mark belongs to regular files only: a directory has
            # no content, so its sha256 stays empty in every producer
            record["sha256"] = SECRET_MARK
    return records


def table_from_tree(root):
    """records from a directory tree, same shape and encoding as
    compare_rootfs.scan() produces for a tar.  Read-only.  Regular files
    are hashed except secret-class ones (sha256 stays "-").  The first
    path carrying an inode is the file; later paths become hardlink
    records pointing at the first path (tar semantics)."""
    records = {}
    inodes = {}
    stats = {"unreadable_files": 0, "unlistable_dirs": 0}

    def digest(full, record):
        try:
            with open(full, "rb") as fh:
                hasher = hashlib.sha256()
                while True:
                    chunk = fh.read(1 << 20)
                    if not chunk:
                        break
                    hasher.update(chunk)
            record["sha256"] = hasher.hexdigest()
        except OSError:
            stats["unreadable_files"] += 1

    def add(rel, full, st):
        kind = ("file" if statmod.S_ISREG(st.st_mode) else
                "dir" if statmod.S_ISDIR(st.st_mode) else
                "symlink" if statmod.S_ISLNK(st.st_mode) else "other")
        key = (st.st_dev, st.st_ino) if kind == "file" else None
        if key is not None and key in inodes:
            kind = "hardlink"
        record = {"type": kind, "mode": st.st_mode & 0o7777,
                  "uid": st.st_uid, "gid": st.st_gid, "link": "",
                  "size": st.st_size if kind == "file" else 0,
                  "sha256": ""}
        if kind == "hardlink":
            record["link"] = inodes[key]
            record["size"] = 0
        elif kind == "symlink":
            try:
                record["link"] = os.readlink(full)
            except OSError:
                stats["unreadable_files"] += 1
        elif kind == "file":
            inodes[key] = rel
            record["sha256"] = SECRET_MARK if is_secret(rel) else ""
            if record["sha256"] == "":
                digest(full, record)
        records[rel] = record
        return record

    def walk(rel):
        full = os.path.join(root, rel) if rel else root
        try:
            names = sorted(os.listdir(full))
        except OSError:
            stats["unlistable_dirs"] += 1
            return
        for name in names:
            path = rel + "/" + name if rel else name
            entry = os.path.join(root, path)
            try:
                st = os.lstat(entry)
            except OSError:
                stats["unreadable_files"] += 1
                continue
            record = add(path, entry, st)
            if record["type"] == "dir":
                walk(path)

    walk("")
    return records, stats


def write_table(records, out_path):
    lines = [HEADER]
    for path in sorted(records):
        record = records[path]
        lines.append("\t".join([
            esc(path), record["type"], str(record["mode"]),
            str(record["uid"]), str(record["gid"]), esc(record["link"]),
            str(record["size"]), record["sha256"]]))
    with open(out_path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(lines) + "\n")


# ---------------------------------------------------------------------------
# table and rule readers
# ---------------------------------------------------------------------------
def load_table(path):
    records = {}
    with open(path, "r", encoding="utf-8", newline="") as fh:
        header = fh.readline().rstrip("\n")
        if header != HEADER:
            raise SystemExit("not an image manifest table: %s" % path)
        for line in fh:
            line = line.rstrip("\n")
            if not line:
                continue
            fields = line.split("\t")
            if len(fields) != 8:
                raise SystemExit("bad table row (%d fields): %r"
                                 % (len(fields), line))
            path_text, type_text, mode, uid, gid, link, size, sha = fields
            records[unesc(path_text)] = {
                "type": type_text, "mode": int(mode), "uid": int(uid),
                "gid": int(gid), "link": unesc(link), "size": int(size),
                "sha256": sha}
    return records


def load_rules(path):
    rules = []
    with open(path, "r", encoding="utf-8", newline="") as fh:
        for line in fh:
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            fields = line.split("\t")
            if len(fields) != 4:
                raise SystemExit("bad rule row (%d fields): %r"
                                 % (len(fields), line))
            match, diff_class, reason, evidence = fields
            if diff_class not in DIFF_CLASSES + ("*",):
                raise SystemExit("bad rule class %r" % diff_class)
            rules.append({"match": match, "class": diff_class,
                          "reason": reason, "evidence": evidence})
    return rules


def rule_for(difference, rules):
    """First rule whose class matches and whose matcher covers the path.
    The matcher uses compare_rootfs.is_allowed (exact path or prefix)."""
    for rule in rules:
        if rule["class"] not in ("*", difference["class"]):
            continue
        if compare_rootfs.is_allowed(difference["path"], [rule["match"]]):
            return rule
    return None


# ---------------------------------------------------------------------------
# compare
# ---------------------------------------------------------------------------
def diff_tables(table_a, table_b):
    """One row per (path, class); four classes as the workorder defines."""
    differences = []
    for path in sorted(set(table_a) | set(table_b)):
        record_a = table_a.get(path)
        record_b = table_b.get(path)
        if record_a is None:
            differences.append({"path": path, "class": "only-b",
                                "detail": "absent in a"})
            continue
        if record_b is None:
            differences.append({"path": path, "class": "only-a",
                                "detail": "absent in b"})
            continue
        meta = [field for field in ("type", "mode", "uid", "gid")
                if record_a[field] != record_b[field]]
        if meta:
            details = []
            for field in meta:
                details.append("%s %r->%r" % (field, record_a[field],
                                              record_b[field]))
            differences.append({"path": path, "class": "meta",
                                "detail": " ".join(details)})
        if record_a["sha256"] != record_b["sha256"]:
            differences.append({
                "path": path, "class": "content",
                "detail": "sha256 %s->%s" % (record_a["sha256"],
                                             record_b["sha256"])})
        if record_a["link"] != record_b["link"]:
            differences.append({
                "path": path, "class": "link",
                "detail": "link %r->%r" % (record_a["link"],
                                           record_b["link"])})
    return differences


def compare_text(differences, hits, unmatched):
    lines = []
    counts = {}
    for item in differences:
        counts[item["class"]] = counts.get(item["class"], 0) + 1
    lines.append("== image manifest reconciliation ==")
    lines.append("differences total=%d %s"
                 % (len(differences),
                    " ".join("%s=%d" % (key, counts[key])
                             for key in sorted(counts))))
    for name in sorted(hits):
        lines.append("rule %s hits=%d" % (name, hits[name]))
    lines.append("unruled=%d" % len(unmatched))
    for item in unmatched[:100]:
        lines.append("UNRULED %s %s %s" % (item["path"], item["class"],
                                           item["detail"]))
    if len(unmatched) > 100:
        lines.append("... %d more unruled" % (len(unmatched) - 100))
    lines.append("RESULT %s"
                 % ("FAIL" if unmatched else "PASS"))
    return "\n".join(lines) + "\n"


def compare_tsv(differences, rules):
    lines = ["path\tclass\tdetail\truled\treason\tevidence"]
    for item in differences:
        rule = rule_for(item, rules)
        lines.append("\t".join([
            esc(item["path"]), item["class"], esc(item["detail"]),
            "1" if rule else "0",
            esc(rule["reason"]) if rule else "",
            esc(rule["evidence"]) if rule else ""]))
    return "\n".join(lines) + "\n"


def cmd_compare(args):
    table_a = load_table(args.a)
    table_b = load_table(args.b)
    rules = load_rules(args.expect if args.expect else DEFAULT_RULES)
    differences = diff_tables(table_a, table_b)
    unmatched = [item for item in differences if rule_for(item, rules) is None]
    hits = {}
    for item in differences:
        rule = rule_for(item, rules)
        if rule:
            name = "%s %s" % (rule["match"], rule["class"])
            hits[name] = hits.get(name, 0) + 1
    text = compare_text(differences, hits, unmatched)
    if args.out_txt:
        with open(args.out_txt, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
    if args.out_tsv:
        with open(args.out_tsv, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(compare_tsv(differences, rules))
    sys.stdout.write(text)
    return 1 if unmatched else 0


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = parser.add_subparsers(dest="command", required=True)

    iso = sub.add_parser("from-iso", help="full table of the ISO's rootfs tar")
    iso.add_argument("iso", help="AIKernel ISO containing /rootfs-factory.tar")
    iso.add_argument("--out", required=True, help="TSV table to write")
    iso.add_argument("--work", help="scratch directory for the extraction "
                                    "(default: a fresh directory in tmp)")
    iso.set_defaults(func=cmd_from_iso)

    tree = sub.add_parser("collect",
                          help="same table from a directory tree (read-only)")
    tree.add_argument("--root", required=True, help="tree to scan")
    tree.add_argument("--out", required=True, help="TSV table to write")
    tree.set_defaults(func=cmd_collect)

    cmp_ = sub.add_parser("compare", help="reconcile two tables")
    cmp_.add_argument("a", help="first table (e.g. the ISO table)")
    cmp_.add_argument("b", help="second table (e.g. the machine table)")
    cmp_.add_argument("--expect", help="rules TSV (default: %s)" % DEFAULT_RULES)
    cmp_.add_argument("--out-txt", help="write the human report here")
    cmp_.add_argument("--out-tsv", help="write the differences TSV here")
    cmp_.set_defaults(func=cmd_compare)

    args = parser.parse_args(argv)
    return args.func(args)


def cmd_from_iso(args):
    work = Path(args.work) if args.work else Path(tempfile.mkdtemp(
        prefix="image-manifest-"))
    tar_path = compare_rootfs.extract_iso(Path(args.iso),
                                          work / "rootfs-factory.tar")
    records = table_from_tar(tar_path)
    write_table(records, args.out)
    print("rows=%d" % len(records))
    return 0


def cmd_collect(args):
    root = os.path.abspath(args.root)
    if not os.path.isdir(root):
        print("not a directory: %s" % args.root, file=sys.stderr)
        return 2
    records, stats = table_from_tree(root)
    write_table(records, args.out)
    print("rows=%d unreadable_files=%d unlistable_dirs=%d"
          % (len(records), stats["unreadable_files"],
             stats["unlistable_dirs"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
