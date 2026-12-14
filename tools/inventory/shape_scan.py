# -*- coding: utf-8 -*-
"""形状扫描（只读）：accept/ 下文本类文件，跳过 secrets-0012/。

用法: python -I -X utf8 shape_scan.py <accept_dir> <outdir>

只输出计数与文件名（按目录归类），绝不输出命中内容。
形状: IPv4（排除 127.0.0.1 / 0.0.0.0 / 10.x 文档版本号）、
      用户名@主机、私钥块标记、sk- 开头长串。
"""
import io
import json
import os
import re
import sys

TEXT_EXT = {".md", ".txt", ".log", ".tsv", ".json", ".sh", ".py", ".c", ".h",
            ".md5", ".sum", ".sums", ".diff", ".patch", ".cfg", ".ini",
            ".yaml", ".yml", ".csv", ".list", ".files", ".sha256"}
WNAME_EXTLESS = {"makefile", "notes", "readme", "verify", "rm-list",
                 "inprogress-files", "inprogress-md5", "sha256sums"}
MAXB = 20 * 1024 * 1024

RE_IPV4 = re.compile(r"(?<![\w.])(\d{1,3}(?:\.\d{1,3}){3})(?![\w.])")
RE_USERHOST = re.compile(
    r"(?<![\w.-])[A-Za-z0-9_][A-Za-z0-9._-]{0,63}"
    r"@(?:\d{1,3}(?:\.\d{1,3}){3}|[A-Za-z0-9][A-Za-z0-9.-]*\.[A-Za-z]{2,})(?![\w.-])")
RE_PRIVKEY = re.compile(r"-----BEGIN(?: [A-Z0-9]+)* PRIVATE KEY(?: BLOCK)?-----")
RE_SK = re.compile(r"(?<![A-Za-z0-9_/-])sk-[A-Za-z0-9_-]{16,}")


def ipv4_excluded(ip):
    parts = ip.split(".")
    if ip == "127.0.0.1" or ip == "0.0.0.0":
        return True
    if parts[0] == "10":  # 文档版本号 10.x（工单口径）
        return True
    return False


def looks_text(path):
    try:
        with io.open(path, "rb") as f:
            head = f.read(4096)
    except OSError:
        return False
    return b"\x00" not in head


def main():
    accept = os.path.abspath(sys.argv[1])
    outdir = os.path.abspath(sys.argv[2])
    shapes = {
        "ipv4": {"files": 0, "hits": 0, "dirs": {}},
        "userhost": {"files": 0, "hits": 0, "dirs": {}},
        "privkey": {"files": 0, "hits": 0, "dirs": {}},
        "skstring": {"files": 0, "hits": 0, "dirs": {}},
    }
    scanned = 0
    skipped_bin = 0
    skipped_big = 0
    skipped_sensitive = 0
    skipped_links = 0
    denied = 0

    stack = [accept]
    while stack:
        cur = stack.pop()
        try:
            entries = list(os.scandir(cur))
        except OSError:
            denied += 1
            continue
        for e in entries:
            rel = os.path.relpath(e.path, accept).replace("\\", "/")
            try:
                st = e.stat(follow_symlinks=False)
                if e.is_symlink() or (getattr(st, "st_file_attributes", 0) & 0x400):
                    skipped_links += 1
                    continue
                if e.is_dir(follow_symlinks=False):
                    if e.name == "secrets-0012":
                        skipped_sensitive += 1
                        continue
                    stack.append(e.path)
                    continue
                if not e.is_file(follow_symlinks=False):
                    skipped_links += 1
                    continue
                if rel.split("/", 1)[0] == "secrets-0012":
                    skipped_sensitive += 1
                    continue
                if st.st_size > MAXB:
                    skipped_big += 1
                    continue
                ext = os.path.splitext(e.name)[1].lower()
                extless = ext == ""
                if extless:
                    if e.name.lower() not in WNAME_EXTLESS:
                        if not looks_text(e.path):
                            skipped_bin += 1
                            continue
                elif ext not in TEXT_EXT:
                    if not looks_text(e.path):
                        skipped_bin += 1
                        continue
                data = io.open(e.path, "r", encoding="utf-8", errors="replace").read()
                scanned += 1
                dkey = rel.rsplit("/", 1)[0] if "/" in rel else "."
                for key, rx, excl in (("ipv4", RE_IPV4, ipv4_excluded),
                                      ("userhost", RE_USERHOST, None),
                                      ("privkey", RE_PRIVKEY, None),
                                      ("skstring", RE_SK, None)):
                    hits = [m.group(0) for m in rx.finditer(data)]
                    if excl:
                        hits = [h for h in hits if not excl(h)]
                    if hits:
                        s = shapes[key]
                        s["files"] += 1
                        s["hits"] += len(hits)
                        s["dirs"].setdefault(dkey, [])
                        if e.name not in s["dirs"][dkey]:
                            s["dirs"][dkey].append(e.name)
            except OSError:
                denied += 1

    out = {"scanned_files": scanned, "skipped_binary": skipped_bin,
           "skipped_over_20mb": skipped_big, "skipped_sensitive": skipped_sensitive,
           "skipped_links": skipped_links, "denied": denied, "shapes": shapes}
    with io.open(os.path.join(outdir, "shape_scan.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print("scanned:", scanned, "binary skipped:", skipped_bin, "big skipped:", skipped_big,
          "sensitive skipped:", skipped_sensitive, "links:", skipped_links, "denied:", denied)
    for k, v in shapes.items():
        print(k, "files:", v["files"], "hits:", v["hits"], "dirs:", len(v["dirs"]))


if __name__ == "__main__":
    main()
