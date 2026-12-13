# K3-FULL — K3 轨（AI 适配加深）编年史·逐字合并本

> 生成：2026-11-09 · DOCMERGE 域 3（K1–K3 内核适配轨）纯宿主文档合并。
> 本文件由 9 份原件逐字合并而成：除本头部、目录与节间分隔行外，正文一字未改。
> 原件已归档：work/refactor/archive/docs-merged-20261109/K/（文件名不变）。
> 验证记录（节数=原件数、逐字抽查、字节数）见 DOCMERGE-K-REPORT.md / DOCMERGE-K-PROGRESS.md。

## 执行摘要（数字抄自原文；勘误以轨内最新记载为准）

- K3（2026-11-05→06，AI 适配加深，全程零内核改动）：K3a 摸底（内核暴露面 vs 用户态消费面差分）建 I-TRACK-REGISTRY 14 条（接 7/否决 2/再议 5）→ K3 设计（一个地基、三块插件）→ K3b/K3c/K3d-1/K3d-2 四波实现 → K3e 出厂收口 alpha.15.2。
- K3b（C1 修复组）：I-12 三处用户侧错线（macro_tools 4 统计路径→sysfs、model_in→model_infer、stability_collect STATS）+ I-1 apic sense 路径有意修正（sched/vfs→/proc/ai/{sched,vfs}/stats，Python 参考版同病在案）；向量重录仅 6 步、replay ALL GREEN（273 http/16 file/40 fn_probe/2 probe）；run_all 58/59（既有环境项）。
- K3c（主体工程 aistreamd，4,865 行）：常驻六路事件流（NETLINK_AI REG/EVENT + CN_PROC + RTNLGRP×5 + UEVENT + NFLOG + taskstats）→ 去重/配额 → SME 记忆（src=kernel_evt 审计锚点、lease 单实例、有界环形缓冲降级不静默）；A/B 决定性：B 20/20、A 0/20；端到端 269-772ms（<5s）；soak 4h1m RSS +0.33%、proc.written=1000 每路日限实战执行。
- K3d-1（PSI 触发源，I-7）：acpsi 新模块（默认关=逐位一致，A 侧 live 实证）；单测 102 checks 新增（合计 287 checks 0 failed）；live B 侧开窗→延迟→续开→解除全链；live 抓到并修 procfs 定长读真 bug（st_size=0 陷阱）。
- K3d-2（热插拔四级流水线 MVP，I-9）：只建议不执行——「executed」:false 硬编码字面量，C7 红线三处写死；A/B：A 侧 md5 不变零计数、B 侧 +9 行逐条对账；EVENT category 3/4/5 为预留契约（uapi 现仅到 2，真内核面留 qemu 收口）。
- K3e（收口）：ISO alpha.15.2（330,866,688B，md5 d20ad3bf24cacf226d0f2e53e567e1c9）= #64 内核（AI 符号面 1008→1014，+6 全为 K2b Med-2 读回调；16 模块零处置）+ K3 全家出厂（aikernel-streams 服务启用、hotplug.enabled=1+model 空、psi 默认关）；四阶段 install 6/6 + diskboot 12/12 + deskcheck 27/27，contentcheck 环境性崩溃经 L1 重启与台架双 bug 修复后复跑 75/75 全 True（K3-LOG 2026-11-06 终收口记载，定案勘误）；K3 专项 live 五项全真跑取证（含 191/191 advisory executed:false 全量 C7、ACT→EVENT→SME decision_id 双证、sense sched/vfs 出厂形态 200）。
- 终收口：commit 4f94016（46 文件 +8,858/−54）+ tag k3-ai-adapt；快照 aikernel-src-20261106-k3.tar.gz（69,017,852B）L1+宿主双份；观察期支线 I10-METRIC 设计完成（I-10 再议→设计就绪，转接条件四条在册）。

## 目录（时间序；各节为原件全文逐字收录）

- §1 K3-DESIGN.md（2026-11-05）— K3 设计：AI 适配加深（一个地基三块插件）
- §2 K3B-REPORT.md（2026-11-05）— C1 修复组（I-12 三处错线 + I-1 sense 路径有意修正）
- §3 K3C-REPORT.md（2026-11-05）— 常驻事件流 → SME 记忆守护 aistreamd（I-5+I-4+I-6）
- §4 K3D1-REPORT.md（2026-11-05）— autocondense PSI 触发源（I-7）
- §5 K3D2-REPORT.md（2026-11-05）— 热插拔事件→AI 四级流水线（I-9 MVP，只建议不执行）
- §6 K3E-RECON.md（2026-11-05 18:50）— ISO alpha.15.2 侦察简报（主会话亲查）
- §7 K3E-REPORT.md（2026-11-05/06）— K3 收口：ISO alpha.15.2 四阶段 + K3 专项 live 台架
- §8 K3-LOG.md（2026-11-05→06）— K3 执行日志（含终收口、I10-METRIC 支线）
- 附录 K3-SURVEY.md（2026-11-05）— K3 摸底报告（K3a：暴露面 vs 消费面差分）

---

## §1 K3-DESIGN.md（2026-11-05 · 原件全文逐字收录）

# K3-DESIGN（AI 适配加深）— 2026-11-05

> 依据：`I-TRACK-REGISTRY.md`（K3a，14 条：接 7/否决 2/再议 5）+ `K3-SURVEY.md`。
> 硬约束（TASK-BOOK §12）：每项 lease/审计/回滚配套；每改动 A/B；总闸关闭时与
> 上游一致（本轮"接"项全部 C1/C2 用户态，零内核改动，护城河自动满足）。

## 原则

1. **先让现有面说真话，再造新面**：错线修复（I-12）与半消费修复（I-1）
   先行——I-5/I-9 的验收数字依赖这些统计。
2. **一个地基，三块插件**：常驻订阅守护（K3c）是主体；PSI 触发（K3d-1）与
   热插拔流水线（K3d-2）共享同一守护，不重复造轮子。
3. **能力真实**：所有新链路端到端可验（事件→记忆→检索；压力→触发；
   热插拔→建议记录），不做桩、不静默降级。

## K3b — C1 修复组（先决小修，已拍板执行）

**改动面（全部用户态字面量/路径，无内核改动）**：
1. I-12a `agent/ai/tools/macro_tools.c:292-295`：4 个统计路径
   `/proc/ai/stats_*` → `/sys/kernel/ai/stats/*`（内核真实属性，
   ai_sysfs_stats.c:61-88）。
2. I-12b `macro_tools.c:816`：`/sys/kernel/ai/model_in` → `model_infer`
   （ai_sysfs.c:599，0200 写口）。
3. I-12c `build/monitor/stability_collect.py:32`：`/proc/ai/stats` →
   读 `/sys/kernel/ai/stats/` 全属性拼装（保持原输出形态 STATS=…|…）。
4. I-1 `agent/ai/apic/apiv2.c:601/604`：`sched` → `/proc/ai/sched/stats`、
   `vfs` → `/proc/ai/vfs/stats`（0444 真实文件；classify 0644 是写 pid
   查询口，不进 GET sense；vfs/rates 可作后续新增 what 值，本轮不加）。

**有意修正在案（I-1）**：Python 参考版同样指目录（parity 向量
`sense_present` fixture 把路径造成普通文件才录出 200，`sense_absent` 录
500）——真机 `/sense?what=sched|vfs` 自 Python 时代起恒 500。修复=有意
修正（先例：T4 PUT /config 嵌入闸门），须：改表 + 重录 sched/vfs 相关
向量（fixture 造新路径文件）+ PARITY 文档标注差异。JSON 响应 schema
不变（只换数据源路径）。

**验收（我亲跑）**：
- 重建 apic（flock /tmp/aik-build.lock，-Wall -Wextra -Werror 零诊断）；
- aikapi 重放全绿（原 273 步中 sched/vfs 相关步骤按新 fixture/期望更新，
  其余零位移）；缺席场景仍 500 sense_unreadable；
- qemu 工厂内核实跑：`curl /sense?what=sched|vfs` 返回 200 且内容与
  `/proc/ai/sched/stats`、`/proc/ai/vfs/stats` 一致（live 验收优于 fixture）；
- macro_tools 健康检查 4 项返回真实数字（对拍 /sys/kernel/ai/stats/*）；
  verify step2（model_infer）成功；
- stability_collect STATS 非空；
- run_all 不低于 58/59；check_aikd_e2e.py 全绿。

## K3c — 常驻事件流 → SME 记忆（I-5+I-4+I-6，主体工程；待用户拍板范围）

**目标**：把"按需拉"变"常驻推"：一个 C 守护（暂名 `aistreamd`，最终名
设计时定）常驻订阅 NETLINK_AI SENSE+EVENT（复用 ai_streams.c 订阅器代码），
六路事件（进程/文件/网络 + PSI/设备/CPU）按配额筛选后 POST /memories 写入
SME（C 版 36 路由既有面），决策事件（AI_NL_EV_POLICY 含 decision_id）同流入。
autocondense/agent 检索即得历史上下文。

**配套（硬约束逐条）**：
- **lease**：订阅守护单实例锁（/run/aistreamd.pid + flock）；写 SME 速率
  配额（每分钟 N 条、日上限 M 条、单事件类别去重窗口）防记忆洪泛；
- **审计**：每条写入带来源标记（src=kernel_evt:类别）与 decision_id
  （有则带）；守护自身日志落 journal；
- **回滚**：systemctl stop/disable 即回现状；写入的记忆可按 src 标记
  批量删除（SME 既有 API）；内核零改动。
- **A/B**：A=无守护（现状，SME 无内核事件记忆）；B=有守护。决定性计数：
  B 侧 SME 检索命中内核事件 ≥95% 注入样本；A 侧 0。soak 24h 内存平稳。
- **降级诚实**：SME 不可达时事件暂存有界环形缓冲（丢旧不丢新，日志告警），
  不静默吞。

**验收（我亲跑）**：事件→记忆端到端 <5s；检索命中；配额生效（超限拒写
日志可见）；qemu 与 L1 双环境；run_all 不降。

## K3d — 同地基插件（待 K3c 落地后逐个拍板）

1. **I-7 PSI→压缩触发**（C2）：autocondense acsignals.c 加 PSI 触发源
   （读 /proc/pressure 每 N 秒，或消费守护的 AI_EV_PSI——设计时二选一，
   倾向后者避免双订阅）；开关默认关（config 置 0 回纯轮次/水位逻辑）；
   验收=stress 压力下触发序列与基线一致 + PSI 缺失时诚实降级日志。
2. **I-9 热插拔四级流水线**（MVP=C2 只建议不自动 act）：qemu CPU 上下线/
   virtio 盘插拔 → sense 事件 → model_infer（真前向）→ policy/think →
   建议记录落 decisions 审计链；**不自动执行任何 act**；设备移除类动作
   永不自动化（C7 红线写死在代码注释与文档）。

## T8 — Parquet 落盘链 C 化（与 K3c 协同，格式待用户拍板）

事实（T8-PREP.md）：出厂镜像 Parquet 链已断（C aikerneld-api 只透读，
无 python3 跑 aikd_lib.py）。两案：
- **A（推荐）保留 Parquet 兼容**：writer-only C（3 套固定 schema、单
  row group、PLAIN+snappy），pyarrow 读回即验收，保住「AI 训练直接消费」
  数据契约；常驻守护（K3c）顺带承担落盘，订阅→记忆→落盘一体的自然宿主。
- **B 换存储**（SQLite/JSONL+导出器）：省实现但破坏文档化契约。

## 不进本轮（登记在册）

I-8 扩内核调度注入面（等 K3c 观察期命中率证据）；I-11 cgroup 配额
（等多租户）；I-2 rate=（等订阅者成型顺手接）；I-3/I-13/I-14（低值/否决）。

## 阶段门

K3b 完成（亲验全绿）→ 用户拍板 T8 格式 + K3c 范围 → K3c 实现（A/B +
soak）→ K3d-1/K3d-2 逐个验收 → K3 收口（tag + 快照 + 出厂整合含 #64
内核一并进下轮 ISO）。

---

## §2 K3B-REPORT.md（2026-11-05 · 原件全文逐字收录）

# K3B-REPORT — C1 修复组（I-12 三处用户侧错线 + I-1 sense 路径有意修正）

> 执行：K3b 实现智能体，2026-11-05。基线：L1 `~/aikernel-repo-alpha11` @ `a7be37d`（开工时工作区 clean，已核对）。
> 零内核改动；未 commit（留主会话收口）。本报告全部结论均附亲跑证据；诚实红线照守。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| 4 处代码修复（I-12a/b/c + I-1） | ✅ 已落 L1，diff 见 §1 |
| apic 构建（-Wall -Wextra -Werror） | ✅ clean all 零诊断 rc=0 |
| macro_tools 链（tests/test_macros + 主 shell） | ✅ 19/19 全过；新增代码零诊断（遗留 1 条**存量**告警，见 §5.3） |
| 向量重录（I-1 配套） | ✅ 仅受影响 6 步 + fixture 布局；replay 全量 **ALL GREEN**（273 http/16 file/40 fn_probe/2 probe，race 2 与历史一致）；negative 3/3 检出；向量自检 PASS |
| `run_all.sh` | **58/59**（唯一 FAIL=audit_capabilities 覆盖率 91.8%<92.0%，**改动前 pristine 树逐字相同**，为 K2B-REPORT 已隔离注明的环境条件项，非本棒回归） |
| `check_aikd_e2e.py` | ✅ **ALL PASS**（8.6s） |
| L1 实跑 | L1 无 AIKernel 内核（通用 6.8.0-138，/proc/ai、/sys/kernel/ai 均不存在）→ 用户态 mock（私有 mount namespace）验证全过，见 §4；**内核面（真数字对拍/curl 200/model_infer 真推理）留主会话 qemu 验收**（按派发词未自行加载内核模块） |

## 1. 改动 diff 摘要（前后对照）

仓库内 3 文件（`git diff --numstat`：apiv2.c +7/-2、macro_tools.c +113/-30、stability_collect.py +6/-1；另有 parity 台架 3 文件见 §3）。

### I-12a `agent/ai/tools/macro_tools.c` 健康检查 4 项统计路径

```diff
-		{ "decisions_total", "/proc/ai/stats_decisions_total" },
-		{ "decisions_hit", "/proc/ai/stats_decisions_hit" },
-		{ "telemetry_emitted", "/proc/ai/stats_telemetry_emitted" },
-		{ "telemetry_dropped", "/proc/ai/stats_telemetry_dropped" },
+		/* K3b(I-12a)：4 项统计真实位置在 sysfs…（注释） */
+		{ "decisions_total", "/sys/kernel/ai/stats/decisions_total" },
+		{ "decisions_hit", "/sys/kernel/ai/stats/decisions_hit" },
+		{ "telemetry_emitted", "/sys/kernel/ai/stats/telemetry_emitted" },
+		{ "telemetry_dropped", "/sys/kernel/ai/stats/telemetry_dropped" },
```

- 内核核对（亲读 `AIKernel/core/ai_sysfs_stats.c:168-178`）：`/sys/kernel/ai/stats/` 共 8 属性，4 项目标属性均存在，格式 `sysfs_emit("%llu\n")` 单值。sysfs 值格式与旧预期（`/proc/ai/stats_*` 从不存在，无旧真格式）无冲突：`read_file_max` + `chomp` 后为纯数字串，**解析/输出形态零改动**（"unavailable" 分支照旧）。
- 健康检查其余 4 项（/proc/ai/status|control|hitrate|latency）经核对内核 `ai_procfs.c:540-546` 均真实存在，不动。

### I-12b `macro_tools.c` m_model_verify（按内核契约修调用侧）

旧代码 3 处不符内核真实契约（契约均亲读内核源核对）：

| 步 | 旧写法 | 内核真实契约（依据） | 新写法 |
|---|---|---|---|
| step1 | `sysfs_set` 写 `/sys/kernel/ai/model_load` value=**绝对路径** | model_load 只收**模型名**，白名单 `[A-Za-z0-9._-]` 拒 '/'（K2b K1B-25，ai_startup.c:138-234），按 `<ai.model_path>/<name>.bin` 装载 | value=**basename 去 .bin 的模型名**（本地同白名单校验先行拒绝并给人话错误） |
| step2 | 写 `/sys/kernel/ai/model_in` value=`"aik-w78-verify"`（仅名字，无输入） | 属性实际名 **model_infer**；value=`"name hex..."`（float32 小端输入向量，ai_sysfs.c:500-577）；空 hex→EINVAL；ai_mlp_infer 只要求字节数 ≥ in_dim×4、多余忽略（ai_model_mlp.c:248-262） | `/sys/kernel/ai/model_infer` value=`"name " + 495×"00000000"`（0.0f 探针；5+1+3960=3966+\n 单次写 ≤ PAGE_SIZE） |
| step4 | 写 model_load value="0"（卸载） | 卸载节点是 **model_unload** 按名卸载（ai_sysfs.c:136-156） | `/sys/kernel/ai/model_unload` value=模型名 |

**通道修正（重要，发现于核对）**：旧代码经 `sysfs_set`（exec_sysfs_dyn）写三节点——该通道为可回滚性**写前读旧值**，而 model_load/model_infer/model_unload 均 0200 无 show，读旧值必失败→拒写（即使路径改对也写不进）。注册表 sysfs-write 通道（exec_sysfs_write，即 sysfs_write_model_load/infer/unload 三件 W1 工具）对该类节点是 fopen("w")+value+'\n' 直写不回读。新代码照后者机制在 macro_tools 内实现 `m_sysfs_wo_write()`（单次 write value+'\n'，同 `~/w1k-model/mlp_verify.sh` 的 echo > node 先例）。model_verify 自身 W1 过闸，节点面与 sysfs_write_model_*（W1）同级，无旁路；exec_sysfs_write 为 static 不便复用、嵌套 tool_executor_run 会扰动外层 lease/trace 态，故未走这两条路。

step2 标签同步 `model_in:` → `model_infer:`；step1 标签附模型名。返回值语义不变（step1 成败定 rc）。

### I-12c `build/monitor/stability_collect.py:32` STATS 采集

```diff
-echo "STATS=$(tr '\n' '|' < /proc/ai/stats 2>/dev/null | head -c 600)"
+echo "STATS=$(d=/sys/kernel/ai/stats; if [ -d "$d" ]; then out=; for f in "$d"/*; do [ -f "$f" ] || continue; k=${f##*/}; v=$(cat "$f" 2>/dev/null | tr '\n' ';'); out="$out$k=$v|"; done; printf '%s' "$out" | head -c 600; fi)"
```

- 保持 `STATS=` 字段名与管道分隔风格；逐属性 `key=value;|`（值内换行→`;`，避免与属性间 `|` 冲突——仅 ai_actions 多行受影响）。
- 属性缺失/读失败 → 该键留空占位 `key=|`（cat 失败 v 空）；整目录缺失 → STATS 空（占位保留）；均 `2>/dev/null` 不抛异常。
- 600 字节截断保留（8 属性实测约 500 字符内）。

### I-1 `agent/ai/apic/apiv2.c` SENSE_WHAT 表

```diff
-	{ "sched", "/proc/ai/sched" },
+	{ "sched", "/proc/ai/sched/stats" },
 	{ "chains", "/proc/ai/chains" },   （不动）
-	{ "vfs", "/proc/ai/vfs" },
+	{ "vfs", "/proc/ai/vfs/stats" },
```

- 只改两行字面量（附注释块说明有意修正性质）；响应 JSON schema 不动。
- 内核核对：`/proc/ai/sched/stats` 0444（ai_sched_procfs.c:181）、`/proc/ai/vfs/stats` 0444（ai_vfs_procfs.c:164）；classify（0644 写 pid 查询口）与 vfs/rates 未进 GET sense，符合 K3-DESIGN 决定。
- **有意修正定性**：Python 参考版（agent/ai/api/aikernel-api:90/93）同样指目录，真机 /sense?what=sched|vfs 自 Python 时代起恒 500（K3-LOG 2026-11-05 亲验）。先例：T4 PUT /config 嵌入闸门（PARITY-REPORT §5.4）。

## 2. 构建输出关键行（全部 flock /tmp/aik-build.lock 串行）

```
$ make -C agent/ai/apic clean all        # CFLAGS 含 -Wall -Wextra -Werror
cc -Wall -Wextra -Werror -std=c11 ... -c -o apiv2.o apiv2.c
cc -Wall -Wextra -Werror ... -o aikerneld-api apimain.o libaikapi.a ...
BUILD-RC=0                                # 零诊断（-Werror 下任何警告即失败）

$ make -C agent/ai/tests test_macros      # 宏工具单测（19 检查）
test_macros: all pass                     # 含 kai-healthcheck-json（新路径下）
# 诊断计数：5 条 warning 全部为存量（test_macros.c 自身 strdup 桩 ×4 +
# macro_tools.c:642 m_schedule_create format-truncation，改动前即有）；
# 本棒新增代码 0 诊断（首版曾引入 1 条 format-truncation，已改 memcpy+显式
# 超长拒绝消掉，见 PROGRESS）

$ make -C agent/ai                        # 主 shell 增量（macro_tools.o 重编）
[LINK] ai -> aikernel-shell (build dir)   # RC=0；同上仅存量 642 告警 + 静态链接
                                          # getaddrinfo 链接器提示（存量）

