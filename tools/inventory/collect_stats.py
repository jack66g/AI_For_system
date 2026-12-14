# -*- coding: utf-8 -*-
"""只读盘点统计脚本（accept-inventory 工单）。

用法: python -I -X utf8 collect_stats.py <workspace_root> <outdir>

- 遍历不跟随符号链接与目录联接（reparse point），拒访项跳过并记数。
- 对 secrets-0012/ 只 stat 元数据（文件数、字节、子目录名），绝不读文件内容。
- 输出: stats.json（逐项统计）、subs.json（accept 各子目录一层子项概览）。
"""
import io
import json
import os
import stat as stat_mod
import sys
import datetime

REPARSE = 0x400  # FILE_ATTRIBUTE_REPARSE_POINT


def is_reparse(entry):
    try:
        st = entry.stat(follow_symlinks=False)
    except OSError:
        return True
    return bool(getattr(st, "st_file_attributes", 0) & REPARSE) or entry.is_symlink()


def dir_stats(path, max_depth_names=None):
    """递归统计目录：文件数、总字节、最大文件、最新 mtime、拒访数、跳过链接数。
    max_depth_names: 若非 None，收集一层子项（name, kind, size）。"""
    nfiles = 0
    nbytes = 0
    max_size = -1
    max_path = ""
    mtime_max = 0.0
    denied = 0
    links = 0
    stack = [path]
    while stack:
        cur = stack.pop()
        try:
            entries = list(os.scandir(cur))
        except (PermissionError, OSError):
            denied += 1
            continue
        for e in entries:
            try:
                if is_reparse(e):
                    links += 1
                    continue
                if e.is_dir(follow_symlinks=False):
                    if max_depth_names is not None and cur == path:
                        try:
                            sz = e.stat(follow_symlinks=False).st_size
                        except OSError:
                            sz = -1
                        max_depth_names.append([e.name, "dir", sz])
                    stack.append(e.path)
                elif e.is_file(follow_symlinks=False):
                    st = e.stat(follow_symlinks=False)
                    nfiles += 1
                    nbytes += st.st_size
                    if st.st_size > max_size:
                        max_size = st.st_size
                        max_path = os.path.relpath(e.path, path)
                    if st.st_mtime > mtime_max:
                        mtime_max = st.st_mtime
                else:
                    links += 1
            except (PermissionError, OSError):
                denied += 1
    return {
        "files": nfiles,
        "bytes": nbytes,
        "max_file": max_path,
        "max_file_bytes": max_size if max_size >= 0 else 0,
        "mtime_max": mtime_max,
        "denied": denied,
        "links": links,
    }


def fmt_time(ts):
    if ts <= 0:
        return ""
    return datetime.datetime.fromtimestamp(ts).strftime("%Y-%m-%d %H:%M:%S")


def main():
    root = os.path.abspath(sys.argv[1])
    outdir = os.path.abspath(sys.argv[2])
    gui = os.path.join(root, "work", "gui-refresh")
    accept = os.path.join(gui, "accept")
    gov = os.path.join(root, "work", "governance")
    plans_gui = os.path.join(root, "docs", "plans", "gui")

    items = []  # 每行一个 dict

    def add(region, rel, path, kind=None):
        rec = {"region": region, "path": rel}
        try:
            st = os.lstat(path)
            rec["self_mtime"] = st.st_mtime
            rec["self_bytes"] = st.st_size
        except (PermissionError, OSError):
            rec["self_mtime"] = 0
            rec["self_bytes"] = -1
            rec["note"] = "lstat failed"
        if kind is None:
            kind = "dir" if os.path.isdir(path) and not is_reparse_type(path) else "file"
        rec["kind"] = kind
        if rec["kind"] == "dir":
            subs = [] if rel == "secrets-0012" else None
            # secrets-0012 也只允许一层子目录名；用受控收集
            if rel == "secrets-0012":
                rec["sensitive"] = True
                # 只记子目录名、文件数、总字节（stat 元数据）
                one = []
                s = dir_stats(path, max_depth_names=None)  # stat-only 遍历
                try:
                    for e in os.scandir(path):
                        if e.is_dir(follow_symlinks=False):
                            one.append(e.name)
                except (PermissionError, OSError):
                    pass
                rec["subdir_names"] = sorted(one)
                rec.update({k: s[k] for k in ("files", "bytes", "max_file", "max_file_bytes", "mtime_max", "denied", "links")})
                # 敏感区不记录具体最大文件名，避免泄露文件名细节
                rec["max_file"] = "<sensitive-skipped>"
                rec["max_file_bytes"] = 0
            else:
                if region == "accept":
                    lvl1 = []
                    s = dir_stats(path, max_depth_names=lvl1)
                    s["level1"] = lvl1
                else:
                    s = dir_stats(path)
                rec.update(s)
        else:
            rec["files"] = 1
            rec["bytes"] = rec["self_bytes"]
            rec["max_file"] = ""
            rec["max_file_bytes"] = rec["self_bytes"]
            rec["mtime_max"] = rec["self_mtime"]
            rec["denied"] = 0
            rec["links"] = 0
        items.append(rec)

    def is_reparse_type(path):
        try:
            st = os.lstat(path)
        except OSError:
            return True
        return bool(getattr(st, "st_file_attributes", 0) & REPARSE) or os.path.islink(path)

    # 1) accept/ 每个顶层项
    for name in sorted(os.listdir(accept)):
        p = os.path.join(accept, name)
        add("accept", name, p)

    # 2) gui-refresh 顶层（除 accept）只列顶层项与大小
    for name in sorted(os.listdir(gui)):
        if name == "accept":
            continue
        p = os.path.join(gui, name)
        add("gui-top", name, p)

    # 3) work/governance/ 顶层项
    for name in sorted(os.listdir(gov)):
        p = os.path.join(gov, name)
        add("governance", name, p)

    # 4) docs/plans/gui/*.bak-*
    for name in sorted(os.listdir(plans_gui)):
        if ".bak-" in name:
            p = os.path.join(plans_gui, name)
            add("docs-bak", name, p)

    out = {
        "generated": fmt_time(datetime.datetime.now().timestamp()),
        "root": root,
        "items": items,
    }
    with io.open(os.path.join(outdir, "stats.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print("items:", len(items))
    denied_total = sum(i.get("denied", 0) for i in items)
    links_total = sum(i.get("links", 0) for i in items)
    print("denied entries skipped:", denied_total, " links/junctions skipped:", links_total)
    sens = [i for i in items if i.get("sensitive")]
    for s in sens:
        print("sensitive:", s["path"], "subdirs:", len(s.get("subdir_names", [])),
              "files:", s["files"], "bytes:", s["bytes"])


if __name__ == "__main__":
    main()
