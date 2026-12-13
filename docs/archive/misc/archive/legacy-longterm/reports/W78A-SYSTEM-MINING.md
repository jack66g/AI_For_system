# W78 前置 · 系统全量只读深挖报告（W78A-SYSTEM-MINING）

- 日期：2026-10-25（波次 W78 前置侦察，用户指令：只读分析，挖掘一切还能接 AI 的面 + 内核优化/工程化点 + 接口组合玩法）
- 执行方式：总控侦察 + 4 路子智能体（K 内核侧 / N 网络面 / T 工具组合 / U 用户态出厂面）+ 总控亲核关键论断
- **全程零修改**：L1 / VM / 宿主 / 仓库均未动；本文件为本波唯一新增产物（分析账本，非系统改动）
- 亲核记录：本报告所有 ⭐ 标记论断均经总控独立命令复核，非子智能体自报

---

## 一、系统现状全景：三层 AI 面 + 服务面

```
第 1 层  上游埋点层（kernel-overlays，168 文件）
         方式：主线文件体内插 1-3 行 ai_* 调用；零物理拆分（对上游同步友好）
         性质：遥测发射为主 + 3 处门控行为修改（oom badness/sched 注入/readahead 档位，
              均经 /sys/kernel/ai/decision_inject 总闸，关=与原生逐位一致）
              + 门控访问器 include/linux/ai_accessors.h（AI 写内核状态唯一入口，7 个）
第 2 层  in-kernel AIKernel/ 子系统（⭐ 亲核：19,332 行 .c（不含 test/）+ 9,051 行 .h）
         core/ 中枢：遥测 per-CPU 无锁 ring（<100ns 预算）、决策执行 ai_policy_execute、
         可控参数表 27 个、因果链、sysfs/procfs/cgroup
         12 个子域目录（sched/mm/net/vfs/io/power/interrupt/lock/time/security/bpf/test）
         接口面：/sys/kernel/ai/*、/proc/ai/*、NETLINK_AI=31（SENSE 免权限/ACT/REG/EVENT）、
         ai.* 启动参数、ai cgroup 控制器、KUnit 6 套件 37 用例
第 3 层  用户态 agent/ai/（aikernel-shell 4.4MB 静态 ELF）
         18 条 REPL 命令；156 工具 / 9 域 / 13 通道 / 4 风险档（⭐ 亲核 tools.json：
         aicore 40 / memory 30 / res 23 / desktop 20 / netsec 16 / sysadmin 10 / fs 8 /
         model 5 / sandbox 4）；SME 检索激活（常驻 8 件、上限 32、双模式）；
         lease D0-D4 闸门链 + 写前审计 + clarify 2.0（7 规则+评分探测器）
服务面   systemd：aikernel-api(8761)/aikernel-memory(8000)/sme-seed/ollama(11434)/
         aik-desktop(8091) 五件 AI 服务 + dbus/ssh/nftables/networkd/resolved + 10 timers
```

三层职责：**第 1 层采集与放行，第 2 层汇聚与钳制，第 3 层智能与授权**。这个骨架与
"系统只是辅助 AI，AI 即是系统"完全同构，问题不在骨架，在于若干"最后一段线没接上"。

---

## 二、还能接 AI 的面（按价值排序）

### A. "被推即应"事件面 —— 最短路径，六条流全部"内核就绪、工具未封"

| # | 流 | 内核态 | 用户态现状 | 接法 |
|---|---|---|---|---|
| A1 | NETLINK_AI EVENT 异步推送 | 已实现（policy/model 类别，ai_netlink.c:445） | client 库已有 ai_nl_send_reg/recv（runtime/netlink/），cmd_netlink 只有 reg 没有 listen ⭐ | 封装成 `event_listen` 工具（R/D1） |
| A2 | 进程事件流 | CONNECTOR+PROC_EVENTS=y ⭐ | 零消费者 | `proc_watch`（fork/exec/exit/uid 流，R/D1） |
| A3 | 任务延迟记账 | TASKSTATS+TASK_DELAY_ACCT=y ⭐ | 零消费者 | `taskstats_sample`（per-task CPU/mem/io delay） |
| A4 | 包级证据流 | NETFILTER_NETLINK_LOG=y ⭐ | 零消费者 | `nflog_dump`（带采样率，攻击取证） |
| A5 | 网络拓扑变化 | rtnetlink 组播 | 零消费者 | 订阅 RTNLGRP_*（地址/路由/链路变化） |
| A6 | 设备插拔 | KOBJ_UEVENT | udevadm/dbus 均不在白名单 ⭐ | `udev_monitor`（R/D0-D1） |

