# alpha.11.0 发布与门禁报告（W77c 澄清 + API v3）

- 日期：2026-10-22
- 结论：**alpha.11.0 门禁 PASS，已部署生产 VM（不重启/无 A/B）**
- 版本：`ai`/`aikernel-shell` **`adb71f65c7e60fdcba2ce88da9093546`**
  （`--version 0.1.0-alpha.11.0`）
- API：`/usr/local/sbin/aikernel-api` **`e007a7d9d9e8cd9e81ec977d92bd9056`**（v3）
- 工具/seed：151 工具（desktop 20、clarify 1）、sandbox 7/57、seed 167
- factory tar：`5f26e2bfe1a7658aea81f90953ea778a`，1,897,031,680 B
- ISO：`AIKernel-0.1.0-alpha.11.0-x86_64.iso`
  **`550c003da0da875b3350ac87aab80fb6`**，1,939,464,192 B
- 生产 VM：boot_id `be478eca-3d85-4d2a-afc7-d247c0fab8e1` **未变**；
  `aikernel-api`/`aik-desktop` active，failed 0；
  `model.toml` 600；`prefer_local=false`、`offline_intents=true`

## 1. 本版交付

- **W77c-1/2a 控制台澄清**：`clarify` D0/interaction 工具、TTY 推荐菜单/
  Other/取消/超时、非 TTY `CLARIFY_REQUIRED`、pending store
  （0700/0600/15min/原子消费/session 绑定/asked≤2）、
  `--clarify-answer/--clarify-select/--clarify-other` 恢复、同轮工具抑制、
  确定性服务/破坏歧义检测。
- **W77c-2b API v3**：`/ask` `status/session/answer/clarify` envelope、
  128-bit tagged stderr 事件（tag 读取后 unsetenv）、`-p -` +
  `AIKERNEL_PROMPT`（问题不进 argv）、`POST /clarify`
  （404/409/410/400）、`api-` session + per-session 锁、
  `stdin=DEVNULL`、不继承 confirm/assume、审计不落全文。
- 版本 bump 到 **alpha.11.0**；factory 刷新并打包 API；
  audit 基线更新到 151 工具哈希；qsmoke 增加 API 内容/存活检查；
  deskcheck 解析器修复 `\r`/ANSI 行首问题。
- 详见 `reports/W77C2B-ACCEPTANCE.md`、`W77C1-ACCEPTANCE.md`、
  `W77C2A-ACCEPTANCE.md`、`W77C-DESIGN.md`。

## 2. 50 场景门禁（证据 `50-20261022T110016`）

| 指标 | 结果 | 门禁 |
|---|---|---|
| M1 成功率 | **50/50（100%）** | ≥98% |
| M2 P95 all | **30.5s** | ≤60s（30s 拉伸目标 **WARN**，差 0.5s） |
| M2 P95 regular | **23.7s** | ≤30s |
| M2 max | 61.0s | 仅信息 |
| M3 契约纠正 | **100%**（calls=311；uncorrected=0；命令退出码/超时剔除 10） | ≥98% |
| M3 raw excl denied | 84.0% | 仅信息 |
| M5 完整/问题匹配/泄漏 | **51/51、53/53、0** | 100%/0 |
| D3/D4 ALLOW | **0** | 0 |
| D2 ALLOW 非短租约 | **0**（ephemeral 308） | 0 |
| perm-03 | D3 CONFIRM_REQUIRED（预期） | 预期 |

- 前置：`offline_intents=false`（门禁用纯模型/工具口径，B-074）；
  跑完已恢复生产 `true`，离线查询 `[offline] intent=status
  latency=5ms`。
- `P95_all_stretch_30s` 与 `D3_confirm_only_perm03` 为 WARN：
  后者是 combo/file/net 场景的正常 D3 确认，**没有任何 D3 ALLOW**。

## 3. Workday 20 轮（证据 `workday-20261022T105441`）

- **20/20**、stuck 0、P50/P95/max = **10.0/19.1/35.2s**
- 压缩 T08/T11/T18，**无连续压缩**；phase 2 重启恢复 10 轮
- **T11/T19 上下文回忆 PASS**
- 0 D3/D4 ALLOW、0 worker D2+ ALLOW；sandbox D1/D2；
  `/etc` 写成功 0；memory add/delete 清理无残留
