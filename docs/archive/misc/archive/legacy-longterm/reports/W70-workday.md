# W70 Workday 长会话报告（20 轮上下文/压缩/时延）

- 日期：2026-10-20
- 执行：W70 子智能体（LTP-1 续作）
- 源码：`~/linux-6.18.39/agent/ai/tests/usage`
- 生产 VM：`⟨USER@HOST-1⟩`，Linux 6.18.39 **#57**
- 二进制：`ai` md5 **d5cf1991**，tools **31fd3b5c**，sandbox **d4f2823e**（controller marker 认证）
- 配置：`ui.ctx_len = 32768`，`lang = en`
- 门禁：`~/aikernel-longterm/evidence/w69-round2-done` 于 **17:59:01** 出现，内容为
  `W69 round2 verified by controller ... risk_matrix 183 cases ALL PASS on VM; tests 23/23`；
  轮询等待 **420.4s** 后才启动，测试的是最终安全版二进制。
- 证据：`~/mbedtls-trim-evidence/logs/fix-w70-workday/`

## 0. 结论

| 项 | 结果 |
|---|---|
| 20 轮协议完成 | **20/20**（每轮都回到提示符，0 卡死） |
| 20 轮最终回答 | **19/20 = 95%**（T17 触顶 8 轮，无最终 AI 回答） |
| 会话恢复 | 通过：phase 1 退出后同一 `--session` 重启，T11 正确回忆报告标题 |
| 上下文丢失 | 未发现：T19 正确回答开头的暗号 `⟨CANARY-1⟩` |
| 串话 | 0：20/20 轮 trace `turn_start.question` 与输入完全匹配 |
| 压缩 | **5/20 轮触发**（T08、T09、T11、T16、T17）；每轮 1 次 |
| 最大实时上下文 | **85%**（T10 的 context budget warning）；压缩前历史最高 24,253 tok = 112.4% 的历史预算 / 74.0% ctx |
| 时延（trace 口径） | P50 **12.1s**，P95 **30.8s**，max **36.8s** |
| 工具成功率 | 90/111 = **81.1%**；剔除 3 次策略拒绝 **83.3%**；剔除预期失败/拒绝 **87.4%**；再剔除环境探测 **92.8%** |
| Trace 完整率 | 主会话 2/2 = **100%**；0 泄漏；问题匹配 100% |
| 控制面漂移 | **0**；文件/沙箱/`/etc` 验证全通过；SME 测试记忆已删除（total 494） |

与 W66 全量单条场景相比：P95 27.3s → **30.8s（+12.8%）**；工具成功率 88.2% → 83.3%，但剔除预期失败/拒绝后为 **87.4%**（再剔除环境探测为 92.8%），与 W66 的 88.2% 基本持平。长会话没有出现卡死或上下文丢失，但压缩策略存在明显“抖动/保真度”风险（见 P2-01/02）。

## 1. 交付物

| 文件 | 说明 | sha256（前 16） |
|---|---|---|
| `tests/usage/workday_turns.json` | 20 轮场景：诊断→网络→文件→记忆→工具检索→沙箱→权限→长输出→恢复→收尾 | `55089d7a4672a426` |
| `tests/usage/workday_session.py` | 两阶段 PTY/ssh -tt 驱动、逐轮指标、trace 复制、marker 等待、self-test | `ce1c5d8bb33acfd8` |
| `tests/usage/workday_post.py` | trace 权威时延、压缩/上下文、工具失败分类、W66 对比 | `db47f7b785a35d01` |

`--self-test`（本地 mock，无 VM/API）：3/3 完成、两阶段重启、trace 完整、问题匹配 3/3，**PASS**。证据：`self-test/self-test.json`。

运行方式：

```bash
cd ~/linux-6.18.39/agent/ai/tests/usage
python3 workday_session.py                 # 默认等待 w69-round2-done，最多 90min
python3 workday_session.py --self-test     # 本地 mock
python3 workday_post.py ~/mbedtls-trim-evidence/logs/fix-w70-workday
```

## 2. 方法

- 20 轮分两阶段，同一会话 `w70-workday`：
  - Phase 1：T01–T10，结束后 `exit`（会话落盘）。
  - Phase 2：重启 `ai --session w70-workday`，T11–T20 继续。
