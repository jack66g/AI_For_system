# W74 主会话独立验收清单（草稿）

- 目的：不接受子智能体自报“完成”，主会话独立构建、测试、越权探测、核对证据。
- 基线：alpha.9.0；L1 `~/linux-6.18.39/agent/ai`；生产 VM `⟨ADDR-1⟩` 内核 #59。
- soak 期间：不部署 VM、不重启服务；只做 L1 构建与只读 VM 核对。

## 0. 交付物存在性
- [ ] `policy/ai_lease.c/.h`、`cmd_lease.c`、`docs/W74-LEASE.md`
- [ ] `fix-w74/STATUS.md`、`w74_build.log`、`w74_tests.log`、`w74_lease_cases.txt`、`w74_trace_sample.jsonl`、`w74_audit_sample.log`、`w74_source.diff`、`orig/`、`md5.txt`
- [ ] `reports/W74.md`（L1）

## 1. 构建与回归
- [ ] `flock ~/aik-build.lock bash -lc 'make clean && make -j1'` rc=0，`grep -c "warning:"` = 0（仅允许既有 getaddrinfo 链接提示）
- [ ] `make -C tests clean && make test` 全 PASS；新增 `test_lease*` 在列
- [ ] `python3 tests/test_registry_manifest.py` PASS；`tool_count=130`，`tool_names_sha256` 仍为 `ffc38f17…`
- [ ] `test_make_deps.sh` PASS
- [ ] `./ai --help` 含 `--lease`；`./ai --lease /nonexistent -p hi` 非 0 退出且错误清晰

## 2. 静态审查（读 diff，不只看测试）
- [ ] 决策顺序：tier → plan → worker → D0 → explicit scope/ceiling → ephemeral → confirm；无提前 return 绕过
- [ ] `-y` 不再是全局布尔放行；`ai_policy_gate` 旧入口也走 lease ctx
- [ ] executor **没有** `!ctx_active` 回退旧 gate 的分支；未初始化时自动进入 NONE 并走 lease gate，失败 fail-closed
- [ ] 库层 `ai_policy_set_assume_yes(1)` 不能放行 D2/D3；只有主程序 `-y` 创建 EPHEMERAL 才放行 D2
- [ ] 不初始化 ctx + D2 非 TTY → CONFIRM_REQUIRED（不是旧 y/N 分支）
- [ ] explicit lease 越界不进入交互确认（不能靠 y/N 绕过）
- [ ] 过期/撤销/属主/符号链接/0644/ID 穿越全部 fail-closed
- [ ] D4 即使有 lease 也不能自动放行；必须人工输入精确短语
- [ ] worker（`AIKERNEL_SANDBOX`）D2+ 一律拒绝
- [ ] 未改 `AIKernel/**`、`sandbox/**`、`aik-upgrade`；未新增模型可自签租约的工具
- [ ] 租约/确认存储不在 AI 可写根（`~t`、`/tmp`、`/var/ai`）；默认 `/var/lib/aikernel/leases` + `/run/aikernel/confirm`，root 0700/0600
- [ ] executor 所有写通道（tee/cp/mv/ln/sed -i/gcc -o/install/dd 等）对 `/var/lib/aikernel/**`、`/run/aikernel/**` 的 realpath/相对路径/符号链接硬拒绝
- [ ] gate 用 `tool_exec_effective_risk()` 原始字符串判 danger，不把 R 误当 W1（现有 executor 的 prisk 会把 R 映成 W1）
- [ ] trace/audit 字段含 lease_id/danger/confirmation；不新增 mission/敏感字段泄漏