**意义**：这六条流 + 现有 clarify/authorization = AI 从"被问才查"（轮询式全知）升级
"被推即应"（事件式全知）。这是通往"AI 即是系统"语义上最贴切的一步，且全部只读、
全部走既有 lease/audit，零新增权限面。

### B. 内核 config 级解锁 —— 一次重编解开一串（全部 ⭐ 亲核 .config）

| 项 | 现状 | 解锁什么 | 成本 |
|---|---|---|---|
| DEBUG_INFO_BTF | **DEBUG_INFO_NONE=y 锁死**（pahole 125 已装） | ① sched_ext（AI 用 BPF 接管调度的正路，现被 BTF 依赖永久锁死）② 外部 BPF CO-RE 工具链 ③ AIKernel/BPF 的 bpf_ai_query helper 真正可用 | bzImage +1-2MB |
| CONFIG_PSI | 未开 | 内存/CPU/IO 压力度量 = AI 调度/内存决策最直接输入；顺带激活 psi.c 里 8 处已埋但休眠的钩子；3 个已注册的 pressure 工具立即从 unavailable 变活 | 小 |
| CONFIG_FANOTIFY | 未开（inotify 有，仅目录级） | 全系统文件事件流（含 mount 级 + permission 事件）= "AI 对文件系统全知"关键缺口 | 小 |
| INET_DIAG 家族 | 未开 | ss 全量连接表（现 T3 测试已在用 ss 但能力受限） | 小 |
| WireGuard / kTLS / AF_XDP | 全未编 | AI 自建跨网加密通道 / 内核 TLS 卸载 / 高速包通道 | 按需 |
| KSM / ZRAM / ZSWAP | 未开 | AI 内存腾挪缺快速页池（mm.swappiness 参数已 real 却无 zram 可收放） | 小 |
| **lsm=ai 启动参数** | **非 config 问题：grub 模板 lsm=ai 计数=0** ⭐（w6i-tools/init:270,274 只有 ai.enabled=1；CONFIG_LSM 串无 ai） | AI LSM 的 file_open/ptrace/task_kill 真实拦截（46 个 sec.* W2 工具现在只改纸面决策表，出厂即休眠——与"安全是防意图篡改"红线相关的最大单点错位） | grub 模板两行 + QEMU 验证与 apparmor 共存顺序 |

### C. 网络执行面三缺口（"网络接入 AI"的执行侧）

1. **rtnetlink 写**（接口/地址/路由管理）：内核全支持，现在只有 exec `ip` 兜底。
   对齐 net.qdisc 范式做 net.iface/net.addr/net.route 可控参数（apply 提交+worker+回滚）。W2。
2. **nftables 事务编排**：从 config_write 整文件覆盖升级为规则级 add/del + `nft -c`
   dry-run + 运行时/持久化双向同步。锁死风险走 AI 识别→暂停→授权者确认（SSH 放行是硬闸）。W2。
3. **TLS 入站面（mbedtls 反向能力）**：⭐ 亲核 mbedtls-trim.h:46 `#undef MBEDTLS_SSL_SRV_C`
   ——服务端整体被裁，AI 目前是纯出站客户端，没有任何入站安全面。回开 SSL_SRV_C
   （b2-b5 批次回归基建现成）+ mTLS = **授权远程模型/操作者安全接入 AI 的唯一通道**，
   直接回应"网络也可以接入 AI"。配套：私钥解析在 B3 裁剪后的存留需先核（N 路存疑项③）。
