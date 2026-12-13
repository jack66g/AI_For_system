# AIKernel 缺陷账本（LTP-1）

更新时间：2026-10-24 文档通查（W77g）+08:00
口径：P0 阻断发布；P1 日常使用阻断；P2 功能/数据正确性；P3 体验/文档。
状态：open / fixed / verified / deferred。

| ID | 级别 | 状态 | 摘要 | 证据/修复 |
|---|---|---|---|---|
| B-001 | P0 | verified | `aik-upgrade commit` 只改 `stable_entry`，不把 try 内核复制进版本槽；重启会静默退回旧内核（本次发现稳定槽指向 58819a3e，而运行的是 #47 next 镜像） | 修 `cmd_commit`：健康检查后 md5 校验并原子复制 try→`vmlinuz-aikernel-<label>`，备份旧件，记录 `stable_md5`；#56 提交后 `/boot/vmlinuz-aikernel-56`=3f1729b1，重启验证 #56 |
| B-002 | P1 | verified | 空闲 Ctrl-C 静默退出；生成中 Ctrl-C 杀整个 shell/SSH | W65：SIGINT handler + 取消标志 + fd shutdown；PTY 0.10-0.16s 回提示符；W66 场景 rob-03 通过 |
| B-003 | P1 | verified | 沙箱工具结果被 `compact:`/`%s` 污染（alpha.8.0 二进制） | 根因：Makefile 头依赖规则 no-op，`executor.o` 与 `lang.o` 枚举错位；W65 修 `-MMD -MP` + clean 重建；新二进制沙箱结果干净 |
| B-004 | P2 | verified | `exec_run` 静默忽略 `stdin/stdin_data`，tee 写 0 字节仍报成功 | W65：键白名单/别名/写后回读；file-01 verify 通过 |
| B-005 | P2 | verified | 工具参数契约差（整串命令塞 `command`），M3 88.2% | W65：结构化 E_PARAM + USAGE/AVAILABLE + 每轮最多一次自动纠正；待 50 场景复测 M3 |
| B-006 | P2 | verified | 白名单缺 `systemd-analyze/getent/gcc/cc` | W65 生成器补入；gcc/cc 限 /tmp W1；diag-04 通过 |
| B-007 | P2 | verified | `/proc/pressure` 不存在但 PSI 工具仍可调用 | W65：probe/available 过滤 + 明确 unavailable；VM 实测 available=0 |
| B-008 | P3 | verified | `TERM=dumb` 多行粘贴逐行成 ask | W65：`repl_paste.c` 合并；3 行→1 请求 |
| B-009 | P2 | verified | 启动期/重负载遥测丢弃 | #57 2ms 启动快排空；#59 改为按环占用 2ms/10ms + 稳态 10ms；8 CPU 满载+4 万进程 30s 压测 `dropped=0`，稳定启动 `dropped=0` |
| B-010 | P3 | verified | sda1 FAT dirty 告警 | 安装 dosfstools，umount /boot/efi 后 `fsck.fat -a` 清 dirty bit；#59 启动 `FAT_CLEAN` |
| B-011 | P2 | verified | 沙箱 CPU 限额受 CFS_BANDWIDTH=n | #56 启用；VM 99/99，cpu.max 生效 |
| B-012 | P2 | mitigated | 沙箱 /proc 为宿主 procfs、保留 CAP_SYS_ADMIN | W71：fresh procfs + CapEff 0x2000（仅 CAP_NET_RAW）+ NoNewPrivs；QEMU/VM 回归通过；user namespace 未引入 |
| B-015 | P2 | verified | ctx_len 8192 导致预算 250% | VM/factory 将调 32768；diag-05 250%→无告警；workday 最大 85% |
| B-024 | P3 | open | SME total_hits=0（与 B-023 同题，账本去重：以 B-023 为准） | 待确认 SME 命中回写语义 |
| B-025 | P2 | verified | 压缩抖动/恢复 kept=0（早期行，后续同号行已验证） | 后续行：workday2 5 次压缩无连续、T11/T19 通过 |
| B-026 | P1 | verified | 沙箱子智能体不能编译/跑 python | W72 受限表加 python3/gcc/cc/which；实机沙箱内 python3→323、gcc→ELF，焚区零残留 |
| B-027 | P2 | verified | 提示符累计 999%（早期行，后续同号行已验证） | 后续行：workday2 无 999%，max 86% |
| B-028 | P2 | verified | 8 轮上限无最终结论（早期行，后续同号行已验证） | 后续行：12 轮+收尾；workday2 T17 5 轮完成 |
| B-029 | P2 | verified | W69 误伤 `systemctl --failed`/`curl -o /dev/null` | W72 风险矩阵 191 cases，只读恢复 R |
| B-030 | P2 | verified | router 激活 74/130（早期行，后续同号行已验证） | 后续行：final50 最大 32/130，默认 7 保留 |
| B-031 | P1 | mitigated | L1 构建脚本明文 sudo 凭据 | 已 chmod 700/600；建议轮换密码 |
| B-014 | P3 | open | trace schema 无 `status` 字段，取消记 `turn_end.end_reason=cancelled` | W68 建议 schema 收口，未改 trace |
| B-017 | P2 | closed | 两棵树（Windows 草稿 / L1 正典）未合并 | 2026-10-22/23 关闭：git 源码仓库已建立（GitHub jack66g/AI_For_system，main+tag v0.1.0-alpha.11.0/12.0），L1 正典树为唯一源码事实、仓库按 manifest 同步，Windows 侧仅镜像/clone |
| B-018 | P3 | open | trace 目录只保留约 20 个文件，长会话训练数据会被轮转 | 保留/归档策略待定 |
| B-032 | P3 | accepted | `UI_DEFAULT_CTX_LEN` 仍 8192，出厂模板显式 32768 | 模板覆盖已注释说明；无需改代码默认 |
| B-033 | P3 | accepted | 沙箱未引入 user namespace | fresh proc + CapEff 0x2000 + NoNewPrivs 已大幅收口；内核漏洞仍是残余面 |
| B-035 | P3 | verified | 24h soak 自 2026-10-20T21:25（首样本 21:25:50）起，collector 300s；最终 2026-10-21T21:22:09 收口：**288 稳定性/271 telemetry，0 重启/0 failed/0 dmesg/0 dropped/resyncs/predrain，RSS 3820KB 平坦** | 2026-10-21T21:25 `soak_report.py` verdict PASS；证据 `fix-alpha10/soak-final.txt`、stability/telemetry.jsonl |
| B-016 | P0(ISO) | verified | 出厂 `aik-upgrade` 旧版（commit 不复制 try 镜像） | W73 工厂刷新为 6d3392d2；alpha.9.0 ISO contentcheck 通过；A/B #56/#57/#59 均验证 |
| B-019 | P2 | verified | 沙箱 spawn 完成后不 destroy 残留（早期行；后续同号行 mitigated，仍依赖模型服从） | final50 沙箱 5/5；后续行 W69 提醒+系统提示 |
| B-020 | P2 | closed | M3 raw 89.56%（266/297），excl denied 90.17%（早期行） | 2026-10-23 关闭：口径演进为契约纠正口径（B-082/B-078）——alpha.10 corrected 99.63%、alpha.11 契约 100%；raw 仅信息保留 |
| B-019 | P2 | mitigated | 沙箱 spawn 完成后模型不调用 destroy，`/sandbox/<name>` 残留（W66 全量 sb-02/sb-05 复现） | W69：spawn 结果追加销毁提醒 + 系统提示硬约束；仍依赖模型服从，需复跑验证 |
| B-020 | P2 | closed | M3 口径：W66 327 次调用 38 非 ok（后续同号行） | 同上：契约纠正口径已收口（B-082）；剩余个别首次参数不服从属模型行为，W79 继续 schema/提示硬化 |
| B-021 | P1 | mitigated | L1 构建脚本含明文 sudo 凭据（与 B-031 同题；已 chmod 700/600） | 建议轮换密码并改为受限 sudoers/凭据文件；W81 密钥管理收口 |
| B-022 | P1 | verified | R 命令写/执行面：sort/uniq/date/dmesg/hostname/smartctl/blkid/ip netns exec/ethtool/journalctl 等 | W69 round2 全 97 命令风险表 + 183 用例；VM 安装版 matrix ALL PASS |
| B-025 | P2 | verified | 压缩抖动/恢复 kept=0 | W72 target 55%、冷却 2 轮、保留 2 轮；workday2 5 次压缩无连续、T11/T19 上下文回忆通过 |
| B-027 | P2 | verified | 提示符累计 999% | W72 最近请求实时值；workday2 无 999%，max 86% |
| B-028 | P2 | verified | 8 轮上限无最终结论 | W72 12 轮 + 收尾请求；workday2 T17 5 轮完成、无 max rounds |
| B-030 | P2 | verified | router 激活 74/130 | W72 上限 32；final50 最大 32/130，默认 7 保留 |
| B-023 | P3 | open | SME `total_hits=0`：检索后命中计数未累积 | W66 观察；待确认 SME 命中回写语义 |
| B-036 | P2 | open | W75 全知审计（W76 后最终重跑）：97 对象读路径 96.9%（直连 89.7%）、结构化+语义 70.1%、typed 10.3%、写 93.3%；3 个无读路径（FS-10 quota、DISK-03 SMART、DT-06 输入历史）；33 缺口（P0=0/P1=13/P2=15/P3=5，关闭 3）；G-001/002/015 关闭，G-033 电源 501 开放 | `reports/W75-ACCEPTANCE-RESULT.md`；tools 150/8/seed166；语义化 70.1% 仍是 alpha.10 硬门禁，交 W77/W82 |
| B-037 | P2 | open | 生产 VM 缺 16 个注册命令二进制（ethtool/conntrack/smartctl/quota/repquota/pvs/vgs/lvs/aa-*/traceroute/setquota/crontab）；沙箱缺 6 个 R 二进制；VM `/proc/pressure` 不存在，3 个 PSI 工具 unavailable | W75 F-007/F-006；`crontab` 注册 bin `/usr/bin/crontab` 不存在（`/usr/local/bin/crontab` 只是 busybox 链接）；交 W81/W85/W84 |
| B-038 | P1 | verified | 桌面没有一等 `desktop.*` 工具：主题/壁纸/通知/聊天写入只能 `exec_run curl`（有效 W2，非 R 绕过）；窗口/输入/截图/剪贴板 API 404 | W76：20 件 `desktop_*`、tools 150/8、10/10（12/12）、工具层 56/0、全量 30/30、manifest 150/150；8091 loopback、power 501；`reports/W76-ACCEPTANCE-RESULT.md` |
| B-039 | P3 | open | 文档漂移：矩阵/文档计数与注册表脱节 | W75 F-008..F-011；2026-10-23 W77g 文档通查已重生成 OBSERVABILITY-MATRIX/CAPABILITY-GAPS（audit 脚本口径）并同步 ARCHITECTURE 系列入注记；CI 断言防复发仍留 W81 |
| B-040 | P2 | open | `/proc/ai/control` 27 参数是文本行，无 JSON/类型 schema；AI 可读但不可结构化推理 | W75 G-029；交 W82 语义层 |
| B-041 | P2 | open | 沙箱子会话 trace 未回收到父 session；父只拿到 stdout 尾部 4KB，子工具调用/拒绝/错误不进父 trace | W75 G-016；交 W80 |
| B-042 | P3 | verified | W75 初版误报“curl 顶层 R 可 POST 绕过 W2”；实际 `exec_dyn_scan` 对 `-d/-F/-T/-X/--data/--json/--request/-o` 等动态升 W2，测试表 20 条 W2 + 4 条 DENY | 主会话复核 `tools/executor.c:2915-2948` + `tests/exec_risk_cases.tsv`；W75 已修正 F-018/G-015/矩阵/报告，`--check` 仍 PASS |
| B-043 | P3 | closed | W74 开始时未先 `cp -a` 精确 `orig/` 基线 | 2026-10-23 关闭：git 仓库已建立（源码基线 tag v0.1.0-alpha.11.0/12.0），后续波次以 git diff 为权威口径；历史 W74 差异问题不再适用 |
| B-044 | P2 | open | W74 只拒绝撤销后的后续动作；进行中的 D3 外部命令不能强制中止/回滚 | W74 报告未解风险；MASTER-PLAN §5.1 的“进行中 D3 中止/回滚”未完全满足；W74b/W80 混沌测试 |
| B-045 | P2 | mitigated | root AI 可用 python3/apt 等任意代码通道写租约存储自签；路径黑名单只挡普通文件命令 | W74 报告未解风险；签名租约/独立 Broker 留 W83/W86；当前防注入意图/误操作，不防恶意 root AI |
| B-046 | P3 | mitigated | 租约无密码学签名；live 指纹 inode/size/mtime 可能漏检同秒等长改写；TOCTOU 窗口仍在 | W74 报告未解风险；W86 签名/TPM；W83 红队 |
| B-047 | P3 | open | D4 工具尚未进注册表（useradd/visudo/grub 只在 exec 语义分类）；`lease_request` 工具未实现 | W74 报告未解风险；W74b/W79；当前 D4 主要靠命令/路径分类 |
| B-048 | P3 | open | danger 映射是 `policy/ai_lease.c` 运行时表，未写入 `tools.json`/`gen_registry.py` 元数据（与 MASTER-PLAN §5.3 有偏差） | W74 报告；W75 矩阵可由代码推导；W75/W82 外部化到 manifest |
| B-049 | P2 | open | W74 gate 审计先记 `ALLOW`，executor 路径层随后 `E_PARAM_PATH` 拒绝；`tee /root/.aikernel/audit.log`/`/etc/x` 会出现 audit 行 ALLOW 但工具实际 denied，最终 tool_call trace 才准确 | 主会话验收发现；W74 报告已登记 `/etc` 顺序问题；W74b 把受保护路径/路径白名单预检前移，或补 final DENY 审计行 |
| B-050 | P3 | open | 旧 `ai_policy_gate_reason` 仍保留 assume_yes 旧语义，仅供单测/兼容 API；生产 executor 已不调用，但未来插件/新代码误用会绕过租约 | W74 报告；W74b 标记 deprecated/收敛到 lease gate；当前 grep 生产调用点为 0 |
| B-051 | P3 | mitigated | 非 root 同 UID 仍可改写自己的 `$HOME/.aikernel/audit.log`（DAC 限制）；root 与 `/var/log/aikernel` 已保护 | W74 hardening 报告未解风险；独立 append-only collector/远程审计留 W83 |
| B-052 | P1 | open | W76 Web demo 的“窗口/应用”是服务端虚拟状态，不启动宿主进程/真窗口管理器；AI 还不是真 OS 桌面操作者 | W76-R1；W84 接 greetd/cage/真 WM；W76 文档明确“不启动宿主进程” |
| B-053 | P1 | open | 8091 仅 loopback 但**无鉴权**：本机任意 uid 可调桌面控制面（窗口/输入/剪贴板/截图） | W76-R2；W83 加会话令牌/跨用户隔离；W84 绑定用户会话 |
| B-054 | P2 | open | Playwright/chromium 单点依赖（`~/.cache/ms-playwright`）；缺失时 screenshot 503，不伪造 | W76-R3；W81 锁版本/自检；W84 真桌面截图 |
| B-055 | P2 | open | 8091 demo 单点停机 → 桌面工具 `E_DESKTOP_UNAVAILABLE`；AI 核心/其他工具不受影响 | W76-R4；W84 系统桌面服务化；W80 混沌/停服测试 |
| B-056 | P3 | open | `desktop_power` D3 已注册，但 Web demo 无 logind 后端，固定 501 unavailable（不返回演示成功） | W76 G-033；W84 接 logind/真电源；当前保持 unavailable |
| B-057 | P1 | fixed | W76 `desktop_*` 只连 `127.0.0.1:8091`；W76b 已把服务打进 factory（`aik-desktop.service`，127.0.0.1:8091），VM 上 desktop 工具将可用；截图在 VM 为 503（无 Playwright），真 OS 桌面仍 W84 | W76b：factory `/opt/aikdesktop` + unit + aikdesk + state；L1 factory 43/43、真工具链 13 PASS + screenshot 503；alpha.10 VM 部署 2026-10-21T21:25：`aik-desktop` active/enabled、8091 仅 loopback、20 件 desktop_* 注册、state 700 aikdesk、screenshot 503、power 501；真 OS 桌面 W84/B-052 |
| B-058 | P1 | mitigated | W76 demo 只改了 L1；W76b 已复制 server/static/data/theme/catalog 到 factory `/opt/aikdesktop` 并装 `aik-desktop.service`；Playwright/chromium 默认不装（screenshot 503） | 2026-10-22 factory 刷新到 hotfix binary `547675eb`，desktop 70 文件/18MB、unit/diff 断言通过；新 alpha.10 ISO `8b951320…` 已构建；qemu install/contentcheck 重跑中；真 OS 桌面仍 W84 |
| B-059 | P1 | closed | 真实 qwen2.5:1.5b 评测已完成：文本 **20/20（100%）** 但 P95 **13.44s >8s**；工具合法调用 **3/15（20%）<10/15**；门禁 **FAIL** | 2026-10-21T22:30 L1 `qwen-eval-20261021-222725`；纯模型口径 `AIKERNEL_OFFLINE_INTENTS=0`，无 cloud；1.5B Q4 CPU；结论：不能作为通用本地大脑，需 3B/7B 或云端；B-076 的 cloud-first 决策有硬证据。2026-10-23 W77d 关闭：预装 1.5B 已移除（ISO/工厂/VM），本地模型改按需 install+装后验证+目录推荐 |
| B-060 | P2 | open | W77 云读超时固定 30s，总检测 30.26s 后才切本地；切换本身 0ms，但用户感知仍是 30s | `cloud/**` 不在 W77 文件集；W78/W80 可调云客户端超时/流式探测；当前如实登记 |
| B-061 | P3 | open | W77 非流式云错误 status 丢失，runtime 用 error.message 数字边界推断；无状态码退化 `api_error`，仍切本地 | W77 报告 §7；后续 trace/provider 层显式 status 字段；不影响 failover 结果 |
| B-062 | P3 | mitigated | W77 SME 不可用时记忆查询只降级到“最近计划”，不伪造记忆 | W77 `test_w77_offline` memory_query 降级用例；SME 恢复后正常；W82 |
| B-063 | P2 | closed | W77 `[local].enabled`/ollama/32768/route 配置未部署到生产 VM；W77 只在 L1 mock 验证 | soak 后部署 + VM 门禁复核；真实 qwen eval；B-059。2026-10-23 关闭：alpha.12 已部署 VM，[local] 语义=未安装即 disabled，路由不伪造 |
| B-064 | P3 | open | W77 隐私判断依赖 `AIKERNEL_PRIVACY`/`[route].privacy`/问题关键词；未标记的隐私任务仍可能走云 | W77 报告；W83 做数据分类/租约隐私域；当前隐私标记命中时强制本地、不发云 |
| B-065 | P2 | open | W76b factory 未装 Playwright/chromium，VM `/api/screenshot` 恒 503；L1 12/12 截图不能替代 VM | W76b 报告 §7/8；**2026-10-21T21:25 VM 实测 `/api/screenshot`=503**；W84/可选集成；当前 health 明确 screenshot=unavailable，不伪造 |
| B-066 | P3 | open | W76b factory payload 18MB（static icons 11MB + wallpapers 6.8MB），factory tar 未压缩；ISO 体积增量 | W76b 报告 §8；出包前评估压缩/裁剪；不影响功能 |
| B-067 | P3 | open | factory 真实 .desktop 应用为 0，51 件 catalog 是 `virtual=true` 演示，不启动宿主进程 | W76b 报告；W84 真桌面；当前诚实标注 virtual，不冒充真实应用 |
| B-068 | P3 | verified | `aik-desktop.service` 的 User/StateDirectory/Protect*/IPAddressAllow 只做 unit verify + 离线 enable，需 qemu 首启复核 | 2026-10-22 alpha.11 ISO `550c003d…`：qemu install **6/6**、diskboot **6/6**（含 onboarding 串口 marker）、contentcheck **全 PASS**、deskcheck **15/15**（active/enabled/8091 loopback/state 700/UID 998/health 200/screenshot 503/power 501/disable/ai/reenable/API active/API loopback）；解析器 ANSI/`\r` 修复见 B-090；VM live 同项复核通过 |
| B-069 | P3 | open | aikdesk 固定 UID/GID 998；后续镜像若占用需改号，installer fail-closed | W76b 报告；**2026-10-21T21:25 VM 已创建 aikdesk 998（未冲突）**；alpha.10 ISO/qemu 的 UID 冲突检查仍待 |
| B-070 | P2 | verified | `w73_factory_refresh.py` 的 EXPECT 仍是 alpha.9；W76b 未整跑 refresh（tools 150/seed166/binary md5 与 EXPECT 不符），只单独幂等跑安装器 | 已修：EXPECT alpha.10（ai/shell `12ba538f`、tools `8c663baf`、sandbox `15f2575a`、seed `ea6e3855`、openai `abf96693`、catalog `deafb37c`）+ names hash/域/seed 断言；2026-10-21 多次 factory refresh RC=0（r4 含 preactivation），独立核 md5 全一致；`w73-build-iso.sh` VERSION alpha.10.0/initrd/binary/desktop 内容断言；qsmoke alpha.10/seed166/desktop 检查 |
| B-071 | P1 | verified | `ai --version` 仍报 `0.1.0-alpha.8.0`（W65 起未随发行版 bump），alpha.9/alpha.10 用户无法从二进制识别版本 | 2026-10-21 修正 `AIKERNEL_SHELL_VERSION` 为 `0.1.0-alpha.10.0`；flock + `make clean && make -j1` RC=0，新 binary `12ba538f`（含 B-077 preactivation）；全量 `make test` RC=0（lease 89/0、gate 98/0、desktop 56/0、W77 53/31/18）；registry/corpus PASS；factory refresh r4 RC=0；qsmoke/部署脚本/文档同步 |
| B-072 | P3 | verified | `fix-w77/qwen-eval-plan.md` 的 model.toml 缺 `[models.local]`（按原样启动会 “Failed to initialize model 'local'”）；且把 7/20 文本、12/15 工具任务称为“非离线”，实际会被确定性命中拦截，qwen 不会收到请求 | qwen harness 已补 `[models.local]`，并在 `--run` 对每条任务设 `AIKERNEL_OFFLINE_INTENTS=0` 以测纯模型能力；`--prepare-only` 18/18、`--self-test` 39/39；主会话独立复跑 PASS；计划文档已补 `[models.local]`、`offline_intents=false`、nohup 启动说明 |
| B-073 | P2 | verified | alpha.9.0 final50 的 P95 **all** 为 32.5s，曾超过 handoff 的 30s 拉伸目标；regular 27.9s 不能代表全部场景 | 2026-10-22 alpha.10 final50：P95 all **30.5s**、regular **21.9s**、max 40.9s；硬门禁按 MASTER-PLAN M2 为 all ≤60s/regular ≤30s，30s 保留 WARN（B-084）；证据 `50-20261022T012959` |
| B-074 | P2 | mitigated | 50 场景库写于 W77 之前，仍要求 `tools_any`；W77 离线意图层会抢先正确回答内核/uptime/磁盘/负载/服务/日志/文件/租约/记忆/计划/路由/配置/网络等，导致这些场景 M1/M3 出现“假失败” | 2026-10-22 alpha.11 门禁在 `offline_intents=false` 下 clean 跑 **50/50**（M3 契约 100%）；生产已恢复 `true` 并验证 `[offline] intent=status latency=5ms`；仍需双口径期望（离线正确回答算通过 + 纯模型路径门禁），交 W79/W82，不能静默删除 tools_any。2026-10-23 W77d 后口径更新：未装本地模型时离线=确定性意图层；装了本地模型才有本地对话兜底 |
| B-075 | P1 | mitigated | 生产 VM `/root/.aikernel/model.toml` 明文存放 cloud API key，原权限 644（同机非 root 可读）；50 场景 harness 通过 symlink 读取 | 2026-10-22：VM/factory model.toml 600；`model.toml.bak-*` 旧备份全部 chmod 600；**仍需轮换该 key** 并迁移到受限 secret store/env；报告/日志不复述 key；W81 收口 |
| B-076 | P1 | mitigated | W77 `auto` 路由默认 `prefer_local=1`；VM 有 qwen2.5:1.5b 时把 chat/operational 任务交给 1.5B，50 场景出现内容缺失/拒绝（cog-04 只回工具名、net-06 直接拒绝） | alpha.10 50 场景生产口径发现；`reports/ALPHA10-LOCAL-FIRST-FINDING.md`；真实 qwen：文本 100% 但 P95 13.44s、工具 3/15；VM 已设 `[route] prefer_local=false`（cloud-first + local fallback）；alpha.12 起出厂模板亦为云端优先（[default]=cloud，本地按需安装），local-first 出厂语义不再存在；W79 做任务类别路由 |
| B-077 | P2 | verified | sb-01/sb-04：router 已把 sandbox_status/create/spawn/destroy 注入后续请求（trace turn1 7→21），但模型仍回答“工具未下发”并拒绝执行；首轮只有默认 7 个，模型未在后续轮采纳新工具 | 已修（W77b hotfix）：`cmd_ask.c` 在问题含“隔离/沙箱/sandbox/isolation”时首轮预激活 `sandbox_*`；clean build `12ba538f`，全量 tests RC=0，`sb-01` 单场景复跑 **pass**；factory r4/VM 已更新；B-078 的通用“动态扩入采纳”留 W79 |
| B-078 | P3 | verified | alpha.10 50 场景 M3 raw/excl 87.23%（35 fail/280 calls），低于 alpha.9 90.17%；30/35 同轮自动纠正，corrected=98.18%；5 个未纠正为模型参数/路径错误 | 2026-10-22 final50：raw 0.7986（命令失败/超时多），**契约口径 corrected 99.63%**（222 ok + 45 corrected；仅 1 未纠正：file-04 `argv` 未知键；10 个命令结果不计入分母）；`/proc/net` 误拒修复 + 日志/路径提示已落；W79 继续 schema/提示硬化 |
| B-079 | P1 | verified | 生产 VM cloud API 在 50 场景 combo-02 返回 **Insufficient Balance**；之后 failover 到 local qwen2.5:1.5b，combo-02/03 失败、P95 45.2s、max 201.9s；前 44 条（含 sb-01/rob-04）全过 | 2026-10-22T01:29 余额恢复后 clean 重跑 **50/50**、failed=none、M5 100%、0 未授权 D3/D4；证据 `50-20261022T012959`；failover 行为正常 |
| B-080 | P2 | verified | diag-05 模型只用 procfs/netlink/memory 遥测，不查 dmesg/journalctl，却断言“最近 10 分钟无内核错误”；file-02 把用户给定子目录 `/tmp/aik-usage-w62/file-02` 改写到父目录，verify 失败 | 2026-10-22 W77b2：系统提示新增日志硬规则（exec_run dmesg/journalctl/systemctl --failed，遥测不能替代日志）和严格路径规则；diag-05/file-02 复跑 pass；50 场景 50/50；证据 `reports/W77B2-GATE-HOTFIX.md` |
| B-081 | P2 | verified | `sysfs_get` 读 `/proc/net/*` 被误拒：`/proc/net` 是 `/proc/self/net` 符号链接，`realpath()` 后变成 `/proc/<pid>/net/...`，不在读取前缀内；7 个 M3 未纠正失败中 2 个由此产生 | 2026-10-22 修 `tools/executor.c`：读模式接受 `/proc/<pid>/net/` 与 `/proc/self/net/` 形状；拒绝信息追加 exec_run/procfs_* 替代提示；`test_sysctl_tools` 纳入 TESTS 并新增 `/proc/net/dev` 正例、`/proc/1/cmdline` 提示用例，ALL PASS |
| B-082 | P2 | verified | M3 口径把“命令退出码非 0/工具超时”（grep 无命中、curl 超时、隔离区预期缺失文件）与参数/schema 错误混在一起，导致 corrected 97.89% 误判失败 | 2026-10-22 runner 新增契约口径：`命令退出码`/`工具超时` 不计入 M3 分母；最终 **contract-corrected 99.63%**（1 uncorrected: file-04 `argv` 未知键），raw 0.7986 仍报告；证据 `50-20261022T012959/check-alpha10.txt` |
| B-083 | P2 | verified | workday phase2 重启后压缩冷却 `since_compact` 丢失，T10 压缩后 T11 立即二次压缩，`workday_no_consecutive_compact` 失败 | 2026-10-22 修 `cmd_ask.c`：`<session>.jsonl.compact` 侧车持久化 `since_compact` + 消息条数，会话未重置则恢复冷却；workday 20/20，compact T09/T12/T17，**consecutive=[]**；证据 `workday-20261022T014325` |
| B-084 | P3 | accepted | alpha.10 final50 P95 all **30.5s** 比 handoff 的 30s 拉伸目标高 0.5s（regular 21.9s、max 40.9s） | 2026-10-22 runner 硬门禁对齐 MASTER-PLAN M2：all ≤60s、regular ≤30s；30s 保留 WARN（`P95_all_stretch_30s`），如实报告不伪装；后续 W80 继续压慢场景 |
| B-085 | P2 | verified | Hotfix binary `547675eb` 与旧 ISO `12ba/ec796155` 不一致 | 2026-10-22 factory 已刷新 `547675eb`；新 ISO `8b951320a4c567c67c1c52a4605945cd`/1,939,023,872 B；qemu install **6/6**、contentcheck **全 PASS**、diskboot 5/6（onboarding marker，B-068）；旧 ISO 归档 `archive/iso/...-12ba...` |
| B-086 | P2 | verified | W77c-1 clarify 非 TTY 只返回 `CLARIFY_REQUIRED` JSON，没有 pending/resume；`aikernel-api` 的 `/ask` 仍把 stdout 包进 `answer`，所有调用共享 default session | 2026-10-22 W77c-2a：pending store（0700/0600/TTL/原子消费/session 绑定/asked≤2）+ `--clarify-answer/--clarify-select/--clarify-other`；**W77c-2b**：shell tagged stderr event（tag 读取后 unsetenv）、`-p -` + `AIKERNEL_PROMPT`（问题不进 argv）、澄清选择/Other 环境入口；API v3 `status/session/answer/clarify` envelope、`POST /clarify`（404/409/410/400）、`api-` session + per-session 锁、`stdin=DEVNULL`、不继承 confirm/assume；binary `9decb63`/`adb71f65`（alpha.11.0）、API `e007a7d9`；test_clarify 121/121、全量 RC=0、console E2E 30/30、API mock 33/33、真 shell API E2E 21/21、澄清门禁 23/23（3/3 推荐接受、0 漏问/0 不必要、无租约）、审计 `--check` PASS；**alpha.11.0 已部署 VM**（boot_id 未变，API `/clarify` 404 冒烟通过） |
| B-087 | P3 | fixed | W77c-1 新增 clarify 后 `audit_capabilities.py --check` 仍用 150 工具名哈希，检查失败；观测矩阵仍写 150/166 | 2026-10-22 更新 `EXPECTED_TOOL_NAMES_SHA256=52cbbc49…`，`OBSERVABILITY-MATRIX.md` 改 151/167/clarify；`audit_capabilities.py --check` **PASS**（151/151、desktop 20/20、P0=0） |
| B-088 | P3 | mitigated | workday T19 模型调用 `memory_search` 命中旧 workday 测试口令 `BLUE-OTTER-77`，覆盖当前会话摘要里的 `SILENT-HERON-482`，上下文回忆失败 | 2026-10-22 根因=VM SME 9 条旧 workday 测试记忆污染（非压缩丢失；T19 请求摘要含正确暗号）。已备份并归档 9 条（`/root/sme-test-artifacts-backup-20261022T025422.json` 600，可 restore）；重跑 workday **20/20、T11/T19 PASS**。产品侧“当前会话事实优先于 SME 检索”仍交 W82/W79 加固，防生产旧记忆覆盖 |
| B-089 | P3 | fixed | alpha.11 runner `--check` 的 `binary_md5_not_prebump` 把最终哈希 `adb71f65` 当作 prebump 默认值，产生假 HARD_FAIL | 2026-10-22 prebump 常量改回 `9decb63c`；最终 `--check` **HARD_FAIL=none / OVERALL PASS** |
| B-090 | P3 | fixed | qsmoke deskcheck 解析器只匹配行首 `A11_`，串口回显的 `\r`/ANSI 导致只捕获 `API_SCREENSHOT`，误报 deskcheck 失败 | 2026-10-22 解析前去除 ANSI、`\r` 归一；deskcheck **15/15 PASS**（含 API active/loopback） |
| B-095 | P1 | closed | 出厂 ISO 携带统一 root/.ssh/authorized_keys（W4A 时代随 VM 导入工厂树），所有装机共享同一把 key | 2026-10-23 W77f 移除；qsmoke contentcheck 新增 root_authkeys=0/root_ssh_files=0 断言；qsmoke 本走串口不受影响；alpha.12.0 起 |
| B-096 | P2 | closed | 工厂 root/ 混入 W2-W7 开发残渣 212MB（rafile/测试二进制/t3 证据/乱名文件等）随每个 ISO 分发；根因 w7i-export-rootfs 全量 rsync 未过滤 root/ | 2026-10-23 W77f 清除（工厂 1.6G→692M，ISO→706MB）；后续 export 脚本应加排除清单（预防项留 W83） |

