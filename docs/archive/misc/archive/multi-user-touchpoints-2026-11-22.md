# P-2 多用户面——触点地图（2026-11-22 探子勘探，设计棒地基）

> 来源：只读勘探代理（仓库镜像 64d6184）。设计棒据此起稿。
> 锚点均相对仓库根；work 侧文档在 work/refactor/。

> **2026-11-25 使用说明**。以下是 P-2 开工前的触点快照。多用户链已有 17.11.1
> 实物和 v13 候选两套证据，更新看 [多用户设计 §15–16](../../architecture/console/multi-user-console.md)。
> per-seat 登录身份已通过候选散件验证。无特权沙箱、审计防自改、租约及确认状态按用户隔离
> 仍归 CON-02/03，17.12 的 142 整盘验收归 OPS-03。

## 1. 用户身份现状（三层单用户）

- **出厂 rootfs**：`agent/ai/build-rootfs.sh:59-63` root 密码锁定（passwd -l）+ 公钥进 /root/.ssh/authorized_keys（**注入钥=宿主 aikernel_ed25519，141 实证一致**——142 ssh 通道据此打通）；:87-99 agetty `--autologin root`（tty1+ttyS0 两 drop-in）；:108 /root/.profile 按 TTY 分流 exec aik-console（ttyS0/tty1 接管，**SSH=/dev/pts 不匹配=保留 bash 运维通道——出厂设计正道**）。
- **occ gate**：`agent/ai/occ/occ_tui/tui_gate.c:27` GATE_USER "admin" 硬编码；凭据 `/etc/aikernel/console-gate`（:38，env AIK_CONSOLE_GATE 覆盖）单条目 `admin:$6$哈希:ts`（写 :155 读/验 :83-90）；盐 urandom 8 字符（:104-114）；常数时间比较（:129-141）；3 错冷却 10s（:29-30）；旁路=ai.skipgate=1 引导参（:53）/env AIK_CONSOLE_GATE_SKIP（:621）。**无用户列表、无 per-user 记录**。SETUP 并发防覆写 :495-510；文件删除=复位转向导 :579-585。
- **occ 数据面**：全按 $HOME——OCC_DB ~/.occ/sessions.db、OCC_MODEL_TOML ~/.aikernel/model.toml（occ.c:26-29）、state/theme（occ.c:4335,4698）、snapshots/trace（occ_tools.h:43-44）。
- **/etc/passwd 消费方**：`agent/ai/policy/ai_lease.c:211-238` uid_to_name 直读；`ai_user_policy.c` 组判定直读 /etc/group。
- **ssh 面**：openssh-server（build-rootfs.sh:55）；`factory/etc/ssh/sshd_config.d/50-aik-hardening.conf:8-14` PermitRootLogin prohibit-password + PasswordAuthentication no（密钥制运维通道）。

## 2. 权限面（已 uid 化=多用户就绪度高）

- sudo=外部依赖仅一处用途：`occ_tools/sandbox.c:193-223` sudo -n 探测+argv 前缀（euid0 免）；:350 非 root 无 sudo -n→bash 工具整体拒绝（不降级裸跑）。doas 全仓零命中。
- **档位判定**：`policy/ai_user_policy.c:368-392` ai_policy_mode_for_uid——uid0=PRIVILEGED、sudo 组（policy.conf [wheel]）=CONFIRMED、其余 RESTRICTED；`factory/etc/aikernel/policy.conf` 三段。
- W2 语义（J-7=A）：root W2=NEED_CONFIRM（弹框放行），非 root W2=DENY（受限硬拒）；写域安全区=/tmp∪/var/ai∪$HOME 子树（`tools.c:447-469`，~/.occ 恒拒）；bash 含 sudo→W2（tools.c:3443-3444）。
- /su：occ.c:3772-3803 验 gate 同一 admin 哈希→tier=PRIVILEGED（:3335-3360；/su 0 回落 :601-606）——**多用户需重定义（验目标用户自己的凭据）**。
- 沙箱：deny 表含 /root（sandbox.c:236）需扩 /home；非 root 沙箱依赖 sudo -n。
- 审计：`ai_user_policy.c:414-483` 行含 uid=/user=/mode=/tool=/lease=/danger=/confirm=，落 $HOME/.aikernel/audit.log（:458-467）；已知残余 B-051 同 UID 可改自己 audit.log（CAPABILITY-GAPS.md:35）。

