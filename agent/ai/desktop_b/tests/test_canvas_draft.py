#!/usr/bin/env python3
"""Verify a real OCC turn feeds a reviewed native canvas revision."""
from contextlib import closing, contextmanager
from pathlib import Path
import json
import os
import select
import sqlite3
import subprocess
import tempfile
import termios

from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW, Model, history
from test_preview import read_frame, read_until, stop


DRAFT = {"columns": 12, "items": [
    {"id": "now", "type": "card", "rect": [0, 0, 4, 3], "label": "本地时间", "style": "accent", "value": {"bind": "clock"}},
    {"id": "ram", "type": "card", "rect": [4, 0, 4, 3], "label": "系统内存", "value": {"bind": "ram"}},
    {"id": "disk", "type": "card", "rect": [8, 0, 4, 3], "label": "根分区余量", "value": {"bind": "disk"}},
    {"id": "files", "type": "app", "rect": [9, 4, 2, 2], "label": "文件管理器", "value": {"app": "files"}},
]}
FENCE = "```aik-canvas\n"


def fenced(layout):
    return FENCE + json.dumps(layout, ensure_ascii=False, separators=(",", ":")) + "\n```"


def run(root):
    home, canvas, files = root / "home", root / "canvas", root / "files"
    for directory in (home, canvas, files):
        directory.mkdir(mode=0o700)
    (files / "项目文档").mkdir()
    database = root / "sessions.db"
    config = root / "model.toml"
    model = Model((fenced(DRAFT), fenced({"columns": 12, "items": [], "settings": []}),
                   FENCE + "a" * 525 + "\n```", fenced(DRAFT), fenced({**DRAFT, "wallpaper": "plain"}), fenced({"operation": "timer.add"})))
    config.write_text(
        '[models.cloud]\nprovider_type="openai_compatible"\nmodel_name="fixture-chat"\n'
        f'base_url="http://127.0.0.1:{model.server.server_port}/v1"\napi_key="fixture-not-a-key"\n',
        encoding="utf-8",
    )
    env = {
        **os.environ, "HOME": str(home), "OCC_DB": str(database),
        "OCC_MODEL_TOML": str(config), "OCC_PROVIDER_TOML": str(root / "no-providers.toml"),
        "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }
    frames = {}

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args),
                                       text=True, encoding="utf-8", env=env).strip()

    def query(sql):
        with closing(sqlite3.connect(canvas / "workspaces.db")) as connection:
            return connection.execute(sql).fetchall()

    def heads():
        return query("SELECT head FROM canvas ORDER BY id")

    sid = seed("create")
    seed("title", sid, "设计我的写作画布")
    seed("user", sid, "上次我们讨论了蓝杉。")
    seed("answer", sid, "接下来写工作日志。")

    @contextmanager
    def seat(name, count):
        screen = root / (name + ".png")
        master, slave = os.openpty()
        original = termios.tcgetattr(slave)
        process = None
        output = bytearray()
        try:
            process = subprocess.Popen(
                (PREVIEW, screen, FONT, FACE, "--canvas", canvas, "--files-root", files,
                 "--chat", OCC, database,
                 "--bridge", BRIDGE, sid), env=env, stdin=slave, stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
            )
            mark = max(read_until(process, output, f"Recent messages ({count})"),
                       read_until(process, output, "Chat source ready."))
            read_until(process, output, "Graphical frame ready.", mark)

            def send(keys, *markers, proof=None):
                while select.select([process.stdout], [], [], 0)[0]:
                    chunk = os.read(process.stdout.fileno(), 8192)
                    assert chunk, process.poll()
                    output.extend(chunk)
                start = len(output)
                os.write(master, keys)
                for marker in markers:
                    start = read_until(process, output, marker, start)
                read_until(process, output, "Graphical frame ready.", start)
                frame = read_frame(screen)
                if proof:
                    frames[proof + ".png"] = frame
                return frame

            yield send
            os.write(master, b"q")
            _, error = process.communicate(timeout=7)
            assert process.returncode == 0 and not error, (process.returncode, error)
            assert termios.tcgetattr(slave) == original
        finally:
            os.close(master)
            os.close(slave)
            stop(process)

    try:
        with seat("send", 2) as key:
            key(b"d", "Desktop switcher opened.")
            key(b"n", "Canvas created.")
            desktop = key(b"f", "File manager opened.", proof="00-file-manager")
            assert key(b"1") != desktop
            key(b"\x1b")
            key(b"a")
            key(b"b", proof="01-design-in-chat")
            natural = "把文件管理器快捷方式移到右下角，其他布局照旧。"
            key(natural.encode())
            key(b"\r", "Chat turn saved.", "Recent messages (4)", proof="02-saved-draft")
            assert len(model.calls) == 1 and not model.calls[0].get("tools")
            turns = json.dumps(model.calls[0]["messages"], ensure_ascii=False)
            assert all(value in turns for value in ("蓝杉", natural, "aik-canvas", "<=512"))
            request = model.calls[0]["messages"][-1]["content"]
            reference = request.split("Current layout of the most recently opened canvas:\n", 1)[1]
            shortcuts = [tile for tile in json.loads(reference)["items"] if tile["type"] == "app"]
            assert len(shortcuts) == 1 and shortcuts[0]["rect"] == [0, 4, 2, 2]
            base = json.loads(reference)
            base["items"][-1]["rect"] = [9, 4, 2, 2]
            assert base == DRAFT
            assert json.loads(history(database, sid)[-1][1])[0]["text"] == fenced(DRAFT)
            assert heads() == [(1,), (1,)]

        with seat("review", 4) as key:
            key(b"c")
            key(b"g", "Canvas draft target requested.", proof="03-pick-target")
            key(b"n")
            assert heads() == [(1,), (1,)]
            draft = key(b"2\r", "Canvas draft review opened.", proof="04-draft-review")
            assert heads() == [(1,), (1,)]
            assert key(b"v", proof="05-base-comparison") != draft
            key(b"\r")
            assert heads() == [(1,), (1,)]
            key(b"\x1b")
            key(b"a")
            assert heads() == [(1,), (1,)]

            key(b"g", "Canvas draft target requested.")
            key(b"2", "Canvas draft review opened.")
            with seat("parallel", 4) as other:
                other(b"d", "Desktop switcher opened.")
                other(b"r", "Canvas opened.")
                other(b"l", "Canvas layout preview.")
                other(b"\r", "Canvas version committed.")
                other(b"a")
            assert heads() == [(1,), (2,)]
            key(b"\r", "Canvas draft base changed.", proof="06-stale-base")
            assert heads() == [(1,), (2,)]

            key(b"\x1b")
            key(b"2", "Canvas draft review opened.")
            key(b"\r", "Canvas draft applied.", proof="07-applied")
            assert heads() == [(1,), (3,)]
            key(b"f", "File manager opened.")
            key(b"\x1b")
            assert json.loads(query(
                "SELECT l.body FROM layout l JOIN revision r ON r.hash=l.hash WHERE r.canvas_id=2 AND r.number=3"
            )[0][0]) == DRAFT
            key(b"h")
            key(b"2", "Canvas revision preview.")
            key(b"\r", "Canvas version committed.", proof="08-rolled-back")
            assert heads() == [(1,), (4,)]
            assert query("SELECT hash FROM revision WHERE canvas_id=2 AND number IN (2,4) GROUP BY hash HAVING count(*)=2")

            key(b"a")
            key(b"b")
            key("试试其他组件".encode())
            key(b"\r", "Chat turn saved.", "Recent messages (4)")
            key(b"g", "Canvas draft rejected.")
            assert heads() == [(1,), (4,)]
            key(b"b")
            key("再简短一点".encode())
            key(b"\r", "Chat turn saved.", "Recent messages (4)")
            key(b"g")
            assert heads() == [(1,), (4,)]
            assert len(model.calls) == 3 and all(not call.get("tools") for call in model.calls)

            key(b"d", "Desktop switcher opened.")
            key(b"2", "Canvas opened.")
            key(b"w", "Canvas appearance opened.")
            key(b"2")
            key(b"\r", "Canvas wallpaper applied.")
            assert heads() == [(1,), (5,)]
            key(b"a")
            key(b"b")
            key("移动文件图标，保留壁纸。".encode())
            key(b"\r", "Chat turn saved.", "Recent messages (4)")
            reference = model.calls[3]["messages"][-1]["content"]
            assert '"wallpaper":"basalt"' in reference and "fjord, basalt or plain" in reference
            key(b"g", "Canvas draft target requested.")
            key(b"2", "Canvas draft review opened.")
            key(b"\r", "Canvas draft applied.")
            assert heads() == [(1,), (6,)]
            key(b"a")
            key(b"b")
            key("把这张画布换成素色壁纸。".encode())
            key(b"\r", "Chat turn saved.", "Recent messages (4)")
            key(b"g", "Canvas draft target requested.")
            key(b"2", "Canvas draft review opened.")
            assert heads() == [(1,), (6,)]
            key(b"\r", "Canvas draft applied.")
            assert heads() == [(1,), (7,)]
            bodies = [json.loads(row[0]) for row in query(
                "SELECT l.body FROM layout l JOIN revision r ON r.hash=l.hash "
                "WHERE r.canvas_id=2 AND r.number IN (6,7) ORDER BY r.number"
            )]
            assert bodies == [{**DRAFT, "wallpaper": "basalt"}, {**DRAFT, "wallpaper": "plain"}]
            assert len(model.calls) == 5 and all(not call.get("tools") for call in model.calls)

            key(b"a")
            key(b"b")
            key("加一张定时提醒卡片，其余内容照旧。".encode())
            key(b"\r", "Chat turn saved.", "Recent messages (4)")
            assert '"operation":"timer.add"' in model.calls[5]["messages"][-1]["content"]
            key(b"g", "Canvas draft target requested.")
            key(b"2", "Canvas draft review opened.")
            assert heads() == [(1,), (7,)]
            assert query("SELECT count(*) FROM timer") == [(0,)]
            key(b"\r", "Canvas draft applied.", proof="09-reminder-card")
            assert heads() == [(1,), (8,)]
            assert query("SELECT count(*) FROM timer") == [(0,)]
            current = json.loads(query(
                "SELECT l.body FROM layout l JOIN revision r ON r.hash=l.hash "
                "WHERE r.canvas_id=2 AND r.number=8"
            )[0][0])
            tile = current["items"].pop()
            assert tile["type"] == "timer" and tile["value"] == {"bind": "timer"}
            assert current == {**DRAFT, "wallpaper": "plain"}
    finally:
        if evidence := os.environ.get("AIK_CANVAS_DRAFT_PROOF"):
            for name, png in frames.items():
                (Path(evidence) / name).write_bytes(png)
        model.close()

    print("Canvas draft: natural language OCC turn, restart, review, explicit apply, concurrent conflict, rollback, invalid reply and tty passed.")


with tempfile.TemporaryDirectory(prefix="aik-canvas-draft-") as location:
    run(Path(location))