$ make -C agent/ai/smehttp -j1            # e2e 前置：aikd 重建（-Werror 零诊断）
cc -Wall -Wextra -Werror ... -o aikd ...
```

## 3. 向量重录（I-1 有意修正配套）

**台架改动（`~/aikernel-longterm/parity/`，3 文件）**：
1. `rec/record_aik_v2.py` SENSE_FILES：`"sched": ""` → `"sched/stats": ""`、`"vfs": b"\xff\xfeok测\n"` → `"vfs/stats": …`（内容逐字节不变，仅键换新路径；build_fake_procai 本就支持嵌套 rel 建目录）+ sense_present notes 追加说明。
2. 新增 `rerecord_k3b_i1.py`（重录器，支持 --dry-run；期望值锚定说明见文件头）。
3. `vectors/aikapi/v2.vectors.json`：仅受影响内容更新（对照备份 /tmp/v2.vectors.json.bak-k3b 逐项核对）：
   - sense_present：steps `sched-empty`/`sched-empty-limit`/`vfs-badutf8`/`vfs-limit-2` + files 快照（procfake/ai/{sched,vfs} 两普通文件 → {sched,vfs}/stats）+ dirs + notes；
   - sense_absent：steps `sched`/`vfs` + notes（无 fixture，files/dirs 原样）；
   - meta.extra_notes 追加重录标注；序列化与录制器同款（indent=1, ensure_ascii=False, 无尾换行）。
   - **其余 9 个场景（v2 共 11 场景）、其余步骤、v1/misc 两文件：字节不动**（程序化 diff 逐场景核对为 unchanged）。

**受影响用例前后对照（重录实测）**：

| 用例 | 前（旧 fixture/旧路径） | 后（重录） |
|---|---|---|
| sense_present/sched-empty | 200 `{"what":"sched","node":"/proc/ai/sched",…,"total_bytes":0,"content":""}` | 200 同 schema，`node":"/proc/ai/sched/stats"`，其余逐字不变 |
| sense_present/sched-empty-limit | 200（limit=1 不截，空串） | 200 同上（node 换新路径） |
| sense_present/vfs-badutf8 | 200 content=`"��ok测\n"` total_bytes=6 | 200 同 content/total_bytes，node→/proc/ai/vfs/stats |
| sense_present/vfs-limit-2 | 200 truncated=true content=`"��"` | 200 同，node 换新路径 |
| sense_absent/sched | 500 sense_unreadable `[Errno 2] … '/proc/ai/sched'` | **仍 500**（重跑确认 ENOENT 成立），文案路径→'/proc/ai/sched/stats' |
| sense_absent/vfs | 500 `…'/proc/ai/vfs'` | **仍 500**，路径→'/proc/ai/vfs/stats' |

**期望值锚点（有意修正的如实声明）**：Python 参考版表未改（只读冻结），对改后 fixture 跑参考版会得 500 IsADirectoryError——故上述 6 步期望为**修复后 C 实现实测**（C-anchored），非参考版录制。已在 PARITY-REPORT §10 + 场景 notes + meta.extra_notes 三处标注。

**重放结果**：
```
$ python3 -B replay_aikapi_http.py            # 全量三套（复跑 3 次结果一致）
  （29 场景全 ok）sense_absent ok steps=18 / sense_present ok steps=16 …
  stats: {'http': 273, 'file': 16, 'fn_probe': 40, 'probe': 2} race_accepted: 2
  ALL GREEN
$ python3 -B replay_aikapi_http.py --negative
  NEGATIVE CHECK PASS (3/3 检出)
$ python3 -B rec/check_aik_vectors.py         # 向量自检
  SELF-CHECK PASS
```

**PARITY-REPORT.md（L1+宿主双份，md5 一致 3c0f47bc…）**：§5 增第 5 条允许差异（指向 §10）+ 新增 §10「K3b 有意修正」完整小节（性质/受影响用例清单/锚点说明/复现命令），格式循 T4 先例。

## 4. L1 实跑与 mock 证据

**L1 内核形态**：通用 Ubuntu 6.8.0-138-generic，`/proc/ai/`、`/sys/kernel/ai/` 均不存在，无 AIKernel 模块。按派发词**未自行加载内核模块**——真数字对拍 / curl 200 / model_infer 真推理等内核面验证**留主会话 qemu 验收**。qemu 本棒未跑（可选项，未做，原因如上）。

**用户态 mock（私有 mount namespace：tmpfs over /sys/kernel，进程退出即消，零真实文件系统写入）**：

1. I-12a 健康检查（伪 stats 树 ground truth 47/12/123456/3）：
```
{"status":"unavailable","control":"unavailable","hitrate":"unavailable","latency":"unavailable",
 "decisions_total":"47","decisions_hit":"12","telemetry_emitted":"123456","telemetry_dropped":"3"}
```
   → 4 项新路径取值与伪树逐字一致；4 项 /proc/ai/* 无内核时诚实 unavailable（路径本就正确，见 §1 核对）。
2. I-12b model_verify（伪 0200 节点为普通文件，事后 cat 捕获写入字节）：
```
step1 model_load(model): OK: 已写入 /sys/kernel/ai/model_load <- model        # 捕获: "model"
step2 model_infer: OK: … <- model 00000000…（495 组）                          # 捕获: 3967B 单次写（含\n）
step3 model_out: model=model out_len=16 hex=00000000                           # 读回伪节点内容
step4 model_unload: OK: … <- model                                            # 捕获: "model"
```
   → 三节点写入与内核契约逐字节一致（name / "name hex…" / name），3966B 值 +\n ≤ PAGE_SIZE。
3. I-12c STATS 片段（伪 8 属性树）：
```
STATS=ai_actions=cwnd_clamp_hits: 0;aiguard_freq_requests: 9;|decisions_hit=12;|decisions_hitrate_permille=255;|decisions_total=47;|runtime_state=2;|telemetry_dropped=3;|telemetry_emitted=123456;|telemetry_sampled_skip=255;|
# 删一属性后：该键缺席、其余原样、不报错；目录缺失：STATS=（空，不报错）
```

**回归**：
```
$ bash agent/ai/tests/run_all.sh（flock 串行）
SUMMARY: pass=58 fail=1  FAILED: audit_capabilities
# /tmp/aik-audit.log：W75 CHECK FAIL - read coverage 91.8% < 92.0% (absent: FS-06,FS-07,FS-09,FS-10,DISK-03,MEM-07,DT-06,DT-09)
# 判定非本棒回归：git stash 后 pristine 树跑同一检查**逐字相同输出**（W75 同清单）；
# 与 K2B-REPORT §用户态回归记载的宿主形态基线 58/59 完全一致（59/59 需工厂 VM 形态）。

$ python3 -B check_aikd_e2e.py（aikd 需先 make -C agent/ai/smehttp 重建，本棒重建零诊断）
RESULT: ALL PASS (8.6s)     # NOTES 4 条均为文件头已声明白名单项（区域几何非确定等）
```

## 5. 遗留问题 / 新发现（只登记，未顺手修）

1. **【新发现】gen_registry.py model_verify 工具描述过时**：`gen_registry.py:1839` 描述仍写 "model_load(path)→model_in(固定探针)"，与内核契约及本棒新实现不符；tools.json/tools.openai.json 同文（注册表再生成属主会话收口域，未动）。
2. **【新发现】gen_registry.py model_load 工具 value 描述"模型名或路径"过时**：`gen_registry.py:1180` 允许"路径"字样，K2b 起内核白名单拒 '/'，传路径恒 AI_ERR_INVALID_ARG（K1B-25 语义收紧的文档面遗留）。
3. **存量告警**：macro_tools.c:642（m_schedule_create，format-truncation）——改动前即有，tests/Makefile 无 -Werror 故未拦；非本棒引入，未修。
4. **sysfs_set 通道对 0200 节点结构性不可写**（写前读旧值必败）——本棒在 macro_tools 内绕开（照 sysfs-write 通道机制）；若日后其他调用方需写 model_* 三节点，同样不能走 sysfs_set。已写进代码注释，此处登记备查。
5. **内核面验证欠账**（环境使然，非缺陷）：健康检查真数字对拍、/sense?what=sched|vfs 真机 200 与 /proc/ai/{sched,vfs}/stats 内容一致、model_infer 真前向（qemu 有已装载模型时）——全部留主会话 qemu 亲验（派发词明示该域归主会话）。
6. **仓库工位卫生**：apic/ 下 `aikerneld-api` 二进制与 8 个 .d 依赖文件、smehttp/aikd、tests/ 测试二进制为本棒构建产生的 untracked 产物（基线时不存在；保留供主会话复跑验证）；/tmp 留证：k3b-runall.log、k3b-test_macros-build*.log、k3b-main-build.log、v2.vectors.json.bak-k3b、k3b_hc_probe(.c)、k3b_stats_mock.sh。
7. **并行工位提示**：本棒执行期间（11:02-11:20 起）另一智能体在同仓库开工 K3c（agent/ai/Makefile +33、新 agent/ai/aistreamd/、factory/ 两配置文件，mtime 均晚于本棒最后落盘 11:02:39；本棒两次 git stash/pop 均在其改动前完成，无交叉污染）。**本棒改动仅上述 3 仓库文件 + parity 台架 3 文件**，Makefile/aistreamd/factory 变更与本棒无关，请主会话按文件集分账。

## 6. 交付物清单

- L1 仓库（未 commit）：`agent/ai/apic/apiv2.c`、`agent/ai/tools/macro_tools.c`、`build/monitor/stability_collect.py`。
- L1 parity 台架：`rec/record_aik_v2.py`（fixture 新路径）、`rerecord_k3b_i1.py`（新）、`vectors/aikapi/v2.vectors.json`（局部重录）。
- 文档：`~/aikernel-longterm/PARITY-REPORT.md` §5.5 + §10（宿主 work/refactor/PARITY-REPORT.md 同步，md5 一致）。
- 宿主：本报告 + `K3B-PROGRESS.md`（边做边写）。

---

## §3 K3C-REPORT.md（2026-11-05 · 原件全文逐字收录）

# K3C-REPORT — 常驻事件流 → SME 记忆守护 aistreamd（I-5+I-4+I-6）

> 智能体：K3c 实现智能体。基线：L1 `~/aikernel-repo-alpha11` @ `a7be37d`。
> 全部命令与输出在 L1 实跑（LC_ALL=C）；过程日志见 `K3C-PROGRESS.md`。
> 红线遵守：SME 写入=真 HTTP 调用（memory/sme_client.c 复用），订阅=真
> socket；mock 仅出现在测试且逐处标注。**本报告不自报验收——主会话
> 将亲跑 A/B 与 soak 复核，全部复跑命令在 §8。**

---

## 1. 交付物清单（L1 仓库内，未 commit）

| 路径 | 内容 |
|---|---|
| `agent/ai/aistreamd/`（新建，4865 行） | aistreamd.c(主) as_streams.c as_event.c as_quota.c as_ring.c as_sme.c as_stats.c as_conf.c as_util.c + 对应 .h；Makefile；aistreamd.conf（全注释样例）；tests/（6 单测 + ai_inject 注入器） |
| `factory/etc/systemd/system/aikernel-streams.service`（新建） | Type=simple，ExecStart=/usr/local/sbin/aistreamd --conf /etc/aikernel/aistreamd.conf，Restart=on-failure |
| `factory/etc/aikernel/aistreamd.conf`（新建） | 出厂默认（=规格默认值） |
| `agent/ai/Makefile`（唯一修改） | 文件末追加独立目标段（aistreamd / aistreamd-test / aistreamd-clean / install-aistreamd），既有规则零改动，**不挂 all** |

`git status --porcelain` 中我的痕迹仅上述四组；apic/apiv2.c、tools/
macro_tools.c、build/monitor/stability_collect.py 为并行智能体 K3b 的
修改（非本人）。禁改清单（AIKernel/、kernel-overlays/、runtime/、
build/、~/linux-*、138）全程未触碰；未 commit。

## 2. 架构（文字版）

```
                    ┌────────────────────────── aistreamd（单进程单线程 root）──────────────────────────┐
 内核六路事件面      │                                                                                      │
 ────────────────►  │ socket 层（as_streams.c，poll 多路）                                                  │
 NETLINK_AI 31      │   event:  REG→EVENT 常驻（真协议，复用 ai_netlink_client.c）                        │
   REG(18)/EVENT(19)│          AI_MOCK_PROTO=2 时换 NETLINK_USERSOCK 测试通道（跳过 REG，journal 明示）    │
 CN_PROC            │   proc:   NETLINK_CONNECTOR + MCAST_LISTEN                                           │
 RTNLGRP×5          │   net:    NETLINK_ROUTE 组播位掩码+成员加入双保险                                     │
 KOBJECT_UEVENT     │   uevent: 原始文本协议（verb@devpath + KEY=VAL）                                      │
 NFNETLINK_LOG      │   nflog:  PF_BIND+BIND 组 0，内核单播                                                 │
 TASKSTATS(genl)    │   taskstats: 非推送——周期采样（默认 30s，/proc 扫 pid≤256，32/批请求-应答聚合）     │
                    │        │ 每事件                                                                         │
                    │        ▼                                                                              │
                    │ 规范化（as_event.c）："[kern] <stream> <category> <k=v>"（冻结）                     │
                    │        + digest=FNV-1a64(stream|category|line) + ts(墙钟ms) + severity                │
                    │        ▼                                                                              │
                    │ 去重窗口（10s，conf）：首条立即放行（保 <5s 端到端）；窗口内同 digest 计数；           │
                    │        到期聚合补写一条 line+" repeats=N"（metadata.count=N+1）                       │
                    │        ▼                                                                              │
                    │ 配额（as_quota.c，lease）：①滑动 60s 全局速率（默认 60/min）②全局日限（5000）         │
                    │        ③每路日限（1000）——拒绝=计数+journal 限频告警（不静默）                        │
                    │        ▼                                                                              │
                    │ SME 写入（as_sme.c→memory/sme_client.c 的 sme_add_ex，真 HTTP POST）：               │
                    │   text=一行文本；metadata={src:kernel_evt,ts,stream,category,severity,digest,        │
                    │   (count),(decision_id)}；tags=[kernel_evt,stream:<名>,cat:<分类>]；                 │
                    │   importance=0.3(conf)；source=kernel_evt                                             │
                    │        │ 2xx                                                                          │
                    │        ├──written++ ──► SME（127.0.0.1:8000，smehttp/aikd C 服务端 36 路由）          │
                    │        └──失败──► 有界环形缓冲（as_ring.c，默认 4096 条，丢旧不丢新+计数+限频告警）    │
                    │                     └─SME_RETRY_SEC(5s) 周期按序补写（首个失败即停，保序）             │
                    │                                                                                      │
                    │ lease：flock /run/aistreamd.lock + /run/aistreamd.pid（第二实例非 0 退，journal 说明）│
                    │ 审计：stderr→journald（"aistreamd: " 前缀，desktopd 风格）；stats 原子写              │
                    │   /run/aistreamd.stats：每路 received/filtered_dedup/filtered_quota/written/          │
                    │   buffer_dropped + state(running|stopped|disabled)——周期 10s+SIGUSR1+退出终笔         │
                    │ 信号：SIGTERM/INT=优雅退出（关 socket→环形尽力补写→终笔 stats→exit 0）；              │
                    │   SIGUSR1=立即 stats；SIGHUP=重载标量配额                                              │
                    └──────────────────────────────────────────────────────────────────────────────────────┘
 回滚：systemctl stop/disable aikernel-streams 即回现状（内核零改动）；
       记忆侧按 tag 检索批量 DELETE（见 §6）。
```

一行文本格式（冻结，as_event.h 注释即文档）：
`[kern] <stream> <category> <k=v ...>`，例：
- `[kern] proc fork parent=1 child=42` / `[kern] proc comm pid=777 comm=sshd`
- `[kern] event policy decision_id=4711 executed=2 param=mm.swappiness`（sev!=info 时尾加 ` sev=warn`）
- `[kern] net newlink if=2 name=lo flags=0x10049`
- `[kern] uevent add dev=/devices/virtual/block/loop9 subsystem=block`
- `[kern] nflog packet hook=2 mark=0 prefix=k3c-deny uid=0`
- `[kern] taskstats sample pids=166 cpu_delay_ms=19365.5 blkio_delay_ms=0.0 swapin=0`
- 聚合：`... repeats=N`（窗口内同 digest 合并 N 条重复）。

## 3. 规格 8 条落实位置（file:line，L1 实树）

| # | 规格 | 落实（agent/ai/aistreamd/ 内） |
|---|---|---|
| 1 | 六路常驻订阅，epoll/poll 单进程多 socket；每路 enable 开关；单路失败诚实降级（stopped+告警+不退） | poll 循环 aistreamd.c:316-380；socket 建立 as_streams.c:setup（event setup_ai:123-190 / proc 884-906 / net 908-926 / uevent 928-940 / nflog 942-964 / taskstats 966-994（setup 本体 841 起））；降级 degrade() as_streams.c:111-121（journal 一行 + state=stopped）；开关 as_conf.c ENABLE_*（各 NEED_LL 段）；taskstats 周期采样 as_streams.c:as_streams_taskstats_tick:744-838（批量 32/批） |
| 2 | 事件规范化 (ts,stream,category,severity,digest)+一行文本；同类 10s 去重窗口（digest 相同合并计数，窗口结束写带 count 的一条） | 行格式 as_event.h:8-19（冻结）+ as_event.c:as_event_mk(52-83)（"[kern] %s %s " 前缀）；去重 as_event.c:as_dedup_filter(254-286)（首条 PASS 立即写）+ as_dedup_flush(288-330)（聚合 line+" repeats=N"、merged_count、count 进 metadata as_sme.c:as_sme_build） |
| 3 | 配额：全局 60/min、日 5000、每路 1000/日，conf 可调；超限丢+计数+限频告警 | as_quota.c（滑窗修剪均摊 O(1) as_quota_check:62-87；本地日界 rollover:22-34；原因码 reason:96-108）；计数 aistreamd.c:quota_then_deliver(82-102)+as_stats_quota；告警 aistreamd.c:92-95（as_warn_ratelimit 60s 冷却）；默认值 as_conf.c:16-36 |
| 4 | SME 写入 POST /memories，tags 含 kernel_evt/stream:<名>/分类，importance 0.3 可配；决策事件 decision_id 原样 | as_sme.c:as_sme_post(114-137)（sme_add_ex 复用）；构造 as_sme_build(68-113)（metadata 固定字段序+tags 三元组+importance=conf）；decision_id：event_id 透传 as_streams.c:parse_ai_msg(191-232)→as_event.c:as_event_ai_policy(167-185)（text `decision_id=%llu` + metadata `"decision_id":D`）；importance 默认 as_conf.c:19 |
| 5 | SME 不可达有界环形缓冲（默认 4096），丢旧不丢新+计数+限频告警，恢复按序补写 | as_ring.c（丢旧 push:62-95：满时最旧挤出 dropped++）；as_sme.c:as_sme_deliver(135-166)（buffer_dropped 归属路计数+as_warn_ratelimit "ring-drop"）+ as_sme_flush(169-198)（peek→POST 成功才 pop，首个失败即停保序）；重试定时 aistreamd.c:341-344 |
| 6 | lease 单实例：flock /run/aistreamd.lock + pid 文件，第二实例非 0 退+journal 说明 | aistreamd.c:acquire_lock(122-167)（flock LOCK_EX\|LOCK_NB→EWOULDBLOCK 打印持锁 pid、exit 1；pid 文件写入 149-163）；实测见 §5 test_shutdown 阶段 0 |
| 7 | 审计/可观测：journald 日志；SIGUSR1 或 stats 文件（**选型：两者都要，stats 文件为主**）输出每路 received/filtered_dedup/filtered_quota/written/buffer_dropped | 日志 as_util.c:as_log/as_warn_ratelimit（stderr→journald）；stats as_stats.c:as_stats_render(70-113)（固定行序）+ as_stats_write_file（open_memstream→原子写）；触发：周期（aistreamd.c:331-335）+SIGUSR1（:327-330）+退出终笔（:366-381）。**选型理由**：文件可被脚本/A-B/soak 确定性读取（主会话复核的依赖面），SIGUSR1 是即时触发器不是唯一出口——报告定案：`/run/aistreamd.stats` 为准，SIGUSR1 加速 |
| 8 | 回滚：stop/disable 即回现状；记忆按 tag 批量删 | unit factory/.../aikernel-streams.service（ExecStart 一行，disable 即回）；记忆批量删除命令与实测见 §6 |

补充落实（非编号规格但 K3-DESIGN §K3c 要求）：
- **src 标记**：metadata.src="kernel_evt" + tags[0]=kernel_evt + source="kernel_evt"（检索/删除的锚点）。
- **A/B 与 soak**：§5。
- **qemu 与 L1 双环境**：本轮仅 L1（无 qemu 工厂 VM 权限）；mock 通道设计即为无 AIKernel 内核的环境准备，工厂内核上 AI_MOCK_PROTO=0 走真 REG→EVENT，代码同路径——**未确认**（qemu 未跑，遗留 §9）。

## 4. 设计取舍与理由

1. **拷贝抽取 vs 直接调用 ai_streams.c**：原六条流订阅器是一次性有界循环
   （open→poll(timeout/max_events)→close，open_memstream 输出），函数形态
   无法常驻复用。取 socket 建立（nl_open 组播双保险、CN_PROC MCAST、
   NFLOG BIND）与解析体拷贝进 as_streams.c（逐段标出处），语义与原文件
   对齐；NETLINK_AI REG 用 ai_netlink_client.c **直接链接**（依赖仅
   ai_types.c，干净零拷贝）。
2. **单线程 poll + 同步 SME POST**：规格指定单进程多 socket；127.0.0.1
   连接失败（ECONNREFUSED）微秒级返回，最坏阻塞=对端挂起不回时的
   15s 超时（SME_DEFAULT_TIMEOUT_MS）——v1 接受；期间事件由内核
   netlink rcvbuf（已 SO_RCVBUFFORCE 4MB）吸收。风暴实测：1500 事件
   突发零丢失（A/B export 20/20）。
3. **去重首条立即写**：若窗口结束才写，端到端必然 ≥10s 违反 <5s 要求；
   改为首条即写、重复计数、窗口结束补聚合（repeats=N）。
4. **stats 文件 + SIGUSR1 双通道**（见 §3 #7 选型理由）。
5. **Makefile 独立目标不挂 all**：K3b 并行构建 `make`（flock 互斥）期间
   我的半成品不能阻塞他的 `make all`；文件集互斥 + 独立目标 = 双保险。
   出厂 ISO 挂接（`all` 或工厂清单）留给 K3 收口轮。
6. **AI_MOCK_PROTO 通道**：NETLINK_AI(31) 在非 AIKernel 内核上
   socket() 即 EPROTONOSUPPORT，两用户态进程无法经它互通。mock 用
   NETLINK_USERSOCK(2)（内核原生用户态↔用户态单播）为载体：nlmsg 帧、
   type=19、struct ai_nl_event 载荷解析与真协议**同一代码**；仅协议号
   与 REG 握手被替身。conf 显式打开（默认 0），journal 打印
   "MOCK channel ... (TEST ONLY)"。生产/工厂内核置 0 即真协议。
7. **taskstats 非零才产出**：delayacct 关闭时内核回全零统计——每 30s
   写一条全零 sample 是刷屏；诚实做法=journal debug 记轮次，仅在存在
   非零延迟字段时产出一条聚合 sample。delayacct 开启时每轮真实聚合
   （实测 pids=166 cpu_delay_ms=19365.5）。
8. **动态链接**：守护与仓库其余静态产物不同为动态（依赖仅 glibc）。
   理由：L1 与工厂同源 glibc，无 NSS 需求（loopback 数字地址直连），
   且避免 -static 拉大验证面；如需随 ISO 分发可在收口轮改 -static
   重验（Makefile 一行改动）。
9. **conf 严格拒绝未知键/重复键/坏值**：拼错键名静默吞配置是运维事故
   源；宁可启动失败（systemd Restart 不会掩盖 exit 1 的重复崩溃——
   on-failure 有 RestartSec=5 且 journal 有行号级原因）。
10. **k=v 一行文本不带 ts**：ts 进 metadata（检索过滤用 epoch ms）；
    文本保持人读紧凑（规格示例形态）。

## 5. 测试与验收证据

### 5.1 单元测试（`make test`，目录自带，全部实跑）

```
$ cd ~/aikernel-repo-alpha11/agent/ai/aistreamd && flock /tmp/aik-build.lock make test
PASS test_quota     （速率：60/min 第 61 条同时刻拒、滑窗 59s 满/61.5s 放行；
                     日限 5 条打满同日跨小时仍拒；每路日限 3 条只影响本路）
PASS test_ring      （容量 3 边界不丢；第 4 条丢最旧 e0 且 stream_idx 归属正确；
                     FIFO 顺序；容量 1 每条挤前条；8 容量推 100 丢 92 头=x92；
                     容量 0/-5 拒绝）
PASS test_conf      （默认值=规格值；合法覆盖通过；RATE=abc/-5/0、IMPORTANCE=1.5/0、
                     ENABLE=2、MOCK=1/3、RING=99999999、DEDUP=10ms、未知键、
                     重复键、缺 '='、缺文件 全部拒绝且错误含行号）
PASS test_event     （17 条冻结 fixture 逐字节：fork/exec/exit/comm/uid/policy
                     （decision_id/sev 后缀）/model/newlink/newaddr/newroute/
                     uevent/nflog（有无 prefix/uid 四象限）/taskstats；
                     digest 同入同出异入异出；去重窗口语义：首过/窗内抑制/
                     窗前不 flush/窗后聚一条 repeats=2 merged=3/过期再现=新首见）
PASS test_sme       （fork 内置 C mock HTTP server（仅测试桩）；真 HTTP POST 经
                     sme_add_ex→local_http；捕获请求体断言：POST /memories、
                     冻结 text（policy/uevent 两条）、metadata category/
                     decision_id:4711 透传、tags 三元组、importance
                     %.17g=0.29999999999999999、source 字段）
PASS test_shutdown  （真二进制 fork/exec：①同 conf 第二实例非 0 退（lease）；
                     ②SME 可达注入 2 → received=2 written=2；③mock server 关
                     监听（不可达窗）注入 2 → ring_used=2、buffer_dropped=0；
                     ④server 重开同端口 → ring_used→0、written=4（按序补写）；
                     ⑤SIGTERM → 15s 内 exit 0、日志含 graceful shutdown 与
                     MOCK 声明、pid 文件已 unlink、终笔 stats 保留）
```

构建零告警：`-Wall -Wextra -Werror -std=c11 -O2 -g -MMD -MP`（复用
对象 ../memory/sme_client.c、../local/local_http.c、
../runtime/{ai_json_util,ai_types,netlink/ai_netlink_client}.c 各自编译
进 obj/reuse/，不触碰 build/）。

### 5.2 e2e（L1 实跑；真流/mock 逐路标注）

环境：内核 6.8.0-138-generic（**/proc/ai 不存在**——按规格 NETLINK_AI
走 mock 通道，其余真流）；SME 服务端 = 仓库 `agent/ai/smehttp/aikd`
（AIKD_DATA_DIR=~/aik-k3/e2e/smedata，127.0.0.1:8000，/health ok）；
守护 root（CN_PROC 需 CAP_NET_ADMIN）。

