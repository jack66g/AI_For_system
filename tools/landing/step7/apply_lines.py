# apply_lines.py · landing-prep tool 1: apply line drafts to one file.
#
# Input: the bytes of one file plus that file's line drafts (one or more
# draft files).  Output: the bytes after every draft is applied, and a
# unified diff of the change.  All-or-nothing: each anchor must match the
# bytes-to-date exactly once; any miss (zero matches, two matches, or an
# anchor consumed by an earlier draft) fails the whole run and nothing is
# written.  Drafts are located by anchor text, never by line number.
#
# Draft format (text, UTF-8, LF; narrative lines are ignored):
#   file: <repo-relative path>          -- must equal the target given here
#   anchor-begin ... anchor-end         -- the anchor lines, byte-exact
#   replace-begin ... replace-end       -- optional; empty block deletes the
#   insert-begin  ... insert-end           anchor lines (a deletion draft)
# A draft with no anchor block is a "zero-hit" statement: applied as a no-op.
# A draft whose anchor block has no replacement block records ownership of a
# line that stays unchanged: also a no-op, but the anchor must still be there
# exactly once.
#
# usage:
#   python -I -X utf8 apply_lines.py --file <target file> --drafts <draft...>
#           --out <applied bytes> --diff <diff file> [--expect <expected bytes>]
# exit: 0 applied (or no-op), 1 failed (no output written).
import io
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lib_common import Fail, read_bytes, write_bytes, check_newline_hygiene, unified_diff_text

BEGIN = {'anchor': 'anchor-begin', 'replace': 'replace-begin', 'insert': 'insert-begin'}
END = {'anchor': 'anchor-end', 'replace': 'replace-end', 'insert': 'insert-end'}

# Keys of the delivered key-value draft shapes (English and Chinese variants).
KEY_MAP = {
    'file': 'file', '\u6587\u4ef6': 'file',
    'old': 'old', 'anchor-old': 'old', '\u951a\u70b9\u884c\u539f\u6587': 'old',
    'new': 'new', 'new-line': 'new', 'replace': 'new', '\u6539\u6210': 'new',
    'insert': 'insert',
}
KEY_PREFIXES = ('file', '\u6587\u4ef6', 'action', 'lands', 'hits', 'note', 'basis', 'why', 'spot',
                'reason', 'remark', 'anchor', 'anchor_line', 'anchor-text', 'anchor-old',
                'old', 'new', 'new-line', 'replace', 'insert (', 'insert', 'observed line',
                '\u951a\u70b9\u884c\u539f\u6587', '\u6539\u6210', '\u4f9d\u636e', '\u5907\u6ce8',
                '\u81ea\u6d4b\u6bb5\u9a8c\u8bc1', '\u5f00\u5de5\u5934')
ZERO_HIT_WORDS = ('zero-hit', 'no hit', '\u96f6\u547d\u4e2d')
DEFER_WORDS = ('round-end docs', '\u8f6e\u672b\u6587\u6863\u7b14')


def split_file_value(value):
    # "path (after B10 lands: alt)" -- the parenthetical names the spelling the
    # line draft targets once an earlier batch has moved the file (gov07-12).
    main = value.split(' (', 1)[0].strip().replace('\\', '/')
    import re as _re
    m = _re.search(r'after [^:：]*lands?:\s*([^\)]+)\)', value)
    alt = m.group(1).strip().replace('\\', '/') if m else None
    return main, alt


def is_key_line(raw):
    s = raw.lstrip()
    if s.startswith('---'):
        return True
    # "anchor（...）:" / "anchor(...):" with a value = a true anchor (gov07-09/12)
    if s.startswith('anchor（') or s.startswith('anchor('):
        return True
    if s.startswith('insert') and ':' in s:      # "insert:" and "insert (N lines):"
        return True
    for k in KEY_PREFIXES:
        if s.startswith(k + ':') or s.startswith(k + '：'):
            return True
    return False


def value_of(raw):
    for i, ch in enumerate(raw):
        if ch in (':', '：'):
            v = raw[i + 1:]
            if v.startswith(' '):
                v = v[1:]
            return v.rstrip('\n')
    return ''


