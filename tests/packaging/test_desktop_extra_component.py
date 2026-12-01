#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Host-only tests for the B7-1/B7-2 Web/X11 desktop runtime component helper.

The test builds a deterministic Web package with the real builder, installs,
refuses and uninstalls it in a throw-away root, and exercises the X11 runtime
backup/restore transaction.  B7-2 adds the framebuffer greeter payload and
checks the factory-base fbterm wrapper separately.  It never needs root,
QEMU, an ISO or a network.
"""

import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import runpy
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
BUILDER = REPO / "build/desktop_component_pkg.py"
COMPONENT = REPO / "factory/usr/local/libexec/aikernel/desktop-extra-component"
UPGRADE = REPO / "factory/usr/local/sbin/aik-upgrade"
WRAPPER = REPO / "factory/usr/local/bin/fbterm"
GREETER = REPO / "user/console/greeter/aik-greeter"
GREETER_MEMBER = "files/usr/local/libexec/aikernel/aik-greeter"

checks = 0
fails = 0


def check(condition, label):
    global checks, fails
    checks += 1
    if condition:
        print(f"PASS {label}")
    else:
        fails += 1
        print(f"FAIL {label}")


def need(condition, label):
    check(condition, label)
    if not condition:
        raise RuntimeError(label)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def digest_path(path):
    return digest(Path(path).read_bytes())


def elf_header():
    data = bytearray(64)
    data[:6] = b"\x7fELF\x02\x01"
    data[18:20] = b"\x3e\x00"
    return bytes(data)


def make_source(base):
    source = base / "src"
    for directory in ("static", "data", "locales", "tests"):
        (source / directory).mkdir(parents=True, exist_ok=True)
    (source / "desktopd").write_bytes(elf_header())
    (source / "README.md").write_text("# fixture desktop\n", encoding="utf-8")
    (source / "theme.json").write_text('{"theme": "fixture"}\n', encoding="utf-8")
    (source / "static/a.js").write_text("console.log('fixture');\n", encoding="utf-8")
    (source / "static/screenshot.py").write_text("print('shot')\n", encoding="utf-8")
    (source / "data/apps.json").write_text('{"apps": []}\n', encoding="utf-8")
    (source / "locales/zh.txt").write_text("hello\n", encoding="utf-8")
    (source / "run.sh").write_text("#!/bin/sh\n", encoding="utf-8")
    (source / "Makefile").write_text("all:\n", encoding="utf-8")
    (source / "desktopd.c").write_text("int main(void) { return 0; }\n", encoding="utf-8")
    (source / "server.py").write_text("raise SystemExit\n", encoding="utf-8")
    (source / "tests/test_dt.c").write_text("int main(void) { return 0; }\n", encoding="utf-8")
    unit = base / "aik-desktop.service"
    unit.write_text("[Unit]\nDescription=fixture\n", encoding="utf-8")
    return source, unit


def make_root(base, name="root"):
    root = (base / name).resolve()
    binaries = root / "usr/local/bin"
    binaries.mkdir(parents=True, mode=0o755)
    occ = binaries / "occ"
    occ.write_bytes(b"#!/bin/sh\nexit 0\n")
    occ.chmod(0o755)
    console = binaries / "aik-console"
    console.write_bytes(b"#!/bin/sh\nexit 0\n")
    console.chmod(0o755)
    return root


def run_component(root, *args):
    env = dict(os.environ)
    env["AIK_UPGRADE_ROOT"] = str(root)
    return subprocess.run([str(COMPONENT), *args], env=env,
                          capture_output=True, text=True)


def run_upgrade(root, *args):
    env = dict(os.environ)
    env["AIK_UPGRADE_ROOT"] = str(root)
    return subprocess.run([str(UPGRADE), *args], env=env,
                          capture_output=True, text=True)


def build_package(base, source, unit, occ, name="desktop-web.tar.gz"):
    output = base / name
    done = subprocess.run([sys.executable, str(BUILDER), str(output), "--web",
                           "--source-dir", str(source), "--unit", str(unit), "--occ", str(occ)],
                          capture_output=True, text=True)
    need(done.returncode == 0, f"builder exits 0 ({done.stderr.strip()[:160]})")
    need(output.is_file(), "builder writes the package")
    return output, digest_path(output)


def read_members(path):
    members = {}
    with tarfile.open(path, "r:gz") as tar:
        for member in tar:
            members[member.name] = (member.mode & 0o777, tar.extractfile(member).read())
    return members


def write_members(path, members):
    with path.open("wb") as output:
        with gzip.GzipFile(filename="", fileobj=output, mode="wb", mtime=0) as compressed:
            with tarfile.open(fileobj=compressed, mode="w|", format=tarfile.USTAR_FORMAT) as tar:
                for name in sorted(members):
                    mode, data = members[name]
                    member = tarfile.TarInfo(name)
                    member.size = len(data)
                    member.mode = mode
                    tar.addfile(member, io.BytesIO(data))


def metadata_bytes(occ_digest):
    meta = {"format": "aikernel.desktop-web.v1", "id": "aik-desktop-web",
            "arch": "x86_64", "occ_sha256": occ_digest}
    return json.dumps(meta, sort_keys=True).encode() + b"\n", meta


def manifest_bytes(entries):
    lines = []
    for name in sorted(entries):
        mode, data = entries[name]
        path = "/" + name[len("files/"):]
        lines.append(f"{digest(data)}\t{mode:04o}\troot:root\tf\t{path}\n")
    return "".join(lines).encode()


def install_args(package, package_sha):
    return ("install", "userland", "--component", "aik-desktop-web", str(package), package_sha)


def test_builder(base, source, unit, root, package, package_sha):
    entries = read_members(package)
    names = list(entries)
    expected = {
        "component.json", "manifest.tsv",
        "files/etc/systemd/system/aik-desktop.service",
        "files/opt/aikdesktop/README.md",
        "files/opt/aikdesktop/data/apps.json",
        "files/opt/aikdesktop/desktopd",
        "files/opt/aikdesktop/locales/zh.txt",
        "files/opt/aikdesktop/static/a.js",
        "files/opt/aikdesktop/static/screenshot.py",
        "files/opt/aikdesktop/theme.json",
        GREETER_MEMBER,
    }
    need(set(names) == expected, "package members are exactly the component path set")
    need(names == sorted(names), "package member order is sorted by path")
    need(not any("run.sh" in name or name.endswith("Makefile") or name.endswith(".c") or
                 name.endswith("server.py") or "/tests/" in name for name in names),
         "package excludes run.sh, Makefile, C sources, server.py and tests/")
    need(entries["files/opt/aikdesktop/desktopd"][0] == 0o755, "desktopd member is 0755")
    need(entries[GREETER_MEMBER][0] == 0o755, "greeter member is 0755")
    need(entries[GREETER_MEMBER][1] == GREETER.read_bytes(),
         "package ships the repository greeter byte for byte")
    need(all(mode == 0o644 for name, (mode, _) in entries.items()
             if name not in ("files/opt/aikdesktop/desktopd", GREETER_MEMBER)),
         "all other package members are 0644")
    raw = gzip.decompress(package.read_bytes())
    need(raw[257:262] == b"ustar", "package uses the USTAR format")
    need(package.read_bytes()[4:8] == b"\x00\x00\x00\x00", "gzip mtime is zero")

    occ_digest = digest_path(root / "usr/local/bin/occ")
    expected_meta, meta = metadata_bytes(occ_digest)
    need(entries["component.json"][1] == expected_meta, "component.json is exact sorted JSON")
    need(meta["arch"] == "x86_64" and meta["id"] == "aik-desktop-web", "component metadata identity")

    manifest = entries["manifest.tsv"][1].decode("utf-8")
    lines = manifest.splitlines()
    need(len(lines) == 9, "manifest has one line per file")
    paths = [line.split("\t")[4] for line in lines]
    need(paths == sorted(paths) and len(set(paths)) == len(paths), "manifest paths are sorted and unique")
    ok = True
    for line, path in zip(lines, paths):
        sha, mode, owner, kind, name = line.split("\t")
        member = entries["files" + path]
        ok = (ok and name == path and owner == "root:root" and kind == "f" and
              sha == digest(member[1]) and int(mode, 8) == member[0])
    need(ok, "manifest digests and modes match every member")

    second, second_sha = build_package(base, source, unit, root / "usr/local/bin/occ",
                                       "desktop-web-second.tar.gz")
    need(second_sha == package_sha and second.read_bytes() == package.read_bytes(),
         "the builder is deterministic for identical input")

    bad_source = base / "bad-src"
    shutil.copytree(source, bad_source)
    (bad_source / "desktopd").write_bytes(b"not an elf\n")
    rejected = subprocess.run([sys.executable, str(BUILDER), str(base / "bad.tar.gz"), "--web",
                               "--source-dir", str(bad_source), "--unit", str(unit),
                               "--occ", str(root / "usr/local/bin/occ")],
                              capture_output=True, text=True)
    need(rejected.returncode != 0, "builder rejects a non-x86-64 desktopd")


def test_web(base, source, unit, root, package, package_sha):
    entries = read_members(package)
    fresh = run_upgrade(root, "status", "components", "aik-desktop-web")
    check(fresh.returncode == 0, "fresh web status exits 0")
    state = json.loads(fresh.stdout)
    check(state.get("id") == "aik-desktop-web", "fresh status id")
    check(state.get("installed") is False, "fresh status not installed")
    check(state.get("pending_cleanup") is False, "fresh status has no pending cleanup")

    note = root / "opt/aikdesktop/user-note.txt"
    note.parent.mkdir(parents=True, mode=0o755)
    note.write_text("keep me\n", encoding="utf-8")

    refused = run_upgrade(root, *install_args(package, "0" * 64))
    check(refused.returncode == 1, "bad caller SHA is refused")
    check("SHA-256 mismatch" in refused.stderr, "bad caller SHA names the mismatch")
    check(not (root / "opt/aikdesktop/desktopd").exists(), "bad caller SHA writes no payload")
    check(not (root / "var/lib/aikernel/components/aik-desktop-web").exists(),
          "bad caller SHA writes no receipt directory")

    decoy = base / "decoy-occ"
    decoy.write_bytes(b"#!/bin/sh\nexit 0\n# different occ\n")
    decoy_package, decoy_sha = build_package(base, source, unit, decoy, "decoy.tar.gz")
    refused = run_upgrade(root, *install_args(decoy_package, decoy_sha))
    check(refused.returncode == 1, "occ mismatch is refused")
    check("occ does not match" in refused.stderr, "occ mismatch names the dependency")
    check(not (root / "opt/aikdesktop/desktopd").exists(), "occ mismatch writes no payload")

    tampered = dict(entries)
    mode, _ = tampered["files/opt/aikdesktop/static/a.js"]
    tampered["files/opt/aikdesktop/static/a.js"] = (mode, b"tampered member\n")
    tampered_path = base / "tampered-member.tar.gz"
    write_members(tampered_path, tampered)
    refused = run_upgrade(root, *install_args(tampered_path, digest_path(tampered_path)))
    check(refused.returncode == 1, "tampered member digest is refused")
    check("digest mismatch" in refused.stderr, "tampered member names the digest")
    check(not (root / "opt/aikdesktop/desktopd").exists(), "tampered member writes no payload")

    meta_blob, meta = metadata_bytes(digest_path(root / "usr/local/bin/occ"))
    evil = {
        "component.json": (0o644, meta_blob),
        "manifest.tsv": (0o644, f"{digest(b'x')}\t0644\troot:root\tf\t/etc/passwd\n".encode()),
        "files/etc/passwd": (0o644, b"x"),
    }
    evil_path = base / "outside.tar.gz"
    write_members(evil_path, evil)
    refused = run_upgrade(root, *install_args(evil_path, digest_path(evil_path)))
    check(refused.returncode == 1, "path outside the component is refused")
    check("outside the component" in refused.stderr, "path outside the component names the rule")
    check(not (root / "etc/passwd").exists(), "path outside the component writes nothing")

    traversal = {
        "component.json": (0o644, meta_blob),
        "manifest.tsv": (0o644, f"{digest(b'x')}\t0644\troot:root\tf\t/opt/aikdesktop/../etc/x\n".encode()),
        "files/opt/aikdesktop/../etc/x": (0o644, b"x"),
    }
    traversal_path = base / "traversal.tar.gz"
    write_members(traversal_path, traversal)
    refused = run_upgrade(root, *install_args(traversal_path, digest_path(traversal_path)))
    check(refused.returncode == 1 and "not normalized" in refused.stderr,
          "dot-dot path is refused as not normalized")

    symlink_path = base / "symlink.tar.gz"
    with symlink_path.open("wb") as output:
        with gzip.GzipFile(filename="", fileobj=output, mode="wb", mtime=0) as compressed:
            with tarfile.open(fileobj=compressed, mode="w|", format=tarfile.USTAR_FORMAT) as tar:
                for name in ("component.json", "manifest.tsv"):
                    data = entries[name][1]
                    member = tarfile.TarInfo(name)
                    member.size = len(data)
                    member.mode = 0o644
                    tar.addfile(member, io.BytesIO(data))
                link = tarfile.TarInfo("files/opt/aikdesktop/static/link")
                link.type = tarfile.SYMTYPE
                link.linkname = "/etc/passwd"
                tar.addfile(link)
    refused = run_upgrade(root, *install_args(symlink_path, digest_path(symlink_path)))
    check(refused.returncode == 1 and "nonregular" in refused.stderr,
          "symlink package member is refused")

    payload = {name: entry for name, entry in entries.items()
               if name.startswith("files/") and name != GREETER_MEMBER}
    missing = dict(payload)
    missing["component.json"] = (0o644, meta_blob)
    missing["manifest.tsv"] = (0o644, manifest_bytes(payload))
    missing_path = base / "missing-greeter.tar.gz"
    write_members(missing_path, missing)
    refused = run_upgrade(root, *install_args(missing_path, digest_path(missing_path)))
    check(refused.returncode == 1, "package without the greeter is refused")
    check("greeter" in refused.stderr, "missing greeter names the requirement")

    wrong = dict(entries)
    wrong[GREETER_MEMBER] = (0o644, entries[GREETER_MEMBER][1])
    wrong_payload = {name: entry for name, entry in wrong.items()
                     if name.startswith("files/")}
    wrong["manifest.tsv"] = (0o644, manifest_bytes(wrong_payload))
    wrong_path = base / "wrong-greeter-mode.tar.gz"
    write_members(wrong_path, wrong)
    refused = run_upgrade(root, *install_args(wrong_path, digest_path(wrong_path)))
    check(refused.returncode == 1 and "mode is not 0755" in refused.stderr,
          "greeter with a non-0755 mode is refused")

    installed = run_upgrade(root, *install_args(package, package_sha))
    need(installed.returncode == 0, f"valid package installs ({installed.stderr.strip()[:160]})")
    state = json.loads(installed.stdout)
    check(state.get("installed") is True, "install reports installed")
    check(state.get("pending_cleanup") is False, "install reports no pending cleanup")
    check(state.get("package_sha256") == package_sha, "install receipt pins the package SHA")
    check(state.get("metadata") == meta, "install reports the component metadata")
    check(set(state.get("files", {})) ==
          {"/" + name[len("files/"):] for name in entries if name.startswith("files/")},
          "install receipt lists every payload file")

    ok = True
    for name, (member_mode, data) in entries.items():
        if not name.startswith("files/"):
            continue
        target = root / name[len("files/"):]
        ok = ok and target.is_file() and target.read_bytes() == data
        ok = ok and stat.S_IMODE(target.stat().st_mode) == member_mode
    need(ok, "installed payload matches the package byte for byte")

    mode_file = root / "etc/aikernel/console.d/default-mode.conf"
    need(mode_file.read_bytes() == b"desktop\n", "install sets default-mode.conf to desktop")
    need(stat.S_IMODE(mode_file.stat().st_mode) == 0o644, "default-mode.conf is 0644")
    receipt_path = root / "var/lib/aikernel/components/aik-desktop-web/install.json"
    receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
    need(set(receipt) == {"package_sha256", "metadata", "files", "dirs"},
         "receipt has package_sha256, metadata, files and dirs")
    need(isinstance(receipt["dirs"], list) and all(name.startswith("/") for name in receipt["dirs"]),
         "receipt dirs are absolute")
    need((root / "usr/local/bin/aik-console").is_file(), "install leaves the text console lifeline")
    greeter_target = root / "usr/local/libexec/aikernel/aik-greeter"
    need(greeter_target.is_file() and greeter_target.read_bytes() == GREETER.read_bytes(),
         "install writes the greeter byte for byte")
    need(stat.S_IMODE(greeter_target.stat().st_mode) == 0o755,
         "installed greeter keeps mode 0755")
    need((root / "opt/aikdesktop/user-note.txt").read_text(encoding="utf-8") == "keep me\n",
         "install leaves unrelated files alone")
    audit = root / "var/log/aik-upgrade.log"
    audit_text = audit.read_text(encoding="utf-8") if audit.is_file() else ""
    need("action=desktop-extra-component" in audit_text and "operation=install phase=done" in audit_text,
         "aik-upgrade audits through desktop-extra-component")

    repeat = run_upgrade(root, *install_args(package, package_sha))
    check(repeat.returncode == 1 and "already installed" in repeat.stderr,
          "reinstall is refused")
    check(mode_file.read_bytes() == b"desktop\n", "refused reinstall leaves default-mode.conf alone")

    target = root / "opt/aikdesktop/static/a.js"
    healthy = target.read_bytes()
    target.write_bytes(b"locally changed\n")
    refused = run_upgrade(root, "uninstall", "component", "aik-desktop-web")
    check(refused.returncode == 1 and "file changed" in refused.stderr,
          "uninstall refuses a changed payload file")
    check(mode_file.read_bytes() == b"desktop\n", "refused uninstall does not switch the default mode")
    check(receipt_path.is_file() and (root / "etc/systemd/system/aik-desktop.service").is_file(),
          "refused uninstall deletes nothing")
    target.write_bytes(healthy)

    removed = run_upgrade(root, "uninstall", "component", "aik-desktop-web")
    need(removed.returncode == 0, f"uninstall succeeds ({removed.stderr.strip()[:160]})")
    state = json.loads(removed.stdout)
    check(state.get("installed") is False, "uninstall reports not installed")
    check(state.get("pending_cleanup") is False, "uninstall reports no pending cleanup")
    check(not (root / "opt/aikdesktop/desktopd").exists(), "uninstall removes the runtime")
    check(not (root / "usr/local/libexec/aikernel/aik-greeter").exists(),
          "uninstall removes the greeter")
    check(not (root / "etc/systemd/system/aik-desktop.service").exists(),
          "uninstall removes the unit")
    check(not receipt_path.exists(), "uninstall removes the receipt")
    check(mode_file.read_bytes() == b"console\n", "uninstall sets default-mode.conf to console")
    check(stat.S_IMODE(mode_file.stat().st_mode) == 0o644, "uninstall keeps default-mode.conf 0644")
    check((root / "usr/local/bin/occ").is_file() and
          (root / "usr/local/bin/aik-console").is_file(),
          "uninstall leaves occ and aik-console intact")
    check((root / "opt/aikdesktop/user-note.txt").is_file(), "uninstall preserves unrelated files")
    check(not (root / "var/lib/aikernel/components/aik-desktop-web").exists(),
          "uninstall prunes the receipt directory")

    again = run_upgrade(root, "uninstall", "component", "aik-desktop-web")
    check(again.returncode == 0 and json.loads(again.stdout).get("installed") is False,
          "second uninstall is a clean no-op")
    cycle = run_upgrade(root, *install_args(package, package_sha))
    check(cycle.returncode == 0, "reinstall after uninstall succeeds")
    check(run_upgrade(root, "uninstall", "component", "aik-desktop-web").returncode == 0,
          "reinstalled component uninstalls again")


def test_rollback(base, package, package_sha):
    root = make_root(base, "rollback-root")
    (root / "opt/aikdesktop").mkdir(parents=True, mode=0o755)
    outside = base / "outside-static"
    outside.mkdir()
    (root / "opt/aikdesktop/static").symlink_to(outside, target_is_directory=True)
    refused = run_upgrade(root, *install_args(package, package_sha))
    check(refused.returncode == 1, "install failure after partial writes is refused")
    check("unsafe component directory" in refused.stderr,
          "install failure names the unsafe directory")
    leftovers = [path for path in (
        "etc/systemd/system/aik-desktop.service",
        "opt/aikdesktop/README.md",
        "opt/aikdesktop/theme.json",
        "opt/aikdesktop/desktopd",
        "opt/aikdesktop/data/apps.json",
        "opt/aikdesktop/locales/zh.txt",
        "usr/local/libexec/aikernel/aik-greeter",
    ) if os.path.lexists(root / path)]
    check(not leftovers, "failed install rolls back every payload file")
    check(not (root / "var/lib/aikernel/components/aik-desktop-web").exists(),
          "failed install rolls back the receipt directory")
    check(not (root / "etc/aikernel/console.d/default-mode.conf").exists(),
          "failed install leaves default-mode.conf absent")


def make_x11_root(base):
    root = make_root(base, "x11root")
    # merged-usr root: /lib is a symlink to usr/lib, like the factory image.
    (root / "usr/lib/x86_64-linux-gnu").mkdir(parents=True, exist_ok=True,
                                               mode=0o755)
    (root / "lib").symlink_to("usr/lib")
    entries = (
        ("/usr/bin/Xvfb", "xvfb 2:21.1.12-1ubuntu1", b"xvfb fixture\n"),
        ("/usr/lib/x86_64-linux-gnu/libfixture.so.0", "builder package library",
         b"library fixture\n"),
        ("/lib/x86_64-linux-gnu/libmerged.so.0", "builder package library",
         b"merged fixture\n"),
        ("/usr/share/fonts/X11/misc/fixture.pcf.gz", "factory base", b"font fixture\n"),
    )
    files = {}
    for path, origin, data in entries:
        target = root / path.lstrip("/")
        target.parent.mkdir(parents=True, exist_ok=True, mode=0o755)
        target.write_bytes(data)
        target.chmod(0o644)
        files[path] = {"origin": origin, "sha256": digest(data)}
    manifest = {"xvfb_package_sha256": "0" * 64, "files": files}
    text = json.dumps(manifest, sort_keys=True, indent=2) + "\n"
    manifest_path = root / "etc/aikernel/X11-RUNTIME.json"
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    manifest_path.write_text(text, encoding="utf-8")
    return root, manifest, text


def test_x11(base):
    root, manifest, original_text = make_x11_root(base)
    backup_dir = root / "var/lib/aikernel/components/aik-desktop-x11-runtime/backup"
    record = root / "var/lib/aikernel/components/aik-desktop-x11-runtime/backup.json"
    manifest_path = root / "etc/aikernel/X11-RUNTIME.json"
    builder_paths = {"/usr/bin/Xvfb": b"xvfb fixture\n",
                     "/usr/lib/x86_64-linux-gnu/libfixture.so.0": b"library fixture\n",
                     "/lib/x86_64-linux-gnu/libmerged.so.0": b"merged fixture\n"}
    factory_path = "/usr/share/fonts/X11/misc/fixture.pcf.gz"

    fresh = run_upgrade(root, "status", "components", "aik-desktop-x11-runtime")
    check(fresh.returncode == 0, "fresh X11 status exits 0")
    state = json.loads(fresh.stdout)
    check(state.get("id") == "aik-desktop-x11-runtime", "fresh X11 status id")
    check(state.get("installed") is True, "fresh X11 status sees the runtime manifest")
    check(state.get("pending_cleanup") is False, "fresh X11 status has no backup")

    removed = run_upgrade(root, "uninstall", "component", "aik-desktop-x11-runtime")
    need(removed.returncode == 0, f"X11 runtime uninstall succeeds ({removed.stderr.strip()[:160]})")
    state = json.loads(removed.stdout)
    check(state.get("installed") is False, "X11 uninstall reports not installed")
    check(state.get("pending_cleanup") is True, "X11 uninstall reports the pending backup")
    ok = True
    for path, data in builder_paths.items():
        backup = backup_dir / path.lstrip("/")
        ok = ok and backup.is_file() and backup.read_bytes() == data
        ok = ok and not (root / path.lstrip("/")).exists()
    need(ok, "X11 uninstall moves only builder files into the backup")
    check((root / factory_path.lstrip("/")).read_bytes() == b"font fixture\n",
          "X11 uninstall leaves factory-base files in place")
    moved_manifest = backup_dir / "etc/aikernel/X11-RUNTIME.json"
    need(moved_manifest.read_text(encoding="utf-8") == original_text,
         "X11 uninstall moves the original manifest into the backup")
    saved = json.loads(record.read_text(encoding="utf-8"))
    need(saved.get("manifest") == manifest, "backup record keeps the original manifest")
    need(saved.get("files") == {path: digest(data) for path, data in builder_paths.items()},
         "backup record pins every moved file digest")

    restored = run_upgrade(root, "install", "userland", "--component", "aik-desktop-x11-runtime")
    need(restored.returncode == 0, f"X11 runtime restore succeeds ({restored.stderr.strip()[:160]})")
    state = json.loads(restored.stdout)
    check(state.get("installed") is True, "X11 restore reports installed")
    check(state.get("pending_cleanup") is False, "X11 restore clears the backup record")
    ok = True
    for path, data in builder_paths.items():
        target = root / path.lstrip("/")
        ok = ok and target.is_file() and target.read_bytes() == data
    need(ok, "X11 restore puts builder files back with identical bytes")
    need(manifest_path.read_text(encoding="utf-8") == original_text,
         "X11 restore puts the original manifest back")
    need(not record.exists() and not backup_dir.exists(),
         "X11 restore removes the backup record and empty backup directories")
    check((root / factory_path.lstrip("/")).read_bytes() == b"font fixture\n",
          "X11 restore never touches factory-base files")

    target = root / "usr/bin/Xvfb"
    healthy = target.read_bytes()
    target.write_bytes(b"changed after install\n")
    refused = run_upgrade(root, "uninstall", "component", "aik-desktop-x11-runtime")
    check(refused.returncode == 1 and "file changed" in refused.stderr,
          "X11 uninstall refuses a changed file")
    check(contains(manifest_path) and not backup_dir.exists() and not record.exists(),
          "refused X11 uninstall moves nothing")
    target.write_bytes(healthy)

    removed = run_upgrade(root, "uninstall", "component", "aik-desktop-x11-runtime")
    need(removed.returncode == 0, "X11 uninstall succeeds after the repair")
    backup_xvfb = backup_dir / "usr/bin/Xvfb"
    backup_xvfb.write_bytes(b"changed inside the backup\n")
    refused = run_upgrade(root, "install", "userland", "--component", "aik-desktop-x11-runtime")
    check(refused.returncode == 1 and "backup file changed" in refused.stderr,
          "X11 restore refuses a changed backup file")
    check(record.is_file() and backup_xvfb.is_file() and not target.exists(),
          "refused X11 restore moves nothing")
    backup_xvfb.write_bytes(healthy)

    restored = run_upgrade(root, "install", "userland", "--component", "aik-desktop-x11-runtime")
    check(restored.returncode == 0 and target.read_bytes() == healthy,
          "X11 restore succeeds after the backup repair")
    missing = run_upgrade(root, "install", "userland", "--component", "aik-desktop-x11-runtime")
    check(missing.returncode == 1 and "no X11 runtime backup" in missing.stderr,
          "X11 restore without a backup is refused")


def test_x11_escape(base):
    root = make_root(base, "x11escape")
    outside = base / "outside"
    outside.mkdir(mode=0o755)
    payload = b"outside fixture\n"
    (outside / "x.so").write_bytes(payload)
    (root / "bad").symlink_to(outside)
    files = {"/bad/x.so": {"origin": "builder package library",
                           "sha256": digest(payload)}}
    manifest = {"xvfb_package_sha256": "0" * 64, "files": files}
    manifest_path = root / "etc/aikernel/X11-RUNTIME.json"
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    manifest_path.write_text(json.dumps(manifest, sort_keys=True) + "\n",
                             encoding="utf-8")
    refused = run_upgrade(root, "uninstall", "component",
                          "aik-desktop-x11-runtime")
    check(refused.returncode == 1 and "escapes the root" in refused.stderr,
          "X11 uninstall refuses a directory symlink outside the root")
    check((outside / "x.so").read_bytes() == payload
          and manifest_path.is_file()
          and not (root / "var/lib/aikernel/components/"
                          "aik-desktop-x11-runtime/backup").exists(),
          "refused symlinked-parent uninstall moves nothing")


def contains(path):
    return os.path.lexists(path)


def test_factory_wrapper():
    """B7-2: the fbterm wrapper is a factory-base file, not a Web payload."""
    need(WRAPPER.is_file(), "factory fbterm wrapper exists")
    need(stat.S_IMODE(WRAPPER.stat().st_mode) & 0o111,
         "factory fbterm wrapper has an executable mode")
    text = WRAPPER.read_text(encoding="utf-8")
    need("AIK_CONSOLE_GATE_ONLY" in text,
         "wrapper gates on AIK_CONSOLE_GATE_ONLY")
    need("/usr/local/libexec/aikernel/aik-greeter" in text,
         "wrapper points at the greeter install path")
    need('exec /usr/bin/fbterm "$@"' in text,
         "wrapper falls back to the real fbterm")
    done = subprocess.run(["sh", "-n", str(WRAPPER)], capture_output=True, text=True)
    need(done.returncode == 0, "wrapper is valid POSIX sh")
    manifest = runpy.run_path(str(REPO / "packaging/factory/factory_manifest.py"))
    rows = [entry for entry in manifest["ENTRIES"]
            if entry["path"] == "/usr/local/bin/fbterm"]
    need(len(rows) == 1 and rows[0]["src"] == "factory/usr/local/bin/fbterm" and
         rows[0]["installer"] == "refresh" and rows[0]["mode"] == "0755",
         "factory manifest refreshes /usr/local/bin/fbterm")


def main():
    os.umask(0o022)
    with tempfile.TemporaryDirectory(prefix="aik-desktop-extra-") as name:
        base = Path(name).resolve()
        source, unit = make_source(base)
        root = make_root(base)
        package, package_sha = build_package(base, source, unit, root / "usr/local/bin/occ")
        test_builder(base, source, unit, root, package, package_sha)
        test_web(base, source, unit, root, package, package_sha)
        test_rollback(base, package, package_sha)
        test_x11(base)
        test_x11_escape(base)
        test_factory_wrapper()


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        fails += 1
        print(f"ABORT {error}")
    print("test_desktop_extra_component: %d checks, %s"
          % (checks, "FAIL" if fails else "all pass"))
    sys.exit(1 if fails else 0)