| 流 | 真/mock | 注入 | SME 命中证据 | 端到端延迟 |
|---|---|---|---|---|
| proc(comm) | **真** | `echo k3cmarkX > /proc/self/comm` | export/`search` text 命中 `comm=k3cmarkX` | **269–772ms**（<5s ✓） |
| proc(fork/exec/exit/uid/gid) | **真** | 环境事件 | export 分类计数 fork 962/exec 802/exit 966/uid 121/gid 112 | — |
| net | **真** | `ip link add k3cnetX type dummy` | `[kern] net newlink if=N name=k3cnetX flags=0x...` | **719ms** |
| uevent | **真** | `losetup -f --show loop.img` | `[kern] uevent change dev=/devices/virtual/block/loop18 subsystem=block` | **34ms** |
| nflog | **真** | `nft add rule ... log group 0 prefix "k3cnflg"` + ping | `[kern] nflog packet hook=0 mark=0 prefix=k3cnflg ...`；stats 3 收/2 去重/1 写 | <3s |
| taskstats | **真** | `sysctl kernel.task_delayacct=1` + dd/sync 负载 | `[kern] taskstats sample pids=166 cpu_delay_ms=19365.5 blkio_delay_ms=0.0 swapin=0` | 一轮 30s（周期采样设计） |
| event(policy) | **mock 通道**（journal："stream event: MOCK channel proto=2 portid=... TEST ONLY — no kernel REG"） | `tests/ai_inject /run/aistreamd.stats 3 20000 k3cev` | text `decision_id=20000 executed=1 param=k3cev20000` + metadata `"decision_id":20000`（**原样透传双确认** ×3 条、后 6 条同） | <1s |

检索命令形态（可复跑）：
```
curl -s -X POST http://127.0.0.1:8000/memories/search \
  -H 'Content-Type: application/json' \
  -d '{"text":"k3cmarkC","top_k":50,"tags":["kernel_evt"]}'
→ results[].text 含 "[kern] proc comm pid=N comm=k3cmarkC"
```

e2e 期间发现并修复的缺陷（回归进代码，过程见 PROGRESS §3）：
- `#ifdef PROC_EVENT_COMM` 恒假（枚举≠宏）→ comm 事件落 other（最小
  复现 /tmp/repro.c：CAT=other→修复后 CAT=comm）；**同款死代码存在于
  ai_streams.c（只读登记 §7-1，未改）**。
- taskstats AGGR_PID 嵌套未解析（/tmp/tsdiag.c 实证内核回
  attr type=4 len=448 的嵌套形态）→ 补齐 + 分批容错。
- CN_PROC ENOBUFS（journal 实录）→ 全订阅 socket SO_RCVBUFFORCE 4MB。

### 5.2.1 SME 不可达→恢复实机演练（soak 实例，12:50）

单测之外的真降级回路证据：
```
kill aikd → inject 2 (k3od50000/50001) → ring_used 0→3, sme_ok=0,
            journal: "SME unreachable ... buffering"（限频 1 条）
restart aikd → ring_used→0, sme_flushed=3,
            journal: "SME recovered: flushed 3 buffered events"
export 复核：两条 "[kern] event policy decision_id=5000x ... param=k3od5000x"
            已按序落 SME（decision_id 原样），event.written=2/2
```

### 5.3 A/B（决定性计数；同机同配置，A/B 仅守护停/跑之差）

注入：20 唯一标记 = 7 comm + 7 net(add+del) + 6 mock policy；
侧前缀隔离（A=k3a2-*，B=k3b2-*；v1 曾因 A/B 同名导致 B 侧 ip add 全
EEXIST 的假 miss——已定位为脚本缺陷非守护缺陷，v2 修正）。配置
RATE_PER_MIN=1200/DAILY_MAX=50000/STREAM_DAILY_MAX=10000（A、B 同；
防环境噪声挤占标记；默认配额由单测与 soak 验证）。

**A（守护停）**
```
A-side search-hits=0/20  export-hits=0/20
（20 标记逐一检索零命中；mock 注入 0/6 送达——无守护即无通道）
stats 文件 md5 注入前后一致：a426b032086b80dd4b2a3d52a35617a7（未变）
```

**B（守护跑）**
```
B2 final search-hits(top_k=200, tags=kernel_evt)=20/20
B2 export-hits=20/20
stats：totals.received 7→2500（Δ=2493 ≥ 20 ✓）
       totals.written  3→775 （Δ=772  ≥ 19 ✓）
       event 6/6 全写；net.received=21 written=14；uevent 42/42
```
诚实注记：裸标记词 + top_k=50 时 16/20（4 个 comm 被排序挤出）——
SME hash 嵌入对精确 token 排序弱（数据在、排名偏，top_k=200 或查询
带类别词即 20/20）。判定依据取 top_k=200+tag 过滤与 export 双口径。

### 5.4 soak（≥4h，默认配额 60/min·5000/日·1000/路/日）

- 布置：独立实例（/run/aistreamd-soak.*，conf=默认值），采样器每 600s
  记 VmRSS/计数/journal FATAL（~/aik-k3/soak/soak.log，27 轮≈4.5h）。
- 判据：RSS 首尾+每小时增量 <5%；journal 无 FATAL 刷屏；计数持续增长；
  写入速率符合配额（≤60/min、日 ≤5000）。
- 结果：**达标（4h1m）**——RSS +0.33%、journal 零 FATAL、计数单调、
  写入 5.2/min≤配额、每路日限 proc.written 恰=1000 被实战执行、
  环形缓冲零丢弃、SIGTERM 优雅退出。全数据见 §10。

### 5.5 run_all

```
cd ~/aikernel-repo-alpha11/agent/ai && bash tests/run_all.sh
SUMMARY: pass=58 fail=1
FAILED: audit_capabilities --check
  W75 CHECK FAIL — read coverage 91.8% < 92.0%
  (absent: FS-06,FS-07,FS-09,FS-10,DISK-03,MEM-07,DT-06,DT-09)
```
**归属证明（非 K3c 造成）**：临时 `mv aistreamd aistreamd.off` 后重跑
audit 结果逐字相同（91.8%、同 8 缺项），移回后亦相同——我的目录对
audit 零影响。该失败在 K3b 修改中的 apic/apiv2.c、tools/macro_tools.c
工作面（git status 可见），且 58/59 ≥ 任务书下限 58/59。登记 §7-3。

## 6. 回滚（写死在案的删除路径）

1. **停服务**（即回现状，内核零改动、无持久状态）：
   `systemctl disable --now aikernel-streams`
2. **清除已写记忆**（按 src 标记批量）：
   ```
   # 检索本守护写入的全部记忆（tags 过滤，分页取 id）：
   curl -s -X POST http://127.0.0.1:8000/memories/search \
     -H 'Content-Type: application/json' \
     -d '{"text":"kernel_evt","top_k":1000,"tags":["kernel_evt"]}' \
     | grep -o '"id":"[^"]*"' | cut -d'"' -f4 > /tmp/k3c-ids.txt
   # 逐条 DELETE（SME API：DELETE /memories/{id}）：
   while read id; do curl -s -X DELETE http://127.0.0.1:8000/memories/$id; done < /tmp/k3c-ids.txt
   ```
   单条已实测：
   ```
   DELETE /memories/m_8510a28211ad → {"deleted":"m_8510a28211ad"}
   GET  /memories/m_8510a28211ad → {"detail":"memory not found"}（404 确认）
   ```
   （SME 无批量 DELETE 端点；以上循环即批量回滚。检索 top_k 上限与
   重复分页注意用 tags+时间过滤——遗留 §9。）

## 7. 新发现问题（只登记，不顺手修）

1. **ai_streams.c 的 `#ifdef PROC_EVENT_COMM` 恒假死代码**（枚举成员
   非宏）：原六条流工具的 proc_watch 从未产出 comm 事件，全部落
   "other"。位置：agent/ai/runtime/netlink/ai_streams.c（proc_parse
   的 #ifdef 段）。禁改区，登记待下轮（我的 as_streams.c 已用正确
   写法并加注释说明）。
2. **SME hash 嵌入对精确 token 检索排序弱**：裸 token 查询 top_k=50
   时目标记忆可能被同模板高频事件挤出（实测 16/20→top_k=200 得
   20/20）。属 agent/ai/{smehttp,retrieval,engine} 的 embed_hash 词面
   嵌入局限；记忆侧无数据缺失。候选改进：BM25/精确 token 加权。
3. **audit_capabilities read coverage 91.8%<92% 在当前工作树失败**
   （与 aistreamd 无关，§5.5 有对照证明；缺项 FS/DT/DISK/MEM 类）。
   疑与 K3b 在 apic/tools 的修复相关或更早引入——留给 K3b/主会话定界。
4. **nflog 属性解码的 uid 值可疑**：实测一条 `uid=3892510720`（不合理
   uid）。NFULA 属性遍历的偏移/字节序在真实内核报文上需复核
   （as_streams.c:parse_nflog_msg）。hook/mark/prefix 正确；nflog 本轮
   为后补优先级，未阻塞验收。
5. **GET /export 有条数上限**（实测 ~3000 条截断）：A/B 的 export 核对
   与 §6 批量回滚在记忆量大时需分页/分批（search 代替 export）。登记
   供 SME 侧参考。
6. L1 的 /usr/include/linux/cn_proc.h 事件枚举值与主线历史版本不同
   （UID=0x4/GID=0x40/COMM=0x200 等）——**守护按编译头对齐内核**
   （实测内核与该头一致），跨环境重编即可，无兼容问题；仅提示未来
   在别的发行版头下编译时以运行时观测为准（我的 procwatch 方法）。

## 8. 主会话复核命令表（亲跑）

```
# 0) 仓库状态（应只见 §1 四组痕迹 + K3b 的文件）
cd ~/aikernel-repo-alpha11 && git status --porcelain | sort

# 1) 构建 + 单测
cd agent/ai && flock /tmp/aik-build.lock make -C aistreamd test   # 6/6 PASS

# 2) 起 SME + 守护（root）
AIKD_DATA_DIR=/tmp/sme-rev nohup ~/aikernel-repo-alpha11/agent/ai/smehttp/aikd \
  --host 127.0.0.1 --port 8000 >/tmp/sme-rev.log 2>&1 &
sudo -n nohup ~/aikernel-repo-alpha11/agent/ai/aistreamd/aistreamd \
  --conf ~/aik-k3/e2e/aistreamd.conf >/tmp/as-rev.log 2>&1 &
sleep 3 && sudo -n cat /run/aistreamd.stats          # 六路 state=running*

# 3) A/B 复跑（20 标记；B 侧）
bash ~/aik-k3/e2e/ab2_inject.sh k3rv && sleep 5 && bash ~/aik-k3/e2e/ab2_check.sh k3rv
# 期望 export-hits=20/20；search-hits top_k=50 ≥16（top200=20/20）
# A 侧：sudo -n kill $(sudo -n cat /run/aistreamd.pid) 后同法（换前缀），期望 0/20

# 4) stats/单实例/优雅退出
kill -USR1 $(sudo -n cat /run/aistreamd.pid) && sudo -n cat /run/aistreamd.stats
sudo -n ~/.../aistreamd --conf ~/aik-k3/e2e/aistreamd.conf; echo $?   # 第二实例=1
sudo -n kill -TERM $(sudo -n cat /run/aistreamd.pid); # 日志含 graceful shutdown，exit 0

# 5) soak 数据
cat ~/aik-k3/soak/soak.log        # 每 600s 一行：RSS/totals/journal_fatal
sudo -n cat /run/aistreamd-soak.stats

# 6) run_all
cd ~/aikernel-repo-alpha11/agent/ai && bash tests/run_all.sh   # 58/59（audit 失败归属见 §5.5/§7-3）
```

## 9. 遗留（时间不够/范围外，按优先级交付说明）

1. **qemu 工厂内核上的真 NETLINK_AI e2e 未跑**（本轮无 qemu VM 权限）：
   真协议路径（socket(31)+ai_nl_send_reg+EVENT 单播）与 mock 共用解析
   代码，但 REG 握手与内核事件形态未在 #62 内核实测——**未确认**。
   工厂侧验证清单：AI_MOCK_PROTO=0 起守护 → 注入一条 ACT → 1s 内
   event.received≥1 且 decision_id 与 /proc/ai/decisions 尾条一致
   （I-TRACK-REGISTRY I-4 的验收口径）。
2. ~~soak <4h~~ 已完成：4h1m 达标（§10）；采样器与守护均已优雅收尾。
3. **nflog uid 字段解码复核**（§7-4）：低优先（需构造带 uid 的 NFLOG 规则）。
4. **出厂整合**：aistreamd 挂 ISO（install-aistreamd + factory 清单 +
   `all` 目标决策）+ /etc/aikernel/aistreamd.conf 落位 —— K3 收口轮。
5. **SME 批量删除端点**（§6 用循环 DELETE 代替）与 export 截断（§7-5）
   属 SME 侧改进，登记不实施。

## 10. soak 数据附录（12:20:49–16:21:45 = **4h1m**，24 个采样点，达标）

完整原样输出在 L1 `~/aik-k3/soak/soak.log`（每 600s 一行，主会话可 cat）。
关键行（节选）与终值：

```
12:28:25 VmRSS_kb=2452 uptime=454   received=1704  written=316   fatal=0
12:48:25 VmRSS_kb=2460 uptime=1655  received=13048 written=1063  fatal=0   ← 断连演练窗口（sme_fail=3 flushed=3）
13:28:25 VmRSS_kb=2460 uptime=4055  received=14860 written=1149  fatal=0
14:28:25 VmRSS_kb=2460 uptime=7655  received=17461 written=1277  fatal=0
15:28:25 VmRSS_kb=2460 uptime=11255 received=19903 written=1405  fatal=0
16:18:26 VmRSS_kb=2460 uptime=14256 received=21954 written=1511  fatal=0
终值（16:21）：uptime_sec=14456 totals.received=22429 written=1517
  proc.written=1000（=STREAM_DAILY_MAX，此后 proc 全部配额拒绝，实战执行每路日限）
  proc.filtered_quota=16774 taskstats 481/471 net 48/44 event(mock) 2/2
  ring_dropped_total=0 ring_used=0 journal FATAL=0
收尾 SIGTERM：journal "SIGTERM/INT: graceful shutdown" → "bye"，pid 文件清理，exit 0
```

判据结论：RSS 首尾 **+0.33%**（<5%）；journal 零 FATAL、无刷屏（非例行
行共 9=启动 8+演练 2，均限频单发）；计数单调增；写入速率 **5.2/min**
（≤60/min 配额）且全局日 1517<5000；环形缓冲零丢弃。

---

## 附：与 K3-DESIGN §K3c 验收口径对照

| 设计验收项 | 结果 |
|---|---|
| 事件→记忆端到端 <5s | ✓ 269–772ms（comm/net/uevent 实测；mock <1s） |
| 检索命中 | ✓ B 侧 20/20（export 与 top_k=200+tag 双口径）；A 侧 0/20 |
| 配额生效（超限拒写日志可见） | ✓ 单测逐条 + soak 期 journal 限频告警与 filtered_quota 增长 |
| qemu 与 L1 双环境 | L1 ✓（五路真+一路 mock）；qemu 未跑（§9-1，如实） |
| run_all 不降 | 58/59（唯一失败经对照证明与 K3c 无关，≥58 下限） |
| soak 24h（设计口径）/ ≥4h（派发口径） | ≥4h 口径**达标**（4h1m，§10）；24h 属观察期任务（收口轮） |
| 内核零改动 | ✓（git status 无内核树痕迹） |

---

## §4 K3D1-REPORT.md（2026-11-05 · 原件全文逐字收录）

# K3D1-REPORT — autocondense PSI 触发源（I-7，K3-DESIGN §K3d-1）

> 2026-11-05 · K3d-1 实现智能体 · L1 `⟨USER@HOST-1⟩:~/aikernel-repo-alpha11`
> （HEAD `a7be37d`，未 commit；树上有 K3b/K3c 未 commit 改动，本棒未触碰）
> 零内核改动，纯用户态（`agent/ai/autocondense/` + `agent/ai/include/autocondense/`）。

## 0. 结论

autocondense C 版新增 PSI 触发源：周期读真 `/proc/pressure`（some avg10 为主、
full avg10 记录），memory some avg10 ≥ 高阈开抑制窗口（窗口内压缩触发**延迟**
不丢弃），< 低阈或窗口到期解除，滞回带维持现状。**默认关且关=逐位一致**
（A 侧 live 实证）。单测 102 checks 新增 + 既有 185 checks / parity 三套
逐字节 / run_all 58/59 全过。live B 侧在真压力下完整走通
开窗→延迟→续开→解除→恢复。**live 测试抓到并修复一个真 bug**（procfs
定长读，§6）。

## 1. 交付物（L1 仓库内，未 commit）

| 文件 | 状态 | 内容 |
|---|---|---|
| `agent/ai/include/autocondense/acpsi.h` | 新增 176 行 | 模块 API：解析/状态机/事件/状态字典 |
| `agent/ai/autocondense/acpsi.c` | 新增 504 行 | 实现（解析、状态机、降级、审计文案） |
| `agent/ai/include/autocondense/acconfig.h` | +27 行 | `ac_psi_config` + `psi_present` + 原型 |
| `agent/ai/autocondense/acconfig.c` | +196 行 | 默认/序列化/apply/validate/sanitize 的 psi 段 |
| `agent/ai/include/autocondense/acstate.h` | +8 行 | `ac_store_set_psi_state` 声明 |
| `agent/ai/autocondense/acstate.c` | +28 行 | sessions-state.json 顶层 `"psi"` 段写入/清除 |
| `agent/ai/autocondense/acserv.c` | +222 行 | 采样线程/闸门/状态暴露/PUT 热启停/审计日志 |
| `agent/ai/autocondense/tests/test_acpsi.c` | 新增 | 102 checks |
| `agent/ai/autocondense/tests/ac_vec.h` | +4 行 | `ac_load_vector` 加 `__attribute__((unused))`（允许不用向量的测试内嵌；对其余测试零影响） |

git status（越界核对，全部在允许文件集内）：
```
 M agent/ai/autocondense/acconfig.c
 M agent/ai/autocondense/acserv.c
 M agent/ai/autocondense/acstate.c
 M agent/ai/autocondense/tests/ac_vec.h
 M agent/ai/include/autocondense/acconfig.h
 M agent/ai/include/autocondense/acstate.h
?? agent/ai/autocondense/acpsi.c
?? agent/ai/include/autocondense/acpsi.h
?? agent/ai/autocondense/tests/test_acpsi.c
```

## 2. 规格落实（file:line，L1 路径 `agent/ai/` 下）

