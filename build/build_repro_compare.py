#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""OPS-04: compare two build trees artifact by artifact (read-only).

  build_repro_compare.py --a DIR --b DIR [--paths FILE | --repo DIR] [--extra PATH]
                          [--origin-a DIR] [--origin-b DIR]
                          [--criterion identical|alloc] [--verbose]
  build_repro_compare.py --selftest

DIR is the root of a build tree; every artifact is taken at the same
repository-relative path from both.  The artifact list comes from --paths (one
path per line, '#' starts a comment) or, by default, from WORLD_ARTIFACTS in
the top-level Makefile of --repo (default: --a), so the list has one owner;
$(NAME) references are expanded from plain assignments in that Makefile.
--extra (repeatable) adds artifacts to the default list, for products the list
does not name (aik-ime is conditional and is verified by the world recipe).

--origin-a / --origin-b name the directories the compilers ran in.  They
default to --a / --b; pass them when the files under comparison are preserved
copies that live somewhere else.

Verdict per artifact
  IDENTICAL       same bytes (or, for symlinks, same target)
  ALLOC-IDENTICAL bytes differ, but every section loaded at run time
                  (SHF_ALLOC) is equal except the build-id note
  ALLOC-DIFFERS   at least one loaded section other than the build-id differs
  LINK-DIFFERS    symlinks with different targets
  MISSING         absent on one side (or a link on one side, a file on the other)
  NON-ELF-DIFFERS not a parsable ELF64 file, and the bytes differ

For the two ALLOC verdicts the tool says where the bytes differ: which
sections, grouped as build-id / debug / comment / symbols / other; how many
strings in the differing debug sections carry the path of tree A or of tree B
(the absolute source directory the compiler records); and whether any loaded
section carries such a path (the __FILE__ kind of leak).  --verbose adds, for
every differing debug section, a few strings that exist on one side only.

