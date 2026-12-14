# AIKernel LTP-1 阶段性交付报告（alpha.9.0）

> **历史快照（alpha.9.0，2026-10-20）**；当前状态见 `reports/ALPHA12-RELEASE.md`（alpha.12.0，2026-10-23）。alpha.10/11 发布记录见 `ALPHA10-RELEASE.md`/`ALPHA11-RELEASE.md`。

时间：2026-10-20 21:15 +08:00
范围：LTP-1 从基线到 alpha.9.0 的稳定化、安全加固、系统逻辑完善与实机验收。
总控：本会话；子智能体：W62/W63/W64/W65/W66/W68/W69/W69B/W71/W72（均经独立复核）。

---

## 1. 交付物

| 项 | 结果 |
|---|---|
| ISO | `AIKernel-0.1.0-alpha.9.0-x86_64.iso`，**md5 db429d11ba3c4c7585581b837eeda377**，1,920,131,072 B |
| 内核 | 6.18.39 **#59**，bzImage md5 `a50cafa6285bbef0f0a2011923481d8f` |
| Agent | `ai`/`aikernel-shell` md5 `aa58b09f5437df477823aa64a20cfe9c` |
| 沙箱 | `aik-sandbox` md5 `2fff618051be53bd6187b96ad11c9206`（fresh proc + CapEff 仅 CAP_NET_RAW） |
| 注册表 | tools.json `a44f4045…`（130 工具）；tools-sandbox `e7f909d6…`（7 工具/57 命令）；openai `cdc362ed…` |
| 出厂语料 | `sme-seed.jsonl` 145 行，md5 `f48f8fcaf759974c0b91869dbc9355c5` |
| A/B | aik-upgrade `6d3392d2…`（commit 会把实测 try 镜像原子复制进版本槽） |
| 归档 | Windows/L1 顶层仅保留 alpha.9.0；alpha.5.6/6.0/7.0/7.1/8.0 在 `archive/iso/`，MANIFEST 第十三节 |

ISO qemu 验收：
- install **6/6**（installer banner / softdog / 安装完成 / BIOS / UEFI / powerdown）
- diskboot **6/6**（GRUB / #59 / softdog / watchdog / motd 9.0 / onboarding）
- contentcheck **29/29**（130 工具、4 sandbox、30 memory、全部 md5、seed 145 行合法、trace 目录、softdog、#59 内核）

---

## 2. 质量指标（最终基线）

最终 50 条人类式场景（`fix-w72/final50`，VM #59 + aa58b09f + ctx 32768）：

| 指标 | 结果 | 目标 |
|---|---|---|
| M1 成功率 | **50/50 = 100%** | ≥95% |
| M2 P95（常规） | **27.9s**（全部 32.5s，max 47.4s） | ≤60s |
| M3 工具成功 | 266/297 = **89.56%**；排除策略拒绝 **90.17%**；自动纠正后有效约 97.5% | ≥98%（原始口径仍受模型首次参数服从影响） |
| M4 上下文 | 0 条预算告警；router 最大 **32/130**；one-shot 无压缩 | 0 超预算 |
| M5 trace | **51/51 = 100%** 完整；0 泄漏；53/53 问题匹配 | 100% / 0 |

20 轮长会话（`fix-w72/workday2`，两次进程、同会话恢复）：
- 20/20 完成、0 卡死；P50 11.3s / P95 **26.5s** / max 30.4s
- 最大上下文 **86%**，无 >100%，无 999% 提示符
- 压缩 5 次（T08/T11/T14/T17/T20），**无连续压缩**；T11/T19 上下文回忆（报告标题/暗号）全过
- 沙箱、文件、权限拒绝断言全过

遥测与稳定性：
- #59 稳态 **10ms** 排空；环占用 ≥1/4 → 2ms；启动 5s 内 2ms
- 8 CPU 满载 + 4 万进程派生 + find 扫描 30s：`dropped=0`（t0/t1 均 0），resyncs=0
- 冷启动 `dropped=0 predrain=0`；FAT dirty 告警已 fsck 清除
- 沙箱 VM 回归：99/99 两轮、10×3 并发 30/30、零目录/挂载/cgroup/进程残留；CPU/内存/PID 限额生效
- 沙箱子智能体实机编程：`python3` 输出 323、`gcc` 产出 ELF、`dispatcher_exit=0 task_status=completed`，焚区后宿主零残留

记忆检索（生产 VM 70 查询）：
- Top-1 46.2% → **84.6%**；Top-3 60.0% → **96.9%**；组合配方 0/8 → 8/8；工具检索 Top-3 95.6%

---

## 3. 关键修复

