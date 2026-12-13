# W74 主会话独立验收结果（最终）

- 日期：2026-10-20 23:35 +08:00（L1 时间）
- 对象：W74 授权租约与意图保险丝
- 结论：**W74 通过主会话独立验收**；核心授权模型已落地，剩余为 W74b/后续波的已知项，不阻断 alpha.10 继续。
- 未部署生产 VM；50 场景/20 轮 workday 待 24h soak 结束后执行。

## 1. 独立构建与测试

- `flock ~/aik-build.lock` + `make clean && make -j1`：RC=0；英文 `warning:` = 0；仅既有静态链接 `getaddrinfo` 中文链接器提示。
- 主二进制 md5 可复现：`7174af2f8e5749f598026f89b15aab58`（ai/aikernel-shell 同）；`aik-sandbox` 仍 `2fff6180`；注册表 `a44f4045`/`e7f909d6` 未变。
- `make -C tests clean && make test`：RC=0；`test_lease` **89 PASS / 0 FAIL**；`test_lease_gate` **98 PASS / 0 FAIL**；`test_make_deps: ALL PASS`。
- `test_registry_manifest.py` ALL PASS；`tool_count=130`；`tool_names_sha256=ffc38f17…` 未变。
- 测试日志唯一 `FAIL` 行是 `test_ask_repair` 的负向用例（整串命令应失败），不是测试失败。

## 2. CLI 与正向加载

- `./ai --help` 含 `-y`（D2 短租约）、`--lease <id>`、`--confirm <nonce>`。
- `./ai --lease /nonexistent -p hi` RC=1；`AIKERNEL_LEASE=/nonexistent` RC=1；错误清晰。
- 非 root `/lease issue` 拒绝“仅 root + 交互终端”。
- 临时 0700 目录 + 0600 租约文件 → `--lease L-CLI-TEST` 正常加载并打印 ceiling/scope。
- `/lease list` 空目录显示“（无租约）”。

## 3. 安全/授权专项（独立复核）

- D3 写形态：`date -s/--set/位置参数`、`hostname` 设置、`dmesg -c/-n/-D/-E`、`smartctl -t/-s/-o/-S/-X`、`ss -K` → D3；`-y` 只返回 CONFIRM_REQUIRED；读形态（`date +format`、`hostname` 无参、`dmesg` 无参、`smartctl -a`、`ss -l`）保持 D0。
- D4：SSH 私钥 `/.ssh/id_*`、`/.ssh/identity`、`/etc/ssh/ssh_host_*`、`sshd_config`、`/etc/pam.d`、`/etc/security`、`/etc/crypttab` → D4；`known_hosts` 不升；读私钥仍 D0；D4 + 非 root 直接 `d4_requires_root`，root 才进入强确认。
- D3 lease 可放行上述 D3 写；D2 lease 遇 D3 DENY；D3/D4 越界不进入交互。
- 租约/确认存储 `/var/lib/aikernel`、`/run/aikernel` + 审计 `$HOME/.aikernel`/`~t/.aikernel` + trace `/var/log/aikernel` 写保护：tee/rm/cp/mv/sed/gcc/相对路径/`..`/symlink 全部拒绝；`cat` 读仍允许；`ai_policy_audit_ex` 追加正常。
- early deny 后 `ai_lease_last_reset()` 清空，tool_call trace 不再带上一笔 danger/lease。
- live 撤销（marker + inode/size/mtime）与 ephemeral 过期回落 NONE（D1 自动、D2/D3 确认、D4 强确认）均有测试。
- 未初始化 ctx 自动 NONE，不回退旧 `-y`/assume_yes；旧 `ai_policy_gate_reason` 生产调用点为 0。
- `TR_ASK_SYS_ASSUME_YES` 中英文已改为“-y 仅 D2；D3/D4 仍需确认/显式 lease；CONFIRM_REQUIRED 不重试”。

## 4. 生产零变更

- `AIKernel/**` 与 `agent/ai/sandbox/**` 自 22:50 起 0 个文件变更；`arch/x86/boot/bzImage` 仍 `a50cafa6`。
- VM `/usr/local/bin/ai`/`aikernel-shell` 仍 `aa58b09f`；tools JSON 仍 `a44f4045`/`e7f909d6`；uptime 连续、0 failed；未部署/未重启。
- 未访问宿主「记忆插件」；证据无密码/API key。

## 5. 通过标准对照

| 标准 | 结果 |
|---|---|
| D2+ 有 lease/确认 | 通过（NONE D2/D3 确认；EPHEMERAL D2；EXPLICIT scope/ceiling） |
| 0 未授权 D3/D4 | 通过（D3/D4 分类 + 非 root D4 DENY + worker D2+ DENY） |
| `-y` 不绕过 D3/D4 | 通过（D3/D4 CONFIRM/CONFIRM_D4） |
| 撤销/过期/跨用户/路径穿越 fail-closed | 通过 |
| 全量测试/0 warning/130 工具 hash | 通过 |
| 生产 VM 零变更 | 通过 |
| 50 场景/20 轮 workday | **待 soak 结束后执行**（未部署） |

## 6. 剩余项（W74b/后续）

- B-049：gate 审计先记 ALLOW，executor 路径层随后 `E_PARAM_PATH` 拒绝；`tee ~t/.aikernel/audit.log`、`tee /etc/x` 的 audit 行可能误读为成功（最终 tool_call trace 准确）。W74b 预检前移或补 final DENY 审计行。
- B-044：进行中的 D3 外部命令撤销时不能强制中止/回滚，只拒绝后续动作；W74b/W80。
- B-045：root AI 可用 python3/apt 等任意代码通道自签租约；签名/独立 Broker 留 W83/W86。
- B-046：无密码学签名；live 指纹同秒等长改写可能漏检；TOCTOU；W86。
- B-047：D4 工具未进注册表；`lease_request` 工具留 W74b/W79。
- B-048：danger 映射在运行时表，未进 tools.json 元数据；W75/W82 外部化。
- B-050：旧 `ai_policy_gate_reason` 保留 assume_yes 语义，生产调用点 0；W74b deprecated。
- B-051：非 root 同 UID 可改写自己的 `$HOME/.aikernel/audit.log`；独立 append-only collector 留 W83。
- B-043：无精确 pre-W74 `orig/`；后续波次改前必须 `cp -a`。

## 7. 证据

- 子智能体：`~/mbedtls-trim-evidence/logs/fix-w74/`（build/tests/cases/trace/audit/diff/md5/orig/manifest/cli_probe）
- 主会话：`fix-w74/main-accept-final/`（clean build/test、pre/post md5）
- 报告：`~/aikernel-longterm/reports/W74.md`
- 文档：`~/linux-6.18.39/agent/ai/docs/W74-LEASE.md`

## 8. 下一步

1. soak 结束后：部署 W74 用户态二进制到 VM（备份、无内核/A-B 变更），跑 50 场景 + 20 轮 workday，M1/M3/M5 对比 alpha.9.0。
2. 并行：W76 桌面能力面 v1 + W75 审计重跑（G-001 关闭、DT-03/06 更新）。
3. 随后 W77 本地大脑/离线，再 W78 内核闭环试点。
