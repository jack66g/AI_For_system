#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""ENG-07: third-party lock list for the factory tree.

build/third_party.lock.json pins every byte of third-party origin that ships
in the factory tree: where it comes from, which version it is, its SHA-256,
its license and where the repository keeps its own copy.  This tool verifies
the tree against that list and can regenerate the hash part of the list.

  third_party_lock.py --check --root DIR --repo DIR [--lock FILE]
  third_party_lock.py --write-lock FILE --root DIR [--lock FILE]
  third_party_lock.py --validate [--lock FILE]
  third_party_lock.py --selftest

--check is read-only: nothing is created or modified anywhere.  It exits 1
when the tree, the repository or an ingredient differs from the list.
--write-lock is the only mode that writes, and only to the file named on the
command line, which may not lie inside --root; it refuses to run over a tree
in which a locked path is missing or unreadable, so a list can never shrink
by accident.  --validate checks the list itself (schema, ordering, hash
syntax) without touching any tree.

Status of a component
  tracked-in-repo  the bytes are tracked in the repository as well
                   (repo_map or repo_paths); both copies must agree
  copied-by-recipe a recipe copies the bytes from somewhere else
  unmanaged        no recipe and nothing tracked: arrived by hand
  ingredient       no files of its own in the tree: linked statically or
                   vendored as source; checked through version_probe
                   and, when present, the artifact hash

What --check reports
  MISMATCH / MISSING         a locked file differs or is absent
  UNREADABLE                 a locked file cannot be read (needs root)
  LINK-MISMATCH / LINK-MISSING  a locked symlink points elsewhere or is absent
  EXTRA / EXTRA-LINK         something under a locked directory or link rule
                             is not in the list
  REPO-WORKTREE, REPO-BLOB   tracked copy differs or is absent (working tree
                             and committed blob are both looked at)
  REPO-EXTRA, LOCK-ERROR     the repository tracks a file the list does not
                             lock, or the list names a companion it never locks
  INGREDIENT-VERSION         a vendored ingredient's version moved
  INGREDIENT-MISMATCH        a statically linked ingredient archive differs
