# -*- coding: utf-8 -*-
# 2026-12-14, the lead: evidence pass on the build machine for the file-by-file
# cleanup. Read-only. Reads manifest.tsv (made by l1_home_manifest.py in the
# same directory) and adds four kinds of evidence. Nothing but names, counts
# and hashes is written.
#   refs.tsv      which in-use code mentions each top-level path
#                 (strict = home anchored, loose = any "/name" with boundaries)
#   inrepo.tsv    manifest id, content present in the source repository
#                 history (1/0), present in the service repository (1/0)
#   msgcheck.tsv  commit-message drafts: subject or body found in history
#   tarcheck.tsv  archives: members, members already in repository history,
#                 members whose content exists elsewhere on the machine, unique
#   python3 -B l1_refs.py <out dir> [--limit N]
import hashlib
import io
import os
import re
import subprocess
import sys
import tarfile
import time

H = os.path.expanduser("~")
OUT = sys.argv[1]
LIMIT = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[2] == "--limit" else None
MAN = os.path.join(OUT, "manifest.tsv")
REPO = os.path.join(H, "aikernel-repo-alpha11")
FREEZE = os.path.join(H, "aik-gui/freeze-build/freeze")
SMEREPO = os.path.join(H, "sme-repo")
NEVER = ("lt-vm/", "k10-evidence/", "aikernel-longterm/", "aikernel-longterm/")
INUSE = ("linux-k2/", "linux-6.18.66/", "linux-6.18.66-vanilla/", "aikernel-repo-alpha11/",
         "aik-gui/freeze-build/freeze/", "snap/")
TEXT = (".sh", ".py", ".mk", ".am", ".ac", ".c", ".h", ".tsv", ".json", ".toml", ".cfg", ".in",
        ".service", ".conf", ".txt", ".yml", ".yaml")
t0 = time.time()


def rd(p):
    with io.open(p, "rb") as f:
        return f.read()


def wout(name, header, rows):
    with io.open(os.path.join(OUT, name), "w", encoding="utf-8", newline="\n") as f:
        f.write(header + "\n")
        for r in rows:
            f.write("\t".join(str(x) for x in r) + "\n")


# ---- manifest
files = []
with io.open(MAN, encoding="utf-8", newline="") as f:
    for line in f.read().split("\n")[1:]:
        parts = line.rstrip("\r").split("\t")
        if len(parts) != 8 or parts[2] != "f":
            continue
        files.append((int(parts[0]), parts[1], int(parts[3]), parts[5]))
top = sorted(set(p[1].split("/")[0] for p in files))
names = top + ["aik-gui/" + n for n in sorted(os.listdir(os.path.join(H, "aik-gui")))]
print("manifest files", len(files), "names", len(names), flush=True)

# ---- 1. references from in-use code
srcs = []


def walk_src(root, cat):
    rp = os.path.join(H, root)
    if not os.path.isdir(rp):
        return
    for d, _, fs in os.walk(rp):
        for f in fs:
            if f.endswith(TEXT) or f.startswith("Makefile"):
                p = os.path.join(d, f)
                try:
                    if os.path.getsize(p) <= (2 << 20):
                        srcs.append((cat, p))
                except OSError:
                    pass


for root, cat in (("accept", "accept"), ("k2", "k2"), ("aik-gui/baseline", "baseline"),
                  ("aik-gui/stage", "stage"), ("aik-gui/tmp", "tmp"), ("sme", "sme")):
    walk_src(root, cat)
fb = os.path.join(H, "aik-gui/freeze-build")
for f in sorted(os.listdir(fb)):
    p = os.path.join(fb, f)
    if os.path.isfile(p) and f.endswith((".sh", ".py")):
        srcs.append(("freeze-script", p))
