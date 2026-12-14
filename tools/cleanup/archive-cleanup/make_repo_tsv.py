# -*- coding: utf-8 -*-
"""Generate repo-archive.tsv from intermediates + manual verdicts. Read-only wrt repo."""
import os, sys, json
from collections import Counter

INT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "intermediate")
outdir = os.path.dirname(INT)

def load_tsv(name):
    rows = []
    with open(os.path.join(INT, name), encoding="utf-8") as fh:
        for ln in fh:
            rows.append(ln.rstrip("\n").split("\t"))
    return rows

files = [r[0] for r in load_tsv("raw_titles.tsv")]
sizes = dict((r[0], int(r[1])) for r in load_tsv("raw_sizes.tsv"))
lastc = dict((r[0], r[1].split("|", 1)) for r in load_tsv("raw_lastcommit.tsv"))
titles = dict((r[0], r[1]) for r in load_tsv("raw_titles.tsv"))
refs = json.load(open(os.path.join(INT, "raw_refs.json"), encoding="utf-8"))

ANCHORS = {
    "docs/ledger/registers/archive-ledger-open-items-2026-12.md",
    "docs/ledger/registers/old-tail-items.md",
    "docs/ledger/registers/task-number-map-2026-12.md",
    "docs/ledger/registers/import-path-map.tsv",
    "docs/ledger/registers/archive-deferred.tsv",
    "docs/ledger/registers/workspace-catalog.tsv",
    "docs/ledger/registers/workspace-document-inventory.tsv",
    "docs/ledger/registers/workspace-document-inventory-2026-12-13.tsv",
    "tests/ai-runtime/suite/test_sched.c",
}
def anchor_refs(t):
    out = []
    for s, how in refs.get(t, {}).get("active", []):
        if s in ANCHORS or s.startswith("docs/ledger/daily/"):
            out.append((s, how))
    return out

U_REPO = "疑似唯一"
U_NO = "无"
U_CIT = "无（被引件内容已由在用文档承载）"
V = {}
def v(suffix, n, refs_desc, unique, verdict, reason):
    p = suffix if suffix.startswith("docs/") else "docs/archive/" + suffix
    V[p] = (n, refs_desc, unique, verdict, reason)

v("INDEX.md", 3, "tools/gen_archive_index.py（生成对象）；tools/test_gen_archive_index.py（自测）；docs/ledger/registers/import-path-map.tsv",
  U_NO, "留", "归档总索引（工具生成物）；归档层若整体撤销则随层删除并重生成")
v("README.md", 4, "docs/README.md:27 档案入口实链；docs/tasks/governance/task-book.md:295（GOV-04 行点名 docs/archive/README.md 第 3、10 行挂账）；tools/gen_archive_index.py:101,223；docs/ledger/registers/import-path-map.tsv:63",
  U_NO, "留", "档案入口页（§20 总则 4 唯一写者=归档索引单）；被 docs/README.md 入口行引用")
v("archive-register.md", 2, "docs/ledger/registers/import-path-map.tsv；tools/gen_archive_index.py WHAT 注记",
  U_REPO, "留", "归档定位表：根级 archive/ 批次包、attic 总述的仓内登记——新政策下台账记录的仓内载体，先留待并入 docs/ledger")
v("architecture/capability-matrix-w68-snapshot.md", 2, "docs/architecture/ai-runtime/capability-matrix.md:3 实链；docs/architecture/README.md:17 实链",
  U_NO, "留", "在用 capability-matrix 瘦身时迁出的 W68 快照，正文注记指向本件")
v("architecture/console-stability-process-notes.md", 1, "docs/architecture/console/console-stability.md:3 实链",
  U_NO, "留", "console-stability 瘦身迁出的过程材料，正文注记指向本件")
v("architecture/include-topology.md", 1, "docs/architecture/README.md:17 实链（include 拓扑侦察稿已归档）",
  U_NO, "留", "architecture 入口页直链本件")