def parse_draft(path):
    # Returns (declared_file_or_None, blocks, meta).
    # meta = {'defer': bool, 'fallback': str_or_None, 'zero_hit': bool}
    # blocks = [(anchor_lines, repl_lines_or_None)]; repl None = ownership draft.
    # Accepted shapes: standard blocks; "--- anchor (verbatim) ---" fences;
    # key-value lines with bare-line values; zero-hit statements.  Anything
    # with neither anchors nor a zero-hit statement is a hard error (review M1).
    try:
        raw_bytes = read_bytes(path)
    except OSError as e:
        raise Fail('cannot read draft: %s' % e)
    text = raw_bytes.decode('utf-8')
    lines = text.split('\n')
    if lines and lines[-1] == '':
        lines = lines[:-1]

    declared = None
    fallback = None
    defer = False
    for l in lines:
        s = l.lstrip()
        if (s.lower().startswith('lands:') or s.startswith('lands：')) and \
                any(w in l for w in DEFER_WORDS):
            defer = True
            break
    blocks = []
    mode = None            # None | 'open' | 'fence-anchor' | 'fence-draft'
    kind = None
    buf = []
    bare_key = None

    def flush_bare():
        nonlocal bare_key
        if bare_key is not None:
            if bare_key == 'old':
                blocks.append((list(buf), None))
            else:
                if not blocks:
                    raise Fail('%s: bare value lines before any anchor' % path)
                anchor, repl = blocks[-1]
                if repl is not None:
                    raise Fail('%s: two value blocks for one anchor' % path)
                if bare_key == 'insert':
                    blocks[-1] = (anchor, ['__INSERT__' + l for l in buf])
                else:
                    blocks[-1] = (anchor, list(buf))
            buf.clear()
            bare_key = None

    for raw in lines:
        stripped = raw.strip()
        if stripped == '':
            if mode is not None or bare_key is not None:
                buf.append(raw)
            continue
        if stripped == 'anchor-begin':
            flush_bare()
            mode, kind, buf = 'open', 'anchor', []
            continue
        if stripped in ('replace-begin', 'insert-begin'):
            flush_bare()
            mode, kind = 'open', stripped.split('-')[0]
            continue
        if stripped in ('anchor-end', 'replace-end', 'insert-end'):
            got = list(buf)
            buf = []
            closed_kind = kind
            mode = None
            if closed_kind == 'anchor':
                blocks.append((got, None))
            else:
                if not blocks:
                    raise Fail('%s: %s before any anchor block' % (path, BEGIN[closed_kind]))
                anchor, repl = blocks[-1]
                if repl is not None:
                    raise Fail('%s: anchor block followed by two replacement blocks' % path)
                # block-form insert-begin is a REPLACEMENT (delete the anchor row,
                # insert these rows in its place; batch 2's catalog row46 shape).
                # Only the key-value insert: channel keeps the anchor and appends.
                blocks[-1] = (anchor, got)
            continue
        if mode == 'open':
            buf.append(raw)
            continue
        if stripped.startswith('--- anchor (verbatim) ---'):
            flush_bare()
            mode, buf = 'fence-anchor', []
            continue
        if stripped.startswith('--- draft (verbatim) ---'):
            got = list(buf)
            buf = []
            blocks.append((got, None))
            mode = 'fence-draft'
            continue
        if stripped.startswith('---') and mode == 'fence-draft':
            blocks[-1] = (blocks[-1][0], list(buf))
            buf = []
            mode = None
            continue
        if mode in ('fence-anchor', 'fence-draft'):
            buf.append(raw)
            continue
        # key-value line?
        if is_key_line(raw):
            flush_bare()
            key = raw.lstrip()
            head = key.split(':', 1)[0].split('：', 1)[0].strip()
            canon = KEY_MAP.get(head)
            if canon is None and head.startswith('insert'):
                canon = 'insert'
            if canon is None and (head == 'anchor' or head.startswith('anchor（') or head.startswith('anchor(')):
                # "anchor:" with a real line value is a true anchor (gov07-05 table
                # row, gov07-09/12 chinese-paren header); "anchor-text:" only
                # restates the old: value (gov07-10); a "line N (...)" narrative or
                # a quoted "reads: X" citation is handled explicitly (gov07-11).
                if head == 'anchor-text':
                    canon = None
                else:
                    v = value_of(raw.rstrip())
                    if 'reads: ' in v:
                        vv = v.split('reads: ', 1)[1]
                        cut = vv.find(')')
                        if cut >= 0:
                            vv = vv[:cut]
                        vv = vv.rstrip().rstrip(';')
                        if blocks and not blocks[-1][1] and blocks[-1][0] == [vv]:
                            pass
                        else:
                            blocks.append(([vv], None))
                    elif v and '\t' in v:
                        if blocks and not blocks[-1][1] and blocks[-1][0] == [v]:
                            pass
                        else:
                            blocks.append(([v], None))
                    continue
            if canon == 'file':
                declared, fallback = split_file_value(value_of(raw))
            elif canon in ('old', 'new', 'insert'):
                v = value_of(raw.rstrip())
                if v.strip():
                    if canon == 'old':
                        if blocks and not blocks[-1][1] and blocks[-1][0] == [v]:
                            pass                    # duplicate anchor statement, keep one
                        else:
                            blocks.append(([v], None))
                    else:
                        if not blocks:
                            raise Fail('%s: %s value before any anchor' % (path, head))
                        anchor, repl = blocks[-1]
                        if repl is not None:
                            raise Fail('%s: two values for one anchor (%s)' % (path, head))
                        if v.strip() == '(dropped)':
                            repl_v = []                       # deletion draft
                        elif canon == 'insert':
                            repl_v = list(anchor) + [v]       # anchor kept, line after it
                        else:
                            repl_v = [v]
                        blocks[-1] = (anchor, repl_v)
                else:
                    bare_key = canon
                    buf = []
            # everything else (action/lands/note/basis/anchor notes/...) is narrative
            continue
        if bare_key is not None:
            buf.append(raw)
            continue
        # narrative line outside any block
    flush_bare()
    if mode == 'fence-draft':
        # the draft fence may run to end of file (delivered gov07-04/07/08/12 shape)
        blocks[-1] = (blocks[-1][0], list(buf))
        buf = []
        mode = None
    if mode == 'open':
        raise Fail('%s: %s without %s' % (path, BEGIN[kind], END[kind]))
    if mode in ('fence-anchor', 'fence-draft'):
        raise Fail('%s: verbatim fence not closed' % path)

    # normalize: insert-marked replacements mean anchor kept + lines after it
    out = []
    for anchor, repl in blocks:
        if repl is not None and any(l.startswith('__INSERT__') for l in repl):
            repl = [l[len('__INSERT__'):] for l in repl]
            out.append((anchor, list(anchor) + repl))
        else:
            out.append((anchor, repl))
    blocks = out

    # deletion directives in replacement lines (review N3): every delivered
    # spelling must be listed in DELETION_WORDS; a parenthetical line that is
    # NOT a known deletion directive is a hard stop (never a literal).
    DELETION_WORDS = ('line removed', 'dropped', 'deleted', 'removed')
    import re as _re2
    paren = _re2.compile(r'^\((.*)\)$')
    for _a, repl in blocks:
        if repl is None or not repl:
            continue
        directives = [paren.match(l.strip()) for l in repl]
        if any(directives):
            if not all(directives):
                raise Fail('%s: replacement mixes a parenthetical directive with '
                           'content lines -- stop (review N3)' % path)
            unknown = [l for l, d in zip(repl, directives)
                       if d and d.group(1).strip().lower() not in DELETION_WORDS]
            if unknown:
                raise Fail('%s: unrecognized deletion directive(s), hard stop '
                           '(review N3): %r' % (path, unknown))

    def is_deletion(repl):
        return all(paren.match(l.strip()) and
                   paren.match(l.strip()).group(1).strip().lower() in DELETION_WORDS
                   for l in repl)

    for i, (a2, repl) in enumerate(blocks):
        if repl and is_deletion(repl):
            blocks[i] = (a2, [])

    # basis-sha256 header (doc-round reissue, 2026-12-14 supplement): the sha
    # of the TARGET FILE bytes the draft was re-issued against; the landing
    # tools hard-stop when the parent/base bytes hash differently.
    import re as _re3
    basis_sha = None
    for l in lines:
        s = l.strip()
        if s.startswith('# basis-sha256:') or s.startswith('basis-sha256:'):
            m3 = _re3.search(r'[0-9a-f]{64}', s)
            if m3:
                basis_sha = m3.group(0)
            break

    zero_hit = (not blocks) and any(w in text.lower() for w in ZERO_HIT_WORDS)
    if not blocks and not zero_hit:
        raise Fail('%s: no anchor block, no key-value pair, and no zero-hit statement '
                   '-- unrecognized draft shape (hard stop, review M1)' % path)
    return declared, blocks, {'defer': defer, 'fallback': fallback, 'zero_hit': zero_hit,
                              'basis_sha256': basis_sha}