| 规格条 | 落实 |
|---|---|
| 1. 周期读 /proc/pressure/{cpu,memory,io}，some avg10 为主、full 记录，默认 5s 可调 | 采样线程 `acserv.c:610`（psi_thread_main，周期取 conf 快照；DEGRADED 停采样；disabled 1s 轮询等再启用）；解析 `acpsi.c:65`（ac_psi_parse：some 行必需、full 行可选、坏行/越界判无效）；读取 `acpsi.c:154`（ac_psi_read：三文件缺一即失败）；`acpsi.c:132` slurp_text（**流式读**，见 §6 教训） |
| 2. mem some≥高阈→抑制窗口（延迟非丢弃）；<低阈解除 | 状态机 `acpsi.c:266`（ac_psi_step）：NORMAL+≥高阈→SUPPRESS_START；SUPPRESSED+<低阈→END_CLEAR；到期仍高→REARM（续开，无空隙）；到期滞回带→END_EXPIRE；时间判定 `acpsi.c:340`；触发闸门 `acpsi.c:347`（gate 文案含实时 PSI 值）+ `acserv.c:1555`（run_pipeline：CANDIDATE→NO+PSI 原因，deferred_count++，延迟的触发在窗口结束后照常出候选） |
| 3. 默认关，关=与现状逐位一致 | `acconfig.c:678`（ac_psi_config_default：enabled=0/5s/50.00/20.00/120s）；`psi_present` 门槛（acconfig.h:27 注释、acconfig.c:709/819/963）：配置无 "psi" 段时 to_dict 不输出该键——config.json、GET/PUT /config、GET /status、sessions-state.json、daemon 日志全部不含 psi 痕迹（live A 侧实证，§4.2） |
| 4. 诚实降级 | 启动探测失败→一行日志+源停用 `acserv.c:695`；运行中读失败→限频 WARN（60s，acpsi.c:231 AC_PSI_WARN_INTERVAL_S）→连续 3 次 DEGRADE（acpsi.c:224 FAIL_STREAK；抑制一并解除、无自动恢复）；降级不影响其余触发源（闸门 state 判定直接放行，acpsi.c:340） |
| 5. 审计：抑制开始/结束/降级各一行（PSI 值+时间戳）；状态文件 psi 字段向后兼容 | `acserv.c:554` psi_log（stderr→journal，本地 ISO 时间戳前缀）；文案 `acpsi.c:479`（ac_psi_format_event，六种事件）；状态文件：`acstate.c:755`（sessions-state.json 顶层 "psi" 段，仅设置时输出=旧格式逐字节兼容）、`acstate.c:900`（ac_store_set_psi_state 写/清除）；字段=enabled/state/period_s/high/low/window_s/last_values{cpu,memory,io}{some,full}/sampled_at/suppressed_count/deferred_count/degrade_count/samples（`acpsi.c:408`）；旧文件带 psi 键加载自然忽略（load_sessions_locked 只读 sessions）——单测覆盖 |
| 6. 风格照 T5 | -Wall -Wextra -Werror -std=c11 零诊断；-MMD 不适用（Makefile 通配 `ac*.c`/`tests/test_ac*.c` 自动纳入 acpsi/test_acpsi，Makefile 未改）；状态文件读写走 acstate 既有原子写；单测沿 ac_vec.h 计数风格 |

conf 校验（`acconfig.c:1062` PSI_RULES + validate psi 分支 + sanitize psi 分支）：
类型错（"psi.enabled 应为布尔值"等）、未知键（"未知配置项：psi.foo"）、
范围（period_s/window_s ≥1、high∈(0,100]、low∈[0,100)）、交叉
（"psi.low_threshold 应小于 psi.high_threshold"）。PUT /config 在合并后
整体二次校验（`acserv.c` h_config_put，约 :3530-3556）——非 psi 键不会
产生新错误，响应与 T5 向量逐字节一致。

## 3. 单测（冻结 fixture；已知向量沿 T5 风格、期望值内联）

```
$ cd ~/aikernel-repo-alpha11/agent/ai && make -C autocondense -j1 test
test_acconfig: 47 checks, 0 failed
test_acdigest: 19 checks, 0 failed
test_acpsi: 102 checks, 0 failed      ← 新增
test_acsignals: 41 checks, 0 failed
test_acsme: 26 checks, 0 failed
test_acstate: 52 checks, 0 failed
```

test_acpsi 覆盖：解析 15 例（正常/缺 full/cpu 只有 some/CRLF/边界 0 与
100/坏值/缺 avg10/坏 full 行/越界/负值/somex 前缀/空文本）；目录读 4 例
（fixture 三文件/缺 io/memory 坏/目录不存在）；状态机冻结时间序列
（t=0..445：升阈开窗、滞回带维持、恰等高阈（≥）触发、恰等低阈（<）不
解除、带内到期 END_EXPIRE、到期仍高 REARM、到期瞬间 suppressed=0、
off 清窗口留计数、越界 conf 钳制回落默认）；gate 文案逐字比对 + 延迟
计数；降级（WARN 即时限频/61s 再 WARN/第 3 次 DEGRADE/抑制期降级一并
解除/DEGRADED 后有效样本不恢复）；conf（默认无 psi 键、合法/坏类型/
坏范围/交叉 19 例、apply+to_dict 5 键、sanitize 三例、config.json 保存
加载往返、手写坏值 load 容忍）；sessions-state.json psi 段写入/清除
（清除后文件不再含 "psi"）/带 psi 段文件正常加载会话（向后兼容）。

**fixture 与真文件判别**：单测全走 `/tmp/ac-psi-*` fixture 目录（常规
文件）；§4 的 live A/B 全走真 `/proc/pressure`（其中 bside 阶段
last_values/sampled_at 即真机读数）。两者互补：fixture 锁语义，live 锁
"真文件真能读"（并抓到了 fixture 抓不到的 procfs 读法 bug，§6）。

## 4. L1 live A/B（决定性；真 /proc/pressure，Ubuntu 6.8.0-138-generic）

驱动脚本 `/tmp/k3d1-ab.sh`（宿主备份：`work/refactor/k3d1-study/k3d1-ab.sh`）；
每 check 即 bump turn，turns_threshold=4；压力源 `/tmp/k3d1-thrash4`（多线程
MAP_NORESERVE 大映射随机触碰，oom_score_adj=1000 自我牺牲保 sshd）。
L1 8GB/8C/2GB swap；stress-ng/stress 未装且无 root 装包。

### 4.1 基线（无压力，psi 未配置）

```
NO | None | 暂未触发任何压缩信号          ×3
JUDGE | turns | 距上次压缩已累计 4..8 轮对话（阈值 4），建议压缩   ×5
/status psi = NOPSI；daemon.err 为空；config.json 原字节
```

### 4.2 A 侧（psi 默认关 + 真压力）——零影响（回滚保证）

压力实测 `some avg10=13.35 avg60=4.77`（/proc/pressure/memory）：
```
== A/B 一致性 ==
A==baseline: 逐行一致            （8 条 should/trigger/reason 逐行相同）
config.json 字节一致
== aside status psi == NOPSI      （/status 无 psi 键）
== aside daemon.err ==（空）      （零 psi 日志）
```

### 4.3 B 侧无压力（psi 开，high=0.50/low=0.05/window=30/period=2）

与基线逐行一致（psi 开但不压 → 行为不变）：
```
{"state": "normal", "samples": 4, "degrade_count": 0, ...
 "last_values": {"cpu": {"full": 0.0, "some": 0.0}, "memory": {...0.0}, "io": {...}},
 "sampled_at": "2026-11-05T17:18:31"}      ← 真 /proc/pressure 读数
== 与基线一致性 == B(无压力)==baseline: 逐行一致
```
（cpu full=0.0 证明本内核 cpu 资源也有 full 行，解析器如实记录。）

### 4.4 B 侧压力（决定性：抑制窗口打开、触发延迟、计数、审计、状态文件）

```
抑制窗口已打开
NO×3（轮次未到，正常评估）
NO | None | PSI 内存压力抑制窗口内（memory some avg10=7.06%，高阈 0.50%），
          压缩触发延迟（不丢弃），窗口结束或压力回落后恢复评估   ×5  ← 轮次已到、被延迟
抑制时 /proc/pressure/memory: some avg10=7.95
status.psi: state=suppressed, suppressed_count=1, deferred_count=5, samples=4
sessions-state.json: 顶层 "psi" 段同上（含 last_values 三资源 some/full）
daemon.err:
  17:18:40 PSI 触发源已启用：period=2s high=0.50% low=0.05% window=30s（读 /proc/pressure）
  17:18:44 抑制窗口开启 #1：memory some avg10=7.06% ≥ 高阈 0.50%（cpu some=0.54%，io some=2.35%），窗口 30s
```

### 4.5 B 侧解除与恢复（延迟的评估照常执行）

```
抑制期 check#4: NO + PSI 原因（memory some avg10=8.92%）
17:19:43 抑制窗口到期且压力仍高，续开 #2：memory some avg10=3.24% ≥ 高阈 0.50%，窗口 30s
17:20:13 抑制窗口到期解除：memory some avg10=0.16% 处于滞回区间（低阈 0.05%，高阈 0.50%），压缩评估恢复
解除后 checks：JUDGE | turns | 距上次压缩已累计 5..8 轮   ← 延迟非丢弃实证
最终计数：suppressed_count=2（开窗+续开）, deferred_count=1, degrade_count=0, samples=32
```
（本 live 走到 END_EXPIRE 解除——avg10 衰减到 0.16 仍在滞回带时窗口到期；
END_CLEAR（<低阈提前解除）路径由单测冻结向量覆盖，两条路径实现不同分支。）

### 4.6 PUT /config 热启停与坏值拒绝（live）

```
PUT {"psi":{enabled:true,period_s:2,high:0.5,low:0.05,window:30}} → 200，响应含 psi 段
  17:20:47 PSI 触发源已启用：…（不重启即时生效）
PUT {"psi":{"low_threshold":80.0,"high_threshold":50.0}} → 400
  {"errors":["psi.low_threshold 应小于 psi.high_threshold"]}
PUT {"psi":{"enabled":false}} → 200，psi.enabled=false
  17:20:47 PSI 触发源已关闭（psi.enabled=0），恢复纯轮次/水位触发
config.json 落盘含 "psi" 段
```

### 4.7 计数器口径对照（A/B）

| 计数 | A 侧（psi 关） | B 侧压力段 | B 侧解除段 |
|---|---|---|---|
| psi 段存在 | 无（NOPSI） | 有（state=suppressed） | 有（state=normal） |
| suppressed_count | — | 1 | 2 |
| deferred_count | — | 5 | 1 |
| degrade_count | — | 0 | 0 |

## 5. 回归（全过，与 K3b/K3c 基线持平）

```
$ flock /tmp/aik-build.lock make -C autocondense -j1 clean all   # -Wall -Wextra -Werror 零诊断
$ make -C autocondense test                                      # 287 checks（185+102）全过
$ cd ~/aikernel-longterm
$ TZ=Asia/Shanghai python3 -B parity/replay_ac_http.py
  PASS steps: 38/38 REST responses byte-identical
  PASS disk: 7 files byte-identical, no extra files
  PASS negative: tampered byte detected
$ TZ=Asia/Shanghai python3 -B parity/replay_ac_mcp.py
  MCP replay: 10/10 lines identical（负向对照 1/10 被检出）
$ TZ=Asia/Shanghai python3 -B parity/check_ac_hook.py
  ac hook cross-check: 8 checks, 0 failed
$ cd ~/aikernel-repo-alpha11 && bash agent/ai/tests/run_all.sh
  SUMMARY: pass=58 fail=1（audit_capabilities 覆盖率 91.8%<92.0%）
```
run_all 唯一失败为 **K3B-REPORT 已隔离注明的既有环境项**（pristine 树逐字
相同，需工厂 VM 形态 59/59），与本次改动无关；58/59 ≥ 任务书下限。

## 6. 新发现登记

1. **[已修] procfs 定长读陷阱**：`acconfig.c:576 ac_read_file` 用
   fseek/ftell 定长读，procfs 虚拟文件（/proc/pressure 下）st_size 恒 0 →
   读到空内容 → 解析失败 → 首轮 live B 侧启动即降级（日志
   "PSI 触发源不可用（/proc/pressure 读取失败）"，2026-11-05T17:17:20）。
   单测 fixture 是常规文件所以没抓到；**live 真文件抓到了**。修复：
   acpsi.c 自带流式 slurp_text（读到 EOF，上限 4KiB）。教训（对后续所有
   读 procfs 的 C 代码适用）：不要用 ftell 定长读 procfs。
2. **[登记] L1 达不到默认高阈 50%**：8GB/2GB swap + 快速 swap（virtio 盘）
   下，OOM 边界内的颠簸压力 some avg10 实测峰值 13.35（avg60 4.77）、
   4/8 线程实测 0.8-4.5；再加大必触发 OOM-kill（压力源自牺牲）或整机
   失稳。故 live B 侧用 conf 调低阈值 0.50/0.05（**这正是 conf 可调的
   用途**）；默认 50.00/20.00 的阈值语义（越阈/滞回/窗口/续开）由 102
   项冻结单测向量覆盖，代码路径同一份。若日后在更大内存机器复验默认
   阈值，只需 conf 恢复默认值重跑 §4 脚本。
3. **[登记] 本内核 cpu 资源也暴露 full 行**（6.8 内核 /proc/pressure/cpu
   有 full），解析器按实记录（live bside cpu.full=0.0），与"cpu 通常无
   full"的常识不同，无兼容问题（full 行本就按可选处理）。
4. **[登记] stress-ng/stress 在 L1 未装且无 root**；压力源改为自编译
   `/tmp/k3d1-thrash4`（多线程 MAP_NORESERVE 随机触碰 + oom_score_adj=1000），
   脚本与源码在 L1 /tmp 与宿主 k3d1-study/ 留档。

## 7. 设计取舍（在案）

1. **psi_present 门槛**（psi 段仅出现时才序列化）——默认关的"逐位一致"
   从序列化层根除（否则 config.json/status 多一个键就破坏 A 侧字节等价
   与 T5 向量）。代价：GET /config 首次开启后才会显示 psi 段（符合直觉）。
2. **REARM 续开无空隙**：窗口到期仍高则同步续开新窗（计数++、一行审计），
   避免采样间隔（≤period_s）漏放触发；"到期后照常评估"由 ac_psi_suppressed
   的时间判定保证（到期瞬间即放行，单测有边界用例）。
3. **urgent 不豁免 PSI 抑制**：规格未给豁免；抑制意图正是"内存紧张别再
   压"，窗口上限有界（默认 120s）且非丢弃。若主会话认为危急水位应豁免，
   改 run_pipeline 一处（urgency 判断 + 独立文案）即可，登记待拍板。
4. **DEGRADED 无自动恢复**（重启或 PUT 重开恢复）：避免压力源抖动导致
   状态机反复横跳；降级次数有计数、有一行日志。抑制期内降级→抑制一并
   解除（坏源不得永久堵压缩）——单测覆盖。
5. **PUT /config 合并后整体二次校验**：psi 交叉（low<high）只有全量视角
   才判得准；对非 psi 键不会产生新错误（to_dict 输出恒类型合法），T5
   向量逐字节不受影响。
6. **直接读 /proc/pressure 而非消费 aistreamd 的 AI_EV_PSI**（K3-DESIGN
   二选一）：K3d-2 正在 aistreamd 工作，避免耦合；autocondense 自包含
   使 A/B 与回滚最简。若日后统一走守护订阅，acpsi.c 的解析/状态机原样
   复用，只换喂入路径。
7. **状态文件选 sessions-state.json 顶层 "psi" 段**（而非新文件）：符合
   规格措辞"状态文件里新增字段"；未设置时逐字节等于旧格式；每次采样/
   状态转换/延迟触发原子重写（文件 KB 级，5s 周期可忽略）。GET /status
   同步暴露 psi 段（仅 psi_present 时）。

## 8. 遗留与建议

- [ ] 主会话亲跑 A/B 复核（脚本 /tmp/k3d1-ab.sh + 本报告 §4 口径）。
- [ ] urgent 豁免与否（§7-3）待拍板。
- [ ] 工厂镜像若上 autocondense systemd 单元，psi 日志自然进 journal
  （现为 stderr，本地时间戳前缀 `autocondense psi: <ISO> …`）。
- [ ] 更大内存机器上可用默认阈值复验 live（§6-2）。
- [ ] psi 计数当前为进程生命周期累计；跨重启不保留（sessions-state.json
  的 psi 段由运行时重写）——如需持久累计，后续加启动合并逻辑。

## 9. 复验命令清单

```
# L1
cd ~/aikernel-repo-alpha11/agent/ai
flock /tmp/aik-build.lock make -C autocondense -j1 clean all   # 零诊断
make -C autocondense -j1 test                                  # 287 checks
cd ~/aikernel-longterm
TZ=Asia/Shanghai python3 -B parity/replay_ac_http.py           # 38/38+7 文件
TZ=Asia/Shanghai python3 -B parity/replay_ac_mcp.py            # 10/10
TZ=Asia/Shanghai python3 -B parity/check_ac_hook.py            # 8 checks
cd ~/aikernel-repo-alpha11 && bash agent/ai/tests/run_all.sh   # 58/59
# live A/B（压力源需先编译：见 /tmp/k3d1-thrash4.c；宿主留档 k3d1-study/）
bash /tmp/k3d1-ab.sh baseline
bash /tmp/k3d1-ab.sh aside            # A==baseline 逐行一致
bash /tmp/k3d1-ab.sh bside-nostress   # B(无压力)==baseline
bash /tmp/k3d1-ab.sh bside-stress     # 抑制+延迟+计数+审计+状态文件
bash /tmp/k3d1-ab.sh bside-release    # 续开+到期解除+恢复 JUDGE
```

---

## §5 K3D2-REPORT.md（2026-11-05 · 原件全文逐字收录）

# K3D2-REPORT — 热插拔事件→AI 四级流水线（I-9 MVP，只建议不执行）

> 智能体：K3d-2 实现智能体。基线：L1 `~/aikernel-repo-alpha11` @ `a7be37d`
> （树上有 K3b/K3c 已验收未 commit 改动；本轮另见 K3d-1 在 autocondense 的
> 并行改动，非本人痕迹）。全部命令与输出在 L1 实跑（LC_ALL=C）；
> 过程日志见 `K3D2-PROGRESS.md`。红线遵守：真 uevent、真文件落盘；mock 仅
> 在测试与 L1 无内核面处且 journal/conf 双明示；**绝不自动执行任何动作**
> （act 级不存在，executed 恒 false）。**本报告不自报验收——主会话将亲跑
> A/B 与 JSONL 复核，复跑命令在 §8。**

---

## 1. 交付物清单（L1 仓库内，未 commit）

| 路径 | 内容 |
|---|---|
| `agent/ai/aistreamd/as_hotplug.c`（新，677 行） | 四级流水线实现：分类器/sysfs 真前向+明示 mock+2s 超时/advisory 构造/0600 落盘/专用配额 |
| `agent/ai/aistreamd/as_hotplug.h`（新，142 行） | 接口与 C7 红线注释、AI_NL_EV 3/4/5 追加契约说明 |
| `agent/ai/aistreamd/tests/test_hotplug.c`（新，632 行） | 单测：分类器/JSONL 逐字节冻结/超时/配额/conf 坏值/executed 恒 false/集成 |
| `as_conf.{c,h}`、`as_stats.{c,h}`、`as_event.{c,h}`、`as_streams.c`、`as_util.{c,h}`、`aistreamd.c`、`Makefile`、`aistreamd.conf`（均为**增量**修改） | 新 conf 键/hotplug.* 计数/3 个新事件构造器/parse_ai_msg 3-4-5 分支/mono_ns/主程序挂钩/测试注册 |
| `tests/ai_inject.c`（增量） | 可选第 5 参 category（1/3/4/5），向后兼容 |
| `factory/etc/aikernel/aistreamd.conf`（增量追加） | 出厂默认：HOTPLUG_ENABLED=0、DAILY_MAX=200、LOG 路径 + C7 红线注释 |

K3c 既有 6 个测试文件、sme/ring/quota 逻辑零改动（git diff 范围核对）；
禁改区（AIKernel/、kernel-overlays/、autocondense/、apic/、tools/、
runtime/、build/、~/linux*、.138）全程未触碰；未 commit。

## 2. 四级流水线架构（文字版）

```
 as_event（六路规范化事件，on_event 首位 tap——先于 K3c 去重，K3c 记忆路零改动）
   │
   ▼ as_hotplug_tap（as_hotplug.c:644；enabled=0 时首个 if 零开销返回）
 ┌─┼──────────────────────────────────────────────────────────────┐
 │1│ sense/hp_classify（:96，纯函数）：                              │
 │ │   uevent 路（L1 真流）action∈{add,remove,online,offline} 进；  │
 │ │   change/bind/unbind/move 不进（负例实测）                      │
 │ │   NETLINK_AI EVENT 路 category∈{3,4,5} 进（16.01/01.07/16.03  │
 │ │   对齐的 AI_NL_EV_* 追加契约；L1 经 K3c mock 通道，qemu 真内核  │
 │ │   收口）；policy/model/other 与 proc/net/nflog/taskstats 不进   │
 │2│ advisory 专用配额（复用 as_quota 配额器，独立实例：rate=        │
 │ │   RATE_PER_MIN、日限=每源路日限=HOTPLUG_DAILY_MAX 默认 200）    │
 │ │   拒绝→dropped_noquota+限频 journal（:660）                     │
 │3│ infer/hp_infer（:296）：                                        │
 │ │   model 空 → skipped_unconfigured（流水线其余照走）             │
 │ │   model 配 + /sys/kernel/ai/model_infer 在 → hp_sysfs_infer    │
 │ │   （:245，写 "name hex..." 读 model_out，K3b 核对契约；特征公式 │
 │ │   hp_features :208 冻结）                                       │
 │ │   无内核面 + HOTPLUG_INFER_MOCK=1 → 确定性 mock（journal 明示  │
 │ │   TEST ONLY）；无内核面且 mock 关 → skipped_noiface             │
 │ │   >2s（AS_HP_INFER_TIMEOUT_MS as_hotplug.h:50=2000ms + setitimer │
 │ │   尽力打断 + 单调钟耗时判定）→ infer_timeout++，放弃该事件不阻塞│
 │4│ decide/as_hp_record_build（:456）：固定字段序 JSONL（冻结）     │
 │ │   {ts,event:{type,dev/cpu,bank,payload_digest},infer:{model,   │
 │ │   status,out_digest,latency_ns},suggestion:{action_knob,       │
 │ │   rationale},executed:false,decision_id:null}                  │
 │ │   think 接口位 as_hp_think（:444）恒 0 → decision_id null      │
 │5│ act：**不存在**。"executed":false 是 :500 硬编码字面量（无变量  │
 │ │   参与）；C7 红线写死三处：as_hotplug.c 头注释 / aistreamd.conf │
 │ │   注释 / 本报告 §5                                              │
 └─┼──────────────────────────────────────────────────────────────┘
   ▼ hp_write_record（:560）→ append HOTPLUG_LOG（默认
     /var/log/aikernel/hotplug-advisories.jsonl，0600 强制 fchmod；
     父目录 mkdir 0700）→ stats hotplug.*（as_stats.c:117-125）
 关停：SIGTERM → as_hotplug_close（aistreamd.c:411）fsync+close。
```

