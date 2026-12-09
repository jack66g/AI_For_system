#!/usr/bin/env python3
"""Drive the pointer path of the frame.png preview with terminal mouse reports.

Covers what the shell wires for the pointer: the I-beam over the text fields of
the AI workspace and of Settings, edit keys and mouse selection in the composer
and in the Settings fields, a canvas keeping its arrow keys while the composer
is still in its editing state, the wheel over the edge panel and the dock, and
the Files pin of the task bar kept across a restart. Nothing is ever sent.
"""
from contextlib import closing
from pathlib import Path
import os
import sqlite3
import subprocess
import tempfile

from frame_input import Desktop, LEFT, MOTION, NO_BUTTON
from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW

# workspace.c: the selection highlight of the shared input control.
SELECTION = (0x1B, 0x6E, 0x5D)
# Frame coordinates, from workspace.c and canvas_ui.c.
COMPOSER = (303, 701, 1415, 768)	# the text box of a draft of up to two rows
WORD = (319, 705, 376, 740)		# its first row around a six-letter word, clear of a caret at either end
TITLE = (460, 120, 1248, 160)		# the title of the Settings page on show
TEST_FIELD = (460, 348, 1248, 394)	# 输入交互测试区 of the Keyboard page
TEST_WORD = (475, 350, 1240, 392)	# the same field, clear of a caret at either end
SEARCH = (176, 128, 412, 166)		# the search box of the Settings sidebar
PANEL = (1069, 240, 1381, 660)		# the body of the edge panel, clear of its buttons
OVERVIEW = (200, 100, 1240, 840)	# the canvas overview
TASKS = (160, 848, 988, 900)		# the task area of the dock
FILES_TASK = (574, 870)			# the Files task, centred while it is the only one
PIN_MENU = (574, 819)			# the single button of the right-click menu above it
SETTINGS_ENTRY = (1232, 870)		# the Settings entry of the dock


