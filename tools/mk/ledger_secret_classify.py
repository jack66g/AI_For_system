# Acceptance lead: are there login passwords in the published ledgers?  Every
# code-like token on the lines a review flagged (lines that mention root, admin,
# tty2, login, PAM or password) is put in a class; a token in the class "other"
# is shown only by its shape, never by its value.
# usage: python -I -X utf8 accept/mk/ledger_secret_classify.py <repository>
import glob
import io
import os
import re
import sys

root = sys.argv[1]
WORDS = re.compile(r'root|admin|tty[0-9]|登录|PAM|口令|密码|passwd|password|凭据| credential', re.I)
TOKEN = re.compile(r'(?<![\u4e00-\u9fff`])([A-Za-z0-9!@#$%^&*_.+=/\-]{5,})(?![\u4e00-\u9fff`])')
KEY = re.compile(r'^(Ctrl|Alt|Shift|Super|Meta)([+-](Ctrl|Alt|Shift|Super|Meta))*[+-](F[0-9]+|[A-Z][a-z]*)$', re.I)
FIELD = re.compile(r'^(uid|gid|euid|egid|BOOT_RC|mode|seat|src_pid|user)=[A-Za-z0-9*]+$', re.I)
NAME = re.compile(r'^(aik-gate|admin|root|aiuser|aikernel|VMware|qemu|systemd|sshd|pam_[a-z_]+|passwd|setup|fbterm|bash|sha256|md5sum|localhost)$', re.I)
PATH = re.compile(r'(/|\.(png|log|txt|md|sh|py|c|h|json|tsv|iso|tar|gz|img|qcow2|conf|service|rules)$)', re.I)
CMD = re.compile(r'^(--?[a-z][a-z0-9-]*|[a-z][a-z0-9]*(-[a-z0-9]+)+)$', re.I)
HASH = re.compile(r'^[0-9a-f]{7,}$', re.I)


def shape(t):
    return '%d位%s%s%s' % (len(t), '字母' if re.search(r'[A-Za-z]', t) else '', '数字' if re.search(r'[0-9]', t) else '', '符号' if re.search(r'[^A-Za-z0-9]', t) else '')


classes = {}
other = []
for path in sorted(glob.glob(os.path.join(root, 'docs', 'ledger', 'daily', '2026', '*.md'))):
    rel = os.path.relpath(path, root).replace(os.sep, '/').split('/')[-1]
    for no, line in enumerate(io.open(path, encoding='utf-8').read().split('\n'), 1):
        if not WORDS.search(line):
            continue
        for m in TOKEN.finditer(line):
            t = m.group(1)
            near = line[max(0, m.start() - 30):m.end() + 30]
            if not WORDS.search(near):
                continue
            if KEY.match(t):
                c = 'key name'
            elif FIELD.match(t):
                c = 'output field'
            elif NAME.match(t):
                c = 'system name'
            elif PATH.search(t):
                c = 'path or file'
            elif HASH.match(t):
                c = 'hash or id'
            elif CMD.match(t) and not re.search(r'[A-Z]', t):
                c = 'command or option'
            elif re.fullmatch(r'[A-Za-z]+', t):
                c = 'plain word'
            else:
                c = 'OTHER'
                other.append((rel, no, shape(t), line[max(0, m.start() - 24):m.start()] + '⟨' + shape(t) + '⟩' + line[m.end():m.end() + 24]))
            classes[c] = classes.get(c, 0) + 1
for c in sorted(classes):
    print('%-20s %d' % (c, classes[c]))
print('--- the class OTHER, by position and shape:')
for rel, no, sh, ctx in other:
    print('  %s:%d  %s' % (rel, no, sh))
    print('      %s' % ctx.replace('\n', ' '))
print('OTHER tokens: %d' % len(other))