4. 次级：tc class/filter 精细整形（内核 NET_CLS 全在、AI 只能换根 qdisc）、conntrack
   flush、WireGuard 隧道、策略路由 rule。
5. 白名单修正（⭐ 亲核 gen_registry.py）：ping/ping6/traceroute **已在**（W1，:1276/:1290，
   N 路此点过时）；缺口为 nc、openssl s_client、sshd（combo-5 语料写"sshd -t 预检"但
   白名单无 sshd——内部矛盾，T 路发现）、networkctl、loginctl、lsof、dig/nslookup、udevadm、dbus-send。

### D. 用户态编排面

1. **cron 断链**（⭐ 亲核）：exec 白名单有 crontab(W2) 但出厂根本没有 cron 守护
   （/usr/sbin/cron 不存在）。建议弃 cron 改 `schedule_create`（systemd transient timer，
   OnCalendar 对齐现有健康/备份 timer 风格，W1/D1）——"AI 编排定时任务"是自治闭环刚需。
2. **服务编排语义化**：systemctl(W2) 已有但无 enable/disable 语义工具、无 unit 结构化
   视图；补 `service_enable/service_disable`（W2/D2）+ **"出厂服务拓扑"语料**（现 SME 只有
   接口语料没有服务拓扑记忆——AI 应该天生知道自己身上跑着哪 6 个 AI 服务）。
3. aikd 数据管道（NETLINK_AI→Parquet）**未出厂**（⭐ 亲核：rootfs 无 aikd、无 pyarrow）。
   若要求"感知数据自产自学"需决策出厂带 aikd（+40MB pyarrow）或开发机专用。
   建议：与 A 路事件网关合并考虑——aikd 重启为"事件网关 + 数据管道"双职。
4. 次级：networkctl(R)、loginctl(R)、journalctl 已在、apt/dpkg 已接（W2）、用户管理已接（W2）。

### E. 宏工具机会（第 157+ 件，零风险纯聚合先行）

psi_snapshot（5 采样并 1 消时点漂移）/ service_doctor / disk_hogs / kernel_ai_healthcheck
/ baseline_diff / ip_ban_verified（封禁后复查消失判据）/ process_quarantine（freeze+rlimit+signal 三连）
/ model_verify（bit-exact 一步回）/ sysctl_batch_rollback / **event_listen** / proc_watch。
前六个全 R/D0 免确认，可立即做。

---

## 三、函数接口组合玩法

### 已有 12 范式（T 路带证据核实，代表例）
写前读旧值→审计→写→回读（sysctl_set executor.c:762）；语法预检+整文件回写（nft -c）；
采样→定位→单参小步→复采→回滚（combo-3）；内核模型 bit-exact 闭环（combo-7）；
决策注入闭环（enable→think→decisions→outcome→rollback，按 decision_id）；
沙箱分身链；SME 激活链（memory_search 命中→tools 扩入下一请求）；动态风险分级链
（192 用例回归）；诚实安装链（model_install 失败绝不假成功）；probe 降级指引。

### 12 个跨域剧本（已全有 8 个 / 缺件 4 个）
全有：高延迟进程让路、OOM 前置防御、内核决策调参闭环、隔离区编程+沉淀、双层模型上线、
磁盘守护、桌面演示自动化、决策可解释审计。
缺件：网络攻击自防御（缺事件驱动触发+NFLOG 报文取证）、服务自愈（缺 sshd 白名单）、
事件驱动应急（缺 event_listen 封装——client 库就绪）、conntrack 事件流（内核侧待确认）。

### 总控增量想法（不偏离"系统辅助 AI、AI 即是系统"）
1. **统一组合语法**：把"感知→诊断→决策→执行→验证→沉淀(memory_add)"六段显式化为
   9 域通用组合语法，写进区头语料——12 个范式本已隐含，显式化后模型组装新剧本有模板可循。
