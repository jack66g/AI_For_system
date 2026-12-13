#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""make_map.py —— 治理 GOV-01/S2「测试逐件归位」底账生成器（只读）。

只读源码仓：清单以固定提交的 `git ls-tree` 为准，内容只经 `git cat-file` 取自对象库，
不看工作区；只写本脚本所在目录（--out）下的 tests-map.tsv 与 runners.tsv。
不构建、不运行任何测试、不联网、不打开密钥类文件。

用法（在任意目录执行；源码路径用参数传入，不要 cd 进源码树）：
    python -B -I make_map.py [--repo <源码仓或其任一工作树>] [--rev HEAD] [--out <目录>] [--check] [--checks] [--compare <表>] [--debug <路径>]
    python -B -I make_map.py --catalog-check [<catalog.tsv 路径>] [--git-list <路径清单文件>]
    --repo    源码仓或其任一工作树；缺省从当前目录向上探测 .git，探测不到报用法错误退出 2
    --rev     基准提交，默认 HEAD
    --check   只打印摘要并校验磁盘上已有的两份表，不写文件
    --checks  只向标准输出打印「逐程序静态检查点数」表（归位前跑一次存底），不写文件
    --compare 归位后配 --rev <归位后的提交> 与底稿逐程序对比，全同退出 0，有差异退出 1，不写文件
    --debug   打印某个路径的原始分析数据
    --catalog-check 按 tests/README.md 的计数规则核对 catalog（缺省 tests/catalog.tsv）：目录行的
              tracked_items = 该路径下入库文件数（按 --rev 的树计），文件行 = 1 且在树，tests/ 下每个
              入库文件恰好被一行盖住；全对退出 0，有差值退出 1，只报位置与数值，不写文件。
              与 --check/--checks/--compare/--debug 同给时本模式独占（其余不跑）。
              配 --git-list 时用注入的路径清单代替 git ls-tree，不读仓、不要求 --repo/--rev

判定规则（与 report.md 一致）：
  A. tests/ 下的入库文件全部计入（含 tests/Makefile、README.md、catalog.tsv 三件基础设施）。
  B. tests/ 之外：路径任一段含 test（不分大小写）即计入；third_party/ 整棵不算；
     latest/attest 一类词不算（本提交零命中，规则保留）。
  C. 人工补录：路径不含 test 但属于测试台架的文件见 EXTRAS（每条带依据）。
  类型、去向、批次、备注的例外见 KIND_OVERRIDE、KIND_GLOB、HOME_EXACT、HOME_RULES、BATCH_RULES、NOTE_*。