def run(root):
    home = root / "home"
    state = root / "canvas"
    for directory in (home, state):
        directory.mkdir(mode=0o700)
    database = root / "sessions.db"
    screen = root / "pointer.png"
    # Nothing is ever sent: the model address only has to be a valid file.
    config = root / "model.toml"
    config.write_text(
        '[models.cloud]\nprovider_type="openai_compatible"\nmodel_name="fixture-chat"\n'
        'base_url="http://127.0.0.1:9/v1"\napi_key="fixture-not-a-key"\n',
        encoding="utf-8",
    )
    env = {
        **os.environ,
        "HOME": str(home), "OCC_MODEL_TOML": str(config),
        "OCC_PROVIDER_TOML": str(root / "missing-provider.toml"),
        "OCC_DB": str(database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args), env=env, text=True).strip()

    sid = seed("create")
    seed("title", sid, "指针与选区联调")
    # Four messages: the edge panel lists three at a time, so its wheel has work.
    for role, text in (("user", "第一条消息。"), ("answer", "第二条消息。"),
                       ("user", "第三条消息。"), ("answer", "第四条消息。")):
        seed(role, sid, text)

    def dock_row():
        with closing(sqlite3.connect(state / "workspaces.db")) as connection:
            return connection.execute("SELECT one,files_pinned FROM dock_settings").fetchall()

    def launch(name):
        return Desktop((PREVIEW, screen, FONT, FACE, "--canvas", state, "--chat", OCC, database,
                        str(root / name), sid), env, root / name, (BRIDGE, database), screen)

    def ready(desktop):
        desktop.wait("Chat source ready.")
        mark = max(desktop.wait("Recent messages (4)"), desktop.wait("Workspace overview updated."))
        desktop.wait("Graphical frame ready.", mark)

    def settle(desktop):
        """Hover a dock entry and leave it again: a complete frame, no hover left."""
        desktop.move(*SETTINGS_ENTRY)
        desktop.move(700, 400)

    def same(first, second, rect, what):
        if first.crop(rect) != second.crop(rect):
            raise AssertionError(f"{what}: {first.changed(second, rect)}")

    desktop = launch("first.sock")
    try:
        ready(desktop)

        # The I-beam comes from the hit targets of the view on screen.
        assert desktop.move(700, 720) == "text"	# the composer
        assert desktop.move(700, 790) == "arrow"	# its action bar
        assert desktop.move(150, 400) == "arrow"	# the navigation
        # A report is no key even when the terminal hands it over in two
        # pieces some time apart.
        assert desktop.split(NO_BUTTON, 720, 720, after=2) == "text"
        assert desktop.split(NO_BUTTON, 150, 400, after=5) == "arrow"
        desktop.keys(b"s")				# Settings
        assert desktop.move(300, 146) == "text"	# its search box
        assert desktop.move(300, 260) == "arrow"	# the category list
        assert desktop.move(800, 600) == "arrow"	# the page
        assert desktop.move(80, 500) == "arrow"	# beside the window
        desktop.keys(b"5")				# Keyboard page
        assert desktop.move(800, 370) == "text"	# the input test field
        assert desktop.move(1100, 254) == "arrow"	# the input method button
        desktop.keys(b"\x1b")

        # Settings has the edit keys: arrows turn its pages while no field has them.
        desktop.keys(b"s")
        model_page = desktop.frame()
        desktop.keys(b"\x1b[B")
        assert desktop.frame().crop(TITLE) != model_page.crop(TITLE)
        desktop.keys(b"\x1b[A")
        same(desktop.frame(), model_page, TITLE, "Up did not return to the first page")
        desktop.keys(b"\x1b[Z")
        assert desktop.frame().crop(TITLE) != model_page.crop(TITLE)
        desktop.keys(b"\t")
        same(desktop.frame(), model_page, TITLE, "Tab did not return to the first page")

        # In a field, Shift+arrows select; a drag with the left button selects too.
        desktop.keys(b"5")
        desktop.click(800, 370)			# the test field takes the keys
        desktop.keys(b"hello")
        assert desktop.frame().count(TEST_FIELD, SELECTION) == 0
        desktop.keys(b"\x1b[1;2D")
        letter = desktop.frame()
        assert letter.count(TEST_FIELD, SELECTION) > 0
        desktop.keys(b"\x1b[D")
        assert desktop.frame().count(TEST_FIELD, SELECTION) == 0
        desktop.keys(b"\x1b[F\x1b[1;2H")
        whole = desktop.frame()
        assert whole.count(TEST_FIELD, SELECTION) > letter.count(TEST_FIELD, SELECTION)
        desktop.drag(700, 370, 470, 370)
        dragged = desktop.frame()
        assert dragged.count(TEST_FIELD, SELECTION) == whole.count(TEST_FIELD, SELECTION)
        same(dragged, whole, TEST_WORD, "the drag did not select the word")
        desktop.keys(b"Z")
        replaced = desktop.frame()
        assert replaced.count(TEST_FIELD, SELECTION) == 0
        desktop.keys(b"\x15Z")
        same(desktop.frame(), replaced, TEST_FIELD, "typing did not replace the dragged selection")

        # The search box takes the keys as well, and keeps them from the pages.
        desktop.keys(b"\t")			# leave the test field
        desktop.keys(b"/abc")
        assert desktop.frame().count(SEARCH, SELECTION) == 0
        desktop.keys(b"\x1b[1;2D")
        assert desktop.frame().count(SEARCH, SELECTION) > 0
        keyboard_page = desktop.frame()
        desktop.keys(b"\x1b[B")
        same(desktop.frame(), keyboard_page, TITLE, "Down left the search box and turned the page")
        desktop.keys(b"\x1b")			# leaves the search box
        desktop.keys(b"\x1b[B")
        assert desktop.frame().crop(TITLE) != keyboard_page.crop(TITLE)
        desktop.keys(b"\x1b")			# closes Settings

        # The composer of the AI workspace.
        desktop.keys(b"iY")
        typed = desktop.frame()
        desktop.keys(b"\x15abcdef")
        assert desktop.frame().count(COMPOSER, SELECTION) == 0
        desktop.keys(b"\x1b[1;2D")
        last = desktop.frame()
        assert last.count(COMPOSER, SELECTION) > 0
        desktop.keys(b"\x01")			# Ctrl+A
        every = desktop.frame()
        assert every.count(COMPOSER, SELECTION) > last.count(COMPOSER, SELECTION)
        desktop.keys(b"Y")
        after_keys = desktop.frame()
        assert after_keys.count(COMPOSER, SELECTION) == 0
        same(after_keys, typed, COMPOSER, "typing did not replace the selection made with the keys")

        desktop.keys(b"\x15abcdef")
        desktop.keys(b"\x1b")			# leave editing: the draft stays
        desktop.drag(900, 720, 316, 720)	# from past the end of the word back to its start
        selected = desktop.frame()
        assert selected.count(COMPOSER, SELECTION) > 0
        same(selected, every, WORD, "the drag did not select the word")
        desktop.keys(b"Y")			# no i first: the drag gave the field the keys
        after_drag = desktop.frame()
        assert after_drag.count(COMPOSER, SELECTION) == 0
        same(after_drag, typed, COMPOSER, "typing did not replace the selection made with the mouse")

        # The same drag in one write. The preview reads its terminal 128 bytes
        # at a time, so some of these reports arrive cut in two: still no typing.
        desktop.keys(b"\x15abcdef")
        desktop.keys(b"\x1b")			# leave editing again
        idle = desktop.frame()
        desktop.keys(b"i")			# back in, the draft as it was
        focused = desktop.frame()
        assert focused.crop(COMPOSER) != idle.crop(COMPOSER)
        desktop.keys(b"\x1b")
        same(desktop.frame(), idle, COMPOSER, "the composer stayed in editing")
        desktop.together(b"".join([Desktop.report(LEFT, 900, 720)] +
                                  [Desktop.report(LEFT | MOTION, 900 - 584 * step // 40, 720)
                                   for step in range(1, 41)] +
                                  [Desktop.report(LEFT, 316, 720, press=False)]), answers=42)
        same(desktop.frame(), selected, COMPOSER, "a drag read in pieces did not select as one read step by step")
        desktop.keys(b"Y")			# the field has the keys after this drag too
        same(desktop.frame(), after_drag, COMPOSER, "typing did not replace what the drag in pieces selected")

        # A key the preview reads in one piece with a pointer report is painted
        # as well: the report's path has no frame of its own to show it.
        desktop.keys(b"\x1b")			# leave editing
        assert desktop.frame().crop(COMPOSER) != after_drag.crop(COMPOSER)
        desktop.together(b"i" + Desktop.report(NO_BUTTON, 700, 400))
        same(desktop.frame(), after_drag, COMPOSER, "a key read together with a pointer report was not painted")
        desktop.keys(b"\x1b")

        # A canvas keeps its arrow keys while the composer is still editing.
        desktop.keys(b"ihello")
        draft = desktop.frame()
        desktop.keys(b"\x1b[23~", "AI workspace tucked away.")	# F11, the edge key
        assert desktop.move(700, 720) == "arrow"
        desktop.keys(b"d", "Desktop switcher opened.")
        desktop.keys(b"n", "Canvas opened.")	# the new canvas opens at once
        desktop.keys(b"d", "Desktop switcher opened.")
        desktop.keys(b"\x1b[C\x1b[D")
        overview = desktop.frame()
        desktop.keys(b"\x1b[C")
        assert desktop.frame().crop(OVERVIEW) != overview.crop(OVERVIEW)
        desktop.keys(b"\x1b[D")
        same(desktop.frame(), overview, OVERVIEW, "Left did not bring the focus back")
        desktop.keys(b"\x1b", "Desktop switcher closed.")
        desktop.keys(b"a")
        same(desktop.frame(), draft, COMPOSER, "the canvas keys reached the draft")

        # The wheel over the edge panel pages its recent messages, as before.
        desktop.keys(b"\x1b[19~", "Canvas opened.")	# F8
        desktop.keys(b"\x1b[15~", "AI edge panel opened.")	# F5
        desktop.move(1225, 520)
        newest = desktop.frame()
        desktop.wheel(1225, 520)
        earlier = desktop.frame()
        assert earlier.crop(PANEL) != newest.crop(PANEL)
        desktop.wheel(1225, 520, up=False)
        same(desktop.frame(), newest, PANEL, "the wheel down did not page the panel back")
        desktop.wheel(1225, 520)
        same(desktop.frame(), earlier, PANEL, "the wheel up did not page the panel again")

        # What is left of the wheel goes to the dock. Its task area never
        # overflows with five tasks at most, so nothing pages and nothing moves.
        desktop.move(*FILES_TASK)
        dock = desktop.frame()
        start = len(desktop.output)
        desktop.wheel(*FILES_TASK)
        desktop.wheel(*FILES_TASK, up=False)
        assert b"Taskbar scrolled." not in desktop.output[start:]
        same(desktop.frame(), dock, TASKS, "the wheel moved the task area")

        # Unpinning Files is kept in the canvas state.
        assert dock_row() == []
        desktop.move(700, 400)
        pinned = desktop.frame()
        desktop.context(*FILES_TASK)
        assert "File manager unpinned from the taskbar." in desktop.click(*PIN_MENU)
        assert dock_row() == [(1, 0)]
        desktop.move(700, 400)
        unpinned = desktop.frame()
        assert unpinned.crop(TASKS) != pinned.crop(TASKS)
        desktop.quit()

        desktop = launch("again.sock")
        ready(desktop)
        desktop.keys(b"\x1b[19~", "Canvas opened.")
        settle(desktop)
        same(desktop.frame(), unpinned, TASKS, "the restart pinned Files again")
        assert dock_row() == [(1, 0)]
        desktop.context(*FILES_TASK)	# the empty task area offers the pin again
        assert "File manager pinned to the taskbar." in desktop.click(*PIN_MENU)
        assert dock_row() == [(1, 1)]
        desktop.move(700, 400)
        same(desktop.frame(), pinned, TASKS, "pinning did not bring the Files task back")
        desktop.quit()
    finally:
        desktop.close()
    print("Desktop pointer: I-beam over text fields, edit keys and mouse selection in Settings and "
          "the composer, canvas arrows, the edge panel and dock wheel, and the Files pin kept "
          "across a restart passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-desktop-pointer-") as name:
        run(Path(name))
