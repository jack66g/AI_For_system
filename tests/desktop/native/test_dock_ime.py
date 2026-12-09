#!/usr/bin/env python3
"""The dock's 中/英 pill shows and switches the real input method state.

The pill must say what the workspace button says, and the Ctrl+Space key, the
pill and the workspace's own switch must all turn the same state: switched
from the dock, the composer composes pinyin just as it does after the
workspace switch. Runs the in-tree Rime helper like test_ime.py.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

from frame_input import Desktop
from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW

ime = Path(sys.argv[7]).resolve()

PILL = (1020, 848, 1094, 900)		# the input method pill of the dock
PILL_POINT = (1057, 870)
DOCK = (0, 848, 1300, 900)		# the dock row without its clock
BUTTON = (495, 773, 642, 817)		# the input method button under the composer
COMPOSER = (303, 701, 1415, 768)	# the text box of an empty draft
STRIP = (303, 600, 1415, 768)		# with the strip above it, where candidates appear


def run(directory):
    home = directory / "isolated-home"
    home.mkdir()
    canvas = directory / "canvas"
    canvas.mkdir(mode=0o700)
    dictionary = directory / "desktop-dictionary"
    database = directory / "sessions.db"
    config = directory / "model.toml"
    terminal_dictionary = directory / "terminal-dictionary"
    config.write_text(
        '[models.cloud]\nprovider_type="openai_compatible"\nmodel_name="fixture-chat"\n'
        'base_url="http://127.0.0.1:9/v1"\napi_key="fixture-not-a-key"\n',
        encoding="utf-8",
    )
    env = {
        **os.environ,
        "HOME": str(home), "AIK_IME_SCHEMA": "luna_pinyin", "AIK_IME_USERDIR": str(terminal_dictionary),
        "AIK_DESKTOP_IME_USERDIR": str(dictionary), "OCC_MODEL_TOML": str(config),
        "OCC_PROVIDER_TOML": str(directory / "missing-provider.toml"),
        "OCC_DB": str(database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args), text=True, env=env).strip()

    sid = seed("create")
    seed("title", sid, "底栏中英指示联调")
    seed("user", sid, "我们在底栏切换输入法。")
    seed("answer", sid, "可以从输入框开始。")
    screen = directory / "dock-ime.png"
    desktop = Desktop((PREVIEW, screen, FONT, FACE, "--canvas", canvas, "--chat", OCC, database,
                       "--ime", ime, str(directory / "observe.sock"), sid), env,
                      directory / "observe.sock", (BRIDGE, database), screen)
    try:
        desktop.wait("Pinyin input ready.")
        mark = max(desktop.wait("Recent messages (2)"), desktop.wait("Workspace overview updated."))
        desktop.wait("Graphical frame ready.", mark)

        def canvas_view():
            desktop.keys(b"\x1b[19~", "Canvas opened.")	# F8: the canvas with its dock
            desktop.move(1232, 870)
            desktop.move(700, 400)

        def workspace():
            desktop.keys(b"a")

        def pill():
            """The pill with no pointer on it."""
            desktop.move(700, 400)
            return desktop.frame().crop(PILL)

        def button():
            return desktop.frame().crop(BUTTON)

        def compose():
            """'ni' in a fresh composer: what the desktop makes of it."""
            desktop.keys(b"i\x15ni")
            return desktop.frame()

        def same(first, second, rect, what):
            if first.crop(rect) != second.crop(rect):
                raise AssertionError(f"{what}: {first.changed(second, rect)}")

        canvas_view()
        english = desktop.frame()
        # Ctrl+Space over the canvas: the pill alone changes.
        desktop.keys(b"\0")
        chinese = desktop.frame()
        assert chinese.crop(PILL) != english.crop(PILL)
        _, box = english.changed(chinese, DOCK)
        assert box and box[0] >= PILL[0] and box[2] < PILL[2], box
        # The pill is the same switch.
        desktop.click(*PILL_POINT)
        assert pill() == english.crop(PILL)
        desktop.click(*PILL_POINT)
        assert pill() == chinese.crop(PILL)
        # The workspace button reports the state the dock just set.
        workspace()
        button_chinese = button()
        desktop.keys(b"\0")
        button_english = button()
        assert button_english != button_chinese
        desktop.keys(b"\0")
        assert button() == button_chinese
        # And the dock reports the state the workspace just set.
        canvas_view()
        assert desktop.frame().crop(PILL) == chinese.crop(PILL)
        desktop.click(*PILL_POINT)
        assert pill() == english.crop(PILL)
        workspace()
        assert button() == button_english

        # English: the letters go straight into the draft. Chinese, switched
        # in the workspace: the same letters compose.
        direct = compose()
        desktop.keys(b"\0")
        composed = compose()
        assert composed.crop(COMPOSER) != direct.crop(COMPOSER)
        _, box = direct.changed(composed, STRIP)
        assert box and box[1] < COMPOSER[1], box		# candidates appeared above the box
        desktop.keys(b"\x1b")				# the input method takes this one
        # Switched from the dock: English again, then Chinese again.
        canvas_view()
        desktop.click(*PILL_POINT)
        workspace()
        same(compose(), direct, STRIP, "the dock did not switch the composer to English")
        canvas_view()
        desktop.click(*PILL_POINT)
        workspace()
        same(compose(), composed, STRIP, "the dock did not switch the composer to Chinese")
        desktop.keys(b"\x1b")				# the input method takes this one
        desktop.keys(b"\x1b")				# the composer takes this one
        desktop.quit()
    finally:
        desktop.close()
    print("Desktop dock input method: the pill shows the live 中/英 state, the pill, Ctrl+Space and the "
          "workspace button switch the same state, and the composer follows the dock passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-desktop-dock-ime-") as name:
        run(Path(name))