## 3. 加第二个用户会牵动的面（触点清单）

登录链（autologin drop-in×2/.profile 分流/aik-console 日志 /root/*）｜gate（GATE_USER/单条目格式/用户选择 UI）｜per-user occ 数据（$HOME 全套天然隔离；出厂模型配置只在 root 家=首启向导语义要重审）｜共享面（/var/ai/work 回退、sandbox-artifacts、/var/lib/aikernel/leases 全局、/run/aikernel/confirm、/run/aik-occ-exit 单文件=aik-console:46 多控制台已触）｜沙箱映射（deny 扩 /home；无 sudo 用户 bash 全灭→须答 sudoers 策略或 unprivileged 模式）｜服务面（aipd/aistreamd 单实例 root、Environment=HOME=/root；aik-desktop User=aikdesk/ollama User=ollama=仅有的专用账号先例；8091 桌面 loopback 无鉴权=W76-R2 已知）｜审计聚合（跨用户读取无工具=G-25 域）。

## 4. 已有半成品

- `factory/etc/aikernel/tools.json:3257-3270`：useradd/usermod/userdel/groupadd/groupmod/groupdel/chmod/chown/passwd/setquota **已在 W2 白名单**（执行通道就绪，缺结构化工具/身份面=G-012）。
- shell 命令面无 cmd_user*；测试：test_gate.c/test_gate_pty.c（gate）、test_w2gate.c:114,118,370（passwd/shadow 写读用例）、test_w2_confirm_pty.c:531,774（/su+档位）、sandbox/tests/run.sh:54,119-131（非 root）、t9d_factory_gate.sh（出厂 gate 演练）。

## 5. G-007/012/025 原文（CAPABILITY-GAPS.md，P1 波次建议 W84）

- **G-007**（:26）磁盘配额：quota/repquota/setquota 缺失→quota.get(user/group) 返回 blocks/inodes soft/hard；缺失明确 unavailable。
- **G-012**（:31）sudoers/policy：sudoers 仅 root 可 cat、policy.conf 原始文本、无写入工具→identity.policy_get 结构化规则；policy_set=D4 强制确认+回滚。
- **G-025**（:44）登录会话：loginctl/who 不在白名单→session.list 返回 user/tty/seat/remote/idle JSON。

## 6. D-3 SENSE 解冻捆绑（SENSE-REDACT-DESIGN.md）

多用户立项轮同步三件：①出厂翻 `SENSE_REDACT=soft`（温和默认，:265-266,271）②/proc/ai 权限=文件权限+uid 隔离（:122）③aikd parquet 存量数据治理（:123）。敏感级 H=跨用户身份/内容直泄（:71）；pid/comm/uid 迁移/IP/model_path（含用户名家目录 :57-58,98-113）多用户下必须处理；出厂 off 的另两理由（T8 parquet 零脱敏训练契约 :259-262；字节级差分/重放门 :262-264）。

## 设计含义速记（棒前判断）

1. 档位面已 uid 化=改造重心在**身份供给**（gate 多条目+OS 用户）而非权限引擎。
2. 正典对齐：TASK-BOOK §1.1:41-52「档位决定要不要问，而非能不能做」。
3. 最小闭环候选：gate 多用户（console-gate 多条目+用户选择）+useradd 面真用户+per-HOME 数据+审计聚合读；sudo/doas 策略=独立子项。
