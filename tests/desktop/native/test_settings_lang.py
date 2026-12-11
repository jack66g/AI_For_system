#!/usr/bin/env python3
"""The Settings language row over the frame preview: open Settings, take the
语言 row of the system group, switch to English with a click on the option,
watch the page relabel at once and the choice land in the user's lang.conf,
then flip back with the row's L key. Marker assertions on the option button's
active state (the teal fill of the active option against the few teal pixels
of the inactive one's text) and on the crops of the page header; no text
recognition."""
from pathlib import Path
import os
import subprocess
import tempfile

from frame_input import Desktop
from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW

# workspace.c: the active option of the language row is a solid TEAL fill
# (button theme 1), the inactive one is FOCUS with teal text only.
TEAL = (0x14, 0x56, 0x47)
# Frame coordinates, from workspace.c (the settings window and its sidebar).
TITLE = (460, 120, 1248, 160)		# the title/subtitle of the page on show
LANG_ROW = (294, 466)			# the 语言 row of the system group, last
ZH_BUTTON = (478, 260, 678, 304)	# the 中文 option of the row
EN_BUTTON = (694, 260, 894, 304)	# the English option
SETTINGS_ENTRY = (1232, 870)		# the Settings entry of the dock


def run(root):
    home = root / "home"
    state = root / "canvas"
    for directory in (home, state):
        directory.mkdir(mode=0o700)
    database = root / "sessions.db"
    screen = root / "settings-lang.png"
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
    seed("title", sid, "语言行联调")
    for role, text in (("user", "第一条消息。"), ("answer", "第二条消息。")):
        seed(role, sid, text)

    def launch(name):
        return Desktop((PREVIEW, screen, FONT, FACE, "--canvas", state, "--chat", OCC, database,
                        str(root / name), sid), env, root / name, (BRIDGE, database), screen)

    def conf():
        # Where UI_LANG_USER_CONF puts the user's file (frame_input.py points
        # it away from the real one when it sets the language of the run).
        return Path(os.environ["UI_LANG_USER_CONF"]) if os.environ.get("UI_LANG_USER_CONF") \
            else home / ".aikernel" / "lang.conf"

    desktop = launch("first.sock")
    try:
        desktop.wait("Chat source ready.")
        desktop.wait("Graphical frame ready.")
        desktop.keys(b"s")				# Settings, the model page first
        desktop.click(*LANG_ROW)			# the language row of the sidebar
        first = desktop.frame()
        zh_active = first.count(ZH_BUTTON, TEAL) > 500	# exactly one option is
        en_active = first.count(EN_BUTTON, TEAL) > 500	# the teal-filled one
        assert zh_active != en_active

        # Pick the option that is not on: the row switches at once, the page
        # relabels, and the choice lands in the user's lang.conf.
        to_en = zh_active
        if zh_active:
            desktop.click(794, 282)			# the English option
        else:
            desktop.click(578, 282)			# the 中文 option
        flipped = desktop.frame()
        assert (flipped.count(ZH_BUTTON, TEAL) > 500) != zh_active
        assert (flipped.count(EN_BUTTON, TEAL) > 500) != en_active
        assert flipped.crop(TITLE) != first.crop(TITLE)	# the page speaks the other language
        text = conf().read_text(encoding="utf-8")
        assert ("lang = en" if to_en else "lang = zh") in text, text

        desktop.keys(b"l")				# the row's key flips back
        back = desktop.frame()
        assert (back.count(ZH_BUTTON, TEAL) > 500) == zh_active
        assert (back.count(EN_BUTTON, TEAL) > 500) == en_active
        assert back.crop(TITLE) == first.crop(TITLE)	# the page is as it was
        text = conf().read_text(encoding="utf-8")
        assert ("lang = zh" if zh_active else "lang = en") in text, text
        desktop.keys(b"\x1b")				# close Settings before quitting
        desktop.quit()
    finally:
        desktop.close()
    print("Desktop settings language row: the switch relabels the page at once, "
          "is remembered in the user's lang.conf in both directions, and the L key "
          "flips it back passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-desktop-settings-lang-") as name:
        run(Path(name))