Exit code: 0 when the chosen criterion holds for every artifact, 1 when it
does not, 2 on a usage or input error.  --criterion identical is the default;
alloc accepts IDENTICAL and ALLOC-IDENTICAL.  Nothing is written anywhere.
Facts and the release options are in docs/architecture/engineering/build-reproducibility.md.
"""
import argparse
import os
import re
import struct
import sys

SHF_ALLOC = 0x2
SHT_NOBITS = 8
BUILD_ID = ".note.gnu.build-id"
VERDICTS = ("IDENTICAL", "ALLOC-IDENTICAL", "ALLOC-DIFFERS", "LINK-DIFFERS", "MISSING",
            "NON-ELF-DIFFERS")
GROUPS = ("build-id", "debug", "comment", "symbols", "other")


# ---------------------------------------------------------------------------
# ELF64 section table
# ---------------------------------------------------------------------------
def elf_sections(data):
    """{name: (flags, content)} of a 64-bit little-endian ELF, or None.

    Sections that share a name are concatenated in file order.  Anything that
    is truncated or uses an encoding this parser does not read yields None."""
    if len(data) < 64 or data[:5] != b"\x7fELF\x02" or data[5] != 1:
        return None
    e_shoff, = struct.unpack_from("<Q", data, 0x28)
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x3A)
    if not e_shoff or not e_shnum or e_shstrndx >= e_shnum:
        return None
    if e_shentsize < 64 or e_shoff + e_shnum * e_shentsize > len(data):
        return None

    def header(index):
        base = e_shoff + index * e_shentsize
        name, sh_type = struct.unpack_from("<II", data, base)
        flags, = struct.unpack_from("<Q", data, base + 8)
        offset, size = struct.unpack_from("<QQ", data, base + 0x18)
        return name, sh_type, flags, offset, size

    str_name, _type, _flags, str_off, str_size = header(e_shstrndx)
    if str_off + str_size > len(data):
        return None
    table = data[str_off:str_off + str_size]
    out = {}
    for index in range(e_shnum):
        name_off, sh_type, flags, offset, size = header(index)
        # SHT_NOBITS sections take no file space; after strip their offset may
        # reach past the end of the file, which is legal.
        if sh_type != SHT_NOBITS and offset + size > len(data):
            return None
        stop = table.find(b"\0", name_off)
        name = table[name_off:stop if stop >= 0 else None].decode("latin-1")
        content = b"" if sh_type == SHT_NOBITS else data[offset:offset + size]
        if name in out:
            out[name] = (out[name][0] | flags, out[name][1] + content)
        else:
            out[name] = (flags, content)
    return out


def strings_in(blob, minimum=6):
    return re.findall(rb"[\x20-\x7e]{%d,}" % minimum, blob)


def bare(name):
    """Section name without the @A / @B mark used for one-sided sections."""
    return name[:-2] if name.endswith(("@A", "@B")) else name


def group(name):
    if name == BUILD_ID:
        return "build-id"
    if name.startswith((".debug", ".zdebug", ".line")):
        return "debug"
    if name == ".comment":
        return "comment"
    if name in (".symtab", ".strtab", ".shstrtab"):
        return "symbols"
    return "other"


def count_path(sections, names, root):
    """Strings in the named sections that contain the bytes of `root`."""
    needle = root.encode("utf-8", "surrogateescape")
    return sum(1 for name in names if name in sections
               for item in strings_in(sections[name][1]) if needle in item)


def compare_file(data_a, data_b, root_a, root_b):
    """(verdict, detail, differing) for one regular file present on both sides."""
    if data_a == data_b:
        return "IDENTICAL", "", []
    sa, sb = elf_sections(data_a), elf_sections(data_b)
    if sa is None or sb is None:
        return "NON-ELF-DIFFERS", "not a parsable ELF64 file", []
    differing = sorted(n for n in set(sa) & set(sb) if sa[n] != sb[n])
    differing += sorted(n + "@A" for n in set(sa) - set(sb))
    differing += sorted(n + "@B" for n in set(sb) - set(sa))
    loaded = []
    for name in differing:
        if name.endswith("@A"):
            flags = sa[bare(name)][0]
        elif name.endswith("@B"):
            flags = sb[bare(name)][0]
        else:
            flags = sa[name][0] | sb[name][0]
        if flags & SHF_ALLOC:
            loaded.append(name)
    # The build-id note is exempt by definition: it is a hash of the whole output.
    alloc_bad = sorted(n for n in loaded if bare(n) != BUILD_ID
                       and group(bare(n)) not in ("debug", "comment", "symbols"))
    buckets = {}
    for name in differing:
        buckets.setdefault(group(bare(name)), []).append(name)
    debug = [bare(n) for n in differing if group(bare(n)) == "debug" and "@" not in n]
    alloc_names = sorted(n for n in sa if sa[n][0] & SHF_ALLOC)
    parts = []
    if len(differing) != len(set(bare(n) for n in differing)) or any(
            n not in sa or n not in sb for n in differing):
        parts.append("sections present on one side only")
    parts += [key + ":" + ",".join(buckets[key]) for key in GROUPS if key in buckets]
    parts.append("path-strings-in-differing-debug=%d" % max(
        count_path(sa, debug, root_a), count_path(sb, debug, root_b)))
    parts.append("path-strings-in-loaded=%d" % max(
        count_path(sa, alloc_names, root_a), count_path(sb, alloc_names, root_b)))
    if alloc_bad:
        parts.append("loaded sections that differ: " + ",".join(sorted(set(alloc_bad))))
    verdict = "ALLOC-DIFFERS" if alloc_bad else "ALLOC-IDENTICAL"
    return verdict, "; ".join(parts), [n for n in differing if group(bare(n)) == "debug" and "@" not in n]


def string_delta(data_a, data_b, section):
    """Strings only in A's and only in B's copy of `section`."""
    sa, sb = elf_sections(data_a), elf_sections(data_b)
    if not sa or not sb or section not in sa or section not in sb:
        return [], []
    left = set(strings_in(sa[section][1]))
    right = set(strings_in(sb[section][1]))
    return sorted(left - right), sorted(right - left)


# ---------------------------------------------------------------------------
# tree comparison
# ---------------------------------------------------------------------------
def compare_tree(root_a, root_b, paths, origin_a=None, origin_b=None):
    """Rows of (path, verdict, detail, data_a, data_b, differing_debug).

    origin_a / origin_b are the directories the compilers ran in; they differ
    from root_a / root_b when the files under comparison are preserved copies."""
    origin_a = origin_a or root_a
    origin_b = origin_b or root_b
    rows = []
    for rel in paths:
        a, b = os.path.join(root_a, rel), os.path.join(root_b, rel)
        la, lb = os.path.islink(a), os.path.islink(b)
        if not (os.path.lexists(a) and os.path.lexists(b)):
            rows.append((rel, "MISSING", "absent on side " + ("A" if not os.path.lexists(a) else "B"),
                         None, None, []))
            continue
        if la or lb:
            if la != lb:
                rows.append((rel, "MISSING", "symlink on one side, file on the other", None, None, []))
            else:
                ta, tb = os.readlink(a), os.readlink(b)
                rows.append((rel, "IDENTICAL" if ta == tb else "LINK-DIFFERS",
                             "symlink" if ta == tb else "%s vs %s" % (ta, tb), None, None, []))
            continue
        with open(a, "rb") as fh:
            data_a = fh.read()
        with open(b, "rb") as fh:
            data_b = fh.read()
        verdict, detail, debug = compare_file(data_a, data_b, origin_a, origin_b)
        rows.append((rel, verdict, detail, data_a, data_b, debug))
    return rows


def paths_from_makefile(text):
    """WORLD_ARTIFACTS from a top-level Makefile: a backslash-continued list.

    $(NAME) references are expanded from plain single-token assignments in
    the same file; a reference that cannot be resolved is left as it is and
    will show up as MISSING."""
    match = re.search(r"(?m)^WORLD_ARTIFACTS\s*:?=\s*(.*(?:\n[ \t]+.*)*)", text)
    if not match:
        return []
    variables = dict(re.findall(r"(?m)^([A-Za-z_][A-Za-z0-9_]*)\s*:?=\s*([^\s\\]+)\s*$", text))

    def expand(path, depth=0):
        while depth < 8:
            replaced = re.sub(r"\$\(([A-Za-z_][A-Za-z0-9_]*)\)",
                              lambda m: variables.get(m.group(1), m.group(0)), path)
            if replaced == path:
                break
            path, depth = replaced, depth + 1
        return path

    return [expand(p) for p in re.split(r"\s+", match.group(1).replace("\\\n", " ")) if p]


def paths_from_file(text):
    return [line.strip() for line in text.splitlines()
            if line.strip() and not line.strip().startswith("#")]


def report(root_a, root_b, rows, criterion, verbose=False):
    counts = {}
    lines = []
    for rel, verdict, detail, data_a, data_b, debug in rows:
        counts[verdict] = counts.get(verdict, 0) + 1
        lines.append("%-16s %-44s %s" % (verdict, rel, detail))
        if verbose and data_a is not None:
            for section in debug:
                only_a, only_b = string_delta(data_a, data_b, section)
                if only_a or only_b:
                    lines.append("       %s  only in A: %s" % (section, " | ".join(
                        s.decode("latin-1")[:100] for s in only_a[:3])))
                    lines.append("       %s  only in B: %s" % (section, " | ".join(
                        s.decode("latin-1")[:100] for s in only_b[:3])))
    good = counts.get("IDENTICAL", 0) + (counts.get("ALLOC-IDENTICAL", 0) if criterion == "alloc" else 0)
    met = bool(rows) and good == len(rows)
    head = ["== OPS-04 build comparison ==",
            "criterion=%s artifacts=%d" % (criterion, len(rows)),
            "summary " + " ".join("%s=%d" % (v, counts[v]) for v in VERDICTS if v in counts),
            "RESULT: %s" % ("MET" if met else "NOT MET")]
    return "\n".join(head + lines) + "\n", met


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main(argv=None):
    parser = argparse.ArgumentParser(description="OPS-04 two-tree build comparison (read-only)")
    parser.add_argument("--a")
    parser.add_argument("--b")
    parser.add_argument("--origin-a", help="directory the compilers ran in when they built "
                                           "the files under --a (default: --a)")
    parser.add_argument("--origin-b", help="same for --b (default: --b)")
    parser.add_argument("--paths", help="file with one artifact path per line")
    parser.add_argument("--extra", action="append", default=[],
                        help="artifact to add to the default list (repeatable), "
                             "e.g. a conditional product")
    parser.add_argument("--repo", help="checkout whose Makefile lists WORLD_ARTIFACTS")
    parser.add_argument("--criterion", choices=("identical", "alloc"), default="identical")
    parser.add_argument("--verbose", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args(argv)
    if args.selftest:
        return selftest()
    if not args.a or not args.b:
        print("--a and --b are required", file=sys.stderr)
        return 2
    root_a, root_b = os.path.abspath(args.a), os.path.abspath(args.b)
    origin_a = os.path.abspath(args.origin_a or args.a)
    origin_b = os.path.abspath(args.origin_b or args.b)
    for root in (root_a, root_b):
        if not os.path.isdir(root):
            print("not a directory: %s" % root, file=sys.stderr)
            return 2
    if args.paths:
        try:
            with open(args.paths, encoding="utf-8") as fh:
                paths = paths_from_file(fh.read())
        except OSError as exc:
            print("cannot read --paths: %s" % exc, file=sys.stderr)
            return 2
        if args.extra:
            print("--extra applies to the default list, not together with --paths",
                  file=sys.stderr)
            return 2
    else:
        paths = []
        try:
            with open(os.path.join(args.repo or root_a, "Makefile"), encoding="utf-8") as fh:
                paths = paths_from_makefile(fh.read())
        except OSError:
            pass
        if not paths:
            print("no artifact list: pass --paths, or --repo with WORLD_ARTIFACTS in its Makefile",
                  file=sys.stderr)
            return 2
        paths += args.extra
    text, met = report(root_a, root_b, compare_tree(root_a, root_b, paths, origin_a, origin_b),
                       args.criterion, args.verbose)
    sys.stdout.write(text)
    return 0 if met else 1


# ---------------------------------------------------------------------------
# selftest: ELF64 fixtures built from scratch in a temporary directory
# ---------------------------------------------------------------------------
def make_elf(sections):
    """sections: list of (name, flags, content) or (name, flags, None, type)
    for a section that takes no file space (SHT_NOBITS, the .bss kind).
    Returns the file bytes."""
    names, blob, headers = b"\0", b"", []
    for entry in sections:
        name, flags, content = entry[0], entry[1], entry[2]
        sh_type = entry[3] if len(entry) > 3 else 1
        if content is None:
            headers.append((len(names), sh_type, flags, 64 + len(blob), 4096))
            names += name.encode() + b"\0"
            continue
        headers.append((len(names), sh_type, flags, 64 + len(blob), len(content)))
        names += name.encode() + b"\0"
        blob += content
    shstr_name = len(names)
    names += b".shstrtab\0"
    headers.append((shstr_name, 3, 0, 64 + len(blob), len(names)))
    blob += names
    blob += b"\0" * (-(64 + len(blob)) % 8)      # section headers are 8-byte aligned
    shoff = 64 + len(blob)
    out = bytearray(struct.pack("<16sHHIQQQIHHHHHH", b"\x7fELF\x02\x01\x01" + b"\0" * 9,
                                2, 62, 1, 0, 0, shoff, 0, 64, 0, 0, 64,
                                len(headers), len(headers) - 1))
    out += blob
    for name, sh_type, flags, offset, size in headers:
        out += struct.pack("<IIQQQQIIQQ", name, sh_type, flags, 0, offset, size, 0, 0, 1, 0)
    return bytes(out)


def selftest():
    import contextlib
    import io
    import shutil
    import tempfile
    tmp = tempfile.mkdtemp(prefix="ops04-selftest-")
    ok = True

    def verify(label, cond, extra=""):
        nonlocal ok
        print("%-5s %s%s" % ("PASS" if cond else "FAIL", label,
                             (" | " + str(extra)[:220]) if extra else ""))
        if not cond:
            ok = False

    def put(root, rel, data):
        full = os.path.join(root, rel)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as fh:
            fh.write(data)

    def snapshot(base):
        seen = []
        for folder, dirs, files in os.walk(base):
            for name in sorted(dirs) + sorted(files):
                st = os.lstat(os.path.join(folder, name))
                seen.append((os.path.relpath(os.path.join(folder, name), base),
                             st.st_mode, st.st_size, st.st_mtime_ns))
        return sorted(seen)

    try:
        a, b = os.path.join(tmp, "aaaa"), os.path.join(tmp, "b")
        code = b"\x48\x89\xe5\xc3" * 8
        gcc = b"GCC: (Ubuntu 11.4.0) 11.4.0\0"
        other_id = bytes(range(1, 21))

        def variant(debug=b"", build_id=bytes(range(20)), rodata=b"hello\0", text=code,
                    comment=gcc, extra=()):
            secs = [(".text", SHF_ALLOC, text), (".rodata", SHF_ALLOC, rodata),
                    (".comment", 0, comment),
                    (BUILD_ID, SHF_ALLOC, b"\x04\x00\x00\x00\x14\x00\x00\x00\x03\x00\x00\x00" + build_id)]
            if debug is not None:
                secs.append((".debug_line_str", 0, debug))
            secs += list(extra)
            return make_elf(secs)

        debug_a = a.encode() + b"\0" + (a + "/occ").encode() + b"\0"
        debug_b = b.encode() + b"\0" + (b + "/occ").encode() + b"\0"
        cases = {
            "same.elf": (variant(), variant()),
            "text.elf": (variant(text=code + b"\x90"), variant()),
            "debug.elf": (variant(debug=debug_a), variant(debug=debug_b, build_id=other_id)),
            "buildid.elf": (variant(), variant(build_id=other_id)),
            "comment.elf": (variant(), variant(comment=gcc + b"Linker: gold 1.16\0")),
            "leak.elf": (variant(rodata=(a + "/x.c").encode() + b"\0", build_id=other_id),
                         variant(rodata=(b + "/x.c").encode() + b"\0", build_id=bytes(range(2, 22)))),
            "nodebug.elf": (variant(debug=None), variant(debug=None, build_id=other_id)),
            "oneside.elf": (variant(debug=None), variant(debug=b"\0")),
            "oneside-loaded.elf": (variant(), variant(extra=[(".extra", SHF_ALLOC, b"x")])),
            "plain.txt": (b"same text\n" * 3, b"same text\n" * 3),
            "plain-diff.txt": (b"one\n" * 4, b"two\n" * 4),
            "broken.elf": (b"\x7fELF\x02\x01\x01" + b"\0" * 200, variant()),
        }
        for name, (fa, fb) in cases.items():
            put(a, name, fa)
            put(b, name, fb)
        os.symlink("same.elf", os.path.join(a, "same.lnk"))
        os.symlink("same.elf", os.path.join(b, "same.lnk"))
        os.symlink("same.elf", os.path.join(a, "other.lnk"))
        os.symlink("text.elf", os.path.join(b, "other.lnk"))
        put(a, "only-a.elf", variant())
        os.symlink("same.elf", os.path.join(a, "mixed.lnk"))
        put(b, "mixed.lnk", variant())
        everything = sorted(cases) + ["same.lnk", "other.lnk", "mixed.lnk", "only-a.elf"]
        list_file = os.path.join(tmp, "paths.txt")
        with open(list_file, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("# artifacts under test\n" + "\n".join(everything) + "\n\n")
        cli = ["--a", a, "--b", b, "--paths", list_file]

        def run(extra=()):
            buffer = io.StringIO()
            with contextlib.redirect_stdout(buffer):
                rc = main(cli + list(extra))
            return rc, buffer.getvalue()

        def verdicts_of(text):
            found = {}
            for line in text.splitlines():
                parts = line.split(None, 2)
                if len(parts) >= 2 and parts[0] in VERDICTS:
                    found[parts[1]] = (parts[0], parts[2] if len(parts) > 2 else "")
            return found

        rc, text = run()
        got = verdicts_of(text)
        want = {"same.elf": "IDENTICAL", "text.elf": "ALLOC-DIFFERS", "debug.elf": "ALLOC-IDENTICAL",
                "buildid.elf": "ALLOC-IDENTICAL", "comment.elf": "ALLOC-IDENTICAL",
                "leak.elf": "ALLOC-DIFFERS", "nodebug.elf": "ALLOC-IDENTICAL",
                "oneside.elf": "ALLOC-IDENTICAL", "oneside-loaded.elf": "ALLOC-DIFFERS",
                "plain.txt": "IDENTICAL", "plain-diff.txt": "NON-ELF-DIFFERS",
                "broken.elf": "NON-ELF-DIFFERS", "same.lnk": "IDENTICAL",
                "other.lnk": "LINK-DIFFERS", "mixed.lnk": "MISSING", "only-a.elf": "MISSING"}
        verify("every fixture gets its verdict", {k: v[0] for k, v in got.items()} == want,
               {k: (got.get(k, ("?",))[0], want[k]) for k in want if got.get(k, ("?",))[0] != want[k]})
        verify("the default criterion identical is not met", rc == 1 and "RESULT: NOT MET" in text)
        summary = [l for l in text.splitlines() if l.startswith("summary")]
        verify("summary counts add up to the list",
               len(summary) == 1 and all(token in summary[0] for token in (
                   "IDENTICAL=3", "ALLOC-IDENTICAL=5", "ALLOC-DIFFERS=3", "LINK-DIFFERS=1",
                   "MISSING=2", "NON-ELF-DIFFERS=2")) and "artifacts=16" in text, summary)
        verify("a section present on one side only is reported, loaded or not",
               "sections present on one side only" in got["oneside.elf"][1]
               and ".debug_line_str@B" in got["oneside.elf"][1]
               and "loaded sections that differ: .extra@B" in got["oneside-loaded.elf"][1],
               got["oneside-loaded.elf"][1])
        verify("path evidence is counted in differing debug sections",
               "path-strings-in-differing-debug=2" in got["debug.elf"][1], got["debug.elf"][1])
        verify("path evidence is counted in loaded sections",
               "path-strings-in-loaded=1" in got["leak.elf"][1], got["leak.elf"][1])
        verify("a loaded section without path strings is reported too",
               "loaded sections that differ: .text" in got["text.elf"][1]
               and "path-strings-in-loaded=0" in got["text.elf"][1], got["text.elf"][1])
        verify("the build-id note is reported as such",
               "build-id:" + BUILD_ID in got["buildid.elf"][1]
               and "debug" not in got["buildid.elf"][1].split("path-strings")[0], got["buildid.elf"][1])
        verify("a differing .comment is reported under comment",
               "comment:.comment" in got["comment.elf"][1], got["comment.elf"][1])
        verify("a link replaced by a file is MISSING on one side",
               got["mixed.lnk"][1] == "symlink on one side, file on the other")
        verify("symlinks are compared by target",
               got["other.lnk"][1] == "same.elf vs text.elf" and got["same.lnk"][1] == "symlink")
        rc_alloc, text_alloc = run(["--criterion", "alloc"])
        verify("criterion alloc still fails while loaded content differs", rc_alloc == 1, text_alloc[:300])
        rc_no, _ = run(["--paths", list_file, "--verbose"])
        verbose_text = run(["--verbose"])[1]
        verify("--verbose names the strings that exist on one side only",
               "only in A: " + a + " | " + a + "/occ" in verbose_text
               and "only in B: " + b + " | " + b + "/occ" in verbose_text
               and rc_no == 1 and len(verbose_text) > len(text))
        before = (snapshot(a), snapshot(b), snapshot(list_file))
        verify("two runs give the same text and write nothing",
               run()[1] == text and run(["--verbose"])[1] == verbose_text
               and before == (snapshot(a), snapshot(b), snapshot(list_file)))

        # preserved copies in other directories: path evidence follows --origin-*, output is the same
        copy_a, copy_b = os.path.join(tmp, "copies", "x"), os.path.join(tmp, "copies", "yyyyyy")
        shutil.copytree(a, copy_a, symlinks=True)
        shutil.copytree(b, copy_b, symlinks=True)
        copies_cli = ["--a", copy_a, "--b", copy_b, "--paths", list_file]

        def run_copies(extra=()):
            buffer = io.StringIO()
            with contextlib.redirect_stdout(buffer):
                rc = main(copies_cli + list(extra))
            return rc, buffer.getvalue()

        rc_cp, text_cp = run_copies()
        verify("without --origin the path evidence of copies is zero",
               rc_cp == 1 and "path-strings-in-differing-debug=0" in verdicts_of(text_cp)["debug.elf"][1]
               and verdicts_of(text_cp)["debug.elf"][0] == "ALLOC-IDENTICAL")
        rc_or, text_or = run_copies(["--origin-a", a, "--origin-b", b])
        verify("--origin-a/--origin-b restore the path evidence for copies",
               text_or == text and rc_or == rc, [l for l in text_or.splitlines() if "debug.elf" in l])
        rc_one, text_one = run_copies(["--origin-a", a])
        verify("an origin given for one side only counts that side",
               "path-strings-in-differing-debug=2" in verdicts_of(text_one)["debug.elf"][1])

        keep = ["same.elf", "debug.elf", "buildid.elf", "comment.elf", "nodebug.elf", "oneside.elf",
                "plain.txt", "same.lnk"]
        keep_file = os.path.join(tmp, "paths-ok.txt")
        with open(keep_file, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(keep) + "\n")
        rc_ok, text_ok = run(["--criterion", "alloc", "--paths", keep_file])
        verify("with only debug-only and build-id differences left, criterion alloc is met",
               rc_ok == 0 and "RESULT: MET" in text_ok and "artifacts=8" in text_ok)
        verify("criterion identical still fails on debug-only differences",
               run(["--paths", keep_file])[0] == 1)

        sample = ("VERSION = 1\nAGENT_AI := user/services\nWORLD_ARTIFACTS := \\\n\tuser/ai-runtime/aikernel-shell \\\n"
                  "\tuser/ai-runtime/occ/occ \\\n\t$(AGENT_AI)/aipd/aipd\n\nworld:\n\t@echo hi\n")
        expanded = ["user/ai-runtime/aikernel-shell", "user/ai-runtime/occ/occ", "user/services/aipd/aipd"]
        verify("WORLD_ARTIFACTS is read from a Makefile and its $(NAME) is expanded",
               paths_from_makefile(sample) == expanded, paths_from_makefile(sample))
        verify("a reference the Makefile does not define is left visible",
               paths_from_makefile(sample.replace("AGENT_AI := user/services\n", ""))
               == ["user/ai-runtime/aikernel-shell", "user/ai-runtime/occ/occ", "$(AGENT_AI)/aipd/aipd"])
        verify("a Makefile without the list yields no paths", paths_from_makefile("all:\n") == [])
        verify("--paths files understand comments and blank lines",
               paths_from_file(listing_text(everything)) == everything)
        verify("missing arguments are refused", main(["--a", a]) == 2 and main([]) == 2)
        verify("a directory that does not exist is refused",
               main(["--a", a, "--b", os.path.join(tmp, "nope"), "--paths", list_file]) == 2)
        verify("no artifact list is an input error", main(["--a", b, "--b", b, "--repo", tmp]) == 2)
        verify("--extra is not combined with --paths",
               main(["--a", a, "--b", b, "--paths", list_file, "--extra", "x"]) == 2)
        put(a, "user/ai-runtime/aikernel-shell", variant())
        put(b, "user/ai-runtime/aikernel-shell", variant())

        def captured(args):
            buffer = io.StringIO()
            with contextlib.redirect_stdout(buffer):
                rc = main(args)
            return rc, buffer.getvalue()

        with open(os.path.join(a, "Makefile"), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(sample)
        rc_mk, text_mk = captured(["--a", a, "--b", b, "--repo", a])
        verify("the default list comes from --repo's Makefile",
               rc_mk == 1 and "artifacts=3" in text_mk and "user/ai-runtime/occ/occ" in text_mk
               and "IDENTICAL=1" in text_mk and "MISSING=2" in text_mk, text_mk[:300])
        rc_def, text_def = captured(["--a", a, "--b", b])
        verify("without --repo the Makefile of --a is used",
               rc_def == 1 and "artifacts=3" in text_def and text_def == text_mk)
        rc_x, text_x = captured(["--a", a, "--b", b, "--extra", "user/input-method/aikime/aik-ime",
                                 "--extra", "user/ai-runtime/occ/occ"])
        verify("--extra adds artifacts to the default list",
               rc_x == 1 and "artifacts=5" in text_x and "MISSING=4" in text_x, text_x[:300])
        verify("sections of a well-formed ELF are found, the name table included",
               set(elf_sections(variant())) == {".text", ".rodata", ".comment", BUILD_ID,
                                                ".debug_line_str", ".shstrtab"})
        verify("the fixture builder lays the section header table out correctly",
               int.from_bytes(variant()[40:48], "little") % 8 == 0
               and int.from_bytes(variant()[60:62], "little") == 6
               and len(variant()) == int.from_bytes(variant()[40:48], "little") + 6 * 64)
        verify("a truncated section table is rejected, not trusted", elf_sections(variant()[:120]) is None)
        verify("a non-ELF is not parsed", elf_sections(b"#!/bin/sh\n") is None)
        nobits = make_elf([(".text", SHF_ALLOC, code), (".bss", SHF_ALLOC, None, SHT_NOBITS)])
        verify("a SHT_NOBITS section that reaches past the end of the file is accepted and empty",
               elf_sections(nobits) is not None and elf_sections(nobits)[".bss"] == (SHF_ALLOC, b"")
               and 64 + 4096 > len(nobits))
        one = bytearray(make_elf([(".text", SHF_ALLOC, code)]))
        table, = struct.unpack_from("<Q", one, 0x28)
        struct.pack_into("<Q", one, table + 64 + 0x20, 1 << 20)   # .text claims far too much
        verify("a real section that reaches past the end of the file is still rejected",
               elf_sections(bytes(one)) is None)
        verify("string delta of a differing debug section names the paths",
               string_delta(cases["debug.elf"][0], cases["debug.elf"][1], ".debug_line_str")
               == ([a.encode(), (a + "/occ").encode()], [b.encode(), (b + "/occ").encode()]))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("SELFTEST %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def listing_text(names):
    return "# comment\n" + "\n".join(names) + "\n\n"


if __name__ == "__main__":
    sys.exit(main())
