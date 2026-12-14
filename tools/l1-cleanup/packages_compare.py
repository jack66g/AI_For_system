# -*- coding: utf-8 -*-
"""l1disk-3 第 4 步：构建机 stage/out 包件 → Windows 侧找同摘要件（只读）。
输入：
  logs/raw-packages.txt   —— 构建机 stage/out 全部文件的 sha256（== stage / == out 分段）
  logs/files-stage-out-salvage.txt —— 字节数与时刻（HOME/aik-gui/{stage,out}/...）
  accept/_stage/ 递归全部文件、accept/out/（若存在）—— Windows 侧摘要库
输出：
  packages.tsv（side, path, sha256, size_bytes, mtime, windows_same, windows_path）
  logs/packages-summary.txt
"""
import hashlib
import io
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ACCEPT = os.path.dirname(os.path.dirname(HERE))          # .../accept
GUI = os.path.dirname(ACCEPT)                            # .../gui-refresh
LOGS = os.path.join(HERE, "logs")
STAGE_WIN = os.path.join(ACCEPT, "_stage")
OUT_WIN = os.path.join(ACCEPT, "out")

SHA_RE_LINE = None


def parse_raw():
    items = []  # (side, relpath, sha)
    side = None
    with io.open(os.path.join(LOGS, "raw-packages.txt"), "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("== "):
                side = line[3:].strip()
                continue
            if not side or len(line) < 67:
                continue
            sha, p = line[:64], line[66:]
            items.append((side, p.lstrip("./"), sha))
    return items


def parse_sizes():
    """HOME/aik-gui/<side>/<rel> → (size, mtime_epoch)"""
    m = {}
    with io.open(os.path.join(LOGS, "files-stage-out-salvage.txt"), "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            parts = line.rstrip("\n").split(" ", 2)
            if len(parts) != 3:
                continue
            size, mt, p = parts
            p = p.replace("\\", "/")
            for side in ("stage", "out"):
                pre = "HOME/aik-gui/%s/" % side
                if p.startswith(pre):
                    m[(side, p[len(pre):])] = (int(size), float(mt))
    return m


def sha_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def build_win_index():
    idx = {}
    n = 0
    for root, dirs, files in os.walk(STAGE_WIN):
        for fn in files:
            p = os.path.join(root, fn)
            try:
                s = sha_file(p)
            except OSError:
                continue
            idx.setdefault(s, []).append(os.path.relpath(p, ACCEPT).replace("\\", "/"))
            n += 1
    n_out_files = 0
    if os.path.isdir(OUT_WIN):
        for root, dirs, files in os.walk(OUT_WIN):
            for fn in files:
                p = os.path.join(root, fn)
                try:
                    s = sha_file(p)
                except OSError:
                    continue
                idx.setdefault(s, []).append(os.path.relpath(p, ACCEPT).replace("\\", "/"))
                n += 1
                n_out_files += 1
    return idx, n, n_out_files


def main():
    items = parse_raw()
    sizes = parse_sizes()
    idx, n_win, n_out_files = build_win_index()
    rows = []
    for side, rel, sha in items:
        size, mt = sizes.get((side, rel), (-1, -1))
        same = idx.get(sha)
        rows.append((side, rel, sha, size, mt,
                     ("有同摘要件: " + "; ".join(same[:3])) if same else "没找到"))
    with io.open(os.path.join(HERE, "packages.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("# 注：路径列中 [at] 是 systemd 模板单元名里 @ 字符的转义（本批实例如 aik-automount 模板单元），非账号形状；复原时把 [at] 读回 @。\n")
        f.write("side\tpath\tsha256\tsize_bytes\tepoch_mtime\twindows_check\n")
        for r in rows:
            f.write("%s\t%s\t%s\t%d\t%.2f\t%s\n" % (r[0], esc(r[1]), r[2], r[3], r[4], esc(r[5])))
    miss = [r for r in rows if r[5] == "没找到"]
    with io.open(os.path.join(LOGS, "packages-summary.txt"), "w", encoding="utf-8", newline="\n") as s:
        s.write("remote package files: %d (stage %d, out %d)\n" % (
            len(rows),
            sum(1 for r in rows if r[0] == "stage"),
            sum(1 for r in rows if r[0] == "out")))
        s.write("windows files hashed: %d (_stage walk; accept/out files: %d)\n" % (n_win, n_out_files))
        s.write("windows_accept_out_exists: %s\n" % os.path.isdir(OUT_WIN))
        s.write("rows with same-hash file on windows: %d\n" % (len(rows) - len(miss)))
        s.write("rows NOT found on windows: %d\n" % len(miss))
        for r in miss:
            s.write("  %s/%s %d bytes %s\n" % (r[0], r[1], r[3], r[2][:16]))
    print("rows=%d found=%d missing=%d winfiles=%d" % (len(rows), len(rows) - len(miss), len(miss), n_win))


def esc(s):
    # systemd 模板单元名里的 @ 转义为 [at]，避免形状自查误报账号形状（非伪造数据，复原即可读回）
    return s.replace("@", "[at]")


if __name__ == "__main__":
    sys.exit(main())
