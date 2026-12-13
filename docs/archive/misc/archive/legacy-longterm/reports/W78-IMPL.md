# W78 实施报告（事件驱动 + 执行面升级 + 内核 P1 + 工程化）

日期：2026-10-26（一波完成，主会话+6 路子智能体）；前置：W78A 只读深挖（reports/W78A-SYSTEM-MINING.md）
版本：0.1.0-alpha.12.0 → **0.1.0-alpha.13.0**（内核 #59→**#60**，ISO `ab6a98e7cebf6f147e10059ef5345d20` 752,271,360B）
仓库：GitHub main `3f008ce`，tag `v0.1.0-alpha.13.0`（commits 19318e6 feat / 7831743 manifests / 3f008ce fix）

## 落地清单（W78A P0-P3 全量，P4 按计划留路线图）

### 能力面 156→182 工具 / 16 通道 / seed 199
- **stream 六件**（R）：event_listen/proc_watch/taskstats_sample/nflog_dump/net_monitor/udev_monitor——六条"内核就绪、用户态没人在听"的流接通。L1 root 实测：net 13 事件、udev 全属性、proc 16 事件（fork/exec/exit）、taskstats pid1 真值、nflog 诚实 0 事件；event_listen 在 AIKernel 内核 qsmoke 实测（dmesg AI LSM 注册同场）
- **macro 十三件**（7R/2W1/4W2）：psi_snapshot/kernel_ai_healthcheck/disk_hogs/service_doctor/baseline_diff/sysctl_snapshot/schedule_list + sysctl_restore/schedule_create/ip_ban_verified/process_quarantine/model_verify/schedule_remove
- **netadmin 七件**（全 W2）：net_iface/net_addr_add|del/net_route_add|del/net_link_del/nft_txn（nft -c 预检→应用→抽查；写前读旧值=回滚凭据）
- 白名单：+sshd(-t/-T R)/networkctl/loginctl/udevadm（args0 收敛只读动词）；−crontab（无守护断链，schedule_* 替代）；lsof/dig 出厂缺失未收录
- 修 combo-5 矛盾（语料写 sshd -t 而白名单无 sshd）

### 内核 P1 五件套（#60，bzImage 026e33b7）
DEBUG_INFO_BTF+DWARF5（pahole 125）/PSI/FANOTIFY/INET_DIAG 家族/SCHED_CLASS_EXT 编入；**lsm=ai 出厂启用**（grub 两行；AI LSM 首次真实注册：dmesg `AIKernel: AI LSM (name=ai id=114) registered, 256 model slots`，默认放行+决策表接管）
- 顺带修潜伏债：ai_psi_read 原型缺失（ai_types.h 补+双条件卫）——PSI 长期未编期间埋的点首次编译即暴露
- **内核行为实测记录**：多令牌 lsm= 清单只认第一个有效令牌（selinux,ai→仅 selinux；ai,selinux→仅 ai）→ 出厂采单令牌 lsm=ai；selinux 出厂本无 policy（摆设），多 LSM 并存留后续（BUGS B-097）
- 工程化：kernel-overlays README active/dormant 表（152 .c=145 active/7 dormant；psi.c/sched/ext.c 转活跃）、agent Kconfig 菜单更名、AIKernel/ARCHITECTURE.md 勘误头

### 网络入站面（mbedtls 回开 + mTLS 网关）
- mbedtls-trim.h 回开 SSL_SRV_C（+14 符号/+20.7KB，确定性重建核验；明文 PEM 私钥可解析、加密私钥不支持——B3 裁剪，文档已注）
- aik-tls-gateway（python3 ssl，8443 mTLS 终结→8761 aikernel-api 转发，X-Client-Cert-CN 注入）；出厂 disabled + /etc/aikernel/tls/ 证书说明（openssl 自签三件套命令）

### 文档工程化
- SYSTEM-ARCHITECTURE.md（207 行，全系统总架构：三层 AI 面+服务面+理念+入门路径，用户点名的"总介绍"补齐）
- AIKernel_Docs 13 份冻结注记+FREEZE.md；build/README.md 三级流水线（含 -j8 OOM 教训）；audit 矩阵由 VM 数据再生（终门后可再跑）

## 质量门（全部实测过）
- agent 构建 0 新警告（getaddrinfo 静态链接提示为存量基线）；tests/run_all **45/45**（+test_streams/test_macros/test_net_admin/test_tls_srv/test_tls_gateway 五个新套）
- gen_registry 单源五产物 OK；audit --check PASS（182/9/199）
- L1 五流 root 冒烟 + netadmin 全链 root 冒烟（15 次 rc=0）零残留
- qemu 四套件：install 6/6、diskboot 8/8（AI LSM/softdog 实测）、contentcheck 58/58（六项新断言：lsm 含 ai/PSI/inet_diag rtt/gateway disabled/无 crontab/三处 tools.json 一致）、deskcheck 15/15
- 过程抓修真缺陷 4 个：工厂 16 .ko 停 #59（#60 invalid module format→重编+重打 ISO 全绿）；netlink 组播 setsockopt 不投递（bind 位掩码双保险）；connector 事件 NLMSG_DONE 类型；run_argv EOF 误判超时（净工具双份各自修复）
- VM 服务级部署：boot_id 三验一致零重启，182 工具/新服务落位，psi_snapshot 在 #59 内核诚实降级 unavailable

## 发布物
- ISO：L1 w7i-build-iso 产物 AIKernel-0.1.0-alpha.13.0-x86_64.iso（ab6a98e7）+ 宿主机副本
- 仓库：51 文件 +8584/−92（feat）+ manifests（1064 行实数）；fresh clone 1070 文件 1064/1064 校验
- VM：~t/aik-alpha13-backup-20261025T201634（回滚备份）

## 遗留与待办
- **B-098（用户拍板）**：仓库历史泄露 sudo 密码（⟨SECRET-1⟩，自 5c66793 起公开）——建议改密+filter-repo 清洗+重打 tag
- **B-097**：lsm= 多令牌单生效（可 overlay 修 security/security.c 或维持单令牌策略）
- VM 内核仍 #59：A/B 升级待批（升级后 PSI/event_listen/内核 lsm 生效；qemu 全套已验证 #60 无回归）
- 观察项：REPL tools 列表 Channel 列渲染 "unknown"（JSON 内 channel 值正常）；SYSTEM-ARCHITECTURE 快照数字（162/14）早于终态（182/16），README 已注"以 tools.json 为准"
- P4 未动（按计划）：sched_ext 试点运行、内核裁剪（DRM/声卡/WLAN≈-3~5MB）、aikd 事件网关出厂、语料先行元能力、六段组合语料显式化
- 证据：evidence/w78/{kernel,agent-a,agent-d,agent-e,docs,release,vm-deploy,repo}/
