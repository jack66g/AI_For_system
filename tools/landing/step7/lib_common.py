# lib_common.py · gov07-landing-prep shared helpers (imported by the four
# landing tools of this directory only; nothing here touches the shared tree).
# Conventions for every tool in gov07-landing-prep:
#   - paths arrive as arguments, bytes are read/written verbatim,
#   - all files written are LF, no BOM, newline-terminated,
#   - a check that fails raises Fail, which the caller turns into exit 1
#     with nothing half-written.
import io
import os


class Fail(Exception):
    pass


def read_bytes(path):
    with io.open(path, 'rb') as f:
        return f.read()


def write_bytes(path, data):
    folder = os.path.dirname(os.path.abspath(path))
    if folder and not os.path.isdir(folder):
        os.makedirs(folder)
    with io.open(path, 'wb') as f:
        f.write(data)


def text_bytes(text):
    return text.encode('utf-8')


def check_newline_hygiene(data, label):
    # Outputs are LF, no BOM, newline-terminated (delivery rule).
    if data.startswith(b'\xef\xbb\xbf'):
        raise Fail('%s: starts with a UTF-8 BOM' % label)
    if b'\r' in data:
        raise Fail('%s: contains CR bytes (must be LF only)' % label)
    if not data.endswith(b'\n'):
        raise Fail('%s: does not end with a newline' % label)


def read_tsv_rows(path, columns=None):
    # Tab-separated rows; blank lines and lines starting with '#' are skipped.
    # With columns given, the first non-comment line must be that header.
    data = read_bytes(path)
    if data.startswith(b'\xef\xbb\xbf'):
        raise Fail('%s: BOM' % path)
    text = data.decode('utf-8')
    rows = []
    saw_header = columns is None
    for line in text.split('\n'):
        if not line.strip() or line.startswith('#'):
            continue
        if not saw_header:
            if line.split('\t') != list(columns):
                raise Fail('%s: header is %r, expected %r' % (path, line.split('\t'), columns))
            saw_header = True
            continue
        cells = line.split('\t')
        if columns and len(cells) != len(columns):
            raise Fail('%s: row has %d cells, expected %d: %r' % (path, len(cells), len(columns), line[:80]))
        rows.append(cells)
    if not saw_header:
        raise Fail('%s: header row missing' % path)
    return rows


def load_pair_file(path):
    # >>> OLD ... <<< NEW sections, in order; returns [(old_lines, new_lines)].
    # The file's own trailing newline is stripped first so an empty list
    # element is only ever a real empty line inside the pair.
    pairs = []
    mode = None
    buf = []
    pending_old = None
    lines = read_bytes(path).decode('utf-8').split('\n')
    if lines and lines[-1] == '':
        lines = lines[:-1]
    for raw in lines:
        s = raw.strip()
        if s == '>>> OLD':
            if mode == 'new':
                pairs.append((pending_old, list(buf)))   # pair ended by the next >>> OLD
                mode, buf = 'old', []
                continue
            if mode is not None:
                raise Fail('%s: >>> OLD inside an unfinished pair' % path)
            mode, buf = 'old', []
            continue
        if s == '<<< NEW':
            if mode != 'old':
                raise Fail('%s: <<< NEW without >>> OLD' % path)
            pending_old, mode, buf = list(buf), 'new', []
            continue
        if mode is not None:
            buf.append(raw)
    if mode == 'old':
        raise Fail('%s: >>> OLD without <<< NEW' % path)
    if mode == 'new':
        pairs.append((pending_old, list(buf)))
    if not pairs:
        raise Fail('%s: no replacement pair' % path)
    return pairs


def rewrite_index(rewrites_dir, batch_name):
    # Reads rewrites-<NN>.tsv files from rewrites_dir and returns
    # {old_path: (new_path, delivered_md5, base_head, pair_file_path)}
    # for the given batch only.
    import glob as _glob
    idx = {}
    if not rewrites_dir or not os.path.isdir(rewrites_dir):
        return idx
    for tsv in sorted(_glob.glob(os.path.join(rewrites_dir, 'rewrites-*.tsv'))):
        for line in read_bytes(tsv).decode('utf-8').split('\n'):
            if not line.strip() or line.startswith('#') or line.startswith('old_path'):
                continue
            cells = line.split('\t')
            if len(cells) != 5:
                raise Fail('%s: row must have 5 columns: %r' % (tsv, line[:100]))
            old, new, md5c, head, pair = cells
            idx[old.strip()] = (new.strip(), md5c.strip(), head.strip(),
                                os.path.join(rewrites_dir, pair.strip()))
    return idx