try:
    ls = subprocess.run(["git", "-C", FREEZE, "ls-files"], stdout=subprocess.PIPE,
                        universal_newlines=True, check=True).stdout.split("\n")
    for rel in ls:
        if not rel or rel.startswith("docs/") or rel.endswith(".md"):
            continue
        if rel.endswith(TEXT) or os.path.basename(rel).startswith("Makefile"):
            p = os.path.join(FREEZE, rel)
            if os.path.isfile(p) and os.path.getsize(p) <= (2 << 20):
                srcs.append(("tree:" + rel.split("/")[0], p))
except Exception as e:  # noqa
    print("ls-files failed", type(e).__name__, flush=True)
if LIMIT:
    srcs = srcs[:LIMIT * 8]
print("reference sources", len(srcs), flush=True)
pat = {}
for n in names:
    e = re.escape(n)
    pat[n] = (re.compile(r"(?:~|\$HOME|\$\{HOME\}|" + re.escape(H) + r")/" + e + r"(?![A-Za-z0-9_-])"),
              re.compile(r"(?<![A-Za-z0-9_.-])/" + e + r"(?![A-Za-z0-9_-])"))
refs = []
for cat, p in srcs:
    try:
        s = rd(p).decode("utf-8", "replace")
    except OSError:
        continue
    for n in names:
        a, b = pat[n]
        c1 = len(a.findall(s))
        c2 = len(b.findall(s))
        if c1 or c2:
            refs.append((n, cat, os.path.relpath(p, H), c1, c2))
refs.sort()
wout("refs.tsv", "name\tcategory\tsource\tstrict\tloose", refs)
print("refs rows", len(refs), flush=True)


