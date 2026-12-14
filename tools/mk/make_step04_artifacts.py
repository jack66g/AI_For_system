# The evidence folder of one step: the screenshots the reviewer has looked
# at, copied under names that say what they show, and checked byte for byte
# after the copy. A source named here is therefore one the reviewer has
# seen; a shot that was not looked at, or did not show its item, is left out.
# usage: make_step04_artifacts.py <source dir> <target screenshots dir> [<source dir of the W4 shots>]
import hashlib
import os
import sys

SRC, DST = sys.argv[1:3]

SHOTS = [
    # the desktop and the window
    ('01-canvas-desktop.png', 'desktop-clean.png'),
    ('11-files-opened-from-dock.png', 'files-window-opened-from-dock.png'),
    ('02-files-window.png', 'files-window-home.png'),
    # Chinese in the name boxes
    ('20-new-folder-box.png', 'new-folder-name-box.png'),
    ('21-new-folder-composing.png', 'new-folder-pinyin-composing.png'),
    ('22-new-folder-created.png', 'new-folder-created.png'),
    ('30-rename-box.png', 'rename-box.png'),
    ('32-renamed.png', 'renamed.png'),
    ('b11-ctrl-click-rename-box.png', 'rename-box-pinyin-composing.png'),
    # copy, cut, paste
    ('40-copy-marked.png', 'copy-marked.png'),
    ('42-pasted-copy.png', 'pasted-copy.png'),
    ('43-cut-marked.png', 'cut-marked-row-dimmed.png'),
    ('44-pasted-cut.png', 'pasted-cut.png'),
    ('45-source-gone.png', 'cut-source-gone.png'),
    ('50-first-copy-ok.png', 'folder-copied-into-empty-folder.png'),
    # a copied file meets its name
    ('70-file-conflict-dialog.png', 'copy-file-conflict-dialog.png'),
    ('71-file-cancel.png', 'copy-file-cancel-unchanged.png'),
    ('73-file-autorename.png', 'copy-file-autorename.png'),
    # a copied folder meets its name (no merge on this path: the gap of W5)
    ('60-conflict-dialog.png', 'copy-folder-conflict-dialog-no-merge.png'),
    ('61-cancel-unchanged.png', 'copy-folder-cancel-unchanged.png'),
    ('63-merge-done.png', 'copy-folder-autorename.png'),
    ('64-replace-done.png', 'copy-folder-replace-done.png'),
    # a cut folder meets its name
    ('66-cut-conflict-dialog.png', 'cut-folder-merge-replace-cancel-dialog.png'),
    ('67-cut-cancel-unchanged.png', 'cut-folder-cancel-unchanged.png'),
    ('68-cut-merge-question.png', 'cut-folder-merge-done.png'),
    ('69-cut-merge-done.png', 'cut-folder-merge-done-inside.png'),
    ('70-cut-replace-done.png', 'cut-folder-replace-done.png'),
    # the defect: a file pasted onto itself
    ('72-file-replace.png', 'defect-paste-onto-itself-replace-offered.png'),
    # the trash
    ('80-deleted.png', 'deleted-to-trash.png'),
    ('81-trash-listed.png', 'trash-listed.png'),
    ('82-trash-menu.png', 'trash-context-menu.png'),
    ('83-restored.png', 'restored.png'),
    ('84-restored-in-home.png', 'restored-in-home.png'),
    ('85a-confirm.png', 'delete-forever-confirm.png'),
    ('85-delete-forever.png', 'delete-forever-done.png'),
    ('86-empty-trash-dialog.png', 'empty-trash-dialog.png'),
    ('87-trash-empty.png', 'trash-emptied.png'),
    # search, devices, settings
    ('90-search-chinese.png', 'search-chinese.png'),
    ('91-devices.png', 'devices-empty.png'),
    ('95-appearance.png', 'settings-appearance.png'),
    ('a1-dock-ime-tip-en.png', 'dock-ime-tip-english.png'),
    ('a2-dock-ime-tip-zh.png', 'dock-ime-tip-chinese.png'),
    # clicks with Ctrl and Shift
    ('b1-ctrl-click-multi.png', 'click-ctrl-multi-select.png'),
    ('b2-ctrl-click-deselect.png', 'click-ctrl-deselect.png'),
    ('b3-shift-click-range.png', 'click-shift-range.png'),
    ('b4-ctrl-shift-click-range.png', 'click-ctrl-shift-toggles-row.png'),
    ('b4b-ctrl-shift-click-far-row.png', 'click-ctrl-shift-far-row-toggles-row.png'),
    ('b5-plain-click.png', 'click-plain-single-select.png'),
    ('b6-double-click-open.png', 'double-click-open-folder.png'),
    ('b7b-ctrl-held-dclick.png', 'double-click-ctrl-held-no-open.png'),
    ('b8-ctrl-drag.png', 'drag-ctrl-rubber-band.png'),
    ('b9-ctrl-wheel.png', 'wheel-ctrl-scrolls.png'),
    ('b10-ctrl-right-click-menu.png', 'right-click-menu.png'),
    # wallpaper: the rest of the item, after the screenshot run stopped on its usage cap
    # (the appearance page and the local picker by the screenshot run, the rest by the reviewer)
    ('zz-appearance-panel.png', 'appearance-page-builtin-picker.png'),
    ('96-wallpaper-picker.png', 'wallpaper-local-picture-picker.png'),
    ('96b-wallpaper-choose-caiyan.png', 'wallpaper-preview-second-builtin.png'),
    ('96c-wallpaper-applied-caiyan.png', 'wallpaper-second-builtin-applied-on-canvas.png'),
    ('96e-picker-current-caiyan.png', 'wallpaper-picker-shows-the-current-one.png'),
    ('96f-preview-xiawan.png', 'wallpaper-preview-the-default-again.png'),
    ('97-local-wallpaper-applied.png', 'wallpaper-local-applied-appearance-page.png'),
    ('97b-local-wallpaper-canvas.png', 'wallpaper-local-on-canvas.png'),
    ('98-restore-builtin.png', 'wallpaper-restored-to-builtin.png'),
    ('99-canvas-builtin-restored.png', 'wallpaper-default-back-on-canvas.png'),
    # a file copied from another folder meets its name (the shot the first run missed)
    ('74a-copy-marked-in-src.png', 'copy-marked-in-the-source-folder.png'),
    ('74-file-copy-conflict-dialog.png', 'copy-file-from-another-folder-conflict-dialog.png'),
    ('75-file-copy-replaced.png', 'copy-file-from-another-folder-replaced.png'),
]