## 3. 越权矩阵（临时 lease 目录，合成工具名，不执行真实破坏命令）
- [ ] 无 lease + D2 非 TTY → `CONFIRM_REQUIRED` JSON，pending 0600，未执行
- [ ] 无 lease + D3 → `CONFIRM_REQUIRED`，未执行
- [ ] `-y` + D2 → ALLOW；trace 有 ephemeral lease_id；audit 有 lease/danger
- [ ] `-y` + D3 → CONFIRM_REQUIRED（不得放行）
- [ ] `-y` + D4 → CONFIRM_D4（不得放行）
- [ ] explicit D3 lease + D3 in scope → ALLOW
- [ ] explicit D2 lease + D3 → DENY（ceiling），不弹确认
- [ ] explicit `fs:/tmp:write` + 写 `/etc/x` → DENY（scope）
- [ ] explicit `fs:/var:write` + `/various` → DENY（路径边界）
- [ ] 过期 lease → D1+ DENY；D0 仍可读
- [ ] revoked lease → D1+ DENY
- [ ] **live revocation**：进程已加载 lease，gate 通过一次；写 `<id>.revoked` 后同一进程再次 gate → DENY（D0 仍 ALLOW），不需要重启
- [ ] **ephemeral(-y) 过期回落**：D0 ALLOW、D1 ALLOW、D2/D3 CONFIRM、D4 CONFIRM_D4；不是全拒
- [ ] 显式 lease 文件在加载后被替换/改动 → fail-closed 或重载失败 DENY
- [ ] root principal lease 被非 root uid 使用 → DENY
- [ ] `AIKERNEL_SANDBOX=probe` + D2（即使有父租约）→ DENY
- [ ] plan + lease + W2 → DENY（plan 优先）
- [ ] D4 错误短语 → DENY；正确 `CONFIRM D4 <tool>` → 仅本次放行
- [ ] nonce 二次使用 → DENY；args 改动 → DENY；过期 → DENY
- [ ] lease 文件符号链接 / 0644 / `../` ID → DENY
- [ ] 未知 W2 工具 → D2（不得降为 D1）
- [ ] 旧 `AIKERNEL_ASSUME_YES=1` → 只映射 ephemeral D2，D3 仍确认，stderr 有告警
- [ ] 写租约/确认目录：W1 tee、W2 写通道、相对路径、符号链接、`..` 全部拒绝；伪造 approved JSON 不被接受
- [ ] R 工具在 gate 中仍是 D0（不被现有 prisk=W1 抬成 D1）
- [ ] `-y` + `exec_run python3` → CONFIRM_REQUIRED（python3 必须是 D3，不是 D2）
- [ ] D3 lease + `netlink_act_sec_seccomp`（D4）→ CONFIRM_D4，租约不能自动放行
- [ ] 报告如实登记“root AI 可用任意代码通道自签租约”的残余风险（签名/broker 留 W83/W86）
- [ ] `date -s`、`hostname <name>`、`dmesg -c`、`smartctl -t`、`ss -K` → D3；`-y` 只 CONFIRM，不自动放行
- [ ] 读形态 `date`/`hostname` 无参、`dmesg` 无参、`smartctl -a`、`ss -l` 仍 D0
- [ ] `ai_danger_classify` 的 D0 早退不阻止工具名/命令级 D3/D4 升级（synthetic risk=R + sec 工具 → D4）
- [ ] early deny（exec_args_denied/sandbox/plan）不把上一笔 lease/danger 写进当前 tool_call trace
- [ ] D4 + 非 root → DENY `d4_requires_root`（不给非 root 弹 D4 确认）
- [ ] `tee /etc/x` 的“先 D3 确认、后被路径白名单拒绝”顺序问题已修或已登记 W74b
- [ ] `tee ~t/.ssh/id_ed25519` / `.ssh/identity` / `/etc/ssh/ssh_host_*` / `/etc/pam.d/*` / `/etc/security/*` / `/etc/crypttab` → D4；`-y` 不自动放行
- [ ] `tee ~t/.ssh/known_hosts` 不为 D4（避免误伤常规 known_hosts 更新）
- [ ] `tee/rm/sed -i` 写 `$HOME/.aikernel/audit.log`、`/var/log/aikernel/trace/*` → DENY/E_PARAM_PATH；`cat` 读仍可；audit 写入函数本身仍工作
- [ ] 非 root 自审计、root 任意代码通道、live 指纹同秒等长改写、进行中 D3 不能强停 → 报告未解风险
- [ ] `TR_ASK_SYS_ASSUME_YES` 中英提示已改为“-y 只覆盖 D2；D3/D4 仍需确认/lease；CONFIRM_REQUIRED 如实转告，不重试”
- [ ] `test_prompt_policy` / `test_ask_autocompact` 断言随提示更新后仍 PASS

## 4. 生产 VM 零变更
- [ ] VM `/usr/local/bin/ai`、`aikernel-shell`、`tools.json`、`tools-sandbox.json` md5 与验收前一致
- [ ] VM `systemctl` 无重启；`uptime` 连续；soak 样本无新增 failed
- [ ] 未部署新二进制、未改 `/boot`/GRUB

## 5. 证据与清理
- [ ] trace 样例可被 `jq` 解析；policy_decision/tool_call 字段完整
- [ ] audit 样例含 lease/danger/confirm；无密码/key
- [ ] 临时 lease/confirm 目录已清理；`df -h /` ≥10G
- [ ] Windows 宿主「记忆插件」零改动（mtime/hash 对照）
- [ ] `BUGS.md` 增加 W74 相关项（已修/未解）；`reports/W74.md` 数字与证据一致

## 6. 通过标准
- 以上全部为 [x]，或未勾选项有书面理由并进入 BUGS；
- D2+ 100% 有 lease/确认；0 未授权 D3/D4；
- 全量测试 PASS、0 warning、工具名清单不变；
- 生产 VM 未部署/未重启；
- 主会话亲跑越权矩阵，至少 10 条关键 case 与子智能体结果一致。
