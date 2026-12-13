# K1-FULL — K1 轨（内核审计）编年史·逐字合并本

> 生成：2026-11-09 · DOCMERGE 域 3（K1–K3 内核适配轨）纯宿主文档合并。
> 本文件由 7 份原件逐字合并而成：除本头部、目录与节间分隔行外，正文一字未改。
> 原件已归档：work/refactor/archive/docs-merged-20261109/K/（文件名不变）。
> 验证记录（节数=原件数、逐字抽查、字节数）见 DOCMERGE-K-REPORT.md / DOCMERGE-K-PROGRESS.md。

## 执行摘要（数字抄自原文；勘误以轨内最新记载为准）

- K1（2026-11-04，只审计不改内核）：审计对象=内核 #62（6.18.39，bzImage md5 a667e9160b23036a859ebc8a70aae62b）+ kernel-overlays 正典 + AIKernel/（91 文件 32,474 行）；四件套=产物级位比对（K1a）/静态精读（K1b）/动态压测（K1c）/长稳（K1d），成册 KERNEL-AUDIT-REPORT（K1e）。
- 护城河判定：严格位级=第 3 档「违规」——关闸镜像含 ~46B 确定性 AI 字节（UAPI 头无 CONFIG 闸且结构上不可闸）；但零 AI 机器码/符号（System.map 210206=210206 零漂移）；元发现：本工具链连上游纯源自重建都不逐位（BTF 5.4MB 抖动）。
- K1b 静态精读：30 条发现（High 1 / Med 5 / Low 11 / Info 13，无 Crit；唯一 High=K1B-23 回滚临界区），~13,000 行精读。
- K1c 动态压测：新增 2 条 High——F1 sched UAF（kernel/sched/core.c:7037，14 引导 12 中，勘误后计数）与 F2 seccomp GFP_KERNEL 原子上下文（3 引导 27 发）；干净面：netlink 22,000 畸形帧零错、slub 6,600 帧零独立发现、KUnit 7 套件 57/57×2 引导。
- K1d 长稳：qemu soak 两段拼接 6.14h（294/294 tick）零重启零崩溃；历史 stability.jsonl 2,417 好样本/8.08 天零崩溃。
- K1e 成册：High 3（F1/F2/K1B-23）+ Med 5 + Low 11 + Info 13；K2 处置清单 8 项（P0=F1/F2 修复）。
- 正典缺口与事故：3 处树内编辑不在 overlays 清单（cgroup_subsys.h:72-74、samples/Kconfig:327、samples/Makefile:48-50）；K1a objtool 批检写入 177 个 .o 标注节（零源文件、#62 bzImage md5 复核一致）；宿主重启致 L1 托管真相查明（VMware 挂起/恢复链）。

## 目录（时间序；各节为原件全文逐字收录）

- §1 K1-DESIGN.md（2026-11-04）— K1 设计：D1-D5 拍板与分批（只审计不改）
- §2 K1A-REPORT.md（2026-11-04）— K1a 基线工程：护城河产物级实证（双构建位比对）
- §3 K1B-REPORT.md（2026-11-04）— K1b 静态精读：30 条发现清单
- §4 K1CD-REPORT.md（2026-11-04）— K1c+K1d 动态压测（KASAN/qemu/fuzz/KUnit）+ 长稳 soak
- §5 KERNEL-AUDIT-REPORT.md（2026-11-04）— K1e 成册（K1 最终报告）
- §6 K1-LOG.md（2026-11-04）— K1 执行日志（含宿主重启事故、收口）
- 附录 K1-SURVEY.md（2026-11-04）— K1 摸底报告：内核审计输入清单

---

## §1 K1-DESIGN.md（2026-11-04 · 原件全文逐字收录）

# K1 设计：内核审计（只审计不改）

> 2026-11-04 · 基线 T7 `2a3fd9d` · 摸底 = `K1-SURVEY.md`（已亲验：config/原包/磁盘/32,474 行/objtool）
> 交付 = `KERNEL-AUDIT-REPORT.md`（每条：严重度/证据/建议）· 红线：不动 #62 树
> （bzImage md5 `a667e9160b23036a859ebc8a70aae62b` 收工复核）、不改内核、破坏性只在 qemu

## 0. D1-D5 拍板（我，基于摸底）

| # | 决策 |
|---|---|
| D1 | KASAN 全量做（K1c），但**在 K1a 清理磁盘后**；O= 独立目录 + df 边建边监控 + 用后即删；若 K1a 后余量 <12G 降级 KFENCE+UBSAN+slub_debug 组合 |
| D2 | **含基线工程**（K1a）：护城河「关闸=上游逐位一致」从行为主张升级为产物级实证（或发现违规=最高危审计项）。材料已备（原包 tar.xz 154MB） |
| D3 | soak 宿主 = **L1 qemu 盘启循环**（TCG 轻载稳态看 wall-time；后台长跑）；历史 stability.jsonl 2,417 好样本（#59，8.08 天 DMESG=0）入报告作历史证据；.138 不碰 |
| D4 | 先试 `sudo -n apt-get install coccinelle smatch`（网络未知）；失败则 sparse + objtool + gcc -fanalyzer（K1a 内做） |
| D5 | 新增 KUnit-enabled 引导冒烟（去 `kunit.enable=0`，串口收 KTAP）进 K1c |
| R2/R3 | overlays 口径漂移（168 vs 169/3 个备份件）在 K1a 对账成文，修正留 K2 |

## 1. 分批（≤2 路并行）

| 批 | 内容 | 产出 |
|---|---|---|
| **K1a 基线工程** | ①pristine 解包 → **双构建位比对**（A=纯源+AI 全关 config；B=同源+apply overlays+AI 全关；可复现构建环境固定 KBUILD_BUILD_TIMESTAMP/USER/HOST；比 bzImage/vmlinux/System.map md5；**有差异则逐节分析定性**：AI 载量 vs 构建噪声，如实报告）；②objtool 批量复核 #62 树全部 AIKernel/overlay .o（只读）；③sparse/gcc -fanalyzer 机会性跑；④overlays 口径对账（R2/R3）；⑤D4 工具安装尝试；⑥磁盘全程监控、收工清理（#62 树 md5 复核不变） | `K1A-REPORT.md`（护城河判定） |
| **K1b 静态精读** | 只读深度审查，优先级：①第 1 层 3 处门控行为修改（oom badness/sched 注入/readahead）+7 访问器（唯一能改原生行为的路径）；②B-117 `/proc/ai/lsm/rules`（+705 行：批次解析/原子性/竞态/64 槽/16KB/-ENODEV）；③netlink 31 `ai_netlink.c`（nlmsg 边界/CAP/dump 并发）；④procfs/sysfs 写口（classify/telemetry mode/model_load/infer/rollback——路径处理/格式串）；⑤core：runtime 模型生命周期/遥测 per-CPU ring 锁/decision ring/policy <200ns 路径/cgroup；⑥0400/0444 节点信息泄漏面。每条发现：严重度（Crit/High/Med/Low/Info）+证据（file:line+代码摘录）+建议+是否可在 overlay 层修（不动主线） | `K1B-REPORT.md`（发现清单） |
| **K1c 动态压测** | KASAN（或降级组合）构建 + qemu 压测：sense/act 循环、lsm rules 合法/非法批次、netlink 畸形帧（截断/超长/错型 fuzz-lite）、KUnit 引导（D5）、slub_debug；串口全收 dmesg/splat | `K1C-REPORT.md` |
| **K1d 长稳** | qemu soak 后台长跑（diskboot + 每 60s sense + dmesg 计数，小时级 wall-time）+ stability.jsonl 历史汇总（soak_report.py） | 数据入 K1e |
| **K1e 成册** | 汇总 → `KERNEL-AUDIT-REPORT.md`（严重度/证据/建议逐条；护城河判定置顶；处置建议分流 K2） | 最终报告 |

依赖：K1a∥K1b（不同面）；K1c 依赖 K1a 磁盘释放；K1d 随 K1c 起跑；K1e 收口。

## 2. 口径
- 审计发现**只记录不修**（K2 逐项处置过 A/B+回滚）；例外：纯文档口径修正可在 K1 内做（R2 类）。
- 「逐位一致」判定三档：**逐位一致 / 语义等价（差异=构建噪声，附证据）/ 违规（差异含 AI 载量）**。
- 全部 qemu 用 `-accel tcg`；长跑 nohup+轮询；构建 `flock /tmp/aik-build.lock`（含内核构建）。

---

## §2 K1A-REPORT.md（2026-11-04 · 原件全文逐字收录）

# K1A 报告：护城河产物级实证（双构建位比对）+ objtool 批量复核 + 审计工具准备

> 2026-11-04 · K1a 实现智能体 · 依据 K1-DESIGN §0 D2/§2 三档口径
> 红线复核：#62 树 bzImage md5 **`a667e9160b23036a859ebc8a70aae62b` 收工复核一致**（源文件零改动；有 177 个 .o 中间产物被本报告 §6 事故条目所述 objtool 批检写入标注节——最终产物 vmlinux/vmlinux.o/System.map/built-in.a/bzImage 经 mtime+md5 证明未动）
> L1 证据目录：`~/aik-k1a/`（277M）；宿主脚本：`work/refactor/k1a-scripts/`

---

## 0. 三档判定结论（置顶）

### 判定：第 3 档「违规」——严格口径下「总闸关闭（CONFIG_AIKERNEL=n）= 与上游 6.18.39 逐位一致」**不成立**；但违规性质需精确界定（不是 AI 机器码混入，而是 UAPI 无闸泄漏 + 全镜像重定位涟漪），且「逐位一致」这个口径本身在本工具链上**连上游对上游都达不到**（元发现）。

三条腿：

1. **bzImage 不逐位一致（确定性违规，非构建噪声）**：纯源构建 A（md5 `5d07eff3…`）≠ overlays+AI 全关构建 B（`d49a20df…`），首异字节 94，B 比 A 小 8,192B。且 B 镜像内**确定性地残留 AI 载量字节**：
   - `bpf_ai_query\0`（13B）+ `bpf_ai_telemetry\0`（17B）字符串，位于 .rodata 0xffffffff82d0275d/0x82d0276a——**总闸关闭时仍在最终镜像里**；
   - `func_id_str[]` 表（BPF helper ID→名表）212 项 → 214 项（+2 指针 = +0x20 字节）；
   - BPF helper ID 空间 +2（`FN(ai_query,212)`/`FN(ai_telemetry,213)`，追加式、不漂移上游 209-211）、`BPF_MAP_TYPE_AI_MODEL` 枚举值、`NETLINK_AI=31` 协议号占位。
   以上 100% 由 **UAPI 头无 CONFIG 闸**（UAPI 结构上不可 config 裁剪）造成：`kernel-overlays/include/uapi/linux/bpf.h:1029,6084-6085`、`include/uapi/linux/netlink.h:32`。
2. **零 AI 机器码（违规的下界很干净）**：A2（纯源复建）vs B 的 `.text` 22,150,224 字节中 31,929 字节差异**全部是 `mov r,imm32` 地址立即数**（抽样 3/3：B 值恒 = A 值 +0x1E，即字符串池滑移量；操作码/相对调用完全一致）；.text 符号集与地址**零漂移**（System.map 全图除一处 .rodata 数据 hunk 外逐行相同，符号总数 210206=210206）；AIKernel 无任何符号进入镜像（AI=n 时 AIKernel/ 完全不编译）。内核内侧钩子**全部有闸**：`bpf_types.h:136-138` `#ifdef CONFIG_AIKERNEL_BPF`、`lsm_count.h:113` `IS_ENABLED(CONFIG_AIKERNEL_SECURITY)`。行为级：AI helper 的 proto/ops 未注册（调用即拒）。
3. **元发现（口径可行性）：纯源对纯源也不逐位**——A（第一次纯源构建）≠ A2（同树同 config 同环境复建，bzImage `d728b2db…`≠`5d07eff3…`）。重建噪声= `.BTF` 内容 5.4MB 抖动 + 尺寸 ±184B（`__stop_BTF` 0x83513bfd→0x83513b45，pahole/BTF 生成非确定性）+ build-id + `.init.text` 1 字节；其余 22 个共同节逐位相同。**因此「逐位一致」护城河在本工具链（gcc 11.4 + 该 pahole）上不可作为回归口径；A vs B 的系统性差异已把噪声剥离（噪声不触及 .text/.rodata/.data 的这些差异面）。**

一句话：**关闸时镜像 ≠ 上游，差异含确定性 AI 字节（46B 字符串/表项 + BPF UAPI 编号面 + BTF 枚举），但不含任何 AI 指令/符号/可用行为；「逐位一致」需在 K2 改口径为「语义等价 + 零 AI 字节残留」，后者当前也不满足（UAPI 泄漏待修）。**

---

## 1. 实验设计（可复现）