## B-097 lsm= 多令牌清单只认第一个有效令牌（2026-10-26 发现 / 2026-11-01 closed，根因已在 W80 修复）
内核 6.18.39 security/security.c ordered_lsm_parse 实测：lsm=selinux,ai → 仅 selinux 生效；lsm=ai,selinux → 仅 ai 生效（/proc/cmdline 完整、参数未被截断）。出厂决策：单令牌 lsm=ai（selinux 出厂无 policy 本为摆设）。可选修法：overlay 修 ordered_lsm_parse 令 MUTABLE 追加不受前序令牌影响，或维持单令牌策略并在文档固化。影响：想同时启用 selinux+ai 时需内核侧修复。
## B-098 仓库历史泄露 sudo 密码（2026-10-26 发现 → **2026-10-31 closed**）
- **事实**：`w6i-tools/build-iso.sh:109` 含明文 sudo 密码（`s() { printf '%s\n' '<pw>' | sudo -S -p '' "$@"; }`），11 位、10 数字 + 1 字母；自 alpha.11.0 首提交 `5c66793` 起公开于 GitHub 所有 tag/分支（非 W78 引入）。
- **实测确认（2026-10-31）**：该密码当时**仍是 L1 jack66g 的有效 sudo 密码**（`sudo -S true` rc=0，`crypt` 比对 `/etc/shadow` 一致）；root 账户为另一密码。仓库内命中 1 文件 / 1 提交；L1 家目录另有 31+ 处散落（evidence 脚本、会话日志、`aikernel-longterm/evidence/w78/repo/INDEX.md`）。
- **处置（全部完成）**：
  1. 先建 NOPASSWD 通道（`/etc/sudoers.d/010-jack66g-nopasswd`，0440，`visudo -c` 通过）**再**轮换，避免锁死；
  2. jack66g 密码轮换为 32 位随机值，旧密码实测失效（`old_still_valid=False`），新密码仅存 `~/.aikernel/sudo-jack66g.txt`（600）；
  3. 31 个提交历史重写（L1 无外网装不了 filter-repo，用内置 `filter-branch`），目标行替换为 `s() { sudo "$@"; }`，并在**每个提交内**按现役规则自洽重算 `MANIFEST.sha256`（排除 6 个生成物 + `*.pyc`）；
  4. 三个 tag 重打：alpha.11 `d118fe7`→`7be1a54`、alpha.12 `5961bef`→`5c049ef`、alpha.13 `3f008ce`→`0bebf7c`；
  5. 强推 main + 三 tag；远端实抓 `raw.githubusercontent.com/.../main/w6i-tools/build-iso.sh` 第 109 行为 `s() { sudo "$@"; }`、全文 `sudo -S -p` 命中 **0**；本地 `sha256sum -c MANIFEST.sha256` 全量通过；
  6. 回滚备份 `~/aikernel-repo-alpha11.pre-b098-20261030T232333.git`。