2. **事件网关收口**：A 路六条流不要各做各的工具，收进一个常驻网关（aikd 重启版）：
   去重/分级/按相关性注入 ask 会话。一处实现，全部流受益。
3. **语料先行元能力**：未编能力（fanotify/wireguard/inet_diag/sched_ext）先入 SME
   "能力事实条目"（"本机未编但可开"）→ AI 自己发现能力缺口→向授权者请求解锁。
   这让"能力全量入库"从现状扩展到未来，是开放系统哲学的自然延伸。
4. **事件×沙箱**：高危事件的第一响应分析丢 sandbox 隔离区跑（复核可疑文件/流量样本），
   结论再走正常闸门——自治而不越权。
5. **域联动激活**：激活 netsec 时预激活 memory 域（攻击处置必留档）；
   router_activate_from_sme 已有钩子，只差联动规则。

---

## 四、内核工程化 / 文件编排（用户点名："文件编排更容易懂的那种工程化"）

按优先级（只建议，本波不动）：
1. **AIKernel_Docs/ 失真快照**（13 份全停 2026-08-13，74 工具口径，生成器已随 W7S 删除，
   现役链零消费者）→ 归档或冻结标注，消除最大事实性失真源。
2. **MANIFEST 加 active|dormant 列**：~13 个 overlay（psi/ksm/ext/kvm×4/kfence 等）在当前
   config 下永不编译，README"168 文件完整侵入面"口径未区分活/眠。
3. **Kconfig 命名纠缠**：AI_AGENT / AIKERNEL_AGENT(+CORE/SHELL/CLOUD/LOCAL/STREAM) /
   AIKERNEL 三组符号字面不可分；agent/ai/core/ai_core.c 只贡献一个与 /proc/ai/status 重复的
   /proc/aikernel 文本页 → 并入或删；agent 菜单更名 "AIKernel Userspace Agent"；
   两个平级 menu 合并为单一 AIKernel 菜单（kernel/userspace 子菜单）。
4. **入门路径挂号**：AIKernel/ARCHITECTURE.md（质量高）在内核顶层 README 显式挂号，
   把散在源码注释里的"文档滞后于 w63/w66"滚动记录集中到该文件末尾。
5. **构建链三处分散**（apply-overlays.sh → 内核构建 → build-rootfs.sh → w73-build-iso.sh）
   → repo build/ 放总 README 画清流水线。
6. **工程债清理**：3 个 .pre-w6kfix 备份文件移 longterm/evidence；.o/.cmd 产物出源码树
   （.gitignore）；vmlinux.unstripped(114MB) 保留策略成文。
7. 出厂卫生（U 路发现，⭐ 亲核）：/opt/sme 属主 ⟨USER-1⟩（应 root）；/opt/w7s/tools.json
   陈旧副本（md5 15e2a297 ≠ 现役 eca27399）误导源；serial-getty root 自动登录暴露面留用户决策。

---

## 五、内核优化（诚实评估）

- bzImage 16.8MB / vmlinux text 34.8MB。可裁：DRM_I915（目标环境只有 vmwgfx/bochs 需要）
  + SND 全家 20 项 + WLAN/CFG80211 死重（无任何实际 wifi 驱动）+ 7+ 物理网卡 + KEXEC/
  CRASH_DUMP/HIBERNATION/PM_DEBUG ≈ bzImage -3~5MB。建议"profile 双 config"而非一刀切
  （真机安装盘兼容口径）。
- 调试设施全关（KFENCE/KASAN/KMSAN/KCSAN/UBSAN/LOCKDEP）——**这是对的**；唯一小污点 PM_DEBUG=y。
- boot 链已多轮打磨（w63 把无消费者窗口 1.7s→数百 ms），再榨空间在 BTF 解锁不在启动链本身。
- KVM=n 但保留 4 个 KVM overlay 文件：留（未来嵌套虚拟化试点）或删，需拍板。
- w6kfix 备份与 W7K shrink_folio_list NULL 修复史说明 mm 埋点曾引入真实崩溃——但每处修复
  均有 KUnit/生产实测佐证，质量信号良好，不是负资产。