def git_out(gitdir, args, inp=None):
    r = subprocess.run(["git", "--git-dir", gitdir] + args, input=inp,
                       stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    return r.stdout.decode("utf-8", "replace")


REPO_GIT = os.path.join(REPO, ".git")

# ---- 2. commit-message drafts
subjects = [l for l in git_out(REPO_GIT, ["log", "--all", "--format=%s"]).split("\n") if l.strip()]
bnorm = " ".join(git_out(REPO_GIT, ["log", "--all", "--format=%B"]).split())
msgrows = []
for i, path, size, sha in files:
    base = os.path.basename(path)
    if "/" in path or size > 65536:
        continue
    if not (re.search(r"msg", base) or "commit-msg" in base):
        continue
    try:
        t = rd(os.path.join(H, path)).decode("utf-8", "replace")
    except OSError:
        continue
    lines = [l.strip() for l in t.split("\n") if l.strip()]
    if not lines:
        msgrows.append((i, path, 0, 0, 0))
        continue
    key = lines[0][:40]
    nt = " ".join(t.split())
    sf = 1 if len(key) >= 12 and any(s.startswith(key) for s in subjects) else 0
    bf = 1 if len(nt) >= 40 and nt in bnorm else 0
    msgrows.append((i, path, sf, bf, len(lines)))
    if LIMIT and len(msgrows) >= LIMIT:
        break
wout("msgcheck.tsv", "id\tpath\tsubject_in_history\tbody_in_history\tlines", msgrows)
print("commits seen", len(subjects), "msg drafts", len(msgrows), flush=True)

# ---- 3. content present in repository history
ids = {}
for i, path, size, sha in files:
    if sha in ("-", "E") or path.startswith(NEVER) or path.startswith(INUSE):
        continue
    try:
        data = rd(os.path.join(H, path))
    except OSError:
        continue
    h = hashlib.sha1()
    h.update(("blob %d\0" % len(data)).encode())
    h.update(data)
    ids[i] = h.hexdigest()
    if LIMIT and len(ids) >= LIMIT * 10:
        break


def batch(gitdir, idlist):
    if not idlist or not os.path.isdir(gitdir):
        return set()
    r = subprocess.run(["git", "--git-dir", gitdir, "cat-file", "--batch-check"],
                       input=("\n".join(idlist) + "\n").encode(), stdout=subprocess.PIPE)
    found = set()
    for line in r.stdout.decode("utf-8", "replace").split("\n"):
        parts = line.split()
        if len(parts) >= 2 and parts[1] != "missing":
            found.add(parts[0])
    return found


sme_git = None
for c in (os.path.join(SMEREPO, ".git"), SMEREPO):
    if os.path.exists(os.path.join(c, "objects")) and os.path.exists(os.path.join(c, "HEAD")):
        sme_git = c
        break
uniq_ids = sorted(set(ids.values()))
repo_found = batch(REPO_GIT, uniq_ids)
sme_found = batch(sme_git, uniq_ids) if sme_git else set()
inrepo = [(i, 1 if b in repo_found else 0, 1 if b in sme_found else 0) for i, b in sorted(ids.items())]
wout("inrepo.tsv", "id\tin_source_repo\tin_service_repo", inrepo)
print("blob-checked", len(inrepo), "in source repo", sum(r[1] for r in inrepo),
      "in service repo", sum(r[2] for r in inrepo), flush=True)

# ---- 4. archives: are their members kept elsewhere
manifest_sha = {}
for i, path, size, sha in files:
    if sha not in ("-", "E"):
        manifest_sha.setdefault(sha, i)
tars = [(i, path, size) for i, path, size, sha in files
        if re.search(r"\.(tar|tar\.gz|tgz|tar\.xz|tar\.bz2)$", path) and size >= 1024
        and not path.startswith(NEVER) and not path.startswith(INUSE)]
member_ids = {}
trows = []
for i, path, size in tars:
    n = elsew = 0
    per = []
    try:
        with tarfile.open(os.path.join(H, path), "r:*") as tf:
            for m in tf:
                if not m.isfile():
                    continue
                n += 1
                f = tf.extractfile(m)
                if f is None:
                    continue
                h256 = hashlib.sha256()
                h1 = hashlib.sha1()
                h1.update(("blob %d\0" % m.size).encode())
                while True:
                    c = f.read(1 << 20)
                    if not c:
                        break
                    h256.update(c)
                    h1.update(c)
                b = h1.hexdigest()
                if h256.hexdigest() in manifest_sha:
                    elsew += 1
                else:
                    member_ids.setdefault(b, []).append((i, m.name))
                    per.append(b)
    except Exception as e:  # noqa
        trows.append((i, path, size, -1, 0, 0, 0, "unreadable:" + type(e).__name__))
        continue
    trows.append((i, path, size, n, elsew, 0, 0, per))
    print("archive", len(trows), "of", len(tars), path, n, "members", flush=True)
    if LIMIT and len(trows) >= LIMIT:
        break
m_found = batch(REPO_GIT, sorted(member_ids))
final = []
for i, path, size, n, elsew, _a, _b, per in trows:
    if n < 0:
        final.append((i, path, size, n, 0, 0, 0, per))
        continue
    rep = sum(1 for b in per if b in m_found)
    uniq = len(per) - rep
    names = []
    seen = set()
    for b in per:
        if b not in m_found and b not in seen:
            seen.add(b)
            for x in member_ids[b]:
                if x[0] == i:
                    nm = x[1][2:] if x[1].startswith("./") else x[1]
                    names.append(nm)
    final.append((i, path, size, n, elsew, rep, uniq, ";".join(names[:12])))
wout("tarcheck.tsv", "id\tpath\tbytes\tmembers\tsame_content_elsewhere\tin_source_repo\tunique\tsample_unique", final)
with io.open(os.path.join(OUT, "summary-refs.txt"), "w", encoding="utf-8", newline="\n") as f:
    f.write("reference sources %d\n" % len(srcs))
    f.write("refs rows %d\n" % len(refs))
    f.write("commits seen %d\n" % len(subjects))
    f.write("msg drafts %d\n" % len(msgrows))
    f.write("blob-checked %d, in source repo %d, in service repo %d\n"
            % (len(inrepo), sum(r[1] for r in inrepo), sum(r[2] for r in inrepo)))
    f.write("archives %d\n" % len(final))
    f.write("seconds %.1f\n" % (time.time() - t0))
print("REFS_DONE", flush=True)