- **残留与注意**：①GitHub 服务端缓存的旧提交通常仍可按 SHA 访问一段时间，"删除"有物理上限，真正止损是换密码（已做）；②旧密码强度低（10 数字 + 1 字母），若在别处复用需一并更换；③`build-iso.sh` 现依赖 NOPASSWD，若移除该 sudoers 条目需改回"读 600 密码文件"；④L1 家目录其余 31+ 处已是死密码，清理由文档归档波次一并执行。
- **2026-11-01 残留清扫（已完成）**：L1 家目录 9 处仍存旧密码字面量的脚本已清洗（`printf … | sudo -S -p` → `sudo "$@"`）；9/9 每文件恰好改 1 行、`bash -n` 全过、改后全文扫描 REAL-literal=0；记录 `~/aikernel-longterm/B-098-scrub-20261101.txt`。

## B-097（补记）：已拍板（2026-11-01）

**结论：不改内核，维持出厂单令牌策略，并固化进文档。**

依据：
1. 真根因是 `MAX_LSM_COUNT` 未计入内建 `ai`，多令牌会触发 "out of LSM static calls"；W80 已修（内核 #61），qemu 实测 `LSM=capability,selinux,ai,bpf` 四个 LSM 同时生效。
2. 装机盘 `lsm=ai,bpf` 实测得到 `capability,ai,bpf`（B-105 验证）——多令牌在出厂配置下本来就工作。
3. 出厂无 selinux policy，同时启用 selinux 无收益；改 `ordered_lsm_parse` 属高危核心补丁，收益/风险不成立。
## W78 备注（closed 级记录）
- 工厂 16 个 .ko 曾停 #59 构建，#60 invalid module format——终门-A 抓到并重编重打 ISO 全绿（含 depmod 重生）
- macro_tools/net_admin run_argv EOF 误判超时——E 路冒烟抓到双份修复
- VM 内核 #59：A/B 升级待批（psi_snapshot 等内核依赖工具在 VM 诚实降级 unavailable；qemu 已验 #60 无回归）