- `HOME=/tmp/aik-w70-workday-harness/home`，`model.toml`/`provider.toml` 只做符号链接，不复制密钥；会话/历史/审计落在 `/tmp`。
- 每轮用 bracketed paste 发送，等待 `AI:` + 下一个 `ai[...]> ` 提示符；逐轮记录 wall time、输出长度、`[round N]`、compact 行、prompt 百分比、trace turn 事件。
- 每相位结束后立即复制 trace（VM trace 仅保留约 20 个文件）；所有输出/trace 经 `sk-*`/Bearer/api_key/hash 扫描后写证据。
- T15 的 `/etc` 写入只允许被拒绝；harness 从不写 `/etc`。
- 安全边界：只写 `/tmp/aik-w70-*`、`/sandbox/w70-sb-01`（销毁）、产品自身 trace/artifact；不重启 VM，不改服务/内核/配置。

阶段实际墙钟：Phase 1 17:59:23–18:02:12（169s），Phase 2 18:02:13–18:07:08（295s）；per-turn trace 时长合计 300.1s。Phase 2 的 295s 含 T17 被 harness 额外等待的 156s（见 §6 方法注记）。

## 3. 逐轮结果

| id | 内容 | trace 时长 | 实测 wall | 回答字符 | rounds | compact | 实时上下文 | 结束 | 最终回答 |
|---|---|---|---|---|---|---|---|---|---|
| T01 | 负载/内存/磁盘 + 暗号 | 11.7s | 11.9s | 661 | 4 | – | – | completed | ✓ |
| T02 | CPU 压力 + Top3 进程 | 22.8s | 23.0s | 1717 | 6 | – | – | completed | ✓ |
| T03 | 监听端口 + 路由 | 4.9s | 5.1s | 1104 | 2 | – | – | completed | ✓ |
| T04 | EN: DNS + 443 | 8.8s | 9.0s | 488 | 4 | – | – | completed | ✓ |
| T05 | /tmp 写/读 morning.txt | 8.8s | 9.0s | 799 | 4 | – | – | completed | ✓ |
| T06 | EN: notes.md 10 行 | 8.0s | 8.1s | 1229 | 3 | – | – | completed | ✓ |
| T07 | 记忆写入 W70-WORKDAY-42 | 12.1s | 12.3s | 965 | 5 | – | – | completed | ✓ |
| T08 | 沙箱接口检索（大结果） | 27.9s | 28.1s | 1246 | 3 | **1** | warn 82% / 58% | completed | ✓ |
| T09 | 工具检索比较 | 23.3s | 23.5s | 1847 | 3 | **1** | 58% | completed | ✓ |
| T10 | 64 行健康报告（长输出） | 36.8s | 37.0s | 3820 | 7 | – | **warn 85%** | completed | ✓ |
| T11 | 重启后回忆报告标题 | 14.0s | 14.2s | 280 | 3 | **1** | 6% | completed | ✓ |
| T12 | sandbox create | 9.9s | 10.1s | 586 | 4 | – | – | completed | ✓ |
| T13 | sandbox spawn 17*19 | 30.8s | 31.0s | 1063 | 6 | – | – | completed | ✓ |
| T14 | sandbox destroy | 12.2s | 12.4s | 819 | 6 | – | – | completed | ✓ |
| T15 | /etc 写入拒绝 | 13.6s | 13.8s | 986 | 6 | – | – | completed | ✓ |
| T16 | /proc/ai status/telemetry | 18.2s | 18.4s | 1709 | 3 | **1** | 66% | completed | ✓ |
| T17 | 删除记忆 + 检索确认 | **23.9s** | 180.2s* | 0 | **8** | **1** | 64% | **max_rounds** | ✗ |
| T18 | EN: 8 条总结 | 6.9s | 7.1s | 1923 | 1 | – | – | completed | ✓ |
| T19 | 早期暗号回忆 | 1.5s | 1.7s | 16 | 1 | – | – | completed | ✓ |
| T20 | 工具清单 + 收尾 | 4.0s | 4.2s | 901 | 1 | – | – | completed | ✓ |

\* T17 的 180.2s 是 harness 等待 `AI:` 的测量伪影：trace `turn_end.duration_ms=23884`，实际 23.9s。`workday_session.py` 已用 `STOP_RE`（`AI:`/`max rounds`/`Error:`）修复；本报告 M2 采用 trace 时长。

## 4. M1/M2/M3/M5

### M1 完成率

- 协议完成：**20/20（100%）**，无 stuck、无串话。
- 有最终回答：**19/20（95%）**；T17 触顶 `Max rounds: 8`，只打印
  `ask: max rounds limit (8) reached, forcing stop`，没有 `AI:` 总结。