v("architecture/install-boot-flow-v5-snapshot.md", 2, "docs/architecture/console/install-boot-flow.md:3 实链；docs/architecture/README.md:17 实链",
  U_NO, "留", "install-boot-flow 改写时整段迁出的 17.15.0 v5 快照，正文注记指向本件")
v("architecture/ops-baseline-eval-2026-12-05.md", 0, "（零引用；与在用 docs/architecture/console/ops-baseline-eval-2026-12-05.md 同名异版）",
  U_REPO, "待核", "归档说明称系 CON-04 带日期评估（2026-12-05）含两台真机实测证据；在用同名件是否已覆盖其证据未核")
v("architecture/source-tree-handbook-part7.md", 1, "docs/standards/source-tree-handbook.md:106 实链",
  U_NO, "留", "手册 §7 归位对照的一次性记录，正文注明已归档并链接本件")
v("design/glossary.tsv", 1, "docs/designs/desktop/i18n/en-review-notes.md:53（glossary.tsv→glossary-en.tsv 73 词条对照；仓内仅此一份 glossary.tsv）",
  U_CIT, "留", "被 i18n 评审注记引为对照基线；内容声称已全量并入 glossary-en.tsv，改链后可删")
v("design/open-questions.md", 1, "docs/decisions/i18n-adopted-answers.md:5 明引「权威来源：open-questions.md 的 Q2、Q4、Q7 原文……归档至 docs/archive/design/open-questions.md」",
  U_REPO, "留", "决定记录（Q2/Q4/Q7 原文），被在用决定记录指为权威来源")
v("ledger/history/development-log-date-map.tsv", 3, "docs/ledger/README.md:16 实链；docs/ledger/registers/archive-deferred.tsv:2；docs/ledger/registers/import-path-map.tsv:54",
  U_NO, "留", "原卷日期对照表，台账首页链入")
v("ledger/history/development-log-through-2026-11-29.md", 5, "docs/ledger/README.md:15 实链；docs/architecture/acceptance-plan.md:15,118 实链；11-07 至 11-29 各日账「从历史原卷按该日条目迁出」头注",
  U_REPO, "留", "历史原卷（保留段号行号），在用日账与架构文档多处链入；台账单管范围")
v("ledger/registers/documentation-migration.md", 1, "tools/gen_archive_index.py WHAT 注记（归档索引单评过；落位见 docs/archive/README.md:38 补记——归档内互引）",
  U_REPO, "留", "文档迁移核验登记册（R13-6 归档落位），记录性质，随归档层策略定去留")
v("ledger/registers/interface-integration.md", 2, "tools/gen_archive_index.py:144,202,237（注记「I-1 至 I-14 裁决表仍是 AIF-05(f) 输入（R13-6，从归档取）」）；docs/ledger/README.md:18（断链 registers/interface-integration.md 仍指其旧位）",
  U_REPO, "留", "I 轨登记册：I-1..I-14 裁决表是 AIF-05(f) 的现行输入，决定记录；删前须改 ledger/README.md 断链")
v("legacy-longterm/INDEX.md", 3, "docs/ledger/registers/archive-ledger-open-items-2026-12.md:166（「INDEX.md 第 71 行」行号锚点）；docs/ledger/registers/import-path-map.tsv:87；tools/gen_archive_index.py",
  U_REPO, "留", "冻结镜像清单（含 12-13 补记：补列 23 份未列报告）；台账行号锚点依赖")
v("legacy-longterm/README.md", 2, "docs/ledger/registers/import-path-map.tsv:89；tools/gen_archive_index.py",
  U_NO, "留", "冻结镜像说明页（11-05 冻结口径），档案入口页表格行指向")
