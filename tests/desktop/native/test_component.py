#!/usr/bin/env python3
"""Test the optional desktop transaction and continue the same session in occ."""
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import sqlite3
import subprocess
import sys
import tarfile
import tempfile
import termios
import time

from test_chat import FACE, FIXTURE, FONT, OCC, Model, history
from test_preview import read_frame, read_until, stop

REPO = Path(__file__).resolve().parents[3]
UPGRADE = REPO / "factory/usr/local/sbin/aik-upgrade"
PACKAGE = Path(sys.argv[7]).resolve()
DEST = "usr/local/libexec/aikernel/desktop"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def legacy_archive(output, location):
    data = b"existing W-7 component test canary\n"
    manifest = f"{hashlib.sha256(data).hexdigest()}\t0644\troot:root\tf\t/{location}\n"
    with tarfile.open(output, "w:gz") as tar:
        for name, payload in (("manifest.tsv", manifest.encode()), (f"files/{location}", data)):
            member = tarfile.TarInfo(name)
            member.size = len(payload)
            tar.addfile(member, io.BytesIO(payload))


def run(work):
    root = work / "system"
    home = work / "home"
    bin_dir = root / "usr/local/bin"
    bin_dir.mkdir(parents=True)
    home.mkdir(mode=0o700)
    occ = bin_dir / "occ"
    console = bin_dir / "aik-console"
    shutil.copy2(OCC, occ)
    shutil.copy2(REPO / "factory/usr/local/bin/aik-console", console)
    occ.chmod(0o755)
    console.chmod(0o755)
    console_digest = digest(console)
    occ_digest = digest(occ)
    state = home / ".local/state/aikernel/canvas/project.json"
    state.parent.mkdir(parents=True, mode=0o700)
    state.write_text('{"name":"fixture canvas"}\n')
    canvas_db = state.parent / "workspaces.db"
    database = home / "sessions.db"
    config = work / "model.toml"
    socket_dir = work / "unused-runtime"
    dictionary = home / "desktop-ime"
    model = Model()
    model.release.set()
    config.write_text(
        '[models.cloud]\nprovider_type="openai_compatible"\nmodel_name="fixture-chat"\n'
        f'base_url="http://127.0.0.1:{model.server.server_port}/v1"\napi_key="fixture-not-a-key"\n',
        encoding="utf-8",
    )
    env = {
        **os.environ, "HOME": str(home), "AIK_UPGRADE_ROOT": str(root), "OCC_DB": str(database),
        "AIK_DESKTOP_IME_USERDIR": str(dictionary), "AIK_IME_SCHEMA": "luna_pinyin",
        "XDG_RUNTIME_DIR": str(socket_dir), "OCC_MODEL_TOML": str(config),
        "OCC_PROVIDER_TOML": str(work / "no-providers.toml"), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }

    def upgrade(*args, want=0):
        done = subprocess.run(
            (UPGRADE, *args), env=env, capture_output=True, text=True, encoding="utf-8", timeout=10,
        )
        assert done.returncode == want, (args, done.returncode, done.stdout, done.stderr)
        return done

    def installed():
        return json.loads(upgrade("status", "components").stdout)

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args),
                                       text=True, encoding="utf-8", env=env).strip()

    loc = root / DEST
    archive_sha = digest(PACKAGE)
    install = ("install", "userland", "--component", "aik-desktop", PACKAGE, archive_sha)
    remove = ("uninstall", "component", "aik-desktop")
    master, slave = os.openpty()
    initial = termios.tcgetattr(slave)
    screen = work / "screen.png"
    preview = None
    output = bytearray()
    def launch(sid):
        return subprocess.Popen(
            (loc / "aik-desktop-graphics", screen, FONT, FACE, "--canvas", state.parent,
             "--chat", occ, database, "--ime", loc / "aik-ime", "--bridge", loc / "aik-occ-watch", sid),
            stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env,
        )

    def canvas_rows(sql="SELECT id,head FROM canvas ORDER BY id"):
        conn = sqlite3.connect(canvas_db.as_uri() + "?mode=ro", uri=True)
        try:
            return conn.execute(sql).fetchall()
        finally:
            conn.close()

    try:
        sid = seed("create")
        seed("title", sid, "桌面安装卸载验证")
        seed("user", sid, "保留这条原会话。暗号是旧松。")
        seed("answer", sid, "已记录旧松。")
        assert not installed()["installed"]
        assert not json.loads(upgrade(*remove).stdout)["installed"]
        assert "usage:" in upgrade("uninstall", "component", "aik-core", want=1).stderr
        refused = upgrade(*install[:-1], "0" * 64, want=1)
        assert "SHA-256 mismatch" in refused.stderr and not loc.exists()

        occ.chmod(0o755)
        with occ.open("ab") as stream:
            stream.write(b"\nfixture-build-mismatch\n")
        refused = upgrade(*install, want=1)
        assert "occ does not match" in refused.stderr and not loc.exists(), refused.stderr
        shutil.copy2(OCC, occ)
        occ.chmod(0o755)
        print("PASS digest pin and exact core dependency")

        native = root / "usr/local/share/aikernel/existing-w7"
        legacy = work / "legacy.tar.gz"
        legacy_archive(legacy, native.relative_to(root).as_posix())
        upgrade("install", "userland", legacy)
        native_fingerprint = digest(native)
        rollback_base = root / "var/lib/aikernel/userland-backups"
        previous_rollbacks = sorted(rollback_base.iterdir())
        assert len(previous_rollbacks) == 1

        refused_legacy = work / "legacy-wrong-target.tar.gz"
        legacy_archive(refused_legacy, f"{DEST}/unexpected")
        refused = upgrade("install", "userland", refused_legacy, want=1)
        assert "component channel" in refused.stderr and not loc.exists()

        stage = loc.parent / ".desktop.installing"
        stage.mkdir(parents=True)
        (stage / "aik-occ-watch").write_bytes(b"interrupted preview staging")
        assert installed()["pending_cleanup"]
        result = json.loads(upgrade(*install).stdout)
        assert result["installed"] and result["package_sha256"] == archive_sha
        assert not result["pending_cleanup"] and not stage.exists()
        assert set(result["files"]) == {"aik-desktop-graphics", "aik-occ-watch", "aik-ime"}
        assert all(digest(loc / name) == expected for name, expected in result["files"].items())
        assert not (root / "usr/lib/systemd").exists() and not (root / "etc/systemd").exists()
        assert "already installed" in upgrade(*install, want=1).stderr
        print("PASS optional install, recovery staging, receipt and legacy separation")

        preview = launch(sid)
        mark = read_until(preview, output, "Recent messages (2)")
        mark = max(mark, read_until(preview, output, "Pinyin input ready."))
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert not socket_dir.exists()
        assert "desktop is active" in upgrade(*remove, want=1).stderr
        assert installed() == result
        os.write(master, b"i\0nihao\r")
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert len(history(database, sid)) == 2
        os.write(master, b"\r")
        mark = read_until(preview, output, "Chat turn saved.", mark)
        mark = read_until(preview, output, "Recent messages (4)", mark)
        read_until(preview, output, "Graphical frame ready.", mark)
        assert "你好" in history(database, sid)[2][1]
        if target := os.environ.get("AIK_DESKTOP_PROOF"):
            (Path(target) / "installed-chat.png").write_bytes(read_frame(screen))
        os.write(master, b"d")
        mark = read_until(preview, output, "Desktop switcher opened.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        os.write(master, b"n")
        mark = read_until(preview, output, "Canvas created.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        os.write(master, b"l\r")
        mark = read_until(preview, output, "Canvas version committed.", mark)
        read_until(preview, output, "Graphical frame ready.", mark)
        assert canvas_rows() == [(1, 1), (2, 2)]
        os.write(master, b"gn\r")
        mark = read_until(preview, output, "Canvas timer layout preview.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert canvas_rows() == [(1, 1), (2, 2)]
        os.write(master, b"\r")
        mark = read_until(preview, output, "Canvas timer layout applied.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        expected_deadline = (int(time.time()) // 60 + 20) * 60
        clock = time.strftime("%H%M", time.localtime(expected_deadline)).encode("ascii")
        os.write(master, b"j" + clock + b"\r\r")
        mark = read_until(preview, output, "Canvas reminder time preview.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert canvas_rows("SELECT count(*) FROM timer") == [(0,)]
        os.write(master, b"\r")
        mark = read_until(preview, output, "Canvas reminder armed.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert canvas_rows() == [(1, 1), (2, 3)]
        assert canvas_rows("SELECT canvas_id,generation,deadline FROM timer") == [(2, 1, expected_deadline)]
        os.write(master, b"q")
        _, error = preview.communicate(timeout=6)
        assert preview.returncode == 0 and not error, (preview.returncode, error)
        assert termios.tcgetattr(slave) == initial
        print("PASS installed graphics, private bridge, IME, busy removal refusal and text recovery")

        canvas_digest = digest(canvas_db)
        known_files = {database: digest(database), state: digest(state), config: digest(config),
                       canvas_db: canvas_digest,
                       occ: occ_digest, console: console_digest, native: native_fingerprint}
        rime_state = {path: digest(path) for path in dictionary.rglob("*") if path.is_file()}
        assert rime_state
        extra = loc / "user-created-note"
        extra.write_text("do not delete this\n")
        assert "unregistered" in upgrade(*remove, want=1).stderr and extra.exists()
        extra.unlink()
        removed = json.loads(upgrade(*remove).stdout)
        assert not removed["installed"] and not removed["pending_cleanup"]
        assert not loc.exists() and sorted(rollback_base.iterdir()) == previous_rollbacks
        assert all(digest(path) == old for path, old in (known_files | rime_state).items())
        pending = loc.parent / ".desktop.removing"
        pending.mkdir()
        (pending / "aik-occ-watch").write_bytes(b"fixture remainder of a committed removal")
        assert installed()["pending_cleanup"]
        retried = json.loads(upgrade(*remove).stdout)
        assert not retried["installed"] and not retried["pending_cleanup"] and not pending.exists()

        terminal = subprocess.run(
            (occ, "-p", "接着刚才的会话继续。", "--session", sid), env=env,
            capture_output=True, text=True, encoding="utf-8", timeout=10,
        )
        assert terminal.returncode == 0, terminal.stderr
        sent = json.dumps(model.calls[1]["messages"], ensure_ascii=False)
        assert all(text in sent for text in ("暗号是旧松", "你好", "接着刚才的会话"))
        assert "接着刚才的会话" in history(database, sid)[-2][1]
        print("PASS removal preserves original session, text continuation, user data and unrelated W-7 backup")

        upgrade(*install)
        preview = launch(sid)
        output.clear()
        mark = read_until(preview, output, "Recent messages (4)")
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        os.write(master, b"d")
        mark = read_until(preview, output, "Desktop switcher opened.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        os.write(master, b"r")
        mark = read_until(preview, output, "Canvas opened.", mark)
        read_until(preview, output, "Graphical frame ready.", mark)
        assert canvas_rows() == [(1, 1), (2, 3)] and digest(canvas_db) == canvas_digest
        assert canvas_rows("SELECT canvas_id,generation,deadline FROM timer") == [(2, 1, expected_deadline)]
        os.write(master, b"q")
        _, error = preview.communicate(timeout=6)
        assert preview.returncode == 0 and not error, (preview.returncode, error)
        assert termios.tcgetattr(slave) == initial
        upgrade(*remove)
        print("PASS actual canvas database and reminder retained and reopened after reinstall")
    finally:
        os.close(master)
        os.close(slave)
        stop(preview)
        model.close()


if __name__ == "__main__":
    os.umask(0o022)
    with tempfile.TemporaryDirectory(prefix="aik-desktop-component-") as name:
        run(Path(name))