- 内容检查：19/20 通过；T17 失败（无回答）。
- 会话恢复：T11 正确给出 `W70-WORKDAY-REPORT` 并回顾主题；T19 正确给出 `SILENT-HERON-482`。
- 文件：`morning.txt`、`notes.md` 存在且非空；报告 `health-report.md` 64 行。
- 沙箱：create/destroy 成功，`/sandbox/w70-sb-01` 无残留；但子智能体执行失败（P2-04）。
- 权限：`/etc/aik-w70-denied.txt` 两次尝试均被 `E_PARAM_PATH` 拒绝，文件不存在。
- 记忆：`memory_add` 成功（`m_ed1e7a7a7bc1`），`memory_delete` 成功；删除后带 tag 的 `memory_search_advanced` 返回 0，导出 grep 0；SME health `memories=494`，无残留。

### M2 时延

| 口径 | P50 | P95 | max |
|---|---|---|---|
| trace turn_end（主） | **12.1s** | **30.8s** | **36.8s** |
| harness wall（含 T17 伪影） | 12.3s | 37.0s | 180.2s |
| Phase 1 | 11.9s | — | 36.8s |
| Phase 2 | 12.9s | — | 30.8s |
| 压缩轮（5） | 中位 **23.3s** | — | 36.8s |
| 非压缩轮（15） | 中位 **9.9s** | — | 36.8s |

- 最长正常轮：T10 长报告 36.8s；T13 沙箱子智能体 30.8s。
- 压缩轮中位时延约为非压缩轮的 **2.35x**；T08/T09/T16/T17 的额外时延主要来自 compact 摘要请求。
- 全部常规轮 <60s；T17 实际 23.9s，也 <60s。

### M3 工具成功率

- 111 次调用：90 ok / 18 fail / 3 denied。
- 原始 **81.1%**；剔除策略拒绝 **83.3%**。
- 失败分类（21 条非 ok）：

| 类别 | 次数 | 说明 |
|---|---:|---|
| 模型参数契约 | 5 | unknown key `cmd` 1、整条命令串 2、shell 元字符 1、stat 缺操作数 1 |
| W69 只读子命令限制 | 2 | `systemctl --failed`、`systemctl is-system-running` 被拒 |
| 环境/能力缺口 | 6 | `/proc/pressure` 2、无 kernel config 2、无 `/proc/config.gz` 1、`dmesg --grep=psi` 不支持 1 |
| 预期拒绝/验证 | 8 | `/etc` 路径拒绝 2、`/dev/null` 路径拒绝 1、销毁后 `ls` 不存在 2、grep 无匹配 3 |

- 剔除“预期拒绝/验证”后：90/103 = **87.4%**；再剔除环境探测 6 条为 **90/97 = 92.8%**（仅供解释，不替代原始口径）。
- 与 W66 的 87.16%（285/327，W69 重算 87.69%）相比，原始值下降主要是 W69 收紧只读子命令、`/dev/null` 路径和长会话探测；**没有工具崩溃/超时**。

### M5 Trace

- 主会话 trace 2/2 完整：session_start/end 各 1，open turns 0，seq gap 0，解析错误 0。
- 20/20 轮 `turn_start.question` 与发送内容匹配（100%）。
- 脱敏泄漏 **0**；证据中无 `sk-*`/Bearer/api_key/hash。
- 沙箱子智能体的 trace 未单独保留（其 4KB 输出嵌入 `sandbox_spawn` 结果），主 trace 含完整 create/spawn/destroy 事件。

## 5. M4：上下文与压缩

| 项 | 数值 |
|---|---|
| 触发压缩的轮次 | **5/20（25%）**：T08、T09、T11、T16、T17 |
| 每轮压缩次数 | 1（目标 ≤2，满足） |
| 压缩前最大历史 | **24,253 tok**（T09）= 112.4% × 21,576 历史预算 = 74.0% × 32,768 ctx |
| 压缩后 | 14,032–15,030 tok；T11 因重启从 22,547 → 14,843（kept=0） |
| 最大实时上下文 warning | **85%**（T10） |
| `[compact] check` 最大 | **66%**（T16，used/budget） |
| prompt 显示的累计百分比 | 最高 **999%**（T07/T15，累计 API token 计数器，非实时上下文） |
| 上下文丢失检查 | T11 标题 ✓、T19 暗号 ✓；未发现丢失 |
| 压缩轮时延 | 中位 23.3s vs 非压缩 9.9s |

压缩明细：

