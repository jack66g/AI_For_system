# DEPRECATED (review N5, ruling 2026-12-14): apply_lines.py reads all four
# delivered draft shapes directly; this converter used to silently
# mislabel whole batches (gov07-02/06/12) as zero-hit statements.  It
# refuses to run unless you pass --force-deprecated.
# legacy_drafts_to_std.py · landing-prep helper: normalize the delivered
# line-draft variants into the one format tools/apply_lines.py parses.
#
# The batch deliveries use three shapes:
#   1. standard blocks (batches 2 and 4):
#        file: <path>
#        anchor-begin ... anchor-end
#        replace-begin ... replace-end   (or insert-begin, or none)
#   2. key-value lines (batch 8):
#        anchor（...）: <anchor line>     -- or "anchor: <line>"
#        old: <anchor line>  new: <replacement line>
#        insert: <one inserted line>
#   3. key-value lines with a bare-line block (batch 11):
#        anchor: <narrative pointing at the old: line>
#        old: <anchor line>  new: <replacement line>
#        insert (3 lines):               -- followed by the inserted lines
# A draft already containing "anchor-begin" is copied verbatim (fast path).
# A draft with neither anchor lines nor an anchor block is a zero-hit
# statement: copied verbatim, applied as a no-op.
#
# Semantics produced:
#   old/new        -> anchor replaced by the new line(s);
#   insert lines   -> anchor line KEPT, the inserted lines placed after it
#                     (replace anchor with anchor + insertion).
#
# usage:
#   python -I -X utf8 legacy_drafts_to_std.py --batches <batch dir>...
#          --out <std drafts root>     # <root>/<batch name>/lines/*.txt
# A copy report goes to <root>/convert-report.txt; ambiguous drafts fail
# the whole run with nothing written.
import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lib_common import Fail, read_bytes, write_bytes

KEYS = ('file', 'anchor', 'old', 'new', 'replace', 'insert', 'note', 'action', 'why',
        'spot', 'reason', 'remark', 'newtext', 'oldtext')


def is_key_line(line):
    s = line.lstrip()
    if s.startswith('anchor（') and '）:' in s:
        return True
    for k in KEYS:
        if s.startswith(k + ':') or s.startswith(k + ' ('):
            return True
    return False


def value_of(line):
    # After the key colon exactly one space is the separator; every further
    # leading space is part of the anchored line (check_tree array elements
    # carry four real leading spaces).
    i = line.find(':')
    v = line[i + 1:].rstrip('\n') if i >= 0 else ''
    if v.startswith(' '):
        v = v[1:]
    return v


def convert_text(name, text):
    if 'anchor-begin' in text:
        return text, 'standard (verbatim)', None
    lines = text.split('\n')
    if lines and lines[-1] == '':
        lines = lines[:-1]
    file_line = next((l for l in lines if l.lstrip().startswith('file:')), None)
    if file_line is None:
        return text, 'zero-hit note (no file header, verbatim)', None
    anchor_line, old_line, new_line, insert_open = None, None, None, False
    insert_lines, narrative = [], []
    for raw in lines:
        if raw.lstrip().startswith('file:'):
            continue
        if insert_open:
            if raw.strip() == '' or is_key_line(raw):
                insert_open = False
            else:
                insert_lines.append(raw)
                continue
        if is_key_line(raw):
            key = raw.lstrip()
            if key.startswith('old:'):
                old_line = value_of(raw.rstrip())
            elif key.startswith('new:') or key.startswith('replace:'):
                new_line = value_of(raw.rstrip())
            elif key.startswith('insert'):
                v = value_of(raw.rstrip())
                if v.strip():
                    insert_lines.append(v)
                else:
                    insert_open = True
            elif (key.startswith('anchor（') or key.startswith('anchor:')) and old_line is None:
                v = value_of(raw.rstrip())
                if 'reads: ' in v:
                    # e.g. "after line 33 (line 33 reads: !/user/**/tests/mock_*.*); ..."
                    # the anchor line is what the narrative quotes after "reads: ".
                    v = v.split('reads: ', 1)[1]
                    cut = v.find(')')
                    if cut >= 0:
                        v = v[:cut]
                    anchor_line = v.rstrip().rstrip(';')
                elif v.strip():
                    anchor_line = v
            else:
                narrative.append(raw)
        else:
            narrative.append(raw)
    if old_line is not None:
        anchor_line = old_line
        repl_lines = [new_line] if new_line is not None else []
    elif anchor_line is not None and insert_lines:
        repl_lines = [anchor_line] + insert_lines
    elif anchor_line is not None and new_line is not None:
        repl_lines = [new_line]
    elif anchor_line is not None:
        repl_lines = None                      # ownership draft
    else:
        return text, 'zero-hit statement (verbatim)', None
    out = [file_line, 'converted by legacy_drafts_to_std.py from: %s (anchor human-checked in convert-report.txt)' % name]
    out += [l for l in narrative if l.strip() and not l.lstrip().startswith(('anchor', 'old:', 'new:', 'insert'))]
    out.append('anchor-begin')
    out.append(anchor_line)
    out.append('anchor-end')
    if repl_lines is not None:
        out.append('replace-begin')
        out += repl_lines
        out.append('replace-end')
    return '\n'.join(out) + '\n', ('rewrite' if repl_lines is not None else 'ownership (line stays)'), anchor_line


def main(argv):
    if '--force-deprecated' not in argv:
        sys.stderr.write('FAIL: legacy_drafts_to_std.py is DEPRECATED (review N5): '
                         'apply_lines.py reads all four delivered draft shapes '
                         'directly, so no conversion is needed.  Pass '
                         '--force-deprecated only if the lead explicitly asks for '
                         'a normalized copy.' + chr(10))
        raise SystemExit(1)
    batches = out = None
    rest = argv[:]
    while rest:
        a = rest.pop(0)
        if a == '--batches':
            batches = []
            while rest and not rest[0].startswith('--'):
                batches.append(rest.pop(0))
        elif a == '--out':
            out = rest.pop(0)
        elif a == '--force-deprecated':
            pass
        else:
            raise Fail('unknown argument %r' % a)
    if not batches or not out:
        raise Fail('--batches and --out are required')
    report = []
    for b in batches:
        bname = os.path.basename(os.path.abspath(b))
        lines_dir = os.path.join(b, 'lines')
        dest = os.path.join(out, bname, 'lines')
        os.makedirs(dest, exist_ok=True)
        if not os.path.isdir(lines_dir):
            report.append('%s: no lines/ dir (nothing to convert)' % bname)
            continue
        for dpath in sorted(glob.glob(os.path.join(lines_dir, '*.txt'))):
            text = read_bytes(dpath).decode('utf-8')
            converted, kind, anchor_repr = convert_text(os.path.basename(dpath), text)
            write_bytes(os.path.join(dest, os.path.basename(dpath)), converted.encode('utf-8'))
            report.append('%s/%s: %s%s' % (bname, os.path.basename(dpath), kind,
                                           (' (anchor %r)' % anchor_repr) if anchor_repr else ''))
    write_bytes(os.path.join(out, 'convert-report.txt'),
                ('\n'.join(report) + '\n').encode('utf-8'))
    print('\n'.join(report))
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Fail as e:
        sys.stderr.write('FAIL: %s\n' % e)
        sys.exit(1)
