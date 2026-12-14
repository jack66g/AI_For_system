# -*- coding: utf-8 -*-
"""归档包 vs 解包目录 核对脚本（只读）。

用法: python -I -X utf8 verify_rebuild.py <accept_dir> <outdir>

核对项（工单要求：先核对一致，才能把解包副本归「可由归档包重建」）:
  1. l1-clean2/unique-306/  vs unique-306.pack.tar.gz vs unique-306.SHA256SUMS（内容级）
  2. l1-clean2/status/      vs unique-306.status.tar.gz（内容级互比）
  3..8. i18n-kit, i18n-kit2, sec1m, p0, acc4e, acc4w 各自 vs 同名 .tar（内容级互比）
只打印计数结论，不打印任何文件内容。
"""
import hashlib
import io
import json
import os
import sys
import tarfile


def sha256_file(path):
    h = hashlib.sha256()
    with io.open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def norm(name):
    return name.replace("\\", "/").lstrip("./")


def dir_map(root):
    """相对路径 -> sha256（跳过链接与拒访）。"""
    out = {}
    denied = 0
    stack = [root]
    while stack:
        cur = stack.pop()
        try:
            entries = list(os.scandir(cur))
        except OSError:
            denied += 1
            continue
        for e in entries:
            try:
                if e.is_symlink():
                    denied += 1
                    continue
                if e.is_dir(follow_symlinks=False):
                    stack.append(e.path)
                elif e.is_file(follow_symlinks=False):
                    out[norm(os.path.relpath(e.path, root))] = sha256_file(e.path)
            except OSError:
                denied += 1
    return out, denied


def tar_map(path):
    """tar 成员（仅普通文件）-> sha256。"""
    out = {}
    errors = 0
    with tarfile.open(path, "r:*") as tf:
        for m in tf:
            if not m.isreg():
                continue
            try:
                f = tf.extractfile(m)
                h = hashlib.sha256()
                for chunk in iter(lambda: f.read(1 << 20), b""):
                    h.update(chunk)
                out[norm(m.name)] = h.hexdigest()
            except (OSError, KeyError, EOFError):
                errors += 1
    return out, errors


def compare(dmap, tmap):
    dset, tset = set(dmap), set(tmap)
    common = dset & tset
    same = sum(1 for k in common if dmap[k] == tmap[k])
    diff = len(common) - same
    only_dir = len(dset - tset)
    only_tar = len(tset - dset)
    return {"files_dir": len(dset), "files_tar": len(tset), "same": same,
            "diff": diff, "only_in_dir": only_dir, "only_in_tar": only_tar}


def parse_sums(path):
    out = {}
    with io.open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if len(line) >= 66 and line[64] == " ":
                out[norm(line[65:].strip().lstrip("*"))] = line[:64].lower()
    return out


def main():
    accept = os.path.abspath(sys.argv[1])
    outdir = os.path.abspath(sys.argv[2])
    results = {}

    # 1) unique-306 经 SHA256SUMS 双向核对
    d, dd = dir_map(os.path.join(accept, "l1-clean2", "unique-306"))
    t, te = tar_map(os.path.join(accept, "l1-clean2", "unique-306.pack.tar.gz"))
    sums = parse_sums(os.path.join(accept, "l1-clean2", "unique-306.SHA256SUMS"))
    r = compare(d, t)
    r["dir_vs_sums"] = compare(d, sums)
    r["tar_vs_sums"] = compare(t, sums)
    r["sums_lines"] = len(sums)
    r["denied"] = dd
    r["tar_errors"] = te
    results["l1-clean2/unique-306 vs unique-306.pack.tar.gz (via SHA256SUMS)"] = r

    # 2) status vs status tar
    d, dd = dir_map(os.path.join(accept, "l1-clean2", "status"))
    t, te = tar_map(os.path.join(accept, "l1-clean2", "unique-306.status.tar.gz"))
    r = compare(d, t)
    r["denied"] = dd
    r["tar_errors"] = te
    results["l1-clean2/status vs unique-306.status.tar.gz"] = r

    # 3..8) 成对 tar
    pairs = ["i18n-kit", "i18n-kit2", "sec1m", "p0", "acc4e", "acc4w"]
    for name in pairs:
        dpath = os.path.join(accept, name)
        tpath = os.path.join(accept, name + ".tar")
        if not (os.path.isdir(dpath) and os.path.isfile(tpath)):
            results[name + " vs " + name + ".tar"] = {"status": "missing pair"}
            continue
        d, dd = dir_map(dpath)
        t, te = tar_map(tpath)
        r = compare(d, t)
        r["denied"] = dd
        r["tar_errors"] = te
        results[name + " vs " + name + ".tar"] = r

    with io.open(os.path.join(outdir, "verify_results.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(results, f, ensure_ascii=False, indent=1)

    for k, v in results.items():
        print(k, "->", json.dumps(v))


if __name__ == "__main__":
    main()