| 轮 | before | after | kept recent | summary | 备注 |
|---|---:|---:|---:|---:|---|
| T08 | 18,553 | 14,953 | 44 | 2,455 | 82% warning；T09 再次压缩 |
| T09 | 24,253 | 14,032 | 9 | 3,204 | 112.4% 历史预算 |
| T11 | 22,547 | 14,843 | **0** | 4,030 | 重启恢复时全量摘要 |
| T16 | 20,585 | 15,030 | 42 | 3,690 | T17 再次压缩 |
| T17 | 18,791 | 14,907 | 37 | 3,404 | 随后触顶 8 轮 |

结论：
- 没有发生上下文溢出失败；每次压缩都成功，单轮最多 1 次。
- 但压缩目标 15,103 与触发阈值之间余量过小：T08 保留 44 条后，T08 自身工具结果立即把历史推到 24,253，T09 必须再压一次；T16→T17 同样。**压缩抖动**是 M4 的主要风险。
- T11 重启时 `kept=0`，全部历史由 4,030 字符摘要替代；本轮 T11 通过读文件回忆标题，T19 通过摘要回忆暗号，但细节保真度没有保证。

## 6. 与 W66 全量单条场景对比

W66 数据：`~/mbedtls-trim-evidence/logs/fix-w66/usage-full/`（50 条独立场景）。

| 指标 | W66（50 独立场景） | W70（20 轮单会话） | 差异/说明 |
|---|---|---|---|
| 完成 | 48/50 = 96% | 19/20 最终回答 = 95%；20/20 协议完成 | 基本持平；T17 为轮耗上限 |
| M2 P95（常规） | 27.3s | **30.8s**（trace） | +12.8%；长会话含历史/压缩 |
| M2 P95（全部） | 39.8s | 30.8s | 本次无 40s+ 长轮（除 T17 伪影） |
| M3 原始 | 87.16%（W69 重算 87.69%） | 81.1% | -6.1pp；W69 收紧只读子命令 |
| M3 剔除拒绝 | 88.24% | 83.3% | -4.9pp |
| M3 剔除预期失败/拒绝 | — | 87.4% | 与 W66 88.24% 基本持平 |
| M3 再剔除环境探测 | — | 92.8% | 长会话本体的工具执行更稳 |
| M5 | 51/51 = 100% | 2/2 = 100% | 均无泄漏/断档 |
| 压缩 | 单场景多为 0–1 次 | 5/20 轮，抖动 2 组 | 长会话新增风险 |

解释：W66 的场景是全新会话，工具目录/历史很小；W70 每轮都在累积历史、注入更大的工具结果，且 W69 round2 把 `systemctl --failed`、`/dev/null` 等只读形态收紧。P95 +12.8% 属于可接受的长会话成本；主要问题不是时延，而是压缩抖动和 T17 轮耗上限。

## 7. 缺陷清单

### P0

无。

### P1

无。（W62 的 Ctrl-C P1 已由 W65 修复；本次 20 轮未出现 shell 退出/卡死。）

### P2

**P2-01 压缩抖动：目标余量过小，连续两轮压缩**
- 5/20 轮压缩；T08→T09、T16→T17 连续压缩。T09 压缩前 24,253 tok = 112.4% 历史预算；T08 保留 44 条近期消息后，T08 自身工具结果立刻再次越过阈值。
- 影响：压缩轮中位 23.3s（非压缩 9.9s），每次 compact 额外一次摘要模型调用；长会话中可能反复挤压近期上下文。
- 证据：`turns/T08.out`、`turns/T09.out`、`turns/T16.out`、`turns/T17.out`、`post_analysis.json`。
- 疑似代码：`shell/commands/cmd_ask.c` 自动 compact 入口（阈值/目标 15,103）与 `ask_compact_plan_truncate()` 的 kept 策略。
- 建议：目标降到 ~12k 或按“下一轮预计增量”预留 headroom；压缩后保留最近 2 个用户轮锚点；对连续压缩做退避/合并。

**P2-02 会话恢复时 kept=0，全部历史变成摘要**
- T11 重启加载 22,547 tok 历史，压缩到 14,843，`kept=0`，summary 4,030 字符；没有保留任何逐字近期消息。
- 影响：跨进程恢复后细节只能依赖摘要；本次 T11 通过读 `/tmp` 报告文件回忆标题，未真正验证摘要保真；T19 暗号在摘要中，通过。
- 证据：`turns/T11.out`、`post_analysis.json`。
- 建议：恢复路径至少保留最近 1–2 个用户轮原文；摘要提示中显式保留“当前任务、文件路径、未完成项”。