v("misc/archive/handoff-2026-11-29.md", 3, "仅登记表行：docs/ledger/registers/archive-deferred.tsv:8、import-path-map.tsv:65、workspace-catalog.tsv:422（managed-archive）",
  U_REPO, "待核", "11-29 文档重整交接原件（逐字节保留，99KB）；零内容引用；删除须先在台账记哈希与去向")
v("misc/archive/kernel-interface-tables/05-kconfig.md", 2, "docs/ledger/registers/archive-deferred.tsv:20（延后批次登记）；tools/gen_archive_index.py 标题注记",
  U_REPO, "待核", "2026-08-13 内核接口冻结导表之一（13 份仅 2 份进仓）；在用接口真值在 kernel/ 源码；删除须台账并核对 13 份口径")
v("misc/archive/kernel-interface-tables/11-kernel-boot-parameters.md", 2, "docs/ledger/registers/archive-deferred.tsv（延后批次登记）；tools/gen_archive_index.py 标题注记",
  U_REPO, "待核", "同上：冻结导表之一")
v("misc/archive/legacy-longterm/BUGS.md", 3, "docs/ledger/registers/archive-ledger-open-items-2026-12.md 多处行号锚点；docs/ledger/registers/old-tail-items.md:35-38（B-110..B-118 按 BUGS.md 行号）；docs/ledger/daily/2026/2026-11-14.md:261",
  U_REPO, "留", "归档账本：未结事项按行号被两份在用登记册引用为依据")
v("misc/archive/legacy-longterm/INDEX.md", 0, "（零真实引用；import-path-map:87 的源路径指的是其上层件 docs/archive/legacy-longterm/INDEX.md）",
  U_NO, "建议直删", "被 docs/archive/legacy-longterm/INDEX.md 取代：前 147 行逐字相同、后者多 12-13 补记；旧结构残留副本")
v("misc/archive/maintenance-window-2026-12-05-revisions.md", 4, "docs/architecture/acceptance-plan.md:118 实链（维护窗旧版）；docs/ledger/registers/archive-deferred.tsv:9；import-path-map.tsv:66；workspace-catalog.tsv:520",
  U_NO, "留", "acceptance-plan 在用链入（破坏性验证历史排查入口）")
v("misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md", 2, "docs/ledger/daily/2026/2026-11-30.md:40（勘误注记明指归档现位）,164；docs/ledger/registers/task-number-map-2026-12.md:37",
  U_NO, "留", "计划收口归档（R16 注记：在用引用 8 处/8 份）；台账注记指其归档现位")
v("misc/archive/plans-closeout-2026-12-02/task-book-before-v1.51.md", 3, "仅登记：docs/ledger/registers/archive-deferred.tsv:115、import-path-map.tsv:172；tools/gen_archive_index.py:209（「主任务书 v1.51」=被现行取代）",
  U_REPO, "待核", "主任务书 v1.51 之前的原件（git 化前版本）；零内容引用；删除须台账记哈希")
v("plans/integrated-system/backlog-2026-12-02.md", 2, "docs/plans/integrated-system/README.md:28,39 实链；docs/ledger/daily/2026/2026-12-03.md:2 引用",
  U_NO, "留", "在用计划 README 列为「17.15.0 后续存量与文档收口计划」入口")
v("plans/integrated-system/install-boot-flow-plan-2026-12-02.md", 2, "docs/plans/integrated-system/README.md:27 实链；docs/ledger/daily/2026/2026-12-02.md:44（P0-B 决定来源明引 §1/§13）",
  U_REPO, "留", "已收口施工计划；装机决定（P0-B）的来源记录被日账明引")
v("plans/integrated-system/maintenance-2026-12-05.md", 1, "docs/plans/integrated-system/README.md:35 实链",
  U_NO, "留", "在用计划 README 列为现行维护计划（archive/README.md:13 也指其为现行）")
v("plans/integrated-system/task-book-baseline-2026-11-23.md", 4, "docs/tasks/integrated-system/task-book.md:6,18,77,91,96,183+（立册基线归档件实链 6 处以上；任务表 §2.x 引用同指）",
  U_REPO, "留", "主任务书瘦身时整体迁出的立册基线（保留原章号），正文多处实链")