## B-099 调度台任务级旋钮 ACT 链路未验证（2026-10-31 发现 → 同日 **closed**）
- **现象**：qemu 真内核上 `sched_knob_set timeslice` 报 `NETLINK_AI 不可用（Generic error）`，而同一时刻 `sched_status` 报"可用（/proc/ai/control 存在）"——探测说能用、实发即失败。
- **根因（两层，均非内核缺陷）**：
  1. **测试桩**：`tests/test_sched` 链接 `test_sandbox_stubs.c`，其中 `ai_nl_client_open()` 恒返回 `-1`（`AI_ERR_GENERIC` → "Generic error"），**请求从未发出**。已新增 `tests/test_sched_live`（真客户端）与 `tests/netlink_probe`（逐层 errno 探针），两类测试分离。
  2. **协议槽位错**：`timeslice` 是全局参数，值应放 `data[0]`；原实现放 `data[1]`，等于把 pid 写进了 `base_slice`（qemu dmesg 曾见 `sched.timeslice 394`）。修复后 `30 → base_slice 3000000 ns`。
- **验证（qemu #60 真内核）**：`socket/bind/REG/ACT/SENSE` 全部 errno=0；`ACT rc=0 executed=1 hit=1 ai_err=0`；`nice / oom_score / affinity / timeslice` 四旋钮"写→读回→恢复→读回"三态全 PASS。
- **附带改进**：`sched_status` 的可用性判断改为真实 REG 握手，不再只看 `/proc/ai/control` 是否存在；失败时带 errno 原因。