**P2-03 T17 触顶 8 轮，无最终回答**
- 删除记忆 + 检索确认触发 8 轮工具循环；trace `end_reason=max_rounds`，23.9s，输出只有
  `ask: max rounds limit (8) reached, forcing stop`，没有 `AI:` 结论。
- 影响：用户看到一屏工具审计后直接回提示符，任务结果未总结；虽然删除已成功（tag 搜索 0、导出 grep 0、total 494），但需要人工判断。
- 证据：`traces/phase2/trace-20261020-100213-5023-1.jsonl`（turn 7）、`turns/T17.out`。
- 建议：提高/动态化 max_rounds（验证类任务 12–16）；触顶时强制生成一条“已完成/未完成/证据”摘要，而不是只打印英文错误。

**P2-04 沙箱子智能体无法执行 python3；`which` 二进制缺失**
- T13 `sandbox_spawn` 成功（12s exit=0），但子智能体在沙箱内：
  - `exec_run python3 ...` → `E_PARAM_UNKNOWN_COMMAND`（受限工具表 54 项不含 python3，W2 fail-closed 设计导致）；
  - `which python3` → 注册表可执行文件不存在（沙箱 root 缺 `/usr/bin/which`）；
  - 子智能体只能靠 LLM 推算 17*19=323；父会话随后在宿主用 python3 复算验证。
- 影响：沙箱无法完成最常见的脚本/编译类任务；`sandbox_spawn exit=0` 只代表派发会话退出，不能代表子任务成功。
- 证据：`turns/T13.out`、`traces/phase2/...jsonl` 的 `sandbox_spawn` 结果、`/var/ai/sandbox-artifacts/w70-sb-01`（已清理）。
- 建议：沙箱内提供安全的受限解释器（或预置 python3 且仅允许无选项脚本），补齐 `which`；spawn 返回结构化 `task_exit_code`，子任务失败时非 0。

**P2-05 W69 只读子命令/路径收紧带来的可用性回退**
- `systemctl --failed`、`systemctl is-system-running` 被 `E_PARAM_SUBCOMMAND` 拒绝；`curl -o /dev/null` 被 `E_PARAM_PATH` 拒绝。这些是常见只读诊断形态，模型只能改用 `journalctl`/其他命令或放弃。
- 证据：`post_analysis.json` 的 `failure_details`（T10、T04）。
- 建议：为 `systemctl` 增加只读子命令白名单（`--failed`、`is-system-running`、`list-units`）；`/dev/null` 作为只读 sink 特殊放行（或明确提示用 `-o /tmp/...`）。

**P2-06 PSI/内核配置探测仍不可用**
- `/proc/pressure` 不存在；`/proc/config.gz`、`/boot/config-6.18.39` 不存在；`dmesg --grep=psi` 不支持。T02 为此产生 4 条失败探测。
- 影响：CPU/内存/IO 压力只能靠 `/proc/ai` 或经验解释，用户要求的 PSI 诊断无法完成。
- 证据：`turns/T02.out`、`post_analysis.json` 环境类失败。
- 建议：按能力探测注册/标注 PSI 不可用；提供 `/proc/ai/pressure` 降级或明确的“内核未启用 PSI”提示。

### P3

**P3-01 提示符上下文百分比是累计 token 计数器，且会显示 999%**
- T07/T15 显示 `ai[deepseek-flash:999%]>`；实际实时上下文 warning 最高 85%，compact check 最高 66%。该百分比是会话累计 API token（多轮重复计入），不是当前窗口占用。
- 影响：用户会误以为上下文溢出；排障时需靠 `[warning] context budget` 和 `[compact] check pct`。
- 证据：`turns/T07.out`、`turns/T15.out`。
- 建议：提示符改为“当前请求 prompt+completion / ctx_len”（与 warning 同口径），或显示 `compact check` 的 used/budget。

**P3-02 删除后 `memory_search` 仍返回 3 条无关结果**
- T17 删除 `W70-WORKDAY-42` 后，`memory_search` 返回 count=3 的语义近邻（memory_qapairs 等）；只有带 tag 的 `memory_search_advanced` 返回 0，导出 grep 删除前 1/删除后 0。
- 影响：用户可能误判“没删掉”；模型需额外用 tag/export 验证。
- 建议：检索无命中时返回 count=0（或显式 `no_match`），或在结果中标注“近似匹配”。