v("misc/archive/refactor-chronicles/k1-full.md", 2, "docs/ledger/registers/archive-deferred.tsv:118（登记）；tools/gen_archive_index.py 标题注记", U_REPO, "待核", "波次编年史逐字合并本（7 份原件收录）；原件在禁入工作区，仓内唯一；删除须台账并另议去处")
v("misc/archive/refactor-chronicles/k2-full.md", 2, "archive-deferred.tsv:119；gen_archive_index 标题注记", U_REPO, "待核", "同上（4 份原件，783 行）")
v("misc/archive/refactor-chronicles/k3-full.md", 2, "archive-deferred.tsv:120；gen_archive_index 标题注记", U_REPO, "待核", "同上（9 份原件，1,996 行）")
v("misc/archive/refactor-chronicles/t4-full.md", 2, "archive-deferred.tsv；gen_archive_index 标题注记", U_REPO, "待核", "同上（1,166 行）")
v("misc/archive/refactor-chronicles/t6-full.md", 2, "archive-deferred.tsv；gen_archive_index 标题注记", U_REPO, "待核", "同上（7 份原件，1,402 行）")
v("misc/archive/refactor-chronicles/t7-full.md", 2, "archive-deferred.tsv；gen_archive_index 标题注记", U_REPO, "待核", "同上（11 份原件，2,137 行）")
v("misc/archive/refactor-chronicles/t9-reports-full.md", 2, "archive-deferred.tsv；gen_archive_index 标题注记", U_REPO, "待核", "同上（12 份原件，2,910 行）")
v("misc/archive/refactor-chronicles/w-waves-full.md", 2, "archive-deferred.tsv；gen_archive_index 标题注记", U_REPO, "待核", "同上（4 份原件，480 行）")
v("misc/archive/refactor-chronicles/wave3-reports-full.md", 2, "archive-deferred.tsv；gen_archive_index 标题注记", U_REPO, "待核", "同上（10 份原件，1,550 行）")
v("docs/misc/README.md", 3, "仅登记：docs/ledger/registers/import-path-map.tsv:61（「第 4 步导航行并入归档索引之后作废，原件留在工作区」）；workspace-catalog.tsv:419；workspace-document-inventory*.tsv:603/604",
  U_NO, "建议直删", "作废状态已登记（import-path-map）；导航行已并入 docs/archive/README.md 补记（K-4）；零内容引用；删除时台账记一笔")
v("docs/misc/archive/agent-architecture-entry.md", 2, "仅登记与来源注记：workspace-document-inventory*.tsv:31/32；docs/architecture/system/system-architecture.md:177（合并来源点名，无链接）；tools/gen_archive_index.py:106,185,225",
  U_NO, "待核", "自称已并入系统总架构 §3.3、仅为兼容旧引用保留；仓内旧引用均在归档内；删前核对 §3.3 覆盖度")
v("docs/misc/archive/kernel-interface-freeze.md", 1, "tools/gen_archive_index.py:261 注记（merge-map 149；「在用目录级引用 14 行/2 份」系 R16 工作区时代口径）；docs/archive/README.md:47 补记（归档内互引）",
  U_REPO, "待核", "kernel-interface-tables 冻结口径说明（FREEZE）；与两份在仓导表同生共死")
v("docs/misc/archive/source-cleanup-audit.md", 2, "tools/check_tree_debt_baseline.txt:53（债务基线登记）；tools/make_map.py 全路径引用",
  U_NO, "留", "工具层引用（债务基线/地图）；alpha.11.0 源码审计记录")
v("docs/misc/archive/w74-lease-design.md", 2, "docs/designs/ai-runtime/act-lease-write-surface.md:139 行号引用（w74-lease-design.md:24-25、204）；tools/check_tree_debt_baseline.txt:54",
  U_NO, "留", "在用设计文档按行号引用其租约写面设计")