"""
import argparse
import copy
import hashlib
import json
import os
import re
import stat
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_LOCK = os.path.join(HERE, "third_party.lock.json")
SCHEMA = "aik-third-party-lock/1"
STATUSES = ("tracked-in-repo", "copied-by-recipe", "unmanaged", "ingredient")
HEX64 = re.compile(r"^[0-9a-f]{64}$")
FAILING = ("MISMATCH", "MISSING", "UNREADABLE", "LINK-MISMATCH", "LINK-MISSING",
           "EXTRA", "EXTRA-LINK", "REPO-WORKTREE", "REPO-BLOB", "REPO-EXTRA",
           "LOCK-ERROR", "INGREDIENT-VERSION", "INGREDIENT-MISMATCH")
REQUIRED = ("status", "upstream", "distribution", "version", "version_evidence",
            "license", "license_evidence", "recipe", "notes")


# ---------------------------------------------------------------------------
# the list itself
# ---------------------------------------------------------------------------
def render(lock):
    return json.dumps(lock, indent=1, sort_keys=True, ensure_ascii=False) + "\n"


def load_lock(path):
    with open(path, encoding="utf-8") as fh:
        lock = json.load(fh)
    # A list written by hand may leave the two generated sections out.
    if isinstance(lock, dict) and isinstance(lock.get("components"), list):
        for comp in lock["components"]:
            if isinstance(comp, dict) and comp.get("status") != "ingredient":
                comp.setdefault("sha256", {})
                comp.setdefault("links", {})
    return lock


def validate_lock(lock):
    """Problems with the list itself; empty when it is sound."""
    bad = []
    if not isinstance(lock, dict) or lock.get("schema") != SCHEMA:
        return ["schema must be %s" % SCHEMA]
    comps = lock.get("components")
    if not isinstance(comps, list) or not comps:
        return ["components must be a non-empty list"]
    names = []
    for comp in comps:
        name = comp.get("name", "?") if isinstance(comp, dict) else "?"
        names.append(name)
        if not isinstance(comp, dict):
            bad.append("component %r is not an object" % name)
            continue
        if not name or name == "?":
            bad.append("component without a name")
        for key in ("name",) + tuple(k for k in REQUIRED if k != "license"):
            if not isinstance(comp.get(key), str) or not comp[key]:
                bad.append("%s: missing %s" % (name, key))
        if comp.get("status") not in STATUSES:
            bad.append("%s: unknown status %r" % (name, comp.get("status")))
        license_ = comp.get("license")
        if not isinstance(license_, list) or not license_ \
                or not all(isinstance(item, str) and item for item in license_):
            bad.append("%s: license must be a non-empty list of strings" % name)
        for key in ("factory_paths", "factory_link_rules", "repo_paths"):
            value = comp.get(key, [])
            if not isinstance(value, list) or value != sorted(value, key=str):
                bad.append("%s: %s must be a sorted list" % (name, key))
        for spec in comp.get("factory_paths", []) if isinstance(comp.get("factory_paths"), list) else []:
            if not (isinstance(spec, str) and spec.startswith("/") and len(spec) > 1
                    and (spec.endswith("/") or spec.rsplit("/", 1)[-1])):
                bad.append("%s: bad factory path %r" % (name, spec))
        for rule in comp.get("factory_link_rules", []) if isinstance(comp.get("factory_link_rules"), list) else []:
            if (not isinstance(rule, dict) or set(rule) != {"dir", "target"}
                    or not rule["dir"].startswith("/") or not rule["dir"].endswith("/")
                    or not rule["target"]):
                bad.append("%s: bad link rule %r" % (name, rule))
        for key in ("repo_map", "sha256", "links"):
            value = comp.get(key, {})
            if not isinstance(value, dict) or list(value) != sorted(value):
                bad.append("%s: %s must be an object with sorted keys" % (name, key))
        for path, digest in comp.get("sha256", {}).items():
            if not (isinstance(path, str) and path.startswith("/")
                    and isinstance(digest, str) and HEX64.match(digest)):
                bad.append("%s: bad sha256 entry %r" % (name, path))
        for path, target in comp.get("links", {}).items():
            if not (isinstance(path, str) and path.startswith("/")
                    and isinstance(target, str) and target):
                bad.append("%s: bad link entry %r" % (name, path))
        for path in comp.get("repo_paths", []) + list(comp.get("repo_map", {}).values()):
            if path.startswith("/"):
                bad.append("%s: repo paths are repository-relative: %r" % (name, path))
        for prefix in comp.get("repo_map", {}):
            if not (prefix.startswith("/") and prefix.endswith("/")):
                bad.append("%s: repo_map keys are factory directory prefixes: %r"
                           % (name, prefix))
        ingredient = comp.get("status") == "ingredient"
        for key in ("factory_paths", "factory_link_rules", "repo_map", "repo_paths",
                    "sha256", "links"):
            if ingredient and comp.get(key):
                bad.append("%s: an ingredient carries no %s" % (name, key))
        if not ingredient and not comp.get("factory_paths"):
            bad.append("%s: no factory_paths" % name)
        probe = comp.get("version_probe")
        if probe is not None and (not isinstance(probe, dict)
                                  or set(probe) != {"path", "pattern"}):
            bad.append("%s: version_probe needs path and pattern" % name)
        artifact = comp.get("artifact")
        if artifact is not None and (not isinstance(artifact, dict)
                                     or not set(artifact) <= {"path", "env", "sha256"}
                                     or not HEX64.match(str(artifact.get("sha256", "")))):
            bad.append("%s: bad artifact" % name)
    if names != sorted(names):
        bad.append("components must be sorted by name")
    if len(set(names)) != len(names):
        bad.append("duplicate component names")
    return bad


# ---------------------------------------------------------------------------
# reading the tree
# ---------------------------------------------------------------------------
def digest(path):
    """sha256 of a regular file; None when it cannot be read."""
    try:
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    except OSError:
        return None
    try:
        if not stat.S_ISREG(os.fstat(fd).st_mode):
            return None
        with os.fdopen(fd, "rb") as fh:
            fd = -1
            data = fh.read()
    except OSError:
        return None
    finally:
        if fd >= 0:
            os.close(fd)
    return hashlib.sha256(data).hexdigest()


def walk_dir(root, prefix, found, problems):
    """Every regular file and symlink below root+prefix; symlinks are not followed."""
    try:
        names = sorted(os.listdir(root + prefix))
    except FileNotFoundError:
        problems[prefix] = ("MISSING", prefix, "directory absent from the tree")
        return
    except OSError:
        problems[prefix] = ("UNREADABLE", prefix, "directory cannot be listed")
        return
    for name in names:
        path = prefix + name
        node = root + path
        try:
            mode = os.lstat(node).st_mode
        except OSError:
            problems[path] = ("MISSING", path, "vanished")
            continue
        if stat.S_ISDIR(mode):
            walk_dir(root, path + "/", found, problems)
        elif stat.S_ISLNK(mode):
            found[path] = ("link", os.readlink(node))
        elif stat.S_ISREG(mode):
            found[path] = ("file", digest(node))
        else:
            problems[path] = ("EXTRA", path, "neither file nor symlink")


def collect(root, comp):
    """(found, problems): found maps tree path -> (kind, sha256 or target)."""
    found, problems = {}, {}
    for spec in comp.get("factory_paths", []):
        if spec.endswith("/"):
            walk_dir(root, spec, found, problems)
            continue
        try:
            mode = os.lstat(root + spec).st_mode
        except OSError:
            problems[spec] = ("MISSING", spec, "absent from the tree")
            continue
        if stat.S_ISLNK(mode):
            found[spec] = ("link", os.readlink(root + spec))
        elif stat.S_ISREG(mode):
            found[spec] = ("file", digest(root + spec))
        else:
            problems[spec] = ("EXTRA", spec, "neither file nor symlink")
    for rule in comp.get("factory_link_rules", []):
        try:
            names = sorted(os.listdir(root + rule["dir"]))
        except OSError:
            problems[rule["dir"]] = ("UNREADABLE", rule["dir"], "directory cannot be listed")
            continue
        for name in names:
            path = rule["dir"] + name
            node = root + path
            if os.path.islink(node) and os.readlink(node) == rule["target"]:
                found.setdefault(path, ("link", rule["target"]))
    return found, list(problems.values())


def in_scope(path, kind, value, comp):
    """Would the list have to mention this node?"""
    for spec in comp.get("factory_paths", []):
        if spec.endswith("/") and path.startswith(spec):
            return "EXTRA" if kind == "file" else "EXTRA-LINK"
    for rule in comp.get("factory_link_rules", []):
        if kind == "link" and path.startswith(rule["dir"]) and value == rule["target"]:
            return "EXTRA-LINK"
    return None


def generate(root, lock):
    """The same list with sha256 and links recomputed from the tree.
    Second value: problems that make regenerating unsafe."""
    fresh = copy.deepcopy(lock)
    unsafe = []
    for comp in fresh["components"]:
        if comp["status"] == "ingredient":
            comp.pop("sha256", None)
            comp.pop("links", None)
            continue
        found, problems = collect(root, comp)
        for _status, path, detail in problems:
            unsafe.append("%s: %s %s (%s)" % (comp["name"], _status, path, detail))
        for path, (kind, value) in sorted(found.items()):
            if value is None:
                unsafe.append("%s: UNREADABLE %s" % (comp["name"], path))
        if unsafe:
            continue
        comp["sha256"] = {p: v for p, (k, v) in sorted(found.items()) if k == "file"}
        comp["links"] = {p: v for p, (k, v) in sorted(found.items()) if k == "link"}
    return fresh, unsafe


# ---------------------------------------------------------------------------
# repository side
# ---------------------------------------------------------------------------
def git(repo, *args):
    return subprocess.run(["git", "-C", repo] + list(args), capture_output=True)


def tracked_under(repo, prefix):
    out = git(repo, "ls-files", "-z", "--", prefix).stdout
    return sorted(p.decode("utf-8", "surrogateescape") for p in out.split(b"\0") if p)


def companion(comp, path):
    """Repository path mirroring a factory path, or None."""
    for prefix, target in comp.get("repo_map", {}).items():
        if path.startswith(prefix):
            return target + path[len(prefix):]
    guess = "factory" + path
    return guess if guess in comp.get("repo_paths", []) else None


def check_repo(repo, comp, report):
    """Working tree copy and committed blob of every tracked companion."""
    name = comp["name"]
    locked = dict(comp["sha256"])
    locked.update(comp["links"])
    mirrored = set()
    for path in sorted(locked):
        rel = companion(comp, path)
        if rel is None:
            continue
        mirrored.add(rel)
        kind = "link" if path in comp["links"] else "file"
        node = os.path.join(repo, rel)
        if os.path.islink(node):
            got = os.readlink(node)
        elif os.path.isfile(node):
            got = digest(node)
        else:
            got = None
        if got is None:
            report(name, "REPO-WORKTREE", rel, "absent from the working tree")
        elif got != locked[path]:
            report(name, "REPO-WORKTREE", rel, "working tree copy differs")
        blob = git(repo, "cat-file", "blob", "HEAD:" + rel).stdout
        if not blob:
            report(name, "REPO-BLOB", rel, "not tracked at HEAD")
            continue
        want = locked[path]
        got_blob = blob.decode("utf-8", "surrogateescape") if kind == "link" \
            else hashlib.sha256(blob).hexdigest()
        if got_blob != want:
            report(name, "REPO-BLOB", rel, "committed copy differs")
    for rel in comp.get("repo_paths", []):
        if rel not in mirrored:
            report(name, "LOCK-ERROR", rel, "named as companion but nothing locked for it")
    for target in sorted(comp.get("repo_map", {}).values()):
        for rel in tracked_under(repo, target):
            if rel not in mirrored:
                report(name, "REPO-EXTRA", rel, "tracked but not locked")


# ---------------------------------------------------------------------------
# check
# ---------------------------------------------------------------------------
def _check_ingredient(repo, comp, report):
    probe = comp.get("version_probe")
    if probe and repo:
        try:
            with open(os.path.join(repo, probe["path"]), encoding="utf-8",
                      errors="replace") as fh:
                text = fh.read()
        except OSError:
            report(comp["name"], "INGREDIENT-VERSION", probe["path"], "probe file absent")
            text = None
        if text is not None:
            found = re.search(probe["pattern"], text)
            got = found.group(1) if found else None
            if got != comp["version"]:
                report(comp["name"], "INGREDIENT-VERSION", probe["path"],
                       "found %r, list says %r" % (got, comp["version"]))
    artifact = comp.get("artifact")
    if artifact:
        path = os.environ.get(artifact.get("env", ""), "") or artifact.get("path", "")
        if path and os.path.isfile(path) and digest(path) != artifact["sha256"]:
            report(comp["name"], "INGREDIENT-MISMATCH", "<ingredient archive>",
                   "differs from the pinned hash")


def check(root, repo, lock):
    """(issues, counts): issues are (component, status, path, detail)."""
    issues = []

    def report(name, status_, path, detail=""):
        issues.append((name, status_, path, detail))

    counts = {}
    for comp in lock["components"]:
        name = comp["name"]
        if comp["status"] == "ingredient":
            _check_ingredient(repo, comp, report)
            counts[name] = (0, 0)
            continue
        found, problems = collect(root, comp)
        # A missing exact path is reported once, by the locked-path loops below.
        for status_, path, detail in problems:
            if status_ != "MISSING":
                report(name, status_, path, detail)
        for path, (kind, value) in sorted(found.items()):
            if path in comp["sha256"]:
                if kind != "file":
                    report(name, "MISMATCH", path, "is a symlink now")
                elif value is None:
                    report(name, "UNREADABLE", path, "cannot be read")
                elif value != comp["sha256"][path]:
                    report(name, "MISMATCH", path, "tree has " + value[:16])
            elif path in comp["links"]:
                if kind != "link":
                    report(name, "LINK-MISMATCH", path, "is a regular file now")
                elif value != comp["links"][path]:
                    report(name, "LINK-MISMATCH", path, "points to " + value)
            else:
                extra = in_scope(path, kind, value, comp)
                if extra:
                    report(name, extra, path, "not in the list")
        for path in sorted(comp["sha256"]):
            if path not in found:
                report(name, "MISSING", path, "absent from the tree")
        for path in sorted(comp["links"]):
            if path not in found:
                report(name, "LINK-MISSING", path, "absent from the tree")
        if comp["status"] == "tracked-in-repo" and repo:
            check_repo(repo, comp, report)
        counts[name] = (len(comp["sha256"]), len(comp["links"]))
    return issues, counts


def summary(lock, issues, counts):
    lines = []

    def emit(line=""):
        lines.append(line)

    emit("== ENG-07 third-party lock check ==")
    emit("components=%d locked_files=%d locked_links=%d issues=%d" % (
        len(lock["components"]),
        sum(len(c.get("sha256", {})) for c in lock["components"]),
        sum(len(c.get("links", {})) for c in lock["components"]), len(issues)))
    drift = 0
    for comp in lock["components"]:
        name = comp["name"]
        mine = [i for i in issues if i[0] == name]
        failing = [i for i in mine if i[1] in FAILING]
        drift += len(failing)
        emit("%-4s %-26s %-17s files=%5d links=%4d issues=%d" % (
            "FAIL" if failing else "ok", name, comp["status"],
            counts.get(name, (0, 0))[0], counts.get(name, (0, 0))[1], len(mine)))
        for issue in mine:
            emit("       %-16s %s%s" % (issue[1], issue[2],
                                        " (" + issue[3] + ")" if issue[3] else ""))
    emit()
    emit("RESULT: %s (failing issues=%d)" % ("DRIFT" if drift else "CLEAN", drift))
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# selftest
# ---------------------------------------------------------------------------
def selftest(lock_file):
    import shutil
    import tempfile
    tmp = tempfile.mkdtemp(prefix="eng07-selftest-")
    root = os.path.join(tmp, "tree")
    repo = os.path.join(tmp, "repo")
    ok = True

    def verify(label, cond, extra=""):
        nonlocal ok
        print("%-5s %s%s" % ("PASS" if cond else "FAIL", label,
                             (" | " + str(extra)[:200]) if extra else ""))
        if not cond:
            ok = False

    def put(base, rel, data):
        full = os.path.join(base, rel)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as fh:
            fh.write(data)
        return full

    def snapshot(base):
        seen = []
        if os.path.isfile(base):
            st = os.lstat(base)
            return [("file", st.st_mode, st.st_size, st.st_mtime_ns)]
        for folder, dirs, files in os.walk(base):
            for name in sorted(dirs) + sorted(files):
                full = os.path.join(folder, name)
                st = os.lstat(full)
                seen.append((os.path.relpath(full, base), stat.S_IFMT(st.st_mode),
                             st.st_size, st.st_mtime_ns))
        return sorted(seen)

    def unit(name, status, paths, **extra):
        entry = {"name": name, "status": status, "upstream": "https://example.invalid/",
                 "distribution": "fixture", "version": "1", "version_evidence": "fixture",
                 "license": ["MIT"], "license_evidence": "fixture", "recipe": "-",
                 "notes": "fixture", "factory_paths": sorted(paths)}
        entry.update(extra)
        return entry

    try:
        lib = b"\x7fELFsample library payload for the lock selftest\n" * 2
        tool = b"\x7fELFtool binary payload for selftest\n" * 2
        data = b"data payload for the selftest only\n" * 2
        put(root, "usr/lib/x/real.so.1", lib)
        put(root, "usr/lib/x/data.txt", data)
        put(root, "usr/bin/tool", tool)
        put(root, "usr/local/bin/busybox", b"\x7fELFbusybox payload\n" * 2)
        for name, target in (("usr/lib/x/real.so", "real.so.1"), ("usr/local/bin/ls", "busybox"),
                             ("usr/local/bin/cp", "busybox"), ("usr/local/bin/other", "busybox"),
                             ("usr/local/bin/unrelated", "/usr/bin/tool")):
            os.symlink(target, os.path.join(root, name))
        put(repo, "factory/usr/lib/x/real.so.1", lib)
        put(repo, "factory/usr/lib/x/data.txt", data)
        os.symlink("real.so.1", os.path.join(repo, "factory/usr/lib/x/real.so"))
        put(repo, "factory/usr/local/bin/busybox", b"\x7fELFbusybox payload\n" * 2)
        put(repo, "inc/ver.h", b'#define VER "9.9"\n')
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@example.invalid",
                   GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@example.invalid",
                   GIT_CONFIG_GLOBAL="/dev/null", GIT_CONFIG_SYSTEM="/dev/null")

        def commit(message):
            subprocess.run(["git", "-C", repo, "add", "-A"], check=True, env=env,
                           capture_output=True)
            subprocess.run(["git", "-C", repo, "commit", "-q", "-m", message], check=True,
                           env=env, capture_output=True)

        subprocess.run(["git", "-C", repo, "init", "-q"], check=True, env=env,
                       capture_output=True)
        commit("fixture")
        meta = {"schema": SCHEMA, "about": "selftest fixture", "components": [
            unit("fixture-box", "tracked-in-repo", ["/usr/local/bin/busybox"],
                 factory_link_rules=[{"dir": "/usr/local/bin/", "target": "busybox"}],
                 repo_paths=["factory/usr/local/bin/busybox"]),
            unit("fixture-ingredient", "ingredient", [], version="9.9",
                 version_probe={"path": "inc/ver.h", "pattern": r'VER "([^"]+)"'}),
            unit("fixture-libs", "tracked-in-repo", ["/usr/lib/x/"],
                 repo_map={"/usr/lib/x/": "factory/usr/lib/x/"}),
            unit("fixture-tool", "unmanaged", ["/usr/bin/tool"]),
        ]}
        # an ingredient carries no factory paths at all
        meta["components"][1]["factory_paths"] = []
        lock_path = os.path.join(tmp, "lock.json")
        lock, unsafe = generate(root, meta)
        verify("nothing unsafe in the fixture tree", not unsafe, unsafe)
        with open(lock_path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(render(lock))
        verify("generated list is sound", not validate_lock(lock), validate_lock(lock)[:3])
        box, libs = lock["components"][0], lock["components"][2]
        verify("generator locks files, directory content and rule links only",
              list(libs["sha256"]) == ["/usr/lib/x/data.txt", "/usr/lib/x/real.so.1"]
              and list(libs["links"]) == ["/usr/lib/x/real.so"]
              and list(box["links"]) == ["/usr/local/bin/cp", "/usr/local/bin/ls",
                                         "/usr/local/bin/other"]
              and list(box["sha256"]) == ["/usr/local/bin/busybox"])
        verify("regenerating from the written list reproduces it",
              render(generate(root, load_lock(lock_path))[0]) == render(lock))
        with open(lock_path, encoding="utf-8") as fh:
            verify("written bytes equal the rendered list", fh.read() == render(lock))
        verify("an ingredient has no hashes", "sha256" not in lock["components"][1])

        def run():
            return check(root, repo, load_lock(lock_path))

        issues, _ = run()
        verify("a faithful tree and repository check out clean", not issues, issues[:4])

        folder = os.path.join(root, "usr/lib/x")
        saved = folder + "-saved"
        os.rename(folder, saved)
        try:
            issues, _ = run()
            verify("a missing locked directory reports its missing files and link",
                  [(item[1], item[2]) for item in issues] ==
                  [("MISSING", "/usr/lib/x/data.txt"), ("MISSING", "/usr/lib/x/real.so.1"),
                   ("LINK-MISSING", "/usr/lib/x/real.so")])
            _, unsafe = generate(root, lock)
            verify("regeneration refuses to silently drop a locked directory",
                  any("MISSING /usr/lib/x/" in item for item in unsafe))
        finally:
            os.rename(saved, folder)

        real = os.path.join(root, "usr/lib/x/real.so.1")
        with open(real, "r+b") as fh:
            fh.seek(40)
            fh.write(b"X")
        issues, _ = run()
        verify("a flipped byte is a MISMATCH",
              [i[1] for i in issues if i[2] == "/usr/lib/x/real.so.1"] == ["MISMATCH"])
        with open(real, "wb") as fh:
            fh.write(lib)
        os.unlink(os.path.join(root, "usr/lib/x/data.txt"))
        issues, _ = run()
        verify("a removed file is MISSING",
              [i[1] for i in issues if i[2] == "/usr/lib/x/data.txt"] == ["MISSING"])
        put(root, "usr/lib/x/data.txt", data)
        put(root, "usr/lib/x/stray.txt", b"stray payload for the selftest run\n" * 2)
        issues, _ = run()
        verify("a stray file under a locked directory is EXTRA",
              [i[1] for i in issues if i[2] == "/usr/lib/x/stray.txt"] == ["EXTRA"])
        os.unlink(os.path.join(root, "usr/lib/x/stray.txt"))
        os.unlink(os.path.join(root, "usr/lib/x/real.so"))
        os.symlink("elsewhere.so", os.path.join(root, "usr/lib/x/real.so"))
        issues, _ = run()
        verify("a redirected link is LINK-MISMATCH",
              [i[1] for i in issues if i[2] == "/usr/lib/x/real.so"] == ["LINK-MISMATCH"])
        os.unlink(os.path.join(root, "usr/lib/x/real.so"))
        put(root, "usr/lib/x/real.so", b"now a regular file\n")
        issues, _ = run()
        verify("a link replaced by a file is LINK-MISMATCH",
              [i[1] for i in issues if i[2] == "/usr/lib/x/real.so"] == ["LINK-MISMATCH"])
        os.unlink(os.path.join(root, "usr/lib/x/real.so"))
        os.symlink("real.so.1", os.path.join(root, "usr/lib/x/real.so"))
        os.unlink(os.path.join(root, "usr/bin/tool"))
        os.symlink("busybox", os.path.join(root, "usr/local/bin/mv"))
        issues, _ = run()
        verify("a missing single file is MISSING; an extra rule link is EXTRA-LINK",
              [i[1] for i in issues if i[2] == "/usr/bin/tool"] == ["MISSING"]
              and [i[1] for i in issues if i[2] == "/usr/local/bin/mv"] == ["EXTRA-LINK"])
        os.unlink(os.path.join(root, "usr/local/bin/mv"))
        put(root, "usr/bin/tool", tool)
        put(repo, "factory/usr/lib/x/real.so.1", b"\x7fELFchanged in the working tree\n" * 2)
        issues, _ = run()
        verify("a changed working tree copy is REPO-WORKTREE",
              [i[1] for i in issues if i[2] == "factory/usr/lib/x/real.so.1"] == ["REPO-WORKTREE"])
        commit("drift")
        issues, _ = run()
        verify("a committed change is REPO-WORKTREE and REPO-BLOB",
              [i[1] for i in issues if i[2] == "factory/usr/lib/x/real.so.1"]
              == ["REPO-WORKTREE", "REPO-BLOB"])
        put(repo, "factory/usr/lib/x/real.so.1", lib)
        put(repo, "factory/usr/lib/x/unlocked.txt", b"tracked but never locked\n" * 2)
        commit("restore + extra")
        issues, _ = run()
        verify("a tracked file the list does not lock is REPO-EXTRA",
              [(i[1], i[2]) for i in issues if i[1].startswith("REPO-")]
              == [("REPO-EXTRA", "factory/usr/lib/x/unlocked.txt")])
        os.unlink(os.path.join(repo, "factory/usr/lib/x/unlocked.txt"))
        commit("tidy")
        issues, _ = run()
        verify("the faithful state is clean again", not issues, issues[:4])
        os.unlink(os.path.join(repo, "factory/usr/lib/x/data.txt"))
        commit("remove companion")
        issues, _ = run()
        verify("a companion deleted from the repository is REPO-WORKTREE and REPO-BLOB",
              [i[1] for i in issues if i[2] == "factory/usr/lib/x/data.txt"]
              == ["REPO-WORKTREE", "REPO-BLOB"])
        put(repo, "factory/usr/lib/x/data.txt", data)
        commit("restore")
        broken = copy.deepcopy(lock)
        broken["components"][2]["repo_paths"] = ["factory/usr/lib/x/never.bin"]
        issues, _ = check(root, repo, broken)
        verify("a companion nothing is locked for is LOCK-ERROR",
              [(i[1], i[2]) for i in issues if i[1] == "LOCK-ERROR"]
              == [("LOCK-ERROR", "factory/usr/lib/x/never.bin")])
        issues, _ = run()
        verify("the faithful state is clean again", not issues, issues[:4])

        before = (snapshot(root), snapshot(repo), snapshot(lock_path))
        run()
        run()
        verify("two checks write nothing", before == (snapshot(root), snapshot(repo),
                                                     snapshot(lock_path)))
        put(repo, "inc/ver.h", b'#define VER "10.0"\n')
        issues, _ = run()
        verify("ingredient probe catches a version bump",
              [(i[1], i[0]) for i in issues if i[0] == "fixture-ingredient"]
              == [("INGREDIENT-VERSION", "fixture-ingredient")])
        put(repo, "inc/ver.h", b'#define VER "9.9"\n')
        run()

        cli = ["--lock", lock_path]
        untouched = (snapshot(root), snapshot(repo), snapshot(lock_path))
        verify("--check exits 0 on a faithful tree",
              main(["--check", "--root", root, "--repo", repo] + cli) == 0)
        with open(real, "r+b") as fh:
            fh.seek(41)
            fh.write(b"Y")
        verify("--check exits 1 on drift",
              main(["--check", "--root", root, "--repo", repo] + cli) == 1)
        with open(real, "wb") as fh:
            fh.write(lib)
        run()
        verify("--check without --repo is refused",
              main(["--check", "--root", root] + cli) == 2)
        verify("--root without a mode is refused", main(["--root", root] + cli) == 2)
        verify("two modes at once are refused",
              main(["--check", "--validate", "--root", root, "--repo", repo] + cli) == 2)
        verify("--write-lock into the tree is refused",
              main(["--write-lock", os.path.join(root, "lock.json"), "--root", root] + cli) == 2
              and not os.path.exists(os.path.join(root, "lock.json")))
        out = os.path.join(tmp, "again.json")
        verify("--write-lock outside the tree reproduces the list",
              main(["--write-lock", out, "--root", root] + cli) == 0
              and open(out, "rb").read() == open(lock_path, "rb").read())
        verify("--validate accepts the list", main(["--validate"] + cli) == 0)
        # a file gone from a locked directory: regenerating would shrink the list
        os.unlink(os.path.join(root, "usr/lib/x/data.txt"))
        shrunk = os.path.join(tmp, "shrunk.json")
        verify("--write-lock refuses to drop a path the list still names",
              main(["--write-lock", shrunk, "--root", root] + cli) == 1
              and not os.path.exists(shrunk))
        verify("--write-lock --allow-shrink writes the smaller list on request",
              main(["--write-lock", shrunk, "--root", root, "--allow-shrink"] + cli) == 0
              and "/usr/lib/x/data.txt" not in
              json.load(open(shrunk, encoding="utf-8"))["components"][2]["sha256"])
        put(root, "usr/lib/x/data.txt", data)
        verify("--check, --validate and --write-lock leave the repository untouched",
              untouched[1] == snapshot(repo))
        verify("--check, --validate and --write-lock leave the list untouched",
              untouched[2] == snapshot(lock_path))
        verify("--check, --validate and --write-lock leave the tree untouched",
              sorted(os.listdir(os.path.join(root, "usr/lib/x")))
              == ["data.txt", "real.so", "real.so.1"]
              and digest(real) == hashlib.sha256(lib).hexdigest()
              and digest(os.path.join(root, "usr/lib/x/data.txt"))
              == hashlib.sha256(data).hexdigest())
        for label, mutate in (("a bad hash", lambda c: c["sha256"].__setitem__("/usr/lib/x/real.so.1", "z" * 64)),
                              ("unsorted hashes", lambda c: c.__setitem__("sha256", dict(reversed(list(c["sha256"].items()))))),
                              ("an absolute repo path", lambda c: c.__setitem__("repo_paths", ["/x"])),
                              ("an ingredient with files", lambda c: c.__setitem__("factory_paths", ["/usr/lib/x/"])),
                              ("a missing field", lambda c: c.pop("license"))):
            broken = copy.deepcopy(lock)
            mutate(broken["components"][2] if label != "an ingredient with files" else broken["components"][1])
            verify("validate rejects %s" % label, bool(validate_lock(broken)))
        broken = copy.deepcopy(lock)
        broken["components"].reverse()
        verify("validate rejects unsorted components", bool(validate_lock(broken)))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    if lock_file and os.path.isfile(lock_file):
        problems = validate_lock(load_lock(lock_file))
        verify("the committed list is sound", not problems, problems[:3])
    else:
        print("SKIP  no committed list yet")
    print("SELFTEST %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main(argv=None):
    parser = argparse.ArgumentParser(
        description="ENG-07 third-party lock list check (read-only)")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write-lock", metavar="FILE")
    parser.add_argument("--validate", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--root", help="factory tree")
    parser.add_argument("--repo", help="repository checkout")
    parser.add_argument("--lock", help="lock list (default: the one next to this script)")
    parser.add_argument("--allow-shrink", action="store_true",
                        help="--write-lock: accept that locked paths are missing; "
                             "without it a list never loses an entry by accident")
    args = parser.parse_args(argv)
    if sum(1 for mode in (args.check, args.write_lock, args.validate, args.selftest)
           if mode) != 1:
        print("choose exactly one of --check, --write-lock, --validate, --selftest",
              file=sys.stderr)
        return 2
    lock_file = os.path.abspath(args.lock or DEFAULT_LOCK)
    if args.selftest:
        return selftest(lock_file)
    if not os.path.isfile(lock_file):
        print("lock list not found: %s" % lock_file, file=sys.stderr)
        return 2
    try:
        lock = load_lock(lock_file)
    except (OSError, ValueError) as exc:
        print("lock list cannot be read: %s" % exc, file=sys.stderr)
        return 2
    problems = validate_lock(lock)
    if problems:
        print("lock list is not sound:")
        for line in problems[:20]:
            print("  " + line)
        return 2
    if args.validate:
        print("lock list is sound: %d components, %d files, %d links" % (
            len(lock["components"]),
            sum(len(c.get("sha256", {})) for c in lock["components"]),
            sum(len(c.get("links", {})) for c in lock["components"])))
        return 0
    if not args.root:
        print("--root is required", file=sys.stderr)
        return 2
    root = os.path.abspath(args.root)
    if not os.path.isdir(root):
        print("factory tree not found: %s" % root, file=sys.stderr)
        return 2
    if args.write_lock:
        target = os.path.abspath(args.write_lock)
        if os.path.commonpath([target, root]) == root:
            print("--write-lock may not point inside --root", file=sys.stderr)
            return 2
        repo = os.path.abspath(args.repo) if args.repo else None
        if repo and not os.path.isdir(repo):
            print("repository not found: %s" % repo, file=sys.stderr)
            return 2
        lost, _counts = check(root, repo, lock)
        lost = [i for i in lost if i[1] in ("MISSING", "UNREADABLE", "LINK-MISSING")]
        if lost and not args.allow_shrink:
            print("refusing to regenerate: %d locked path(s) are missing or unreadable "
                  "(pass --allow-shrink to drop them on purpose)" % len(lost))
            for issue in lost[:20]:
                print("  %s %s %s" % (issue[0], issue[1], issue[2]))
            return 1
        fresh, unsafe = generate(root, lock)
        if unsafe:
            print("refusing to regenerate: the tree does not match the list's paths")
            for line in unsafe[:20]:
                print("  " + line)
            return 1
        with open(target, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(render(fresh))
        print("wrote %s (%d components)" % (target, len(fresh["components"])))
        return 0
    if not args.repo:
        print("--check needs --repo", file=sys.stderr)
        return 2
    repo = os.path.abspath(args.repo)
    if not os.path.isdir(repo):
        print("repository not found: %s" % repo, file=sys.stderr)
        return 2
    issues, counts = check(root, repo, lock)
    sys.stdout.write(summary(lock, issues, counts))
    return 1 if any(i[1] in FAILING for i in issues) else 0


if __name__ == "__main__":
    sys.exit(main())
