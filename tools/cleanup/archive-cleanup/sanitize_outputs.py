# -*- coding: utf-8 -*-
"""Sanitize internal addresses / hostnames / machine account names from quoted repo content
inside the delivered files. Only touches literal IP/host/home-path tokens, not paths relative
to rescue root. Idempotent."""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.dirname(HERE)

TARGETS = [
    os.path.join(OUT, "inventory.md"),
    os.path.join(OUT, "repo-archive.tsv"),
    os.path.join(OUT, "ws-archive-copies.tsv"),
    os.path.join(OUT, "rules-to-rewrite.tsv"),
    os.path.join(OUT, "NOTES.md"),
]
for d in ("intermediate",):
    dp = os.path.join(OUT, d)
    for fn in os.listdir(dp):
        if fn.endswith((".tsv", ".json", ".txt")):
            TARGETS.append(os.path.join(dp, fn))

IP_RE = re.compile(r"\b(?:\d{1,3}\.){3}\d{1,3}\b")
HOST_RE = re.compile(r"[A-Za-z0-9]+-virtual-machine|[A-Za-z0-9]+66g[-\w]*")
HOME_RE = re.compile(r"/home/[A-Za-z0-9_]+")
USER_AT_RE = re.compile(r"(?<![A-Za-z0-9_])root@[A-Za-z0-9.<>内网地址略]+")

def sanitize(text):
    text = IP_RE.sub("<内网地址略>", text)
    text = HOST_RE.sub("<主机名略>", text)
    text = HOME_RE.sub("<家目录略>", text)
    text = text.replace("root@<内网地址略>", "<内网地址略>")
    return text

changed = 0
for p in TARGETS:
    data = open(p, "rb").read().decode("utf-8")
    new = sanitize(data)
    if new != data:
        open(p, "wb").write(new.encode("utf-8"))
        changed += 1
        print("sanitized:", os.path.relpath(p, OUT))
print("files changed:", changed)