def locate(data, anchor):
    # Exactly one occurrence of the anchor (with its trailing newline; a file
    # whose last line has no newline accepts the anchor without it).
    if not anchor:
        raise Fail('internal: empty anchor')
    n = data.count(anchor)
    if n == 1:
        return anchor
    if n == 0 and anchor.endswith(b'\n'):
        short = anchor[:-1]
        if data.count(short) == 1:
            return short
        raise Fail('anchor matches 0 times: %r' % anchor[:120])
    raise Fail('anchor matches %d times (need exactly 1): %r' % (n, anchor[:120]))


def apply_drafts(data, drafts, target):
    # drafts: [(draft_path, blocks)]; blocks = [(anchor_lines, repl_lines_or_None)].
    applied = 0
    for dpath, blocks in drafts:
        if not blocks:
            print('  no-op draft (zero-hit statement): %s' % os.path.basename(dpath))
            continue
        for anchor_lines, repl_lines in blocks:
            anchor_bytes = text_guard('\n'.join(anchor_lines) + '\n')
            hit = locate(data, anchor_bytes)
            if repl_lines is None:
                # Ownership statement: the line stays; the anchor must be there.
                print('  %s: %d anchor line(s), ownership only (line unchanged)'
                      % (os.path.basename(dpath), len(anchor_lines)))
                applied += 1
                continue
            repl = text_guard('' if repl_lines == [] else '\n'.join(repl_lines) + '\n')
            if len(hit) == len(anchor_bytes) - 1 and repl.endswith(b'\n'):
                repl = repl[:-1]   # anchor matched the last line without its newline
            data = data.replace(hit, repl, 1)
            applied += 1
            action = 'delete' if repl == b'' else 'rewrite'
            print('  %s: %d anchor line(s), %s' % (os.path.basename(dpath), len(anchor_lines), action))
    if applied == 0 and drafts:
        all_noop = all(not blocks for _p, blocks in drafts)
        if all_noop:
            print('  every draft is a zero-hit statement; bytes unchanged')
    return data