def replay_checked(parent_bytes, pairs, label, enforce_c=True):
    # N2 replay with the three mechanical assertions (2026-12-14 ruling):
    #   (a) every replacement pair matches at least once, in order;
    #   (b) the line diff between parent bytes and replayed bytes consists
    #       EXACTLY of the replacement pairs -- every changed block must equal
    #       one pair's old/new lines, and there must be no other added,
    #       removed or changed lines;
    #   (c) the OLD spellings removed by the pairs have 0 hits in the replayed
    #       bytes -- automatically extracted as the quoted path literals of the
    #       replaced lines that are not also literals of the replacement lines.
    # Returns the replayed bytes.
    import difflib
    import re as _re
    data = parent_bytes
    pos = 0
    for i, (old_lines, new_lines) in enumerate(pairs):
        old_text = ('\n'.join(old_lines) + '\n').encode('utf-8')
        new_text = ('\n'.join(new_lines) + '\n').encode('utf-8')
        at = data.find(old_text, pos)
        if at < 0:
            raise Fail('%s: replacement pair %d does not match in the parent bytes '
                       '(assertion a)' % (label, i))
        data = data[:at] + new_text + data[at + len(old_text):]
        pos = at + len(new_text)
    # assertion (b): the sequence of changed lines must equal the sequence of
    # the pairs' lines (adjacent pairs may merge into one diff block; the
    # line-level concat order is the mechanical form of "every changed line is
    # caused by a pair, and there are no other changed lines")
    a = parent_bytes.decode('utf-8').split('\n')
    b = data.decode('utf-8').split('\n')
    if a and a[-1] == '':
        a = a[:-1]
    if b and b[-1] == '':
        b = b[:-1]
    changed_old = []
    changed_new = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag == 'equal':
            continue
        if tag in ('delete', 'insert'):
            raise Fail('%s: a pure %s block in parent->replay is not caused by any '
                       'replacement pair (assertion b)' % (label, tag))
        changed_old.extend(a[i1:i2])
        changed_new.extend(b[j1:j2])
    expect_old = [l for old_lines, _n in pairs for l in old_lines]
    expect_new = [l for _o, new_lines in pairs for l in new_lines]
    if changed_old != expect_old or changed_new != expect_new:
        raise Fail('%s: changed lines do not equal the replacement pairs '
                   '(assertion b): %d changed old lines vs %d pair old lines, '
                   '%d changed new lines vs %d pair new lines'
                   % (label, len(changed_old), len(expect_old),
                      len(changed_new), len(expect_new)))
    # assertion (c): quoted path literals removed by the pairs must be gone
    lit = _re.compile(r'[\"\']([\w./\\-]+)[\"\']')
    keep = set()
    for _ol, new_lines in pairs:
        for nl in new_lines:
            keep.update(m.group(1) for m in lit.finditer(nl))
    gone = set()
    for old_lines, _nl in pairs:
        for ol in old_lines:
            for m in lit.finditer(ol):
                token = m.group(1)
                if token not in keep:
                    gone.add(token)
    still = sorted(t for t in gone
                   if (('"%s"' % t).encode('utf-8') in data
                       or ("'%s'" % t).encode('utf-8') in data))
    if enforce_c and still:
        raise Fail('%s: removed old path literal(s) still present after replay '
                   '(assertion c): %r' % (label, still[:6]))
    return data


def scan_pycache(root, label):
    # R14 (2026-12-13): a __pycache__ dir or any .pyc/.pyo file inside a
    # delivered tree/, lines/ or an assembled commit set means REJECT --
    # list the hits and stop.  Batch work runs Python with -B.
    hits = []
    for folder, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d != '.git')
        for d in dirs:
            if d == '__pycache__':
                hits.append(os.path.join(folder, d).replace(os.sep, '/') + '/')
        for f in files:
            if f.endswith(('.pyc', '.pyo')):
                hits.append(os.path.join(folder, f).replace(os.sep, '/'))
    if hits:
        raise Fail('%s: python cache files present (ruling R14): %s' % (label, hits[:10]))
    return len(hits)


def parse_drop_list(path):
    # R1/R2 (2026-12-13, section five): drafts the lead merges or drops at
    # merge time are excluded from the apply chain by an explicit list file.
    # One entry per line: <batch dir name>/<draft file name>, optional spaces
    # then a reason; '#' lines and blank lines are skipped.
    # Returns {(batch_name, draft_name): reason}.
    out = {}
    for line in read_bytes(path).decode('utf-8').split('\n'):
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        entry = line.strip()
        parts = entry.split(None, 1)
        ref = parts[0]
        reason = parts[1].strip() if len(parts) > 1 else 'merged or dropped per the lead rulings'
        if '/' not in ref:
            raise Fail('%s: drop entry must be <batch>/<draft>: %r' % (path, entry))
        batch, draft = ref.split('/', 1)
        out[(batch, draft)] = reason
    return out


def unified_diff_text(old_bytes, new_bytes, label_a, label_b):
    # Unified diff over decoded lines, for the human-checked rewrite report.
    import difflib
    a = old_bytes.decode('utf-8', 'replace').split('\n')
    b = new_bytes.decode('utf-8', 'replace').split('\n')
    if a and a[-1] == '':
        a = a[:-1]
    if b and b[-1] == '':
        b = b[:-1]
    lines = difflib.unified_diff(a, b, fromfile=label_a, tofile=label_b, lineterm='')
    return '\n'.join(lines) + '\n'
