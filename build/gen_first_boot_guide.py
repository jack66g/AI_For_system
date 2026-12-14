#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Generate factory/etc/aikernel/first-boot-guide.txt (B7-3).

The guide is the one-screen ASCII card shown once by the factory fbterm
wrapper after the first authenticated session.  Its tool list is the OCC
runtime surface (26 tools), parsed from
../docs/design/architecture/ai-runtime/occ-capability-baseline.md:

  * section 1 states the count and the name list in prose;
  * section 6 has one table row per tool.

Both are parsed and cross-checked, so a baseline edit forces the committed
guide to be regenerated.  tools.json (237 registry entries) is deliberately
NOT used: the factory AI entry point (occ) does not read it.

Usage:
  python3 build/gen_first_boot_guide.py           # rewrite the guide
  python3 build/gen_first_boot_guide.py --check   # zero-write drift check
"""
import argparse
import os
import re
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def docs_dir_for(repo):
    local = os.path.join(repo, "docs")
    if os.path.isdir(local):
        return local
    return os.path.abspath(os.path.join(repo, "..", "docs"))


DOCS = docs_dir_for(REPO)
DOC = os.path.join(DOCS, "design/architecture/ai-runtime/occ-capability-baseline.md")
OUT = os.path.join(REPO, "factory/etc/aikernel/first-boot-guide.txt")
WIDTH = 80
INNER = WIDTH - 2
BOX = "+" + "-" * INNER + "+"


def read_baseline(path=DOC):
    with open(path, encoding="utf-8") as stream:
        return stream.read()


def section1_tools(text):
    """Names from the section-1 prose: **出厂工具面**：26 件（a、b、...）。"""
    match = re.search(r"\*\*出厂工具面\*\*：(\d+) 件（([^）]+)）", text)
    if not match:
        raise SystemExit("baseline: section-1 tool list not found")
    declared = int(match.group(1))
    names = [name.strip() for name in match.group(2).split("、") if name.strip()]
    if declared != len(names):
        raise SystemExit("baseline: section-1 says %d tools, lists %d"
                         % (declared, len(names)))
    return names


def section6_tools(text):
    """Names from the section-6 table rows (first cell)."""
    lines = text.splitlines()
    try:
        start = next(i for i, line in enumerate(lines)
                     if line.startswith("## 6."))
    except StopIteration:
        raise SystemExit("baseline: section 6 not found")
    end = next((i for i in range(start + 1, len(lines))
                if lines[i].startswith("## ")), len(lines))
    names = []
    for line in lines[start:end]:
        if not line.startswith("|"):
            continue
        cell = line.split("|")[1].strip()
        if not re.fullmatch(r"[a-z][a-z0-9_]*", cell):
            continue
        names.append(cell)
    if not names:
        raise SystemExit("baseline: section-6 table has no tool rows")
    return names


def wrapped(names, width=WIDTH - 4, indent="  "):
    """Wrap a tool list into lines no wider than width (UTF-8 is ASCII here)."""
    rows = []
    current = indent
    for name in names:
        piece = name if current == indent else " " + name
        if len(current) + len(piece) > width and current != indent:
            rows.append(current)
            current = indent + name
        else:
            current += piece
    if current != indent:
        rows.append(current)
    return rows


def build_guide(repo=REPO):
    docs = docs_dir_for(repo)
    text = read_baseline(os.path.join(
        docs, "design/architecture/ai-runtime/occ-capability-baseline.md"))
    names1 = section1_tools(text)
    names6 = section6_tools(text)
    if len(names6) != len(set(names6)):
        raise SystemExit("baseline: duplicate tool rows in section 6")
    if set(names1) != set(names6):
        extra = sorted(set(names1) - set(names6))
        missing = sorted(set(names6) - set(names1))
        raise SystemExit("baseline: section 1/6 disagree; only-1=%r only-6=%r"
                         % (extra, missing))
    if len(names6) != 26:
        raise SystemExit("baseline: expected the 26-tool runtime surface, got %d"
                         % len(names6))

    title = "AIKernel - first boot guide"
    lines = [
        BOX,
        "| " + title.ljust(INNER - 2) + " |",
        BOX,
        "VGA tty1 and serial ttyS0 run the AI console. Set the admin password (6+).",
        "tty2 admin bash: Ctrl+Alt+F2 at graphical login, Alt+F2 in fbterm.",
        "Rescue: disk GRUB recovery shell or ISO Rescue. Physical access gives root.",
        "ISO Rescue opens read-only. Choose rw for repairs. See /root/README.md.",
        "Inside occ:",
        "  /help      command list and completions    /tools     runtime tools",
        "  /models    local ollama or cloud model     /status    session/kernel state",
        "  /sessions  list and resume sessions        /exit      log out",
        "Authorization tiers (standard, policy.conf):",
        "  root=privileged   wheel=confirmed   default=restricted",
        "W2 actions need interactive confirmation; the headless API refuses them.",
        "",
        "Runtime tools (%d):" % len(names6),
    ]
    lines.extend(wrapped(names6))
    lines.extend([
        "",
        "SSH: ssh -t user@host ai for OCC; ssh user@host for the login shell.",
        "API: POST /ask via SSH tunnel with Bearer token (/etc/aikernel/api-token).",
        "Desktop edition: graphical login and optional Web desktop. /root/README.md",
    ])
    out = "\n".join(lines) + "\n"
    out.encode("ascii")  # the card is drawn before fbterm starts a font stack
    for line in out.splitlines():
        if len(line) > WIDTH:
            raise SystemExit("guide line wider than %d: %r" % (WIDTH, line))
    if len(out.splitlines()) > 24:
        raise SystemExit("guide does not fit one 80x24 screen")
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="compare the committed guide, write nothing")
    args = parser.parse_args()
    guide = build_guide()
    if args.check:
        try:
            current = open(OUT, encoding="ascii").read()
        except OSError as exc:
            print("first-boot guide: missing (%s)" % exc, file=sys.stderr)
            return 1
        if current != guide:
            print("first-boot guide: DRIFT; run python3 build/gen_first_boot_guide.py",
                  file=sys.stderr)
            return 1
        print("first-boot guide: OK (%d lines, 26 tools)" % len(guide.splitlines()))
        return 0
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="ascii", newline="\n") as stream:
        stream.write(guide)
    print("wrote %s (%d lines, 26 tools)" % (OUT, len(guide.splitlines())))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
