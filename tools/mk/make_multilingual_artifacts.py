# The evidence folder of the language step (commits 031234a + e650f3c) on the candidate VM:
# the screenshots the reviewer has looked at, copied under names that say what they show and
# checked byte for byte after the copy, plus the text records of the install and the language
# switches. A source named here is therefore one the reviewer has seen.
# usage: make_multilingual_artifacts.py <source dir> <target dir>
import hashlib
import os
import sys

SRC, DST = sys.argv[1:3]

SHOTS = [
    # Chinese on the new build: the Language row and the page, the login card, the workspace
    ('e0-settings-zh.png', 'settings-system-group-with-language-row-zh.png'),
    ('e1-language-page-zh.png', 'language-page-zh.png'),
    ('g3-login-card-zh-restored.png', 'login-card-zh-system-default.png'),
    ('g4-after-login-zh-restored.png', 'ai-workspace-zh-after-login.png'),
    # the switch, both ways
    ('e2-language-page-en.png', 'language-page-en-right-after-the-click.png'),
    ('g2-switched-back-zh.png', 'language-page-switched-back-to-zh.png'),
    # English: the desktop
    ('e4-canvas-desktop-en.png', 'canvas-desktop-en.png'),
    ('e5-dock-ime-tip-en.png', 'dock-tip-ime-en.png'),
    ('e6-dock-settings-tip-en.png', 'dock-tip-settings-en.png'),
    ('e7-dock-apps-tip-en.png', 'dock-tip-apps-en.png'),
    ('e8-dock-files-tip-en.png', 'dock-tip-canvases-en.png'),
    ('e13-canvas-menu-en.png', 'canvas-menu-en.png'),
    ('e14-appearance-en.png', 'appearance-page-en.png'),
    # English: the Files window
    ('e9-files-window-en.png', 'files-window-en.png'),
    ('e10-files-menu-en.png', 'files-context-menu-en.png'),
    ('e11-new-folder-en.png', 'new-folder-name-box-en.png'),
    ('e12-trash-en.png', 'trash-view-en.png'),
    ('e15a-copy-marked-en.png', 'copy-marked-en.png'),
    ('e15-conflict-dialog-en.png', 'copy-file-conflict-dialog-en.png'),
    ('e16-replaced-en.png', 'copy-file-replaced-en.png'),
    # English: the AI workspace and every page of Settings
    ('e3-ai-workspace-en.png', 'ai-workspace-en.png'),
    ('f0-settings-appearance-en.png', 'settings-appearance-en.png'),
    ('f1-settings-keyboard-en.png', 'settings-keyboard-en.png'),
    ('f2-settings-display-en.png', 'settings-display-en.png'),
    ('f3-settings-sound-en.png', 'settings-sound-en-still-chinese-before-a-restart.png'),
    ('f4-settings-network-en.png', 'settings-network-en.png'),
    ('f5-settings-account-en.png', 'settings-account-en.png'),
    ('f6-settings-models-en.png', 'settings-models-connections-en.png'),
    ('f7-settings-default-model-en.png', 'settings-default-model-en.png'),
    ('f8-settings-edge-assistant-en.png', 'settings-edge-assistant-en.png'),
    ('f9-settings-ai-memory-en.png', 'settings-ai-memory-en.png'),
    ('f10-settings-chat-input-en.png', 'settings-chat-input-en.png'),
    # English as the system language: the login card, and the Sound page after a restart
    ('g0-login-card-en.png', 'login-card-en-system-language.png'),
    ('g0b-after-login-en.png', 'ai-workspace-en-after-login.png'),
    ('g1-settings-sound-en-after-restart.png', 'settings-sound-en-after-a-restart.png'),
    # the text terminal (reached from the canvas menu: Back to text console)
    ('h0-text-console-zh.png', 'text-terminal-zh.png'),
    ('h1-text-lang-query-zh.png', 'text-terminal-lang-query-zh.png'),
    ('h2-text-lang-en.png', 'text-terminal-switched-to-en.png'),
    ('h3-text-lang-query-en.png', 'text-terminal-lang-query-en.png'),
    ('h4-text-lang-zh.png', 'text-terminal-switched-back-to-zh.png'),
]
RECORDS = [
    ('install-first-run-refused.log', 'install-first-run-refused.log'),
    ('install.log', 'install-second-run.log'),
    ('install-parts.log', 'install-system-scripts.log'),
    ('lang-set-system-en.txt', 'lang-set-system-en.txt'),
    ('lang-set-system-zh-restore.txt', 'lang-set-system-zh-restore.txt'),
    ('copy-replace-verify.txt', 'copy-replace-digests-en.txt'),
]

INDEX = 'sources.txt'
PLAN = [(name, os.path.join(DST, 'screenshots', target)) for name, target in SHOTS]
PLAN += [(name, os.path.join(DST, 'records', target)) for name, target in RECORDS]
allowed = set(os.path.relpath(path, DST) for _, path in PLAN)
allowed |= {INDEX, 'README.md'}          # the index this script writes, the page written by hand
for folder in (DST, os.path.join(DST, 'screenshots'), os.path.join(DST, 'records')):
    if os.path.exists(folder):
        # An existing folder may hold only what this script wrote: the files of this list, or the
        # files of the last run read back from the index (plus the index and the hand-written
        # page). Directories are not checked here: the loop below visits them. Anything else is
        # the wrong folder.
        known = set(allowed)
        index = os.path.join(DST, INDEX)
        if os.path.exists(index):
            for line in open(index, encoding='utf-8'):
                known.add(os.path.normpath(line.split('\t')[0]))
        strangers = [name for name in os.listdir(folder)
                     if os.path.isfile(os.path.join(folder, name))
                     and os.path.relpath(os.path.join(folder, name), DST) not in known]
        if strangers:
            raise SystemExit('the target holds files this script never wrote: %s' % strangers)
    else:
        os.makedirs(folder)
rows = []
for source, path in PLAN:
    data = open(os.path.join(SRC, source), 'rb').read()
    assert len(data) > 200, source
    with open(path, 'wb') as f:
        f.write(data)
    assert open(path, 'rb').read() == data, source
    rows.append('%s\t%s\t%s\n' % (os.path.relpath(path, DST), hashlib.sha256(data).hexdigest(), source))
with open(os.path.join(DST, INDEX), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines(rows)
print('%d screenshots and %d records copied and compared' % (len(SHOTS), len(RECORDS)))