v("docs/misc/archive/w75-capability-gaps.md", 1, "docs/architecture/console/ops-baseline-eval-2026-12-05.md 全路径引用",
  U_NO, "留", "在用评估文档引用其能力缺口清单")
v("docs/misc/archive/w75-observability-matrix.md", 2, "docs/ledger/daily/2026/2026-12-13.md 全路径引用；tools/check_tree_debt_baseline.txt:55",
  U_NO, "留", "12-13 日账引用（W76 补丁并入本件的口径）")
v("docs/misc/archive/w76-desktop-demo.md", 1, "tools/check_tree_debt_baseline.txt:56（债务基线登记，非内容引用）",
  U_NO, "待核", "W75/W76 Web demo 线已作废（R16b-5，桌面 11 月另起实现）；零内容引用；删除后跑 --update-debt-baseline 收紧基线")
v("docs/misc/archive/w76-matrix-patch.md", 1, "docs/ledger/registers/archive-ledger-open-items-2026-12.md:172 行号引用（写作 W76-MATRIX-PATCH.md，与仓内小写件名大小写不符，引用需订正）",
  U_NO, "留", "台账行号锚点依赖本件；删前须订正引用大小写")
v("docs/misc/archive/w77-offline-design.md", 2, "docs/architecture/telemetry/trace-schema.md:161 实链（docs/archive/w77-offline-design.md §6）；workspace-document-inventory*.tsv:39/40",
  U_NO, "留", "在用 trace-schema 引其 §6（不写 base_url/api_key 口径）")

report_rows = []
uncited = []
for f in files:
    if "/reports/" in f:
        ar = anchor_refs(f)
        n = len(set(s for s, _ in ar))
        if n == 0:
            uncited.append(f)
        report_rows.append((f, n))
for f, n in report_rows:
    basis = "docs/ledger/registers/archive-ledger-open-items-2026-12.md（承接落点/依据列行号锚点）"
    if f.endswith("W79-SCHED.md"):
        basis += "；tests/ai-runtime/suite/test_sched.c:16"
    if f.endswith("W81-RANGE.md"):
        basis += "；docs/ledger/registers/old-tail-items.md:35"
    if n == 0:
        V[f] = (0, "（零在用引用；tools/gen_archive_index.py 注记「W77E-IMPL 照此实现；legacy ROADMAP 列为同一文件（R16b）」——W77E-IMPL 不在仓）",
                U_REPO, "待核", "W77e「询问意识 2.0」设计稿：零在用引用，其实现报告 W77E-IMPL 未进仓；删除须台账记哈希并核对工作区是否另有原件")
        continue
    V[f] = (n, basis, U_REPO, "留", "波次原始报告：台账 open-items 按文件+行号引用为依据；删前须把被引行转写进台账或改锚点")

def arch_refs(t):
    return [s for s, _ in refs.get(t, {}).get("archive", []) if s != "docs/archive/INDEX.md"]

rows = []
for f in files:
    n, rd, unique, verdict, reason = V[f]
    d, subj = lastc[f]
    rows.append([f, str(sizes[f]), d, subj, titles[f], str(n), str(len(arch_refs(f))), unique, verdict, rd + " ｜ " + reason])

order = {"留": 0, "待核": 1, "建议直删": 2}
rows.sort(key=lambda r: (order[r[8]], r[0]))
with open(os.path.join(outdir, "repo-archive.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    fh.write("路径\t字节\t最后提交日期\t最后提交标题\t文件头三行\t在用引用数（实证）\t归档互引数\t疑似唯一信息\t建议\t依据与理由\n")
    for r in rows:
        fh.write("\t".join(r) + "\n")

c = Counter(r[8] for r in rows)
print("verdicts:", dict(c), "total:", len(rows))
print("uncited reports:", uncited)
