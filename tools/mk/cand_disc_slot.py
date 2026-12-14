# Acceptance lead, 2026-12-12: point the disc drive of the candidate VM at the
# disc slot (a copy of the installer disc whose content can be replaced when
# a disc is swapped) and let the VM answer its own questions, so that the
# command-line tool can take a disc out and put another in.  The
# configuration as it was is copied beside first.
# Only the candidate's own configuration is written: its directory, its file
# name and its display name are all checked (the candidate's disc file keeps
# the name of the VM it was cloned from, so that name proves nothing).
# usage: python -I -X utf8 accept/mk/cand_disc_slot.py show|set|restore
import os
import shutil
import sys

NAME = 'AIKernel-gui-candidate-01'
HOME = os.environ['USERPROFILE']
VMDIR = os.path.join(HOME, 'Documents', 'Virtual Machines', NAME)
VMX = os.path.join(VMDIR, NAME + '.vmx')
BACKUP = VMX + '.bak-20261212-0004'
SLOT = os.path.join(VMDIR, 'disc-slot', 'disc.iso')
KEY = b'sata0:1.fileName'
AUTO = b'msg.autoAnswer = "TRUE"'
CR, LF = bytes([13]), bytes([10])


def mask(text):
    return text.replace(HOME, r'C:\Users\USER')


def show(tag):
    for line in open(VMX, 'rb').read().decode('utf-8').split(LF.decode()):
        line = line.rstrip(CR.decode())
        if line.startswith('sata0:1.') or line.startswith('msg.autoAnswer'):
            print('%-7s %s' % (tag, mask(line)[:200]))


def write(text, before):
    assert text.endswith(LF)
    # the line ending the file has is kept throughout
    assert text.count(CR) == text.count(CR + LF)
    assert (b'displayName = "%s"' % NAME.encode()) in text
    open(VMX, 'wb').write(text)
    print('bytes %d -> %d' % (before, len(text)))


what = sys.argv[1] if len(sys.argv) > 1 else 'show'
assert os.path.basename(VMX) == NAME + '.vmx' and os.path.basename(VMDIR) == NAME
raw = open(VMX, 'rb').read()
assert (b'displayName = "%s"' % NAME.encode()) in raw
crlf = CR in raw
eol = CR + LF if crlf else LF

if what == 'show':
    show('now')

elif what == 'set':
    if not os.path.exists(BACKUP):
        shutil.copyfile(VMX, BACKUP)
        print('copy of the configuration as it was:', os.path.basename(BACKUP))
    out, hit = [], 0
    for line in raw.split(LF):
        bare = line[:-1] if line.endswith(CR) else line
        if bare.startswith(KEY):
            print('before  ' + mask(bare.decode('utf-8'))[:200])
            bare = KEY + b' = "' + SLOT.encode('utf-8') + b'"'
            hit += 1
        elif bare.startswith(b'msg.autoAnswer = '):
            continue
        out.append(bare + (CR if crlf else b''))
    assert hit == 1, hit
    text = LF.join(out).rstrip(CR + LF) + eol + AUTO + eol
    write(text, len(raw))
    show('after')

elif what == 'restore':
    first = [line for line in open(BACKUP, 'rb').read().split(LF) if line.startswith(KEY)]
    assert len(first) == 1
    first = first[0].rstrip(CR)
    out, hit = [], 0
    for line in raw.split(LF):
        bare = line[:-1] if line.endswith(CR) else line
        if bare.startswith(KEY):
            bare = first
            hit += 1
        elif bare.startswith(b'msg.autoAnswer = '):
            continue
        out.append(bare + (CR if crlf else b''))
    assert hit == 1, hit
    write(LF.join(out).rstrip(CR + LF) + eol, len(raw))
    show('back')

else:
    print('usage: cand_disc_slot.py show|set|restore')
    sys.exit(2)