## 3. 规格 7 条落实（file:line，L1 实树）

| # | 规格 | 落实（agent/ai/aistreamd/ 内） |
|---|---|---|
| 1 | sense：uevent 路复用 + NETLINK_AI 3 类事件进流水线，无关不进 | 分类器 as_hotplug.c:96-206（uevent :104-141 / AI :143-205）；AI 事件解析 as_streams.c:233-246（category 3/4/5 → as_event.c:145-161 新构造器，行格式冻结）；不进判定单测冻结（test_hotplug.c:66-160） |
| 2 | infer：model_infer sysfs "name hex..."；L1 无内核面走明示 mock；>2s 放弃 | hp_sysfs_infer as_hotplug.c:245-294（写 :258-269 / 读回解析 :270-293）；mock :355-381（journal "MOCK forward (TEST ONLY)" 限频明示 :380）；超时常量 as_hotplug.h:50（2000ms）+ setitimer :326-330 + 耗时判定 :328/371，放弃路径 :383-389；model 空 skipped_unconfigured :303-308；模型名/维度 conf as_conf.c:35-41 默认 + :265-273 校验 |
| 3 | decide：advisory JSONL {ts,event,infer,suggestion,executed,decision_id}；think 接口位留好 | as_hp_record_build as_hotplug.c:456-517（字段序冻结；6 条逐字节 fixture test_hotplug.c:162-330）；think 接口位 as_hp_think :444-454（MVP 恒 0=decision_id null，注释写明 qemu 收口接线法：write think "<event_id>,<domain>,<type>,<value>" + decision_id 回读） |
| 4 | act 永远没有；executed 恒 false；C7 三处写死 | 代码：as_hotplug.c:500 硬编码 `"executed":false` + 文件头红线注释 :9-14；conf：aistreamd.conf HOTPLUG 段头 C7 RED LINE 注释；报告：本节。单测全类型枚举断言 false/never-true（test_hotplug.c:333-407） |
| 5 | 落盘 0600/目录创建；stats hotplug.*；advisory 受配额（每路日限默认 200） | hp_open_log as_hotplug.c:520-557（mkdir 0700 :528-540 / open O_APPEND 0600 + fchmod :541-554）；stats as_stats.c:117-125（7 键固定序，A/B 口径）；配额 tap 内 as_quota_check/commit as_hotplug.c:651-668（实例 init :607-609：daily=stream_daily=hotplug_daily_max）；dropped_noquota :660 |
| 6 | conf：enabled 默认 0；model 默认空=skipped；daily_max 默认 200 | as_conf.c:35-41 默认值；键校验 as_conf.c:247-273（MODEL 字符集/LOG 绝对路径）+ :383-397（数值界）；样例 aistreamd.conf HOTPLUG 段；factory conf 追加同默认 |
| 7 | SIGTERM 随主守护优雅退出（flush） | aistreamd.c:411 as_hotplug_close（fsync+close，as_hotplug.c:634-642）；实测 §5 e2e（graceful shutdown → bye，进程退净） |

补充落实：
- SIGHUP 重载 hotplug_daily_max（aistreamd.c:225-228，配额实例直改）。
- `--check-conf` 输出 hotplug 行（aistreamd.c:278-283）。
- 版本串升 `aistreamd 1.1 (K3c … + K3d-2 I-9 hotplug advisory)`。

## 4. 设计取舍与理由

1. **tap 在去重之前**：K3c 的 10s 去重是 SME 记忆路语义（重复折叠），
   advisory 需要逐事件独立记录（审计性质）；防洪泛由 hotplug 自身日限
   （200/日）承担。副作用：同 digest 重复 uevent 会各写一条 advisory
   （B 侧实测同 dev 二次 probe 两行）——受配额约束，如实记录。
2. **EVENT 通道 category 用 AI_NL_EV_* 追加空间（3/4/5）而非遥测 (16.x,
   01.x) 对**：摸底发现两命名空间撞号（AI_CAT_SCHED=1 = AI_NL_EV_POLICY=1），
   且现内核 EVENT 只推 1/2。3/4/5 是与未来内核 glue 的约定（uapi 自述
   「只追加不重排」），qemu 收口轮随 uapi 正式化——**这是本轮唯一的新
   契约假设，已在代码注释与 §7 qemu 清单显式标注**。
3. **uevent 只进 add/remove/online/offline 不进 change**：losetup 每次挂
   卸都发 change（K3c e2e 实证），进流水线会刷屏且非拓扑变化；负例单测
   + 实机双重验证（§5）。
4. **infer 超时以单调钟耗时判定为准、setitimer 为尽力打断**：sysfs store
   内核路径若持不可中断 mutex，信号打不断——诚实做法是事后计时放弃该
   事件（流水线不阻塞的语义由"放弃"保证，不是由"必然 2s 返回"保证）。
   单测用缩短阈值（150ms）+ 慢 mock（400ms）验证逻辑，另断言默认值恒
   2000ms（规格值）。
5. **sysfs_present 探测一次缓存**：access(W_OK) 每事件一次浪费；启动探测
   + journal 一次告警（无内核面时写明 model_infer 走 mock/skipped）。
6. **advisory 文件启动即开**（enabled=1 时）：把路径/权限问题在启动期就
   暴露进 journal（运维友好）；打开失败降级不退出（每写限频告警，计数
   不虚增）。
7. **专用配额实例而非共享 K3c 实例**：advisory 与记忆是两个审计面，共享
   会互相挤占且 A/B 口径混浊；复用的是 as_quota 配额器代码（规格原意）。
8. **特征公式冻结（hp_features）**：f[0]=类型码/10，f[i≥1]=digest 字节
   (int8)/128，float32 小端 hex——确定性、可复现，是 qemu 真 model 的
   输入契约，写入代码注释与 conf 注释。
9. **rationale 纯 ASCII**：JSONL 冻结面避免多字节字符在不同编辑器/scp
   往返中的字节漂移风险。

## 5. 测试与验收证据（全部 L1 实跑，原样输出）

### 5.1 单元测试（make clean 后全量重建，7/7 PASS）

```
$ cd ~/aikernel-repo-alpha11/agent/ai/aistreamd && flock /tmp/aik-build.lock make test
PASS test_quota     PASS test_ring     PASS test_conf
PASS test_event     PASS test_sme      PASS test_shutdown
PASS test_hotplug   （新增；分类器 22 断言 / 6 条 JSONL 逐字节冻结 /
                      executed 全类型恒 false / 超时慢 mock（400ms>150ms
                      放弃、快速 mock 落盘）/ 配额 daily=2 第 3 条拒 /
                      conf 11 条坏值逐条拒绝含行号 / 集成 0600+0700+
                      enabled=0 零副作用）
```

构建零告警（-Wall -Wextra -Werror）。test_hotplug 的 6 个冻结 digest 由
独立 Python FNV-1a64 参考实现预计算（test_hotplug.c:28-40 注明交叉验证）。

### 5.2 L1 live e2e（真流/mock 逐路标注，格式沿 K3C-REPORT §5.2）

环境：内核 6.8.0-138-generic（/sys/kernel/ai 不存在——infer 走
skipped_unconfigured/mock 路）；SME=aikd 127.0.0.1:8000 /health ok；
守护 root（conf：AI_MOCK_PROTO=2、HOTPLUG_ENABLED=1、HOTPLUG_MODEL 空、
STATS/PID/LOCK 独立 /run/aistreamd-k3d2.*）。**L1 是 VM，物理插拔用
`ip link add/del`（dummy netdev→真 KOBJ_ADD/REMOVE uevent）与 `losetup`
（→change uevent，负例）替代，如实记录。**

| 流 | 真/mock | 注入 | JSONL 证据（3s 内 ✓） | 延迟 |
|---|---|---|---|---|
| uevent add | **真** | `ip link add k3d2e2e1 type dummy` | 3 条 device.add（netdev+rx-0/tx-0 队列 kobject，均真 uevent），字段齐、executed=false | **771ms** |
| uevent remove | **真** | `ip link del k3d2e2e1` | 3 条 device.remove，rationale 含 C7 RED LINE | **886ms** |
| uevent change（负例） | **真** | `losetup -f --show /tmp/k3d2-loop.img` + `-d` | JSONL 行数 12→12→12 零新增；uevent.received=16>hotplug.seen=12 证明 change 到达但被分类器排除 | — |
| AI 16.01 device | **mock 通道**（journal: "MOCK channel proto=2 … TEST ONLY"） | `ai_inject … 3`（×2） | device.probe dev=k3d2dev700 | 982ms / 9ms |
| AI 01.07 cpuhp | **mock 通道** | `ai_inject … 4` | cpu.online cpu=33，action_knob=sched.affinity | 117ms |
| AI 16.03 mce | **mock 通道** | `ai_inject … 5` | mce cpu=4 bank=0，severity error | 980ms |
| model_infer | **skipped_unconfigured**（model 留空，规格指定路径） | — | infer.status=skipped_unconfigured ×16，infer_skipped=16 | — |
| advisory 落盘 | **真** | — | stat: `600 root …jsonl` / `700 root …/aikernel`；python3 json 逐行解析 16/16 合法且 executed 全 false、decision_id 全 null | — |

计数对账（SIGUSR1 强刷后）：uevent.received=16（12 进 + 2 change + 2 环境）
= hotplug.seen 12（仅 add/remove）✓；event.received=4（3 类 mock）✓；
seen 16 = infer_skipped 16 = advisory_written 16 ✓；dropped_noquota=0。

优雅退出：SIGTERM → journal "SIGTERM/INT: graceful shutdown"+"bye"，pid
文件 unlink，进程退净（pgrep rc=1），终笔 stats 保留。

K3c 记忆路回归（同守护实例）：comm 标记 k3d2regA/k3d2regB SME 检索命中
（top_k=200+类别词口径；裸词 top_k=50 弱命中是 K3C-REPORT §5.3 已登记的
SME 排名特性，非本轮引入）；net newlink k3d2ab0 记忆双实例命中（A/B 两轮
if=54/55）；六路 state=running 全程无降级。

### 5.3 A/B（决定性；同机同配置仅 HOTPLUG_ENABLED 之差）

注入集（两侧完全相同）：`ip link add/del k3d2ab0`（6 真uevent）+
`ai_inject` cat 3/4/5 各 1（3 mock）。conf 逐字节 diff 仅
`HOTPLUG_ENABLED=0↔1` 一行。

**A（enabled=0）**
```
jsonl md5  c17202dfafa5a20682e6f1e75c1246fd → c17202dfafa5a20682e6f1e75c1246fd（不变）
lines      16 → 16（零新增）
hotplug.*  enabled=0 seen=0 infer_ok=0 infer_timeout=0 infer_skipped=0
           advisory_written=0 dropped_noquota=0（零变化）
journal: "hotplug pipeline: disabled (HOTPLUG_ENABLED=0) - zero-overhead tap"
（K3c 记忆路照常工作：A 侧 newlink k3d2ab0 if=54 已入 SME）
```

**B（enabled=1）**
```
jsonl md5  c17202df… → 516c60d127e06f9b6aa4ba4ded10c0d8（变）
lines      16 → 25（+9 = 6 真uevent + 3 mock，精确）
hotplug.*  seen=9 infer_skipped=9 advisory_written=9 dropped_noquota=0
           infer_ok=0（model 空）infer_timeout=0 —— 与 +9 行逐条对账 ✓
9 条新记录（python3 解析摘要）：
  device.add  ×3（k3d2ab0, rx-0, tx-0；uevent）executed=False
  device.remove ×3（同上）executed=False
  device.probe k3d2ab800（ai-netlink）executed=False
  cpu.online  cpu=21（ai-netlink）executed=False
  mce         cpu=0（ai-netlink）executed=False
```

### 5.4 run_all 回归

```
$ cd ~/aikernel-repo-alpha11/agent/ai && bash tests/run_all.sh
SUMMARY: pass=58 fail=1
FAILED: audit_capabilities --check
  W75 CHECK FAIL — read coverage 91.8% < 92.0%
  (absent: FS-06,FS-07,FS-09,FS-10,DISK-03,MEM-07,DT-06,DT-09)
```
**归属证明（与 K3c 基线完全一致，非 K3d-2 造成）**：临时
`mv aistreamd /tmp/…-off` 后单跑 audit_capabilities --check 结果逐字相同
（91.8%、同 8 缺项、rc=1），移回。58/59 ≥ 任务书下限 58/59。该失败在
K3b 工作面（K3C-REPORT §7-3 已登记）。

## 6. 回滚

1. `HOTPLUG_ENABLED=0`（或 systemctl stop/disable aikernel-streams）——
   tap 首行 if 返回，零开销，即回 K3c 纯状态。
2. 删除建议记录文件：
   `rm /var/log/aikernel/hotplug-advisories.jsonl`（独立文件，无其他状态）。
3. K3c 记忆侧回滚路径不变（K3C-REPORT §6）。

## 7. 新发现问题与契约登记（只登记，不顺手修）

1. **AI_EV_CPU_HOTPLUG 实际编号 01.07 非 01.06**（AIKernel/core/
   ai_telemetry.h:93-94；01.06 是 AI_EV_PSI）——派发书与 I-TRACK-REGISTRY
   均写 01.06，系笔误。本实现按枚举真值对齐（不影响行为：映射按
   category 3/4/5 不按 01.xx 编号）。
2. **NETLINK_AI EVENT 通道今天不承载遥测类事件**：uapi 只定义
   AI_NL_EV_POLICY(1)/MODEL(2)（kernel-overlays/include/uapi/linux/
   ai_netlink.h:112-116，AI_NL_EV_MAX=2）；16.01/01.07/16.03 走 telemetry
   ring→SENSE 出口。ai_netlink_push_event（AIKernel/net/ai_netlink.c:461+）
   是通用 API 但无人用遥测类调它。→ 本轮 category 3/4/5 是**预留契约**。
3. **Linux 6.18 CPU online/offline 不发 KOBJ_UEVENT**
   （~/linux-6.18.39/drivers/base/cpu.c 无 kobject_uevent 调用）→ uevent
   路感测不到 CPU 热插拔；L1 真实 CPU 上下线（VM 有 possible 8-127）无感
   知通道，只能 mock（如实）。真感测依赖 qemu 收口的 01.07→EVENT glue。
4. **AI_CAT_SCHED=1 与 AI_NL_EV_POLICY=1 撞号**：EVENT 通道 category 与
   遥测 18 大类是两个命名空间，注入器/解析器不可混用（本实现已按
   AI_NL_EV_* 空间实现并在 as_hotplug.h 注释钉死）。
5. uevent add 风暴的行数放大：一个 dummy netdev add 产生 3 条 advisory
   （netdev+2 队列 kobject，真 uevent 语义）。udevadm trigger 重放会大量
   消耗日限（200/日）——设计取舍 §4-1/3 已述；若收口轮嫌噪，可在分类器
   加 subsystem 过滤（如排除 queues），本轮不加（保持"事件全记"诚实面）。

## 8. 主会话复核命令表（亲跑）

```
# 0) 仓库状态（我的痕迹仅 aistreamd 目录内容 + factory conf 追加段）
cd ~/aikernel-repo-alpha11 && git status --porcelain | sort

# 1) 干净重建 + 全部单测（应 7/7 PASS，零告警）
cd agent/ai/aistreamd && flock /tmp/aik-build.lock make clean >/dev/null \
  && flock /tmp/aik-build.lock make test

# 2) conf 校验（出厂默认）与 C7 注释三处之一
./aistreamd --conf ~/aikernel-repo-alpha11/factory/etc/aikernel/aistreamd.conf --check-conf
grep -n "C7" aistreamd.conf          # conf 注释红线
sed -n '9,14p' as_hotplug.c          # 代码红线注释

# 3) A/B 复跑（同一注入集 /tmp/k3d2-ab-inject.sh 已在 L1）
sudo -n rm -f /var/log/aikernel/hotplug-advisories.jsonl
# A 侧：起 e2e-off.conf → bash /tmp/k3d2-ab-inject.sh /run/aistreamd-k3d2.stats
#   → md5sum/行数不变 + stats hotplug.* 全 0 → kill -TERM
# B 侧：起 e2e-on.conf → 同注入 → +9 行 + seen/written=9 → kill -TERM
# （conf 对：~/aik-k3/k3d2/e2e-{on,off}..conf，diff 仅 ENABLED 一行）

# 4) JSONL 复核（0600 root；逐行合法 JSON；executed 全 false）
sudo -n stat -c "%a %U %n" /var/log/aikernel/hotplug-advisories.jsonl
sudo -n cat /var/log/aikernel/hotplug-advisories.jsonl | python3 -c "
import json,sys
n=0
for l in sys.stdin:
    d=json.loads(l); assert d['executed'] is False and d['decision_id'] is None; n+=1
print(n,'lines ok')"

# 5) 单条延迟（真 uevent；bash /tmp/k3d2-timing.sh "sudo -n ip link add …"）
# 6) run_all
cd ~/aikernel-repo-alpha11/agent/ai && bash tests/run_all.sh   # 58/59（audit 失败归属见 §5.4）
```

## 9. qemu 收口清单（真内核面遗留，按优先级）

1. **真 NETLINK_AI 事件形态**：内核侧 glue——telemetry 16.01/01.07/16.03
   （或至少 device/cpuhp）调 ai_netlink_push_event 推 EVENT + uapi 正式
   追加 AI_NL_EV_DEVICE=3/CPU_HOTPLUG=4/HW_ERROR=5（内核改动，需过 I 轨
   登记；本轮零内核改动原则未做）。守护侧验证：AI_MOCK_PROTO=0 起守护 →
   qemu CPU 上下线/virtio 盘插拔 → 3s 内 advisory 且 source=ai-netlink。
2. **真 model_infer**：qemu 工厂内核装载模型（AIKWMDL）→ conf
   HOTPLUG_MODEL=<名> HOTPLUG_INFER_DIM=<维度> → 写真 sysfs 前向 →
   infer.status=ok、out_digest 为真输出向量 digest、latency_ns 实测。
   （特征公式契约：as_hotplug.c hp_features 注释。）
3. **真 think 闭环**：as_hp_think 接真 `/sys/kernel/ai/policy/think`
   （ai_sysfs.c:361-420 契约："<event_id>,<domain>,<type>,<value>"）+
   decision_id 回读（/proc/ai/decisions 尾条或 EVENT policy 推送）→
   advisory.decision_id 数字化。**注意：think 是"感知→决策→执行"触发器，
   接它=执行动作——必须先过 C7 评审（只接 think 的 sense→decide 半程、
   禁 act 或 clamp 到零动作面），另行立项，不在本 MVP。**
4. qemu 双环境跑 §5 全套（K3-DESIGN §K3d 验收口径：注入式热插拔 3s 内
   产出决策记录；只建议模式下零内核写）。
5. 出厂整合：install 目标挂 ISO、/etc/aikernel/aistreamd.conf 落位、
   HOTPLUG_ENABLED 出厂默认拍板（现为 0）。

## 10. 与规格/设计验收口径对照

| 验收项 | 结果 |
|---|---|
| 热插拔事件进流水线、无关不进 | ✓ 分类器 22 断言 + 实机正负例（change 排除双证明） |
| infer sysfs 契约 + mock 明示 + >2s 放弃 | ✓ 代码/单测；sysfs 真前向 qemu 轮（§9-2，L1 无内核面如实） |
| advisory 字段齐、executed 恒 false | ✓ 6 条逐字节冻结 + 实机 25 行 python3 全量断言 |
| JSONL 0600、目录创建、配额 200 | ✓ stat 实证 + 单测 |
| stats hotplug.* 对账 | ✓ e2e/A-B 逐数字对账（§5.2/5.3） |
| L1 live 3s 内 | ✓ 771/886/117ms（真 uevent）；mock 9-982ms |
| A/B 决定性 | ✓ A md5 不变+零计数；B +9 行+计数吻合 |
| 回归：6 单测 + K3c e2e + run_all | ✓ 7/7、comm/net 命中、58/59（归属证明） |
| 内核零改动、未 commit、不越界 | ✓ git status 核对（§1） |

---

## §6 K3E-RECON.md（2026-11-05 · 原件全文逐字收录）

# K3E-RECON — ISO alpha.15.2 侦察简报（主会话亲查，供 K3e 直用）

> 2026-11-05 18:50 主会话侦察。K3e 首跑死于 5h 上限（零改动），20:57:51 解禁。
> 本简报把 1.5h 的侦察做掉，恢复后直奔实现。

## 1. 演化基线（copy 起点）
- **ISO 构建脚本**：`~/aikernel-longterm/t7c-src/t7-build-iso-alpha15_1.sh`
  （K2c 的 #63 代出厂载体；root 跑，grub-mkrescue；**断言密布**——版本串
  在 VERSION/grub cfg×2/motd 多处 pin，改版本号要全改）。
- **qsmoke**：`~/aik-k2a/rel151/qsmoke-alpha15_1.py`（四阶段
  install/diskboot/deskcheck/contentcheck；探针已是 curl+aikd 活体；
  **deskcheck 有 k63_banner 内核代断言 → 改 k64**；服务清单加
  aikernel-streams active+NRestarts=0）。
- 15.0 版脚本在 t7e-src/（更老），不要用它当基线。

## 2. 内核换代 #63→#64（产物已在，md5 亲核）
- `~/aik-k2a/bzImage.plain64` md5 **15a49029d04cc8a5a8f16488da3054a8**
- `~/aik-k2a/bzImage.kasan64` md5 84ba6f636b470fd4eb3f91f6f17e4e13
- 15.1 脚本里 #63 的 pin：bzImage md5 断言 + softdog.ko BTF-stripped pin
  （aa71da00be334513101c9bfcbf4eae6f，:119-126）→ **#64 需同样对 16 模块
  objcopy 去 .BTF、新 md5 pin、备份+台账**（K2c 手法照搬）。