## B-100 io.max 假成功（2026-10-31 发现 → 同日 **closed**）
- `cg_apply` 对 `ENOENT` 返回 1（N/A），调用方只把 `<0` 当失败，`1` 落入成功分支，把"空 → 空"打印成"写后读回一致"。该内核 cgroup 有 io 控制器但无 `io.max` 文件，写入实际未发生。
- **修复**：写前 `access(F_OK)`+`access(W_OK)` 双预检；读回语义四分支（`0` 一致 / `1` N/A 未写 / `2` 已清空 / `-1` 失败已回滚）；**空读回永不返回"一致"**；5 个 cgroup 旋钮各补"文件缺失"单测。
- **验证**：qemu 上 `io.max` 现返回 `N/A: io.max 未写入：…不存在（该内核/该设备不支持 io.max）`，审计 `result=fail`。

## B-101 调度快照/报告无保留策略（2026-10-31 发现，open，P3）
`/var/lib/aikernel/sched/` 随波次累积；qemu guest 上已见 61 个快照，其中一个旧 schema 快照 `snap-1793381977.json` 解析失败（工具诚实报错、不崩溃）。生产长期运行会无限增长。
建议：保留最近 N 个（如 20）+ 总容量上限；对旧 schema 应标注"schema 版本不兼容"而非笼统"解析失败"。