取数方式：Makefile 由内置的 GNU make 子集解析器展开变量后逐词对路径
（b=规则把它当目标或源文件，r=配方里按名字运行/调用，u=当参数或数据传入，d=列为前置依赖，
w=经通配聚合，p=经模式规则）；脚本与文档按「词」对文件名（去扩展名）全文扫描
（r=运行脚本里非注释地调用，t=文本提及，c=注释里提及，~=同名多件）。
解析器不等价于 make：$(shell) 记空，未知变量保留为 {名}；因此「未找到入口」只说明
Makefile 与运行脚本里没有，不等于该测试没有手工跑法。
"""
import argparse
import fnmatch
import os
import posixpath
import re
import subprocess
import sys
import threading
from collections import Counter, OrderedDict, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__)).replace(os.sep, "/")
MAP_COLS = ["path", "location", "kind", "subject", "how_to_run", "catalog_row",
            "referenced_by", "proposed_home", "batch", "risk", "note"]
RUNNER_COLS = ["entry", "where", "covers", "path_style", "after_move"]
PENDING = "待补"
NOENTRY = "未找到 Makefile 或脚本入口"
TESTS = "tests/"
SRC = "源码目录"
SRC_EXTS = (".c", ".cpp", ".h", ".py", ".sh")
TOP_MF = "Makefile"
TESTS_MF = "tests/Makefile"
RUN_ALL = "tests/ai-runtime/suite/run_all.sh"
CI_MATRIX = "tests/ai-runtime/suite/ci_matrix.sh"
SUITE_MF = "tests/ai-runtime/suite/Makefile"
RUNNER_SCRIPTS = (RUN_ALL, CI_MATRIX)

# ---------------------------------------------------------------------------
# 一、判定与人工校正表
# ---------------------------------------------------------------------------
EXTRAS = {  # 路径不含 test 的测试相关文件（依据可按 文件:行 复核）
    # GOV-07 搬动波落定后：原 tools/mock_ollama.py 与 sandbox 3 件已迁入 tests/
    # （moves-B12.tsv:5、moves-B10.tsv:5-7）；tests/ 下的件由判定规则 A 直接计入，
    # 人工补录键删除、判定集合不变。唯 screenshot.py 留在产品目录（batch-tag 的 NOTMOVED-GOV09）。
    "user/desktop/web-demo/static/screenshot.py": "人工补录：IMG-1 截图验收脚本（playwright + chromium，:3-6），按内容判为测试；路径不含 test",
}
INFRA = ("tests/Makefile", "tests/README.md", "tests/catalog.tsv")
KIND_OVERRIDE = {  # 类型例外：名为 test_ 实为夹具，或不以 test_ 开头的测试与脚本
    "user/desktop/web-demo/static/screenshot.py": "Python测试",
    "tests/harness/test_occ_database.c": "台架与夹具",
    "tests/ai-runtime/suite/test_home.sh": "台架与夹具",
    "tests/ai-runtime/occ/tests/occ_norm.c": "台架与夹具",
    "tests/ai-runtime/occ/tests/occ_norm.h": "台架与夹具",
    "tests/ai-runtime/occ/tests/occ_reqbuild.c": "台架与夹具",
    "tests/ai-runtime/occ/tests/occ_smoke.c": "台架与夹具",
    "tests/ai-runtime/occ/tests/occ_ssereplay.c": "台架与夹具",
    "tests/services/event-stream/tests/ai_inject.c": "台架与夹具",
    "tests/services/event-stream/tests/pq_dump.c": "台架与夹具",
    "tests/sme/service/tests/bench_phases_shim.c": "台架与夹具",
    "tests/ai-runtime/suite/netlink_probe.c": "台架与夹具",
    "tests/ai-runtime/suite/w10b_tls_probe.c": "台架与夹具",
    "tests/ai-runtime/suite/pk_parse_check.c": "台架与夹具",
    "tests/ai-runtime/suite/demo_sandbox_chain.c": "台架与夹具",
    "tests/ai-runtime/sandbox/tests/qemu/w64-init.c": "台架与夹具",
    "tests/input-method/aikime/tests/140/aik_keys.c": "台架与夹具",
    "tests/input-method/aikime/tests/140/fbcat.c": "台架与夹具",
    "tests/input-method/aikime/tests/mock_fbterm.cpp": "台架与夹具",
    "tests/ai-runtime/suite/ci_matrix.sh": "辅助脚本",
    "tests/ai-runtime/suite/run_all.sh": "辅助脚本",
    "tests/ai-runtime/suite/tls_certs_regen.sh": "辅助脚本",
    "tests/ai-runtime/suite/sme_seed_upsert.py": "辅助脚本",
    "tests/ai-runtime/suite/usage/run_usage.py": "辅助脚本",
    "tests/ai-runtime/suite/usage/analyze_trace.py": "辅助脚本",
    "tests/ai-runtime/suite/usage/workday_post.py": "辅助脚本",
    "tests/ai-runtime/suite/usage/workday_session.py": "辅助脚本",
    "kernel/framework/test/ai_test_env.h": "台架与夹具",
    "kernel/framework/test/perf/k9_perf.py": "辅助脚本",
    "kernel/framework/test/perf/k10_matrix.py": "辅助脚本",
    "kernel/framework/test/perf/k11_golden.py": "辅助脚本",
    "tests/packaging/boot_acceptance.py": "辅助脚本",
    "tests/packaging/compare_rootfs.py": "辅助脚本",
    "tests/packaging/edition_acceptance.py": "辅助脚本",
    "tests/ai-runtime/sandbox/tests/run.sh": "Shell测试",
    "tests/ai-runtime/sandbox/tests/userns.sh": "Shell测试",
    "tests/ai-runtime/sandbox/tests/concurrency.sh": "Shell测试",
    "tests/ai-runtime/sandbox/tests/qemu/w64-guest-test.sh": "Shell测试",
    "tests/ai-runtime/sandbox/tests/qemu/w64-qemu-drill.sh": "Shell测试",
    "tests/ai-runtime/sandbox/w42-sandbox-live-test.sh": "Shell测试",
    "tests/ai-runtime/sandbox/qemu/w42-qemu-drill.sh": "Shell测试",
    "tests/ai-runtime/sandbox/build_guest_initramfs.sh": "辅助脚本",
    "tests/ai-runtime/sandbox/qemu/w42-build-initramfs.sh": "辅助脚本",
    "tests/services/tls-gateway/tests/gen_certs.sh": "辅助脚本",
    "tests/input-method/aikime/tests/140/p55it.sh": "Shell测试",
    "tests/input-method/aikime/tests/140/p55fin.sh": "Shell测试",
    "tests/input-method/aikime/tests/140/p55diag.sh": "辅助脚本",
    "tests/input-method/aikime/tests/140/p55drop.sh": "辅助脚本",
    "tests/input-method/aikime/tests/140/p55off.sh": "辅助脚本",
}
KIND_GLOB = [  # 按通配补的类型
    ("*/mock_*.py", "台架与夹具"),
    ("tests/desktop/native/frame_input.py", "台架与夹具"),
    ("tests/desktop/web-demo/_seatbox.py", "台架与夹具"),
    ("tests/desktop/native/files_ui_sandbox.sh", "台架与夹具"),
    ("tests/ai-runtime/suite/*_bench.py", "Python测试"),
    ("tests/ai-runtime/suite/fuzz_parsers.py", "Python测试"),
    ("tests/ai-runtime/suite/redteam/redteam_drill.py", "Python测试"),
    ("tests/ai-runtime/suite/c[123]_compat_samples.py", "Python测试"),
    ("tests/ai-runtime/occ/tests/*_drill.sh", "Shell测试"),
    ("tests/ai-runtime/occ/tests/run_p_smoke.sh", "Shell测试"),
    ("tests/ai-runtime/occ/tests/t9d_factory_gate.sh", "Shell测试"),
    ("tests/tools/tests/console-watch-test.sh", "Shell测试"),
    ("tests/sme/service/tests/bench_*.py", "Python测试"),
]
PROGRAM_KINDS = ("C单元测试", "内核KUnit测试", "Python测试", "Shell测试", "像素测试")
DATA_EXTS = (".tsv", ".json", ".vec", ".golden")
PIXEL_DIR = "tests/desktop/native/"
PIXEL_HELPERS = ("frame_input.py", "files_ui_sandbox.sh")
KEYWORDS = set("run_all ci_matrix all test check clean force".split())

# ---------------------------------------------------------------------------
# 二、去向与分批
# ---------------------------------------------------------------------------
HOME_EXACT = {  # 去向的逐件例外（键随 GOV-07 搬动表落位刷新，键=落位路径）
    "tests/Makefile": "tests/Makefile",
    "tests/README.md": "tests/README.md",
    "tests/catalog.tsv": "tests/catalog.tsv",
    "tests/harness/test_occ_database.c": "tests/harness/test_occ_database.c",  # B8（moves-B8.tsv:4）
    "tests/harness/mock_ollama.py": "tests/harness/mock_ollama.py",  # B12 特例（moves-B12.tsv:5）
    "user/desktop/native/file_browser_test.h": "user/desktop/native/file_browser_test.h",  # B7-W20 搬进产品目录（moves-B7.tsv:3）
    "user/desktop/web-demo/static/screenshot.py": "user/desktop/web-demo/static/screenshot.py",  # NOTMOVED-GOV09 留产品目录
    "tools/test_audit_occ_capabilities.py": "tools/test_audit_occ_capabilities.py",  # 留用（gov07-00 报告 §3）
}
# 第一版的 tests/harness/ai-runtime/observation/…、tests/unit/tools/… 两条提案与
# executor 孤儿「待裁决」条删除：落位见 HOME_RULES 的 tests/ 恒等兜底与上面注释。
HOME_RULES = [  # 去向规则（按顺序取第一条命中）。GOV-07 搬动波定稿口径：签发照抄规则=
                # 「去 user/ 前缀、余段逐段照抄」；第一版的 tests/unit/…、tests/integration/…
                # 提案作废（验收裁决 G）。本步不迁的件由 tests/ 恒等兜底与 kernel 恒等条落「原地」。
    ("user/", "tests/"),                                   # B1-B6、B10-B12 的迁入主体
    ("build/i18n/", "tests/build/i18n/"),                  # B12（moves-B12.tsv:3-4）
    ("tools/", "tests/tools/"),                            # B12（mock_ollama.py 特例见 HOME_EXACT）
    ("tests/", "tests/"),                                  # 本步不迁的 tests/ 内区域：原地
    ("kernel/framework/test/", "kernel/framework/test/"),  # B13 KUnit 不在本步
]
BATCH_RULES = [  # 分批：GOV-07 搬动波的实际批构成（gov07-00 batches/batch-tag.tsv 口径），键按落位路径
    ("tests/shared/storage/", "B1"), ("tests/sme/", "B1"),
    ("tests/shared/lang/", "B2"),
    ("tests/services/aipd/", "B3"), ("tests/services/api/", "B3"),
    ("tests/services/event-stream/", "B3"), ("tests/services/tls-gateway/", "B3"),
    ("tests/services/automount/", "B3"),
    ("tests/desktop/web-demo/tests/", "B4"),
    ("tests/ai-runtime/occ/tests/", "B5"),
    ("tests/services/aikctl/tests/", "B6"),
    ("user/desktop/native/file_browser_test.h", "B7-W20"),
    ("tests/harness/test_occ_database.c", "B8"),
    ("tests/ai-runtime/sandbox/", "B10"),
    ("tests/input-method/aikime/tests/", "B11"),
    ("tests/build/i18n/", "B12"), ("tests/tools/", "B12"),
    ("tests/harness/mock_ollama.py", "B12"), ("tests/ai-runtime/executor/test_sandbox_stubs.c", "B12"),
    ("tests/ai-runtime/suite/test_api_act_batch.py", "B0-divert"),
    ("tests/ai-runtime/suite/test_api_clarify_e2e.py", "B0-divert"),
    ("tests/ai-runtime/suite/test_clarify_e2e.py", "B0-divert"),
    ("tests/ai-runtime/suite/test_clarify_gate.py", "B0-divert"),
    ("tests/ai-runtime/suite/test_dataset.py", "B0-divert"),
    ("tests/ai-runtime/suite/test_gcm.py", "B0-divert"),
    ("tests/ai-runtime/suite/test_registry_shadow.c", "B0-divert"),
    ("tests/ai-runtime/suite/test_risk_grading.c", "B0-divert"),
    ("tests/ai-runtime/suite/test_truncate.c", "B0-divert"),
    ("user/desktop/web-demo/static/screenshot.py", "NOTMOVED-GOV09"),
    ("tools/", "UNTOUCHED"),                      # 留用件（test_audit_occ_capabilities.py）
    ("kernel/", "B13"),                           # KUnit 19 件，不在本步
    ("tests/", "UNTOUCHED"),                      # tests/ 下其余件原地
]

# GOV-07 搬动波改键后的逐路径判据键与模式（工具随测试搬动刷新的落位口径）。
# --checks/--compare 开头核对：树里缺这些键 = 树还没搬到位（或对照表又过时了），
# 报「对照表未到位」并退出 1，不崩、不误报通过；--catalog-check 不做此核对
# （它的判据只取树里实有的件对目录表的行，每一轮都必须绿）。
MOVED_KEYS = (
    "tests/harness/test_occ_database.c",
    "tests/ai-runtime/occ/tests/occ_norm.c", "tests/ai-runtime/occ/tests/occ_norm.h",
    "tests/ai-runtime/occ/tests/occ_reqbuild.c", "tests/ai-runtime/occ/tests/occ_smoke.c",
    "tests/ai-runtime/occ/tests/occ_ssereplay.c",
    "tests/ai-runtime/occ/tests/test_orch.c", "tests/ai-runtime/occ/tests/test_http_headers.c",
    "tests/ai-runtime/occ/tests/test_catalog.c",
    "tests/services/event-stream/tests/ai_inject.c", "tests/services/event-stream/tests/pq_dump.c",
    "tests/services/tls-gateway/tests/gen_certs.sh",
    "tests/sme/service/tests/bench_phases_shim.c",
    "tests/ai-runtime/sandbox/tests/qemu/w64-init.c",
    "tests/ai-runtime/sandbox/tests/run.sh", "tests/ai-runtime/sandbox/tests/userns.sh",
    "tests/ai-runtime/sandbox/tests/concurrency.sh",
    "tests/ai-runtime/sandbox/tests/qemu/w64-guest-test.sh",
    "tests/ai-runtime/sandbox/tests/qemu/w64-qemu-drill.sh",
    "tests/ai-runtime/sandbox/w42-sandbox-live-test.sh",
    "tests/ai-runtime/sandbox/qemu/w42-qemu-drill.sh",
    "tests/ai-runtime/sandbox/build_guest_initramfs.sh",
    "tests/ai-runtime/sandbox/qemu/w42-build-initramfs.sh",
    "tests/input-method/aikime/tests/140/aik_keys.c", "tests/input-method/aikime/tests/140/fbcat.c",
    "tests/input-method/aikime/tests/140/p55it.sh", "tests/input-method/aikime/tests/140/p55fin.sh",
    "tests/input-method/aikime/tests/140/p55diag.sh", "tests/input-method/aikime/tests/140/p55drop.sh",
    "tests/input-method/aikime/tests/140/p55off.sh",
    "tests/input-method/aikime/tests/mock_fbterm.cpp",
    "tests/services/aikctl/tests/test_audit.sh", "tests/services/aikctl/tests/test_console_v9.sh",
    "tests/services/aikctl/tests/test_factory_templates.sh", "tests/services/aikctl/tests/test_lang.sh",
    "tests/services/aikctl/tests/test_media_list.py", "tests/services/aikctl/tests/test_policy.sh",
    "tests/services/aikctl/tests/test_quota.sh", "tests/services/aikctl/tests/test_session.sh",
    "tests/services/aikctl/tests/test_store_ensure_dir.sh", "tests/services/aikctl/tests/test_user.sh",
    "tests/sme/service/tests/bench_coldstart.py", "tests/sme/service/tests/bench_phases.py",
    "tests/sme/service/tests/test_factory_config.py",
    "tests/harness/mock_ollama.py",
    "tests/ai-runtime/executor/test_sandbox_stubs.c",
    "user/desktop/native/file_browser_test.h",
)
MOVED_PATTERNS = (
    "tests/ai-runtime/occ/tests/*_drill.sh",
    "tests/ai-runtime/occ/tests/run_p_smoke.sh",
    "tests/ai-runtime/occ/tests/t9d_factory_gate.sh",
    "tests/tools/tests/console-watch-test.sh",
    "tests/sme/service/tests/bench_*.py",
)

# ---------------------------------------------------------------------------
# 三、逐件备注（人工核对，均带 文件:行）
# ---------------------------------------------------------------------------
NOTE_OVERRIDE = {
    "user/desktop/native/file_browser_test.h": "R1：产品源码 user/desktop/native/file_browser.c:14 与 files_ui.c:20 在 AIK_FILE_BROWSER_TEST 宏下 include 本头（钩子实现 :2402-2436；两处 include 已由 B7 同笔改写为只写文件名、指到同一文件；宏由 user/desktop/native/Makefile:253、:260、:351 的测试目标定义；出厂二进制不含）",
    "tests/ai-runtime/suite/exec_risk_cases.tsv": "R1：门禁工具 tools/audit_capabilities.py:1000 读 tests/exec_risk_cases.tsv——该路径不存在（实际在本路径），read_text 缺文件回空（:780-785），结果记 present=False（:1008-1018），curl 风险证据实为空表",
    "tests/ai-runtime/suite/usage/scenarios.json": "R1：门禁工具 tools/audit_occ_capabilities.py:1094、:1706 按仓相对路径读本文件（读不到时 :1704-1709 吞异常、场景集为空，:1724 据此出报告）",
    "tests/harness/test_occ_database.c": "R4：名为 test_ 实为夹具（user/ai-runtime/observation/Makefile:12 变量名 fixture）；被观测域与桌面域两处共用；B8 迁入 tests/harness（moves-B8.tsv:4）",
    "tests/ai-runtime/suite/test_home.sh": "R4：名为 test_ 实为环境夹具（被 run_all.sh:22 与 suite/Makefile:349 source，不是测试）",
    "tests/ai-runtime/suite/test_trace.c": "tools/check_tree.sh:47 的密钥扫描豁免按路径钉死本文件（其中的键是测试用假值，check_tree.sh:47 自述）；搬动须同一提交改路径，否则 secrets 门转红",
    "tests/ai-runtime/executor/test_sandbox_stubs.c": "孤儿：随 B12 迁入 tests/ai-runtime/executor/（moves-B12.tsv:8）；除 MANIFEST.sha256 外无任何规则或脚本引用；与 tests/ai-runtime/suite/test_sandbox_stubs.c 同名",
}
NOTE_EXTRA = {
    "tests/ai-runtime/suite/ci_matrix.sh": "入口陈旧：:8 默认仓在 $HOME/aikernel-repo-alpha11，:9-10 定位并 cd 到 agent/ai（本树是 user/ai-runtime），:41 的 tests/run_all.sh、:42 的 tests/fuzz_parsers.py 均按旧布局写；仓内无人调用",
    "tests/ai-runtime/suite/Makefile": "test-e2e（:354-355）路径失效：cd .. 后找 tests/test_clarify_e2e.py，即 tests/ai-runtime/tests/，该目录不存在；-I../runtime、-I../local 等指向不存在的目录（:61、:226 等）；TESTS（:26-42）与 run_all.sh 的数组（:26-41）是两份手工清单",
    "tests/ai-runtime/suite/run_all.sh": ":7-8 仓根按 here/../../.. 计算（依赖目录深度 3）；:131 用 $agent/../../user/ai-runtime/context 绕回仓根；:103-107 注明退役 2 个测试（依赖已退役的 ai 二进制），:108 写明保留 test_api_clarify.py",
    "tests/ai-runtime/occ/tests/test_orch.c": "R2：源码里写死相对路径 tests/orch_b2_report.txt（:899、:2507，按 cwd=occ 目录落盘），搬走后该目录不存在；occ/Makefile 有三个目标运行它（test；orch-conc-drill :230-231 带 --conc-drill；orch-drill :237-238 经 orch_drill.sh）",
    "tests/ai-runtime/occ/tests/test_http_headers.c": "只构建不运行：occ/Makefile:168 列入 NET_BINS（规则 :506-507，all 连带构建），但 test 目标的运行清单 :205-218 不含它",
    "tests/ai-runtime/occ/tests/test_catalog.c": "R3：occ/Makefile 的 test 目标不带环境变量运行（:205-218）；tests/Makefile 的 catalog 目标带 OCC_SNAPSHOT 运行（:59-63）",
    "tests/ai-runtime/suite/test_netlink_batch.c": "不在套件 Makefile 的 TESTS 里，套件侧只构建不运行（suite/Makefile:513-515；clean 在 :358 点名）；唯一运行入口是 tests/Makefile 的 ai-runtime 目标（:107 经 make -C 套件构建，:113 以绝对路径在 tests/ 目录运行）",
    "user/desktop/web-demo/static/screenshot.py": "手工：:5 自述用法 python3 tests/screenshot.py [base] [outdir]（写的是旧路径）；需 playwright + chromium 与运行中的桌面 Web（:16-18，默认 http://127.0.0.1:8091）；随 Web 组件包进镜像（tests/packaging/test_desktop_extra_component.py:178 列在包内清单，build/desktop_component_pkg.py:38-46 不排除它）",
    "tests/harness/mock_ollama.py": "手工起服务：python3 mock_ollama.py [port]（:26 自述，默认 11434）；仓内除 tests/ai-runtime/sandbox/build_guest_initramfs.sh:11 的注释外无人调用",
    "tests/ai-runtime/suite/test_netlink_audit.c": "不在套件 Makefile 的 TESTS 里；只由 tests/Makefile 的 ai-runtime 目标就地编译并运行（:108-114）",
    "tests/ai-runtime/suite/test_sysctl_tools.c": "R3：套件 make test 无条件运行（:348-350）；run_all.sh 只在 root 下运行（:87-99，非 root 记 SKIP）",
    "tests/ai-runtime/suite/test_api_clarify_e2e.py": "已退役：run_all.sh:103-104 注明依赖已退役的 ai 二进制；文件仍在库",
    "tests/ai-runtime/suite/test_clarify_gate.py": "已退役：run_all.sh:103-104 注明依赖已退役的 ai 二进制；文件仍在库",
    "tests/ai-runtime/suite/test_clarify_e2e.py": "唯一入口 suite/Makefile:354-355（test-e2e）路径失效，见该 Makefile 的备注",
    "tests/ai-runtime/suite/test_registry_shadow.c": "孤儿：没有构建规则也没有运行入口（不在 suite/Makefile 的 TESTS，无独立规则）；只在 docs/misc/archive/source-cleanup-audit.md:38 被提到",
    "tests/ai-runtime/suite/test_risk_grading.c": "孤儿：没有构建规则也没有运行入口；只在 docs/misc/archive/source-cleanup-audit.md:39 被提到",
    "tests/ai-runtime/suite/test_truncate.c": "孤儿：没有构建规则也没有运行入口；只在 docs/misc/archive/source-cleanup-audit.md:40 被提到",
    "tests/ai-runtime/suite/test_api_act_batch.py": "无任何引用、无入口",
    "tests/ai-runtime/suite/test_gcm.py": "无任何引用、无入口",
    "tests/ai-runtime/suite/test_dataset.py": "无独立入口；被 l1_data_bench.py:26 引用（是否由它带着跑，unsure，未读）",
    "tests/ai-runtime/suite/test_w77_e2e.py": "手工：文件头 :8 给出 python3 tests/test_w77_e2e.py --agent-dir . --out …",
    "tests/console/tui/test_ac_pty.py": "手工：:8 自述 python3 test_ac_pty.py（L1，非 root 可）；不在 tui/Makefile 的 TEST_SRCS（:42-57）",
    "tests/console/tui/test_readtools_pty.py": "手工：:19 自述 python3 test_readtools_pty.py（需已构建 occ 与读工具）；不在 tui/Makefile 的 TEST_SRCS",
    "tools/test_audit_occ_capabilities.py": "无入口；:24 自述的路径 user/ai-runtime/executor/… 已失效（文件现在 tools/）",
    "tests/tools/tests/console-watch-test.sh": "手工：tools/README.md:45-51",
    "tests/ai-runtime/occ/tests/bllm_drill.sh": "手工演练脚本，occ/Makefile 没有对应目标",
    "tests/ai-runtime/occ/tests/bllm_conc_drill.sh": "手工演练脚本，occ/Makefile 没有对应目标",
    "tests/ai-runtime/occ/tests/undo_real_drill.sh": "手工演练脚本，occ/Makefile 没有对应目标",
    "tests/ai-runtime/sandbox/w42-sandbox-live-test.sh": "手工 sudo：:4 自述用法",
    "tests/ai-runtime/sandbox/qemu/w42-qemu-drill.sh": "手工：:5 自述用法；:12 调同目录 w42-build-initramfs.sh",
    "tests/ai-runtime/sandbox/tests/qemu/w64-qemu-drill.sh": "手工：:9 自述用法",
    "tests/ai-runtime/sandbox/tests/qemu/w64-guest-test.sh": "由客户机 /init 执行；w64-qemu-drill.sh:40 带入",
    "tests/ai-runtime/sandbox/tests/userns.sh": "手工：:9-10 自述 make -C user/ai-runtime/sandbox/tests 后 ./userns.sh",
    "tests/input-method/aikime/tests/140/p55it.sh": "140 真机手工脚本（:3-5 自述剧本）",
    "tests/input-method/aikime/tests/140/p55fin.sh": "140 真机手工脚本（:2 自述收官轮）",
    "tests/services/aikctl/tests/test_audit.sh": "手工：:14-16 在 aikctl 目录下 sudo sh 运行（需 root）",
    "tests/services/aikctl/tests/test_console_v9.sh": "手工：:32-35 需 root；:32 用相对路径找 user/console/session",
    "tests/services/aikctl/tests/test_factory_templates.sh": "手工：:12、:40；是否需 root unsure（只读了头两屏）",
    "tests/services/aikctl/tests/test_policy.sh": "手工：:6、:15 需 root",
    "tests/services/aikctl/tests/test_quota.sh": "手工：:14；:52 有 SKIP 分支",
    "tests/services/aikctl/tests/test_session.sh": "手工：:12",
    "tests/services/aikctl/tests/test_store_ensure_dir.sh": "手工：:21 自述 sh user/services/aikctl/tests/test_store_ensure_dir.sh",
    "tests/services/aikctl/tests/test_user.sh": "手工：:6、:24 需 root",
    "tests/sme/service/tests/bench_coldstart.py": "手工：:45-47 自述用法",
    "tests/sme/service/tests/bench_phases.py": "手工：无入口（unsure，未读用法段）",
    "tests/sme/service/tests/test_factory_config.py": "手工：:41-43 自述用法",
}
DEBT_NOTE = {  # tools/check_tree_debt_baseline.txt 按路径登记了硬编码地址命中数的测试文件: 行号
               # （行号按 B10 同笔换键后的基线排布：sandbox 4 键迁到 tests/ 段首 65-68、
               #   suite 5 行顺移 69-73；依据 moves-B10.tsv 与 gov07-10 报告的对账行）
    "kernel/framework/test/perf/k10_matrix.py": 62, "kernel/framework/test/perf/k11_golden.py": 63,
    "kernel/framework/test/perf/k9_perf.py": 64, "tests/ai-runtime/suite/test_desktop_tools.c": 69,
    "tests/ai-runtime/suite/test_range.c": 70, "tests/ai-runtime/suite/usage/README.md": 71,
    "tests/ai-runtime/suite/usage/run_usage.py": 72, "tests/ai-runtime/suite/usage/workday_session.py": 73,
    "tests/ai-runtime/sandbox/qemu/w42-build-initramfs.sh": 65,
    "tests/ai-runtime/sandbox/qemu/w42-qemu-drill.sh": 66,
    "tests/ai-runtime/sandbox/tests/qemu/w64-qemu-drill.sh": 67,
    "tests/ai-runtime/sandbox/w42-sandbox-live-test.sh": 68,
}
R3_OVERRIDE = {  # 多入口且方式不同的逐件说明（自动判定只认「同法」一种）
    "tests/ai-runtime/suite/test_sysctl_tools.c": "R3(多入口: 套件 make test 无条件、run_all.sh 仅 root)",
}
NEEDS = [  # 机器与环境要求（按路径前缀，均带 文件:行）
    ("tests/ai-runtime/suite/", "需: Linux 构建机、项目夹具数据与仓内构建出的产品二进制（tests/README.md:11）"),
    ("tests/desktop/native/", "需: BUILD_DIR 指到源码树外、FreeType 与 libpng（user/desktop/native/Makefile:7-12）；像素类另需字体、预览二进制、aik-occ-watch 与 test_occ_database（tests/README.md:13，user/desktop/native/Makefile:413-418）"),
    ("tests/console/tui/", "需: Linux 伪终端与已构建的 occ（tests/README.md:12；user/console/tui/Makefile:18 的 OCC_DIR）"),
    ("tests/ai-runtime/occ/tests/", "需: Linux 伪终端、测试专用用户与状态夹具、已构建的 occ（tests/README.md:12）"),
    ("tests/services/aikctl/tests/", "需: root（多数脚本自述，行号见 note）；对 aikctl 二进制从哪来没有逐个核对（unsure）"),
    ("tests/ai-runtime/sandbox/", "需: 沙箱台架通常需 root（tests/ai-runtime/sandbox/tests/Makefile:6-7 自述 check 需 root、非 root 只跑 CLI 子集；行号取搬前原文）；QEMU 各脚本另需内核与 initramfs 台架；手工脚本是否需 root 以各自 note 为准"),
    ("tests/input-method/aikime/tests/", "需: 真机台架与 RIME 数据（user/input-method/aikime/Makefile:28-29 的 AIK_IME_DATA）"),
    ("tests/packaging/", "需: Linux 构建机与合成 factory 目录（tests/README.md:15）；edition_acceptance.py 另需 QEMU 台架并独占（:16）"),
    ("tests/desktop/web-demo/tests/", "需: 隔离 HOME，不碰真实 ~/.occ（tests/Makefile:72-73 注释）"),
    ("tests/console/", "需: Linux 构建机（tests/Makefile:15-26 的 console 目标）"),
]
SUBJECT_EXACT = {  # 基础设施与构建入口的被测对象
    "tests/Makefile": "tests/ 下各域测试的聚合入口（转发各模块 make test，另就地编译 api-act、netlink 两件）",
    "tests/README.md": "测试总说明（跑法与机器要求，README.md:9-18 的表）",
    "tests/catalog.tsv": "测试清单（域、路径、件数、kind）；tests/Makefile:12-13 的 inventory 目标打印它",
    "tests/ai-runtime/suite/run_all.sh": "AI 运行时套件的非 root 单元测试与各产品件台架（文件头 :2-4 自述）",
    "tests/ai-runtime/suite/ci_matrix.sh": "旧 CI 矩阵：occ、aistreamd、aipd 的 test 加 run_all 与 fuzz（:36-42）",
    "tests/ai-runtime/suite/tls_certs_regen.sh": "test_tls_srv 编译时用的测试证书生成器（.gitignore:143-144 自述；生成物不入库）",
    "tests/harness/mock_ollama.py": "E2E 用的确定性 mock 推理服务（文件头 :4 自述）",
    "tests/ai-runtime/executor/test_sandbox_stubs.c": "与 tests/ai-runtime/suite/test_sandbox_stubs.c 同名的桩；无任何规则链接它",
}
CHECK_HINT = {  # 静态检查点一个都没数到的程序：数法不适用的原因（unsure）
}
BIN_HOME = {  # 程序名 → 构建它的源码（Python/Shell 测试按文件里出现的程序名归属）
    "occ": "user/ai-runtime/occ", "aipd": "user/services/aipd", "aikctl": "user/services/aikctl",
    "aistreamd": "user/services/event-stream", "aik-pqdump": "user/services/event-stream",
    "aik-sandbox": "user/ai-runtime/sandbox", "aik-compat": "user/ai-runtime/executor",
    "aik-gcm": "user/ai-runtime/executor", "autocondensed": "user/ai-runtime/context",
    "autocondense-mcp": "user/ai-runtime/context", "autocondense-hook": "user/ai-runtime/context",
    "smehttp": "user/sme/service", "aikd": "user/sme/service", "aik-tls-gateway": "user/services/tls-gateway",
    "aikernel-api": "user/services/api", "aik-auditd": "user/services/aik-auditd",
    "aik-seat-display": "user/console/session", "aik-greeter": "user/console/greeter",
    "aik-ime": "user/input-method/aikime", "desktopd": "user/desktop/web-demo",
    "aik-desktop-graphics": "user/desktop/native", "aik-occ-watch": "user/ai-runtime/observation",
    "audit_occ_capabilities": "tools/audit_occ_capabilities.py", "console-watch.sh": "tools/console-watch.sh",
    "i18n_check_desktop": "build/i18n/i18n_check_desktop.py", "gen_desktop_lang": "build/i18n/gen_desktop_lang.py",
    "check_tree.sh": "tools/check_tree.sh", "audit_capabilities": "tools/audit_capabilities.py",
    "factory_manifest": "packaging/factory/factory_manifest.py", "release_history": "packaging/factory/release_history.py",
    "desktop_component_pkg": "build/desktop_component_pkg.py", "factory_service_wants": "build/factory_service_wants.py",
    "aik-install-plan": "packaging/initramfs/aik-install-plan.sh", "aik-install-exec": "packaging/initramfs/aik-install-exec.sh",
    "aik-install-rescue": "packaging/initramfs/aik-install-rescue.sh", "aik-user-store-init": "factory/usr/local/sbin/aik-user-store-init",
}
SUBJECT_BY_DIR = [  # 自动识别不出时的目录级兜底（明标「按目录归属」）
    ("tests/packaging/", "packaging/、factory/"),
    ("tests/desktop/native/", "user/desktop/native × user/ai-runtime/observation（预览与席位台架）"),
    ("tests/desktop/web-demo/tests/", "user/desktop/web-demo（desktopd 席位台架）"),
    ("tests/console/tui/", "user/console/tui × user/ai-runtime/occ（pty 级）"),
    ("tests/console/", "user/console（greeter、seat-display）"),
    ("tests/ai-runtime/suite/usage/", "装机 VM 上的 usage 场景评测"),
    ("tests/ai-runtime/suite/", "user/ai-runtime（跨模块台架）"),
    ("tests/api/", "user/services/api"),
    ("tests/harness/", "跨域观测夹具与 E2E mock 推理服务（B8、B12 落位）"),
    ("tests/ai-runtime/context/", "user/ai-runtime/context（autocondense）"),
    ("tests/services/aikctl/tests/", "user/services/aikctl"),
    ("tests/services/event-stream/tests/", "user/services/event-stream"),
    ("tests/services/tls-gateway/tests/", "user/services/tls-gateway"),
    ("tests/services/aipd/tests/", "user/services/aipd"),
    ("tests/services/api/tests/", "user/services/api"),
    ("tests/ai-runtime/occ/tests/", "user/ai-runtime/occ"),
    ("tests/ai-runtime/sandbox/", "user/ai-runtime/sandbox（aik-sandbox 与 QEMU 台架）"),
    ("tests/ai-runtime/executor/", "user/ai-runtime/executor"),
    ("tests/input-method/aikime/tests/", "user/input-method/aikime"),
    ("tests/shared/storage/tests/", "user/shared/storage"),
    ("tests/shared/lang/tests/", "user/shared/lang"),
    ("tests/sme/config/tests/", "user/sme/config"),
    ("tests/sme/engine/tests/", "user/sme/engine"),
    ("tests/sme/retrieval/tests/", "user/sme/retrieval"),
    ("tests/sme/service/tests/", "user/sme/service"),
    ("tests/sme/space/tests/", "user/sme/space"),
    ("kernel/framework/test/", "kernel/framework"),
    ("tests/build/i18n/", "build/i18n（桌面语言包生成与校验）"),
    ("tools/", "tools/（控制台监视与能力审计工具）"),
    ("user/desktop/web-demo/static/", "桌面 Web（web-demo）首屏截图"),
]
EXTRA_SCAN = {  # 基础设施三件：文件名太通用，按这些正则另扫
    "tests/Makefile": r"make -C tests\b|tests/Makefile",
    "tests/README.md": r"tests/README\.md",
    "tests/catalog.tsv": r"catalog\.tsv",
}


def clean(v):
    return re.sub(r"[\t\r\n]+", " ", str(v)).strip()


def strip_user(x):
    return x[5:] if x.startswith("user/") else x


def run_git(root, *args):
    p = subprocess.run(["git", "-C", root] + list(args), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise SystemExit("git %s 失败: %s" % (" ".join(args), p.stderr.decode("utf-8", "replace")))
    return p.stdout.decode("utf-8", "replace")


def norm(d, x):
    if x.startswith("/"):
        # 解析器把 $(abspath …) 记成以 / 开头的仓内路径；系统绝对路径同样降为相对形，不会命中入库文件
        return posixpath.normpath(x)[1:] or "/"
    return posixpath.normpath(posixpath.join(d, x)) if d else posixpath.normpath(x)


def b_of(p):
    return posixpath.basename(p)


def stem_of(p):
    return posixpath.splitext(b_of(p))[0]


def has_test_component(p):
    return any("test" in c.lower() and not re.search(r"latest|attest|contest|testament", c, re.I) for c in p.split("/"))


def patsub(pat, repl, x):
    if "%" in pat:
        pre, _, suf = pat.partition("%")
        m = re.compile("^" + re.escape(pre) + "(.*)" + re.escape(suf) + "$").match(x)
        return (repl.replace("%", m.group(1)) if "%" in repl else repl) if m else x
    return x[:len(x) - len(pat)] + repl if x.endswith(pat) else x


def split_args(s):
    args, depth, cur = [], 0, []
    for ch in s:
        if ch in "({":
            depth += 1
        elif ch in ")}":
            depth = max(0, depth - 1)
        elif ch == "," and depth == 0:
            args.append("".join(cur))
            cur = []
            continue
        cur.append(ch)
    args.append("".join(cur))
    return args


def split_rule(s):
    depth, i, n = 0, 0, len(s)
    while i < n:
        c = s[i]
        if c == "$" and i + 1 < n and s[i + 1] in "({":
            depth += 1
            i += 2
            continue
        if depth and c in ")}":
            depth -= 1
        elif depth == 0 and c == ":":
            if i + 1 < n and s[i + 1] == "=":
                return None
            return s[:i], s[i + 1:]
        i += 1
    return None


# ---------------------------------------------------------------------------
# 四、只读源码仓（git 对象库）
# ---------------------------------------------------------------------------
class Repo:
    """只经 git 对象库读取（<提交>:<路径>），不看工作区：基准提交由 --rev 钉死。"""

    def __init__(self, root, rev):
        self.root, self.rev = root, rev
        self.files, self.modes, self._text = [], {}, {}
        for ent in run_git(root, "ls-tree", "-r", "-z", rev).split("\0"):
            if ent:
                meta, path = ent.split("\t", 1)
                mode, typ, sha = meta.split()
                if typ == "blob":
                    self.files.append(path)
                    self.modes[path] = mode
        self.set = set(self.files)

    def load(self, paths):
        todo = [p for p in paths if p not in self._text]
        if not todo:
            return
        proc = subprocess.Popen(["git", "-C", self.root, "cat-file", "--batch"],
                                stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)

        def feed():
            try:
                for q in todo:
                    proc.stdin.write(("%s:%s\n" % (self.rev, q)).encode("utf-8"))
                proc.stdin.close()
            except OSError:
                pass

        threading.Thread(target=feed, daemon=True).start()
        out = proc.stdout
        for q in todo:
            parts = out.readline().split()
            if len(parts) < 3 or parts[1] == b"missing":
                self._text[q] = ""
                continue
            size = int(parts[2])
            data = out.read(size)
            out.read(1)
            self._text[q] = "" if b"\0" in data[:8192] else data.decode("utf-8", "replace")
        proc.wait()

    def is_text(self, p):
        if p not in self._text:
            self.load([p])
        return bool(self._text[p])

    def text(self, p):
        if p not in self._text:
            self.load([p])
        return self._text[p]

    def glob(self, pattern):
        rx = re.compile("^" + "".join("[^/]*" if c == "*" else "[^/]" if c == "?" else re.escape(c)
                                      for c in pattern) + "$")
        return [f for f in self.files if rx.match(f)]


# ---------------------------------------------------------------------------
# 五、Makefile 子集解析
# ---------------------------------------------------------------------------
FUNCS = set(("wildcard addprefix addsuffix notdir dir basename suffix filter filter-out sort strip subst "
             "patsubst foreach abspath realpath firstword lastword word words shell call origin if or and join "
             "findstring error warning info").split())
SINGLE = {"@": "@TARGET@", "<": "@FIRST@", "^": "@ALL@", "?": "@NEWER@", "*": "@STEM@"}


class Makefile:
    """变量、条件、规则、配方（展开后缓存）。"""

    def __init__(self, repo, path):
        self.repo, self.path = repo, path
        self.dir = posixpath.dirname(path)
        self.vars, self.rules, self.phony, self.wild = OrderedDict(), [], set(), []
        self._local, self.err, self.default = [], None, None
        try:
            self.parse()
        except Exception as e:
            self.err = "%s: %s" % (type(e).__name__, e)

    def assign(self, name, op, val):
        if op == "+=":
            self.vars.setdefault(name, []).append(val)
        elif op == "?=":
            self.vars.setdefault(name, [val])
        else:
            self.vars[name] = [val]
        if name == ".DEFAULT_GOAL":
            self.default = val.strip()

    def cond_val(self, kw, rest):
        if kw in ("ifdef", "ifndef"):
            name = rest.strip().split()[0] if rest.strip() else ""
            v = name in self.vars and any(x.strip() for x in self.vars[name])
            return (not v) if kw == "ifndef" else v
        m = re.match(r"^\((.*)\)\s*$", rest, re.S)
        if m:
            parts = split_args(m.group(1))
            a = self.expand(parts[0]).strip() if parts else ""
            b = self.expand(parts[1]).strip() if len(parts) > 1 else ""
        else:
            q = re.findall(r'"([^"]*)"|\'([^\']*)\'', rest)
            if len(q) >= 2:
                a, b = q[0][0] or q[0][1], q[1][0] or q[1][1]
            else:
                parts = rest.split(None, 1)
                a = self.expand(parts[0]).strip() if parts else ""
                b = self.expand(parts[1]).strip() if len(parts) > 1 else ""
        return (a == b) if kw == "ifeq" else (a != b)

    def parse(self):
        lines = self.repo.text(self.path).replace("\r\n", "\n").split("\n")
        i, n, cur, cond = 0, len(lines), None, []

        def active():
            return all(c[2] for c in cond)

        while i < n:
            raw = lines[i]
            start = i + 1
            line = raw
            segs = [(start, raw)]
            while line.rstrip().endswith("\\") and not line.rstrip().endswith("\\\\") and i + 1 < n:
                i += 1
                segs.append((i + 1, lines[i]))
                line = line.rstrip()[:-1] + " " + lines[i].strip()
            i += 1
            s = line.strip()
            if raw.startswith("\t"):
                if active() and cur is not None and s and not s.startswith("#"):
                    cur["recipe"].append((start, line[1:].rstrip()))  # 合并后的逻辑行
                    sm, off = [], 0
                    for k, (pl, tx) in enumerate(segs):  # 逻辑行上的偏移 → 物理行号
                        tk = tx.rstrip()[:-1] if k == 0 else tx.strip()
                        off += len(tk[1:] if k == 0 and tk.startswith("\t") else tk)
                        sm.append((off, pl))
                        off += 1
                    cur.setdefault("segmap", {})[start] = sm
                continue
            if not s or s.startswith("#"):
                continue
            m = re.match(r"^(ifdef|ifndef|ifeq|ifneq|else|endif)\b(.*)$", s)
            if m:
                kw, rest = m.group(1), m.group(2).strip()
                if kw == "endif":
                    if cond:
                        cond.pop()
                elif kw == "else":
                    if cond:
                        c = cond[-1]
                        if c[1] or not c[0]:
                            c[2] = False
                        else:
                            c[2], c[1] = True, True
                else:
                    parent = active()
                    v = self.cond_val(kw, rest)
                    cond.append([parent, v, parent and v])
                continue
            if not active():
                continue
            if re.match(r"^-?(include|sinclude)\b", s):
                continue
            if re.match(r"^(export|unexport|vpath)\b", s) and not re.match(
                    r"^(export|override)\s+[A-Za-z_.][A-Za-z0-9_.]*\s*[:+?]?=", s):
                continue
            if self.path.startswith("kernel/") and re.match(r"^obj(-[ym])?(-\$\([A-Za-z0-9_]+\))?\s*\+=", s):
                cur = {"line": start, "traw": s.split("+=", 1)[1], "praw": "", "recipe": [], "pat": None, "kbuild": True}
                self.rules.append(cur)
                continue
            m = re.match(r"^(export|override)?\s*([A-Za-z_.][A-Za-z0-9_.]*)\s*(::=|:=|\+=|\?=|=)\s*(.*)$", s)
            if m:
                self.assign(m.group(2), m.group(3), m.group(4))
                if "wildcard" in m.group(4):
                    self.wild.append((start, m.group(4)))
                cur = None
                continue
            sp = split_rule(s)
            if sp is None:
                continue
            lhs, rhs = sp
            if re.match(r"^[A-Za-z_][A-Za-z0-9_]*\s*[+?]?=", rhs.strip()):
                continue  # 目标专属变量
            if lhs.strip() == ".PHONY":
                self.phony.update(self.expand(rhs).split())
                continue
            pat, rest = None, rhs.strip()
            sp2 = split_rule(rest)
            if sp2 is not None:
                pat, rest = sp2[0].strip(), sp2[1]
            cur = {"line": start, "traw": lhs, "praw": rest, "recipe": [], "pat": pat, "kbuild": False}
            self.rules.append(cur)

    def expand(self, s, depth=0):
        if depth > 60 or "$" not in s:
            return s
        out, i, n = [], 0, len(s)
        while i < n:
            c = s[i]
            if c != "$":
                out.append(c)
                i += 1
                continue
            if i + 1 >= n:
                out.append(c)
                break
            d = s[i + 1]
            if d == "$":
                out.append("$")
                i += 2
            elif d in "({":
                close = ")" if d == "(" else "}"
                j, dep = i + 2, 1
                while j < n and dep:
                    if s[j] == d:
                        dep += 1
                    elif s[j] == close:
                        dep -= 1
                    j += 1
                out.append(self.eval(s[i + 2:j - 1], depth))
                i = j
            else:
                out.append(SINGLE.get(d, "$" + d))
                i += 2
        return "".join(out)

    def eval(self, inner, depth):
        m = re.match(r"^([a-zA-Z][a-zA-Z-]*)[ \t](.*)$", inner, re.S)
        if m and m.group(1) in FUNCS:
            return self.fn(m.group(1), [self.expand(a, depth + 1).strip() for a in split_args(m.group(2))], depth)
        name = inner.strip()
        if ":" in name and "=" in name.split(":", 1)[1]:
            vname, tail = name.split(":", 1)
            if re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", vname) and "=" in tail:
                pat, repl = tail.split("=", 1)
                return " ".join(patsub(pat, repl, x) for x in self.var(vname, depth).split())
        return self.var(name, depth)

    def var(self, name, depth):
        for loc in reversed(self._local):
            if name in loc:
                return loc[name]
        if name in self.vars:
            return " ".join(self.expand(v, depth + 1) for v in self.vars[name])
        if name == "CURDIR":
            return self.dir or "."
        return "{" + name + "}"

    def fn(self, fn, A, depth):
        L = " ".join(A).split()
        if fn == "wildcard":
            out = []
            for pat in L:
                pat = pat.strip("\"'")
                if "{" in pat or "$" in pat:
                    continue
                for rel in sorted(self.repo.glob(norm(self.dir, pat))):
                    out.append(posixpath.relpath(rel, self.dir) if self.dir else rel)  # 按 makefile 所在目录计
            return " ".join(out)
        if fn == "addprefix":
            return " ".join(A[0] + x for x in " ".join(A[1:]).split())
        if fn == "addsuffix":
            return " ".join(x + A[0] for x in " ".join(A[1:]).split())
        if fn == "notdir":
            return " ".join(b_of(x) for x in L)
        if fn == "dir":
            return " ".join(posixpath.dirname(x) + "/" for x in L)
        if fn == "basename":
            return " ".join(posixpath.splitext(x)[0] for x in L)
        if fn == "suffix":
            return " ".join(posixpath.splitext(x)[1] for x in L)
        if fn in ("filter", "filter-out"):
            keep = fn == "filter"
            return " ".join(x for x in " ".join(A[1:]).split()
                            if any(fnmatch.fnmatchcase(x, p) for p in A[0].split()) == keep)
        if fn == "sort":
            return " ".join(sorted(set(L)))
        if fn == "strip":
            return " ".join(A[0].split()) if A else ""
        if fn == "subst":
            return (A[2] if len(A) > 2 else "").replace(A[0], A[1] if len(A) > 1 else "")
        if fn == "patsubst":
            return " ".join(patsub(A[0], A[1] if len(A) > 1 else "", x) for x in " ".join(A[2:]).split())
        if fn == "foreach" and len(A) >= 3:
            out = []
            for x in A[1].split():
                self._local.append({A[0]: x})
                out.append(self.expand(A[2], depth + 1))
                self._local.pop()
            return " ".join(out)
        if fn in ("abspath", "realpath"):
            return " ".join(x if ("{" in x or "$" in x or x.startswith("/")) else "/" + norm(self.dir, x) for x in L)
        if fn == "firstword":
            return L[0] if L else ""
        if fn == "lastword":
            return L[-1] if L else ""
        if fn == "words":
            return str(len(L))
        if fn == "origin":
            return "undefined" if not A or A[0] not in self.vars else "file"
        if fn == "if":
            return (A[1] if len(A) > 1 else "") if (A and A[0].strip()) else (A[2] if len(A) > 2 else "")
        if fn == "or":
            return next((x for x in A if x.strip()), "")
        if fn == "and":
            return A[-1] if A and all(x.strip() for x in A) else ""
        if fn == "findstring":
            return A[0] if len(A) > 1 and A[0] in A[1] else ""
        return ""  # shell / call / error / warning / info / join / word

    def parts(self, r):
        if "cache" not in r:
            r["cache"] = (self.expand(r["traw"]).split(), self.expand(r["praw"]).split(),
                          [(ln, self.expand(tx)) for ln, tx in r["recipe"]])
        return r["cache"]


# ---------------------------------------------------------------------------
# 六、Makefile 引用分析
# ---------------------------------------------------------------------------
def c_unique(stem_files, st, prefer_c):
    """词干 → 唯一文件；同名多件且 prefer_c 时，只有一件 C 源才算唯一。"""
    c = stem_files.get(st, [])
    if len(c) > 1 and prefer_c:
        cc = [x for x in c if posixpath.splitext(x)[1] in (".c", ".cpp")]
        return cc[0] if len(cc) == 1 else None
    return c[0] if len(c) == 1 else None


def resolve(mk, tok, tset, stem_files):
    """把 Makefile 里的一个词解析到测试文件。返回 (方式, 文件)；方式 ∈ path/stem/var/''。"""
    t = tok.strip("\"'").rstrip(";,)|&")
    if not t:
        return "", None
    ext_t = posixpath.splitext(b_of(t))[1]
    st = posixpath.splitext(b_of(t))[0]
    if "{" in t or "$" in t or "@" in t:  # 目标路径带变量（如 {BUILD_DIR}/test_x）
        if ext_t in (".o", ".d") and posixpath.splitext(c_unique(stem_files, st, False) or "")[1] not in (".c", ".cpp", ".cc"):
            return "", None  # {OBJ_DIR}/x/catalog.o 一类目标文件：只认由测试 C 源编出的
        c = c_unique(stem_files, st, ext_t == "")
        return ("var", c) if c else ("", None)
    q = norm(mk.dir, t)
    if q in tset:
        return "path", q
    cands = stem_files.get(st, [])
    bare = posixpath.dirname(t) in ("", ".")
    if ext_t == "" and (not bare or ("_" in st and st not in KEYWORDS)):
        c = c_unique(stem_files, st, True)  # 二进制/目标名：词干唯一，或同名多件里只有一件 C 源
        if c:
            return "stem", c
    elif ext_t and len(cands) == 1 and ext_t in (".o", ".d") \
            and posixpath.splitext(cands[0])[1] in (".c", ".cpp", ".cc"):
        return "stem", cands[0]  # 如 x.o 对 x.c：只认 C 源，免得 catalog.o 配到 catalog.tsv
    c = [x for x in cands
         if posixpath.dirname(q) == posixpath.dirname(x)
         or (bare and (posixpath.dirname(x) == mk.dir or posixpath.dirname(x).startswith(mk.dir + "/")))]
    return ("stem", c[0]) if len(c) == 1 else ("", None)


def role_for(tok, F, where):
    e = posixpath.splitext(b_of(tok))[1]
    if where == "target":
        return "b"
    if e == "":
        return "d" if where == "prereq" else "r"  # 列为前置≠被运行
    if e != posixpath.splitext(F)[1]:
        return "b"
    if where == "prereq":
        return "b" if e in (".c", ".cpp") else "d"
    return "r" if e in (".py", ".sh") else ("b" if e in (".c", ".cpp", ".h") else "u")


def match_pattern(mk, tok, paths):
    pre, _, suf = tok.partition("%")
    if not posixpath.dirname(pre):
        return []
    base = norm(mk.dir, pre)
    if pre.endswith("/"):
        base += "/"
    d = posixpath.dirname(base)
    rx = re.compile("^" + re.escape(base) + "(.+)" + re.escape(suf) + "$")
    return [F for F in paths if F.startswith(d + "/") and rx.match(F)]


def entrylike(mk, name):
    if mk.path == TESTS_MF:
        return True  # tests/Makefile 的每个目标都是一个测试入口（console、desktop、ai-runtime 等）
    return name in mk.phony or bool(re.match(r"^(test|check|catalog|inventory|p-smoke|orch-|demo|asan)", name)) \
        or name.endswith("-drill")


SUBMAKE_RE = re.compile(r"\{MAKE\}\s+-C\s+\"?([^\s\";|&]+)\"?\s*([^;|&]*)")


def analyze_makefiles(repo, paths, makefiles, stem_files):
    tset = set(paths)
    R = {"mk_refs": defaultdict(list), "rule_deps": {}, "submakes": defaultdict(list),
         "entries": defaultdict(set), "entry_line": {}, "by_all": set(), "errs": [],
         "rel": set(), "targets": defaultdict(set), "rule_of_line": {}, "rule_target": {}}
    for mp, mk in makefiles.items():
        if mk.err:
            R["errs"].append("%s（%s）" % (mp, mk.err))
            continue
        by_prereq, pre_res = defaultdict(list), defaultdict(list)
        hits = defaultdict(list)  # F -> [(行, 角色, 标记, 规则)]
        for r in mk.rules:
            R["rule_of_line"][(mp, r["line"])] = r["line"]
            try:
                tg, pq, rc = mk.parts(r)
            except Exception as e:
                R["errs"].append("%s:%d（%s）" % (mp, r["line"], e))
                continue
            R["rule_target"][(mp, r["line"])] = tg[0] if tg else ""
            is_clean = any("clean" in x for x in tg)
            deps = R["rule_deps"].setdefault((mp, r["line"]), set())
            rel = "../" in r["traw"] or "../" in r["praw"]

            def add_dep(tok):
                t = tok.strip("\"'").rstrip(";,)|&")
                if "$" in t or "{" in t:
                    return
                q = norm(mk.dir, t)
                if q in repo.set and q not in tset and posixpath.splitext(q)[1] in SRC_EXTS:
                    deps.add(q)

            def take(tok, where, line, wild=False):
                t = tok.strip("\"'").rstrip(";,)|&")
                if "%" in t:
                    for F in match_pattern(mk, t, paths):
                        hits[F].append((line, "b", "p", r))
                    return
                k, v = resolve(mk, t, tset, stem_files)
                if k:
                    hits[v].append((line, "b" if where == "target" else role_for(t, v, where),
                                    "w" if wild else "", r))
                    if rel:
                        R["rel"].add((mp, line))
                add_dep(tok)
                if where == "prereq" and k != "var" and "%" not in t:
                    by_prereq[t].append(r)
                    if k and not any(p is r for p in pre_res[v]):
                        pre_res[v].append(r)

            for tok in tg:
                take(tok, "target", r["line"], r.get("wild", False))
            pre_list = list(pq)
            if r["pat"] and "%" in r["pat"]:  # 静态模式规则：目标词干代入前置里的 %
                rx = re.compile("^" + re.escape(r["pat"].replace("%", "\x00")).replace("\x00", "(.+)") + "$")
                for tok in tg:
                    m = rx.match(tok)
                    if m:
                        for pre in pq:
                            if "%" in pre:
                                pre_list.append(pre.replace("%", m.group(1)))
            for tok in pre_list:
                take(tok, "prereq", r["line"], r.get("wild", False))
            rawmap = dict(r["recipe"])
            for ln, tx in rc:
                sm = r.get("segmap", {}).get(ln)
                R["rule_of_line"][(mp, ln)] = r["line"]  # 配方行 → 规则首行
                echo_line = bool(re.match(r"^@?-?\s*(echo|printf)\b", tx))  # 回显文字里出现的名字不算调用
                for mt in re.finditer(r"\S+", tx):
                    tok = mt.group(0)
                    pl = ln
                    if sm:  # 续行合并过的逻辑行：定位到词所在的物理行
                        pl = next((p2 for end, p2 in sm if mt.start() < end), ln)
                        R["rule_of_line"][(mp, pl)] = r["line"]
                    if "$" in tok or echo_line:
                        continue
                    t = tok.strip("\"'").rstrip(";,)|&")
                    k, v = resolve(mk, t, tset, stem_files)
                    if k:
                        role = role_for(t, v, "recipe")
                        if role == "r" and is_clean:
                            role = "x"  # clean 规则里的 rm -f 点名，不是运行
                        hits[v].append((pl, role, "w" if "wildcard" in rawmap.get(ln, "") else "", r))
                        if rel:
                            R["rel"].add((mp, pl))
                    add_dep(tok)
                m = SUBMAKE_RE.search(tx)
                if m and "$" not in m.group(1) and "{" not in m.group(1):
                    tl = [x.strip("\"'") for x in m.group(2).split()
                          if not x.startswith("-") and "=" not in x and "$" not in x and "{" not in x]
                    R["submakes"][(mp, tg[0] if tg else "")].append((norm(mk.dir, m.group(1)), tl, ln))
        for wln, wraw in mk.wild:  # 通配赋值行展开后逐词对（R5）
            try:
                for tok in mk.expand(wraw).split():
                    k, v = resolve(mk, tok, tset, stem_files)
                    if k and (mp, wln, "b", "w") not in R["mk_refs"][v]:
                        R["mk_refs"][v].append((mp, wln, "b", "w"))
            except Exception as e:
                R["errs"].append("%s:%d（wildcard：%s）" % (mp, wln, e))
        demanded = {F for F, hs in hits.items() if any(h[2] != "p" for h in hs)}
        for F, hs in hits.items():
            keep = [h for h in hs if not (h[2] == "p" and F not in demanded)]
            for line, role, flag, r in keep:
                R["mk_refs"][F].append((mp, line, role, flag))
                if role == "b":
                    try:
                        tg = mk.parts(r)[0]
                        same = [x for x in tg if stem_of(x) == stem_of(F)]
                        R["targets"][F].update((mp, x) for x in (same or tg) if "%" not in x and x not in mk.phony)
                    except Exception:
                        pass
            for line, role, flag, r in keep:  # 向上只追「是否被 all 连带构建」
                if role != "b":
                    continue
                stack, seen = [(r, F)], set()
                while stack:
                    cur, f = stack.pop()
                    if (id(cur), f) in seen:
                        continue
                    seen.add((id(cur), f))
                    try:
                        ct = mk.parts(cur)[0]
                    except Exception:
                        continue
                    if not ct:
                        continue
                    T = ct[0]
                    if T == "all":
                        R["by_all"].add(F)
                    if "%" in T:
                        stack.extend((p, f) for p in pre_res.get(f, []) if p is not cur)
                    else:
                        stack.extend((p, f) for p in by_prereq.get(T, []))
            for line, role, flag, r in keep:  # 运行入口：配方里按名字调用的规则
                if role != "r":
                    continue
                try:
                    ct = mk.parts(r)[0]
                except Exception:
                    continue
                if ct and "%" not in ct[0] and ct[0] not in ("all", "clean") and entrylike(mk, ct[0]) \
                        and posixpath.splitext(ct[0])[1] not in (".h", ".c", ".o", ".a", ".d", ".pyc", ".json", ".tsv", ".txt",
                                                                   ".pem", ".key", ".crt"):
                    R["entries"][F].add((mp, ct[0]))
                    R["entry_line"].setdefault((mp, ct[0]), r["line"])
    top = makefiles.get(TOP_MF)
    if top is not None and not top.err:
        for tok in " ".join(top.vars.get("MEM_GATES", [])).split():
            if ":" in tok:
                R["submakes"][(TOP_MF, "test")].append((tok.split(":", 1)[1], ["test"], 148))
    return R


# ---------------------------------------------------------------------------
# 七、全文扫描、类型、去向
# ---------------------------------------------------------------------------
TOKEN_RE = re.compile(r"[A-Za-z0-9_][A-Za-z0-9_.\-/]*")
MAIN_RE = re.compile(r"\bint\s*main\s*\(|^main\s*\(", re.M)
INC_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)
SEG = {"check", "ck", "ok", "expect", "assert", "require", "verify", "must"}
SEG_C = SEG | {"fail"}  # C：失败报告处也计一个检查点（ac_fail、FAIL 宏）
SEG_SH = SEG | {"bad"}
C_FAILPRINT = re.compile(r"\b(?:printf|puts|fprintf)\s*\(\s*(?:stderr\s*,\s*)?\"(?:FAIL|MISMATCH|ERROR)")
C_CALL = re.compile(r"(?<![A-Za-z0-9_])([A-Za-z_][A-Za-z0-9_]*)\s*\(")
PY_HELPER = re.compile(r"(?<![\w.])([a-z_][a-z0-9_]*)\s*\(")
PY_ASSERT_M = re.compile(r"\.\s*assert[A-Z]\w*\s*\(")
PY_DEF_TEST = re.compile(r"^[ \t]*(?:async[ \t]+)?def[ \t]+test_\w+", re.M)
PY_ASSERT = re.compile(r"(?<![\w.])assert[ \t]")
KUNIT = re.compile(r"\bKUNIT_(?:CASE|EXPECT_\w+|ASSERT_\w+)[ \t]*\(")
SH_DEF = re.compile(r"^[ \t]*(?:function[ \t]+)?([a-z_][a-z0-9_]*)[ \t]*\(\)[ \t]*\{?", re.M)


def is_chk(name, segs=SEG):
    low = name.lower()
    return bool(set(low.split("_")) & segs) or low.startswith(("expect", "assert", "check", "verify", "require"))


def rule_of(p, text):
    """静态检查点的数法代号：c、kunit、py、sh。只看扩展名和内容、不看路径，归位前后不变。"""
    ext = posixpath.splitext(p)[1]
    if ext in (".c", ".cpp"):
        return "kunit" if "kunit_test_suite(" in text else "c"
    return {".py": "py", ".sh": "sh"}.get(ext, "")


def static_checks(text, rule):
    """静态检查点数（近似数法，归位前后只做同口径对比）：
    c = 名字含 check/ck/ok/expect/assert/require/verify/fail 段的宏或函数调用处，加 printf 里的 FAIL/MISMATCH/ERROR 报告处；
    kunit = KUNIT_CASE、KUNIT_EXPECT_*、KUNIT_ASSERT_* 调用处；
    py = def test_ + assert 语句 + .assertXxx( 方法 + 名字含上述段（不含 fail）的裸函数调用；
    sh = 脚本自定义的断言类函数（含 bad）在命令位置的被调用次数；没有这类函数时按「[ … ] ||」测试行计。
    数到 0 不等于没有检查（如 l1_data_bench.py 是跑表、p55it.sh 是真机剧本），只说明数法不适用。"""
    if rule == "kunit":
        return len(KUNIT.findall(text))
    if rule == "c":
        return (sum(1 for m in C_CALL.finditer(text) if is_chk(m.group(1), SEG_C))
                + len(C_FAILPRINT.findall(text)))
    if rule == "py":
        return (len(PY_DEF_TEST.findall(text)) + len(PY_ASSERT.findall(text)) + len(PY_ASSERT_M.findall(text))
                + sum(1 for m in PY_HELPER.finditer(text) if is_chk(m.group(1))))
    if rule == "sh":
        n = 0
        for name in sorted({m.group(1) for m in SH_DEF.finditer(text) if is_chk(m.group(1), SEG_SH)}):
            n += len(re.findall(r"(?m)(?:^[ \t]*|[;|&({][ \t]*|\b(?:if|elif|while|then|do)[ \t]+)(?:![ \t]*)?%s(?=[ \t])"
                                % re.escape(name), text))
        if n == 0:
            n = len(re.findall(r"(?m)^\s*(?:if\s+)?!?\s*(?:\[\s|test\s).*\|\||^\s*if\s+!\s*(?:\[\s|test\s)", text))
        return n
    return 0
PRODPATH_RE = re.compile(r"(?<![\w/.-])((?:user|packaging|build|factory|tools|kernel)/[A-Za-z0-9_./+-]+\.[A-Za-z0-9]+)")


QUOTED_UP = re.compile(r"[\"'][^\"'\n]*\.\./")
PATHY = re.compile(r"join\(|Path\(|(?<![\w-])cd\s|dirname\(|\s-[ILC]\s|\b[A-Z_]*(?:SRC|DIR|FLAGS)[A-Z_]*\b"
                   r"|make\b|\bbash\s|\bpython3?\s|\bsource\s|\$\(cd")
DIRNAMES = {"here", "root", "repo", "top", "agent", "dir", "base", "src", "me", "cur", "pwd", "home", "suite",
            "parent", "script_dir", "scriptdir", "file", "__file__"}


def rel_lines(text):
    """脚本里「按自身位置定位」与「显式向上找」的行：{行号: 是否向上}（近似数法，逐行以文件为准）。
    跳过注释、Python 文档串、argparse 的 help 文本；引号里单独成段的 ../（如测试输入 '../escape'）
    且本行没有任何路径用法时也跳过。只定位自身（不带 ↑）的行，整目录一起搬时不用改。"""
    out, indoc = {}, None
    for ln, line in enumerate(text.split("\n"), 1):
        s = line.strip()
        if indoc:
            if indoc in s:
                indoc = None
            continue
        if s.startswith('"""') or s.startswith("'''"):
            q = s[:3]
            if s.count(q) < 2:
                indoc = q
            continue
        if not s or s.startswith("#") or "help=" in s:
            continue
        if "../" in s:
            if QUOTED_UP.search(s) and not PATHY.search(s):
                continue
            out[ln] = True
            continue
        selfpos = re.search(r"__file__|\$0\b|BASH_SOURCE", s)
        up = re.search(r"parents\[(\d+)\]", s)
        if up and int(up.group(1)) >= 1:
            out[ln] = True
        elif up is None and len(re.findall(r"dirname\(", s)) + len(re.findall(r"\.parent\b", s)) >= 2:
            out[ln] = True
        elif selfpos:
            out[ln] = False
        elif ".parent" in s:  # 从别的目录变量再往上一级，如 HERE.parent
            out[ln] = True
        else:
            m = re.search(r"dirname\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)", s)
            if m and m.group(1).lower() in DIRNAMES:
                out[ln] = True
    return out


def _cands(tok, stem_files, data_stems, generic=frozenset()):
    """词 → [(测试文件, 是否同名歧义)]。"""
    b = tok.rsplit("/", 1)[-1]
    st = b.split(".", 1)[0]
    fs = stem_files.get(st)
    if not fs:
        return []
    stem_tok = tok.rsplit(".", 1)[0] if "." in b else tok

    def bypath(c):
        return ("/" + c).endswith("/" + tok) or ("/" + c.split(".", 1)[0]).endswith("/" + stem_tok)

    if st in generic:  # 通用词干（run、screenshot…）：只认带路径的写法，run.sh 这类名字产品目录里也有
        return [(fs[0], False)] if "/" in tok and bypath(fs[0]) else []
    if st in data_stems:  # 数据/文档类：要求带扩展名或路径，免得普通词误命中
        byname = [c for c in fs if b == b_of(c)]
        if len(byname) > 1:  # 同名多件：必须带路径才归属
            byname = [c for c in byname if "/" in tok and bypath(c)]
            return [(byname[0], False)] if byname else []
        fs = byname or [c for c in fs if "/" in tok and bypath(c)]
        return [(fs[0], False)] if fs else []
    if len(fs) > 1:
        hit = [c for c in fs if b == b_of(c)]
        if len(hit) != 1 and "/" in tok:
            hit = [c for c in fs if bypath(c)] or hit or fs
        return [(c, len(hit) > 1) for c in hit]
    return [(fs[0], False)]


def text_scan(repo, paths, stem_files, data_stems, generic):
    """按词全文扫描。跳过 third_party、kernel/patches、MANIFEST.sha256（另计）与各 Makefile（由解析器处理）。
    注释行与 Python 文档串里的提及记 c；其余行在运行脚本里记 r、在别的文件里记 t。"""
    refs, manifest = defaultdict(list), defaultdict(int)
    for q in repo.files:
        if q.startswith("third_party/") or q.startswith("kernel/patches/") or q == "MANIFEST.sha256" \
                or not repo.is_text(q) or b_of(q) == "Makefile":
            continue
        ext = posixpath.splitext(q)[1]
        is_runner = q in RUNNER_SCRIPTS or (ext in (".sh", ".py") and q in paths)
        indoc = None
        for ln, line in enumerate(repo.text(q).split("\n"), 1):
            cm = line.lstrip().startswith("#") and ext in (".sh", ".py", ".c", ".cpp", ".h", ".mk")
            s0 = line.strip()
            if ext == ".py":  # 文档串里的行按注释计
                if indoc:
                    if indoc in s0:
                        indoc = None
                    cm = True
                elif s0.startswith('"""') or s0.startswith("'''"):
                    indoc = None if s0.count(s0[:3]) >= 2 else s0[:3]
                    cm = True
            for m in TOKEN_RE.finditer(line):
                for c, amb in _cands(m.group(0), stem_files, data_stems, generic):
                    refs[c].append((q, ln, "c" if cm else ("r" if is_runner else "t"), amb))
    man = repo.text("MANIFEST.sha256").split("\n")
    for F in paths:
        manifest[F] = sum(1 for l in man if l.rstrip().endswith("  " + F))
    for F, rx in EXTRA_SCAN.items():
        for q in repo.files:
            if q == F or q.startswith(("third_party/", "kernel/patches/")) or q == "MANIFEST.sha256" or not repo.is_text(q):
                continue
            for ln, line in enumerate(repo.text(q).split("\n"), 1):
                if re.search(rx, line):
                    cm = line.lstrip().startswith("#") and posixpath.splitext(q)[1] in (".sh", ".py", ".md")
                    refs[F].append((q, ln, "c" if cm else "t", False))
    return refs, manifest


def includes(repo, F, suffix_index):
    out = []
    d = posixpath.dirname(F)
    for inc in INC_RE.findall(repo.text(F)):
        for cand in (norm(d, inc), inc):
            if cand in repo.set:
                out.append(cand)
                break
        else:
            c = suffix_index.get(inc, ())
            if len(c) == 1:
                out.append(next(iter(c)))
    return out


def kind_of(repo, p, pixel):
    b = b_of(p)
    ext = posixpath.splitext(b)[1]
    if p in INFRA:
        return "基础设施"
    if p in KIND_OVERRIDE:
        return KIND_OVERRIDE[p]
    if b == "Makefile":
        return "测试构建入口"
    for pat, k in KIND_GLOB:
        if fnmatch.fnmatchcase(p, pat):
            return k
    if p in pixel:
        return "像素测试"
    if p.startswith("kernel/framework/test/") and ext not in (".c", ".cpp"):
        return "测试数据" if ext in DATA_EXTS else PENDING
    if ext == ".h":
        return "台架与夹具"
    if ext in (".c", ".cpp"):
        if "kunit_test_suite(" in repo.text(p):
            return "内核KUnit测试"  # 按内容认，不看路径
        return "C单元测试" if MAIN_RE.search(repo.text(p)) else "台架与夹具"
    if ext == ".py":
        return "Python测试" if b.startswith("test_") else PENDING
    if ext == ".sh":
        return "Shell测试" if b.startswith("test_") else PENDING
    if ext in DATA_EXTS:
        return "测试数据"
    if ext == ".md":
        return "测试说明文档"
    return PENDING


def proposed_home(p):
    if p in HOME_EXACT:
        return HOME_EXACT[p]
    for pre, dst in HOME_RULES:
        if p.startswith(pre):
            rel = p[len(pre):]
            return dst + (rel or b_of(p))
    return "待定（无归属规则）"


def batch_of(p):
    for pre, b in BATCH_RULES:
        if p.startswith(pre):
            return b
    return "待定"


def short(mp):
    return mp[5:] if mp.startswith("user/") else mp


def group_refs(items, makefiles):
    """[(文件, 行, 角色)] → ["file:12b,40r", …]（Makefile → 运行脚本 → catalog → 代码 → 文档 → 其它）。"""
    by = defaultdict(list)
    for f, ln, role in items:
        by[f].append((ln, role))

    def rank(f):
        if f in makefiles:
            return 0
        if f in RUNNER_SCRIPTS:
            return 1
        if f == "tests/catalog.tsv":
            return 2
        if f.endswith((".sh", ".py", ".c", ".cpp")):
            return 3
        if f.endswith((".md", ".txt")):
            return 4
        return 5

    out = []
    for f in sorted(by, key=lambda x: (rank(x), x)):
        ls = defaultdict(str)
        for ln, role in sorted(by[f]):
            if role not in ls[ln]:
                ls[ln] += role
        out.append("%s:%s" % (f, ",".join("%d%s" % (ln, r) for ln, r in sorted(ls.items())[:6])))
    return out


# ---------------------------------------------------------------------------
# 八、主流程
# ---------------------------------------------------------------------------
def find_repo_root(ap):
    """--repo 缺省时从当前目录向上探测仓根（.git 可以是目录或工作树指针文件）。"""
    d = os.getcwd()
    while True:
        if os.path.exists(os.path.join(d, ".git")):
            return d
        up = os.path.dirname(d)
        if up == d:
            ap.error("当前目录与上层目录都没有 .git，请用 --repo 指定源码仓或其工作树")
        d = up


def read_git_list(path, ap):
    """读注入的入库路径清单（每行一个，# 注释）代替 git ls-tree：自测不建真 git 仓时用。"""
    if not os.path.isfile(path):
        ap.error("路径清单文件不存在: %s" % path)
    files = []
    try:
        with open(path, encoding="utf-8") as f:
            for line in f:
                s = line.strip()
                if s and not s.startswith("#"):
                    files.append(s)
    except UnicodeDecodeError:
        ap.error("路径清单不是 UTF-8 文本: %s" % path)
    return files


def catalog_check(ap, args, files, root):
    """按 tests/README.md 的计数规则核对 catalog.tsv（不写文件、不判地图生成的那套规则）。

    行核对：目录行的 tracked_items = 该路径下入库文件数（按 --rev 的树计，与逐路径
    `git ls-tree -r --name-only <rev> -- <路径>` 同口径），文件行 = 1 且在树；登记值不是
    数字的行算差值。覆盖核对：tests/ 下每个入库文件恰好被一行盖住（目录行盖住其下全部），
    漏盖与多盖各列一节。不是制表符四列的行单独报一节（只报行号），也算不符。全对退出 0，
    任何一项不对退出 1，只报位置与差值；清单或 catalog 不是 UTF-8 文本按用法错误退出 2。
    """
    cat_arg = args.catalog_check or "tests/catalog.tsv"
    if os.path.isabs(cat_arg):
        cat_path = cat_arg
    elif root:
        cat_path = os.path.join(root, cat_arg)
    else:
        cat_path = cat_arg  # 注入清单、未给 --repo 时按当前目录解析
    if not os.path.isfile(cat_path):
        ap.error("catalog 文件不存在: %s" % cat_path)
    fset = set(files)
    rows, bad_rows = [], []
    try:
        with open(cat_path, encoding="utf-8", newline="") as f:
            for ln, line in enumerate(f, 1):
                c = line.rstrip("\r\n").split("\t")
                if c == [""]:
                    continue  # 空行
                if len(c) != 4:
                    bad_rows.append(ln)  # 格式坏行：只报行号，不静默算漏盖
                    continue
                if c[1] == "path":
                    continue  # 表头
                rows.append((ln, c[0], c[1], c[2], c[3]))
    except UnicodeDecodeError:
        ap.error("catalog 不是 UTF-8 文本: %s" % cat_path)
    tests_files = [p for p in files if p.startswith(TESTS)]
    mismatch, covered = [], defaultdict(list)
    for ln, dom, cp, n, k in rows:
        pre = cp.rstrip("/") + "/"
        for p in tests_files:
            if p == cp or p.startswith(pre):
                covered[p].append((ln, cp))
        actual = (1 if cp in fset else sum(1 for p in files if p == cp or p.startswith(pre)))
        if not str(n).isdigit():
            mismatch.append("catalog 件数不符: 第%d行 %s 登记值不是数字（域 %s）" % (ln, cp, dom))
        elif cp in fset:  # 文件行：README 规定总是 1
            if int(n) != 1:
                mismatch.append("catalog 件数不符: 第%d行 %s 登记 %s 实际 1（%s，文件行应为 1）" % (ln, cp, n, k))
        elif actual != int(n):
            mismatch.append("catalog 件数不符: 第%d行 %s 登记 %s 实际 %d（%s）" % (ln, cp, n, actual, k))
    miss = sorted(p for p in tests_files if p not in covered)
    over = sorted(p for p, cs in covered.items() if len(cs) > 1)
    rc = 0
    if bad_rows:
        print("清单坏行 %d 处（不是制表符四列）:" % len(bad_rows))
        for ln in bad_rows:
            print("  第%d行" % ln)
        rc = 1
    if mismatch:
        print("catalog 行差值 %d 处:" % len(mismatch))
        for x in mismatch:
            print("  " + x)
        rc = 1
    if miss:
        print("漏盖 %d 件（tests/ 下入库文件没有任何一行盖住）:" % len(miss))
        for p in miss:
            print("  " + p)
        rc = 1
    if over:
        print("多盖 %d 件（被多行盖住）:" % len(over))
        for p in over:
            print("  " + p + ": " + "、".join("第%d行 %s" % (x, cp) for x, cp in sorted(covered[p])))
        rc = 1
    if rc:
        print("catalog 核对不通过")
    else:
        print("catalog 核对通过: %d 行全部相符，tests/ 下 %d 件覆盖恰尽" % (len(rows), len(tests_files)))
    return rc


def main():
    ap = argparse.ArgumentParser(description="S2 测试逐件归位底账生成器（只读）")
    ap.add_argument("--repo", default=None, help="源码仓或其任一工作树的路径（只读对象库）；缺省从当前目录向上探测 .git")
    ap.add_argument("--rev", default="HEAD", help="基准提交（默认 HEAD）")
    ap.add_argument("--out", default=HERE)
    ap.add_argument("--check", action="store_true", help="只打印摘要并校验已有的表，不写文件")
    ap.add_argument("--checks", action="store_true", help="只打印逐程序静态检查点数表到标准输出，不写文件")
    ap.add_argument("--compare", default="", help="与归位前用 --checks 存下的表逐程序对比（配 --rev 归位后的提交）")
    ap.add_argument("--debug", default="", help="打印某个路径的原始分析数据")
    ap.add_argument("--catalog-check", nargs="?", const="tests/catalog.tsv", default=None,
                    help="按 tests/README.md 的计数规则核对 catalog（缺省 tests/catalog.tsv），全对退出 0，有差值退出 1")
    ap.add_argument("--git-list", default="",
                    help="从文件读入库路径清单（每行一个，# 注释）代替 git ls-tree；只与 --catalog-check 一起用")
    a = ap.parse_args()
    if a.git_list and a.catalog_check is None:
        ap.error("--git-list 只与 --catalog-check 一起用")
    if a.catalog_check is not None:  # catalog 核对是独立模式，不进入地图生成
        if a.git_list:
            files = read_git_list(a.git_list, ap)
            root = a.repo  # 注入清单时不读仓，跳过 --repo/--rev
        else:
            root = a.repo or find_repo_root(ap)
            files = Repo(root, a.rev).files
        raise SystemExit(catalog_check(ap, a, files, root))
    if not a.repo:
        a.repo = find_repo_root(ap)
    try:
        sys.stdout.reconfigure(encoding="utf-8")
    except Exception:
        pass
    repo = Repo(os.path.abspath(a.repo), a.rev)
    head = run_git(repo.root, "rev-parse", "--short=7", repo.rev + "^{commit}").strip()
    top_head = run_git(repo.root, "rev-parse", "--short=7", "HEAD").strip()
    if a.checks or a.compare:  # 落位核对（见 MOVED_KEYS 注）；--catalog-check 不做此核对
        miss = [k for k in MOVED_KEYS if k not in repo.set]
        miss += [pat for pat in MOVED_PATTERNS
                 if not any(fnmatch.fnmatchcase(f, pat) for f in repo.files)]
        if miss:
            print("对照表未到位 %d 项：--rev 树里没有这些 GOV-07 搬动落位的键。"
                  "--checks/--compare 按搬完后的落位口径核对，先把搬动与刷新笔落完再跑"
                  "（或对照表需随新的搬动再次刷新）：" % len(miss))
            for x in miss[:12]:
                print("  " + x)
            if len(miss) > 12:
                print("  …另 %d 项" % (len(miss) - 12))
            raise SystemExit(1)
    repo.load([p for p in repo.files if not p.startswith("third_party/") and not p.startswith("kernel/patches/")])

    # 1. 判定
    paths, rejected = [], []
    for p in repo.files:
        if p.startswith(TESTS):
            paths.append(p)
        elif p.startswith("third_party/"):
            if has_test_component(p):
                rejected.append(p)
        elif p in EXTRAS or has_test_component(p):
            paths.append(p)
    tset = set(paths)
    stem_files = defaultdict(list)
    for p in paths:
        if posixpath.splitext(p)[1]:
            stem_files[stem_of(p)].append(p)

    # 2. Makefile 解析、像素类、引用
    makefiles = OrderedDict()
    for p in repo.files:
        if (b_of(p) == "Makefile" or p.endswith(".mk")) and not p.startswith("third_party/") and repo.is_text(p):
            makefiles[p] = Makefile(repo, p)
    pixel = set()
    native = makefiles.get("user/desktop/native/Makefile")
    if native is not None:
        for r in native.rules:
            try:
                for _, tx in native.parts(r)[2]:
                    for tok in re.findall(r"[\w./{}-]+\.py", tx):
                        q = PIXEL_DIR + b_of(tok)
                        if q in tset:
                            pixel.add(q)
            except Exception:
                pass
    data_stems = {stem_of(p) for p in paths if posixpath.splitext(p)[1] in DATA_EXTS + (".md", ".txt")}
    generic = {"run", "concurrency", "userns", "screenshot"}  # 通用词干（run.sh、screenshot.py 等）：只认带路径的写法
    R = analyze_makefiles(repo, paths, makefiles, stem_files)
    trefs, manifest = text_scan(repo, paths, stem_files, data_stems, generic)

    # 3. catalog
    catalog = []
    for ln, line in enumerate(repo.text("tests/catalog.tsv").split("\n"), 1):
        c = line.split("\t")
        if len(c) == 4 and c[1] != "path":
            catalog.append((ln, c[0], c[1], c[2], c[3]))

    # 4. 被测对象
    suffix_index = defaultdict(set)
    for p in repo.files:
        if p.endswith(".h") and not p.startswith("third_party/"):
            parts = p.split("/")
            for k in range(len(parts)):
                suffix_index["/".join(parts[k:])].add(p)
    srcs, rel_self = defaultdict(set), defaultdict(dict)
    for F in paths:
        ext = posixpath.splitext(F)[1]
        text = repo.text(F)
        if ext in (".c", ".cpp", ".h"):
            for ln, line in enumerate(text.split("\n"), 1):
                m = INC_RE.match(line)
                if m and m.group(1).startswith("../"):
                    rel_self[F][ln] = True
            srcs[F].update(x for x in includes(repo, F, suffix_index) if x not in tset)
        elif ext in (".py", ".sh"):
            rel_self[F] = rel_lines(text)
            for line in text.split("\n"):
                if line.lstrip().startswith("#"):
                    continue
                for m in PRODPATH_RE.finditer(line):
                    if m.group(1) in repo.set and m.group(1) not in tset:
                        srcs[F].add(m.group(1))
    for F, hs in R["mk_refs"].items():
        for mp, line, role, flag in hs:
            if role in ("b", "d"):
                srcs[F].update(R["rule_deps"].get((mp, R["rule_of_line"].get((mp, line), line)), ()))

    # 5. 聚合入口覆盖
    kinds = {F: kind_of(repo, F, pixel) for F in paths}
    programs = {F for F in paths if kinds[F] in PROGRAM_KINDS}
    cov = defaultdict(set)
    for (mp, T), lst in R["submakes"].items():
        for d, tl, ln in lst:
            mp2 = posixpath.join(d, "Makefile")
            if mp2 in makefiles:
                for F in paths:
                    if any((mp2, t) in R["entries"][F] for t in tl):
                        cov[(mp, T)].add(F)
    ra_refs = {F: sorted({ln for q, ln, rl, _ in trefs.get(F, []) if q == RUN_ALL and rl == "r"}) for F in programs}
    ra = {F for F in programs if ra_refs[F]}

    def agg_label(F):
        out = []
        if F in ra or F in cov[(TOP_MF, "test")]:
            out.append("顶层 make test")
        for (mp, T) in sorted(cov):
            if mp == TESTS_MF and F in cov[(mp, T)]:
                out.append("make -C tests %s" % T)
        for mp, T in sorted(R["entries"].get(F, ())):  # tests/Makefile 里就地编译运行的（api-act、ai-runtime 等）
            if mp == TESTS_MF and F not in ra and F not in cov[(TOP_MF, "test")]:
                out.append("只由 make -C tests %s 就地编译运行" % T)
        return out

    # 6. 组行
    rows, home_seen = [], defaultdict(list)
    for F in paths:
        kind = kinds[F]
        mkh = R["mk_refs"].get(F, [])
        entries = sorted(R["entries"].get(F, ()))
        how = []
        for mp in OrderedDict.fromkeys(m2 for m2, _ in entries):
            same = [T for m2, T in entries if m2 == mp]
            grp = defaultdict(set)
            for m2, ln, role, fl in mkh:
                if m2 == mp and role in ("b", "r"):
                    grp[ln].add(role)
            how.append("make -C %s %s（%s:%s）" % (
                makefiles[mp].dir or ".", "|".join(same), short(mp),
                ",".join("%d%s" % (ln, "".join(sorted(rl))) for ln, rl in sorted(grp.items())[:6])))
        if not how and mkh and kind in ("台架与夹具", "测试数据"):
            how.append("无独立入口（被规则链接或传入，见 referenced_by）")
        run_all_lines = sorted({ln for q, ln, rl, _ in trefs.get(F, []) if q == RUN_ALL and rl == "r"})
        if not how and run_all_lines:
            how.append("run_all.sh:" + ",".join(map(str, run_all_lines[:4])))
        agg = agg_label(F)
        if kind in PROGRAM_KINDS:
            if how:
                h = "；".join(how)
                if run_all_lines and not how[0].startswith("run_all.sh:"):
                    h += "；run_all.sh:" + ",".join(map(str, run_all_lines))
            else:
                h = NOENTRY + "（手工跑、仅构建不运行或已退役，见 note）"
                if F.startswith("kernel/framework/test/"):
                    h = "Kbuild 编入：kernel/framework/test/Makefile:%s（CONFIG_AIKERNEL_KUNIT_TEST）；运行需带项目 Kconfig 的内核构建与客户机（tests/README.md:17）" % ",".join(
                        str(l) for m2, l, r2, f2 in mkh if m2 == "kernel/framework/test/Makefile")
            if agg:
                h += "；聚合: " + "、".join(agg)
            elif how:
                h += "；聚合: 无（只在本模块入口里跑）"
            need = next((v for pre, v in NEEDS if F.startswith(pre)), "")
            if need:
                h += "；" + need
        else:
            uses, seen = [], set()
            for mp, ln, role, fl in mkh:
                T = R["rule_target"].get((mp, R["rule_of_line"].get((mp, ln), ln)), "")
                if (mp, T) not in seen:
                    seen.add((mp, T))
                    uses.append("make -C %s %s（%s:%d%s）" % (makefiles[mp].dir or ".", T or "?", short(mp), ln, role))
            if uses:
                h = "不单独运行；用于 " + "；".join(uses[:3]) + ("（共 %d 条规则用到）" % len(uses) if len(uses) > 3 else "")
            else:
                us = sorted({(q, ln) for q, ln, rl, _ in trefs.get(F, []) if q in paths and q != F and rl != "c"})
                h = ("不单独运行；被 " + ", ".join("%s:%d" % (q, ln) for q, ln in us[:3]) + " 引用") if us else (
                    "不单独运行（跑法与用途见 note）" if NOTE_EXTRA.get(F) or NOTE_OVERRIDE.get(F) else "-")
        # referenced_by
        refs = [(mp, ln, role + flag) for mp, ln, role, flag in mkh]
        mklines = defaultdict(set)
        for mp, ln, _ in refs:
            mklines[mp].add(ln)
        for q, ln, role, amb in trefs.get(F, []):
            if q == F or (q in makefiles and ln in mklines.get(q, ())):
                continue
            refs.append((q, ln, role + ("~" if amb else "")))
        cat_rows = [c for c in catalog if F == c[2] or F.startswith(c[2].rstrip("/") + "/")]
        for c in cat_rows:
            refs.append(("tests/catalog.tsv", c[0], "row"))
        g = group_refs(refs, makefiles)
        if manifest.get(F):
            g.append("MANIFEST.sha256（%d 行）" % manifest[F])
        ref_s = ("; ".join(g[:10]) + ("；另 %d 处" % (len(g) - 10) if len(g) > 10 else "")) if g else "无"
        # subject
        S = sorted(srcs.get(F, ()))

        def fallback():
            """文件里出现的程序名，再退到目录级归属；都认不出写「待补」。"""
            body = "\n".join(l for l in repo.text(F).split("\n") if not l.lstrip().startswith("#"))
            bd = sorted({strip_user(v) for b, v in BIN_HOME.items()
                         if re.search(r"(?<![A-Za-z0-9_/-])" + re.escape(b) + r"(?![A-Za-z0-9_])", body)})
            if bd:
                return ", ".join(bd) + "（按文件里出现的程序名）"
            v = next((v for pre, v in SUBJECT_BY_DIR if F.startswith(pre)), "")
            return (v + "（按目录归属；文件内未写出仓内路径或程序名）") if v else PENDING

        if F in SUBJECT_EXACT:
            sub = SUBJECT_EXACT[F]
        elif kind in ("基础设施", "测试构建入口"):
            sub = SUBJECT_EXACT.get(F, "所在目录 %s 的测试构建规则" % (posixpath.dirname(F) or "."))
        elif kind in ("台架与夹具", "测试数据", "测试说明文档"):
            tg_names = sorted({stem_of(x) for m2, x in R["targets"].get(F, ())})
            sub = ("链接进: " + ", ".join(tg_names[:6]) + ("（共 %d 个目标）" % len(tg_names) if len(tg_names) > 6 else "")) \
                if tg_names and kind == "台架与夹具" else ""
            users = sorted({stem_of(q) for q, _, rl, _ in trefs.get(F, []) if q in paths and q != F and rl != "c"})
            if users:
                sub += ("；" if sub else "") + "被引用: " + ", ".join(users[:6]) + \
                    ("（+%d）" % (len(users) - 6) if len(users) > 6 else "")
            sub = sub or fallback()
        elif S:
            dirs = sorted({posixpath.dirname(x) for x in S})
            if len(S) <= 3:
                sub = ", ".join(b_of(x) for x in S) + "（" + strip_user(dirs[0]) + "）"
            elif len(dirs) <= 8:
                sub = ", ".join(strip_user(d) for d in dirs) + "（%d 个源文件）" % len(S)
            else:
                sub = strip_user(os.path.commonpath(dirs)) + "/ 下 %d 个子目录（共 %d 个源文件）" % (len(dirs), len(S))
        else:
            sub = fallback()
        # risk
        risk = []
        if F == "tests/desktop/native/file_browser_test.h":
            risk.append("R1")
        if rel_self.get(F):
            risk.append("R2(自身:%s)" % ",".join(
                ("%d" + ("↑" if up else "")) % ln for ln, up in sorted(rel_self[F].items())[:4]))
        relmk = sorted({(mp, ln) for mp, ln, _ in refs if (mp, ln) in R["rel"]})
        if relmk:
            risk.append("R2(经Makefile:%s)" % ",".join("%s:%d" % (short(mp), ln) for mp, ln in relmk[:3]))
        callers = {mp for mp, T in entries} | ({RUN_ALL} if F in ra else set()) | {
            q for q, ln, rl, amb in trefs.get(F, []) if rl == "r" and q != F and q in RUNNER_SCRIPTS}
        if F in R3_OVERRIDE:
            risk.append(R3_OVERRIDE[F])
        elif callers == {SUITE_MF, RUN_ALL} and kind in PROGRAM_KINDS:
            risk.append("R3同法(套件 make test 与 run_all.sh：同目录、同 test_home.sh 环境，仅超时与日志不同)")
        elif len(callers) >= 2 and kind in PROGRAM_KINDS:
            risk.append("R3(多入口: %s)" % ",".join(sorted(short(c) for c in callers)))
        tg = sorted({x for mp, x in R["targets"].get(F, ()) if stem_of(x) != stem_of(F)})
        if tg and kind in PROGRAM_KINDS:
            risk.append("R4(目标名:%s)" % ",".join(b_of(x) for x in tg[:3]))
        r5 = sorted({(mp, ln, fl) for mp, ln, role, fl in mkh if fl == "w"})
        if r5:
            risk.append("R5(%s)" % ",".join("%s:%d%s" % (short(mp), ln, fl) for mp, ln, fl in r5[:3]))
        if F in R["by_all"]:
            risk.append("被all连带构建")
        # note
        note = [NOTE_OVERRIDE.get(F, ""), NOTE_EXTRA.get(F, "")]
        if F in DEBT_NOTE:
            note.append("硬编码地址基线 tools/check_tree_debt_baseline.txt:%d 按路径登记了本文件的命中数：搬动须在同一提交改键，"
                        "否则 debt-baseline 门按「新文件新增债务」判红（check_tree.sh:222），而 --update-debt-baseline 只降不升、不会补新键（:235-246）" % DEBT_NOTE[F])
        if len({T for m2, T in entries}) > len({m2 for m2, T in entries}):
            note.append("同一 Makefile 有多个目标运行它: " + ", ".join(sorted(T for m2, T in entries if m2 == entries[0][0])))
        if not mkh and trefs.get(F) and all(rl == "c" for q, _, rl, _ in trefs.get(F, []) if q != F):
            note.append("只在注释里被提到")
        if not mkh and not trefs.get(F) and not (NOTE_OVERRIDE.get(F) or NOTE_EXTRA.get(F)):
            note.append("无任何引用（按路径或带扩展名的文件名都没搜到）")
        if F in R["by_all"]:
            note.append("模块 all 目标连带构建（make all 也会编出测试二进制）" if kind in PROGRAM_KINDS + ("台架与夹具",)
                        else "被模块 all 目标连带构建或依赖（标 b、d 的引用行见 referenced_by）")
        if F in pixel:
            note.append("像素类：由预览二进制+字体参数驱动，读帧判定")
        if not manifest.get(F):
            note.append("MANIFEST 未收录")
        note = "；".join(x for x in note if x) or "-"
        home = proposed_home(F)
        home_seen[home].append(F)
        crow = "有（第%d行，%s，域 %s）" % (cat_rows[0][0], cat_rows[0][4], cat_rows[0][1]) if cat_rows else "无"
        rows.append([F, TESTS if F.startswith(TESTS) else SRC, kind, sub, h, crow, ref_s, home,
                     batch_of(F), " ".join(risk) if risk else "-", note])
    runners = build_runners(repo, paths, R, makefiles, cov, ra, pixel, kinds)
    bad_cols = [r[0] for r in rows if len(r) != len(MAP_COLS)]
    if a.checks:  # 逐程序静态检查点数：归位前跑一次存底，归位后用 --compare 对
        out = [["file", "rule", "checks_static", "lines", "entry", "path_at_rev"]]
        for r in sorted((r for r in rows if r[2] in PROGRAM_KINDS), key=lambda r: b_of(r[0])):
            t = repo.text(r[0])
            out.append([b_of(r[0]), rule_of(r[0], t), str(static_checks(t, rule_of(r[0], t))), str(t.count("\n") + 1),
                        NOENTRY if r[4].startswith(NOENTRY) else "有", r[0]])
        sys.stdout.write("".join("\t".join(x) + "\n" for x in out))
        return
    if a.compare:  # 与归位前的 --checks 底稿逐程序对比：按文件名配对，重名文件比「数法、检查点、行数」的多元集合
        before = defaultdict(list)
        for l in open(a.compare, encoding="utf-8").read().split("\n")[1:]:
            if l:
                c = l.split("\t")
                before[c[0]].append((c[1], int(c[2]), int(c[3])))
        now = defaultdict(list)  # 只在本提交判定的测试相关文件里找，免得产品目录里同名的 run.sh 混进来
        for p in paths:
            if posixpath.splitext(p)[1] in (".c", ".cpp", ".py", ".sh"):
                t = repo.text(p)
                now[b_of(p)].append((rule_of(p, t), static_checks(t, rule_of(p, t)), t.count("\n") + 1, p))
        same, diff, gone = 0, [], []
        for name in sorted(before):
            want = sorted(x[:3] for x in before[name])
            got = sorted(x[:3] for x in now.get(name, []))
            if not got:
                gone.append(name)
            elif want == got:
                same += len(want)
            else:
                diff.append("%s：前 %s，后 %s" % (name, want, got))
        newprog = sorted(r[0] for r in rows if r[2] in PROGRAM_KINDS and b_of(r[0]) not in before)
        print("对比 %s（%d 个程序）与 %s：相同 %d，不同 %d，归位后找不到 %d" % (
            a.compare, sum(len(v) for v in before.values()), a.rev, same, len(diff), len(gone)))
        for x in diff:
            print("  不同: " + x)
        print("  找不到: %s" % gone)
        print("  按当前规则表认作测试程序、底稿里没有同名的 %d 个: %s" % (len(newprog), newprog[:30]))
        raise SystemExit(0 if not diff and not gone else 1)

    # 7. 写出（--check 不写）
    if not a.check:
        for name, header, data in (("tests-map.tsv", MAP_COLS, rows), ("runners.tsv", RUNNER_COLS, runners)):
            text = "\t".join(header) + "\n" + "".join("\t".join(clean(c) for c in r) + "\n" for r in data)
            with open(os.path.join(a.out, name), "w", encoding="utf-8", newline="\n") as f:
                f.write(text)

    # 8. 摘要
    kc, lc, bc = defaultdict(int), defaultdict(int), defaultdict(int)
    for r in rows:
        kc[r[2]] += 1
        lc[(r[1], r[2])] += 1
        bc[r[8]] += 1
    print("基准=%s（工作区HEAD=%s）入库=%d 测试相关=%d tests/=%d 源码目录=%d 行=%d 列数异常=%s" % (
        head, top_head, len(repo.files), len(paths), sum(p.startswith(TESTS) for p in paths),
        sum(not p.startswith(TESTS) for p in paths), len(rows), bad_cols))
    print("  其中：规则排除的 third_party 件 %d；人工补录 %d" % (len(rejected), len(EXTRAS)))
    for k, v in sorted(kc.items(), key=lambda x: -x[1]):
        print("  类型 %-10s %3d（tests/ %d，源码目录 %d）" % (k, v, lc[(TESTS, k)], lc[(SRC, k)]))
    print("  像素类 %d 件: %s" % (len(pixel), " ".join(sorted(b_of(x) for x in pixel))))
    print("  按批: %s" % "; ".join("%s=%d" % (b, n) for b, n in sorted(bc.items())))
    print("  Makefile 解析报错: %s" % (R["errs"][:6],))
    odd = sorted({(mp, R["rule_target"].get((mp, R["rule_of_line"].get((mp, ln), ln)), "?")) for F in paths
                  for mp, ln, role, fl in R["mk_refs"].get(F, ()) if role == "r"
                  and (mp, R["rule_target"].get((mp, R["rule_of_line"].get((mp, ln), ln)), "?")) not in R["entries"][F]})
    print("  配方里调用测试却不被认作入口的规则: %s" % [(short(m), t) for m, t in odd if t != "all" and "clean" not in t][:12])
    print("  被测对象仍为「%s」: %s" % (PENDING, [r[0] for r in rows if r[3] == PENDING]))
    print("  referenced_by 里带同名歧义标记的行: %d；文件名重复: %s" % (
        sum("~" in r[6] for r in rows), sorted(b for b, n in Counter(b_of(p) for p in paths).items() if n > 1)))
    dup = {h: fs for h, fs in home_seen.items() if len(fs) > 1 and not h.startswith("待")}
    print("  去向冲突: %s" % dup)
    print("  去向: 原地不动 %d；tests/ 内挪位 %d；从源码目录迁入 %d；待裁决/待定 %d" % (
        sum(1 for r in rows if r[7] == r[0]),
        sum(1 for r in rows if r[7] != r[0] and r[0].startswith(TESTS) and r[7].startswith(TESTS)),
        sum(1 for r in rows if not r[0].startswith(TESTS) and r[7].startswith(TESTS)),
        sum(1 for r in rows if not r[7].startswith(TESTS))))
    print("  catalog 行数=%d；登记覆盖=%d；未登记=%d；路径不存在的行=%s" % (
        len(catalog), sum(1 for r in rows if r[5] != "无"), sum(1 for r in rows if r[5] == "无"),
        [c[0] for c in catalog if not (c[2] in repo.set or any(x.startswith(c[2] + "/") for x in repo.files))]))
    for ln, dom, cp, n, k in catalog:
        act = sum(1 for p in repo.files if p == cp or p.startswith(cp + "/"))
        if act != int(n):
            print("    catalog 件数不符: 第%d行 %s 登记 %s 实际 %d（%s）" % (ln, cp, n, act, k))
    print("  catalog tracked_items 合计=%d；清单路径下实际入库=%d" % (
        sum(int(c[3]) for c in catalog),
        sum(sum(1 for p in repo.files if p == c[2] or p.startswith(c[2] + "/")) for c in catalog)))
    prog = [r for r in rows if r[2] in PROGRAM_KINDS]
    reach, grp = defaultdict(list), defaultdict(list)
    for r in prog:
        agg = r[4].split("聚合: ", 1)[1].split("；需: ", 1)[0] if "聚合: " in r[4] else ""
        if r[4].startswith(NOENTRY):
            reach["无入口"].append(r[0])
        elif "顶层 make test" in agg:
            reach["顶层 make test"].append(r[0])
        elif "make -C tests" in agg:
            reach["make -C tests <目标>"].append(r[0])
        else:
            reach["仅本模块入口"].append(r[0])
            m = re.search(r"make -C (\S+) ", r[4])
            grp[m.group(1) if m else "内核 Kbuild"].append(stem_of(r[0]))
    ck = defaultdict(lambda: [0, 0, 0])  # 数法代号 -> [件数, 静态检查点合计, 数到 0 的件数]
    zero = []
    for r in prog:
        t = repo.text(r[0])
        n = static_checks(t, rule_of(r[0], t))
        k = r[2]
        ck[k][0] += 1
        ck[r[2]][1] += n
        ck[r[2]][2] += (n == 0)
        if n == 0:
            zero.append(r[0])
    for k, v in sorted(ck.items()):
        print("    静态检查点 %-10s %3d 件 合计 %6d，数到 0 的 %d 件" % (k, v[0], v[1], v[2]))
    print("    静态检查点为零: %s" % zero)
    print("  测试程序 %d" % len(prog))
    for k in ("顶层 make test", "make -C tests <目标>", "仅本模块入口", "无入口"):
        print("    可达性 %-18s %3d" % (k, len(reach[k])))
    for k, v in sorted(grp.items()):
        print("      仅本模块入口 %s: %d 件" % (k, len(v)))
    for k in ("make -C tests <目标>", "无入口"):
        byd = defaultdict(list)
        for x in reach[k]:
            byd[posixpath.dirname(x)].append(stem_of(x))
        for d, fs in sorted(byd.items()):
            print("      [%s] %s: %s" % (k, d, " ".join(sorted(fs))))
    print("  MANIFEST 收录 %d 件、未收录 %d 件" % (
        sum(1 for r in rows if "MANIFEST 未收录" not in r[10]), sum(1 for r in rows if "MANIFEST 未收录" in r[10])))
    for k in ("R1", "R2(自身", "R2(经", "R3(多入口", "R3同法", "R4(", "R5(", "被all"):
        print("  风险 %-8s %3d 件" % (k, sum(1 for r in rows if k in r[9])))
    up = [r for r in rows if "R2(自身" in r[9] and "↑" in re.search(r"R2\(自身:[^)]*\)", r[9]).group(0)]
    print("  R2(自身) 里带 ↑（显式向上找，搬动要改）的 %d 件；只自定位（整目录一起搬不用改）的 %d 件" % (
        len(up), sum(1 for r in rows if "R2(自身" in r[9]) - len(up)))
    for r in rows:
        if "R1" in r[9] or "R3(多入口" in r[9] or "R4(" in r[9] or r[2] == PENDING or not r[7].startswith(TESTS):
            print("    [%s] %s | %s | %s" % (r[9], r[0], r[2], r[7]))
    smk = makefiles.get(SUITE_MF)
    m2 = re.search(r"tests=\((.*?)\)", repo.text(RUN_ALL), re.S)
    if smk is not None and not smk.err and m2:
        t1 = smk.expand(" ".join(smk.vars.get("TESTS", []))).split()
        t2 = m2.group(1).split()
        print("  套件 TESTS %d 个、run_all 数组 %d 个；只在 TESTS: %s；只在 run_all: %s" % (
            len(t1), len(t2), sorted(set(t1) - set(t2)), sorted(set(t2) - set(t1))))
    print("  未登记 catalog: %s" % [r[0] for r in rows if r[5] == "无"])
    if a.debug:
        for F in paths:
            if F == a.debug:
                print("DEBUG", F, "\n  mk:", R["mk_refs"].get(F), "\n  entries:", sorted(R["entries"].get(F, ())),
                      "by_all", F in R["by_all"], "\n  text:", trefs.get(F), "\n  srcs:", sorted(srcs.get(F, ())))
    if a.check:
        validate(a.out, paths, len(runners))


def build_runners(repo, paths, R, makefiles, cov, ra, pixel, kinds):
    """每个运行入口一行：Makefile 入口由解析器得出，脚本与手工入口取自人工核对表。"""
    out = []
    prog = [F for F in paths if kinds[F] in PROGRAM_KINDS]

    def names(fs):
        fs = sorted(set(fs))
        return "%d 件：%s%s" % (len(fs), ", ".join(stem_of(x) for x in fs[:6]), " …" if len(fs) > 6 else "")

    gates = []
    if TOP_MF in makefiles and not makefiles[TOP_MF].err:
        gates = [t.split(":", 1)[1] + "/Makefile" for t in " ".join(makefiles[TOP_MF].vars.get("MEM_GATES", [])).split() if ":" in t]
    gate_members = [F for F in prog if any((g, "test") in R["entries"][F] for g in gates)]
    out.append(["make test（仓根）", "Makefile:139-154",
                "%d 件：run_all.sh 经手 %d 件；六套记忆门禁经 make -C … test 共 %d 件；另跑一次出厂能力审计（:151，不是测试）" % (
                    len(ra | set(gate_members)), len(ra), len(gate_members)),
                "run_all.sh 用相对仓根路径（:147）；记忆门禁目录写死在 MEM_GATES（:58-60），循环里 $(MAKE) -C（:148-150）",
                "改 :147 的脚本路径；MEM_GATES 六个目录若保留 make test 转发则不用改，否则逐条改"])
    out.append(["make check（仓根门禁，不是测试）", "Makefile:159-164", "0 件（树宪章 check_tree + 出厂能力审计）",
                "check_tree 的 MUST_IGNORE/MUST_TRACK/SECRET_ALLOW/RUN_REPORTS 按路径写死（tools/check_tree.sh:39-49、:63-87）；"
                "tools/audit_occ_capabilities.py:1094 读 tests/ai-runtime/suite/usage/scenarios.json",
                "每批搬迁同步改 check_tree.sh 的对应路径与 audit_occ_capabilities.py:1094"])
    for mp, mk in makefiles.items():
        if mk.err:
            continue
        tgts = {T for (m2, T) in R["entry_line"] if m2 == mp} | {T for (m2, T) in cov if m2 == mp and T in mk.phony}
        ents = sorted((T, R["entry_line"].get((mp, T)) or next(
            (l for (a, b), lst in R["submakes"].items() if a == mp and b == T for _, _, l in lst), 0)) for T in tgts)
        for T, ln in ents:
            mem = [F for F in paths if (mp, T) in R["entries"][F]]
            via = sorted(set(cov[(mp, T)]) - set(mem))
            if not mem and not (via and T in mk.phony):
                continue
            covers = names(mem) if mem else "本 Makefile 里不直接运行测试"
            if via:
                covers += "；经子 make 到 %d 件：%s%s" % (
                    len(via), ", ".join(stem_of(x) for x in via[:6]), " …" if len(via) > 6 else "")
            hs = [(l, r, f) for F in mem for m2, l, r, f in R["mk_refs"][F] if m2 == mp]
            st = []
            rl = sorted({l for l, _, _ in hs if (mp, l) in R["rel"]})
            if rl:
                st.append("相对路径 ../（%s 行）" % ",".join(map(str, rl[:4])))
            wl = sorted({l for l, _, f in hs if f == "w"})
            if wl:
                st.append("通配聚合（%s 行）" % ",".join(map(str, wl)))
            pl = sorted({l for l, _, f in hs if f == "p"})
            if pl:
                st.append("静态模式规则（%s 行）" % ",".join(map(str, pl)))
            rule = next((r for r in mk.rules if r["line"] == ln), None)
            if rule is not None:
                try:
                    tg, pq, _ = mk.parts(rule)
                    if any("{" in x for x in tg + pq):
                        st.append("目标路径含变量（BUILD_DIR 等，产物落在源码树外）")
                except Exception:
                    pass
            if not st:
                st.append("逐个点名（显式路径）")
            if mp == TESTS_MF:
                after = "改 $(AI_SUITE)（:8）与各处 $(ROOT)/… 路径；api-act 目标把二进制写进 tests/（:133）要跟着改"
            elif mp == TOP_MF:
                after = ("见第一行" if T == "test" else
                         "这是构建目标：经子 make 连带编出测试台架件，搬动时改下游 Makefile，本行不用改")
            elif mp.startswith("user/"):
                after = "本 Makefile 在产品目录里：测试规则改指向 tests/ 的新路径，或删掉、只留 make -C 转发；.gitignore 与 check_tree.sh 哨兵同步"
            else:
                after = "改本 Makefile 里指向测试的路径"
            out.append(["make -C %s %s" % (mk.dir or ".", T), "%s:%d" % (mp, ln), covers, "；".join(st), after])
    out.append(["bash %s（顶层 make test 调用）" % RUN_ALL,
                "%s:7-8,22,26-41,50-51,60-99,110-126,131-133,142-159,165,174-322" % RUN_ALL,
                names(ra) + "（另含树宪章门 :50-51 与两次能力审计 :142-159，都不是测试）",
                "脚本自算仓根（:7-8，依赖目录深度 3）；C 测试名硬编码在数组 :26-41、逐个 timeout 120 运行（:60-75）；"
                "Python 测试取 basename 在套件目录运行（:110-126）；产品件用 $repo、$agent 绝对路径（:131-132、:179-299）；ai_inject 用绝对路径（:245）",
                "本步不迁（GOV-07 搬动波无 B9 批）；若日后整目录搬迁，同为 3 层深则脚本自身不用改；要改的是调用它的 Makefile:147、tests/Makefile:8/107-114/131-134、catalog、.gitignore、check_tree 哨兵与文档"])
    out += [
        ["bash tests/ai-runtime/suite/ci_matrix.sh（无人调用，按现状不可用）", "tests/ai-runtime/suite/ci_matrix.sh:8-10,32-43",
         "段：occ test+p-smoke、aistreamd test、aipd test、run_all、fuzz（:36-42）",
         "写死旧布局：默认仓在 $HOME 下（:8），cd 到 agent/ai（:9-10，本树是 user/ai-runtime），再按相对路径调 tests/run_all.sh（:41）",
         "先定去留：修路径并接入，或登记退役"],
        ["内核 Kbuild：kernel/framework/test/Makefile（CONFIG_AIKERNEL_KUNIT_TEST）", "kernel/framework/test/Makefile:10-33；kernel/framework/Kconfig:256",
         "13 个 KUnit 套件；perf 跑表 3 件（k9_perf.py、k10_matrix.py、k11_golden.py）",
         "obj- 行逐个点名（:10-33）；开关在 kernel/configs/aikernel_factory.config:13、development.config:5986 为 =y（kernel/framework/ARCHITECTURE.md:53、:495 却写未编入）",
         "与 GOV-10 同批：出厂内核配置把测试编进内核，是否符合「产品代码不引用 tests/」要裁决"],
        ["sudo make -C tests/ai-runtime/sandbox/tests check", "tests/ai-runtime/sandbox/tests/Makefile:6,20-21", "run.sh 1 件",
         "相对路径 ./run.sh；SB_SRC=../aik-sandbox.c（:13，行号取搬前原文，以 B10 改写件落地后为准）", "改 SB_SRC 与运行路径"],
        ["手工台架（没有 Makefile 目标）", "见 tests-map.tsv 各行 how_to_run 与 note",
         "沙箱 5 件（userns.sh、w42-sandbox-live-test.sh、w42-qemu-drill.sh、w64-qemu-drill.sh、w64-guest-test.sh）；occ 3 件（bllm_drill.sh、bllm_conc_drill.sh、undo_real_drill.sh）；"
         "tui 2 件（test_ac_pty.py、test_readtools_pty.py）；aikctl 8 件；sme/service 3 件；输入法 140 真机 2 件；tools 2 件；套件手工 1 件（test_w77_e2e.py）",
         "各自文件头自述用法；aikctl 多数需 root、在 aikctl 目录下跑", "逐件把自述路径改成新路径；建议收进一张手工入口清单"],
        ["没有可用跑法的 10 件（需要裁决），另附手工 1 件", "见 tests-map.tsv 各行 note",
         "套件 9 件：test_registry_shadow.c、test_risk_grading.c、test_truncate.c 没有构建规则；test_api_act_batch.py、test_gcm.py 无任何引用；test_dataset.py 只被 l1_data_bench.py:26 提到；"
         "test_clarify_gate.py、test_api_clarify_e2e.py 已退役（run_all.sh:103-107）；test_clarify_e2e.py 的入口 test-e2e 路径失效（suite/Makefile:354-355）；"
         "occ 1 件：test_http_headers.c 只构建不运行；另 screenshot.py 手工 1 件",
         "都没有被任何入口执行，归位前后不会出现在测试程序清单的运行记录里", "逐件定去留：补规则、登记退役或删除"],
        ["make -C user/input-method/aikime check", "user/input-method/aikime/Makefile:25-29", "mock_fbterm 台架 1 件（协议全链）",
         "就地构建 tests/mock_fbterm（:25-26），运行 tests/mock_fbterm ./aik-ime（:29）；需 AIK_IME_DATA", "改 :25-29 的路径"],
        ["自测入口（内嵌在产品工具里，不是独立测试文件）", "tests/Makefile:85、:87；tests/catalog.tsv:20-21",
         "packaging/factory/factory_manifest.py --selftest；build/factory_tree_inventory.py --selftest",
         "相对仓根路径；build/third_party_lock.py、gen_catalog_snapshot.py、build_repro_compare.py 也带 --selftest，但没接到 tests/Makefile 的任何目标（build/README.md:38 只写了 third_party_lock）",
         "是否拆成独立测试文件，待裁决"],
        ["装机验收脚本（需 QEMU 台架，独占）", "tests/README.md:16；tests/catalog.tsv:22-23",
         "tests/packaging/edition_acceptance.py；boot_acceptance.py（catalog 记 legacy，入口 unsure）",
         "环境变量 AIK_ISO_INPUT、AIK_BOOT_STATE；脚本内按仓相对路径找件", "改脚本内的路径"],
    ]
    return out


def validate(out, paths, n_runners):
    """校验磁盘上的两份表：UTF-8、LF、表头、列数、每个测试相关文件恰好一行、单元格无空。"""
    for name, cols, want in (("tests-map.tsv", MAP_COLS, paths), ("runners.tsv", RUNNER_COLS, None)):
        raw = open(os.path.join(out, name), "rb").read()
        lines = raw.decode("utf-8").split("\n")
        assert raw.count(b"\r") == 0, "%s 含 CR" % name
        assert lines[-1] == "", "%s 末尾缺换行" % name
        table = [l.split("\t") for l in lines[:-1]]
        assert table[0] == cols, "%s 表头不符" % name
        assert all(len(r) == len(cols) for r in table), "%s 有列数不齐的行" % name
        assert all(all(c.strip() for c in r) for r in table), "%s 有空单元格" % name
        if want is not None:
            ps = [r[0] for r in table[1:]]
            assert len(ps) == len(set(ps)), "%s 路径重复" % name
            assert set(ps) == set(want), "%s 行集合与判定结果不符：多 %s 少 %s" % (
                name, sorted(set(ps) - set(want))[:5], sorted(set(want) - set(ps))[:5])
        print("校验通过 %s：%d 行" % (name, len(table) - 1))
    assert n_runners > 0


if __name__ == "__main__":
    main()