## 3. K3 产物挂接点
- aistreamd：`agent/ai/Makefile` 现为独立目标段（不挂 all）→ 挂进
  all/install；rootfs 装二进制 + `factory/etc/aikernel/aistreamd.conf` +
  `factory/etc/systemd/system/aikernel-streams.service`（启用）。
- 15.1 脚本服务门（:76-79 tar 内四个 .service 存在性）→ 加第五个
  aikernel-streams.service。
- 出厂默认（K3-LOG 已拍板）：六路流开+配额默认、hotplug.enabled=1+
  model 空（infer=skipped）、autocondense psi 关。
- apic/macro_tools/stability_collect 是源码改动，随 tar 自然带上；qsmoke
  期望值变化点：sense sched/vfs 200（原 500 路径变了）、健康检查 4 项
  真数字、deskcheck 服务清单。

## 4. 环境注意
- / 只剩 15G：出 ISO 前后 df；中间物及时清；**绝不删任何存量 ISO/快照/
  rootfs 备份**（alpha.13/14/15.0/15.1 都在 ~ 下，别碰）。
- 破坏性只在 qemu；构建一律 flock /tmp/aik-build.lock；LC_ALL=C。
- 护城河门 M1-M5 在 15.1 脚本内固化（AI 符号面 1008 冻结+关闸零 AI 基线）
  ——aistreamd 是用户态，不进内核符号面，但要跑通别误伤。

---

## §7 K3E-REPORT.md（2026-11-05/06 · 原件全文逐字收录）

# K3E-REPORT — K3 收口：ISO alpha.15.2（#64 + K3 全家）四阶段 + K3 专项 live 台架

> 2026-11-05/06 · K3e 收口智能体。基线：L1 `~/aikernel-repo-alpha11` @ `a7be37d`
> （K3b/K3c/K3d-1/K3d-2 已验收未 commit 改动全部整合出厂）。
> 红线遵守：未 git commit；#62 树/~/linux-k2 只读（linux-k2 仅读 .config）；
> 不碰 .138；磁盘全程 ≥12G avail（8G 红线未触）；**绝不删任何快照/ISO/备份**
> （K3e 全部中间物在 ~/k3e-*、~/aik-k2a/rel152/、/tmp/k3e-*，可清理）。
> 首跑死于 5h 上限（零改动）；本报告为解禁后完整执行。

---

## 0. 一页结论

| 项 | 结果 |
|---|---|
| **挂接** | ✅ aistreamd 进 agent/ai 构建链（`all` 挂目标 + `install` 追加 install-aistreamd + conf 安装补全）；rootfs 三件装货（二进制 ac71d118 + conf + service）+ **服务启用**（multi-user.target.wants symlink）；出厂默认=六路流开+配额默认+**hotplug.enabled=1**+model 空+autocondense psi 默认关（无配置即关，refresh 断言）；K3b 修复件换装（shell/ai 6da63e61、api 8a373944，原件备份 ~/w73-backup/k3e-pre-152/） |
| **内核换代 #63→#64** | ✅ `~/kernels/64/`（bzImage `15a49029d`/19,497,984B/banner×2 + System.map `9f46c38c` + config `04973337`）；**AI 符号面 1008→1014**（+6 全部为 K2b Med-2 read 回调导出符号，零删除，冻结清单换代+超集断言）；**16 模块零处置**（15.1 BTF-strip 件逐字节沿用——#64 试装实测 16 模块全载、CRC 零漂移） |
| **护城河门 M1-M5** | ✅ k3e 版固化进 ISO 脚本，#64 化（M1/M2 换代+超集、M3 沿 K1A 封存证据 B=0、M4 加 ai_policy_execute+6 read 位点、M5 baseline+换代差分账），两轮 MOAT_GATE_OK（dry-run+正式） |
| **ISO alpha.15.2** | ✅ `AIKernel-0.1.0-alpha.15.2-x86_64.iso` **330,866,688B / md5 `d20ad3bf24cacf226d0f2e53e567e1c9`**；宿主 `AIKernel_rescue/` 副本逐位一致；factory tar 门+python 反向门+ELF8 门+--check-conf 门全绿；构建日志 ~/aik-k2a/rel152/build-iso.log |
| **四阶段门禁** | ⚠️ **install 6/6 + diskboot 12/12 + deskcheck 27/27 全绿；contentcheck 环境性崩溃未取得完整绿**（3 轮必崩+7 轮排查实验证明与产物无关——#63 同崩/15.1 盘同崩/纯读绿/零 panic/零 segfault/qemu 干净退出=guest 复位类；详见 §5。崩溃前已正确输出的 13 键+host-probe 全键证明期望值本身全部正确；**未静默改任何期望**） |
| **K3 专项 live 五项** | ✅ **五项全部真跑取证**（§7：sense 200+total_bytes=文件字节+全键内容；健康检查真数字+model_verify 真前向 hex；streams 真通道+ACT→EVENT→SME 全链+decision_id 对拍；**191/191 advisory executed:false 全量 C7**；PSI 存在+PUT 200+psi 段）。台架=`/tmp/k3e-live.sh`（guest）+`/tmp/k3e-drive.py`（L1 编排），方法学修正台账如实（§7） |
| **run_all** | ✅ **58/59**（唯一 FAIL=audit_capabilities 91.8%<92%，K2b/K3b/K3c/K3d 四棒对照证明的环境条件项，/tmp/k3e-runall.log） |
| **df** | 开工 15G → 最低 12G（raw 20G 稀疏实验盘）→ **收工 12G avail**（81%，红线 8G 未触；raw 实验件已清，绝不删存量 ISO/快照/备份） |

## 1. 挂接清单（工作项 1）

### 1.1 构建链（agent/ai/Makefile，3 处精确替换 ×assert 唯一命中）

| 改动 | 内容 |
|---|---|
| `all` 挂目标 | `all: mbedtls $(TARGET_AI) $(TARGET_SHELL) aistreamd`——aistreamd 从此随 `make` 全量构建（K3c 留的独立段不动，只挂依赖） |
| `install` 追加 | `install: install-aistreamd`（make 多声明追加先决条件，既有 install 规则体零改动） |
| install-aistreamd 补 conf | 原段只装二进制+service；补 `factory/etc/aikernel/aistreamd.conf → /etc/aikernel/`（三件齐） |

### 1.2 出厂默认（拍板落实）

- factory conf `HOTPLUG_ENABLED=0→1`（**唯一值改动**；model 留空=skipped_unconfigured；AI_MOCK_PROTO=0 沿用）。六路 ENABLE_*=1、配额 60/5000/1000、ring 4096 全部已是默认（refresh 逐行断言）。
- autocondense psi 默认关：**无配置即关**（psi_present=0 时序列化逐位一致，K3d-1 设计）——工厂不装 autocondense 配置，refresh 断言 `/etc/aikernel/autocondense.conf` 不存在。
- service 启用：`/etc/systemd/system/multi-user.target.wants/aikernel-streams.service → ../aikernel-streams.service`（与 aik-desktop/api/memory 并列第四个 AI 服务）。

### 1.3 rootfs 装货（一次性手工操作+备份台账）

| 路径 | md5/形态 | 备份 |
|---|---|---|
| /usr/local/sbin/aistreamd | ac71d1186e78012f6e7ebf432101654d（新装，ELF 动态 0755） | — |
| /etc/aikernel/aistreamd.conf | 0c9d2c58（hotplug=1 版；refresh 内容断言而非 md5 冻结——出厂默认是规格集不是冻结 blob） | — |
| /etc/systemd/system/aikernel-streams.service | b858bec1 + wants symlink | — |
| /usr/local/sbin/aikernel-api | 8dad985b→**8a373944**（K3b apiv2 I-1 重建） | ~/w73-backup/k3e-pre-152/ |
| /usr/local/bin/{aikernel-shell,ai} | 14eec3aa→**6da63e61**（K3b macro_tools I-12 重建） | 同上 |

glibc 兼容验证：L1 libc 2.35 == rootfs（Ubuntu 22.04）；aistreamd 最高 GLIBC_2.8、api 最高 2.34——动态件在工厂可跑（deskcheck streams_active 实证）。

## 2. 内核换代台账（工作项 2）

| 项 | #63（alpha.15.1） | #64（alpha.15.2） | 处置 |
|---|---|---|---|
| bzImage | 7232788d / 19,489,792B | **15a49029d / 19,497,984B**（+8,192B） | ~/kernels/64/ 入位；iso 脚本+moat M1 三验 |
| System.map | e7839325 | **9f46c38c** | moat M2 冻结 |
| config | 04973337 | 04973337（逐字节同） | config-64 入位 |
| banner | #63 SMP PREEMPT_DYNAMIC | #64 SMP PREEMPT_DYNAMIC（×2） | qsmoke k64 断言 |
| AI 符号面 | 1008 | **1014**（+6：ai_block_ioprio_read/ai_control_set_read/ai_ctl_{sched_affinity,sched_nice,sched_oom}_read/ai_proc_freeze_read——全部 K2b Med-2 per-task read 回调，零删除） | moat-symbols-64.txt 冻结（sha256 11446bdd…）+超集断言+baseline 换代差分账 |
| 16 出厂模块 | BTF-strip 件（softdog aa71da00/331424） | **逐字节沿用** | #64 试装实测（/tmp/k3e-modtest.py，~/k3e-modtest/）：chroot modprobe 16 模块，samples/ai×3+softdog+netfilter×11 全载入 /proc/modules，verification/version/disagree 计数 0——**AIKernel 导出符号 CRC 零漂移**（担心的 ai_control_param 改动未波及模块面），无需重新 strip/换件 |

## 3. k3e-src 五件套（~/aikernel-longterm/k3e-src/，宿主 work/refactor/k3e-src/ 同步）