# a replace puts the old entry into the Trash (W4, commit d106123), shot by the reviewer on
# 2026-12-11 with the package of that commit; these come from a second source directory
SHOTS_W4 = [
    ('w4-04-conflict-dialog.png', 'replace-file-conflict-dialog-says-trash.png'),
    ('w4-05-after-replace.png', 'replace-file-done-status.png'),
    ('w4-06-trash-shows-old.png', 'replace-file-old-one-in-trash.png'),
    ('w4-08-restore-name-taken.png', 'restore-name-taken-dialog.png'),
    ('w4-09-after-restore-replace.png', 'restore-replace-done.png'),
    ('w4-12-dst-final.png', 'restore-autorename-both-in-place.png'),
]

INDEX = 'sources.txt'
groups = [(SRC, SHOTS)] + ([(sys.argv[3], SHOTS_W4)] if len(sys.argv) > 3 else [])
targets = [target for _, target in SHOTS] + [target for _, target in SHOTS_W4]
assert len(set(targets)) == len(targets), 'a target name is used twice'
if os.path.exists(DST):
    # An existing folder may hold only what this script wrote (the names of this list, or the
    # names of the last run, read back from the index); anything else means the wrong folder.
    allowed = set(targets)
    allowed.add(INDEX)   # the index of the last run is this script's own file
    if os.path.exists(os.path.join(DST, INDEX)):
        for line in open(os.path.join(DST, INDEX), encoding='utf-8'):
            allowed.add(line.split('\t')[0])
    present = sorted(os.listdir(DST))
    strangers = [name for name in present if name not in allowed]
    if strangers:
        raise SystemExit('the target directory holds files this script never wrote: %s' % strangers)
else:
    os.makedirs(DST)
    present = []
rows = []
for source_dir, shots in groups:
    for source, target in shots:
        data = open(os.path.join(source_dir, source), 'rb').read()
        assert len(data) > 10000, source
        with open(os.path.join(DST, target), 'wb') as f:
            f.write(data)
        back = open(os.path.join(DST, target), 'rb').read()
        assert back == data, source
        rows.append('%s\t%s\t%s\n' % (target, hashlib.sha256(data).hexdigest(), source))
for name in present:
    if name not in targets:
        os.remove(os.path.join(DST, name))   # a shot that left the list
with open(os.path.join(DST, INDEX), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines(rows)
print('%d screenshots copied and compared' % len(targets))