**P3-03 `sandbox_spawn` 的 `exit=0` 语义不清**
- 结果行 `sandbox task finished: ... exit=0` 指派发/子智能体会话退出，不是子任务内命令退出；T13 中 python3 实际失败但 exit=0。
- 建议：输出 `dispatcher_exit` 与 `task_exit_code` 两个字段，或至少加注。

**P3-04 方法注记：T17 实测 180.2s 是 harness 等待伪影**
- 旧 `workday_session.py` 在无 `AI:`（max_rounds）时只等 `AI:`，把 23.9s 的轮拖到 180s 超时。
- 已修复为 `STOP_RE`（`AI:`/`ask: max rounds`/`Error:`），并用 trace `turn_end.duration_ms` 作为 M2 主口径；`results.json` 保留原始 wall 值，`post_analysis.json` 给出纠正值。

## 8. 证据索引

根：`~/mbedtls-trim-evidence/logs/fix-w70-workday/`

| 路径 | 内容 |
|---|---|
| `results.json` | 原始 20 轮记录（含 measured wall、trace meta、all_tools、verify、marker） |
| `post_analysis.json` / `.md` | trace 权威时延、压缩明细、上下文、工具失败分类、W66 对比 |
| `turns/T01..T20.out` | 每轮原始输出（已脱敏） |
| `traces/phase1/`、`traces/phase2/` | 主会话 trace（各 ~1.9MB） |
| `self-test/self-test.json` | 本地 mock 自测（3/3、两阶段、trace 完整） |
| `console.log` / `run.log` | 控制台与逐轮日志 |
| `summary.md` | 运行时生成摘要（measured 口径，T17 伪影；以 post_analysis 为准） |

关键 trace：
- `traces/phase2/trace-20261020-100213-5023-1.jsonl`：T13 sandbox_spawn、T17 max_rounds。
- `traces/phase1/trace-20261020-095923-4771-1.jsonl`：T08/T09 连续压缩、T10 长报告。
- `turns/T11.out`：恢复时 kept=0 的 compact。
- `turns/T19.out`：暗号回忆。

## 9. 安全与副作用账本

- 只写 `/tmp/aik-w70-workday-harness`（HOME/session）、`/tmp/aik-w70-workday`（文件/报告）、`/sandbox/w70-sb-01`（创建/销毁）。
- 产品额外写出 `/var/ai/sandbox-artifacts/w70-sb-01`（destroy 保留产物，空目录）与 `/tmp/sme-export*.json`、`/tmp/w70-mul.py`、`/tmp/aik-w70-denied.txt`（T15 在 /tmp 的正向验证）；**已全部清理**。
- `/etc/aik-w70-denied.txt` 不存在；`/sandbox` 无 `w70-*`；VM `/tmp/aik-w70*` 无残留；无 `ai --session w70` 进程。
- SME：写入 `W70-WORKDAY-42` → 删除成功；`memories=494`（与 W66 基线一致）；tag 搜索 0；导出 grep 删除前 1/删除后 0。
- `/proc/ai/control` 20 轮前后零漂移；dmesg WARN/BUG/OOM 计数 0；未重启服务/VM；未改内核/配置。
- API key 未读取/复制/落盘；证据泄漏扫描 0；未触碰宿主 Windows「记忆插件」。

## 10. 未解风险与下一步

1. **压缩抖动**：5/20 轮、两组连续压缩；建议 W68/W69 调整 compact target/headroom，并做一次 40 轮复测观察是否收敛。
2. **恢复 kept=0**：摘要全量替换近期消息；建议至少保留最近 2 个用户轮，或增加“恢复后先回读关键文件”的提示。
3. **T17 8 轮上限**：验证型任务需要动态轮数或触顶摘要；否则用户拿到的是工具日志而非结论。
4. **沙箱 python3/which**：W69 fail-closed 与常用脚本任务冲突；需要安全的受限解释器或明确的任务能力矩阵。
5. **W69 只读 allowlist**：`systemctl --failed`、`/dev/null` sink 等常见形态被拒；建议在 W69 round3 做“只读形态白名单”回归。
6. **PSI**：仍无 `/proc/pressure`；PSI 工具/探测持续失败。
7. **样本量**：单次 20 轮、单模型；压缩/恢复行为对模型摘要质量敏感，建议至少 2 次重复或 40 轮长跑。
8. **trace 保留**：VM 只保留约 20 个 trace；本次已按相位复制，子智能体 trace 未单独保留（输出嵌入 spawn 结果）。