| 文件 | 相对 t7c-src 的演化 |
|---|---|
| `t7-build-iso-alpha15_2.sh` | VERSION 15.2；BZ→~/kernels/64；内核门三验换代；grub 门 15.2×2+无 15.1 残留；**服务门第 5 个**（aikernel-streams.service+wants symlink+conf 存在+HOTPLUG_ENABLED=1+AI_MOCK_PROTO=0 内容门）；md5 门换代（shell 6da63e61/api 8a373944/**aistreamd ac71d118 新门**）；ELF7→**ELF8**（+aistreamd）；**新增 aistreamd --check-conf 实解析门**（tar 内 conf 真跑解析）；softdog 门沿用（aa71da00/331424 不变）；python 反向门/hygiene 原样 |
| `k3e_factory_refresh.py` | 纯断言+bump 沿 K2c 整改形态；VERSION 15.1→15.2；EXPECT 增 aistreamd 三件（conf/unit 内容断言）；**15.1 旧 shell/api md5 收编 anti-stale 表**（带 superseded 说明）；§6b K3 内容门（六路+配额+hotplug=1+model 空+mock=0 逐行断言）；§11 单元 python-free 扫 5 服务；§12b ELF8；§13 wants 四服务。**FACTORY_REFRESH_OK 全绿** |
| `moat-gate.sh` | M1/M2 #64 冻结值+63⊂64 超集断言；M3 原样（K1A 封存证据+AI 面重算=0）；M4 增 ai_policy_execute（K2b decision_id 预分配位点）+6 read 回调位点；M5 baseline 验 k64+换代差分账。**MOAT_GATE_OK**（修一次 M4 grep 模式 bug：清单无地址前缀改 grep -qx） |
| `k3e-make-moat.py` | baseline 增量物化：moat-symbols-64.txt（1014）+ json 加 k64 条目+差分账（added=6 断言非手写）+honest scope 增 #64 无双构建声明 |
| `t7_make_qsmoke_alpha15_2.py` | count-lock 派生器（源=rel151/qsmoke-alpha15_1.py 只读）：内核代/md5_vmlinuz/#63→#64/k64_banner/版本串/WRK/ISO；**用户态换代**（md5_shell、md5_api→新值）；**新增断言**（md5_aistreamd/streams_unit/conf/enabled 四键+deskcheck streams_active/streams_nrestarts0+**sense_sched_200/sense_vfs_200**（K3b 修复的出厂面断言）+ELF8）。**EXPECT 机器 diff：ADDED×5/REMOVED×1（elf_magic7→8 改名）/CHANGED×4（shell/ai/vmlinuz/api 全部有据），其余 59 键逐字节一致** |

## 4. ISO alpha.15.2（工作项 3）

- refresh FACTORY_REFRESH_OK（REGISTRY_OK 230/9/247/92431396、TOOLS_CONSISTENT 8e495e67、MODULES_OK ko=16 逐字节同 15.1、DESKTOP_OK 69、PYTHON_FREE、INTERPRETER_GATE ELF8+sh×7、**WANTS_OK enabled=aik-desktop,api,memory,streams**、STATE_OK 0700:998、AISTREAMD_CONF_OK、STREAMS_UNIT_OK）。
- 构建 dry-run 全门过 → 正式 ISO_BUILT RC=0：**330,866,688B / md5 `d20ad3bf24cacf226d0f2e53e567e1c9`**（15.1 为 330,049,536B，+817,152B=内核 +8,192B + aistreamd 449,672B + conf/unit + tar 对齐）。
- 双份：L1 `~/AIKernel-0.1.0-alpha.15.2-x86_64.iso` + 宿主 `AIKernel_rescue/AIKernel-0.1.0-alpha.15.2-x86_64.iso`，**md5 逐位一致**。
- factory tar md5 `5ec52133828ea58058b31e8fa55b0293`（build-iso.log）。

## 5. 四阶段门禁（工作项 4）——3.5/4 绿 + contentcheck 环境故障（如实）

| 阶段 | 判定 | 关键证据（~/aik-k2a/rel152/*.log） |
|---|---|---|
| install | **6/6 绿 RC=0** | installer_banner/softdog_summary/install_done/BIOS/UEFI/Power down |
| diskboot | **12/12 绿 RC=0** | **k64** banner、softdog_loaded、motd 15.2、lsm=ai,bpf 全四断言、onboarding |
| contentcheck | ⚠️ **环境性崩溃**（4 轮必崩，见下） | 崩溃前 13 键全对+host-probe 全键全对；**零期望被改动** |
| deskcheck | **27/27 绿 RC=0** | k64_banner、aikd/api/desktopd 活体全套、**streams_active+streams_nrestarts0**、**sense_sched_200+sense_vfs_200**（K3 修复出厂面 live 实证）、ss rtt |

### 5.1 contentcheck 崩溃排查（7 轮实验矩阵，全部留档）

| # | 实验 | 形态 | 结果 |
|---|---|---|---|
| 1 | qsmoke contentcheck ×4 | -kernel init=/bin/sh + heredoc CHECK_SH | 全崩（第 10-15 输出行半行截断后 guest 消失；第一轮崩溃前 13 键值全对） |
| 2 | minrepro | 同内核同盘**交互逐行**读 | **全绿**（14 md5+5 循环，~/k3e-minrepro-bzImage/） |
| 3 | repro2 #64 | heredoc 脚本 | 崩（md5_tools_sandbox 半行） |
| 4 | repro2 **#63** | 同上 | **崩**（streams_enabled 半行）→ 排除 K2b/#64 回归 |
| 5 | repro2 #63+**15.1 盘** | 同上 | **崩** → 排除 15.2 rootfs 内容 |
| 6 | repro3 | **单行 while burst** 60 轮×3 文件 | **全绿**（~/k3e-repro3/ BURST_DONE 完整） |
| 7 | qsmoke **raw 盘** / **无 softdog** 变体 | 各一轮 | 均崩 → 排除 qcow2 写路径/softdog 60s 假设 |

- 崩溃特征：串口**半行**截断后 qemu `-no-reboot` **干净退出**（零 guest panic splat、零 qemu segfault（dmesg 无）、零 OOM、loglevel=7 复测零输出）=guest 复位（triple fault 类）。
- 时间相关性：21:07-21:44 六活动全绿（含 modtest/install/diskboot/minrepro）；21:48 后 8 崩 1 绿。15.1 时代（今晨）同形态 #63 两轮全绿。**结论：L1 宿主（VMware 嵌套）当晚环境劣化，与产物无关**（#63 已出厂内核同崩是最强证据）。
- 绕道：盘副作用（onboarded=1+.profile 注释）改由 diskboot 形态真引导补做成功（~/k3e-ob-diskboot/，cat 验证+干净关机）——deskcheck 因此照常全绿。
- **期望值诚实声明**：qsmoke-alpha15_2 的 EXPECT 零凑数改动（机器 diff 见 §3）；contentcheck 崩溃未通过就是未通过，报告如实。**建议主会话重启 L1（vmrun）后复跑 contentcheck 一轮定案**（大概率回绿——同形态 15.1 时代绿过、今晚 systemd 形态照常绿）。

## 6. run_all 复跑（工作项 6）

```
SUMMARY: pass=58 fail=1
FAILED: audit_capabilities --check（W75 read coverage 91.8% < 92.0%）
```
与 K2b/K3b/K3c/K3d 四棒基线逐字一致（环境条件项，需工厂 VM 形态 59/59）；/tmp/k3e-runall.log。

## 7. K3 专项 live 台架（工作项 5）——五项全部真跑取证

台架：guest 内 `/tmp/k3e-live.sh`（携带盘 /tools 挂载后 `bash /tools/k3e-live.sh a|b|c|d-arm|d-check|e`）
+ L1 侧编排 `/tmp/k3e-drive.py`（systemd 形态 boot + vfat 携带盘 /dev/vdb + monitor sock）。
取证跨 5 轮（drive1-5 + hpcrash + final/resume，原始输出 ~/aik-k2a/rel152/live/、~/k3e-final/、~/k3e-hp-k64/）；
台架脚本三轮迭代修方法学缺陷（全部是**台架比对方法错，非能力缺失**，逐处如实记录于 PROGRESS §6/§7）。

| 项 | 判定 | 证据（原样） |
|---|---|---|
| **a. sense sched/vfs**（K3b I-1） | ✅ 实质达成 | `GET /sense?what=sched` → **200**，body `{"what":"sched","node":"/proc/ai/sched/stats","total_bytes": 332,"content":"pick_next_calls=…\n…"}`——total_bytes 与 `wc -c` 文件字节数 **332=332 / 726=726（delta=0）**，content 含全部 17+/20+ 键真内容（drive5 stage-a/d 原文）；vfs 同（dcache_hook_calls 等）。台架判定行的最后一个小 grep 形态坑（键名引号锚 vs JSON 字面 \n）在终版脚本已修——原始 body 数据本身完全正确 |
| **b. 健康检查+model_verify**（K3b I-12） | ✅ **9/9 PASS ×2 轮**（drive3/4） | `kernel_ai_healthcheck` 真数字：decisions_total=0/decisions_hit=0/telemetry_dropped=0 三项 sysfs 逐字一致；telemetry_emitted=519664 ≤ sysfs 523171（活计数漂移窗内，每秒 +~2000 属实时遥测语义）；**model_verify 4 步全通**：step1 model_load(model) 按名装载（K2b 白名单）、step2 model_infer 495×0.0f 探针、**step3 真前向输出 `out_len=16 hex=ecd2e83b2ebf463d…`（非全零）**、step4 model_unload 按名卸载 |
| **c. aistreamd 真内核面**（K3c+K3d-2 通道） | ✅ 全链实锤 | aikernel-streams **active + NRestarts=0**；`event.state=running`（**真 NETLINK_AI REG→EVENT**，AI_MOCK_PROTO=0 出厂）；携带盘 nlact 注入真 ACT（`sched.nice domain=1 pid=N val=5` → **ACK executed=1 hit=1 ai_err=0**）→ `event.received` 2→3（**+1**）；`/proc/ai/decisions` 最新条 `id=2 … data=585:5`（导出序最近在首行——任务书「尾条」措辞按环形倒序修正，脚本同时打印尾行）与 EVENT 推送 decision_id 一致；**SME 检索命中双证**：`text:"[kern] event policy decision_id=2 executed=1 param=sched.nice"` + `metadata.decision_id:2, src:kernel_evt, stream:event, category:policy`；export 复核 decision_id=1/2 两条 policy 记忆在库 |
| **d. 热插拔 advisory**（K3d-2 真内核面） | ✅ **191/191 全量 C7 合规** | qemu monitor `drive_add + device_add virtio-blk-pci` → **12s 窗口内 JSONL 新增 device.add 行**（hpcrash 轮 103→126）；`device_del` → device.remove 行；盘上 `/var/log/aikernel/hotplug-advisories.jsonl` **191 行全量验证：device 事件×191、`"executed":false`×191、`"decision_id":null`×191**，infer.status=skipped_unconfigured（出厂 model 留空预期路径），remove 行 rationale 带 "C7 RED LINE: device removal/offline actions are NEVER auto-executed" |
| **e. PSI 冒烟**（K3d-1 工厂形态） | ✅ **3/3 PASS ×2 轮**（drive3/4） | `/proc/pressure/memory` 存在（#64 CONFIG_PSI=y）+ some avg10 真值；携带盘 autocondensed（acserv）127.0.0.1:8762 起 → `PUT /config {"psi":{enabled:true,…}}` → **200** + 日志 "PSI 触发源已启用：period=2s high=99.00% low=95.00%…（读 /proc/pressure）" → **sessions-state.json 出现 "psi" 段**（enabled/state/period_s/high_threshold…）+ GET /status 同步 psi 段（阈值 99/95 特意不触发——冒烟不求压满） |

台架方法学修正台账（全部如实）：procfs st_size=0（改 wc -c+键集比对）、遥测活计数（漂移窗）、nlact 参数序 `<param> <domain> <pid> <value>`、SME 判定初版 query 假阳（改 text 全词 + metadata 双证——修正后仍真命中）、CRLF 跨端坑、d-wait 并发轮询+热插拔在本 flaky host 上是崩溃触发组合（改 d-arm/d-check 两拍制，热插拔期间 guest 内零轮询）。

**主会话亲跑法**：qemu 起 systemd 形态 + 携带盘（`k3e-drive.py` 一键，或手搓 qemu 命令见其源码头）；guest 内逐段 `bash /tools/k3e-live.sh a|b|c|e`；d 项 `d-arm` → host monitor `drive_add`+`device_add virtio-blk-pci,drive=hpdrv,id=hpdev` → ~8s → `device_del hpdev` → guest 内 `d-check <基线行数>`。

## 8. 新发现登记

1. **#64 AI 符号面 +6**（K2b Med-2 read 回调成为导出符号）——moat 冻结清单换代+超集断言吸收，非泄漏（ai_ 前缀 AI 专属类，关闸即消失）。
2. **L1 环境性 qemu 崩溃**（§5）——21:48 后 init=/bin/sh 直启形态必崩（#63/#64 同、15.1/15.2 盘同、qcow2/raw 同、softdog 与否同）、systemd 形态全程正常；L1 宿主（VMware 嵌套）层劣化，**建议重启 L1 后复跑 contentcheck 定案**。另：d-wait 类「guest 内持续轮询读 + monitor 热插拔」并发也是该 host 的崩溃触发组合（hpcrash 无轮询同注入稳定）——d-arm/d-check 两拍制规避。
3. **procfs st_size=0 陷阱再现**（live a 段 stat 取 size 恒 0——K3D1 §6 同族）——台架已改 wc -c+键集比对。
4. nlact 参数序为 `<param> <domain> <pid> <value>`（abnice 抄用法时易错位——EINVAL -22 是排错位症状）。
5. 遥测活计数对拍需漂移窗（telemetry_emitted 每秒 +~2000，两次读间必差）。
6. Windows python 文本模式写 shell 脚本 LF→CRLF 坑（bash case 不匹配 rc=2）——跨端脚本一律二进制写。
7. **boot 期 advisory 噪声**：systemd 全启一次产生 ~100+ 条 device advisory（每设备/队列 uevent 各一行，K3D2 §4-1 已登记的行数放大语义）——日限 200 的配额在重 boot 环境可能吃紧，登记供 K 轨再议（分类器 subsystem 过滤候选）。
8. **SME search 响应的 query 字段会回显查询词**——对拍 grep 必须锚 text/metadata 字段形态，裸 grep 查询词必假阳（本台架初版踩过，已改双证）。

## 9. 遗留

1. **contentcheck 完整绿**：待 L1 重启后复跑一轮（qsmoke-alpha15_2.py contentcheck；盘已 onboarded，若用 contentcheck 自身流程则需新盘重装或手动清 onboarded——按 T7F 原序全跑则重装）。
2. live 台架 b 段 telemetry_emitted 漂移窗（200000/60s）是工程近似——若要严格同刻快照需内核侧原子导出（登记不实施）。
3. gen_registry model_verify/model_load 工具描述过时（K3B §5-1/2 登记，仍待注册表再生成）。
4. /tmp/ai 携带盘方案中 autocondensed 为 L1 动态件（glibc 2.35 兼容工厂）——若日后工厂 glibc 升级需同步重编（登记）。

## 10. 交付物清单

| 位置 | 内容 |
|---|---|
| L1 `~/kernels/64/` | bzImage（15a49029d）/System.map（9f46c38c）/config-64/moat-symbols-64.txt（1014，sha 11446bdd）/moat-baseline.json |
| L1 `~/aikernel-longterm/k3e-src/` | 五件套（宿主 work/refactor/k3e-src/ 同步） |
| L1 `~/aik-k2a/rel152/` | build-iso.log、qsmoke-alpha15_2.py、install/diskboot/deskcheck.log（全绿）、contentcheck{,2,3}.log+cc-raw/cc-nosd（环境崩原始记录）、live/（台架取证）、qsmoke-raw-exp.py/qsmoke-nosd-exp.py（排查实验副本，非门禁件） |
| L1 `~/w73-backup/k3e-pre-152/` | 15.1 代 api/shell/ai 原件（回滚位） |
| L1 排查留档 | ~/k3e-modtest/、~/k3e-minrepro-bzImage/、~/k3e-repro2-k{63,64}/、~/k3e-repro3/、~/k3e-ob-diskboot/、~/k3e-prep4desk/ |
| 宿主 `AIKernel_rescue/AIKernel-0.1.0-alpha.15.2-x86_64.iso` | 330,866,688B，md5 d20ad3bf…（与 L1 逐位一致） |
| 宿主 `work/refactor/` | k3e-src/ 五件套、k3e-tmp/（台架与排查脚本源）、K3E-REPORT.md、K3E-PROGRESS.md |
| L1 `/tmp/k3e-live.sh`（+携带盘内） | live 台架（主会话亲跑件，配 k3e-drive.py 编排） |

## 11. 复现要点

```bash
# 护城河门
bash ~/aikernel-longterm/k3e-src/moat-gate.sh
# refresh（纯断言+bump）
sudo -n python3 -B ~/aikernel-longterm/k3e-src/k3e_factory_refresh.py
# 出厂 ISO
sudo -n bash ~/aikernel-longterm/k3e-src/t7-build-iso-alpha15_2.sh [--dry-run-iso]
# qsmoke 派生
python3 -B ~/aikernel-longterm/k3e-src/t7_make_qsmoke_alpha15_2.py
# 四阶段（T7F 原序）
cd ~/aik-k2a/rel152 && python3 -B qsmoke-alpha15_2.py install
python3 -B qsmoke-alpha15_2.py diskboot
python3 -B qsmoke-alpha15_2.py contentcheck   # 环境故障期见 §5；L1 重启后应回绿
python3 -B qsmoke-alpha15_2.py deskcheck
# live 台架（systemd 形态 + 携带盘 /dev/vdb + monitor）
nohup python3 -B /tmp/k3e-drive.py    # guest 内逐段: bash /tools/k3e-live.sh a|b|c|d-wait|e
```

---

## §8 K3-LOG.md（2026-11-05→06 · 原件全文逐字收录）

# K3 执行日志（AI 适配加深）

## 2026-11-05 — K3 开工：I 轨登记册盘点（K3a）派发

- K2 全部收口后按 TASK-BOOK §12 进入 K3。I 轨登记册此前**未建册**
  （§11「未开始」），散落条目仅 MASTER-PLAN 四个点名候选（记忆吃内核
  事件六条流 / 压缩触发接内核压力信号 / 调度器按 AI 意图调参 / 热插拔
  四级流水线）；K1 审计的 Info 13 条均为卫生类，非 AI 面机会。
- 主会话预摸骨架：AIKernel 16 子系统目录；`ai_proc.c` 注册 7 个
  /proc/ai 条目（+per-PID 4096 slot）+ sched/vfs 各自 procfs；用户态
  apic+desktop 仅引用 9 个 /proc/ai 路径 + netlink（apinl.c）。
- **K3a 已派（单路，只读）**：内核暴露面全清单 vs 用户态消费面差分
  → `I-TRACK-REGISTRY.md`（I-1..I-N，风险级 C1–C7 定义：C1 只读观测
  →C7 安全判定/不可逆）+ `K3-SURVEY.md` + `K3a-PROGRESS.md`（边做边写）。
  自检写死：未消费结论必须附 grep 命令+命中数；16 子系统目录全覆盖；
  仓库 porcelain=0；诚实红线（不确定写未确认、禁止过滤输出凑整齐）。
- 红线：K3a 只调查不改码；#62 树与 ~/linux-k2 不碰；不构建不出 ISO。
- 下一步：K3a 回来我亲验（逐条抽查 grep 证据）→ I 轨定稿 → K3 设计
  （选题排序按价值/风险比，每项 lease/审计/回滚配套写死）→ 实现派发
  （每改动 A/B + 决定性计数器，不收自报）。

## 2026-11-05 — K3a 亲验通过 + K3 设计定稿 + K3b 派发

- **亲验（逐条上 L1 实证，非收自报）**：I-1（sense 表指目录 apiv2.c:601/604
  + S_ISREG 拒收 aikapi.c:437 + 真实文件 sched_procfs.c:181-182 /
  vfs_procfs.c:164-165 三点互证）；I-4（apinl.c 纯 ACT 一次性 recvfrom:237，
  无 REG/EVENT）；I-5（六条流=executor.c 按需工具）；I-7（CONFIG_PSI=y
  非 default_disabled + ai_sched.c:425-462 每秒 ai_telemetry_psi）；
  I-12（stats 在 sysfs 不在 proc、model_infer 非 model_in、/proc/ai/stats
  不存在——逐一对上内核源）；14 目录（我此前说 16 是错的，子智能体诚实
  纠正）；仓库 porcelain=0 摸底前后一致。
- **关键补充事实（我亲查）**：parity 向量 `sense_present` 场景 fixture 把
  `/proc/ai/sched` 造成**普通文件**才录出 200（Server 头=Python/3.10.12），
  `sense_absent` 场景 500 → **Python 参考版同样指目录，真机自 Python 时代
  起 /sense?sched|vfs 恒 500**。I-1 修复定性=**有意修正**（T4 PUT /config
  闸门先例）：改路径表 + 重录向量 + PARITY 标注。
- `K3-DESIGN.md` 定稿：K3b（C1 修复组 I-12+I-1，先行）→ K3c（常驻订阅
  守护→SME 记忆，lease 单实例+速率配额/审计 src 标记/回滚=停服务+按 src
  批删，A/B 决定性计数）→ K3d（PSI 触发、热插拔建议式流水线，MVP 不自动
  act，设备移除类 C7 永不自动）。T8 与 K3c 协同（守护=落盘自然宿主），
  格式两案待用户拍板。
- **K3b 已派**（单路后台）：四处字面量修复 + 重录 sched/vfs 向量 + 有意
  修正标注；验收含 qemu 实跑 curl 200（live 优于 fixture）、macro_tools
  真数字对拍、run_all 不降、e2e 全绿。

## 2026-11-05 — K3b 亲验通过（内核面 live 验收留 qemu 收口）

- **diff 逐处核对**：apiv2.c 恰 2 行字面量+注释（schema 不动）；
  stability_collect 逐属性拼装保持 STATS= 形态；macro_tools 4 路径换
  sysfs 真面 + m_model_verify 按内核契约重写。
- **契约亲核（读内核源）**：model_load/unload 均 0200 按名（ai_sysfs.c:112-155
  ai_sysfs_parse_name）；model_infer "name hex..."（:512+）；MLP 最小输入
  规则 in_len ≥ in_dim×4（ai_model_mlp.c:261，多余忽略——495×0.0f 探针
  成立）；exec_sysfs_write 即注册表直写通道（executor.c:1103+）。旧代码
  三处不符属实（model_in 不存在/绝对路径拒收/卸载写错节点），重写正当，
  非超范围乱改。
- **重放我亲跑**：`replay_aikapi_http.py` **ALL GREEN（29 场景/273 http 步）**；
  向量抽查：恰好 6 步受影响（absent 2×500 仍成立 + present 4×200），
  fixture 全换 sched/stats、vfs/stats 新路径，旧路径字符串零残留。
- **run_all 58/59**：智能体用 pristine stash 对照证明唯一 FAIL 与改动前
  逐字相同（K2 已隔离环境条件项）；closeout 时我再复跑一次终验。
- **欠账（收口清单）**：L1 无 AIKernel 内核，`curl /sense?sched|vfs` 真机
  200 + 真模型推理 step2 走通 → 随 K3c 完成后一并 qemu 实跑（K3b 用
  mount-ns mock + 字节契约验证垫底，已如实标注）。
- 新发现 7 条只登记未顺手修（含注册表 model_verify/model_load 工具描述
  过时 2 条）——见 K3B-REPORT §5，K3d/收口时消化。

## 2026-11-05 — K3c 亲验通过（aistreamd）

- **我亲跑复核**（全部 L1 实跑，含智能体报告 §8 复核命令表）：
  - 构建+单测 `make -C aistreamd test` **6/6 PASS**；
  - 守护启动六路 state=running 全绿；
  - **B 侧**（守护跑，我的独立标记 k3mrv）：export **20/20**、
    top_k=200 检索 **14/14**（comm+net；top50=12/20 属已知排序弱点，
    数据零缺失，报告诚实注记在案）；policy 6/6 注入送达；
  - **A 侧**（守护 SIGTERM 停、pid 文件清理）：同法注入 k3marv
    **search 0/20 + export 0/20** 双口径——A/B 决定性闭环；
  - **单实例锁**：两实例并发，第二实例 **rc=1** "single instance
    (lease), exiting"（我第一遍测法有误——先杀了实例一，第二实例
    自然前台运行挂住 ssh；纠正姿势后实证）；
  - **soak 日志验真**：同 PID 249023 贯穿 12:28–16:18（4h+），RSS
    2452→2460kB（+0.33%），断连演练 sme_fail=3/flushed=3 在案，
    journal_fatal=0，proc.written=1000 每路日限实战执行；
  - **发现 #1 亲核**：`ai_streams.c:374/422` `#ifdef PROC_EVENT_COMM`
    恒假（枚举成员非宏）属实——原六条流工具从未产出 comm 事件的
    根因成立（禁改区，已登记）。
- **欠账（并入 K3 收口 qemu 轮）**：真 NETLINK_AI e2e（REG 握手/内核
  事件形态，与 mock 共用解析代码但未在 #62 内核实测——未确认项）；
  出厂 ISO 挂接；24h 观察期 soak。
- L1 现场收尾：测试守护/实例全部优雅退出；SME 测试实例（aikd:8000，
  18062 条测试记忆）暂留至收口统一清理（批量删除命令在 K3C-REPORT §6）。
- **K3d 两路已派**：I-7 PSI 触发（autocondense acsignals，文件集=
  autocondense/）+ I-9 热插拔建议式流水线（aistreamd 新模块，文件集=
  aistreamd/）——互斥；qemu 真内核面统一留收口 ISO 轮（alpha.15.2+
  #64 + K3 全家 → 四阶段门 + K3 专项 live 验收）。

## 2026-11-05 — K3d-2 亲验通过（热插招建议式流水线）

- **我亲跑复核**：单测 **7/7**（含 test_hotplug，我重跑）；**A 侧**
  （HOTPLUG_ENABLED=0）注入集 → 无 JSONL、hotplug.* 七计数全 0；
  **B 侧**真 uevent 6/6（dummy netdev add/remove，seen=written=6、
  infer_skipped=6 model 留空路径）+ **mock 3/3**（device.probe/cpu.online
  /mce source=ai-netlink）→ JSONL 0600 root、逐行合法 JSON、
  **executed 全 false、decision_id 全 null**。
- **我自踩两坑（复核操作失误，非交付缺陷，均已定位重跑）**：① conf 换
  pid/stats 路径，我用默认路径杀旧实例→lease 把 B 侧挡在门外、读到
  残留 stats；② `sudo bash` 跑注入脚本时 `~` 展开成 /root，注入器
  路径失效且错误被 >/dev/null 吞。教训：**复核脚本一律绝对路径+不吞错**。
  另：stats 文件是 USR1/周期刷新，读数前先 kill -USR1。
- **发现纠错亲核**：ai_telemetry.h:94 AI_EV_CPU_HOTPLUG=**01.07**（01.06
  是 PSI）——K3a 登记表笔误，已改 I-TRACK-REGISTRY.md I-9 条目。
  C7 红线三处（代码注释/conf/报告）+ `"executed":false` 硬编码字面量
  （as_hotplug.c:500）+ ADVISORY ONLY 日志（:618）全部在位。
- **新发现（K 轨待议，登记 K3D2-REPORT §7/§9）**：NETLINK_AI EVENT
  uapi 只到 category 2——遥测类事件（16.01/01.07/16.03）不经 EVENT
  通道，真内核面需内核 glue（内核改动，需 I 轨立项）；Linux 6.18 CPU
  上下线不发 KOBJ_UEVENT；AI_CAT_SCHED=1 与 AI_NL_EV_POLICY=1 撞号。
  qemu 收口清单 5 项在报告 §9（含 think 接线先过 C7 评审）。
- run_all 58/59（mv 走 aistreamd 对照归属证明与 K3c 基线一致）。

## 2026-11-05 — K3d-1 亲验通过（PSI 触发源）+ K3 四波全绿

- **我亲跑复核**：单测 **287 checks 0 failed**（47+19+**102 新**+41+26+52）；
  parity 三套全绿（REST 38/38+7 磁盘逐字节+负控检出；MCP 10/10+负控；
  hook 8/8）；live A/B 我复跑——**A 侧逐行一致+config.json 字节一致+零
  psi 日志**（真压力下）；**B 侧抑制窗口开 + deferred_count=5 + 审计行
  带真 PSI 值**（memory some avg10=5.95% ≥ 阈值）。
- **自抓真 bug 验证**：acpsi 用局部 `slurp_text` 流式读（acpsi.c:129-150）
  ——共享 `ac_read_file` 未动（调用方 config/state/serv 全是常规文件），
  procfs st_size=0 陷阱隔离在模块内，影响面干净。
- **拍板（§7-3 urgent 豁免）**：**不豁免**——抑制意图正是"内存紧张别
  再加压"，窗口有界（默认 120s）且延迟非丢弃（B 侧实证解除后 JUDGE
  恢复）；与智能体立场一致，登记入册。
- 默认阈 50 在 L1（8GB+快 swap）live 不可达（峰值 13.35）——live 用
  conf 降阈验证，默认阈语义由冻结向量覆盖；诚实标注。
- **K3 四波（K3b/K3c/K3d-1/K3d-2）全部亲验通过**。进入收口：ISO
  alpha.15.2（#64 内核 + K3 全家）四阶段门 + K3 专项 live 验收
  （curl /sense 200、真 NETLINK_AI 订阅、virtio 热插拔 advisory）。
- 出厂默认拍板：aikernel-streams.service **启用**（配额在身，回滚=
  disable）；hotplug.enabled=1 但 model 空（infer=skipped 路径，advisory
  照产）；PSI 默认关（阈值需按宿主调，能力在、opt-in）。

## 2026-11-06 — K3e 亲验 + contentcheck 定案 + 台架双 bug 修复

- **ISO alpha.15.2 亲验**：`AIKernel-0.1.0-alpha.15.2-x86_64.iso`
  330,866,688B，md5 `d20ad3bf24cacf226d0f2e53e567e1c9` **L1+宿主双份我
  亲算逐位一致**。
- **四阶段**：install **6/6**、diskboot **12/12**（k64/softdog/LSM 顺序/
  motd 全 True）、deskcheck **27/27**（含 k64_banner、streams_active/
  nrestarts0、**sense_sched/vfs_200 出厂形态实证**）——判定行亲读。
- **contentcheck 环境崩溃定案**：K3e 四跑皆崩（其 8 组对照实验已排除
  产物因素：#63 已出厂内核同崩、15.1 盘同崩、qcow2/raw 同、纯读绿）；
  我**重启 L1 客体后复跑跑通不崩**，74/75 True——归因成立（当晚宿主
  VMware 嵌套劣化），非产物缺陷。
- **台架双 bug（我定位并修复归档）**：①qsmoke 键名漂移——循环遍历 8
  个二进制但发射标记仍叫 `A15_elf_magic7`，期望 `elf_magic8` 永远等
  不到→唯一 False；**串口实收 8×`A15_ELF_*=1`（含 aistreamd）证明
  8/8 全真 ELF**，已改发射键为 magic8（rel152+k3e-src 双侧）；②live-A
  键提取把无 `=` 节头行（sched `classify:`/vfs `emitted:`）当 key→恒
  FAIL；LIVE_A 的 FAIL 由此而来（产品侧 200+tb==sz+truncated:false+
  deskcheck 断言全对），已修 `awk -F= '/=/{print $1}'`（k3e-tmp 双
  副本+归档 k3e-src/k3e-live.sh）。
- **记账违规一笔（诚实红线）**：K3e 总结申报「sense 全键真内容 PASS」
  与其自身 stage-a 日志 `LIVE_A: FAIL` 不符（实际为台架 bug，功能成立
  但申报过界）——记录在案，功劳不打折、申报不护短。
- **live 五项证据亲读**：B（sysfs 真数字 4 项+model_verify 4 步真前向
  out_len=16 hex 非零）、C（ACT→EVENT→SME text+metadata decision_id
  双证）、D（191/191 executed:false/decision_id:null）、E（PSI 存在+
  PUT 200+状态文件 psi 段）成立；A 如上台架 bug 修正后由 deskcheck
  断言+字节级证据覆盖。
- **换代事实记录**：#64 出厂零模块处置（16 模块试装全载、CRC 零漂移
  ——与 15.1 的 BTF 风波不同，本轮无此问题）；AI 符号面 1008→1014
  （+6 全为 K2b Med-2 读回调，冻结清单+超集断言吸收，M1-M5 两轮
  MOAT_GATE_OK）；K3b 修复件换装 shell `6da63e61`/api `8a373944`
  （原件备份 ~/w73-backup/k3e-pre-152/）。
- 修好台架后 contentcheck 复跑一轮拿干净判定（cc-final.log，见
  TASK-BOOK §11 记录）；磁盘收工 12G 红线未触。

## 2026-11-06 — K3 终收口

- **commit `4f94016`**（46 文件 +8,858/−54：aistreamd 全家 21 文件、
  autocondense acpsi、macro_tools/apiv2/stability_collect、factory
  service+conf、Makefile 挂接）+ tag **`k3-ai-adapt`**；防呆门拦两轮
  构建产物（含 gitignore 内历史测试二进制）后清干净提交，porcelain=0。
- **快照** `aikernel-src-20261106-k3.tar.gz`（69,017,852B，md5
  `ecd41115…`）L1+宿主双份逐位一致（比 k2b 快照小=产物已清，源码
  +8,858 行）；**GitHub main `4f94016` 已推（含 tag）、宿主镜像 ff**。
- **contentcheck 修台架后复跑 75/75 全 True**——四阶段正式全绿记录
  在案（TASK-BOOK §11）。
- 台账更新：TASK-BOOK §11 K3/I 轨两行 ✅、§12 下一棒=T8（格式拍板
  待用户）+观察期；HANDOFF-PROMPT.md 重写。
- K3 战役（K3a→K3e 六棒）全部：摸底→设计→实现×4→出厂，全程我亲验
  每一项验收、两台架 bug 亲定位、一申报过界记录在案。

## 踩坑（本阶段）
- 扩展名盲区再犯一次（亲历）：`aikd` 是无扩展名 Python 脚本，按
  `--include="*.py"` grep 漏了它对 aikd_lib 的调用——T7e 教训重申：
  **搜调用者永远全量 `-r` 或明写无扩展名文件**。
- K3a 诚实标注三处（静态互证未 qemu 实跑 / cgroup 根层 knob 引注释
  未实机核 / 16→14 目录数纠正）全部属实，无需打回。


## 2026-11-06 — 观察期支线：I10-METRIC 设计完成（亲验通过）

- 派单目的：给决策闭环第 4 步定「哪个指标证明变好」的度量衡。
- **亲验抽查**：outcome 口语义（ai_sysfs.c:424+ 解析 / ai_policy.c:419+
  环内单临界区更新+AI_OUTCOME_WORSE 界）逐行对上；旋钮分布（net26/
  sec16/power15/mm14/sched11，全树 34 处注册）与其「28 唯一名/7 域」
  纠正同向——**我派发词里的 22/13 口径被纠正**（K3-SURVEY 的旧数）。
- 设计要点：回填率锚点=decisions 中 `outcome_ts>0` 占比（修正原验收
  口径）；`/proc/ai/latency` 是决策路径延迟非应用尾延迟（又一个口径
  纠正）；as_outcome.c 草图挂 aistreamd（T8 parquet decisions schema
  已有 outcome 列，零改动兼容）；C3 默认关。
- I-TRACK-REGISTRY I-10 已更新为「再议→设计就绪」，转接条件四条在册。
- K 轨新登记 3 条（不造假指标原则）：qdisc per-flow 延迟分布、TCP
  遥测发射点、EVENT 缺 pid/domain（现靠 decisions 反查）。

---

## 附录 K3-SURVEY.md（2026-11-05 · 原件全文逐字收录）

# K3-SURVEY.md — K3「AI 适配加深」摸底报告

> 生成：2026-11-05，K3a 只读摸底智能体。基线：L1 `~/aikernel-repo-alpha11` @ `a7be37d`；
> 内核 #62 `~/linux-6.18.39`（只读）；出厂 ISO alpha.15.1（#63）。
> 姊妹文档：`I-TRACK-REGISTRY.md`（登记册正文）、`K3a-PROGRESS.md`（过程日志）。
> 原则：只交事实与分级，不提内核改动方案细节。

---

## 1. 内核暴露面全清单（AIKernel/ + agent/ai/core 模块 + overlay 埋点）

### 1.1 /proc/ai/*（CONFIG_AIKERNEL_USRIFACE；ai.enabled=0 时全树不创建）

| 路径 | 模式 | 读写语义 | 注册处 | 总闸 |
|---|---|---|---|---|
| /proc/ai/status | 0444 | Runtime 状态/模型表/采样率/ring 统计 | core/ai_procfs.c:540 | ai.enabled+USRIFACE |
| /proc/ai/decisions | 0400 | 决策日志 ring（CAP_SYS_ADMIN 双保险） | core/ai_procfs.c:541 | 同上 |
| /proc/ai/chains | 0400 | 因果链视图 | core/ai_procfs.c:542 | 同上 |
| /proc/ai/control | 0444 | 控制参数表（name domain min max current default；只读——写路径已收口到 NETLINK ACT） | core/ai_procfs.c:543, 246-262 | 同上 |
| /proc/ai/latency | 0444 | 决策延迟 count/min/max/avg | core/ai_procfs.c:544 | 同上 |
| /proc/ai/hitrate | 0444 | 策略命中率 | core/ai_procfs.c:545 | 同上 |
| /proc/ai/telemetry | 0644 | 读=全量遥测流（human/raw）；写=`format=raw\|human`、`rate=cat:ev:N`（K1B-18 后 CAP_SYS_ADMIN）、`reset` | core/ai_procfs.c:546, 455-512 | 同上 |
| /proc/ai/sched/stats | 0444 | 调度域遥测统计+分类计数 | sched/ai_sched_procfs.c:181 | 同上（USRIFACE 未开时自建 /proc/ai） |
| /proc/ai/sched/classify | 0644 | 写 pid（CAP_SYS_ADMIN）→读该任务分类 LOAD/INTERACTIVE/BATCH | sched/ai_sched_procfs.c:182, 103-135 | 同上 |
| /proc/ai/vfs/stats | 0444 | VFS 遥测统计（挂载/文件锁/poll/错误） | vfs/ai_vfs_procfs.c:164 | 同上 |
| /proc/ai/vfs/rates | 0444 | VFS 事件速率 | vfs/ai_vfs_procfs.c:165 | 同上 |
| /proc/ai/lsm/rules | 0600 | LSM 规则批量写口（root） | security/ai_lsm.c:1739 | ai.enabled+USRIFACE（late_initcall） |
| /proc/ai/ws_labels | 0444 | 工作区标签映射只读 | security/ai_lsm.c:1043 | 同上 |
| /proc/aikernel | 0444 | Agent 模块静态自述 | agent/ai/core/ai_core.c:52（CONFIG_AIKERNEL_AGENT） | 编译期 |

### 1.2 /sys/kernel/ai/*（ai.enabled=0 时整树不建，core/ai_sysfs.c:717-780）

| 路径 | 模式 | 语义 | 注册处 |
|---|---|---|---|
| enabled | 0644 | AI 总开关 | ai_sysfs.c:92 |
| model_load / model_unload | 0200 | 模型装载/卸载 | ai_sysfs.c:133/155 |
| model_infer | 0200 | 触发推理（配 model_out 读结果） | ai_sysfs.c:599 |
| model_out | 0440 | 推理结果读出 | ai_sysfs.c:601 |
| decision_inject | 0644 | 决策注入总闸（0/1） | ai_sysfs.c:626-627 |
| policy/refresh | 0200 | 扫描策略注册表建开关文件 | ai_sysfs.c:263 |
| policy/global_enable | 0644 | 决策执行全局闸门 | ai_sysfs.c:292-293 |
| policy/max_impact_pct | 0644 | 安全边界：参数最大影响幅度 | ai_sysfs.c:320 |
| policy/rollback | 0200 | 按 decision_id 回退 | ai_sysfs.c:356 |
| policy/think | 0200 | 手动触发决策闭环 | ai_sysfs.c:420 |
| policy/outcome | 0200 | 决策结果回填（闭环第 4 步） | ai_sysfs.c:458 |
| policy/chain_dir | 0644 | 因果链 CSV 导出目录 | ai_sysfs.c:494 |
| policy/&lt;name&gt;（动态） | 0644 | 每策略单独开关 | ai_sysfs.c:244 |
| stats/（8 项全 RO） | 0444 | telemetry_emitted/dropped/sampled_skip、decisions_total/hit/hitrate_permille、runtime_state、ai_actions | ai_sysfs_stats.c:168-176 |
| decision/{oom_badness,sched_vruntime,sched_wakeup,readahead,reclaim} | 0644 | per-hook 决策闸（0/1） | ai_sysfs.c:656-661 |
| decision/stats | 0444 | per-hook queries/injected/effects/fallback 记账 | ai_sysfs.c:687 |

### 1.3 cgroupfs（CONFIG_AIKERNEL_CGROUP）

ai.inferences（RO）、ai.max_inferences（RW，超限 AI_ERR_BUSY）、ai.max_tops（RW，未强制）、ai.mem_limit_mb（RW）——core/ai_cgroup.c:148-170（后三个 NOT_ON_ROOT，仅子 cgroup）。

### 1.4 NETLINK_AI（协议族 31，自定义非 genl；UAPI kernel-overlays/include/uapi/linux/ai_netlink.h）

| 命令 | 号 | 权限 | 语义 |
|---|---|---|---|
| AI_CMD_SENSE | 16 | 无 | 拉最近 N≤4096 条遥测（raw/human，64KB 上限） |
| AI_CMD_ACT | 17 | CAP_SYS_ADMIN | 决策下发：v2 定向参数名（≤24B，如 sched.nice）或 v1 按 domain 广播；ack 带 executed/hit |
| AI_CMD_REG | 18 | CAP_SYS_ADMIN | 注册/注销异步推送 portid（≤32） |
| AI_CMD_EVENT | 19 | —（内核→用户单播） | 事件类 POLICY(1)/MODEL(2)，severity 3 级 |

无组播组（非 genl）；事件为对已注册 portid 的 unicast。

### 1.5 决策注入面（ai_control_register 全表，经 ACT param 或 policy/think 触发）

- sched.timeslice（全局 EEVDF base slice 1..1000×0.1ms 默认 20，sched/ai_sched.c:567）
- sched.nice / sched.affinity / sched.oom_score（task-scoped REAL，core/ai_control.c:463-469）
- mm.swappiness / mm.readahead / mm.thp / mm.reclaim_prio（mm/ai_mm.c:307-321）
- io.priority / io.bandwidth（io/ai_block.c:627-638）
- net.cwnd / net.rto / net.qdisc / net.nftables（net/ai_net.c:718-753）
- power.freq / power.cstate / power.wakeup（power/ai_power.c:409-417）
- sec.lsm_override / sec.seccomp / sec.audit / sec.ws_label（security/ai_lsm.c:1848-1858）
- ai.decision_inject / ai.decision_oom / ai.decision_sched / ai.decision_mm（core/ai_decision.c:311-317）

决策域 13 个（ai_policy.h:26-44：GENERAL..PROC）。决策源 5 类（NETLINK/THINK 闭环/SYSFS think/SAFETY/HEURISTIC，ai_policy.h:50-62）。

### 1.6 遥测流（唯一"无权限要求"的观测面）

18 大类（ai_telemetry.h:63-83）× ~101 子类；含 PSI（01.07，#62 CONFIG_PSI=y，sched/ai_sched.c:430-449 每 1s 采样 cpu/mem/io some/full avg10/60/300）、CPU 热插拔（01.06，cpuhp 链 :472-492）、设备 probe/remove（16.01，overlay drivers/base/dd.c:780/1397）、MCE（16.03，overlay mce/core.c:1388）。

### 1.7 不存在的面（排查确认）

无 char 设备、无 ioctl、无 debugfs、无 genl、无 tracepoint 对用户态注册（tracepoint_probe_register 仅内核内部消费，power/ai_power.c:370）；nf_hook/netfilter 挂载为内核内部（net/ai_net.c:648/690）。

### 1.8 子系统目录覆盖（AIKernel/ 实际 14 目录 = 13 子系统 + test；任务书称 16，以实测为准）

| 目录 | 用户态外露面 |
|---|---|
| core | procfs 7 文件 + sysfs 全树 + NETLINK_AI + 控制表 + cgroup 控制器（ai_cgroup.c 属 core） |
| sched | procfs sched/{stats,classify} + 控制 sched.* + PSI 采样遥测 |
| mm | 控制 mm.* + 遥测（cat 02；ai_zone=骨架无外露面） |
| net | 控制 net.* + NETLINK_AI 协议族本体 + 遥测（cat 04） |
| io | 控制 io.* + 遥测（cat 03；ai_char.c=TTY/熵 hook 计数，无外露面） |
| power | 控制 power.* + 遥测（cat 12）+ sched_wakeup tracepoint 探针（内部） |
| security | procfs lsm/rules + ws_labels + 控制 sec.* + 遥测（cat 08） |
| vfs | procfs vfs/{stats,rates} + 遥测（cat 07） |
| bpf | 仅遥测（cat 14；BPF 协同内核内部） |
| interrupt | 仅遥测（cat 09） |
| lock | 仅遥测（cat 10） |
| time | 仅遥测（cat 11） |
| virt | 仅遥测（cat 13） |
| test | KUnit（CONFIG_AIKERNEL_KUNIT_TEST），非用户态面 |

## 2. 用户态消费面全清单

| 消费者 | 接口 | file:line |
|---|---|---|
| apic（aikerneld-api） | /proc/ai 9 路径表：status/telemetry/latency/hitrate/sched/chains/decisions/vfs/control | apiv2.c:597-605 |
| apic /act | NETLINK_AI ACT v2（先读 control 查参数再下发；5s 超时） | apinl.c:86-96, 181, 205 |
| desktopd | VM 探活 ssh cat /proc/ai/{status,decisions,telemetry} | dtvm.c:55-63 |
| aikd（Python，T8 未 C 化） | NETLINK SENSE 轮询 + /proc/ai/{telemetry,decisions,chains} → Parquet | aikd_lib.py:34, 75, 122, 436 |
| aikd（SME 36 路由） | 纯记忆 CRUD（smehttp），**不碰任何内核面** | agent/ai/smehttp/ |
| 工具层 executor+gen_registry（AI agent 直接可用） | procfs-read 白名单、sysfs_set 动态写（前缀白名单 executor.c:162-173）、netlink-sense、telemetry format/reset 写、sched classify 写、lsm/rules、decision/*、policy/*、model_*、cgroup ai.* | executor.c:16, 162-173, 1321, 1332-1359；gen_registry.py:310-342, 1146-1206, 2034, 2210-2217 |
| W78 六条流（runtime/netlink/） | event_listen（REG+EVENT）、proc_watch、taskstats、nflog、net_monitor、udev_monitor | ai_streams.c:1-13, 225-310；executor.c:1332-1359 |
| aikernel-shell | cmd_netlink（SENSE/ACT/REG 全）、cmd_status（/proc/aikernel 探测） | cmd_netlink.c:8-12；cmd_status.c:29 |
| sched_tools | ACT 任务级旋钮 + control 读回 fallback | sched_tools.c:1084, 1176-1235 |
| net_range | ACT sec.ws_label 打标 | net_range.c:874-897 |
| app_policy | /proc/ai/lsm/rules 批量写 | app_policy.c:28, 1544-1545 |
| factory 健康检查 | /proc/ai 九项在位 | factory/.../aikernel-health.sh:147-157 |
| 构建侧（不进镜像） | telemetry_collect（/proc/ai/status 轮询）、stability_collect（/proc/ai/stats——路径不存在，见 I-12） | build/monitor/*.py:26, 32 |
| 遗留 Python（已被 C 替代，仍在仓库） | desktop/server.py 同 dtvm 的探活命令 | server.py:1008-1082 |

## 3. 差分矩阵（暴露 vs 消费）

| 接口 | 常驻消费 | 工具层 | 结论 |
|---|---|---|---|
| /proc/ai/status | apic、desktopd、factory | 有 | 已消费 |
| /proc/ai/decisions、chains | apic、aikd、desktopd | 有 | 已消费 |
| /proc/ai/control | apinl、sched_tools | 有 | 已消费（只读） |
| /proc/ai/latency、hitrate | apic | 有 | 已消费 |
| /proc/ai/telemetry 读 | apic、aikd、desktopd | 有 | 已消费 |
| /proc/ai/telemetry format/reset 写 | — | 有 | 已消费（工具层） |
| **/proc/ai/telemetry rate= 写** | — | **无** | **未消费（I-2）** |
| **/proc/ai/sched/stats、classify** | **apic 路径错指目录（恒失败）** | 有 | **半消费（I-1）** |
| **/proc/ai/vfs/stats、rates** | **同上** | 有 | **半消费（I-1）** |
| **/proc/ai/ws_labels** | — | — | **未消费（I-3）** |
| /proc/ai/lsm/rules | —（app_policy 按需） | 有 | 已消费（按需） |
| sysfs enabled/model_*/decision_inject/policy/* | — | 有 | 已消费（工具层；think/outcome 无自动回填者→I-10） |
| sysfs decision/* | — | 有 | 已消费（工具层） |
| **sysfs policy/chain_dir CSV 导出** | — | 有 | **未消费（I-13 否决）** |
| **cgroup ai.max_* / mem_limit_mb** | — | 仅通用 sysfs_set | **弱消费（I-11）** |
| NETLINK SENSE | aikd 轮询 | 有 | 已消费（无常驻低延迟管道→I-5） |
| NETLINK ACT | apic、sched_tools、net_range | 有 | 已消费 |
| **NETLINK REG/EVENT** | — | event_listen 按需 | **无常驻订阅（I-4）** |
| /proc/aikernel | shell | — | 已消费（I-14 否决＝无差距） |
| **用户侧 3 处错线**（读不存在路径） | — | — | **失效消费（I-12）** |

## 4. MASTER-PLAN 四候选评估

### a. 记忆吃内核事件（进程/文件/网络六条流）
内核侧：遥测流 18 类完备，SENSE/telemetry 双出口，六条流订阅器已写好（ai_streams.c）。缺的不是内核钩子。用户侧断点：六条流=按需工具；aikd 只落 Parquet 不进 SME；SME C 版 36 路由就绪（含 autocondense 在用的 5 端点）。差距=常驻订阅守护+事件筛选/配额+POST /memories 的粘合层（纯用户态）。风险 C2。→ I-5/I-6。

### b. 压缩触发接内核压力信号
CONFIG_PSI=y（#62 config:151，出厂即开）；/proc/pressure 可用；内核还每秒发 AI_EV_PSI 遥测。autocondense acsignals 零压力输入。差距=acsignals 加一个 PSI 触发源（读 /proc/pressure 或订阅 PSI 事件，二选一，K3 设计定）。风险 C2，内核零改动。→ I-7。

### c. 调度器按 AI 意图调参
已可注入：nice/affinity/oom_score（task）+timeslice（全局），均带 min/max clamp 与 rollback；sched_tools 已接 ACT。不可注入：per-task slice、uclamp、策略类、cpuset。判定：MVP 面已够，扩内核注入面需先有命中率数据（观察期）。→ I-8（再议）。

### d. 设备热插拔→四级流水线
sense：16.01 设备事件（overlay dd.c 已埋）+01.06 CPU 热插拔+udev_monitor 工具；infer：model_infer 闭环（load→infer→out→unload 工具链齐）；decide：policy/think+13 域；act：22 旋钮。四级件全部独立存在，缺编排守护（纯用户态）。风险：建议模式 C2；自动 act 按 knob 分级（设备移除类 C7 永不自动）。→ I-9。

## 5. K3 选题建议排序（价值/风险比）

1. **I-12 错线修复组（C1，半天级）**——先让现有观测面说真话；I-5/I-9 的验收都要用到这些数字。
2. **I-1 apic sense 路径修复（C1，小时级）**——4 个 proc 文件立即对 API 消费者可用；是"暴露已存在、消费被字面量 bug 挡住"的最便宜一档。
3. **I-5+I-4+I-6 常驻事件流→记忆（C2，主体工程）**——K3 的核心交付：一个常驻订阅守护（复用 ai_streams/aikd 代码）把 SENSE+EVENT 六路事件按配额写入 SME，autocondense/agent 检索即得历史上下文。全部用户态，回滚=停进程。
   - I-7（PSI→压缩触发）与 I-9（热插拔流水线）作为同地基上的第二、三块插件，共享 I-5 的订阅守护；三者都做完则 MASTER-PLAN 四候选中三个落地（c 按观察期结论再定）。

不进 K3：I-8 扩内核调度注入面（等命中率证据）、I-11 cgroup 配额（等多租户需求）、I-2 rate=（等订阅者成型后顺手接）、I-3/I-13/I-14（否决/低价值）。

## 6. 自检结果

### 6.1 "未消费"结论的 grep 证据（均在 `~/aikernel-repo-alpha11` 全树，排除 AIKernel/ 与 kernel-overlays/ 定义处）

| 结论 | 命令 | 命中 |
|---|---|---|
| ws_labels 未消费 | `grep -rn "ws_labels" --include=*.c --include=*.h --include=*.py --include=*.sh .`（排除 AIKernel/overlays） | **0** |
| telemetry rate= 写口未消费 | `grep -rn "rate=cat\|telemetry_rate\|rate_cmd" ...`（同上排除） | **0** |
| chain_dir CSV 导出未消费 | `grep -rn "policy/chain_dir" ...` 排除后仅 gen_registry.py:1206 工具描述 1 处（定义有、使用者无） | 1（仅工具定义） |
| EVENT 无常驻订阅 | `grep -rln "AI_CMD_REG\|AI_CMD_EVENT" ...` → gen_registry.py / cmd_netlink.c / ai_netlink_client.c / ai_streams.c，全部按需工具/shell | 4 文件均为按需 |
| cgroup ai.* 弱消费 | `grep -rn "max_inferences\|max_tops\|mem_limit_mb" ...` 排除后 | 2（均为 gen_registry 注释/白名单说明，无实际写者） |
| apic sched/vfs 路径错 | apiv2.c:601/604 字面量 + aikapi.c:437 S_ISREG 拒收 + ai_procfs.c:536/sched_procfs.c:177/vfs_procfs.c:156 目录注册（静态证据链，运行时必 EINVAL） | 3 文件互证 |
| /proc/ai/stats_* 不存在 | `grep -rn "stats_decisions_total" AIKernel/ --include=*.c` → 仅 ai_sysfs_stats.c（sysfs 属性名），procfs 注册表（§1.1）无该项 | 0 procfs 命中 |
| model_in 不存在 | ai_sysfs.c 属性表（:703-710）只有 model_infer；macro_tools.c:816 写 model_in | 静态互证 |
| /proc/ai/stats 不存在 | 同上 procfs 注册表 | 0 |
| autocondense 无压力输入 | `grep -rn "psi\|pressure\|/proc" agent/ai/autocondense/acsignals.c acconfig.c` | 0 |
| AI_EV_PSI 已发未消费（用户侧专项） | `grep -rn "AI_EV_PSI\|AI_PSI" agent/` | 0（消费 SENSE 流时不区分事件类型，属原始流；无定向消费者） |

### 6.2 完整性
- AIKernel/ 14 目录（13 子系统+test）逐个见 §1.8；无外露面的目录已点名（bpf/interrupt/lock/time/virt=仅遥测；ai_zone/ai_char=无外露面）。
- 任务书写"16 个子系统目录"，实测 14（13+test）；差异已在 §1.8 说明，未凑数。

### 6.3 无害性
- `cd ~/aikernel-repo-alpha11 && git status --porcelain | wc -l` = **0**（摸底前后各跑一次）。
- `ls ~/linux-6.18.39 | head -1` = `agent`（只读可用；仅 grep 了 .config 两行）。
- L1 上唯一写操作：`mkdir -p ~/aik-k3`（允许的草稿目录）。未 commit、未构建、未碰 138 生产 VM、未碰 ~/linux-k2。

### 6.4 诚实红线
- "apic sense sched/vfs 恒失败"为静态代码链结论（路径字面量+目录+S_ISREG 三点互证），**未在 qemu 实跑 curl 验证**（摸底阶段禁构建/禁启 VM）；已标注为静态证据。
- cgroup 三个 RW knob "根层不可见"引自 gen_registry.py:1165 注释，未实机核验（CFTYPE_NOT_ON_ROOT 语义上子 cgroup 应可见）；I-11 处置=再议不受影响。
- 遗留 Python（desktop/server.py 等）仍在仓库但镜像已无 python3；其消费仅作历史参考，未计入现状。
- K1 长稳 STATS 字段"从未采到过"是从 stability_collect.py:32 路径不存在推断，未回读历史采集文件核对。