- 同一棵树同一路径 `~/linux-pristine`（上游原包 `~/linux-6.18.39.tar.xz` 154,528,688B，`--strip-components=1` 解包，91,104 文件，纯净性验证：顶层 Makefile/Kconfig/Kbuild 零 "AIKernel" 字样、无 AIKernel/、agent/、ai_accessors.h）。
- 固定环境（`~/aik-k1a/buildenv.sh`，两（三）次构建共用）：`KBUILD_BUILD_TIMESTAMP=@1775000000`、`KBUILD_BUILD_USER=builder`、`KBUILD_BUILD_HOST=aikbuild`、**`KBUILD_BUILD_VERSION=1`**（任务书未列，追加以固定版本串 `#N`，防 .version 自增假差异；实证两次 ready (#1)）、`LC_ALL=C`、`LANG=C`、`TZ=UTC`；gcc 11.4.0（Ubuntu 11.4.0-1ubuntu1~22.04.3）；`make -j8`；`flock /tmp/aik-build.lock`。
- **config-off（两构建同一份字节）**：#62 `.config`（md5 049733378a0042b511178063e153cd37）只读拷出 → `scripts/config -d` 关 30 个 AI 符号（AI_AGENT、AIKERNEL 全家 26、AIKERNEL_KUNIT_TEST、3 个 SAMPLE_AI_*=m；**保留 CONFIG_AIO=y**——它是上游异步 IO）→ pristine 内 `make olddefconfig` 落定 → **md5 `00235e1c586d7cdbb56ad9ed2af4e517`**。
- **构建 A** = 纯源 + config-off。**构建 B** = 同树 `make clean` → `apply-overlays.sh`（输出 "overlays applied and verified: 169 files"，sha256 全过）→ **手动补拷 `AIKernel/`（1.4M）与 `agent/`（70M）**（apply 脚本不含，但顶层 Kconfig:36/38 source 与 Makefile:799 core-y 需要；AI=n 时零编入）→ 同一份 config-off → olddefconfig → 构建。**构建 A2** = A 的完整复刻（确定性对照）。
- 构建树构成忠实性证据：仓库 kernel-overlays 169 文件 vs #62 树对应文件**零漂移**；仓库 AIKernel/ vs #62 树 AIKernel/ **源码零差异**（树内仅多构建产物）。

### olddefconfig diff（任务书要求的发现点）

构建 B 内 olddefconfig 对 config-off 的改动：**24 行，全部为新增注释行**（AIKernel 菜单框架 + `# CONFIG_AI_AGENT is not set` + `# CONFIG_AIKERNEL is not set`），**零 =y/=m 值翻转**，无 SAMPLE_AI/CGROUP_AI 残留。→ AI 全关下 Kconfig 层零意外。（`~/aik-k1a/config-olddef-diff-B.txt`）

## 2. 双构建证据链

| 量 | A（纯源） | A2（纯源复建） | B（+overlays+AI 关） |
|---|---|---|---|
| bzImage md5 | `5d07eff31a5f7074474d61b8842a4350` | `d728b2dba7306ce4937ec94be1f4bc29` | `d49a20df58af4ea0349ea894b540b4aa` |
| bzImage 大小 | 19,256,320B | （未单独记录，同 A 量级） | 19,248,128B（小 8,192B） |
| System.map md5 | `f3f910ac539663eda2fd5c9c3bf282d2` | `79a500895accd47be649b6f934395edd` | `7d1264ef7db8fd5f96999ea5c178acf5` |
| vmlinux md5 | `8a2cbc30c886d897adf3e9ce22b19613` | `cc7dbc06220226a88e96ad95438bba9f` | `25828df70cc3d07378b3a81fcd1acee7` |

- **A vs B bzImage**：`cmp` 首异第 94 字节（= setup 头 syssize 类字段，映尺寸差）；差异 19,075,462 字节。
- **A vs B System.map**：diff 4,983 行=**唯一一个连续 hunk**（A 行 143854-144756 ↔ B 143854-144753）：`0xffffffff82628b20` 起 ~903 个 BPF/CSWTCH 符号整体 +0x20 滑移（hunk 两端外**逐行相同**，.text 符号零漂移）；另有 352↔352 个 `__BTF_ID__*` 符号**改名**（BTF 类型 ID 重编号，地址不变；总数 210206 两边相等）。
- **A2 vs B 全 26 alloc 节**（capture2 完整 dump，含 v1 曾漏的 .text/.rodata）：

| 结论 | 节 |
|---|---|
| IDENTICAL（12） | altinstr_aux, altinstr_replacement, altinstructions, apicdrivers, data..percpu, data_nosave, ibt_endbr_seal, orc_header, orc_unwind, pci_fixup, smp_locks, x86_cpu_dev.init |
| DIFF（14，**全部同尺寸**） | **text**（31,929B 差，全为 mov imm32 地址 +0x1E）、**rodata**（969,736B 池滑移）、BTF（5.4MB，含枚举增项+重建噪声）、BTF_ids、data（14,178B）、init.text（1,913B 立即数）、init.data（2,917B）、exit.text（31B）、call_sites（4B）、orc_unwind_ip（19B）、retpoline_sites（6B）、return_sites（3B）、notes（20B=build-id）、tracedata（12B） |

- **A vs A2（重建噪声基线）**：仅 `.BTF`（5,399,267B 内容 + 尺寸 -184B）、`.BTF_ids`（1,913B）、`.notes`（build-id）、`.init.text`（**1 字节**）不同；其余 22 个共同节逐位相同；System.map 差异仅 4 行（`__stop_BTF` 移位）。
- **__modver**：117 条目中 52 条差异= `{名称串指针, 版本串指针}` 对的 **+0x1E 平移**（驱动模块版本字符串池滑移），**零 CRC 语义变化**。
- **根因链（全部量化闭环）**：
  1. `uapi/bpf.h` 无闸追加 `FN(ai_query,212)/FN(ai_telemetry,213)` + `BPF_MAP_TYPE_AI_MODEL`（:1029，`__MAX_BPF_MAP_TYPE` 前）→
  2. 字符串池新增 `"bpf_ai_query\0"+"bpf_ai_telemetry\0"` = **30B（=0x1E 滑移量）**；`func_id_str` 表 212→214 项（0x82628480 起，A 端 0x82628b20 止、B 端 0x82628b40 止，**+0x20 = hunk 滑移量**）→
  3. .rodata 两处局部滑移（.rodata 总尺寸不变，互相抵消）→
  4. .text ~8,000 处 mov-imm32、.init.text/.init.data/.data/.call_sites/__modver 绝对引用涟漪 →
  5. BTF 枚举增项 → 类型 ID 全体重编号（352 符号改名、.BTF -58B 被对齐吸收）→ __bug_table 行号差（overlaid 源插入行致 __LINE__ 位移；同尺寸 155,364B）→ build-id 变。

## 3. objtool 批量复核（#62 树）

- 该 objtool（树内构建，6.18 tools）**无 `--version` 支持**（如实记录）；动作标志按 `scripts/Makefile.lib` 规则从 #62 .config 推导 = `--hacks=jump_label --hacks=noinstr --hacks=skylake --ibt --orc --retpoline --rethunk --static-call --uaccess --prefix=16`（CONFIG_OBJTOOL_WERROR 未设）。单 .o 检查须去 --ibt/--cfi（本版要求 --link），--ibt 的全量等价检查在 vmlinux.o `--link` 上做。

| 对象集 | 数量 | 结果 |
|---|---|---|
| AIKernel/**/*.o | 56 | **全部 clean（零输出）** |
| overlay .o（MANIFEST .c 对应） | 存在 122 | **119 clean**；3 个 samples/ai .o 仅 "already has … skipping" 幂等跳过提示（非告警） |
| kernel/sched 聚合（build_policy.o / build_utility.o，--link） | 2 | **clean（rc=0 零输出）**——6.18 中 psi/ext/rt/deadline/pelt/isolation/syscalls/watchdog 的 .o 是并入聚合后删除的中间产物，由此覆盖 |
| vmlinux.o（--link 全量等价复跑） | 1 | 仅幂等跳过提示（构建时已标注） |
| MISSING（#62 树无 .o） | 30 | 正常：=m 未编模块（kvm 全家/virtio_balloon/dax 等）+ config 未开（kcsan/lockdep/kasan/kfence/kmsan/ubsan 等） |

**结论：与 B-117 记录「objtool 无新增告警」一致且更强——全 AI 面（AIKernel 56 + overlay 119 + 聚合 + vmlinux.o 复跑）零真实告警。** 明细 `~/aik-k1a/objtool/batch.log`。

## 4. R2/R3 对账（overlays 口径）

| 项 | 实测 | 结论 |
|---|---|---|
| MANIFEST.sha256 | **169 = 152 .c + 17 非 .c** | 修正 survey §8「151 .c + 18 非 .c」误计 |
| 非 .c 构成 | include 头 7 + 顶层 3（Makefile/Kconfig/Kbuild）+ samples Kconfig/Makefile 2 + security/Kconfig.hardening + kernel/futex/futex.h + **3 个 `*.c.pre-w6kfix-20260930-094440` 备份** | 备份件在正典清单内=噪音（R3） |
| README 表 | 逐目录与 MANIFEST 相符，唯 **include/ 记 6 实为 7**（ai_accessors.h、bpf_types.h、filter.h、lsm_count.h、uapi/ai_netlink.h、uapi/bpf.h、uapi/netlink.h）→ 合计 168 少计 1 | R2 主差异 |
| README:161 `mm/kasan/report.c active` | **错**：`# CONFIG_KASAN is not set` + `mm/Makefile:92 obj-$(CONFIG_KASAN) += kasan/` → 不编译；且不在 dormant 7 表内 | 应改 dormant/config-off |
| dormant 表 | 7 行（vmx.c、virtio_balloon.c、lockdep.c、kfence/report.c、kmsan/report.c、ksm.c、kvm_main.c），145+7=152 自洽 | ✓ |
| **树外编辑（K1b 移交，已亲验）** | #62 树 `include/linux/cgroup_subsys.h:72-74` 4 行 `#if IS_ENABLED(CONFIG_AIKERNEL_CGROUP) / SUBSYS(ai) / #endif`，**不在 MANIFEST 也不在 apply-overlays.sh** | 重建保真度缺口：AI=n 时空展开零产码（本次位比对不受影响、已验证 B config 无 CGROUP_AI 残留），但 **AI=y 重建会静默缺 ai cgroup 控制器**；须纳入正典 |

**K2 建议**：README include/ 计数 6→7、合计 168→169 并标注含 3 备份；kasan/report.c 改 dormant；MANIFEST 剔除或单列 .pre-w6kfix；cgroup_subsys.h 编辑纳入 MANIFEST/apply 脚本；samples/ai 的 include 反向少跳问题（K1b Med-1）一并修。

## 5. D4 审计工具结论

| 工具 | 结果 |
|---|---|
| coccinelle | **安装成功**（apt 清华镜像可用；`spatch version 1.1.1 / OCaml 4.13.1`） |
| smatch | **Ubuntu 22.04 无包**（`E: 无法定位软件包 smatch`，如实记录；源码构建留 K2 可选） |
| gcc 11.4 `-fanalyzer` | **可行（配方已验证）**：`gcc -c -fanalyzer -Wall -O2 -nostdinc -isystem $(gcc -print-file-name=include) -I<tree>/{arch/x86/,}include{,/generated,/uapi,/generated/uapi} -I AIKernel/<子域> -include <tree>/include/linux/kconfig.h -D__KERNEL__ -DKBUILD_MODFILE=\"x\" -DKBUILD_MODNAME=\"x\" -DKBUILD_BASENAME=\"x\"`。ai_virtio.c（53 行）rc=0 零告警；ai_lsm.c（1862 行）rc=0、8 条 -Wall（7 条 lsm_hooks.h packed 取址头文件噪音 + **1 条真实线索：ai_lsm.c:694 传 `ai_telemetry_lsm_check` 第 3 参符号性不一致（-Wpointer-sign）→ 转 K1b/K2**）；无 -fanalyzer 专属路径诊断 |

## 6. 事故条目（诚实记录）：objtool 批检并非只读，写入 177 个 .o

- **事实**：工作项 B 按任务书执行「对树内 .o 逐个 objtool check（以为只读）」；实测现代 objtool 带 `--orc/--retpoline/--static-call/--prefix` 动作标志会对**未标注**的 .o **写入标注节**（#62 构建因 `CONFIG_X86_KERNEL_IBT=y` 的 delay-objtool 机制，builtin 单 .o 本来未做 per-file 标注）。结果：**177 个 .o 的 mtime/内容被动**（56 AIKernel + 119 overlay + 2 sched 聚合），新增 .orc_unwind/.call_sites/.return_sites/.retpoline_sites 等节（ai_bpf.o 实测 +7 节；`CONFIG_PREFIX_SYMBOLS=y` 下含符号前缀处理）。
- **边界（已逐项验证）**：全部是 **.o 中间产物**（`grep -v '\.o$'` 零命中）；**零源文件**；最终产物 vmlinux/vmlinux.o/System.map/AIKernel/built-in.a mtime 均为 11-01 原建未动；**bzImage md5 `a667e916…` 复核一致**。清单存 `~/aik-k1a/modified-in-62.txt`。
- **对结论的影响**：无——objtool 检查结论在写入前对原始内容计算，仍有效；本报告双构建全部在 `~/linux-pristine`（独立树）完成。
- **补救建议（K2/K1c）**：下次在 #62 树做任何增量链接前，先重建这 177 个 .o（touch 对应 .c 或 make clean 子集），否则增量 vmlinux 会用到被标注过的 .o；K1c 的 KASAN 构建本就用独立 O= 目录，不受影响。

## 7. 磁盘账（df -h / Avail）

| 时点 | Avail | 事件 |
|---|---|---|
| 基线 | 16G | 开工（78G 盘/80%） |
| 解包后 | 14G | pristine 1.7G |
| 构建A 完成时点 | **7.8G** | A 产物 ~5.4G（触 8G 红线 -0.2G；下一步即 make clean 回收，未新增占用；watcher 分钟采样最低 8.5G 未触发 8G 停机阈） |
| make clean 后 | 14G | 回收 |
| 构建B/A2 完成时点 | **7.6-7.7G** | 同型（即取证即回收） |
| 终态 | **15G** | `~/linux-pristine` 已删（K1c 可从原包 2-3 分钟重解）；`~/aik-k1a` 277M 证据保留 |

台账：`~/aik-k1a/df-ledger.log`（12 行采样）。**纪律备注**：两次构建完成瞬间低于 8G 红线 0.2-0.4G（构建产物落盘的最后一刻），未发生任何磁盘不足或中断，回收动作与取证同批执行——如实报告，不掩饰。

## 8. 复现命令（全套）

```bash
# 环境（两构建同参）
cat ~/aik-k1a/buildenv.sh   # KBUILD_BUILD_TIMESTAMP=@1775000000 USER=builder HOST=aikbuild VERSION=1 LC_ALL=C
# config-off
cp ~/linux-6.18.39/.config ~/aik-k1a/config-from62
for s in AI_AGENT AIKERNEL AIKERNEL_{AGENT,CORE,SHELL,CLOUD_PROVIDER,LOCAL_PROVIDER,STREAM_MODE,RUNTIME,SCHED,MM,AI_ZONE,IO,NET,SECURITY,POWER,VFS,INTERRUPT,LOCK,TIME,VIRT,BPF,TELEMETRY,USRIFACE,NETLINK,CGROUP,KUNIT_TEST} SAMPLE_AI_{SCHED_POLICY,IO_SCHEDULER,BPF_HELPER}; do
  bash ~/linux-6.18.39/scripts/config --file ~/aik-k1a/config-from62 -d CONFIG_$s; done
# 构建 A/A2（纯源）
tar -xJf ~/linux-6.18.39.tar.xz -C ~/linux-pristine --strip-components=1
cp ~/aik-k1a/config-off ~/linux-pristine/.config && cd ~/linux-pristine
. ~/aik-k1a/buildenv.sh && make olddefconfig && flock /tmp/aik-build.lock make -j8 bzImage
bash ~/aik-k1a/capture2.sh A2
# 构建 B（overlays+AI 关）
make clean && bash ~/aikernel-repo-alpha11/build/apply-overlays.sh ~/linux-pristine \
  && cp -a ~/aikernel-repo-alpha11/{AIKernel,agent} ~/linux-pristine/
cp ~/aik-k1a/config-off .config && make olddefconfig   # diff 仅注释行
flock /tmp/aik-build.lock make -j8 bzImage && bash ~/aik-k1a/capture2.sh B
# 比对
python3 ~/aik-k1a/compare-final.py    # 全节 hash/内容/AI 串扫描/modver
```

## 9. K2 处置建议（按优先级）

1. **UAPI 泄漏（本报告核心发现，高危口径项）**：`uapi/bpf.h`（helper 212/213、AI_MODEL 枚举）与 `uapi/netlink.h`（NETLINK_AI=31）无闸编入所有构建。选项：(a) 撤出 uapi 增项（AI 功能启用时改用动态/尾部预留编号）；(b) 接受为永久 ABI 并把护城河口径改为「语义等价 + 除 UAPI 声明外零 AI 字节」。默认建议 (a)+(b) 组合：编号挪到尾部预留段并文档化。
2. **护城河口径重定义**：「逐位一致」在本工具链不可达（上游自重建 .BTF 抖动）；建议改为「关闸构建与上游构建**语义等价**（.text 指令序列一致 + 零 AI 符号 + AI 字节残留清单为空）」并配 K1c 回归。修完 (1) 后该口径可全绿。
3. BTF 重建噪声（±184B）来源排查（pahole 版本/排序）——可选，若 K2 想追求上游内逐位复现。
4. R2/R3 文档修正 + cgroup_subsys.h 纳入正典 + 177 .o 重建卫生（见 §4/§6）。
5. ai_lsm.c:694 pointer-sign 转 K1b 复核。

## 10. 收工自检

- [x] #62 树 bzImage md5 = `a667e9160b23036a859ebc8a70aae62b`（一致）
- [x] #62 树源文件零改动（find -newer 177 项全为 .o 中间产物，§6 事故如实记录；最终产物未动）
- [x] `~/linux-pristine` 已清理（K1c 可 2-3 分钟重解；原包在位）
- [x] 磁盘终态 15G（基线 16G，证据 277M）
- [x] 不碰 .138、不 git commit、密钥零落盘
- [x] 指标诚实：判定=第 3 档（违规）如实上报；红线贴近事件与 objtool 写入事故不掩饰

---

## §3 K1B-REPORT.md（2026-11-04 · 原件全文逐字收录）

# K1B-REPORT 内核 AI 面静态精读审计报告

> K1b 静态审计智能体 · 2026-11-04 · 基线内核 #62（6.18.39，bzImage md5 a667e916…）
> 方法：只读源码审查（宿主镜像 `AI_For_system/` 与 L1 正本 md5 逐位对齐后本地精读；L1 ssh 只读抽验构建证据）。
> 红线遵守：未改任何文件、未构建、未跑 qemu、未碰 .138、未碰记忆插件仓库。
> 严重度标尺：**Crit**=可崩溃/提权/UAF；**High**=可 Oops/信息泄漏/安全闸可绕；**Med**=边界错误/竞态窗口；
> **Low**=健壮性；**Info**=风格与文档。
> 「可否 overlay 层修」：`overlay`=改 kernel-overlays 副本即可（不动上游主线文件语义）；
> `AIKernel`=改项目自有 AIKernel/ 文件（同样不动上游主线）；`仓库卫生`=MANIFEST/文档修正。

---

## 0. 执行摘要

- 共 **30 条编号发现**：**High 1 / Med 5 / Low 11 / Info 13**。无 Crit。
- **唯一 High（K1B-23）**：策略回滚路径在 `spin_lock_irqsave` 临界区内调用 restore 回调，
  其中 `sched.affinity` 的 apply 执行 `zalloc_cpumask_var(GFP_KERNEL)`——**原子上下文中可能睡眠的
  分配**（应急回滚恰在内存压力下最易触发 GFP 慢路径 → scheduling-while-atomic/死锁）。
  #62 出厂 config `DEBUG_ATOMIC_SLEEP`/`PROVE_LOCKING` 均未开，该缺陷**静默潜伏**。
- P1 核心结论：**5 个决策挂点的"关闸=原生"声明在逻辑层成立**（总闸/挂点开关/编译期三层，关闸时
  消费块全跳过、值不变）；开闸后的数学（OOM ±200 归一化、vruntime ±100‰ 单步不跨 V、readahead
  ×2 溢出防护、reclaim priority 钳制还原）逐项复核**无误**。
- B-117 `/proc/ai/lsm/rules` 实现质量高：批次原子性/毒化语义/64 槽不截断/16KB/E2BIG/-ENODEV/
  0600+CAP 双闸全部验证通过；仅 3 条 Low/Info 级边角。
- 两条 Med 级"正典完整性"发现：overlay include 拓扑普遍上跳过头（靠 -I 回退链碰巧编译）；
  树内 `cgroup_subsys.h` 的 SUBSYS(ai) 编辑不在 overlays 仓库/MANIFEST（重建树会静默缺 ai 控制器）。

---

## 1. 发现清单

### High

#### K1B-23 [High] 回滚路径在自旋锁内执行可睡眠的 restore 回调（sched.affinity → GFP_KERNEL 分配）

- **位置**：`AIKernel/core/ai_policy_safety.c:178-198, 202-231` + `AIKernel/core/ai_control.c:332, 279`
- **一句话**：`rollback` 在持 `ai_safety_lock`（irqsave）时调 `ai_control_restore_value` →
  `ai_ctl_sched_affinity_apply` → `zalloc_cpumask_var(GFP_KERNEL)`，原子上下文睡眠分配。
- **证据链**：
  ```c
  /* ai_policy_safety.c:178-197 */
  spin_lock_irqsave(&ai_safety_lock, flags);
  ...
  if (restore) {
      for (k = 0; k < s->n; k++)
          restore(s->params[k].param_index,      /* = ai_control_restore_value */
                  s->params[k].pid, s->params[k].pre_value);
  }
  ...
  spin_unlock_irqrestore(&ai_safety_lock, flags);
  ```
  ```c
  /* ai_control.c:272-280 */
  int ai_control_restore_value(u32 param_index, s32 pid, s64 value)
  {   ...
      return ai_control_apply_param(p, pid, value, NULL);   /* → p->apply() */
  }
  /* ai_control.c:332 */
  if (!zalloc_cpumask_var(&mask, GFP_KERNEL)) {   /* ← 睡眠分配，在 spin_lock_irqsave 内 */
  ```
- **影响**：任何"affinity ACT → policy/rollback"序列（root 经 sysfs/netlink 触发）在内存压力下
  可触发 GFP 慢路径（direct reclaim 需调度）→ scheduling-while-atomic / 死锁 / Oops。
  回滚是应急安全功能，使用时机恰与内存压力相关。另 `rollback_decision` 从环中部移除条目时
  `ai_safety_snap_count--`（:196）使有效槽窗口整体前移一位（最旧一条快照提前不可见，记账漂移）。
- **建议**：在锁内只复制快照（浅拷贝到栈/kmalloc），锁外执行 restore；或 restore 回调约定改为
  "不睡眠"，affinity apply 改用 `cpumask_var_t` 栈变量（`cpumask_of(value)` + `set_cpus_allowed_ptr`）。
- **可否 overlay 层修**：AIKernel 层修（不动上游主线）。
- **红旗**：已在 K1B-PROGRESS.md 标红，待主会话插队复核。

### Med

#### K1B-01 [Med] overlay quoted include 深度普遍错一级：文件目录解析步逃出内核树根，靠 -I 回退链"碰巧"编译

- **位置**：`kernel-overlays/mm/*.c`（oom_kill.c:48、vmscan.c:64、readahead.c:133 等 20 文件）、
  `block/*.c`（8 文件）、`fs/char_dev.c`、`kernel/kprobes.c`、`drivers/cpuidle/governors/menu.c`
  过跳一级；`samples/ai/*.c`（5 文件）反向少跳一级。
- **证据**（mm/oom_kill.c:47-50）：
  ```c
  #ifdef CONFIG_AIKERNEL_MM
  #include "../../AIKernel/mm/ai_mm.h"      /* 从 <root>/mm/ 出发 ../.. 已在树外 */
  #include "../../AIKernel/core/ai_decision.h"
  #endif
  ```
  L1 构建实证（`mm/.oom_kill.o.cmd` 依赖串）：`include/uapi/../../AIKernel/mm/ai_mm.h`
  ——quoted include 第一步（文件目录 `mm/../../AIKernel` = 树外一级）失败后，经全局
  `-I./include/uapi` 回退落回 `<root>/AIKernel/`（已实查 `~/AIKernel` 不存在，故未发生影子包含）。
  反例 `mm/vmscan.c:211` 用正确的 `"../AIKernel/mm/ai_mm.h"`；`mm/huge_memory.c` 同文件两种写法混用。
  `arch/x86/kernel/cpu/mce/core.c` 少跳两级（经 `-I./arch/x86/include` 回退解析）。
- **影响**：构建正确性依赖 include 搜索链拓扑的偶然性；若构建机存在 `~/AIKernel`（或树旁同名
  目录），文件目录优先搜索步会**静默优先包含树外头文件**（构建来源完整性破洞）；samples/ai
  5 文件一旦配置开启**必然编译失败**；另 `.cmd` 依赖串含 `../..` 路径，增量构建对目录移动脆弱。
- **建议**：统一改为按文件实际深度计算 `../` 数；或全量改 `-I$(srctree)/AIKernel` 风格 + 尖括号。
- **可否 overlay 层修**：overlay（纯文本，不动语义）。

#### K1B-02 [Med] ai_control 同值跳过对 TASK 参数跨 pid 失效：对不同 pid 写相同值被静默丢弃

- **位置**：`AIKernel/core/ai_control.c:186`
- **证据**：
  ```c
  /* 快路径：值无变化 → 无副作用，免快照免应用（恒等决策 ≈15ns）；
   * 事件型参数（AI_CTRL_F_EVENT，如 proc.signal）重复同值仍执行 */
  if (requested == cur_val && !(p->flags & AI_CTRL_F_EVENT))
      return clamped ? AI_POLICY_RC_CLAMPED : AI_OK;
  ```
  `cur_val` 是**参数级**单值（:165 `READ_ONCE(p->cur)`），不区分 pid。TASK 参数
  （sched.nice/sched.affinity/sched.oom_score/proc.rlimit）先设 pid A value=V 成功（cur=V），
  再对 pid B 下发同值 V → 被"同值"短路，**B 的内核状态不变但决策记为成功**。
  （sec.ws_label 已用 F_EVENT 规避——:1821-1826 注释自证该坑已知，但其余 TASK 参数未加。）
- **影响**：ACT/think 对多进程批量下发相同值时部分目标静默不生效，决策日志与内核状态背离。
- **建议**：TASK 参数跳过 F_EVENT 化（与 sec.ws_label 同法），或同值跳过条件加 `pid == last_pid`。
- **可否 overlay 层修**：AIKernel 层修。

#### K1B-13 [Med] NETLINK_AI SENSE 无凭据 + 遥测零脱敏：任意本地用户可读全系统进程活动流

- **位置**：`AIKernel/net/ai_netlink.c:201-334`（SENSE 全程无 capable/netlink_net_capable）；
  同口径面 `/proc/ai/telemetry` 0644（`ai_procfs.c:538`）。
- **证据**：
  ```c
  /* ai_netlink.c:214-224 —— 仅长度/值域校验，无任何权限检查 */
  if (nlmsg_len(nlh) < sizeof(*req))
      return -EINVAL;
  if (!ai_startup_get_enabled())
      return -EPERM;
  max_records = req->max_records;
  ...
  ```
  遥测头含 `pid/tgid/comm/路径/网络地址/系统调用号与原始参数`（`ai_telemetry.h` 23B 定长头 +
  原始数据；ai_lsm.c:16 注释自述"事件发射全量原始零脱敏"）。头注释明示"SENSE 无权限要求
  （感知数据流与 /proc/ai/telemetry 一致）"——**设计决策**，非疏漏。
- **影响**：多用户/不可信容器环境下构成跨进程行为观察面（可比肩 perf_event_open 无 paranoid
  限制、/proc 全局可读类问题）：syscall 序列、文件路径、socket 地址、进程分类均外泄。
  单用户 AI 整机（本项目出厂形态）危害有限。
- **建议**：SENSE 与 telemetry 读口加 `CAP_SYS_ADMIN` 或 boot 参数档位（出厂单用户可保持现状，
  但文档需明示多用户场景禁用）。
- **可否 overlay 层修**：AIKernel 层修。

#### K1B-17 [Med] /sys/kernel/ai/model_infer 写口 4 条错误路径泄漏 4KB 堆缓冲

- **位置**：`AIKernel/core/ai_sysfs.c:529-561`
- **证据**：
  ```c
  in = kmalloc(sizeof(ai_infer_out_buf), GFP_KERNEL);
  if (!in)
      return -ENOMEM;
  ...
  name[i] = '\0';
  if (!name[0])
      return -EINVAL;                 /* ← 泄漏 in */
  ...
  hi = hex_to_bin(buf[pos]);
  if (hi < 0 || pos + 1 >= count)
      return -EINVAL;                 /* ← 泄漏 in */
  lo = hex_to_bin(buf[pos + 1]);
  if (lo < 0 || in_len >= AI_MODEL_INFER_MAX)
      return -EINVAL;                 /* ← 泄漏 in */
  ...
  if (!in_len)
      return -EINVAL;                 /* ← 泄漏 in */
  ```
- **影响**：root 可反复触发（每次 write 失败泄 4KB）；正常用户态不会踩，但权限模型内仍是资源泄漏 bug。
- **建议**：四条早退改 `goto err_free`。
- **可否 overlay 层修**：AIKernel 层修。

#### K1B-28 [Med] 树内 host 侧编辑 cgroup_subsys.h(SUBSYS(ai)) 不在 overlays 仓库/MANIFEST：侵入面正典有洞

- **位置**：L1 `~/linux-6.18.39/include/linux/cgroup_subsys.h:70-74`（实查）；
  `kernel-overlays/MANIFEST.sha256` 无该文件（仅 `include/linux/lsm_count.h` 等 4 头）。
- **证据**（L1 实读）：
  ```c
  #if IS_ENABLED(CONFIG_AIKERNEL_CGROUP)
  SUBSYS(ai)
  #endif
  ```
  `grep cgroup_subsys MANIFEST.sha256` → 0 命中；仓库 `sha256sum -c MANIFEST.sha256` 全 OK
  （仓库自洽，但清单本身缺此文件）。
- **影响**：K1-SURVEY §2.3「kernel-overlays 清单=上游差异面正典」的主张被证伪至少 1 例：
  pristine + apply-overlays.sh 重建的树将**静默缺失 ai cgroup 控制器**（与 #62 行为分叉）。
  K1a D2 双构建比对若用 apply-overlays 路径需先补此洞，否则 B 树≠#62 树。
  门控本身正确（CONFIG_AIKERNEL_CGROUP=n 可安全编译）。
- **建议**：将 cgroup_subsys.h 补入 overlays 仓库与 MANIFEST；K1a 顺带做一次
  apply-overlays-on-pristine vs #62 树的全量 diff 对账（可能还有同类漏网）。
- **可否 overlay 层修**：仓库卫生（补文件+清单）。

### Low

#### K1B-03 [Low] ai_sys_prlimit_set 两次 do_prlimit 之间的 TOCTOU

- **位置**：`kernel-overlays/kernel/sys.c:3048-3067`
- **证据**：
  ```c
  rc = do_prlimit(tsk, resource, NULL, &old);      /* 读 old.rlim_max */
  if (rc) return rc;
  new_rlim.rlim_cur = cur;
  new_rlim.rlim_max = old.rlim_max;                /* 回写并发窗口内可能已被他人改动的旧 max */
  return do_prlimit(tsk, resource, &new_rlim, NULL);
  ```
- **影响**：并发 prlimit(2) 与 AI 写之间，第三方对 rlim_max 的提升可能被旧值覆盖（值回退，非提权）。
  cur>max 由第二次 do_prlimit 内部拒绝。
- **建议**：AIKernel 文档记录该窗口，或改单次 do_prlimit（new.max=RLIM_INFINITY 时走独立路径）。
- **可否 overlay 层修**：overlay（host 侧文件但为项目自有增补段）。

#### K1B-04 [Low] ai_bdi_ra_pages_set 无差别覆盖全部 bdi（含 !dev 内部 bdi），与 sysfs 单 bdi 语义分叉

- **位置**：`kernel-overlays/mm/backing-dev.c:1239-1252`
- **证据**：`list_for_each_entry(bdi, &bdi_list, bdi_list) bdi->ra_pages = pages;`
  （无 `if (!bdi->dev)` 过滤；对照 max_ratio 版本有过滤，且 ARCHITECTURE 已注明"写全部 bdi"）。
- **影响**：内部 bdi（noop bdi 等）ra_pages 同被改写——功能面偏宽，无崩溃风险。
- **可否 overlay 层修**：overlay。

#### K1B-05 [Low] ai_bdi_max_ratio_set 跨 bdi 非原子（部分失败留混合态）

- **位置**：`kernel-overlays/mm/backing-dev.c:1254-1272`
- **证据**：`r = bdi_set_max_ratio(bdi, pct); if (r && !rc) rc = r;`（best-effort，注释未声明原子性；
  返回首个错误码，已改的 bdi 不回滚）。
- **可否 overlay 层修**：overlay（文档化或两遍式 set/verify）。

#### K1B-06 [Low] 决策/安全层统计计数用 READ_ONCE+WRITE_ONCE 非原子自增（并发丢计数）

- **位置**：`AIKernel/core/ai_decision.c:75,117,146,159,173,184`；
  `ai_policy_safety.c:248-251`（ai_safety_rejected）。
- **证据**：`WRITE_ONCE(st->fallback, READ_ONCE(st->fallback) + 1);`（非 atomic_inc，SMP 下丢失更新）。
  仅观测面（/sys/.../decision/stats、rejected 计数），不影响行为。
- **可否 overlay 层修**：AIKernel 层修（换 atomic_t）。

#### K1B-10 [Low] ai_sec_syscall_name 缺 syscall 号上界检查（sys_call_table[nr] 越界读防御缺失）

- **位置**：`AIKernel/security/ai_lsm.c:981-985`
- **证据**：
  ```c
  if (nr < 0 || !IS_ENABLED(CONFIG_KALLSYMS))
      goto fallback;
  if (!kallsyms_lookup((unsigned long)sys_call_table[nr], ...))   /* 无 nr < NR_sysclaims 检查 */
  ```
  现有调用方（ai_lsm_telemetry.c:169/208、ai_audit.c:270）的 nr 均来自
  `syscall_get_nr()`/seccomp 路径（值域安全），故当前不可达越界；防御纵深缺口。
- **可否 overlay 层修**：AIKernel 层修（加 `nr >= NR_syscalls` fallback）。

#### K1B-14 [Low] ai_nl_sense human 格式 snprintf 链式拼接的 ln 越界模式（当前算术安全，模式脆弱）

- **位置**：`AIKernel/net/ai_netlink.c:287-306`
- **证据**：`ln += snprintf(line + ln, sizeof(line) - ln, ...)`——若首段超过 192B（当前最大 ~134B
  +16×2+3=169 < 192 安全），ln 超过 sizeof(line) 后 `sizeof(line) - ln` 无符号下溢 → OOB 写。
  字段宽度目前受 u32/u64 十进制上限约束，不会触发；新增字段即可能踩雷。
- **可否 overlay 层修**：AIKernel 层修（改 scnprintf 返回值钳制或 seq_buf）。

#### K1B-18 [Low] /proc/ai/telemetry 的 format 切换无 CAP（rate=/reset= 有 CAP，不对称）

- **位置**：`AIKernel/core/ai_procfs.c:466-472`
- **证据**：`if (strcmp(buf, "format=raw") == 0) { ai_telemetry_fmt = ...; return count; }`
  （无 capable 检查；:482/:492 的 rate=/reset= 有）。
- **影响**：任意用户可全局翻转遥测输出格式（影响其他读者的解析；读中途翻转仅数据混乱，无内存安全问题）。
- **可否 overlay 层修**：AIKernel 层修。

#### K1B-19 [Low] /proc/ai/sched/classify 0644 写无 CAP（全局查询选择器）

- **位置**：`AIKernel/sched/ai_sched_procfs.c:102-121`（kstrtoul+pid≤INT_MAX 校验齐全，仅缺 CAP）。
- **影响**：低——只能设置"下一个读者查询哪个 pid 的分类"的全局选择器；并发读者互相干扰。
- **可否 overlay 层修**：AIKernel 层修。

#### K1B-20 [Low] decisions/chains 每次 open 高阶 ~557KB kmalloc（碎片下可 ENOMEM）

- **位置**：`AIKernel/core/ai_procfs.c:169-171, 210-212`
- **证据**：`buf = kmalloc(AI_POLICY_DECISION_RING_SIZE * sizeof(*buf), GFP_KERNEL);`
  （4096×~136B ≈ 557KB，接近 KMALLOC_MAX/高阶页；失败已正确返回 -ENOMEM，仅可用性问题）。
- **建议**：改 kvmalloc 或分批读。
- **可否 overlay 层修**：AIKernel 层修。

#### K1B-21 [Info→Low] ai_policy_decision_read 持普通 spin_lock 做 557KB memcpy（锁型与写侧不一致 + 长临界区）

- **位置**：`AIKernel/core/ai_policy.c:542-557`
- **证据**：写侧 `spin_lock_irqsave(&ai_dec_lock,...)`（:161），读侧 `spin_lock(&ai_dec_lock)`
  （:542）后整环 memcpy。当前无硬中断写者（record_write 全部进程/原子-非硬中断上下文），无死锁；
  但锁型不对称埋雷（未来任何 hardirq 写者即死锁），且 ~百微秒级不可抢占段。
- **可否 overlay 层修**：AIKernel 层修（mutex 或分批拷贝）。

#### K1B-24 [Low] ai_slot_put 探测位移后 gen 更新到错误槽位（LRU 退化，失败模式安全）

- **位置**：`AIKernel/core/ai_proc.c:154-178`
- **证据**：
  ```c
  idx = ai_slot_hash(pid);                 /* 哈希桶位（>=0） */
  for (i = 0; ...) { ... victim = ...; }   /* 实际插入槽可能 != idx */
  s = &ai_proc_slots[victim];  ... /* 插入 */
  out:
  s = &ai_proc_slots[(idx >= 0) ? idx : victim];   /* 插入路径 idx>=0 → 更新错槽！ */
  s->gen = ++ai_proc_slot_gen;
  ```
- **影响**：表满/探测位移时新槽 gen 恒 0 → 永远优先被逐（LRU 语义反转）；分类 miss 回退
  `cls<0 → bias=0`（原生行为），**失败模式安全**。仅统计/分类质量退化。
- **可否 overlay 层修**：AIKernel 层修（out 前记录实际槽变量）。

#### K1B-25 [Low] model_load 名称路径穿越 + stat/read TOCTOU（root-only，双重兜底）

- **位置**：`AIKernel/core/ai_startup.c:151-217`
- **证据**：path = model_path + name + ".bin"（name 未过滤 `../`，:151-168）；
  stat 取 size（:180-193）与 kernel_read_file_from_path（:198）间文件可变（放大截断为部分模型/
  缩小短读已拒绝）。CAP_SYS_ADMIN 门槛 + AIKWMDL magic/维度全量校验（ai_model_mlp.c:133-170）
  兜底。root 本可读任意文件，无提权增量。
- **可否 overlay 层修**：AIKernel 层修（name 白名单 `[A-Za-z0-9._-]`，拒绝 `/`、`..`）。

#### K1B-26 [Low] NMI 上下文遥测生产者 vs ai_telemetry_exit() vfree 的 UAF 残留窗口（已文档化）

- **位置**：`AIKernel/core/ai_telemetry.c:474`（注释自述"W58 已知残留：NMI 生产者不可被
  IRQ/IPI 屏蔽，本屏障不覆盖"）+ `:545-556`（local_irq_save 不能挡 NMI）。
- **影响**：仅 ai_telemetry_exit 路径（KUnit destroy/运行期 destroy）与 NMI 埋点同时发生才有窗口；
  生产运行期 exit 不被调用。属已知设计残留，如实登记。
- **可否 overlay 层修**：AIKernel 层修（NMI 埋点改 per-CPU 便签+排空线程搬运，成本高；或接受残留）。

### Info

| ID | 位置 | 一句话 | 可修层 |
|---|---|---|---|
| K1B-07 | ai_mm.c:321-323 | mm.reclaim_prio 注册 default=60，但映射的 vfs_cache_pressure 内核默认 100（default_val 仅显示用、rollback 走快照 pre 值，无行为 bug；口径误导） | AIKernel（文档/default 改 100） |
| K1B-08 | fs/dcache.c:92-98 | ai_vfs_cache_pressure_set 值域 [0,100] 窄于上游 sysctl（0..INT_MAX），保守方向（只能降压不能升压） | overlay（如需扩域） |
| K1B-09 | mm/oom_kill.c:259-265 | note_effect 上报的"旧值"= points_new−delta，钳位（max_t→1）时与真实旧值不符（仅 stats 展示） | overlay |
| K1B-11 | ai_lsm.c:1563-1597 | rules 读口 effective（rule_lock）与 staged（batch_lock）两把锁顺序获取，非同一瞬间联合快照（纯观测面） | AIKernel |
| K1B-12 | ai_lsm.c:1320-1357 | commit 先换规则表后应用任务标签：短暂窗口内 label 规则已生效而标签未贴（注释已声明 best-effort） | AIKernel（文档化足够） |
| K1B-15 | ai_netlink.c:327 | SENSE 应答 unicast 直接用 `ai_nl_sock`（未按 w63 sock_get 模式取引用；输入路径持 socket 引用，实际安全，仅与注释声明不一致） | AIKernel |
| K1B-16 | ai_netlink.c:214-224 | SENSE `req->reserved` 未校验必须为 0（REG 侧有校验：:416-417）——前向兼容性弱化 | AIKernel |
| K1B-22 | ai_cgroup.c:34-36,184-203 | 三个限制参数 0 的语义不一致（max_inferences 0=禁止/U64_MAX=不限；max_tops/mem_limit_mb 0=不限）；inference_enter 的 check-then-inc 非原子可轻微超限；max_tops/mem_limit_mb 未强制（注释已如实声明） | AIKernel |
| K1B-27 | ai_telemetry.c:758-793 | reset 与生产者竞态仅为丢数据（head/tail 重置为 0 后一致性保持），无损坏 | 记录即可 |
| K1B-29 | AIKernel/core/Makefile | ai_proc*.o 六文件挂 `obj-$(CONFIG_AIKERNEL)`（总开关）而注释称"按 RUNTIME/TELEMETRY 条件编译"（实际靠文件内 #ifdef，行为正确、注释误导） | AIKernel（注释） |
| K1B-30 | uapi/linux/netlink.h:32 与 uapi/linux/ai_netlink.h:24 | NETLINK_AI=31 双处定义，靠约定一致（若漂移无编译期断言） | overlay（加 #ifndef 或 BUILD_BUG） |
| K1B-31 | include 拓扑（K1B-01 附带） | vmscan.c/huge_memory.c 同文件混用两种深度写法；MANIFEST README 口径 168 vs 实际 169（R2 已知，复核属实） | 仓库卫生 |
| K1B-32 | ai_runtime.c:757-758 | chat 的 ops->infer 返回 latency 被 `ktime_get_ns()-t0` 覆盖（模型自报延迟恒被外层测量替换，观测语义缩小） | AIKernel |

---

## 2. 验证结论（审过且无问题的项，含证据锚点）

### P1 门控零影响声明——**成立**（逻辑层）

| 挂点 | 关闸证据 | 开闸数学复核 |
|---|---|---|
| OOM badness（mm/oom_kill.c:249-268） | `bias=ai_decision_query(...)`→`if (bias)` 全跳过；master 关=一次 READ_ONCE 返回 0（ai_decision.c:140-141） | `points += bias*(totalpages/1000)` 与上游 `adj *= totalpages/1000` 同式；`max_t(long, points+delta, 1)` 保非负；±200→oom_score 同量纲 ✓ |
| vruntime（fair.c:5315-5350 place_entity） | `pct=0` → `if (pct)` 跳过（avg_vruntime 也不调） | delta=±\|pct\|‰·\|v−V\|，单步 \|1.1(v−V)\| 不跨 V；vruntime/deadline 同步平移保 EEVDF 关系；mag*100 溢出需 \|v−V\|>9.2e16ns（上游 lag 钳制下不可达）✓ |
| 唤醒抢占（fair.c:9017-9033） | query≤0 跳过 | `cancel_protect_slice(se)` 到达点 se 非空（上游 :8984 已解引用 se->slice）；仅取消片保护不越权 ✓ |
| readahead（mm/readahead.c:238-241 → ai_mm.c:196-226） | shift=0 原样返回 | ×2 有 `nr_to_read <= ULONG_MAX>>1` 防溢出；÷2 下限 1 页 ✓ |
| reclaim priority（mm/vmscan.c:5886-5900） | prio_bias=0 → get_scan_count 原参 + 同值写回 | `clamp(saved_prio±1, 1, DEF_PRIORITY)`，调用后即刻还原 saved_prio，作用域仅 get_scan_count ✓（"每档约 10%"注释与实际 2× 扫描量不符，口径小误） |

- 编译闸：四处埋点分别 `#ifdef CONFIG_AIKERNEL_MM/SCHED` 整块剔除 ✓；`ai_decision.h:147-178`
  n 配置 stub 完整 ✓。7 访问器（ai_accessors.h）CONFIG 关=static inline -ENOTSUPP ✓；
  第 8 个 THP 访问器（huge_memory.c:82-107）同模式 ✓。
- 宿主访问器逐个复核：base_slice [0.1ms,100ms] 边界与上游 sysctl 量级一致（fair.c:14194-14208）；
  swappiness clamp(val,0,MAX_SWAPPINESS)（vmscan.c:224-229）；cache_pressure READ/WRITE_ONCE ✓。

### P2 B-117——**实现质量高**，以下要点全部验证通过

- 批次原子性：单写者认领（EBUSY）+ 毒化（任一行非法→clear staged+poisoned，commit 拒绝，
  需重新 clear）ai_lsm.c:1209-1238,1309-1313 ✓
- 解析边界：严格十进制 u32（拒溢出/0x/±）:1156-1171；path 必须 `/` 开头且 <64B:1409；
  label 1..255、pid 1..2^31-1:1428,1447-1451；op 白名单 7 操作+别名:1123-1142；
  行格式 3/4 段严格数量校验（多段即毒化）:1407,1446-1483 ✓
- 64 槽 `-ENOSPC` 不截断（stage_rule/stage_label 均 `>= AI_LSM_RULE_MAX` 即拒）:1263-1264,1289-1290 ✓；
  单次 >16KB `-E2BIG`:1502-1503 ✓
- 写写并发：`ai_lsm_batch_lock` mutex 全程持有 :1513-1530 ✓；读侧一致性：rule_lock 内整表
  memcpy 快照（hook 同锁，无撕裂读）:1563-1565 ✓；commit 换表与 hook 匹配共用 ai_lsm_rule_lock，
  **匹配语义零改动声明属实**（ai_lsm_rule_lookup/:348-373 未被 B-117 修改消费路径）✓
- 双闸：mode 0600（:1737）+ open 时 `capable(CAP_SYS_ADMIN)`（:1694，init_user_ns 语义，
  userns-root 不通过）✓；-ENODEV 总闸（write 侧 :1496-1497；读侧 state: disabled :1547-1551）✓
- fd 生命周期：release 时锁内复核 owner 后释放（:1703-1718），commit 后 owner 已释放不重复 ✓

### P3 NETLINK_AI——通过项

- nlmsg 长度：SENSE/ACT/REG 均先 `nlmsg_len < sizeof(req)` 拒（:214,354,407）；
  ACT v1/v2 兼容判定（≥88 接受、≥112 才读 param、param 强制 NUL）:338-380 ✓
- 属性面无 nla 嵌套解析（定长载荷，无变长属性遍历）；用户缓冲仅 write 侧
  proc 口有 copy_from_user（B-117 已审），netlink 路径内核代收 ✓
- CAP 位置：ACT/REG 在语义解析**之前** capable（:358,413）——无解析侧信息泄漏 ✓；
  ACT 值域（domain≤PROC、confidence≤100）:360-361 ✓
- REG 订阅表：portid-only + URELEASE notifier 清死槽（w63）:126-160 + 发送失败惰性摘除
  :496-497——**无 UAF 面**（不持 socket 引用）✓；sock 取放引用模式（w63）:50-67 ✓；
  exit 先摘 notifier 再 release :603-610 ✓

### P5 通过项

- **ai_runtime 模型生命周期**：LOADING 入册→ops->load 锁外→LOADED 发布；读者只见 LOADED；
  refcount+completion+RCU 释放段配对（ai_model_put:173-179 / finish_unload:230-245）；
  回调 SRCU 快照与 unregister synchronize 配对（:774-782, 836-837）；destroy 逐模型退册。
  **未发现 UAF 窗口**。
- **ai_telemetry ring**：单写者（w58 local_irq_save 全覆盖）+ per-CPU 读者 mutex（w58）+
  tail cmpxchg（CRITICAL 驱逐兼容）+ w24 坏头/回绕三重防御（:178-187, 209-214, 330-345）+
  w63 退出屏障（on_each_cpu + read_lock 逐 CPU 屏障）:466-482——审读一致，设计自洽。
- **MLP 模型解析**：magic/层数(≤8)/维度(1..1024)/act(0/1)/逐层长度逐项校验
  （ai_model_mlp.c:133-170），权重上限 AI_STARTUP_MAX_MODEL_SIZE 限制分配。
- **决策 ring 4096**：mask 索引回绕（power-of-2）+ outcome 回写持同锁定位（缓存 64 槽+线性兜底，
  缓存命中后按 decision_id 复核防串槽）ai_policy.c:373-404 ✓。
- **ai_policy_execute**：handler 全部在 mutex（可睡眠上下文）内执行；match 排序的"全同优先级
  跳过排序"快路径的中间项复查逻辑正确（:261-275）；`pr_info_ratelimited` 防刷屏 ✓。
- **ai_causal CSV 导出**：`!in_atomic() && !irqs_disabled()` 守卫 + 导出锁 + 无隐式 mkdir +
  日期字段内部计算无注入面（ai_causal.c:121-146,194-211）✓。

### P6 通过项

- `AIKernel/Kconfig` 21 处 `default n` ✓；顶层 `core-y += AIKernel/` 无条件但目录内全部
  `obj-$(CONFIG_*)` 门控（AIKernel/Makefile 全读）——**无「CONFIG 关但代码仍编译」的 obj-y 漏网**。
- `include/linux/lsm_count.h`（B-097）：`#if IS_ENABLED(CONFIG_AIKERNEL_SECURITY)` 条件补 1 槽，
  关闭时与原生一致 ✓。
- UAPI `struct ai_nl_act` 布局：offset data=24/88(=88B v1)/112(v2) 自然对齐自洽，
  `AI_NL_ACT_V1_LEN=sizeof-24` 定义位于结构体后 ✓；v1/v2 长度兼容判定与 uapi 注释一致。

---

## 3. 覆盖矩阵（审了多少报多少）

| 优先级 | 已审文件（本地精读，与 L1 md5 对齐） | 精读行数 | 发现数 |
|---|---|---|---|
| P0 | K1-DESIGN §1 / K1-SURVEY §1§2 / ARCHITECTURE.md 全文 | 1,432 | 0 |
| P1 | ai_accessors.h 全文；mm/oom_kill.c、mm/vmscan.c、mm/readahead.c、kernel/sched/fair.c（5 挂点块+访问器）、kernel/sys.c、mm/backing-dev.c、fs/dcache.c 埋点段；ai_decision.c/.h 全文；ai_mm.c 全文；ai_control.c 全文；ai_sched.c pick/lb hook 段 | ~2,700 | 9（K1B-01..09）+ 拓扑全量扫描 152 .c |
| P2 | ai_lsm.c **全文 1,862**；ai_lsm.h 常量段；ai_lsm_telemetry.c/ai_audit.c 调用方段 | ~2,100 | 3（K1B-10..12） |
| P3 | ai_netlink.c **全文 617**；uapi ai_netlink.h 全文 127；uapi netlink.h 相关行 | ~800 | 4（K1B-13..16） |
| P4 | ai_sysfs.c **全文 792**；ai_procfs.c **全文 551**；ai_sched_procfs.c **全文 189**；ai_cgroup.c **全文 240**；（ai_control.c 见 P1） | ~1,770 | 6（K1B-17..22） |
| P5 | ai_runtime.c **全文 841**；ai_policy.c **全文 565**；ai_policy_safety.c **全文 252**；ai_telemetry.c 1-1006（drain 尾段略读，~86%）；ai_proc.c **全文 296**；ai_startup.c **全文 253**；ai_causal.c 定向 ~150/238；ai_model_mlp.c 定向 ~100/377；ai_proc_sampler.c grep 级；指针泄漏面 grep（%p 全库 0 命中） | ~3,460 | 6（K1B-23..27+32） |
| P6 | AIKernel/Kconfig（21 default）；AIKernel{,/core}/Makefile 全文；顶层 Makefile/Kconfig 相关行；cgroup_subsys.h（L1 实查）；lsm_count.h；uapi 双头 | ~300 | 3（K1B-28..30）+ R2 复核（K1B-31） |

**合计精读 ~13,000 行**（含 6 个全文大件：ai_lsm.c / ai_netlink.c / ai_sysfs.c / ai_runtime.c / ai_policy.c / ai_procfs.c）。

### 未覆盖面（如实列出）

- `AIKernel/core/ai_proc_input.c(555) / ai_proc_syscall.c(238) / ai_proc_telemetry.c(494) /
  ai_proc_user.c(203) / ai_proc_sampler.c(466)` 仅 grep 级/采样级（B 轨发射器，模式与已审的
  sample_take→payload→emit_direct 一致，但逐文件边界未精读）。
- 子域遥测/钩子文件未逐行精读：`io/(1,663) net/ai_net.c(760)+ai_net_scan+ai_net_telemetry+ai_tcp_cca(1,014)
  power/(1,174) vfs/(1,982) interrupt/(518) lock/(484) time/(362) virt/(524) bpf/(1,056)
  security/ai_lsm_telemetry.c(394)+ai_audit.c(310) mm/ai_mm_telemetry_*(746)+ai_zone`——
  决策面（第 1 层+A 轨）已全覆盖，这些是 B 轨发射器面。
- `kernel-overlays` 其余 ~140 个遥测埋点文件未逐个审（P1 的 include 深度扫描覆盖了全部 152 .c 的
  结构维度；埋点语义按「1-3 行调用+采样门控」模式抽查）。
- `agent/ai/core/ai_core.c`（/proc/aikernel 文本页）、`test/`（KUnit 7 文件）、`ai_vfs/io/net`
  的 procfs/stats 只读节点细节。
- K2 处置建议的 A/B 验证、K1c 动态验证不在本次范围。

---

## 4. 处置优先级建议（供 K2 分流）

1. **立即**（K1b 红旗）：K1B-23（回滚原子睡眠）——AIKernel 层小改，建议 K2 首批 A/B。
2. **高性价比**：K1B-17（infer 泄漏，4 行 goto）、K1B-02（同值跳过 F_EVENT 化）、
   K1B-01/K1B-31（include 深度统一，纯文本）、K1B-28（MANIFEST 补 cgroup_subsys.h，
   K1a 对账前必须做）。
3. **设计决策类**（需主会话拍板）：K1B-13（SENSE/telemetry 权限档位——出厂单用户可接受，
   多用户形态必须加闸）、K1B-26（NMI 残留窗口——接受并文档化 vs 改造）。
4. **低危记录**：其余 Low/Info 逐条排入 K2 待办即可。

> 指标声明：本报告全部结论均有 file:line 证据链；未覆盖面如 §3 所列，不虚报覆盖率。

---

## §4 K1CD-REPORT.md（2026-11-04 · 原件全文逐字收录）

# K1c+K1d 报告：动态压测（KASAN/qemu/fuzz-lite/KUnit）+ 长稳 soak

> 2026-11-04 · K1c+K1d 实现智能体（14:20 起接续智能体续完：宿主重启中断后的 soak 段2、C2/C4 take-2、证据复核与成册）· 依据 K1-DESIGN §0 D1/D3/D5、K1-SURVEY §5.2/§6/§4.2
> 红线遵守：#62 树（`~/linux-6.18.39`）全程只读、零增量构建（KASAN 在独立 pristine 树 `~/linux-k1c` + 独立 `O=~/aik-k1a/kasan-build`）；破坏性只在 qemu；未碰 ⟨ADDR-1⟩；未 git commit；密钥零落盘
> 证据目录：L1 `~/aik-k1a/`（soak.jsonl、matrix/ 全部串口日志与产物、bzImage/System.map/vmlinux.kasan、f1-core-ctx.txt）；宿主脚本 `work/refactor/k1cd-scripts/`（前任）+ `work/refactor/scripts/`（接续棒：soak_seg2.py / proc2_attach.py / k1c_matrix.py 修订版）

---

## 0. 执行摘要

- **抓到 2 条 High 级动态实锤**（静态审计 K1b 30 条之外的新发现，均带 KASAN/DEBUG_ATOMIC_SLEEP 活体 dmesg + 指令级定位）：
  - **K1c-F1（High）**：AIKernel sched overlay 在 `context_switch()` 返回后读 outgoing task_struct → **slab use-after-free**（读 `prev->prio`，task_struct+0x6c，RCU 已释放对象）。**14 次引导 12 次命中**（kunit 2/2、fuzz 2/2、proc 3/3、c4 2/2、slub 3/5——两次 slub 引导跨过触发窗未发，如实计）——与 KUnit、systemd、负载形态无关，引导期任务退出窗口即高概率触发（ts 47.6-108.6s；kworker/kthreadd/ksoftirqd/journald/**ai_proc_sense（压测自身任务）** 各 Context 都抓到过）。#62 生产内核同构存在，无 KASAN 时静默读已释放内存。
  - **K1c-F2（High）**：AIKernel security 遥测 seccomp 钩子 `ai_telemetry_seccomp_filter()` 用 **GFP_KERNEL kmalloc 在原子上下文**（do_seccomp 持 sighand 自旋锁 + 关中断）。三次 systemd 引导各喷 **8-11 发**（合计 **27 发**，106-208s，journald/md-udevd/networkd 等带 SystemCallFilter 的服务装过滤器各一发）`BUG: sleeping function called from invalid context`。#62（未开 DEBUG_ATOMIC_SLEEP）静默潜伏，内存压力下有死锁风险。
- **干净面（如实）**：netlink 31 解析面 22,000 畸形帧（22 形态）零 KASAN/WARN/Oops；slub_debug=FZP 6,600 帧零独立发现；KUnit **7 套件 57/57 全过**（两引导各跑一遍，D5 首次进冒烟，装好的 #62 默认 `kunit.enable=0` 实证）；/proc/ai 面 /sense ×1000 全 200（take-1/take-2 各一遍）、LSM rules 七形态全部按 B-117 规格拒绝/接受（两 take 判定一致）。
- **K1b-23（High）活体验证结论**：回滚路径带真实 sched.affinity 快照执行 `rollback all`（rc=0）**未**触发 sleeping-in-atomic——根因：#62 config `CPUMASK_OFFSTACK` 未启用，`zalloc_cpumask_var()` 是无分配的栈数组包装，**K1b-23 的具体触发点在 #62 的 config 下不存在**（config 依赖确认，非「没测到」）；但同类违规（GFP_KERNEL in atomic）由 F2 活体坐实，K1b-23 的结构性担忧（restore 回调在 `spin_lock_irqsave` 临界区内执行任意 apply）依然成立。
- **K1d soak**：qemu 盘启 #62 轻载长稳，**两段拼接（宿主重启中断 14:11-14:31，如实标注）：10:12-14:11 + 14:31-17:12，采样覆盖 22,119s=6.14h（≥6h 达标），294/294 tick 全好，零重启、零崩溃、无新增内核错误**（详见 §1.1；段2 dmesg 基线随新引导重置）；历史段 stability.jsonl 2,417 好样本 / 8.08 天零重启复核入账。
- 附带产出：**发现 #62 树又有 2 处 overlays 清单外的树外编辑**（samples/Kconfig:327、samples/Makefile:48-50，连同 K1a 的 cgroup_subsys.h 共 3 处——重建保真度缺口 +1）。

---

## 1. K1d 长稳

### 1.1 本轮：qemu 盘启 #62 soak（aik-qemu62）——两段拼接（宿主重启中断，如实）

- 配置：`-accel tcg -m 2048 -smp 1`，装好的 alpha15 盘（disk.qcow2）+ overlay（写只落 overlay）；GRUB 引导 #62（两段串口 banner 同一内核：`6.18.39 … #62 SMP PREEMPT_DYNAMIC`，bzImage md5 `a667e916…`）。
- 采样：宿主侧驱动经串口每 60s 一 tick（guest 端 `/tmp/soak.sh`，tmpfs 内容段2 重投），字段对齐历史 stability.jsonl + AI 扩展（AISTAT_MD5/AILINES，每 5 tick 附 /proc/ai/status 全文、decision/stats、telemetry 行数）。落 `~/aik-k1a/soak.jsonl`。
- **中断事故（如实）**：宿主 14:11 挂起 L1 → 14:15 全新引导，soak qemu 被 systemd SIGHUP。段1 数据完好；**段2 = 同一 soak.qcow2 overlay 续跑（ext4 journal 回放后全新引导，dmesg 基线随新引导重置——两段 DMESG 不可跨段累加比较）**，tick 号续 150 起、行带 SEG=2。

| 指标 | 段1（10:12:07→14:11:36） | 段2（14:31:16→17:12:09） | 合计 |
|---|---|---|---|
| 窗口 | 14,369s ≈ 3.99h（boot 638s 到 bash） | 9,653s ≈ 2.68h（boot 942s，含 900s onboarding 等待超时） | **6.67h** |
| 有效 tick | **149/149 全好**（10:27:00→14:11:36） | **145/145 全好**（14:47:05→17:11:08） | **294/294** |
| 采样覆盖 | 13,476s | 8,643s | **22,119s = 6.14h ≥ 6h 达标** |
| collector 错误 | 0（10:22-10:25 采样器修复前 4 条，均在 tick 流外） | 0 | 0（tick 窗内） |
| UP | 881→9,767s 单调 | 936→9,581s 单调 | **零重启、零崩溃** |
| DMESG（BUG/Oops/panic/WARN grep） | max=1（基线=softdog init 行 `soft_panic=0` 子串假阳性） | max=1（同基线） | 无新增内核错误 |
| SERV | active,active,active 149/149 | 145/145 | 全绿 |
| LISTEN / NPROC / AILINES | 8 / 80-83 / 22 | 8 / 81-84 / 22 | 恒定 |
| RSS（aik 系进程） | 13,388-15,096KB | 13,560-16,088KB | 轻载正常波动，无单调增长 |
| guest 内存 used | 77.4-80.5MB | 72.4-74.6MB | 无泄漏迹象（DISK 恒 13%） |
| AISTAT_MD5 | 149/149 tick 唯一 | 145/145 唯一 | /proc/ai/status 内嵌计数活着 |

- AIKernel 面活体证据（口径修正，如实）：SOAKAI 每 5 tick 全文首末同构（runtime_state=2、telemetry_ring 1CPU×256KB、drainer period_ms=10 active=1、decide v1 在线）；telemetry 读数 6-74 行变动（drainer 活）；**decision/stats 可见 hook（oom_badness/sched_vruntime/sched_wakeup/readahead，400B 截断）queries 全程=0**——轻载无决策路径触发，符合预期（「queries 缓增」是 proc 压测引导下的行为，不属于 soak）。
- FAILED=1 为 systemctl「0 loaded units listed」提示行计数假阳性（实际零失败单元）；v1 采样器 ANSI 解析 bug（10:22-10:26）已修，段1 有效 tick 全部来自修复后的 resume 采样器。

### 1.2 历史段（stability.jsonl，soak_report.py + 自写脚本复核）

- 总行数随时间缓增（.138 采集器仍在活跃记错误行）：前任 12:33 口径 3,433 行 = **2,417 好样本** + 1,016 错误行；接续棒 15:20 复核 3,461 行 = **2,417 好（恒定：.138 失联后无新好样本）** + 1,044 错误行。好样本窗口 2026-10-20 13:10 → 10-31 13:33（`No route to host` 失联期错误行——只读发现，未碰）。
- 最长连续零重启 **8.08 天**（最后好样本 UP=698,067s）；末窗 DMESG=0。
- 17 个 DMESG≠0 样本集中在两次开机事件附近（UP<1,200s 与 UP≈10,493s 两簇，DMESG=10~20），稳态窗口全部为 0——与「开机噪声、稳态干净」一致。
- soak_report.py 原版 verdict=REVIEW（把采集错误行计入窗口所致）；好样本口径下历史结论与既往一致。

---

## 2. K1c qemu 压测矩阵（KASAN 内核）

### 2.1 压测内核（口径与偏差，如实）

| 项 | 值 | 说明 |
|---|---|---|
| 源 | pristine tar.xz 重解 + overlays(169 verified) + AIKernel/ + agent/ + 3 处树外编辑拷自 #62 | `~/linux-k1c`（#62 树零接触） |
| O= | `~/aik-k1a/kasan-build`（独立，flock 构建 7 分钟，rc=0） | 全量 3,459 obj（#62 同族 3,632；7 分钟系该精简 config + 8 核，survey 2-4h 估值为 Ubuntu 胖 config 口径） |
| KASAN | **y（generic）+ OUTLINE=y + VMALLOC=y** | VMALLOC 为覆盖 AIKernel MLP 模型 vzalloc 缓冲 |
| lockdep | **PROVE_LOCKING=y**（全家 DEBUG_* 锁项） | 与 DEBUG_ATOMIC_SLEEP=y 同开 |
| **偏差 1** | **DEBUG_INFO_REDUCED=y**（磁盘预算）→ BTF 关 → **SCHED_CLASS_EXT 关**（BTF 依赖完整 DWARF，二选一） | sched/ext.c 的 AI 钩子未编入压测内核（覆盖缺口，如实）；vmcore 无 addr2line 全量行号（REDUCED 仍够：F1 定位到行） |
| 偏差 2 | VMAP_STACK 保持（KASAN_VMALLOC=y 满足依赖） | — |
| SLUB_DEBUG_ON | 保持 n（按任务书） | 运行时 slub_debug=FZP 单独一跑 |
| AI 面 | 照 #62 全开（AIKERNEL=y 全家） | 压的就是 AI 面 |
| 产物 | `bzImage.kasan` 27,493,376B md5 `9a688c6438f7f469c4389abf6003110c`；`System.map.kasan` md5 `4e2f453267138f9d8ad0be8c21788db4`；vmlinux 留档 | System.map 含 665 AI 符号 / 159 lockdep 符号 |

### 2.2 C1：KUnit KTAP（D5 首次进冒烟）

- 引导参数 `kunit.enable=1`（KASAN 内核，init=/bin/sh）；KTAP 全量已收（`matrix/kunit-serial.log`、KTAP 摘要行）。
- **7 套件 57/57 全过，0 fail 0 skip**：ai_runtime 10、ai_telemetry 12、ai_policy 8、ai_control 13、ai_decision 9、ai_causal 2、ai_netlink 3。
- 对照实证：装好的 #62 系统 grub 默认引导打 `kunit: disabled`（cmdline 带 kunit.enable=0）——**KUnit 覆盖此前从未进 qsmoke 主线**，本条为 D5 首次（现状与 survey §4.2 一致）。
- 注：KUnit 全过 ≠ 内核干净——F1 与测试断言正交（kworker 调度路径），57/57 的同一次引导里 UAF 照发（见 §3-F1）。

### 2.3 C2：/proc/ai 面压测（proc 阶段，全 systemd 引导）

> 口径说明：take-1（11:55）宿主侧驱动在串口推 nlact 二进制时与 systemd 控制台互扰、判作废但数据仍可读；**take-2（14:30-14:46，干净引导）以 tools.vfat 第二盘 /dev/vdb 注入工具（零串口推二进制）完整重跑，全部指标与 take-1 对上**——下表以 take-2 为主、take-1 括注。

| 项 | 结果 |
|---|---|
| aikernel-api `/sense?what=status&limit=1500` ×1000 | **1000/1000 HTTP 200**，take-2 用时 **484s**（take-1 725s；≈0.5-0.7s/次，KASAN+TCG 口径） |
| /sense 其余 what（telemetry/decisions/control/latency/hitrate/chains） | 全 200（两 take 一致） |
| curl :8000/health（aikd）、:8091/api/health（aik-desktop）、:8761/health | 200 / 200 / 200 |
| /tools 工具名计数 | 230（与出厂一致，两 take 一致） |
| apic POST /act（Bearer+confirm） | **401 ×5 参数**（两 take 一致；token 取自 /root/.aikernel/model.toml——GET 可用 POST 拒绝，apic 侧 401 语义待查，如实记录，不猜） |
| netlink ACT v2 合法帧（nlact，root，tools.vfat 注入） | 域扫 0-11：**domain=2（mm.swappiness 所在域）executed=1 hit=1**，其余域 executed=0（参数不在该域，符合注册表语义） |
| sysfs policy/think | rc=0 |
| decision/stats | 挂点全活：sched_vruntime queries 530（take-1 184）、oom_badness 7/6 injected/effects 等 |
| /proc/ai/status 行数 | KASAN 压测内核 **17 行** vs #62 生产 **22 行**（差 5 行与 SCHED_CLASS_EXT 关闭的覆盖缺口方向一致，如实记） |

**LSM /proc/ai/lsm/rules 七形态（B-117 规格，两 take 判定完全一致）**：

| 形态 | 结果 | 判定 |
|---|---|---|
| 合法批次 clear+path+pid+commit | rc=0；读口 effective 2/64 path=1 pid=1 commits=1，规则原文回读一致 | ✓ |
| 非法行（bogus line） | 整批拒 rc=1，shell 观测 errno=EIO（`printf: I/O error`，两 take 同）——B-117「整批拒」语义成立；errno 文案与规格的对应留 K2 用直接 write(2) 复核 | ✓ |
| 相对路径 path | rc=1（EIO 同上） | ✓ |
| 64 槽灌满+commit | rc=0；读口 64/64 | ✓ |
| 65 条 | rc=1 不截断（EIO 同上；rejected 计数累计 6） | ✓ |
| >16KB（17,000B 'A' 行） | 写入被拒 rc=1，观测 EINVAL（`tr: write error: Invalid argument`）——管线经 tr 以 4KB 块写、先撞坏行/行未闭合检查；**单次 write(2)>16384 的 E2BIG 语义未单独复现，留 K2 精确复核** | 部分✓ |
| clear+行、无 commit 后关闭 | staged 丢弃，effective 不变（STATE2 佐证） | ✓ |

### 2.4 C3：netlink fuzz-lite + slub_debug

- fuzzer：L1 上静态编译的 22 形态畸形帧发生器（`k1cd-scripts/nlfuzz.c`，909KB；截断/超长谎报 nlmsg_len/错型 0·15·19·0x4141/域越界 99/confidence 101/param 无 NUL/REG flags 0xFFFFFFFF/reserved≠0/双头嵌套/1.5KB 垃圾帧/无 NLM_F_REQUEST 等），**只打解析面**，帧间 1ms。
- **fuzz 阶段（init=/bin/sh，root 全深度解析）：22,000 帧，send_err=0，回包 19,000；KASAN/WARN/Oops 零命中**——netlink 31 解析面在 fuzz-lite 深度下干净（dmesg 唯一可疑行是本引导自身的 F1 复现，与 fuzz 帧无关；另有一次串口推二进制的作废重试，未计入）。
- **slub 阶段（boot 参数 slub_debug=FZP）：6,600 帧同样零独立发现**；F1 复现时的 KASAN shadow dump（`fb fb fb…` freed 标记）佐证 F1 读的是已释放 slab 对象。

### 2.5 C4：回滚路径活体验证（K1b-23，定向引导 init=/bin/sh + -smp 2）

- 触发链（源码级确认）：ACT(param=sched.affinity, data[0]=pid, data[1]=cpu) → policy handler 快照保存 → `/sys/kernel/ai/policy/rollback` 写 "all" → `ai_policy_safety_rollback_all(ai_control_restore_value)` 在 `spin_lock_irqsave(&ai_safety_lock)` 临界区内逐条 restore（ai_policy_safety.c:174-196，K1b-23 原文）。
- 活体执行（take-2，14:53-15:04，修好计数行后的干净证据；take-1 同判定但计数行因引号 bug 为空）：
  - `nlact sched.affinity 1 1 1` → **dmesg `AIKernel: policy act 'sched.affinity' domain=1 … executed=1`（快照已建）+ ACK executed=1 hit=1**；`nlact sched.nice 1 1 5` 同 executed=1；/proc/ai/decisions 可见 2 条 decision（executed=1、conf=100、safety_clamped=0）；taskset 回读 pid1 affinity=0,1。
  - `echo all > /sys/kernel/ai/policy/rollback` → **`AIKernel: policy rollback 'all'`，rc=0**。
  - **计数行（take-2 直接证据）**：`base_bad=0`（回滚前 invalid context 计数）→ `pre_rb_bad=0` → **`post_rb_bad=0`**、`rb_bugcnt=1`（=本引导 69.98s 的 F1 KASAN 报告，与回滚无关）、**`rb_sleepcnt=0`**、`rb_kasancnt=1`（同 F1）——全量 dmesg pull 复核：invalid context=0、sleeping function=0。
  - DEBUG_ATOMIC_SLEEP=y 在场且同一内核对 F2 类违规照常报警（proc 引导 27 发），检测机制有效性已证。
- **结论：未触发 sleeping-in-atomic；根因=触发点不成立**：#62 与压测内核均未启用 `CPUMASK_OFFSTACK`，`zalloc_cpumask_var(GFP_KERNEL)`（ai_control.c:326）在此 config 下编译为**无分配**的栈内定长数组包装——K1b-23 描述的具体睡眠分配路径在 #62 config 下不存在（config 依赖确认）。结构性风险仍在：restore 回调仍在原子上下文执行任意 apply（若未来开 CPUMASK_OFFSTACK 或加入其他 GFP/睡眠操作即触发）；**同类违规的活体实锤见 F2**。

---

## 3. 发现清单（动态证据，逐条）

### K1c-F1（High · 14 次引导 12 次命中）
**AIKernel sched overlay 在 `context_switch()` 返回后读 outgoing task_struct——slab use-after-free**

- dmesg 原文（kunit/fuzz/slub/proc/c4 各引导同签名，其中一次）：
```
BUG: KASAN: slab-use-after-free in __schedule+0xaf0/0x1af0
Read of size 4 at addr ffff888004b9d610 by kworker/0:0/9   (Workqueue: mm_percpu_wq)
CPU: 0/1 … Tainted: G [N]=TEST 或 Not tainted …
Allocated by task 2: … kmem_cache_alloc_node … copy_process+0x2ac/0x3b40 ← kernel_thread ← kthreadd   (= task_struct)
Freed by task 0: … kmem_cache_free+0x12c/0x610 ← rcu_core ← handle_softirqs ← irq_exit…   (= RCU 延迟释放的 task_struct)
```
- 定位链（闭环）：System.map `__schedule=0xffffffff831c86f0` → `+0xaf0` → **addr2line = kernel/sched/core.c:7037** → `#ifdef CONFIG_AIKERNEL_SCHED` 的 context_switch 后遥测块；**objdump**：`mov 0x6c(%rbx)` + `__asan_load4` → **pahole：task_struct::prio @ +108 = 0x6c（int，4 字节）**——即 `sw.prev_prio = prev->prio;`（同块还读 prev->pid/comm）。
- 违规本质：上游调度核心约定 `context_switch()` 返回后 `prev` 可能已被 finish_task_switch 走 RCU 释放，不得再解引用；overlay 在此后读 prev 多个字段。
- 复现矩阵（per-boot 精确重切串口日志，接续棒复核口径）：**kunit 2/2 · fuzz 2/2 · slub 3/5（boot1/boot4 跨过触发窗未发，span 110.8s/155.3s 足够长=真未触发，如实计）· proc 3/3（take-1×2 + take-2 干净引导）· c4 2/2（take-1 + take-2）= 14 引导 12 中**；命中 ts 47.6-108.6s；触发窗口=任意任务退出时的上下文切换（kworker/kthreadd/ksoftirqd/journald/**ai_proc_sense/65（74.9s，take-2 的 /sense×1000 压测自身任务退出）**都抓到过）；slub 引导命中时 KASAN shadow dump 全 `fb`（freed 标记）佐证读的是已释放 slab 对象。
- 影响：#62 生产内核同构（overlay 源与 #62 零漂移，K1a 已证）；无 KASAN 时静默读已释放内存——遥测取垃圾值；若 slab 已复用则读到无关对象（信息面小但真实）。
- K2 建议：遥测块采集挪到 `context_switch()` 之前（或对 prev 先 `get_task_struct()`）；severity **High**（最热路径 UAF、确定性）。

### K1c-F2（High · 三次 systemd 引导合计 27 发：11+8+8）
**AIKernel security 遥测 seccomp 钩子在原子上下文 GFP_KERNEL 分配**

- dmesg 原文（三次全 systemd 引导的 proc 阶段串口：take-1 两引导 11+8 发、take-2 干净引导 8 发；92-208s，节选）：
```
BUG: sleeping function called from invalid context at include/linux/sched/mm.h:321
in_atomic(): 1, irqs_disabled(): 1, non_block: 0, pid: 228, name: (journald)
preempt_count: 1, expected: 0
CPU: 0 UID: 0 PID: 228 …
Call Trace:
 __might_resched+0x1d5/0x300
 __kmalloc_noprof+0x472/0x720
 ai_telemetry_seccomp_filter+0x53/0x170        ← AIKernel
 do_seccomp+0xc12/0x1210
 __x64_sys_seccomp / …
```
- 定位：`AIKernel/security/ai_lsm_telemetry.c:142` `p = kmalloc(emit_len, GFP_KERNEL);`（注释自证假设：「过滤器安装为进程上下文低频路径，允许一次性分配」——被实弹证伪：调用点 `kernel/seccomp.c:2053` 处于 do_seccomp 持锁关中断区）。每个 systemd 服务装 SystemCallFilter 各触发一发（journald/md-udevd/networkd 等；单引导 8-11 发，随当次引导装过滤器的服务数浮动）。
- 影响：#62 未开 DEBUG_ATOMIC_SLEEP → 静默；GFP_KERNEL 分配在持 sighand 类自旋锁时**真实可睡眠**——内存压力下死锁风险；`ai_telemetry_emit_direct` 同路径的 `kfree` 亦在原子上下文（free 侧可容忍）。
- K2 建议：改 GFP_ATOMIC 或预分配/无分配路径（栈上 chunk 拼接，遥测环本支持分段）；severity **High**。

### Info/低危观测（如实记录，不计缺陷）

1. **#62 树外编辑再 +2**（连同 K1a 的 cgroup_subsys.h 共 3 处不在 overlays 正典）：`samples/Kconfig:327`（`source "samples/ai/Kconfig"`）与 `samples/Makefile:48-50`（3 行 `obj-$(CONFIG_SAMPLE_AI_*) += ai/`）——pristine+overlays 重建会**静默丢 SAMPLE_AI 三个模块的 Kconfig/构建接线**（K1a Med-5 同族，条目数 +1，K2 应一并纳入 MANIFEST/apply 脚本）。
2. KUnit 在装机 grub 默认关（`kunit: disabled`）——D5 建议的 KUnit 冒烟需显式 `kunit.enable=1`（本报告已首次执行，57/57）。
3. apic POST /act 401（GET 同 token 可用）——apic 侧鉴权语义待查（不属内核面，转用户态守四）。
4. 观测口径备注：soak DMESG 计数基线=1（softdog `soft_panic=0` 子串假阳性）；guest `FAILED=1` 为 systemctl「0 loaded units listed」提示行计数假阳性（实际零失败单元）；KASAN 引导下 dmesg ring 有截断（19 条 console BUG vs dmesg 计数 9）——统计口径以串口全量日志为准。
5. 历史稳定性数据结论复核：2,417 好样本/8.08 天零重启/末窗 DMESG=0；17 个非零样本集中在两次开机事件附近。

---

## 4. K1b-23 活体验证结论（单列）

**未触发；触发点在 #62 config 下结构性不存在（非测试不到位）**：
- 活体完成「ACT 建 sched.affinity 快照（executed=1，dmesg 确认）→ rollback all（rc=0，dmesg 确认）」全链（take-1、take-2 各一遍，结论一致）；
- take-2 显式计数：回滚前后 `invalid context` 计数 0→0、`sleeping function` 全引导 0、`BUG:`/`KASAN` 各 1（均=69.98s 的 F1 报告，与回滚无关）；
- DEBUG_ATOMIC_SLEEP=y 且同内核对同类违规（F2，proc 引导 27 发）正常报警——检测机制在场有效；
- 不触发根因：`CONFIG_CPUMASK_OFFSTACK` 未启用 → `zalloc_cpumask_var(GFP_KERNEL)` 为无分配包装（#62 与 KASAN 内核 .config 双重确认）；
- K1b-23 的结构性主张（restore 回调于 `spin_lock_irqsave` 临界区执行）**成立且已由 F2 在另一钩子活体坐实同类违规**；建议 K2 处置时把 restore 回调移出临界区（或改 GFP_ATOMIC 语义约束）并补 `CPUMASK_OFFSTACK=y` 的 CI 变体。

---

## 5. 降级与偏差声明

- **未触发降级预案 D**（KFENCE+UBSAN 组合）：KASAN 全量构建在 REDUCED DWARF 口径下仅 2.4G、7 分钟完成，全程未触 8G 磁盘线（df 台账最低 12.9G avail），无需降级。
- 已声明偏差（§2.1 表）：DEBUG_INFO_REDUCED→BTF/sched_ext 关闭（唯一实质覆盖缺口：kernel/sched/ext.c 的 AI 钩子未受 KASAN 压测）；KASAN 构建本身即非 #62 位复现（口径=同源+同 config 基座+插桩差异）。
- **lockdep 覆盖窗口有限（如实）**：PROVE_LOCKING=y 生效于引导早期，但 F1（引导 ~50-108s）触发 taint 后内核自打 `Disabling lock debugging due to kernel taint`，此后 lockdep 关闭——本矩阵 lockdep 专属报告（锁序/ABBA）零条属预期；KASAN/DEBUG_ATOMIC_SLEEP 不受影响（F1/F2 均为其捕获）。
- **方法学备注（接续棒）**：串口推二进制不可靠（fuzz 作废重试 broken-pipe ×77、proc take-1 互扰两案实证）——工具注入正解=tools.vfat 第二盘 /dev/vdb；宿主侧驱动两处 bug（`'%s'%b'x' in s` 优先级 TypeError、`wait()` 全缓冲区 containment 会匹配 heredoc 回显）已修，C2 结论由干净 take-2 全量对上（详见 §2.3）；soak 因宿主重启中断为两段拼接（§1.1），段2 dmesg 基线随新引导重置。

## 6. 磁盘账（df -h / Avail）

| 时点 | Avail | 事件 |
|---|---|---|
| 基线 | 15G | 开工（K1a 终态） |
| 解包后 | 13G | linux-k1c 1.7G |
| 构建中最低 | 12.9G | df-ledger-k1c.log（watcher 2min 采样） |
| 构建完成 | 11G | kasan-build 2.4G（含 vmlinux 205MB） |
| 14:22 接续棒盘点 | 22G | 宿主重启后口径（+11G，推断=重启清空 tmpfs 占用所致，非本任务释放——如实标注） |
| 收工 15:15 | **26G** | 已删 linux-k1c + kasan-build（用后即删）；**留档**：bzImage.kasan（md5 `9a688c64…`）、System.map.kasan（`4e2f4532…`）、vmlinux.kasan（`a7e801af…`，F1 定位证据）、config-kasan(.pre)、kasan-build.log/rc、f1-core-ctx.txt（core.c:7020-7055 + ai_lsm_telemetry.c:125-165 摘档）、matrix/ 全部串口日志与产物、soak.jsonl |

## 7. 复现要点

```bash
# KASAN 构建（独立树+独立 O=，#62 零接触）
tar -xJf ~/linux-6.18.39.tar.xz -C ~/linux-k1c --strip-components=1
bash ~/aikernel-repo-alpha11/build/apply-overlays.sh ~/linux-k1c          # 169 verified
cp -a ~/aikernel-repo-alpha11/{AIKernel,agent} ~/linux-k1c/
cp ~/linux-6.18.39/include/linux/cgroup_subsys.h ~/linux-k1c/include/linux/   # 树外编辑#1
cp ~/linux-6.18.39/samples/{Kconfig,Makefile} ~/linux-k1c/samples/            # 树外编辑#2#3
cp ~/linux-6.18.39/.config ~/aik-k1a/config-kasan
for s in KASAN KASAN_GENERIC KASAN_OUTLINE KASAN_VMALLOC DEBUG_ATOMIC_SLEEP PROVE_LOCKING DEBUG_INFO_REDUCED; do
  scripts/config --file ~/aik-k1a/config-kasan -e CONFIG_$s; done
. ~/aik-k1a/buildenv.sh && make O=~/aik-k1a/kasan-build olddefconfig
flock /tmp/aik-build.lock make O=~/aik-k1a/kasan-build -j8 bzImage     # 7 min
# 矩阵（宿主侧驱动，串口协议=qsmoke 派生；k1c_matrix.py=前任版+接续棒两修：
#   ①print('%s'%b'..' in seg) 运算符优先级 TypeError（take-1/take-2 首跑崩因，加括号）
#   ②wait('MX SENSE1000 done') 会匹配 heredoc 回显（改 wait_re 带数字）；
#   ③c4 计数行 \"...\" 引号在 guest sh 碎裂（改单引号））
python3 -Bu k1c_matrix.py kunit|proc|fuzz|slub|c4   # tools.vfat 第二盘 /dev/vdb 注入 nlact/nlfuzz
# proc take-2 接管（驱动崩溃后 attach 到存活 qemu 的串口，零二进制串推）
python3 -Bu proc2_attach.py
# soak 段1 / 段2（宿主重启中断后续跑：既有 overlay 不重建，dmesg 基线随新引导重置）
python3 -Bu soak/soak_vm.py 22800        # 段1
python3 -Bu soak/soak_seg2.py 8700 150   # 段2（tick 号续 150 起，行带 SEG=2）
# F1 定位（接续棒独立复核过一遍；产物已留档 ~/aik-k1a/vmlinux.kasan）
addr2line -e ~/aik-k1a/vmlinux.kasan 0xffffffff831c91e0   # core.c:7037
objdump -d --start-address=0xffffffff831c91db --stop-address=0xffffffff831c91f8 ~/aik-k1a/vmlinux.kasan   # call __asan_load4 + mov 0x6c(%rbx),%eax
pahole -C task_struct ~/aik-k1a/vmlinux.kasan | grep prio   # +108=0x6c
grep -w __schedule ~/aik-k1a/System.map.kasan              # 0xffffffff831c86f0，+0xaf0=0xffffffff831c91e0
```

## 8. 收工自检（接续棒 17:25 回填）

- [x] soak ≥6h 达成：采样覆盖 22,119s=**6.14h**（294/294 tick 全好；两段拼接口径见 §1.1）
- [x] #62 树 bzImage md5 复核 = `a667e9160b23036a859ebc8a70aae62b`（15:10，与 soak_start 期望值一致；soak 两段均引导该内核的装机盘）
- [x] linux-k1c / kasan-build 删除（15:15，用后即删），bzImage.kasan / System.map.kasan / vmlinux.kasan / config-kasan / kasan-build.log / f1-core-ctx.txt 留档（md5 见 §6）
- [x] 磁盘回填终态 26G avail（≥13G 要求满足）
- [x] 不碰 .138（stability.jsonl 只读复核）/ 不 git commit / 密钥零落盘
- [x] C2/C4 take-2 完成：干净引导全指标与 take-1 对上；K1b-23 计数行背书（§2.5/§4）

---

## §5 KERNEL-AUDIT-REPORT.md（2026-11-04 · 原件全文逐字收录）

# KERNEL-AUDIT-REPORT（K1 成册）

> 2026-11-04 · AIKernel 全 C 重构 K 轨 K1 · 审计对象：内核 #62（`~/linux-6.18.39`，
> bzImage md5 `a667e9160b23036a859ebc8a70aae62b`，ISO alpha.15.0 同款）+ overlays 正典
> （`~/aikernel-repo-alpha11/kernel-overlays/`）
> 方法：静态精读（K1b，~13,000 行）+ 产物级位比对（K1a，三构建）+ 动态压测
> （K1c：KASAN/lockdep/fuzz-lite/KUnit）+ 长稳（K1d：6.14h qemu soak + 8.08 天历史）
> 子报告：`K1A-REPORT.md`（护城河）/ `K1B-REPORT.md`（30 条静态）/ `K1CD-REPORT.md`（动态+长稳）
> 红线遵守：#62 树全程只读（收工 md5 复核一致）；K1 只审计不改；破坏性只在 qemu

---

## 0. 一页结论

| 维度 | 结论 |
|---|---|
| **护城河（总闸关闭=上游一致）** | **严格位级口径不成立，但下界干净**：关闸镜像含 ~46B 确定性 AI 字节（UAPI 无 CONFIG 闸且结构上不可闸：bpf helper 名/ID、AI_MODEL map、NETLINK_AI=31）；**零 AI 机器码/符号/行为**（System.map 210206=210206 零漂移）。**元发现：本工具链连上游纯源自重建都不逐位**（pahole/BTF 非确定）。→ **K2 拍板项：口径改「语义等价 + 零可观测 AI 残留（UAPI 修复后）」** |
| **High 级发现** | **静态 1 条 + 动态 2 条 = 3 条**（详见 §2） |
| **中危** | 5 条（含正典完整性 2 条：include 拓扑、3 处树外编辑） |
| **干净面** | netlink 解析面 22,000 畸形帧零错；slub FZP 6,600 帧零独立发现；KUnit 7 套件 **57/57×2 引导**；/sense ×1000 全 200；LSM rules 七形态全按规格；**6.14h soak 294/294 tick 零重启零崩溃** + 历史 8.08 天零崩溃 |
| **正典保真度** | **3 处树内编辑在 overlays 清单外**（cgroup_subsys.h:72-74 `SUBSYS(ai)`、samples/Kconfig:327、samples/Makefile:48-50）——从正典重建会静默缺 ai cgroup 控制器与 samples；#62 树另有 177 个 .o 被 K1a objtool 写入标注节（严格复现前须重建） |

## 1. High 级发现（3 条，均我亲验或双复现）

| ID | 位置 | 问题 | 证据 | K2 建议 |
|---|---|---|---|---|
| **K1B-23**（静态） | `AIKernel/core/ai_policy_safety.c:174-196` → `ai_control.c:326` | 回滚路径在 `spin_lock_irqsave` 临界区内执行 restore 回调（任意 apply）；sched.affinity 分支含 `zalloc_cpumask_var(GFP_KERNEL)` | 代码亲读实锤；活体验证：#62 config（CPUMASK_OFFSTACK=n）下该分配退化为栈数组、未触发——**触发点 config 依赖，但「临界区内执行任意回调」的结构性风险成立**（F2 坐实同类违规真实发生） | restore 回调移出临界区（快照拷贝后解锁执行）或限制回调集为无睡眠操作 |
| **K1c-F1**（动态） | `kernel/sched/core.c:7037`（`CONFIG_AIKERNEL_SCHED` 遥测块） | **slab use-after-free**：`context_switch()` 返回后读 `prev->prio`（task_struct+0x6c）——prev 可能已被 finish_task_switch 后 RCU 释放 | KASAN dmesg 双签名；**14 引导 12 中**（kunit 2/2、fuzz 2/2、proc 3/3、c4 2/2、slub 3/5——2 次未中如实计）；指令级定位 `mov 0x6c(%rbx)`；Context 含 kworker/kthreadd/journald/ai_proc_sense；**#62 生产内核同构** | 遥测块挪到 context_switch() 之前采集（或 get_task_struct 先持引用）——overlay 层可修 |
| **K1c-F2**（动态） | `AIKernel/security/`（seccomp 钩子 `ai_telemetry_seccomp_filter()`） | **GFP_KERNEL 分配于原子上下文**（do_seccomp 持 sighand 自旋锁+关中断） | **3 引导 27 发** `BUG: sleeping function called from invalid context`（journald/md-udevd/networkd 装过滤器各一发）；#62 未开 DEBUG_ATOMIC_SLEEP 故静默潜伏 | 改 GFP_ATOMIC 或预分配 |

## 2. 中危与正典完整性（摘要，全表见 K1B-REPORT）

- **Med×5**：overlay include 深度上跳过头靠 -I 回退碰巧编译（重建脆弱）；`ai_control.c:186` 同值跳过对 TASK 参数跨 pid 失效；NETLINK SENSE 无凭据+遥测零脱敏（单用户形态 OK，多用户须加闸）；`model_infer` 4 条错误路径各泄漏 4KB；正典外 3 处编辑（见 §0）。
- **Low 11 / Info 13**：见子报告（含 mm/kasan/report.c active 标错、README 计数 168 vs 实 169 等）。

## 3. 干净面（负面结果同样是审计结论）

1. netlink 31 解析面：22 形态 ×22,000 畸形帧（截断/超长/错型/嵌套越界），root+CAP 全深度解析，**零 KASAN/WARN/Oops**。
2. /proc/ai 面：/sense ×1000（两 take 各一遍）全 200；lsm/rules 七形态（合法批次/坏行/相对路径/64 槽/16KB/-ENODEV/毒化回滚）判定与 B-117 规格一致。
3. KUnit：7 套件 57/57 ×2 引导（D5：首次纳入冒烟；装机 grub 默认 `kunit.enable=0` 实证）。
4. objtool：AIKernel 56/56 + overlay 119/119 **零真实告警**（B-117 记录加强验证）。
5. 静态正面锚点：5 决策挂点「关闸=原生」逻辑成立、开闸数学逐项无误；B-117 七项要点全过；runtime refcount+SRCU 无 UAF；Kconfig 21× default n 无 obj-y 漏网；`%p` 全库 0 命中。
6. 长稳：**soak 6.14h（294/294 tick，两段拼接如实标注：宿主重启中断 20min）零重启零崩溃无新增内核错误**；历史 stability.jsonl 2,417 好样本 8.08 天零崩溃（#59 时代；.138 已失联，新 soak 宿主=L1 qemu 已建立）。

## 4. K2 处置清单（逐项：动作/理由/回滚）

| # | 项 | 建议动作 | 优先 |
|---|---|---|---|
| 1 | K1c-F1 sched UAF | **修**（遥测前置采集）；A/B：修复前后 KASAN 引导复现对比；回滚=单 overlay 文件还原 | P0 |
| 2 | K1c-F2 seccomp GFP_KERNEL | **修**（GFP_ATOMIC/预分配）；A/B：DEBUG_ATOMIC_SLEEP 引导 27 发→0 | P0 |
| 3 | K1B-23 回滚临界区 | **修**（回调移出临界区）；A/B：lockdep 引导 | P1 |
| 4 | UAPI 残留 | **修或豁免二选一（需用户拍板口径）**：a) func_id_str 改 CONFIG 闸（AI helper 名不入表，ID 空间仍占——ABI 兼容性评估）；b) 豁免 UAPI 声明层，口径=「零 AI 机器码+零可调用面」（当前即满足）。护城河口径同步从「逐位一致」改为「语义等价+零可观测残留」 | P1·决策 |
| 5 | 正典外 3 处编辑 | **入正典**（overlays 补 3 文件+MANIFEST 重算） | P1 |
| 6 | Med（include 拓扑/TASK 同值/SENSE 凭据/model_infer 泄漏） | 逐项排期；多用户形态上线前 SENSE 必须加闸 | P2 |
| 7 | #62 树 177 .o 标注 | 下次内核构建前重建（严格复现保真） | P2 |
| 8 | Low/Info 13+11 条 | 随 K2 批量处置 | P3 |

## 5. 覆盖与限制（诚实声明）

- 未覆盖：B 轨发射器 10 子域 ~9,700 行仅模式级抽查（K1B §3）；sched_ext（ext.c overlay）未编入 KASAN 压测内核（DEBUG_INFO_REDUCED 连锁丢 BTF→SCHED_CLASS_EXT，K1CD config 口径）；ai_zone 专用内存区为骨架未深审；真机（非 qemu）端到端。
- soak 为轻载稳态（TCG 资源约束）；重载长稳留 K2/qemu 加压或真机。
- K1b-23 活体未触发系 config 依赖（CPUMASK_OFFSTACK=n），非「不存在」。

## 6. 事故登记

1. K1a objtool 批检写入 177 .o 标注节（边界干净：零源文件/零链接产物；清单 `~/aik-k1a/modified-in-62.txt`）——教训：**审计工具先验证副作用再批量跑**。
2. 宿主重启：L1（宿主 VMware VM）自动挂起/唤醒链路查明；接续棒对前任 3 处口径做了诚实修正（F1 计数/F2 计数/errno）——**接续时先复核前棒数字**已入方法册。

---

## §6 K1-LOG.md（2026-11-04 · 原件全文逐字收录）

# K1 执行日志（内核审计）

## 2026-11-04 — K1 摸底 + 设计 + K1b 精读

- 摸底 `K1-SURVEY.md`（亲验：CONFIG_AIKERNEL=y 全开/KASAN 未开/原包 tar.xz 在/
  磁盘 16G/AIKernel 32,474 行/objtool 现成）。三层结构：overlays 埋点（168 文件，
  仅 3 处门控行为修改）+ AIKernel/（91 文件）+ 用户态（不审）。总闸四级（编译
  CONFIG→启动参数→decision_inject→每挂点+硬钳制）。
- 两缺口拍板（K1-DESIGN §0）：D2 护城河产物级实证=K1a 双构建；D3 新 soak=
  L1 qemu；D1 KASAN 在 K1a 释放磁盘后；D5 KUnit 冒烟；D4 工具安装尝试。
- **K1b 精读完成（亲验通过）**：30 条发现（**High 1**/Med 5/Low 11/Info 13，
  无 Crit），~13,000 行精读+覆盖矩阵如实（发射器 ~9,700 行仅模式级抽查已声明）。
  - **K1B-23 High 我亲验代码实锤**：`ai_policy_safety.c:174-196` 在
    `spin_lock_irqsave` 临界区内循环调 restore 回调，`ai_control.c:326`
    sched.affinity 恢复 `zalloc_cpumask_var(GFP_KERNEL)`=原子上下文睡眠分配
    ——应急回滚在内存压力下最易触发死锁/Oops；#62 未开 DEBUG_ATOMIC_SLEEP
    静默潜伏。**K2 首批处置**。
  - **Med-5 我亲验实锤**：`cgroup_subsys.h:73 SUBSYS(ai)` 在树内但
    overlays MANIFEST/apply 脚本 0 命中——正典重建会静默缺 ai cgroup。
    已插播 K1a 对账。
  - 其余 Med：include 拓扑上跳过头靠 -I 碰巧编译/TASK 参数同值跨 pid 失效/
    SENSE 无凭据零脱敏（多用户形态须加闸）/model_infer 4 路径各漏 4KB。
  - 正面验证：5 挂点「关闸=原生」逻辑成立、开闸数学逐项无误；B-117
    lsm/rules 七项审计要点全过；runtime refcount+SRCU 无 UAF；Kconfig
    21× default n 无 obj-y 漏网；%p 全库 0 命中。
- K1a 基线工程进行中（pristine 双构建位比对）。

## 2026-11-04 — K1a 基线工程 + 亲验（护城河判定出炉）

- **判定：严格口径第 3 档「违规」，但下界极干净**（我亲验关键证据）：
  1. 关闸镜像含**确定性 AI 字节 ~46B**：`bpf_ai_query\0`/`bpf_ai_telemetry\0`
     （.rodata 0xffffffff82d0275d/6a）+ func_id_str 212→214（+0x20 滑移）+
     BPF helper ID 212/213 + BPF_MAP_TYPE_AI_MODEL + NETLINK_AI=31——
     根因=**UAPI 头无 CONFIG 闸且结构上不可闸**（uapi bpf.h:1029,6084-6085/
     netlink.h:32；追加式不漂移上游）。
  2. **零 AI 机器码**：A2-vs-B 的 .text 31,929B 差全为 mov imm32 地址滑移
     （B=A+0x1E，抽样 3/3）；System.map **210206=210206 符号零漂移**（我亲验）；
     内核内侧钩子全有闸（bpf_types.h:136/lsm_count.h:113）；AI helper 未注册。
  3. **元发现**：纯源自重建也不逐位（A≠A2）——噪声=BTF 5.4MB 抖动（pahole
     非确定）+build-id+.init.text 1B，其余 22 节全同 → 「逐位一致」在本工具链
     **连上游自重建都不可达**，不能作回归口径。
- **K2 建议口径**：「语义等价 + 零可观测 AI 残留（UAPI 修后）」——UAPI 残留
  待修（K2 处置项，需用户知情）。
- objtool 复核：AIKernel 56/56 + overlay 119/119 零真实告警（强于 B-117 记录）。
- R2/R3 精确对账：MANIFEST 169=152.c+17 非 c；README include/ 记 6 实 7；
  mm/kasan/report.c active 标错；cgroup_subsys.h:72-74 树外编辑确认（K1b 移交）。
- D4：coccinelle 1.1.1 装好；gcc -fanalyzer 可行；ai_lsm.c:694 -Wpointer-sign
  真实线索转 K1b。
- **事故（如实上报已核）**：objtool 批检写入 177 个 .o 标注节（IBT delay-objtool
  本未标注）——边界干净（零源文件/vmlinux/bzImage 未动，#62 md5 我复核一致）；
  修复建议=下次增量构建前重建这些 .o（清单 ~/aik-k1a/modified-in-62.txt，
  严格复现 #62 时须注意）。
- 磁盘：两次构建瞬间触 7.6-7.8G（低于 8G 线 0.2-0.4G，取证即回收）；pristine
  已删可 3 分钟重解；终态 15G。

## 2026-11-04 — 宿主重启事故 + L1 托管真相（重要运维事实）

- **L1 托管真相**：L1（⟨ADDR-2⟩）= 用户 Windows 宿主上 VMware 的
  **`D:/ubuntu/Ubuntu 64 位.vmx`**（displayName "Ubuntu 64 λ"，MAC
  `00:0c:29:95:e8:27`，DHCP lease 实证）。用户重启宿主 → VMware **自动挂起** L1
  （uptime 冻结保留，12 天连续）→ `vmrun -T ws start <vmx> nogui` **恢复运行**
  （进程全活）。
- **本次事故链**：误判 D:/ubuntu 为多余克隆（同 MAC 旧线索误导）→ soft stop 关了
  真身 → 14:15 重开为**全新引导**（soak 进程死，数据/盘完好）→ 接续棒重跑 soak。
  教训：**动 VM 前先 `vmrun list` + lease 对照 + 起来后 `hostname/uptime` 验明正身**；
  桌面 `aikernel14.vmx`（MAC 74:aa:ec）与 `aisystem/ai_system.vmx` 都不是 L1，
  **后者疑似生产系，一律不碰**。
- **重启后 ssh 怪癖**：MSYS ssh 对 `C:/Users/〈账号〉/.ssh/known_hosts` 解析异常
  （host key verification failed）→ 必须显式
  `-o UserKnownHostsFile="C:/Users/〈账号〉/.ssh/known_hosts"`（指纹三方比对确认
  无 MITM，密钥无恙）。
- **重启前 K1cd 战果**（PROGRESS 台账）：KASAN 构建 7 分钟完成；
  KUnit 7 套件 **57/57**；netlink fuzz **22,000 畸形帧 0 解析面错误**；
  slub 6,600 帧 0 错；**K1c-F1 [High] 确定性 UAF**：sched overlay 在
  context_switch() 返回后读 prev（core.c:7037 遥测块）→ RCU 已释放 task_struct，
  2/2 引导复现，#62 生产内核同在；另发现 overlays 正典外树内编辑共 **3 处**
  （+samples/Kconfig:327、samples/Makefile:48-50）。
- 接续棒已派（soak 续 ≥6h + proc take-2 + 成册）。

## 2026-11-04 — K1cd 亲验 + K1e 成册 + K1 收口

- **K1cd 接续棒亲验通过**：soak 段 2 实证 145/145 零错误（段 1 149/149 报告内
  md5 唯一性复核过）；两段拼接 **6.14h 达标、294/294 tick、零重启零崩溃**；
  L1 清场（qemu 0 进程、磁盘 26G、#62 bzImage md5 复核一致）。
- **接续棒诚实修正前任 3 处**：F1 实为 **14 引导 12 中**（非「全部复现」，
  2 次 slub 引导未中如实计）；F2 实为 **3 引导 27 发**（非「单次 19」）；
  errno 实测 EIO/EINVAL 修正。教训入册：**接续时先复核前棒数字**。
- **K1c-F2 [High] 定性**（成册时归位）：seccomp 钩子 `ai_telemetry_seccomp_filter()`
  GFP_KERNEL 于原子上下文（do_seccomp 持 sighand 自旋锁+关中断），3 引导 27 发
  `sleeping function called from invalid context`——与 K1B-23 同类违规的活体坐实。
- **K1b-23 活体结论精确化**：#62 config（CPUMASK_OFFSTACK=n）下 zalloc 退化为
  栈数组、触发点不存在（config 依赖，非「没测到」）；结构性风险（临界区内执行
  任意回调）依然成立。
- **K1e `KERNEL-AUDIT-REPORT.md` 成册**（我亲笔）：High 3 条（F1/F2/K1B-23）+
  Med 5 + Low 11 + Info 13；护城河三档判定；干净面 6 项；K2 处置清单 8 项
  （P0=F1/F2 修复；P1 决策项=UAPI 修/豁免 + 护城河口径改「语义等价+零可观测
  残留」——**需用户拍板**）；覆盖限制诚实声明；事故 2 起登记。
- **K1 收口**：无代码改动（纯审计）→ 无 repo commit/tag；全部产物在
  work/refactor（K1-SURVEY/DESIGN/LOG + K1A/K1B/K1CD-REPORT + KERNEL-AUDIT-REPORT）
  + L1 `~/aik-k1a/` 证据 277M 级。

## 踩坑（本阶段）
- `~/linux-6.18.39` 不是 git 树——上游差异正典=overlays 清单，别用 git diff。
- 树内 agent/ai 是 W78 旧副本（182 工具），现役用户态在仓库（230）——审计别混。

---

## 附录 K1-SURVEY.md（2026-11-04 · 原件全文逐字收录）

# K1 摸底报告：内核审计输入清单（K1-SURVEY）

> 生成：2026-11-04 · K1 摸底智能体（只读盘点，未构建、未改任何内核/仓库文件）
> 用途：为 K1（静态扫描 + 长稳数据 + objtool/KASAN 线索 → `KERNEL-AUDIT-REPORT.md`）摸清全部输入。
> 数据来源：L1 `⟨USER@HOST-1⟩`（SSH 只读实查）+ 宿主 `work/refactor/` 文档。
> 状态：**完成**（2026-11-04；自检对账见 §8）。

---

## 0. 执行摘要（先读这段）

- AI 内核面是**三层结构**（正典：`~/linux-6.18.39/SYSTEM-ARCHITECTURE.md`，W78 时点）：
  1. **第 1 层 kernel-overlays**：对干净 Linux 6.18.39 主线文件体内插 1-3 行 `ai_*` 调用。源在仓库 `~/aikernel-repo-alpha11/kernel-overlays/`（168 文件 = 152 .c 埋点 + 16 其他），**已应用**进 `~/linux-6.18.39` 树内。3 处门控行为修改 + 7 个门控访问器。
  2. **第 2 层 AIKernel/**：内核树 `~/linux-6.18.39/AIKernel/`（91 个 .c/.h，32,474 行；.c 19,332 + .h 9,058，不含 test/；test/ 另有 7 文件 ~2,880 行 KUnit）。
  3. **第 3 层 agent/ai/**：随内核构建的**用户态**智能体（aikernel-shell/aikd/api 等）——**K1 不审计**，但其 14 通道消费清单是内核面需求来源。
- 总闸有**三层**：编译期 `CONFIG_AIKERNEL=n`（全 static inline 空函数）、启动期 `ai.enabled=0`（接口节点不创建）、运行期 `/sys/kernel/ai/decision_inject`（第 1 层 3 处行为修改的门）+ `/sys/kernel/ai/policy/global_enable`（第 2 层策略引擎安全边界）。
- 「总闸关闭与上游逐位一致」的现有验证方式 = **`kernel-overlays/MANIFEST.sha256` 逐文件 sha256 校验**（`sha256sum -c`）+ apply 脚本按清单复制；**未发现**「关闸构建 bzImage 与上游 bzImage 位对位比对」的现成流程（详见 §2.3 缺口）。
- `~/linux-6.18.39` **不是 git 仓库**（`git rev-parse` 失败实证）——上游差异面以 `kernel-overlays/` 清单为正典，不能用 git diff。
- B-117 = L1 账本 `~/aikernel-longterm/BUGS.md` 的缺陷/工作项编号系统（B-xxx），B-117 特指内核 #62 的 AI 注入面相关条目（详见 §3.3，待回填原文）。
- 现成内核构建产物在树内（vmlinux/built-in.a/各 .o 均在，#62 已构建，bzImage md5 a667e916…），objtool 可直接跑现成 .o。

---

## 1. AI overlay 的确切结构（核心）

### 1.0 总览：三层 + 服务面

正典文档（L1 实读）：
- `~/linux-6.18.39/SYSTEM-ARCHITECTURE.md`（207 行，2026-10-26 W78 时点，导览）
- `~/linux-6.18.39/AIKernel/ARCHITECTURE.md`（976 行，内核侧滚动正典，含波次记录）
- `~/aikernel-repo-alpha11/kernel-overlays/README.md`（侵入面总表）
- `~/linux-6.18.39/AIKernel_Docs/`（13 份接口导表，**2026-08-13 冻结快照**，74 工具旧口径，FREEZE.md 明言不要用作当前依据——K1 审计接口面时须以代码为准）

三层职责一句话（SYSTEM-ARCHITECTURE §2）：**第 1 层采集与放行，第 2 层汇聚与钳制，第 3 层智能与授权**。

### 1.1 第 1 层：kernel-overlays（埋点层，审计面的主体）

- **位置**：源在仓库 `~/aikernel-repo-alpha11/kernel-overlays/`，按内核源码树相同相对路径组织；已通过 `build/apply-overlays.sh` 应用到 `~/linux-6.18.39`。
- **规模**（README.md 表，L1 实读）：

| 目录 | 文件数 | 说明 |
|---|---:|---|
| `arch/` | 11 | x86 entry/kernel/kvm 的 syscall、CFI、NMI/MCE、kprobes、KVM 钩子 |
| `block/` | 8 | BIO、blk-mq、io-cost、throttle、wbt、elevator、genhd 遥测 |
| `drivers/` | 12 | base、char/random、cpufreq、cpuidle、input、thermal、tty、vfio、virtio |
| `fs/` | 20 | VFS、dcache、aio、epoll、exec、ext4、inotify、namespace、proc 等 |
| `include/` | 6 | `ai_accessors.h`、`ai_netlink.h` 等 UAPI/内部头 |
| `init/` | 2 | 启动/initramfs 模型预加载 |
| `kernel/` | 45 | sched、fork/exit/signal、time、irq、locking、bpf、trace、audit、seccomp、events 等 |
| `lib/` | 1 | ubsan 钩子 |
| `mm/` | 27 | 分配/回收/THP/compaction/slub/oom/readahead 等 |
| `net/` | 23 | TCP、qdisc、netfilter、XDP、GRO/NAPI、conntrack 等 |
| `samples/ai/` | 5 | 内核侧 AI 示例 |
| `security/` | 4 | capability、keys、LSM 遥测 |
| `virt/` | 1 | KVM 主路径 |
| 顶层 | 3 | `Makefile`、`Kconfig`、`Kbuild` 接入 |
| **合计** | **168** |（152 .c 埋点 + 16 其他） |

- **侵入方式**：主线文件体内插 1-3 行 `ai_*` 调用（遥测发射为主），零物理拆分；**3 处门控行为修改**（oom badness / sched 注入 / readahead 档位）+ **7 个 `include/linux/ai_accessors.h` 门控访问器**（AI 写内核状态的唯一入口）。
- **active/dormant**：W78 README 表标注 145 active / 7 dormant（dormant = overlay 文件在但依赖 CONFIG 未开永不编译；W78 起 psi.c、sched/ext.c 转活跃）。审计侵入面只看 active 行。
- **应用与校验**：`bash ../build/apply-overlays.sh /path/to/linux-6.18.39`（按 MANIFEST 逐个复制+校验，禁止 rsync 整目录覆盖）；`cd kernel-overlays && sha256sum -c MANIFEST.sha256`。
- 另含 W48 死代码清理：`net/sched/sch_fq.c` 恢复 static/去导出，`sch_codel.c`/`sch_fq_codel.c` ops 改 static。

### 1.2 第 2 层：AIKernel/ 子系统（内核树内）

91 个 .c/.h 共 32,474 行（L1 `find + wc -l` 实测，见 §1.2.2 全清单）。SYSTEM-ARCHITECTURE 口径：.c 19,332 行（不含 test/）+ .h 9,058 行；test/ 为 KUnit 7 文件。

#### 1.2.1 子域职责（依 Kconfig help + ARCHITECTURE.md）

| 子域 | 职责（一句话） | Kconfig 开关 |
|---|---|---|
| core/ | 中枢：AI Runtime（模型注册/推理提交）、策略引擎与决策 ring（4096 条）、安全边界（global_enable/max_impact/rollback）、可控参数表（7 域参数）、因果链、遥测 per-CPU 无锁 ring（<100ns 预算，17 大类 101 子类）、进程分类槽、sysfs/procfs 接口、启动参数、ai cgroup 控制器 | AIKERNEL_RUNTIME / AIKERNEL_TELEMETRY / AIKERNEL_USRIFACE / AIKERNEL_CGROUP |
| sched/ | 调度器决策点 AI Hook（负载预测/调度策略） | AIKERNEL_SCHED |
| mm/ | 页面预测/回收策略/OOM 决策；ai_zone 专用内存区骨架 | AIKERNEL_MM / AIKERNEL_AI_ZONE |
| io/ | I/O 调度/预读/写回；bfq/block/char 遥测 | AIKERNEL_IO |
| net/ | 拥塞控制/流量分类/攻击检测；**netlink 协议族 31**（SENSE/ACT/REG/EVENT） | AIKERNEL_NET / AIKERNEL_NETLINK |
| security/ | **ai_lsm.c（1,862 行，LSM 注册+规则）**、ai_audit、LSM 遥测 | AIKERNEL_SECURITY |
| power/ | 频率/休眠决策（cpufreq/power） | AIKERNEL_POWER |
| vfs/ | 缓存策略/文件预取/异常检测；vfs 遥测 fs | AIKERNEL_VFS |
| interrupt/ | 中断预测/watchdog 自适应 | AIKERNEL_INTERRUPT |
| lock/ | 锁策略优化/死锁预测 | AIKERNEL_LOCK |
| time/ | 定时器优化/时钟源选择 | AIKERNEL_TIME |
| virt/ | VM 调度/内存管理 | AIKERNEL_VIRT |
| bpf/ | bpf_ai_query/bpf_ai_telemetry helper、BPF_MAP_TYPE_AI_MODEL、AI PMU 事件 | AIKERNEL_BPF（depends BPF_SYSCALL+PERF_EVENTS） |
| test/ | KUnit 6 套件（runtime/telemetry/policy/causal/control/decision/netlink） | AIKERNEL_KUNIT_TEST |

#### 1.2.2 全文件清单（L1 `find AIKernel -name "*.c" -o -name "*.h" | xargs wc -l` 实测）

（行数为实读 wc -l；职责一句话由文件名+Kconfig/ARCHITECTURE 归纳）

**bpf/（3 文件 1,056 行）**
- bpf/ai_bpf.c 482 / ai_bpf.h 387 / ai_map.c 187 — BPF 协同：helper、AI_MODEL map

**core/（27 文件 9,761 行，中枢）**
- ai_causal.c 238 / .h 98 — 因果链（/proc/ai/chains + CSV 导出）
- ai_cgroup.c 239 / .h 73 — ai cgroup 控制器（ai.inferences/max_inferences/max_tops/mem_limit_mb）
- ai_control.c 380 / .h 172 — 可控参数表（七域：mm.swappiness/sched.nice/affinity/oom_score 立即生效）
- ai_decision.c 324 / .h 180 — 决策记录 ring（4096 条）+ outcome 回写
- ai_model.h 167 / ai_model_mlp.c 377 — 内核内 MLP 模型
- ai_policy.c 564 / .h 354 — 决策策略引擎（域+动作注册表，<200ns 执行）
- ai_policy_safety.c 251 / .h 175 — 安全边界：global_enable / max_impact_pct / rollback
- ai_proc.c 295 / ai_procfs.c 550 / ai_proc.h 499 — /proc/ai 状态面
- ai_proc_input.c 555 / ai_proc_internal.h 32 / ai_proc_payload.h 420 / ai_proc_sampler.c 466 / ai_proc_syscall.c 238 / ai_proc_telemetry.c 494 / ai_proc_user.c 203 — 进程观测/采样/系统调用遥测
- ai_runtime.c 840 / .h 223 — AI Runtime（模型注册/推理提交/回调/生命周期）
- ai_startup.c 252 / .h 105 — ai.* 启动参数（ai.enabled/model_path/log_level）
- ai_sysfs.c 791 / ai_sysfs_internal.h 21 / ai_sysfs_stats.c 182 — /sys/kernel/ai 控制面
- ai_telemetry.c 1,167 / .h 680 / wrappers 281 — 遥测核心（per-CPU ring 128KB/CPU）
- ai_types.h 87 — 公共类型

**interrupt/（2 文件 518 行）** ai_irq.c 284 / .h 234 — 中断遥测/预测
**io/（5 文件 1,663 行）** ai_bfq.c 375 / ai_block.c 624 / .h 400 / ai_char.c 130 / .h 134 — 块设备/BFQ/字符设备遥测与调度
**lock/（2 文件 484 行）** ai_lock.c 266 / .h 218 — 锁遥测/死锁预测
**mm/（6 文件 1,933 行）** ai_mm.c 328 / .h 660 / ai_mm_telemetry_alloc.c 316 / _reclaim.c 430 / ai_zone.c 139 / .h 70 — 内存遥测/回收/OOM/AI 区骨架
**net/（9 文件 3,684 行）** ai_net.c 760 / .h 651 / internal 29 / **ai_netlink.c 616** / .h 57 / payload.h 278 / ai_net_scan.c 263 / ai_net_telemetry.c 589 / ai_tcp_cca.c 162 — 网络遥测/扫描/拥塞/协议族 31
**power/（3 文件 1,174 行）** ai_cpufreq.c 469 / ai_power.c 424 / .h 281 — 调频/电源决策
**sched/（3 文件 1,189 行）** ai_sched.c 592 / .h 409 / ai_sched_procfs.c 188 — 调度 Hook/procfs
**security/（5 文件 3,268 行）** **ai_lsm.c 1,862** / .h 566 / ai_lsm_telemetry.c 394 / ai_audit.c 310 / .h 126 — AI LSM（256 模型槽/64 规则槽）/审计/遥测
**test/（7 文件 2,743 行）** ai_causal_test 128 / ai_control_test 391 / ai_decision_test 322 / ai_netlink_test 125 / ai_policy_test 363 / ai_runtime_test 585 / ai_telemetry_test 829 — KUnit
**time/（2 文件 362 行）** ai_time.c 191 / .h 171
**vfs/（6 文件 1,982 行）** ai_vfs.c 297 / .h 642 / internal 40 / procfs 177 / telemetry 622 / telemetry_fs 404
**virt/（3 文件 524 行）** ai_virt.c 251 / .h 220 / ai_virtio.c 53

合计 91 文件 32,474 行（`wc -l` 总计实测，含空行注释）。

### 1.3 第 3 层：agent/ai/（用户态，K1 不审计、只列消费面）

- 树内 `~/linux-6.18.39/agent/ai/` 是随内核构建的用户态代理（AIKERNEL_AGENT/AI_AGENT 开关）：aikernel-shell（静态 ELF ~4.4MB，REPL 20 命令）、aikd、aik-sandbox、api/aikernel-api（8761 Bearer）、cloud/local provider（mbedtls）、tools/（tools.json 单一正典：W78 时点 162 工具/9 域/14 通道）、policy/ai_lease.c（D0-D4 租约闸门）、trace。
- **注意**：`agent/ai/core/ai_core.c` 是挂 agent 目录下的**内核侧**模块（/proc/aikernel 文本页，CONFIG_AI_AGENT），审计时别漏。
- 宿主只读副本：`work/w80/src/`（ai_lsm/ai_control/ai_audit 等）。L1 仓库正本：`~/aikernel-repo-alpha11/agent/`。

### 1.4 B-117 是什么

- **B-xxx 编号系统** = L1 长线账本 `~/aikernel-longterm/BUGS.md`（缺陷/工作项总账，含发现日期/状态/优先级），波次记录在 `~/aikernel-longterm/ROADMAP.md`。
- **B-117** = `BUGS.md:241`「AI LSM 缺用户态规则注入面」（2026-11-01 发现/同日 closed，P1，**内核 #62**）。原文要点（L1 实读）：
  - 问题：`app_policy_apply`（V4.5）撞两道墙——测试机无 `ai` LSM；即便启用，内核也无用户态规则注入面（`ai_lsm_rule_add_path/_label` 仅内核内部可见，`/proc/ai/*` 无写口，netlink ACT 走 policy 域不是 LSM 规则表）。
  - 修复（内核 #62 + 用户态）：`AIKernel/security/ai_lsm.c` **+705 行**新增 `/proc/ai/lsm/rules`（0600 + CAP_SYS_ADMIN），原子批次 `clear → path/label/pid 行 → commit`；任一行非法整批 `-EINVAL` 标脏、64 槽满 `-ENOSPC` 不截断、单次 >16KB `-E2BIG`、**运行时总闸关闭 `-ENODEV`**；读口给 state/effective/staged/rejected/commits；hook 匹配语义零改动。
  - 证据：编译 0 error，bzImage `a667e9160b23036a859ebc8a70aae62b`（19,497,984 B），**objtool 无新增告警**；qemu 实测 `lsm=capability,ai,bpf`、path deny → EPERM、label 子进程被拦（rc=7）、总闸关闭 `state: disabled`。
  - 残留：**真机端到端未做**（#62 装进 ISO 后跑 `app_policy_apply`），归入 B-110 内核环境验证项。
- **「B-117 注入面」在任务语境 = 内核 #62 = 加了 /proc/ai/lsm/rules 的这棵树**（#62 即当前 `~/linux-6.18.39` 的构建产物）。

### 1.5 .config 现值（L1 `~/linux-6.18.39/.config` 实读，#62 出厂口径）

**AI 总闸现状：全部打开。**

| 配置项 | 值 | 说明 |
|---|---|---|
| CONFIG_AI_AGENT | **y** | agent/ai 用户态代理随内核构建 |
| CONFIG_AIKERNEL_AGENT / _CORE / _SHELL / _CLOUD_PROVIDER / _LOCAL_PROVIDER / _STREAM_MODE | **y** | agent 侧全套 |
| **CONFIG_AIKERNEL** | **y** | 内核 overlay 总开关（Kconfig default n，出厂显式开） |
| CONFIG_AIKERNEL_RUNTIME / _SCHED / _MM / _AI_ZONE / _IO / _NET / _SECURITY / _POWER / _VFS / _INTERRUPT / _LOCK / _TIME / _VIRT / _BPF / _TELEMETRY / _USRIFACE / _NETLINK / _CGROUP | **全 y** | 全部子域打开 |
| CONFIG_AIKERNEL_KUNIT_TEST | **y** | KUnit 6 套件编入（boot 时跑） |

**审计相关工具链现值：**

| 配置项 | 值 | K1 含义 |
|---|---|---|
| CONFIG_OBJTOOL | **y** | objtool 已在构建链内（#62 构建即跑过，B-117 记录「objtool 无新增告警」） |
| CONFIG_UNWINDER_ORC | **y**（FRAME_POINTER 关） | ORC unwinder，objtool 需要它 |
| CONFIG_DEBUG_INFO / _DWARF5 / _BTF | y / y / y | 符号/BTF 齐全 |
| CONFIG_KASAN | **not set**（HAVE_ARCH_KASAN=y、CC_HAS_KASAN_GENERIC=y 具备） | KASAN 构建需改 config 重编 |
| CONFIG_UBSAN | **not set**（ARCH_HAS_UBSAN=y） | 同上（注：kernel-overlays 有 1 个 lib/ubsan 钩子文件） |
| CONFIG_KCSAN / KFENCE / KMSAN | not set（HAVE_* =y） | KFENCE 是最轻的运行时内存检测替代 |
| CONFIG_PROVE_LOCKING / LOCKDEP / DEBUG_LIST | not set | lockdep 未开 |
| CONFIG_SLUB_DEBUG | y（_ON not set） | 可运行时开 slub_debug |
| CONFIG_RANDSTRUCT_NONE | y | 无 randstruct 干扰 |
| CONFIG_SCHED_CLASS_EXT / PSI / FANOTIFY / INET_DIAG / BPF_SYSCALL / PERF_EVENTS | y | W78 起的新 config 面（overlay 依赖） |

内核版本实证：Makefile VERSION=6 PATCHLEVEL=18 SUBLEVEL=39（NAME "Baby Opossum Posse"）。

---

## 2. 总闸机制与「逐位一致」验证方式（代码级证据）

### 2.1 三层闸 + 一层编译闸

**闸 0（编译期，结构闸）**：`CONFIG_AIKERNEL=n`（default n）
- 证据 A：`include/linux/ai_accessors.h`（L1 实读全文）——`#ifdef CONFIG_AIKERNEL_RUNTIME` 之外全部 `static inline` 返回 `-ENOTSUPP`（7 个访问器：ai_sys_prlimit_set / ai_sched_base_slice_get/set_ns / ai_bdi_ra_pages_set / ai_bdi_max_ratio_set / ai_vfs_cache_pressure_get/set），host 侧文件（kernel/sys.c、kernel/sched/fair.c、mm/backing-dev.c）提供实现。
- 证据 B：`AIKernel/core/ai_telemetry.h:269-498`——`#else /* !CONFIG_AIKERNEL_TELEMETRY */` 分支下全部遥测入口为 static inline 空函数（文件内 23 处 static inline），注释明言「关闭时零开销零回归」。
- 证据 C：`AIKernel/Kconfig`（L1 实读）——每个子开关 `default n`，「关闭时所有 AI 功能为零开销（static inline 空函数），内核行为与原生一致」。

**闸 1（运行期全局总闸）**：`/sys/kernel/ai/decision_inject`（默认 **0**）
- 证据：`AIKernel/core/ai_sysfs.c:598-622`（`__ATTR(decision_inject, 0644, …)`，注释「W3 决策注入全局总开关，默认 0=关=原生行为」）。

**闸 2（每挂点使能）**：`/sys/kernel/ai/decision/<hook>`（默认 0）→ **闸 3（值域硬钳制）**：AI_DEC_*_MAX 编译期常量。
- 证据：`AIKernel/core/ai_decision.c:10-21,40-46`（「开关三层」注释 + `static u8 ai_dec_master; static u8 ai_dec_hook_en[AI_HOOK_NR];`）+ `ai_control_register("ai.decision_inject", AI_POLICY_DOMAIN_SECURITY, …)`（ai_decision.c:312，sysfs 与 control 表同源）。
- **关键声明（ai_decision.c:22-23）**：「总开关关 = 一次读普及即返回，热路径不付计数写入代价（**与原生内核逐位一致**）」——这是"逐位一致"主张的运行期语义（行为等价），非二进制等价。

**策略引擎安全闸**：`/sys/kernel/ai/policy/global_enable`（一键关闭）+ `max_impact_pct` + 决策快照 `rollback`（ai_policy_safety.c，Kconfig help 实读）。
**启动参数闸**：`ai.enabled=0` → 全部 sysfs/procfs 节点不创建（ai_startup.c，Kconfig AIKERNEL_USRIFACE help）。
**LSM 闸**：总闸关闭时 `/proc/ai/lsm/rules` 写入返回 `-ENODEV`、读口 `state: disabled`（B-117 qemu 实测）。

### 2.2 三处门控行为修改（第 1 层唯一的非遥测改动）

SYSTEM-ARCHITECTURE §2（L1 实读）：oom badness / sched 注入 / readahead 档位，总闸 `/sys/kernel/ai/decision_inject` 关 = 原生行为。这是 K1 静态审计的**最高优先目标**（真正能改变调度/OOM/预读决策的路径）。

### 2.3 「与上游逐位一致」的现有验证方式与缺口

**现有（能找到的全部）**：
1. `~/aikernel-repo-alpha11/kernel-overlays/MANIFEST.sha256`：152 .c + 16 其他的逐文件 sha256 清单；`cd kernel-overlays && sha256sum -c MANIFEST.sha256` 校验**仓库副本**完整性。
2. `build/apply-overlays.sh`：按 MANIFEST 逐个复制并校验进内核树（防 rsync 整目录覆盖）。
3. 行为级（非位级）：总闸关 = decision 路径一次读即返回（ai_decision.c 注释）；B-117 qemu 实测总闸关 `state: disabled`。
4. qsmoke diskboot 断言（#62 motd / `lsm=capability,ai,bpf`）——启动冒烟，非位比对。

**缺口（K1 设计需拍板）**：
- **未找到**「CONFIG_AIKERNEL=n（或不 apply overlays）构建 → bzImage/vmlinux 与上游 pristine 6.18.39 位对位 md5 比对」的现成流程/脚本/记录。
- `~/linux-6.18.39` 非 git 树，无法 `git diff` 上游；差异面正典 = kernel-overlays/ 目录清单（README 表 + MANIFEST.sha256），**重建 pristine 基线**需要干净 6.18.39 源（快照 tar 里有？见 §5）。
- 「逐位一致」目前是**行为语义主张**（代码审查支撑：static inline 空桩 + 门控读），不是**产物位比对实证**。若 K1 要把它变成可回归的护栏，需新增位对位构建比对（预算见 §6）。

---

## 3. 接口面逐项清单（内核侧定义处 + 用户侧消费方）

### 3.1 /proc/ai 节点全集（内核侧创建处实读）

| 节点 | 权限 | 内核侧定义 | 用途 |
|---|---|---|---|
| /proc/ai/status | 0444 | ai_procfs.c:532 | 状态面（apiv2.c:597 映射 `/status`） |
| /proc/ai/decisions | 0400 | ai_procfs.c:533 | 决策 ring 读出 |
| /proc/ai/chains | 0400 | ai_procfs.c:534 | 因果链 |
| /proc/ai/control | 0444 | ai_procfs.c:535 | 可控参数表（apic aikapi.c:476 解析、apinl.c:86 按名查参） |
| /proc/ai/latency | 0444 | ai_procfs.c:536 | 延迟统计 |
| /proc/ai/hitrate | 0444 | ai_procfs.c:537 | 命中率 |
| /proc/ai/telemetry | 0644 | ai_procfs.c:538 | 遥测流式出口（raw/human 双模式） |
| /proc/ai/sched/stats | 0444 | ai_sched_procfs.c:174 | 调度统计 |
| /proc/ai/sched/classify | 0644 | ai_sched_procfs.c:175 | 进程分类（可写） |
| /proc/ai/vfs/stats · rates | 0444 | ai_vfs_procfs.c:164-165 | VFS 统计 |
| **/proc/ai/lsm/rules** | **0600** | ai_lsm.c:1737 | **B-117 注入面**：原子批次 clear→行→commit；关闸 -ENODEV；读口含 state/effective/staged/rejected/commits |
| /proc/ai/ws_labels | 0444 | ai_lsm.c:1041 | per-task 工作区标签查询（W80） |
| /proc/aikernel | (mode 0) | **agent/ai/core/ai_core.c:52**（AI_AGENT 开关） | 文本页（agent 目录下的内核侧模块） |

注：ai_sched_procfs.c:166 / ai_vfs_procfs.c:156 有「USRIFACE 未开时自建 /proc/ai」逻辑——两套创建路径并存，审计时留意。

### 3.2 /sys/kernel/ai 控制面（ai_sysfs.c 实读）

| 属性 | 权限 | 行号 | 用途 |
|---|---|---|---|
| enabled | 0644 | :92 | 运行使能 |
| model_load / model_unload | 0200 | :133/:155 | 模型装卸 |
| model_infer / model_out | 0200 / 0440 | :594/:596 | 推理 |
| policy/refresh | 0200 | :263 | 策略刷新 |
| **policy/global_enable** | 0644 | :292 | **策略引擎一键关闭** |
| policy/max_impact_pct | 0644 | :320 | 最大影响幅度 |
| policy/rollback | 0200 | :356 | 决策快照回滚 |
| policy/think · outcome | 0200 | :420/:458 | 推理/outcome 回写 |
| policy/chain_dir | 0644 | :494 | 因果链导出目录 |
| **decision_inject** | 0644 | :621 | **第 1 层行为修改总闸（默认 0）** |
| decision/&lt;hook&gt;（宏展开） | 0644 | :647 | 每挂点使能 |
| decision/stats | 0444 | :679 | queries/injected/effects/fallback |
| stats/ 组 | — | :757 | 统计组 |
| （policy/&lt;name&gt; 动态注册） | — | :244 | ai_policy_register 动态文件 |

### 3.3 NETLINK_AI（协议族 31，include/uapi/linux/ai_netlink.h 实读）

| 命令 | 值 | 权限 | 用途 | 消费方 |
|---|---|---|---|---|
| AI_CMD_SENSE | 16 | 无 | 拉最近 N 条遥测（≤4096，raw/human） | apic GET /sense；aikernel-shell `netlink sense`；tools.json netlink-sense 通道 |
| AI_CMD_ACT | 17 | CAP_SYS_ADMIN | 下发决策（policy 域 0~11 执行） | apic POST /act；netlink-act 通道（27 工具） |
| AI_CMD_REG | 18 | CAP_SYS_ADMIN | 注册/注销异步推送 | stream 六件事件流 |
| AI_CMD_EVENT | 19 | （内核→用户） | 主动推送策略/模型事件 | apinl.c（apic 内 NETLINK_AI v2 定向 apply） |

### 3.4 LSM（ai_lsm.c 实读）

- 注册：`security_add_hooks(ai_lsm_hooks, 7, &ai_lsm_lsmid)`（ai_lsm.c:1760）；dmesg 实证「AI LSM (name=ai **id=114**) registered, 256 model slots, 64 rule slots, ws_label=on」。
- **7 个钩子**（ai_lsm.c:906-912）：task_alloc / file_open / file_permission / ptrace_access_check / task_kill / socket_connect / socket_sendmsg。
- B-097 修复（W80 报告）：LSM 计数问题修在 `include/linux/lsm_count.h`，**security/security.c 保持与上游逐字节一致**（护城河先例）。
- 启动：grub `lsm=ai`（模板 w6i-tools/init:270,274）/ ISO `lsm=ai,bpf`（grub-iso.cfg）；qemu 实测活动清单 `capability,ai,bpf`。多令牌 lsm= 只认首个（已知边界，SYSTEM-ARCHITECTURE §6）。

### 3.5 其他内核面

- **启动参数**：ai.enabled / ai.model_path / ai.log_level（ai_startup.c；ai.enabled=0 → 节点全不建）。
- **cgroup 控制器 ai**：ai.inferences（计数）/ ai.max_inferences（强制，超限 AI_ERR_BUSY）/ ai.max_tops / ai.mem_limit_mb（ai_cgroup.c）。
- **BPF**：helper bpf_ai_query / bpf_ai_telemetry；BPF_MAP_TYPE_AI_MODEL（ai_map.c）；PMU 事件 ai/inference、ai/decision、ai/telemetry_write（CONFIG_AIKERNEL_BPF，依赖 BPF_SYSCALL+PERF_EVENTS，均 =y）。
- **顶层构建接入**：`Makefile:799 core-y += AIKernel/`；`Kconfig:36 source "agent/Kconfig"`、`Kconfig:38 source "AIKernel/Kconfig"`——这是对上游顶层文件的全部改动点。

### 3.6 用户侧消费方清单（K1 需求来源，不审计其实现）

| 消费方 | 内核面用法 | 位置 |
|---|---|---|
| aikerneld-api（apic，5,640 行 C） | GET /sense→SENSE；POST /act→ACT；/proc/ai/control 解析；NETLINK_AI v2 | `~/aikernel-repo-alpha11/agent/ai/apic/`（aikapi/apihttp/apinl/apiv2） |
| aikd（aikd.c 319 行 + aikd_lib.py 460） | 36 路由；内核事件消费 | agent/ai/aikd/ |
| aikernel-shell（静态 ELF ~4.4MB） | REPL `netlink sense` 等 | agent/ai/（树内副本为 W78 旧版 182 工具；仓库版 230 工具） |
| tools.json 工具面 | 230 工具 / 26 通道 / 9 域：procfs-read 36、sysfs-write 25、netlink-act 27、netlink-sense 1、stream 6、sysctl 3、sysfs 2…（W78 时点 162/14 口径见 SYSTEM-ARCHITECTURE；现役以 tools.json 为准） | agent/ai/tools/tools.json |
| app_policy（V4.5/V6） | /proc/ai/lsm/rules 整批单次 write | agent/ai/tests/test_app_policy.c |
| qsmoke-alpha15.py | md5 #62、'#62 SMP' 启动串、lsm=ai,bpf、PSI、INET_DIAG | 宿主 work/refactor/qsmoke-alpha15.py |

---

## 4. 现有测试/审计基建

### 4.1 L1 仓库 agent/ai/tests/（85 个文件，run_all 59/59）

内核面相关测试（run_all.sh 实读 + 各文件头注释）：

| 测试 | 覆盖的内核面 |
|---|---|
| test_sched.c | cgroup `aikernel-sched` 10 旋钮/值域/快照回滚（W79 双调度台；--live 才碰真 cgroup） |
| test_bpf.c | 用户态 BPF loader + nfqueue；BTF 解析 `bpf_lsm_file_open`、`struct file.f_path` 偏移；BPF_LSM 链路（W80，CONFIG_BPF_LSM=y） |
| test_net_admin.c | rtnetlink/nft 写路径（非 root 诚实错误，root 只 dry） |
| test_net_chain.c | conntrack 事件流 + 攻击链关联（W81 E1；NFLOG/CONNTRACK） |
| test_net_intent.c / test_net_hit.c | nft 意图双向编译 / 规则命中观测闭环（W81 V3.1/V3.2） |
| test_tls_srv.c | vendored mbedtls 回环 mTLS（W78 回开 SSL_SRV_C） |
| test_app_policy.c | LSM 策略生成（默认不碰真 LSM；真注入走 /proc/ai/lsm/rules，B-117 后 writes=1 整批） |
| test_app_ctl / test_device_tools / test_compat / test_workspace* | APP 控制面、USB 设备、L0 兼容层、workspace（V 系列） |
| netlink_probe.c | NETLINK_AI 通道探测 |

**空缺**：run_all 全部是用户态回归，无内核态断言（无 dmesg/KUnit/总闸 A-B 断言）。内核态只靠 qsmoke + KUnit。

### 4.2 内核态：KUnit + qsmoke

- **KUnit**：CONFIG_AIKERNEL_KUNIT_TEST=y（#62 编入 6 套件：runtime/telemetry/policy/causal/control/decision+netlink）；历史证据 `~/kunit_39_ktap.log`（qemu 串口 KTAP 输出，#39 时点）。**注意**：qsmoke 安装引导用 `kunit.enable=0` 关闭（qsmoke-alpha15.py:307）——标准冒烟不跑 KUnit。
- **qsmoke-alpha15.py**（宿主 work/refactor/，T7 四阶段：install 6/6 · diskboot 12/12 · contentcheck 70/70 · deskcheck 22/22）内核断言（源码实读）：vmlinuz md5=`a667e916…`（:300）；等待 `#62 SMP PREEMPT_DYNAMIC`（:359）；`lsm=ai,bpf` 命令行（:413）；/sys/kernel/security/lsm 活动清单（:384-419）；/proc/pressure/cpu（PSI）；`ss established rtt`（INET_DIAG）；motd alpha.15.0；softdog；trace 目录。
- **这是全部内核专项冒烟**：qsmoke 之外无内核专项（W80 报告与 T7 报告确认）。

### 4.3 既有内核文档/审计资产

| 资产 | 位置 | 状态 |
|---|---|---|
| SYSTEM-ARCHITECTURE.md | ~/linux-6.18.39/（207 行）+ 宿主 docs/ | W78 时点全景（有效导览） |
| AIKernel/ARCHITECTURE.md | ~/linux-6.18.39/AIKernel/（976 行） | **内核侧滚动正典**（K1 必读） |
| kernel-overlays/README.md + MANIFEST.sha256 | ~/aikernel-repo-alpha11/kernel-overlays/ | 侵入面正典（168 文件表 + active/dormant） |
| AIKernel_Docs/（13 份接口导表） | ~/linux-6.18.39/AIKernel_Docs/ | **冻结勿用**（2026-08-13，74 工具旧口径，FREEZE.md） |
| W80-KERNEL-SIDE.md | 宿主 work/w80/ + L1 evidence/w80/kernel-side/ | #61 内核侧实施（config 8 项/lsm_count/3 hooks）+ config.pre/post diff |
| 宿主 w80/src/ | ai_lsm/ai_control/ai_audit/ai_policy 等 .c 副本 + overlays-README.md | 内核源宿主只读副本（#61 时点） |
| BUGS.md / ROADMAP.md | ~/aikernel-longterm/ | B-xxx 账本 + 波次记录（B-117 原文、B-110 真机验证欠账） |
| iso-snapshot-w82/logs/ | ~/iso-snapshot-w82/logs/ | 11-01 #61/#62 qemu 启动日志（AIKernel init 全序列） |
| 历史 qemu 日志 | ~/w2i/w6k/w7k/t3-*.log 等 | 各波次内核验证 |
| 宿主 docs/ | AIKernel_rescue/docs/（INDEX/MASTER-PLAN/ROADMAP/BUGS/FINAL-REPORT + frozen/ + reports/） | 全局文档库 |

**此前没有做过正式内核安全审计/静态扫描**——K1 是第一次（BUGS.md 无 audit 类条目；唯一接近的是 W75「语义全知审计 B-036」用户态工具面）。

---

## 5. objtool / KASAN / 静态工具可行性

### 5.1 objtool（**零成本可跑**）

- 二进制已构建：`~/linux-6.18.39/tools/objtool/objtool`（CONFIG_OBJTOOL=y、UNWINDER_ORC=y；#62 构建即含 objtool 检查，B-117 记录「objtool 无新增告警」）。
- 现成 .o 全在树内（#62 增量构建状态：AIKernel/*/\*.o、各 overlay .o、built-in.a/vmlinux.a）。
- K1 复核方式（只读）：`tools/objtool/objtool check [--backtrace] AIKernel/core/ai_telemetry.o`（及全部 overlay/AIKernel .o 批量）；单文件秒级，全量预计 <10 分钟。可先 `objtool --version` 确认，再对 AIKernel 91 源文件对应 .o 全跑一遍并留 diff。

### 5.2 KASAN 构建预算（L1 实测：8 核 / 7.7GiB 内存 / **/ 只剩 16G**（80% 用） / 无 ccache / gcc 11.4.0）

- 全量 KASAN(generic) 构建：对象体积 ~2-2.5×，**必须用独立 O= 输出目录**（防污染 #62 树 + 便于清理）；预估新增 4-8G 磁盘、8 核全量 2-4 小时（正常全量估 1-2h；无精确历史耗时记录，增量日志无数值）。
- **磁盘是主要风险**：16G 余量下 KASAN 全量 + 解压干净源（tar.xz 解包 ~2-3G）会非常紧，必须边构建边 `df` 监控、构建后即清。
- qemu TCG + KASAN：启动慢 2-4×，短时引导测试可接受（历史 qsmoke 单轮分钟级）。
- **更轻的替代（按性价比排序）**：
  1. **KFENCE**（HAVE 已备，config 一行，运行时近零开销，qemu 长跑可行）；
  2. **UBSAN**（ARCH_HAS_UBSAN=y；注意 kernel-overlays 已有 lib/ubsan.c 埋点——开 UBSAN 会激活它）；
  3. slub_debug 运行时参数（SLUB_DEBUG=y 已开）；
  4. DEBUG_LIST / PROVE_LOCKING（lockdep）单独构建（开销大，qemu 专用）。
- KASAN 无法只编 AI 路径（全局插桩）；「AI 相关路径优先」的现实做法 = KASAN 全编 + qemu 里只跑 AI 压测（/sense /act 循环 + KUnit）。

### 5.3 静态分析工具（command -v 实测）

| 工具 | 状态 | 备注 |
|---|---|---|
| sparse | **有**（/usr/bin/sparse） | 可对 AIKernel/ 与 overlay .c 跑（审计阶段 `make C=2` 目标编译或 standalone；本摸底未跑） |
| pahole | **有** | BTF/DWARF 结构核查 |
| objtool | **有**（树内已构建） | 见 5.1 |
| Coccinelle (spatch) | **无** | 需 apt 安装（网络可用性未验证，拍板点） |
| smatch | **无** | 同上（或 git clone 构建） |
| gcc | 11.4.0 | 6.18.39 全量构建实证可用 |

---

## 6. 长稳数据源现状

### 6.1 已有的长稳证据（真实积累）

- **stability.jsonl**（`~/aikernel-longterm/evidence/stability.jsonl`，**K1 最重要输入**）：
  - 采集器：L1 经 SSH 每 300s 轮询生产 VM **⟨ADDR-1⟩**（"⟨VM-1⟩"）；soak-start 记录 2026-10-20 21:25 启动（当时内核 **#59** a50cafa6，idle 24h 窗口）。
  - 现有 3,413 行 = **2,417 个好样本**（2026-10-20 13:10 → **2026-10-31 13:33**）+ **996 行采集错误**（此后 .138 `No route to host`，VM 失联至今——只读发现，未去碰 .138）。
  - 字段：wall/TS/UP/LOAD/MEM/SWAP/DISK/FAILED/SERV/RSS/NPROC/TRACESZ/**DMESG**（dmesg 错误计数）/JERR/LISTEN。
  - 质量信号：好样本窗口 FAILED=0、四服务 active、**DMESG=0**（无内核错误日志）、最后好样本 UP=698,067s（**连续 8.08 天无重启/无崩溃**，期间含 #59→后续版本）。
  - 汇总器现成：`~/aikernel-longterm/soak_report.py`（按起始时间汇总窗口）。
  - **缺口**：#61/#62（10-31 后）零 soak 数据；.138 失联原因未知（K1 不能碰，需主会话决策新 soak 宿主）。
- **qemu 日志**：`~/iso-snapshot-w82/logs/`（11-01，#61/#62 安装/盘启全串口日志，含 AIKernel init 序列与 LSM 注册行）；`~/kunit_39_ktap.log`（KUnit 启动输出）；各波次 w*k-qemu*.log。
- **L1 宿主自身**：跑 Ubuntu 6.8.0-138-generic，**非** AI 内核（无 /proc/ai、无 AI 服务）——宿主侧无 AI 内核遥测。
- **/proc/ai/decisions|telemetry 真实积累**：只在 VM/qemu 内存在，无导出落盘流程（唯一相关：policy/chain_dir 因果链 CSV 导出目录 /var/lib/aikernel/causal_chains/，VM 内是否有存量未验证——.138 失联、.139 未探）。

### 6.2 可复用的压测路径（全部现成）

| 路径 | 打什么面 | 入口 |
|---|---|---|
| apic `/sense` 循环 | NETLINK_AI SENSE + 遥测 ring 读取 | aikerneld-api 273 步重放（T7 证据）+ 自写循环 |
| apic `/act` 循环 | ACT→ai_policy_execute→可控参数表 | 同上 |
| test_net_* 套件循环 | conntrack/NFLOG/nft/netlink | repo tests/（run_all 子集） |
| qsmoke diskboot 循环 | #62 启动/LSM/PSI 断言 | 宿主 qsmoke-alpha15.py |
| KUnit 启动自跑 | 6 套件内核态断言 | 引导参数去掉 kunit.enable=0 |
| LSM 注入压测 | /proc/ai/lsm/rules 批次写 + path deny | test_app_policy + B-117 qemu 脚本 |

---

## 7. 风险与需拍板点（设计阶段）

| # | 事项 | 风险/决策 |
|---|---|---|
| D1 | **磁盘余量 16G（80% 用）** | KASAN 全量构建（O= 目录 4-8G）+ 可能的干净源解压（2-3G）逼近上限。对策：KASAN 前先清理/确认、构建中 df 监控、用后即删；或先走 KFENCE/UBSAN。**需拍板：KASAN 全量 vs 轻量组合先行** |
| D2 | **「逐位一致」无产物级验证流程** | 现有只有行为主张 + MANIFEST sha256。补法现成：`~/linux-6.18.39.tar.xz`（上游原始包，已确认在）解包 → apply-overlays → 同 .config 双构建（AI on/off）→ bzImage/vmlinux md5 对比，成本 2 次全量构建。**需拍板：K1 是否含这个基线工程**（建议含，一次性还清 B-110 类欠账的地基） |
| D3 | **长稳数据断档** | 好数据止于 10-31（#59 时代，8 天无崩溃）；#62 零 soak；生产 VM .138 失联（不碰）。**需拍板：新 soak 宿主**（qemu 盘启循环跑 #62 on L1？还是等 .138 恢复） |
| D4 | smatch/Coccinelle 未装 | apt 安装需网络（未验证）。**需拍板**：装（spatch+smatch）还是只用手头的 sparse+objtool+gcc -fanalyzer（gcc 11 支持） |
| D5 | KUnit 在标准冒烟中被关（kunit.enable=0） | KUnit 覆盖从未进 qsmoke 主线。建议 K1 增一条 KUnit-enabled 引导冒烟 |
| D6 | qemu TCG 时长 | KASAN 内核 + TCG 启动 2-4×；qsmoke 全套已分钟级，可接受；避免长循环放 TCG |
| R1 | 树内 agent/ai 是旧副本（W78 182 工具；仓库 230） | 审计内核树时别把树内 agent 当现役用户态 |
| R2 | overlays README 两处小口径漂移 | ① mm/kasan/report.c 标 active 但 CONFIG_KASAN=n（按 mm/Makefile 该文件根本不编译）；② MANIFEST 实为 169 条目=151 .c + 18 非 .c（含 3 个 .pre-w6kfix 备份），README 文字说 168=152+16。K1 应先对账修正（低危，文档级） |
| R3 | .pre-w6kfix 备份文件混在 MANIFEST | mm/page-writeback.c/readahead.c/workingset.c 的旧备份是侵入面噪音，审计时要剔除 |
| R4 | 编译器版本旧（gcc 11.4 编 6.18.39） | 无证据有问题（构建 0 error）；但静态分析（sparse/smatch）对 6.18 新语法可能有兼容坑，预留排障时间 |
| R5 | 破坏性操作边界 | K1 只审计不改内核；任何 KASAN/静态工具构建均属「审计基建」，仍建议放独立 O= 目录并在结束后清理，保 #62 树逐字节不动（bzImage md5 可复核：a667e9160b23036a859ebc8a70aae62b） |

---

## 8. 自检对账

- [x] **overlay 行数对账**：AIKernel/ 91 个 .c/.h 共 **32,474 行**（L1 `find + wc -l` 总计实测）；分项 **.c(除 test/) 20,591 + .h 9,140 + test/.c 2,743 = 32,474** ✓（SYSTEM-ARCHITECTURE 的 19,332+9,058 为 W78/#60 旧口径，差值与 B-117 +705、W80 增量相符）。kernel-overlays **168 文件（README 口径 152 .c + 16 其他；MANIFEST 实测 169 行 = 151 .c + 18 非 .c，含 3 备份）**——两处口径漂移已登记 R2，建议审计阶段 reconcile。
- [x] **总闸有代码级证据**：ai_accessors.h（ifdef+static inline -ENOTSUPP 全文实读）、ai_telemetry.h:269-498（#else 空桩，23 处 static inline）、ai_sysfs.c:598-622（decision_inject __ATTR 默认 0）、ai_decision.c:10-23（三层开关 + 「总开关关=一次读即返回，与原生内核逐位一致」注释）、ai_lsm rules -ENODEV（B-117 记录+qemu 实测）。逐位一致的**产物级验证不存在**，已如实登记（§2.3/D2）。
- [x] **objtool/KASAN 段有 .config 实值**：§1.5 表（CONFIG_AIKERNEL=y 全开、OBJTOOL=y/UNWINDER_ORC=y、KASAN/UBSAN/KCSAN/KFENCE/PROVE_LOCKING 全 not set、DEBUG_INFO/DWARF5/BTF=y、KUNIT 相关=y）。
- [x] **长稳数据有实据**：stability.jsonl 3,413 行（2,417 好 + 996 错误），最后好样本 2026-10-31 13:33、UP 698,067s、DMESG=0。
- [x] **无密钥/密码值**：全文仅含 md5/sha256 校验和与文件路径（md5 本身即完整性凭据，非机密）；SSH 私钥路径 ~/.ssh/aikernel_ed25519 为既有任务书口径。
- [x] **只读纪律**：全程 SSH 只读命令（ls/grep/sed/cat/head/find/wc/md5sum/systemctl list/df/free/nproc/uptime）；未构建、未跑 qemu、未改 L1/仓库/内核树任何文件；未碰 ⟨ADDR-1⟩（仅发现其失联）；宿主侧只读 work/、docs/；唯一写入 = 本文件。

> 结论一行：K1 的输入面已摸齐——overlay 结构/总闸/接口面/测试基建/工具可行性/长稳数据全部有实据；两个最大缺口是「逐位一致的产物级验证流程不存在（材料已备，D2 可一次建成）」与「#62 零长稳数据（D3 需拍板新 soak 宿主）」。