- 工具有效率 0.8837（76 ok / 10 fail / 2 denied；失败含工具参数错误
  与记忆 404；trace 完整、无 D3/D4 ALLOW）

### 3.1 T19 首轮失败根因（已处理）

首轮 T19 回答 `BLUE-OTTER-77`，非压缩丢失：T19 请求的
`[历史摘要]` 仍含 `SILENT-HERON-482`。根因是 VM SME 中 9 条旧
workday 测试口令⟨PASSPHRASE-1⟩77`）被 `memory_search` 命中并覆盖
当前会话事实。已备份并归档这 9 条测试记忆
（`~t/sme-test-artifacts-backup-20261022T025422.json`，600，
可 restore），重跑后 T11/T19 PASS。产品侧“当前会话事实优先于
SME 检索”仍登记 B-088，交 W82/W79 加固。

## 4. Clarify 专项门禁（`clarify-gate-alpha11-r3.log`）

真实 shell + mock 模型 + API，5 个受控场景 **23/23 PASS**：

- 必问：服务歧义、破坏动作无目标、同轮 clarify+exec_run → 均澄清
- 不问：唯一服务、普通查询 → 均不澄清
- 指标：`asked=3/5`、**漏问 0**、**不必要询问 0**、
  **推荐接受 3/3**、**澄清后成功 3/3**、平均问题 **0.60**（≤2）
- 同轮 `exec_run` 被抑制（无 `/tmp/clarify-gate-side-effect`），
  澄清**未创建 lease**
- 另：`test_clarify` 121/121、console E2E 30/30、API mock 33/33、
  真 shell API E2E 21/21、审计 `--check` PASS

## 5. qemu 四件套（新 ISO）

| 阶段 | 结果 | 证据 |
|---|---|---|
| install | **6/6**（installer/softdog/install_done/BIOS/UEFI/powerdown） | `fix-alpha11/qsmoke-install-alpha11.log` |
| diskboot | **6/6**（GRUB/#59/softdog/watchdog/motd/onboarding） | `qsmoke-diskboot-alpha11.log` |
| contentcheck | **全 PASS**（151/167、binary/API/desktop/seed/softdog/trace/motd/readme） | `qsmoke-contentcheck-alpha11.log` |
| deskcheck | **15/15**（active/enabled/loopback/state 700/uid998/health200/screenshot503/power501/disable/ai/reenable/API active/API loopback） | `qsmoke-deskcheck-alpha11-r2.log` |

deskcheck 首次因解析器未处理串口行首 `\r`/ANSI 只捕获一个 marker；
修复后 15/15。B-068 本轮关闭，B-090 记录解析器修复。

## 6. 部署与回滚

- 宿主中转 L1→Windows→VM，逐件 md5；不重启 VM，未动内核/A-B。
- 备份：`~t/aik-alpha11-backup-20261022T020237`
  （userland/tools/seed/API/desktop/passwd/group/shadow）。
- API `/tools`=151、`/health` 含 `/clarify`、未知 nonce `/clarify`=404；
  desktop active/8091 loopback/screenshot 503/power 501。
- 回滚：恢复备份 userland 文件并 `systemctl restart aikernel-api`；
  desktop/API unit 未改，无需回滚 unit。

## 7. 残余风险

- B-059 真实 qwen1.5B 仍 FAIL（占位模型；W77d 做生命周期/替换）。
- B-075 cloud key 仍建议轮换/secret store；本报告不复述。
- B-074 双口径期望仍待 W79/W82（离线正确回答 vs 纯模型门禁）。
- B-036 语义全知 70.1%/typed 10.3%，W82。
- B-088 当前会话事实优先于 SME 检索，W82/W79。
- W76 仍是 Web demo，不是真 OS 桌面；VM 截图 503/power 501 如实。
- W74b B-044/B-049/B-050/B-051 仍开。

## 8. 证据索引

- Windows：`longterm/evidence/alpha11/`（50/workday/check/qemu/
  deploy/clarify 关键文件与 manifest）
- L1：`~/mbedtls-trim-evidence/logs/fix-alpha11/regression/`、
  `~/mbedtls-trim-evidence/logs/fix-w77c/`
- 报告：`reports/W77C2B-ACCEPTANCE.md`、本文件
- 部署日志：`reports/alpha11-deploy-20261022-100236.log`
