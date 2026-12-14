# NOTES — 内容比对表生产（cleanup-20261214/master）

## 接手须知

- 状态：见 `../out/stats.txt` 与 `../out/HASHES.READY`。READY 存在即表示
  三份输出全部落盘且三项自检全部通过（hash_all.py 自检任一失败则不建
  READY 且退出码 1）。
- 交付物（均为新文件，未动任何已有文件）：
  - `tools/inrepo.py` 公共算法库 + 单文件 CLI（判定方用法：
    `python -I -B -X utf8 inrepo.py <路径清单文件>`，每行一个相对救援根
    路径，`-` 读 stdin；输出与 hashes.tsv 同列格式的 TSV 到 stdout）
  - `tools/hash_all.py` 全量生产脚本（读 `../out/files.tsv`，
    多进程 6 路算哈希 → git batch-check 核对 → 写 hashes/dups/stats →
    自检 → 最后建 READY）
  - `out/hashes.tsv`、`out/dups.tsv`、`out/stats.txt`、`out/HASHES.READY`
  - `tools/hash_all_run.log` 运行日志（stdout/stderr，正常应为空）
- 列语义（hashes.tsv / inrepo.py 输出一致）：`path bytes sha256 blob
  in_repo note`。**blob 列是「实际存在于对象库的那份指纹」**：in_repo=1
  且 note=lf 时即归一指纹（可直接 `git --git-dir=<AIKernel/.git>
  cat-file -p <blob>` 取到内容，与文件按 CRLF->LF 归一后一致）；
  in_repo=0 时为文件原样 blob 指纹（不在库）。note='' 表示正常哈希；
  跳过原因：skipped-log / skipped-bin / skipped-secrets /
  skipped-protected / large；读失败两次记 E。dups.tsv 只收 note=='' 且
  非零字节的行。
- 已验证（读数，最终一轮 2026-12-14T14:51Z）：
  - 清单 187183 行（表头 1 + f=186819 + l=363），f 去重 0；hashed_ok=
    186794，E=0，跳过 25（log 1 / bin 7 / secrets 15 / protected 1 /
    large 1），零字节 201，清单 bytes 与实际不符 6 处（均不在重复组，
    对 wasted 无影响）。
  - in_repo=1 共 158781（85.00%，分母=hashed_ok；lf 归一命中 92）。
  - 重复组 6104、浪费 12926091361 字节；dups.tsv 逐行复验（count、
    行内排序、零字节组=0、wasted 复算一致）。
  - 自检三项全 pass（seed=20261214）：cat-file20（lf=5）、dups10
    （10 组 300 文件复算）、inrepo0-missing10。
  - 输出格式：hashes.tsv 6 列 186819 行按 path 升序、dups.tsv 4 列
    6104 行，全部 LF/无 BOM/结尾换行；HASHES.READY（0 字节）时间戳
    严格晚于 stats.txt（22:51:13.301 > .300）。
  - 修过的 bug（先红后绿）：a) 归一 blob 指纹头部长度误用原始字节数，
    应为归一后字节数（size−CRLF 对数），10 例临时单测抓到并修复；
    b) 首轮 stats/dups 口径漏掉 note=lf 的 92 个成功行（分母与 dup 组
    均应计入），修复后重跑。
  - CLI 冒烟 7 类路径：五条跳过规则、普通文件 in_repo=0/1（
    AIKernel/README.md 命中）全部符合预期。
  - 对象库只读验证：`printf 'HEAD\n' | git --git-dir=<…>/AIKernel/.git
    cat-file --batch-check` 可解析 HEAD/tree（空 blob missing 属正常，
    历史未引用空 blob）。
- 坑与注意：
  - 清单 kind=l（符号链接，363 条）不进 hashes.tsv（无内容哈希），stats
    有计数。
  - >512MiB 共 2 个：pipe-agent.log 记 skipped-log（规则优先于 large），
    archive 下的 iso 记 large。
  - stats.txt 里 size_mismatch 行数 = 清单 bytes 与实际读取字节数不一致
    的文件数（脚本以实际内容算指纹，bytes 列保持清单值）。
  - 全部脚本用 `python -I -B -X utf8` 运行；Python 3.10.6 / git 2.48.1。
- 重跑方式：`cd tools && python -I -B -X utf8 hash_all.py
  > hash_all_run.log 2>&1`（会覆盖三份输出与 READY；READY 只在自检全过
  时重建）。
- 未做：不读任何文件内容做「人工查看」（只算哈希）；除 cat-file 外未在
  AIKernel/.git 运行任何 git 命令；未删除任何非自建文件。
