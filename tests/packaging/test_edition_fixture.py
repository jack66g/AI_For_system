#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""The desktop probe scripts seeded into the guest carry their helpers.

edition_acceptance.py copies tests/desktop/native/*.py into the guest and
runs them there with the guest python3 from one directory.  When such a
script imports a sibling module that is not seeded, the probe dies with
ModuleNotFoundError before any check runs (the render and X11 chapters
failed this way once test_preview.py started importing frame_input).

This test holds the seeded list against the imports of the seeded scripts
themselves.  It parses the bench script with ast and never imports it:
importing would pull in boot_acceptance, which imports modules that only
exist on the bench machine.  Two limits are on purpose: dynamic imports
(importlib, __import__) are not seen, and an optional sibling pulled in
under try/except ImportError is not exempted either -- such a dependency
fails loudly here instead of passing silently.  Standard library only;
the repository root is found from this file's own path, so the test runs
unchanged on any machine.
"""
import ast
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
BENCH = REPO / "tests" / "packaging" / "edition_acceptance.py"
NATIVE_DIR = "tests/desktop/native"
NATIVE_PATH = REPO / NATIVE_DIR

checks = 0
fails = 0


def check(condition, message):
    global checks, fails
    checks += 1
    if not condition:
        fails += 1
        print("FAIL %s" % message)


def seeded_scripts(tree):
    """Relative tests/desktop/native/*.py paths the bench script seeds.

    Two spellings live in the script: whole relative paths as string
    constants, and `name / "x.py"` where a local name holds the native
    directory.  Both are collected.  Some scripts are seeded conditionally
    (the X11 probe, only with an X11 package); a conditionally seeded
    script still needs its helpers, so conditions are not traced.
    """
    dir_names = set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Assign):
            targets, value = node.targets, node.value
        elif isinstance(node, ast.AnnAssign):
            targets, value = (node.target,), node.value
        else:
            continue
        if (isinstance(value, ast.BinOp) and isinstance(value.op, ast.Div)
                and isinstance(value.right, ast.Constant)
                and value.right.value == NATIVE_DIR):
            dir_names.update(t.id for t in targets if isinstance(t, ast.Name))
    seeded = set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Constant) and isinstance(node.value, str):
            value = node.value
            if value.startswith(NATIVE_DIR + "/") and value.endswith(".py"):
                seeded.add(value)
        elif (isinstance(node, ast.BinOp) and isinstance(node.op, ast.Div)
                and isinstance(node.left, ast.Name)
                and node.left.id in dir_names
                and isinstance(node.right, ast.Constant)
                and isinstance(node.right.value, str)
                and node.right.value.endswith(".py")
                and "/" not in node.right.value):
            seeded.add(NATIVE_DIR + "/" + node.right.value)
    return seeded


def sibling_imports(path):
    """Top-level module names imported anywhere in the file (nested too)."""
    names = set()
    tree = ast.parse(path.read_text(encoding="utf-8-sig"))
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            names.update(alias.name.split(".")[0] for alias in node.names)
        elif isinstance(node, ast.ImportFrom):
            if node.module:
                names.add(node.module.split(".")[0])
            if node.level:  # "from . import x" binds a sibling directly
                names.update(alias.name.split(".")[0] for alias in node.names)
    return names


tree = ast.parse(BENCH.read_text(encoding="utf-8-sig"))
seeded = seeded_scripts(tree)
# Anchors: without these the extraction below found nothing usable and the
# helper loop would pass vacuously.  All four seeded scripts are pinned, so
# a script added to the list in a form the extractor cannot read fails here
# instead of escaping the helper check silently.
check("tests/desktop/native/test_preview.py" in seeded,
      "the seeded list includes the render probe test_preview.py "
      "(extraction found: %s)" % (sorted(seeded) or "nothing"))
check("tests/desktop/native/test_canvas.py" in seeded,
      "the seeded list includes test_canvas.py")
check("tests/desktop/native/test_x11.py" in seeded,
      "the seeded list includes test_x11.py")
check("tests/desktop/native/frame_input.py" in seeded,
      "the seeded list includes the input helper frame_input.py")

for relative in sorted(seeded):
    path = REPO / relative
    check(path.is_file(), "%s exists in the repository" % relative)
    if not path.is_file():
        continue
    for name in sorted(sibling_imports(path)):
        if name in sys.stdlib_module_names or name == path.stem:
            continue
        helper = NATIVE_PATH / (name + ".py")
        if not helper.is_file():
            continue  # not a module of the native tests folder
        needed = NATIVE_DIR + "/" + name + ".py"
        check(needed in seeded,
              "%s imports %s; the bench must seed %s too"
              % (relative, name, needed))

print("test_edition_fixture: %d checks, %s"
      % (checks, "FAIL" if fails else "all pass"))
sys.exit(1 if fails else 0)