---

## 六、优先级路线建议（供拍板，全部能力入库走同一 D0-D4 闸门）

- **P0（零风险纯增益，不动内核）**：event_listen 封装 + 宏工具 R/D0 批（6 件）
  + 白名单补齐（sshd/networkctl/loginctl/lsof/dig/udevadm/dbus-send 只读档）
  + crontab 断链处置（schedule_create）+ /opt 两处卫生。
- **P1（一次内核重编解开一串）**：BTF + PSI + FANOTIFY + INET_DIAG + grub 模板 lsm=ai
  （QEMU 先验证 ai 与 apparmor 共存）。一个 config diff + 两行模板，五件能力同时上线。
- **P2（执行面升级）**：rtnetlink 写（net.iface/addr/route）+ nft 事务编排
  + mbedtls SSL_SRV_C 回开（带 b5 回归）——AI 的"网络器官"补完。
- **P3（工程化编排）**：文档冻结/归档 + MANIFEST active 列 + Kconfig 合并 + 构建链 README。
- **P4（长线）**：sched_ext A 轨试点、aikd 事件网关+数据管道出厂、WireGuard、语料先行元能力。

---

## 附录：证据锚点（关键项）

| 论断 | 锚点 |
|---|---|
| CONFIG_LSM 无 ai | .config `CONFIG_LSM="landlock,...,apparmor,ipe,bpf"` |
| grub 无 lsm=ai | w6i-tools/init:270,274（仅 ai.enabled=1 kunit.enable=0）；grep lsm=ai 计数 0 |
| BTF 锁死 | .config DEBUG_INFO_NONE=y + PAHOLE_VERSION=125 |
| PSI/FANOTIFY/INET_DIAG/WG/KSM/ZRAM/TLS/XDP/CGROUP_BPF/NET_ACT_BPF 未编 | .config not set（本次全 grep 复核） |
| PROC_EVENTS/TASKSTATS/TASK_DELAY_ACCT/NFLOG/NF_CT_NETLINK/CONNECTOR 已编 | .config =y（本次全 grep 复核） |
| mbedtls 服务端被裁 | agent/ai/config/mbedtls-trim.h:46 `#undef MBEDTLS_SSL_SRV_C`；消费方 cloud/http/http_client.c（48 处 mbedtls_ssl_ 引用） |
| 事件最后一公里 | ai_nl_send_reg 在 runtime/netlink/ai_netlink_client.{c,h} + cmd_netlink.c；cmd_netlink 无 listen 子命令 |
| in-kernel 规模 | AIKernel/ .c 19,332 行（不含 test/）+ .h 9,051 行 |
| 工具面 | tools.json 156 件 9 域（aicore40/memory30/res23/desktop20/netsec16/sysadmin10/fs8/model5/sandbox4） |
| ping/traceroute 白名单裁决 | gen_registry.py:1276(ping,W1)/:1290(traceroute,W1)；sshd/nc/networkctl/loginctl/lsof/dig/udevadm/dbus-send/top/openssl 缺席 |
| cron 断链 | /usr/sbin/cron 不存在；白名单 crontab(W2) 在 |
| /opt 异常 | opt/sme 属主 ⟨USER-1⟩；opt/w7s/tools.json md5 15e2a297≠eca27399 |
| aikd 未出厂 | rootfs 无 /usr/local/bin/aikd，dist-packages 无 pyarrow |

### 四路存疑项与裁决记录
1. N 路"ping/traceroute 不在白名单"——**裁决：T 路正确，已在（W1）**，N 路读旧表。
2. XFRM_USER 配置态——未决（grep 截断），下波接手时补查。
3. mbedtls 私钥 PEM 解析在 B3 裁剪后存留——未决，回开服务端前必核。
4. 无 inet_diag 时 ss 实际回退能力——未决。
5. KVM overlay 4 文件去留、serial-getty autologin 去留——用户决策项。