### 3.1 发布/内核
- **A/B 致命缺陷**：commit 只改 `stable_entry`，不复制 try 镜像，重启会静默退回旧内核。已修并连续用 #56/#57/#59 验证（stable 槽 md5 与 try 一致，二次重启仍新内核）。
- **遥测**：启动期无消费者窗口、并发读者撕裂、重负载环满；#55/#57/#59 分三步收口，最终压力测试 0 丢失。
- **netlink**：URELEASE 死槽清理、sock 引用、SENSE 错误回写、portid 0 拒绝；SRCU 保护 runtime 回调生命周期。
- **CFS_BANDWIDTH** 启用，沙箱 CPU 配额生效。

### 3.2 安全（用户红线：防 AI 越权）
- W1 执行面：`sed --sandbox`、tar 危险执行选项拒绝并升 W2、symlink/realpath 写校验、`sys_shell` W2+TTY。
- 97 条 exec 命令全量风险审计（52 R/13 W1/32 W2），183 条用例；R 只读承诺覆盖 sort/uniq/date/dmesg/hostname/smartctl/blkid/ip netns exec/ethtool/journalctl 等。
- 沙箱 fail-closed：受限表缺失/含 W2 直接拒绝，绝不回退 130 主表；跨区 destroy 禁止；W2 不受 `-y` 影响。
- 沙箱深度：fresh procfs（宿主 PID 不可见）、CapEff `0x1ffffffffff → 0x2000`（仅 CAP_NET_RAW）、NoNewPrivs、cgroup 限额、崩溃回收、产物导出边界。
- 沙箱内允许 `python3/gcc/cc/which`（W1，受限表 0 W2），分生子智能体可真实编程。

### 3.3 Agent 正确性/体验
- 工具结果 `%s`/`compact:` 污染根因＝Makefile 头依赖 no-op 导致枚举错位；已修 `-MMD -MP` + clean 重建。
- Ctrl-C：生成中取消 0.10-0.16s 回提示符，空闲清行不退出；trace `cancelled`。
- exec_run 参数契约、stdin 别名、写后回读、结构化错误、同轮自动纠正一次。
- 压缩：target 55%、保留 2 轮原文、冷却 2 轮；恢复不再 kept=0。
- 轮数 8→12 + 无工具收尾；提示符实时上下文/钳 100%；router 上限 32。
- 白名单补 systemd-analyze/getent/gcc/cc（/tmp）；PSI 能力探测；`--version`/help 收口。
- 死副本清理（4.25MiB）与架构矩阵文档；`aik-upgrade` 出厂修复。

---

## 4. 未解/下一阶段

1. M3 原始口径 89.6%：模型首次参数不服从仍占多数（自动纠正兜住）；可继续优化 schema/提示或把“有效成功率”作为主指标。
2. SME `total_hits=0`：检索命中计数未累积，待确认服务端回写语义。
3. 沙箱未引入 user namespace：CapEff/proc 已收口，内核漏洞仍是残余面。
4. R 命令资源型 DoS（ping/find /、grep -r /）依靠 30-120s 超时，无 CPU/网络配额。
5. 两棵树（Windows 草稿 / L1 正典）未合并，需用户决策；L1 为权威。
6. trace 目录约保留 20 个文件，长会话训练数据轮转策略待定。
7. **24h soak 自 2026-10-20T21:13 起**，L1 `~/aikernel-longterm/evidence/stability.jsonl`（300s）持续采样；窗口结束后按“有效连续窗口”复核。
8. 桌面系统版（greetd/cage/systemd 双目标/desktop.* 工具）尚未开始，属下一阶段。
9. L1 构建脚本含明文 sudo 凭据（已 chmod 700/600）；建议轮换密码并改受限 sudoers。

---

## 5. 证据索引

- 计划/账本：`longterm/PLAN.md`、`longterm/BUGS.md`
- 子智能体报告：`longterm/reports/W62.md` … `W72.md`、`W70-workday.md`
- 最终 50 场景：L1 `~/mbedtls-trim-evidence/logs/fix-w72/final50/`
- 长会话：L1 `~/mbedtls-trim-evidence/logs/fix-w72/workday2/`
- ISO 冒烟：`longterm/reports/fix-w73/{install,diskboot,contentcheck}.log`
- 安全：L1 `~/mbedtls-trim-evidence/logs/fix-w69/`（含 183 case 风险表）
- 沙箱：L1 `~/mbedtls-trim-evidence/logs/fix-w64/`、`fix-w71/`
- 稳定性：L1 `~/aikernel-longterm/evidence/stability.jsonl`、`soak-start`
- 归档：`archive/MANIFEST.txt` 第十三节