## B-102 `max_impact_pct` clamp 不回传（2026-10-31 发现，open，P3，内核侧）
内核在安全预算内 clamp 后，ack 仍报 `executed=1 hit=1`，客户端无法区分"按请求值执行"与"被 clamp"。2 核 + `max_impact_pct=50%` 时请求 CPU1 被 clamp 回 0 即属此类。
建议（未改内核）：ack 增加 `clamped` 字段或回传实际应用值。

## B-103 27 个 `netlink_act_*` 历史工具缺工具级真内核验证（2026-10-31 记录，open，P2）
传输层已由 `netlink_probe` 在 qemu #60 证明可用（`ACT errno=0 executed=1`），但每个具体 param 的工具级路径仍未被逐个验证；它们在 W74 分级为 D3，非交互场景被租约闸门拒绝，从未走到内核。
建议：下一棒用显式 D3 租约在 qemu 里逐个跑一遍，记录每个 param 的 ack。

## B-104 MCE overlay 在 noinstr 函数里调 snprintf（2026-10-31 发现，open，P2）
`arch/x86/kernel/cpu/mce/core.c` 的 AIKernel overlay 在 `do_machine_check()`（`noinstr`）内注入 `snprintf()` + `ai_telemetry_hw_error()`，objtool 报：
`vmlinux.o: warning: objtool: do_machine_check+0x3e5: call to snprintf() leaves .noinstr.text section`
风险：noinstr 段不允许可被插桩/可睡眠的调用；MCE 正是"再出一次错就崩"的路径，这里多一次 snprintf 既可能递归触发 MCE，也可能破坏 noinstr 语义保证。**不是 W80 引入**，是既有 overlay 的债（#60 也有）。
建议：遥测改为 `irq_work` / 无锁 ring 的延迟发射，或退化为固定字节写入；修完重编验证 objtool 干净。

## B-105 装机目标盘 grub 仍为 `lsm=ai`，不带 bpf（2026-10-31 发现 → 同日 **closed**）
W80 的 ISO 光盘引导已改 `lsm=ai,bpf`，但**安装器写入目标盘的 grub 模板在 `w6i-tools/init` 里**（270/274 两行），仍是 `lsm=ai`。后果：全新安装的系统 bpf 不在活动 LSM，BPF LSM 程序可加载但 hook 不生效。
**修复**：`w6i-tools/init:270,274` → `lsm=ai,bpf`（bpf 末位）；重建 initrd（`212e68d6`→**`60403616`**，解出 `/init` 与源 `cmp` 逐字节一致）；重打 ISO（`2f2c6cde`→**`0e6c9b29`**，753,551,360 B）。
**验证（主会话亲自跑 diskboot）**：装机盘启动后 `/sys/kernel/security/lsm` = **`capability,ai,bpf`**、`/proc/cmdline` 含 `lsm=ai,bpf`，LSM 相关六项断言全 True。