def text_guard(text):
    # Draft text is str; encode without introducing CR (the writer's job, checked here).
    b = text.encode('utf-8')
    if b'\r' in b:
        raise Fail('draft contains a CR byte; drafts are LF')
    return b


def main(argv):
    target = drafts = out = diff_path = expect = None
    rest = argv[:]
    while rest:
        a = rest.pop(0)
        if a == '--file':
            target = rest.pop(0)
        elif a == '--drafts':
            drafts = []
            while rest and not rest[0].startswith('--'):
                drafts.append(rest.pop(0))
            if not drafts:
                raise Fail('--drafts needs at least one draft file')
        elif a == '--out':
            out = rest.pop(0)
        elif a == '--diff':
            diff_path = rest.pop(0)
        elif a == '--expect':
            expect = rest.pop(0)
        else:
            raise Fail('unknown argument %r' % a)
    for name, v in (('file', target), ('out', out)):
        if not v:
            raise Fail('--%s is required' % name)
    if not drafts:
        raise Fail('--drafts is required')

    data = read_bytes(target)
    parsed = []
    for d in drafts:
        declared, blocks, _meta = parse_draft(d)
        if declared is not None and declared != target.replace('\\', '/'):
            raise Fail('%s: draft targets %r but the tool was given %r'
                       % (d, declared, target))
        parsed.append((d, blocks))

    new_data = apply_drafts(data, parsed, target)
    if new_data != data and b'\r' not in data and b'\r' in new_data:
        raise Fail('application introduced CR bytes')
    if b'\xef\xbb\xbf' not in data and new_data.startswith(b'\xef\xbb\xbf'):
        raise Fail('application introduced a BOM')
    if data.endswith(b'\n') and not new_data.endswith(b'\n'):
        raise Fail('application removed the trailing newline')
    if not data.endswith(b'\n'):
        if b'\r' in data:
            raise Fail('%s: source file has CR bytes; not a delivery-grade text file' % target)
    if expect is not None:
        want = read_bytes(expect)
        if new_data != want:
            raise Fail('applied bytes differ from --expect (%d vs %d bytes)' % (len(new_data), len(want)))
        print('  matches --expect byte for byte')
    write_bytes(out, new_data)
    diff_text = unified_diff_text(data, new_data, target, out)
    if diff_path:
        write_bytes(diff_path, diff_text.encode('utf-8'))
    changed = 'changed (%d -> %d bytes)' % (len(data), len(new_data)) if new_data != data else 'unchanged'
    print('applied %d draft(s): %s -> %s %s' % (len(drafts), target, out, changed))
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Fail as e:
        sys.stderr.write('FAIL: %s\n' % e)
        sys.exit(1)
