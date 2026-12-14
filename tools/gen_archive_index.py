#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""docs/archive/INDEX.md 生成器（GOV-04 归档总索引；验收裁决 R16-5、R16b-1、§15 第 2 条、§20 逐单订正）。

用途
  扫描一棵 docs/ 树的归档层（docs/archive/** 全部文件 + docs/ledger/history/** 全部文件），
  生成六列总索引：路径、字节、sha256、是什么、被谁取代、被谁引用。归档清理按台账
  执行（2026-12-14 政策）：本工具只读，除写出 INDEX.md 自身外不写任何文件。

用法
  python3 tools/gen_archive_index.py --root <仓>/docs            # 重生成 docs/archive/INDEX.md
  python3 tools/gen_archive_index.py --root <仓>/docs --check    # 重跑并与仓里那份逐字节比
  python3 tools/gen_archive_index.py --root <docs> --out <文件>  # 写到指定文件（预演用）

--check 口径（§20 逐单订正）：对仓内树重跑的输出与仓里那份 INDEX 逐字节相同才过，
不同即非零退出（退出码 1；只报行数差异，不打印行内容）。

不变形状
  - INDEX.md 自身不列行（自身 sha 会因自身内容变化而循环）。
  - 输出不含时间戳、不含主机名、不含地址、不含任何档案正文摘句；注释性文字只记
    关系与位置（出处见下），敏感清理名单点名件（R16b sensitive.tsv 70 份）只记
    路径/字节/sha256，类别内容一律不记。
  - 「是什么/被谁取代/被谁引用」的出处：R16 报告 §6/§7（已被取代表 13 行）、
    R16b 裁决第 1 条（自称现行 4 条）、R16b still-current.tsv（被后波按名引用 19 条）、
    R16 §4 引用统计（204 处底册）与 §5（64 份去重候选）、R16-10（裸名 MASTER-PLAN）、
    merge-map.tsv G10 组备注。行尾口径按 G3-D1/G2（原卷回车符例外登记）。

Python 3.10 可运行（2026-12-13 治理门禁口径；不用 3.11+ 语法与模块）。
"""
import argparse
import hashlib
import os
import sys

SELF = "archive/INDEX.md"
ROOTS = ("archive", os.path.join("ledger", "history"))

SENS_WHAT = "敏感清理名单点名件（R16b sensitive.tsv）：此处只记路径/字节/sha256，类别内容不记，处置见归档清理单"
FALLBACK = "—（总索引未登记说明；见归档入口页与本目录来源层说明）"

CRN = {
    "docs/archive/legacy-longterm/INDEX.md": 147,
    "docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-REPO-BASELINE.md": 150,
    "docs/archive/misc/archive/legacy-longterm/reports/W70-workday.md": 301,
    "docs/archive/misc/archive/legacy-longterm/reports/W82-APPCTL.md": 202,
    "docs/archive/misc/archive/maintenance-window-2026-12-05-revisions.md": 4,
    "docs/archive/misc/archive/repository-path-map.tsv": 24,
    "docs/archive/misc/archive/workspace-catalog.tsv": 642,
    "docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md": 151,
    "docs/archive/misc/archive/refactor-chronicles/k1-full.md": 62,
    "docs/archive/misc/archive/refactor-chronicles/k2-full.md": 43,
    "docs/archive/misc/archive/refactor-chronicles/k3-full.md": 74,
    "docs/archive/misc/archive/refactor-chronicles/t1-parity-full.md": 25,
    "docs/archive/misc/archive/refactor-chronicles/t2-full.md": 39,
    "docs/archive/misc/archive/refactor-chronicles/t3-t3b-full.md": 55,
    "docs/archive/misc/archive/refactor-chronicles/t4-full.md": 70,
    "docs/archive/misc/archive/refactor-chronicles/t5-full.md": 40,
    "docs/ledger/history/development-log-through-2026-11-29.md": 5679,
    "docs/ledger/history/undated-records.md": 10,
}

W69_COPY = "docs/archive/misc/archive/legacy-longterm/reports/W69_round2_section.md"

KIT_NAMES = {
    "00-system-calls.md": "系统调用", "01-sysfs.md": "sysfs", "02-procfs.md": "procfs",
    "03-debugfs.md": "debugfs", "04-kernel-exports.md": "内核导出符号",
    "05-kconfig.md": "Kconfig", "06-module-parameters.md": "模块参数",
    "07-netlink.md": "netlink", "08-bpf-helpers.md": "BPF 辅助函数",
    "09-ioctl.md": "ioctl", "10-data-structures.md": "关键数据结构",
    "11-kernel-boot-parameters.md": "内核启动参数", "12-error-codes.md": "错误码索引",
}

CHRON_WHAT = {
    "k1-full.md": "K1 轨（内核审计）编年史·逐字合并本（7 份原件收录，1,531 行）",
    "k2-full.md": "K2 轨（内核处置）编年史·逐字合并本（4 份原件，783 行）",
    "k3-full.md": "K3 轨（AI 适配加深）编年史·逐字合并本（9 份原件，1,996 行）",
    "t1-parity-full.md": "T1 差分骨架 FULL 编年史（PARITY-REPORT 1 份原件）",
    "t2-full.md": "T2 存储层 FULL 编年史（444 行）",
    "t3-t3b-full.md": "T3/T3b 嵌入与检索 FULL 编年史（809 行）",
    "t4-full.md": "T4 Engine + HTTP 服务 FULL 编年史（1,166 行）",
    "t5-full.md": "T5 autocondense 全 C 重构 FULL 编年史（288 行）",
    "t6-full.md": "T6 desktop/server.py 全 C 重构编年史（7 份原件，1,402 行）",
    "t7-full.md": "T7 镜像整合与镜像内去 python3 编年史（11 份原件，2,137 行）",
    "t8-full.md": "T8 Parquet 落盘链 C 化编年史（397 行）",
    "t9-reports-full.md": "T9 域全报告编年史（12 份原件，2,910 行）",
    "w-waves-full.md": "W 收尾波编年史（4 份原件，480 行）",
    "wave3-reports-full.md": "第三波全报告编年史（10 份原件，1,550 行）",
}

REPORT_WHAT = {
    "W69_round2_risk_table.md": "W69 第二轮 exec 命令风险审计表（按 R/W1/W2 逐命令列危险形态与用例数）",
    "W76-ACCEPTANCE.md": "W76 桌面能力面 v1 主会话独立验收清单（草稿）",
    "W76-MATRIX-PATCH.md": "W76 对 W75 矩阵的补丁（波次报告；仓内另有 docs/archive/w76-matrix-patch.md 汇总件）",
    "W77C1-ACCEPTANCE.md": "W77c-1 控制台澄清协议独立验收报告（2026-10-22，通过）",
    "W77C2A-ACCEPTANCE.md": "W77c-2a 非 TTY pending 与 CLI 恢复验收报告（2026-10-22，通过）",
    "W77E-IMPL.md": "W77e 实现报告：询问意识 2.0（2026-10-23）",
    "W77F-RELEASE-CHECKLIST.md": "W77f 发布执行清单（alpha.12.0；未勾选清单项）",
}

WHAT = {
    "docs/archive/README.md":
        "归档入口页（本目录唯一写者=归档索引单，§20 总则 4）；2026-12-13 补记见文末追加节",
    "docs/archive/archive-register.md":
        "归档定位表：根级 archive/ 批次包（work-frozen-20261130 等）、attic/ 总述、12-02 计划收口包、工作区盘点快照",
    "docs/archive/INDEX.md": "（本文件，不列行）",
    "docs/kernel/kernel-interface-freeze.md":
        "AIKernel_Docs 13 份内核接口导表的冻结口径说明（FREEZE）；导表原文由本归档层 kernel-interface-tables/ 承载",
    "docs/archive/misc/source-cleanup-audit.md":
        "清理与死代码审计（alpha.11.0 源码基线，2026-10-23）：先证明再删除",
    "docs/archive/misc/w74-lease-design.md":
        "W74 授权租约与意图保险丝设计（alpha.10；文首带 2026-10-23 状态注记）",
    "docs/archive/misc/w75-capability-gaps.md":
        "W75 能力缺口清单（audit_capabilities.py 生成，2026-10-24）",
    "docs/archive/misc/w75-observability-matrix.md":
        "W75 全知/全能对象矩阵（脚本生成；W76 补丁 9 行变更已并入本件）",
    "docs/archive/misc/w76-matrix-patch.md":
        "W76→W75 矩阵补丁（供合并用，不直接改 W75 文件）",
    "docs/archive/misc/w77-offline-design.md":
        "W77 本地大脑与离线模式设计/路由表/降级矩阵（2026-10-21；文首带战略调整注记）",
    "docs/archive/misc/archive/handoff-2026-11-29.md":
        "2026-11-29 文档重整后的新会话交接原件（逐字节保留；相对链接按原 docs/misc/ 位置写）",
    "docs/archive/misc/archive/maintenance-window-2026-12-05-revisions.md":
        "12-05 维护窗执行册 v4.1 正文 + 折叠区留存的 11-22 至 11-24 旧排程与装机方案旧版",
    "docs/archive/misc/archive/migration-map.tsv":
        "11-29 文档迁移路径与校验表（127 行：byte-exact 112、reorganized 15；哈希为迁移当时口径，17 行已变，R16 §3）",
    "docs/archive/misc/archive/multi-user-touchpoints-2026-11-22.md":
        "P-2 多用户面触点地图（2026-11-22 只读勘探；11-25 加使用说明）",
    "docs/archive/misc/archive/repository-path-map.tsv":
        "源码仓文档路径对照表（23 行：源码仓旧文档路径→迁移后路径）；原各级索引未列，入口页 2026-12-13 补注（R16 §3）",
    "docs/archive/misc/archive/workspace-catalog.tsv":
        "全工作区受管文档盘点快照（641 行，3 列；R16 §3：2 条路径已不存在、27 条哈希已变）；活表已挪登记表区（R16-2），此处为注明截止日期的快照",
    "docs/archive/misc/archive/workspace-index-2026-11-29.md":
        "11-29 文档重整前的工作区文档入口（七节；相对路径按当时位置写）",
    "docs/archive/misc/handoff.md":
        "现行接手说明原件（K-2 归档；进仓前按归档清理单清内部设备操作约定，§17.18）",
    "docs/archive/plans/freeze-handover-2026-12-12.md":
        "12-12 冻结交接单（一次性文书；K-6：定稿后归档，其仍有效的待办已登记进治理任务书）",
    "docs/archive/ledger/registers/documentation-migration.md":
        "文档迁移核验登记（2026-11-29 至 11-30 五节；R13-6 归档，行 32、47 未决项去向已注明）",
    "docs/archive/ledger/registers/interface-integration.md":
        "I 轨登记册（K3a 摸底，2026-11-05；I-1 至 I-14 裁决表；11-25 勘误与 11-30 路径注记在册）",
    "docs/archive/misc/archive/legacy-longterm/BUGS.md":
        "LTP-1 缺陷账本（B-001 至 B-121，末次更新 2026-11-14）；「实时账本」等自述句是归档当时说法（R16-1）",
    "docs/archive/misc/archive/legacy-longterm/FINAL-REPORT.md":
        "alpha.9.0（2026-10-20）LTP-1 阶段性交付报告",
    "docs/archive/legacy-longterm/INDEX.md":
        "镜像文件清单（2026-11-01 建立，11-25 加入口更新）——清单不全，补记见本文件文末 2026-12-13 节",
    "docs/archive/misc/archive/legacy-longterm/MASTER-PLAN.md":
        "全 C 重构总计划 v0.1 草稿（2026-11-01；文首声明已被 TASK-BOOK 取代）",
    "docs/archive/legacy-longterm/README.md":
        "旧长期镜像入口与读法——以现行入口自居的句子是归档当时说法，归档声明见本文件文末 2026-12-13 节（R16-1）",
    "docs/archive/misc/archive/legacy-longterm/ROADMAP.md":
        "AIKernel 大计划单一路线图（2026-10-30；末有 11-09 状态补记）；「现行路线图」自述是归档当时说法（R16-1）",
    "docs/archive/misc/archive/legacy-longterm/baseline-system-architecture.md":
        "alpha.14.0（2026-10-31）系统总架构快照：三层 AI 面与服务面、197 工具/19 通道口径；原目录索引未列，补记见 legacy INDEX 文末",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/MANIFEST.sha256":
        "12-02 计划收口批次校验清单（4 件 sha256，自核全 OK，R16 §3）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/README.md":
        "12-02 计划收口归档批次说明（4 件原路径与说明、校验命令、逐件恢复方法）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/ledger-before-merge-2026-12-01.md":
        "12-01 工程日账合并前原件（485 行）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/polish-2026-11-30.md":
        "控制台与内核 AI 管线打磨计划（临时，2026-11-30 立项；12-01 收口）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md":
        "双端工程文件树整改计划（2026-11-30 更新；§7 记 11-30 施工结果）",
    "docs/ledger/history/development-log-date-map.tsv":
        "原卷日期对照表（244 行：日期、起止行号、依据；R16 §9 逐行核对 0 不符）",
    "docs/ledger/history/development-log-through-2026-11-29.md":
        "AIKernel 开发与实测总台账原卷（2026-11-07 至 11-29 单本，5,679 行 244 条；冻结件字节不动）",
    "docs/ledger/history/undated-records.md":
        "原卷日期未明确条目单列（原卷行 1197–1210）",
    "docs/ledger/history/memory-factory-validation.md":
        "记忆层出厂配置验证记录（MEM-FACTORY-1125；仓里独有件原位保留，merge-map 63）",
    "docs/ledger/history/orch-e10-model-call-log.md":
        "ORCH-E10 真模型调用记账（2026-11-15 前半；与 11-15 日账同日各节同摘要，不去重不删，merge-map 64）",
}

SUP = {
    "docs/kernel/kernel-interface-freeze.md": "无（口径说明本身；现行接口正典见其所载 tools.json 与系统架构文档）",
    "docs/archive/misc/source-cleanup-audit.md": "无（R08 未查到同题文档）",
    "docs/archive/misc/w74-lease-design.md": "租约与确认已在 CON-02 重做，现行以主任务书 CON-02 行与阶段验收册为准（R16b-1）",
    "docs/archive/misc/w75-capability-gaps.md": "无（audit_capabilities.py 可重跑刷新）",
    "docs/archive/misc/w75-observability-matrix.md": "无",
    "docs/archive/misc/w76-matrix-patch.md": "已并入 docs/archive/w75-observability-matrix.md（merge-map 148）",
    "docs/archive/misc/w77-offline-design.md": "同波后续演进见 legacy-longterm/reports/W77*；现行模型调用契约在 occ-protocol-v0.md（merge-map 155）",
    "docs/archive/misc/archive/handoff-2026-11-29.md": "docs/misc/handoff.md（进仓后 docs/archive/misc/handoff.md；现行接手见主任务书状态行与根 README 任务表）（R16 §7）",
    "docs/archive/misc/archive/maintenance-window-2026-12-05-revisions.md": "docs/plans/integrated-system/maintenance-2026-12-05.md（R16 §7）",
    "docs/archive/misc/archive/multi-user-touchpoints-2026-11-22.md": "docs/design/drafts/console/multi-user-console.md §15–16（R16 §7）",
    "docs/archive/misc/archive/workspace-catalog.tsv": "docs/ledger/registers/workspace-catalog.tsv（活表，R16-2）",
    "docs/archive/misc/archive/workspace-index-2026-11-29.md": "现行工作区文档入口（docs/README.md）与现行交接（R16 §7）",
    "docs/archive/misc/handoff.md": "定稿后的接手现场=主任务书状态行与工作区根 README 任务表（K-2）",
    "docs/archive/plans/freeze-handover-2026-12-12.md": "治理任务书待定事项表（待办的家=任务书，K-6）",
    "docs/archive/ledger/registers/documentation-migration.md": "迁移已完成之核验记录（现行文档维护安排见治理任务书 GOV-04）",
    "docs/archive/ledger/registers/interface-integration.md": "无（摸底记录；现行路径以工程文件树手册为准，册内 11-30 注记已载）",
    "docs/archive/misc/archive/legacy-longterm/BUGS.md": "无（账本冻结；未结项对照表由 GOV-04 出，R16b-2）",
    "docs/archive/misc/archive/legacy-longterm/FINAL-REPORT.md": "reports/ALPHA12-RELEASE.md（R16 §7）",
    "docs/archive/misc/archive/legacy-longterm/MASTER-PLAN.md": "TASK-BOOK.md（旧件第 3 行，R16 §7）",
    "docs/archive/misc/archive/legacy-longterm/ROADMAP.md": "主任务书（当时取代 longterm/MASTER-PLAN 等，R16 §7）",
    "docs/archive/misc/archive/legacy-longterm/baseline-system-architecture.md": "现行 docs/design/architecture/system/system-architecture.md（当时 INDEX 以 W78 新增文档为正典出处，R16b）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/ledger-before-merge-2026-12-01.md": "docs/ledger/daily/2026/2026-12-01.md（R16 §7）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/polish-2026-11-30.md": "主任务书与 12-01 合并台账（R16 §7）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md": "工程文件树手册 docs/tree/source-tree-handbook.md（R16 §7）；其 §1/§3/§5 规则现出处=治理任务书 §4.7（R16-4）",
    "docs/archive/misc/archive/legacy-longterm/reports/W77.md": "后续演进（W77e、战略重塑；R16 §7）",
    "docs/archive/misc/archive/legacy-longterm/reports/W77C-DESIGN.md": "控制台 11-09 由 T9 occ 重做；现行状态按已实装/提案两分写在在用协议文档（R16b-1、R05）；文首「仍是现行基础」为 2026-10-23 自称（R16 §6-5、§7）",
    "docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN.md": "后续演进（战略重塑 W77D-DESIGN-ADDENDUM；R16 §7）",
    "docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN-ADDENDUM.md": "模型战略四条（用户 10-23 拍板）在用文档未重述，是否沿用列「等用户说」、默认沿用（R16b-6）",
    "docs/archive/misc/archive/legacy-longterm/reports/W74.md": "租约已由 CON-02 重做；现行以主任务书 CON-02 行与阶段验收册为准（R16b-1）",
    "docs/archive/misc/archive/legacy-longterm/reports/W81-RANGE.md": "其验证方法随 B-110 走（B-110 进旧尾项清单，R16b-1/4）",
    "docs/kernel/kernel-interface-tables/__default__": "无（冻结快照，永不更新；冻结口径见 docs/archive/kernel-interface-freeze.md）",
    "docs/archive/misc/archive/refactor-chronicles/__default__": "无（95 份原件的逐字合并本；原件在 archive/work-frozen-20261130/work/refactor/archive/docs-merged-20261109/，R16 §7 第 13 行）",
}

REF = {
    "docs/archive/README.md": "docs/README.md 归档行、台账首页等（改指归档位的落笔登记见交付目录 for-C-D-refs.tsv）",
    "docs/archive/archive-register.md": "工作区根 README「档案定位」行、WORKSPACE-LAYOUT（仓外导航，改指归档位登记移交 GOV-06）；在用引用 4 处（R16 §4）",
    "docs/kernel/kernel-interface-freeze.md": "13 份导表与档案入口页索引条目（merge-map 149）",
    "docs/archive/misc/w74-lease-design.md": "act-lease-write-surface 三处按行号引用（搬动时改符号名加文件，R05-1；merge-map 151）",
    "docs/archive/misc/w75-capability-gaps.md": "ops-baseline-eval 六处按行号引用（ops-baseline 归档时改指归档位；merge-map 152）",
    "docs/archive/misc/w75-observability-matrix.md": "docs/archive/misc/w76-matrix-patch.md 为其历史补丁记录（merge-map 153）",
    "docs/archive/misc/archive/handoff-2026-11-29.md": "档案入口页条目（R16 §4：档案 README 5 处/5 份之一）",
    "docs/archive/misc/archive/maintenance-window-2026-12-05-revisions.md": "在用引用 3 处（R16 §4）",
    "docs/archive/misc/archive/migration-map.tsv": "迁移登记（归档）与其余裸名 4 处（R16 §4；改指归档位由单 C 落笔）",
    "docs/archive/misc/archive/repository-path-map.tsv": "迁移登记（归档）第 15 行",
    "docs/archive/misc/archive/workspace-catalog.tsv": "迁移登记（归档）第 16 行与裸名 7 处（R16 §4；改指归档位由单 C 落笔）",
    "docs/archive/misc/handoff.md": "交接页归档登记归单 A（§17.18）",
    "docs/archive/ledger/registers/documentation-migration.md": "台账首页、11-29 日账、backlog、文档维护计划 2 处、主任务书共 7 处改指归档位（单 C 落笔，本单 for-C-D-refs.tsv 登记）",
    "docs/archive/ledger/registers/interface-integration.md": "I-1 至 I-14 裁决表仍是 AIF-05(f) 输入（R13-6，从归档取）；台账首页与 sense-redaction.md 引用改指归档位（单 C/单 D 落笔）",
    "docs/archive/misc/archive/legacy-longterm/BUGS.md": "未结项对照表挂账（R16b-2）；B-082/B-110 等条目被在用文档按号引用",
    "docs/archive/misc/archive/legacy-longterm/MASTER-PLAN.md": "在用 interface-integration.md（归档登记册）以裸名 MASTER-PLAN.md 引本件为依据——指本件（11-05 当时的版本）（R16-10）",
    "docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-REPO-BASELINE.md": "仓库纪律清单被后续入库工作沿用（ALPHA12 同口径；树宪章承接未核，R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/B117-LSM-INJECT.md": "节点行协议被 B117-USERSPACE 按名引用；内核重编后节点是否原样保留未核（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/B117-USERSPACE.md": "接口契约被后波沿用；APP 策略是否以它为准待核（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/ISO-SNAPSHOT-20261101.md": "出包链摸底结论被后续出包工作当依据；脚本重整后是否仍准未核（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W62.md": "50 场景库被后续出包门禁沿用（ALPHA10-CHECKLIST、ALPHA11-REPO-BASELINE 按名引用，R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W64.md": "后波 W71、W69B、W82-WSBACKEND 按名引用（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W66.md": "后波 W68、W70 按名引用，作评测基线（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W68.md": "在用架构 README 能力面一行标「W68 历史快照」并链接（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W69_round2_risk_table.md": "exec 风险表与逐用例数据仍被在用任务书/阶段验收册点名（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W69_round2_section.md": "现行白名单盘点（CON-03）沿用这套表与用例（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W70-workday.md": "workday 门禁沿用其任务编号（ALPHA10-CHECKLIST、ALPHA11-RELEASE 按名引用，R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W71.md": "11-20 日账以其结论作定论依据（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W74.md": "其他 22 份报告 72 行按名引用；D0–D4 为后波公共前提（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W74-ACCEPTANCE.md": "清单格式被 W75/W77 验收沿用（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W75.md": "在用任务书 §8.2 以其「33 个未关缺口」为现行输入；audit carry 计数沿用（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W77B2-GATE-HOTFIX.md": "出包门禁沿用其度量口径（ALPHA11-REPO-BASELINE 按名引用；BUGS B-082 记为口径依据，R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W77E-DESIGN.md": "W77E-IMPL 照此实现；legacy ROADMAP 列为同一文件（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W78-IMPL.md": "其新增架构文档被 INDEX 列为正典架构总览；现行入口是否已取代未核（R16b）",
    "docs/archive/misc/archive/legacy-longterm/reports/W81-RANGE.md": "BUGS.md B-110 条指本件为复验方法（R16b）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/polish-2026-11-30.md": "在用引用 6 处/4 份（R16 §4）；backlog 第 136 行行号引用漂移 1 处（该句现第 326 行）",
    "docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md": "在用引用 8 处/8 份（R16 §4）；曾按归档错位被根 README/WORKSPACE-LAYOUT 当现行引用（R16 §6-1，指针改指治理任务书 §4.7，R16-4）",
    "docs/kernel/kernel-interface-tables/__default__": "kernel-interface-freeze.md 与档案入口页「冻结内核接口」条目（merge-map 149）；在用目录级引用 14 行/2 份（R16 §4）",
    "docs/archive/misc/archive/refactor-chronicles/__default__": "workspace-catalog.tsv 各有 1 行（R16 §3）；目录级引用 14 行/1 份（R16 §4）",
    "docs/ledger/history/development-log-date-map.tsv": "docs/ledger/README.md 与原卷引用方（台账单管）",
    "docs/ledger/history/development-log-through-2026-11-29.md": "在用文档 31 处/29 份引用（R16 §4）；主任务书等 16 处编号引用已逐处对上（R16 §9）",
    "docs/ledger/history/undated-records.md": "docs/ledger/README.md（历史原卷行）",
    "docs/ledger/history/memory-factory-validation.md": "主任务书 MEM-11 行、11-25 日账、upstream-baseline §2（改指进仓位置由台账单落笔，merge-map 63）",
    "docs/ledger/history/orch-e10-model-call-log.md": "与 11-15 日账同源（merge-map 64）",
}

HEADER = """# 归档总索引（工具生成）

> 本文件由 `tools/gen_archive_index.py` 生成，勿手改。重生成：`python3 tools/gen_archive_index.py --root <docs 目录>`；
> 校验：同命令加 `--check`（重跑输出与本文件逐字节相同才过，不同退出码 1）。
> 覆盖范围：`docs/archive/` 全部文件 + `docs/ledger/history/` 全部文件（本文件自身不列行）。
> 列：路径、字节、sha256、是什么、被谁取代、被谁引用。路径为 docs/ 起的仓内路径。
> 出处：R16 报告 §6/§7（已被取代表 13 行）、R16b 裁决 1（自称现行 4 条）、R16b still-current.tsv
> （被后波按名引用 19 条）、R16 §4（在用文档指向本批 204 处：路径有效 170、路径不存在 3、只写文件名 31；
> 目录级 misc/archive 160 行/17 份、work-frozen 263/8、attic 113/2、legacy-longterm 86/3、
> plans-closeout 17/10、kernel-interface-tables 14/2、refactor-chronicles 14/1、ledger/history 10/3）、
> R16 §5（64 份去重候选）、R16-10、merge-map G10 组备注。
> 「被谁取代/被谁引用」只记关系与位置，不引档案正文；敏感清理名单点名件（R16b sensitive.tsv）
> 只记路径/字节/sha256。
> 行尾：原卷带回车符的文件按 G3-D1/G2 例外登记（工作区正本字节不动，进仓按仓属性规范化为 LF，
> 规范化前后行数相同），在「是什么」列以（原卷带回车符 N 个…）注明。
> 政策（2026-12-14）：归档不再冻结——没用的归档件直接删、删除记清理台账（
> docs/ledger/registers/archive-cleanup-2026-12.md）；仍在用的保留；归档件正文不回改。

| 路径 | 字节 | sha256 | 是什么 | 被谁取代 | 被谁引用 |
| --- | --- | --- | --- | --- | --- |
"""

FOOTER = """
（生成器扫得归档层文件 {files} 份（不含本文件）；索引数据行 {rows} 行；
去重候选 {dedup} 行；敏感清理名单点名件 {sens} 行。重生成与校验命令见文件头。）
"""


def sha256_hex(data):
    return hashlib.sha256(data).hexdigest()


def collect(docs_root):
    files = {}
    for sub in ROOTS:
        base = os.path.join(docs_root, sub)
        if not os.path.isdir(base):
            continue
        for folder, dirs, names in os.walk(base):
            dirs[:] = [d for d in dirs if d not in ("__pycache__", "node_modules", ".git")]
            for n in sorted(names):
                p = os.path.join(folder, n)
                rel = os.path.relpath(p, docs_root).replace(os.sep, "/")
                if rel == SELF:
                    continue  # 本文件自身不进集合（自举不变式：有无 INDEX 都扫得同一集合）
                files["docs/" + rel] = p
    return files


def annotate(rel):
    what = WHAT.get(rel)
    sup = SUP.get(rel)
    ref = REF.get(rel)
    name = rel.rsplit("/", 1)[1]
    if rel.startswith("docs/kernel/kernel-interface-tables/"):
        what = what or ("2026-08-13 冻结的内核接口导表（%s），内容按原字节留存" % KIT_NAMES.get(name, name))
        sup = sup or SUP["docs/kernel/kernel-interface-tables/__default__"]
        ref = ref or REF["docs/kernel/kernel-interface-tables/__default__"]
    elif rel.startswith("docs/archive/misc/archive/refactor-chronicles/"):
        what = what or CHRON_WHAT.get(name) or ("T/W/K 轨编年史·逐字合并本（2026-11-09 DOCMERGE）")
        sup = sup or SUP["docs/archive/misc/archive/refactor-chronicles/__default__"]
        ref = ref or REF["docs/archive/misc/archive/refactor-chronicles/__default__"]
    elif rel.startswith("docs/archive/misc/archive/legacy-longterm/reports/"):
        if rel in SENSITIVE:
            what = SENS_WHAT
        else:
            what = what or REPORT_WHAT.get(name) or "波次报告（legacy-longterm 镜像 reports/）"
    elif rel in SENSITIVE:
        what = SENS_WHAT
    if rel in SENSITIVE:
        sup = sup or "—"
        ref = ref or "—"
    what = what or FALLBACK
    sup = sup or "—"
    ref = ref or "—"
    if rel == W69_COPY:
        what += "；与 reports/W69.md 第 174-312 行逐行相同（复制件，R16b §1）"
    if rel in DEDUP:
        what += "（去重候选，不删：与 %s 逐字节同，R16-7/G5）" % DEDUP[rel]
    if rel in CRN:
        what += "（原卷带回车符 %d 个，G2/R16-6 例外登记，进仓规范化为 LF）" % CRN[rel]
    for piece in (what, sup, ref):
        if "|" in piece or "\n" in piece or "\r" in piece:
            raise SystemExit("annotation contains pipe/newline: " + rel)
    return what, sup, ref


def render(files):
    rows = []
    nd = ns = 0
    for rel in sorted(files):
        if rel == "docs/" + SELF:
            continue
        with open(files[rel], "rb") as f:
            data = f.read()
        what, sup, ref = annotate(rel)
        rows.append("| docs/%s | %d | %s | %s | %s | %s |" % (
            rel[len("docs/"):], len(data), sha256_hex(data), what, sup, ref))
        if rel in DEDUP:
            nd += 1
        if rel in SENSITIVE:
            ns += 1
    text = HEADER + "\n".join(rows) + "\n" + FOOTER.format(
        files=len(files), rows=len(rows), dedup=nd, sens=ns)
    return text.encode("utf-8"), len(rows)


def main(argv):
    ap = argparse.ArgumentParser(description="docs/archive/INDEX.md 生成器（只读扫描）")
    ap.add_argument("--root", required=True, help="docs 目录路径（内含 archive/ 与 ledger/history/）")
    ap.add_argument("--check", action="store_true",
                    help="重生成并与 <root>/archive/INDEX.md 逐字节比较；相同退出 0，不同退出 1")
    ap.add_argument("--out", help="写出目标（缺省 <root>/archive/INDEX.md）")
    args = ap.parse_args(argv)
    docs_root = os.path.abspath(args.root)
    if not os.path.isdir(docs_root):
        sys.stderr.write("root 不是目录: %s\n" % args.root)
        return 2
    files = collect(docs_root)
    if not files:
        sys.stderr.write("归档层为空（未找到 archive/ 或 ledger/history/）\n")
        return 2
    out_path = os.path.join(docs_root, SELF)
    if args.out:
        out_path = args.out
    text, nrows = render(files)
    if args.check:
        try:
            with open(out_path, "rb") as f:
                cur = f.read()
        except OSError as e:
            sys.stderr.write("--check：读不到现有 INDEX（%s）\n" % e)
            return 1
        if cur == text:
            sys.stdout.write("INDEX up-to-date（%d 行数据）\n" % nrows)
            return 0
        cl, nl = cur.count(b"\n"), text.count(b"\n")
        sys.stdout.write("INDEX differs：现有 %d 行，重生成 %d 行；先重生成再提交（只报行数，不打印内容）\n" % (cl, nl))
        return 1
    with open(out_path, "wb") as f:
        f.write(text)
    sys.stdout.write("written %s（%d 字节，%d 行数据）\n" % (out_path, len(text), nrows))
    return 0


# --- generated literals (from R16 dispositions.tsv overlaps + R16b sensitive.tsv paths) ---
SENSITIVE = frozenset([
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-CHECKLIST.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-FINAL-STATUS.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-LOCAL-FIRST-FINDING.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-PREP.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-REGRESSION-PREP-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-RUNBOOK.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-REPO-BASELINE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA12-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/B117-LSM-INJECT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/B117-USERSPACE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ISO-SNAPSHOT-20261101.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W62.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W63.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W64.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W65.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W66.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W68.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W69.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W69B.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W69_round2_section.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W70-workday.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W71.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W72.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74-W75-ROLLOUT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W75-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W75-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W75.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76-DESKTOP.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76B-DISPATCH.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76b-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76b.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-DISPATCH.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-QWEN-PREP-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77B2-GATE-HOTFIX.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77C-DESIGN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77C2B-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN-ADDENDUM.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77D-IMPL.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77E-DESIGN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W78-IMPL.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W78A-SYSTEM-MINING.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W79-SCHED.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W79-WORKSPACE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W80-BPF.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W80-KERNEL-SIDE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W80-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-APPPROFILE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-B105-B106.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-CHAIN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-HITLOOP.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-NETINTENT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-RANGE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-WSNET.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W82-ADAPT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W82-APPCTL.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W82-APPPOLICY.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W82-DEVBIND.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W82-WSBACKEND.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W82B-V6.md',
])

DEDUP = {
    'docs/archive/misc/archive/legacy-longterm/FINAL-REPORT.md': 'attic/docs-20261101/longterm/FINAL-REPORT.md',
    'docs/archive/misc/archive/legacy-longterm/MASTER-PLAN.md': 'archive/work-frozen-20261130/work/refactor/archive/docs-merged-20261109/misc/MASTER-PLAN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-CHECKLIST.md': 'attic/docs-20261101/longterm/reports/ALPHA10-CHECKLIST.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-FINAL-STATUS.md': 'attic/docs-20261101/longterm/reports/ALPHA10-FINAL-STATUS.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-LOCAL-FIRST-FINDING.md': 'attic/docs-20261101/longterm/reports/ALPHA10-LOCAL-FIRST-FINDING.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-PREP.md': 'attic/docs-20261101/longterm/reports/ALPHA10-PREP.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-REGRESSION-PREP-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/ALPHA10-REGRESSION-PREP-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-RELEASE.md': 'attic/docs-20261101/longterm/reports/ALPHA10-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-RUNBOOK.md': 'attic/docs-20261101/longterm/reports/ALPHA10-RUNBOOK.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-RELEASE.md': 'attic/docs-20261101/longterm/reports/ALPHA11-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-REPO-BASELINE.md': 'attic/docs-20261101/longterm/reports/ALPHA11-REPO-BASELINE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/ALPHA12-RELEASE.md': 'attic/docs-20261101/longterm/reports/ALPHA12-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W62.md': 'attic/docs-20261101/longterm/reports/W62.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W63.md': 'attic/docs-20261101/longterm/reports/W63.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W64.md': 'attic/docs-20261101/longterm/reports/W64.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W65.md': 'attic/docs-20261101/longterm/reports/W65.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W66.md': 'attic/docs-20261101/longterm/reports/W66.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W68.md': 'attic/docs-20261101/longterm/reports/W68.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W69.md': 'attic/docs-20261101/longterm/reports/W69.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W69B.md': 'attic/docs-20261101/longterm/reports/W69B.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W69_round2_risk_table.md': 'attic/docs-20261101/longterm/reports/w69_round2_risk_table.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W69_round2_section.md': 'attic/docs-20261101/longterm/reports/W69_round2_section.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W70-workday.md': 'attic/docs-20261101/longterm/reports/W70-workday.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W71.md': 'attic/docs-20261101/longterm/reports/W71.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W72.md': 'attic/docs-20261101/longterm/reports/W72.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74-ACCEPTANCE-RESULT.md': 'attic/docs-20261101/longterm/reports/W74-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W74-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74-W75-ROLLOUT.md': 'attic/docs-20261101/longterm/reports/W74-W75-ROLLOUT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W74.md': 'attic/docs-20261101/longterm/reports/W74.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W75-ACCEPTANCE-RESULT.md': 'attic/docs-20261101/longterm/reports/W75-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W75-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W75-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W75.md': 'attic/docs-20261101/longterm/reports/W75.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76-ACCEPTANCE-RESULT.md': 'attic/docs-20261101/longterm/reports/W76-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W76-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76-DESKTOP.md': 'attic/docs-20261101/longterm/fix-w76/W76-DESKTOP.md; attic/docs-20261101/longterm/fix-w76/docs/W76-DESKTOP.md; attic/docs-20261101/longterm/reports/W76-DESKTOP.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76-MATRIX-PATCH.md': 'attic/docs-20261101/longterm/fix-w76/W76-MATRIX-PATCH.md; attic/docs-20261101/longterm/fix-w76/docs/W76-MATRIX-PATCH.md; attic/docs-20261101/longterm/reports/W76-MATRIX-PATCH.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76.md': 'attic/docs-20261101/longterm/fix-w76/W76.md; attic/docs-20261101/longterm/fix-w76/reports/W76.md; attic/docs-20261101/longterm/reports/W76.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76B-DISPATCH.md': 'attic/docs-20261101/longterm/reports/W76B-DISPATCH.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76b-ACCEPTANCE-RESULT.md': 'attic/docs-20261101/longterm/reports/W76b-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W76b.md': 'attic/docs-20261101/longterm/reports/W76b.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-ACCEPTANCE-RESULT.md': 'attic/docs-20261101/longterm/reports/W77-ACCEPTANCE-RESULT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W77-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-DISPATCH.md': 'attic/docs-20261101/longterm/reports/W77-DISPATCH.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77-QWEN-PREP-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W77-QWEN-PREP-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77.md': 'attic/docs-20261101/longterm/reports/W77.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77B2-GATE-HOTFIX.md': 'attic/docs-20261101/longterm/reports/W77B2-GATE-HOTFIX.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77C-DESIGN.md': 'attic/docs-20261101/longterm/reports/W77C-DESIGN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77C1-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W77C1-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77C2A-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W77C2A-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77C2B-ACCEPTANCE.md': 'attic/docs-20261101/longterm/reports/W77C2B-ACCEPTANCE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN-ADDENDUM.md': 'attic/docs-20261101/longterm/reports/W77D-DESIGN-ADDENDUM.md; attic/legacy-work/w77/W77D-DESIGN-ADDENDUM.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN.md': 'attic/docs-20261101/longterm/reports/W77D-DESIGN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77D-IMPL.md': 'attic/docs-20261101/longterm/reports/W77D-IMPL.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77E-DESIGN.md': 'attic/docs-20261101/longterm/reports/W77E-DESIGN.md; attic/legacy-work/w77/W77E-DESIGN.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77E-IMPL.md': 'attic/docs-20261101/longterm/reports/W77E-IMPL.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W77F-RELEASE-CHECKLIST.md': 'attic/legacy-work/w77/W77F-RELEASE-CHECKLIST.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W78-IMPL.md': 'archive/work-frozen-20261130/work/w78/W78-IMPL.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W79-WORKSPACE.md': 'archive/work-frozen-20261130/work/w79/W79-WORKSPACE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W80-RELEASE.md': 'archive/work-frozen-20261130/work/w80/src/W80-RELEASE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-HITLOOP.md': 'attic/agent-scratch-20261101/w81b-work/W81-HITLOOP.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-NETINTENT.md': 'attic/agent-scratch-20261101/w81d_src/W81-NETINTENT.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-RANGE.md': 'archive/staging-20261111/w81e2/W81-RANGE.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W81-WSNET.md': 'attic/agent-scratch-20261101/w81d_src/W81-WSNET.md',
    'docs/archive/misc/archive/legacy-longterm/reports/W82-APPCTL.md': 'archive/staging-20261111/w82a/W82-APPCTL.md',
}
# dedup entries=64 ; status-dup=51 ; sensitive=70


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