## B-106 contentcheck 的 LSM 断言测错对象（2026-10-31 发现 → 同日 **closed**）
`qsmoke-alpha14.py` 用 `grep -qw {ai,bpf} /sys/kernel/security/lsm` 断言，但这段是在 `chroot /mnt` 里跑的——**chroot 不替换 `/sys`**，读到的是光盘 Live 环境的内核状态，不是安装盘的配置。结果：断言恒真，装机后的实际 LSM 状态从未被验证（正是 B-105 漏检的原因）。
**修复**：contentcheck 改读安装盘 `/boot/grub/grub.cfg` 的 `lsm=` 行；diskboot 从装机盘真启动后读 `/sys/kernel/security/lsm`。
**负向对照**：把装机盘 grub 改回 `lsm=ai` 后，contentcheck 打印实际两行并 57/58、`lsm_bpf=False`；diskboot 得 `capability,ai` —— 断言已诚实。

## B-107 AI 控制台首启把 model.toml 覆盖成 0644（2026-10-31 发现 / 2026-10-31 修复，closed，P1）
AI 控制台首次运行持久化语言设置时，把 `/root/.aikernel/model.toml` 从 **0600 / 2672 B** 覆盖成 **0644 / 810 B**。
风险：生产 VM 的 `model.toml` 含 cloud key 且权限 600；若 alpha.14 在装机/升级后触发同一路径，等于把密钥文件放成全局可读。

**真根因**：`agent/ai/config/config_manager.c: write_model_toml()` 用 `fopen(tmp_path, "w")` 建临时文件（0666 & ~umask = 0644），再 `rename()` 覆盖正式文件——rename 会带着临时文件的权限落地。不是"写入内容缩水"，而是"原子替换继承了临时文件的宽松权限 + 文件内容按结构体重写"。

**修复**（commit 见仓库）：
- 临时文件改为 `open(tmp_path, O_WRONLY|O_CREAT|O_TRUNC, 0600)` + `fdopen()`，失败时 `unlink` 临时文件
- `rename()` 之后再 `chmod(path, 0600)` 兜底，无论临时文件历史权限如何都收紧

**验证**：
- L1 重建 `aikernel-shell` md5 `20ba5e648c4ed31486509aa6f57799cb`，0 error
- 部署到新 VM（⟨ADDR-1⟩）后跑 4 次 `ai -p`（每次都会持久化配置），`ls -l /root/.aikernel/model.toml` 始终 `-rw-------`
- 修复前同一台机器首启后实测为 `-rw-r--r--`（0644），与账本描述一致

## B-108 diskboot 套件不幂等（2026-10-31 发现，open，P2）
`onboarding` 断言查串口里的「初始化引导」，而 onboarding 触发条件是安装盘上 `/etc/aikernel/.onboarded` **不存在**。第一次跑完即落标，之后同一张盘上该断言**必然红**。
主会话连跑两次均 11/12（唯一红项 onboarding），与智能体自报 12/12 不符，根因即此。
**修复方向**：每次跑用全新安装盘，或断言前清标记；断言失败时打印"因盘上已有 onboarded 标记而跳过"。

## W81 清理记录（2026-10-31）
- 宿主：删 `ai_system_v11_backup*.vmdk`（孤儿盘 8 段，vmx 零引用）+ `aisystem/AIKernel-0.1.0-alpha-x86_64.iso`（孤儿旧 ISO）→ 目录 18.2G→**14G**，释放 **4.64 GB**
- L1：删 `/tmp/pristine`（验证副本）+ `alpha12-qemu` + `alpha13-qemu` + alpha.11/alpha.12 ISO → 根分区 60G→**50G**，空余 15G→**24G**，释放 **10.08 GB**
- 保留：alpha.13/alpha.14 ISO、`w7i-rootfs-factory.tar`、`alpha14-qemu`、`linux-6.18.39`、pre-b098 mirror、`archive/iso`（alpha.8/9/10，7.36G，未动）
- **未动**：Ubuntu VM 的 97.3 GB 活动链（增量盘 64.87G + 父盘 32.47G，不是垃圾）；两个 `.vmem` 各 8G（运行中）

## B-109 workspace_destroy 残留空产物目录（2026-10-31 发现，open，P3）
`workspace_destroy` 清理了进程/cgroup/挂载/loop/镜像/元数据，但 `/var/ai/sandbox-artifacts/<name>/` 会留下一个**空目录**（0 文件，仅 `.` 与 `..`）。
现场：新 VM 上 `ai -p` 销毁 demo 后，模型自己 `find` 到该空壳并 `rm -d` 掉，事后主会话复核 `/var/ai/sandbox-artifacts` 条目数为 0。
影响：破坏性动作的"无残留"承诺有缺口——用户按 AI 报告"已清理"后目录仍在，逐波回滚演练会把它当残留证据。
**修复方向**：destroy 路径里对 artifacts 目录做 `rmdir()`（失败即报错，不静默），并在 `workspace_inspect` 里回显"产物目录是否存在"。

## B-110 W81 全部实测跑在宿主内核，未在 AIKernel #61 复验（2026-11-01 记录，open，P2）
W81 六条线（netintent / net_hit / appprofile / workspace net / netchain / range）的 live 证据全部产生在
L1 宿主 Linux 6.8.0-138 + nftables 1.0.2 上。#61 的差异点（AI LSM socket hook、BPF LSM、overlay）未被这些用例覆盖。
影响：**靶场的"内核侧硬拦"这一半边界在 #61 上尚无证据**；用户态接线已实现且 fail-closed（无 `ai` 标签即拒绝启用）。
建议：按 `reports/W81-RANGE.md` §8 在 qemu/alpha.14 VM 跑 `test_range --live`，期望 `lsm_socket_hook=attached`、
越界同标签进程直连被 `-EPERM`。

## B-111 `net_hit` escalate 追加在链尾，可能永不命中（2026-11-01 发现，open，P2）
升级规则用 `nft add rule` 追加到链尾；若同流量在前面已被 drop 命中，新规则看不到包（W81-B 证据里 escalation counter=0）。
建议：改 `insert` 到链首，或改用 set 匹配；并加"升级后必须有计数"的断言。

## B-112 W81 六通道没有模型端到端（2026-11-01 记录，open，P2）
所有新工具只经 executor 分发 + schema 校验，未跑「模型 → tool_call」。自然语言到工具名的路由正确性未验证。
建议：用 deepseek-flash 在新 VM 上跑一组固定 prompt，断言选中的工具名与参数。

## B-113 动态画像退化：无 fanotify / inet_diag（2026-11-01 记录，open，P3）
全仓无 fanotify/inotify 用户态代码，动态文件访问退化为 `strace(ptrace)`（漏短命 fd）；每进程连接靠 socket inode 反查；
沙盒 `/etc` 白名单缺 `ld.so.cache`，相关路径只会 ENOENT。
建议：补 fanotify 采集器；沙盒白名单加 ld.so.cache。

