# -*- coding: utf-8 -*-
"""从 shape_scan.json 生成 report.md 附录 A 的按目录文件名清单（不含任何命中内容）。"""
import io
import json
import os
import sys

outdir = os.path.abspath(sys.argv[1])
d = json.load(io.open(os.path.join(outdir, "shape_scan.json"), encoding="utf-8"))

TITLES = {
    "ipv4": "A.1 IPv4 地址形状（排除 127.0.0.1、0.0.0.0、10.x 文档版本号）",
    "userhost": "A.2 用户名@主机形状",
    "privkey": "A.3 私钥块标记",
    "skstring": "A.4 sk- 开头长串",
}
ORDER = ["ipv4", "userhost", "privkey", "skstring"]

lines = ["# 附录 A 形状扫描命中文件名清单（按目录归类，不含命中内容）", ""]
for key in ORDER:
    v = d["shapes"][key]
    lines.append("## %s — 命中文件 %d 个、总处数 %d、目录 %d 个" % (
        TITLES[key], v["files"], v["hits"], len(v["dirs"])))
    lines.append("")
    lines.append("| 目录（相对 accept/） | 命中文件名 |")
    lines.append("|---|---|")
    for dk in sorted(v["dirs"]):
        names = ",".join(sorted(v["dirs"][dk]))
        lines.append("| %s | %s |" % (dk if dk != "." else ".（accept 根）", names))
    lines.append("")

lines.append("扫描元数据：文本类文件扫描 %d 个；二进制跳过 %d 个；超 20MB 跳过 %d 个；"
             "secrets-0012/ 整体跳过（计数 1）；链接/联接跳过 %d；拒访 %d。" % (
                 d["scanned_files"], d["skipped_binary"], d["skipped_over_20mb"],
                 d["skipped_links"], d["denied"]))
lines.append("")

with io.open(os.path.join(outdir, "shape_tables.md"), "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(lines))
print("written shape_tables.md, lines:", len(lines))