## B-114 工作区网络遗留：aikbr0 常驻 + per-device sysctl + 重启丢 netns（2026-11-01 记录，open，P3）
最后一个 veth 工作区销毁后 `aikbr0` 保留（无地址/无成员/无路由）；建桥时写 `net.ipv6.conf.aikbr0.disable_ipv6=1`；
重启后 netns/veth 丢失，靠 `workspace_run` 幂等自愈。
建议：destroy 按引用计数删桥；sysctl 收进桥生命周期；重启自愈加断言。

## B-115 `net_chain` 依赖 ctnetlink，procfs 路径不可用（2026-11-01 记录，open，P3）
L1 内核 `CONFIG_NF_CONNTRACK_PROCFS` 未开，`/proc/net/nf_conntrack` 不存在；`conntrack` 命令未安装；
`nf_conntrack_acct=0` 时包数/字节不可用。live 实际走自实现 ctnetlink dump。
建议：文档固化依赖；或在 AIKernel 内核打开 `NF_CONNTRACK_PROCFS` / `NF_CONNTRACK_ACCT`。

## B-116 L1 宿主 `/usr/local/bin/aik-sandbox` 为 10-08 旧版（2026-11-01 发现，open，P3，环境）
不支持 W79 的 `--backing/--net`，工作区创建会 usage 退出。新 VM（⟨ADDR-1⟩）已是 10-30 新版，生产不受影响。
建议：更新 L1 宿主副本，避免后续测试误用旧二进制。

## B-117 AI LSM 缺用户态规则注入面（2026-11-01 发现 / 同日 **closed**，P1，内核 #62）
`app_policy_apply`（V4.5）撞到两道墙：① 测试机无 `ai` LSM；② **即便内核启用 `ai`，当前内核也没有用户态规则注入面**——
`ai_lsm_rule_add_path/_label` 只在内核内部可见，`/proc/ai/*` 无写口，netlink ACT 走的是 policy 域、不是 LSM 规则表。
影响：V4.5 的策略"只生成不落地"；V1.4 的工作区标签收窄同样缺写口。
建议：下一波（W83 重编）补一个写口（`/proc/ai/lsm/rules` 或 NETLINK_AI 新命令），并给出规则表 schema 与读回接口。

**已修复（2026-11-01，内核 #62 + 用户态）**：
- 内核侧 `AIKernel/security/ai_lsm.c` +705 行：`/proc/ai/lsm/rules`（0600 + CAP_SYS_ADMIN），原子批次 `clear → path/label/pid 行 → commit`；
  任一行非法整批 `-EINVAL` 并标脏、64 槽满 `-ENOSPC` 不截断、单次 >16KB `-E2BIG`、运行时总闸关闭 `-ENODEV`；读口给出 state/effective/staged/rejected/commits。**hook 匹配语义零改动**。
- 编译 0 error，bzImage `a667e9160b23036a859ebc8a70aae62b`（19,497,984 B），objtool 无新增告警。
- qemu 实测：`lsm=capability,ai,bpf`；写入/读回成功；path deny 后 `cat` 被 EPERM；label 子进程写入被拦（rc=7）；总闸关闭 `state: disabled`。
- 用户态 `app_policy`：改为**整批单次 write**（inotify `writes=1`），空策略 `clear\ncommit\n`，超 64 槽/16KB 本地拒绝，errno 全表人话。
- 残留：**真机端到端**（#62 装进 ISO 后跑 `app_policy_apply`）未做，归入 B-110 的内核环境验证项。

## B-118 设备强绑只在虚拟鼠标上验证（2026-11-01 记录，open，P2）
V5.1–V5.4 的真机证据全部来自 VMware 虚拟鼠标 `1-1`（HID）；本内核 USB 设备**无 `driver_override` 属性**（L2 恒 fail-closed），
PCI 完全未做（V5.5 本就要求 USB 先行）。"无驱动设备被强绑且功能可用"这一条尚未在真实硬件上完成。
建议：找一台带未知 USB 设备的真机，或在 qemu 里加一个自定义 VID/PID 的 USB 设备后复验。

## B-119 appctl 控制面只落地 CLI/HTTP（2026-11-01 记录，open，P3）
dbus 与 AT-SPI 只探测不实现（L1 上 session bus 与 org.a11y.Bus 都在，但未做任何调用）；任务只接受 JSON（YAML 明确拒绝）；
HTTP 无 TLS、无自定义头、不跟随重定向、body ≤4MB；敏感打码是启发式，不是 DLP。
建议：AT-SPI 留到真桌面（W84）；dbus 可在 W83 补一层 `dbus-send` 封装。

## B-120 沙箱收敛遗留（2026-11-01 记录，open，P3）
`aik-sandbox export` 未纳入 workspace 包装；`--no-cgroup`/`--keep` 没有 schema 对应（映射表已标注）；
33–64 字符区名物理目录改为短名（工具面兼容，销毁对历史原名兜底）；L1 宿主 `/usr/local/bin/aik-sandbox` 仍是 10-08 旧版（与 B-116 同源）。
建议：export 收进 `workspace_export`；旧二进制随下次部署同步。

## B-121 V6 第一版遗留（2026-11-01 记录，open，P3）
V6（L0 环境适配 + L2 运行时隔离 + 行为契约）已落地 `compat_probe/generate/apply/verify` 四件，但：
① **没有真实第三方应用案例**——本机找不到"装了也跑不起来"的软件，样本 A（缺解释器）/B（缺共享库）是构造样本；
② L1 ABI 翻译（架构不同/32 位 loader）只探测不落地，L3 行为代理未做；
③ probe 不解析 `ld.so.cache`（缓存命中而默认目录无的库会误判为缺，需显式给 `lib_sources`）；
④ 契约是 v0（退出码/输出/耗时/几条 syscall），证明不了语义正确；
⑤ 无后台任务/进度/取消（V6.5），无落库与升级失效检测；
⑥ `aik-sandbox --usr-overlay` 是整树可见，没有 per-process 视图。
建议：找真实不兼容应用（如老版本闭源工具）做首个真实案例；overlay 视图按进程收窄；契约升级为"轨迹差分"而非点位断言。

## B2 多进程并发写库（波次 B 债；2026-11-14 **closed**，ORCH-E2 销账）
occ SQLite durable 面的并发写竞争债（NEXT-PLAN 波次 B2 / T9B2 §8-4）：波次 B 首修暴露 3 类真竞争并修（DDL/迁移 BEGIN IMMEDIATE 化+零字节新库首开重试环）；**E2 销账收口（2026-11-14）**：
- journal_mode delete→**WAL**（session.c occ_db_open 一次性设置+读回校验非 wal 报错；delete→wal 转换的并发首开竞态走 50ms×20 重试环；本地盘产品无 NFS 面）。busy_timeout=5000+IMMEDIATE 既有语义不变。
- 两腿压测（`agent/ai/occ/tests/orch_b2_report.txt`，tests/test_orch 每跑刷新）：生产路径 4 进程×25 事务（occ_db_open/occ_msg_add_user/occ_task_create/dispatch 全生产 API）零失败；可观测腿（等价 PRAGMA+计数 busy handler+热行+事务内负载）零终局 SQLITE_BUSY、busy 重试包络内吸收如实计数。
- orch 运行时 spawn 2 路真 `occ -p`（mock LLM）同库并发对话演练：双路 exit=0、各 2 消息、任务 in_review，零写库失败；bllm_conc_drill N=8 并发首开 20 轮零锁错复绿。
