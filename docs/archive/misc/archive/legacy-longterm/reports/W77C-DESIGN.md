# W77c 控制台询问/决策协议（设计与验收）

> 状态注记（2026-10-23，alpha.12.0）： 本文协议（clarify 工具/TTY 菜单/nonce/API v3）仍是现行基础；W77e（2026-10-23，随 alpha.12.0）在其上演进：询问纪律 7 条进 system prompt、评分制 detector、跨会话去重+答案记忆、链级 2 问预算、非 TTY 过期自动选推荐（authorization 永不自动）。见 `W77E-DESIGN.md`/`W77E-IMPL.md`。

日期：2026-10-22
状态：W77c-1/W77c-2a/W77c-2b 均已通过主会话验收；已随 **alpha.11.0** 发布并部署（见 `ALPHA11-RELEASE.md`、`W77C2B-ACCEPTANCE.md`）
定位：控制台优先。AI 不确定时主动询问，给推荐与选项；澄清不是授权。

## 1. 宪法对齐

- AI 是提问者：疑问由 AI（或 shell 的确定性检测器）发起，不是系统替 AI 决定。
- 人是授权者：澄清只收集意图/范围/策略；D2+ 动作仍走 W74 lease / CONFIRM_REQUIRED。
- 不增加权限墙：clarify 是 D0/R，不创建租约、不执行动作。
- 本地/云同一能力面：clarify 工具对云与本地模型都可见；本地模型可由 shell 槽位填充，
  模型只在受限 JSON 里选择。

## 2. W77c-1 协议

### 2.1 clarify 工具（注册表）

- name: `clarify`；channel: `interaction`；risk: R；danger: D0；domain: `sysadmin`。
- 参数：
  - `kind`: `intent|scope|strategy|authorization|recovery`（默认 `intent`）。
  - `header`: 可选短标题（如“选择要重启的服务”）。
  - `question`: 单行，≤1024 字符。
  - `options`: 2–4 个；每项 `id`（唯一，保留字 o/other/q/cancel 禁用）、`label`、
    可选 `description`、`why`（推荐证据；推荐项必填）、`impact`、`rollback`、
    `danger`（D0–D4，缺省继承请求级 danger）。
  - `recommended`: 唯一推荐 id；`authorization` 可省略。
  - `default`: 可选，必须引用 option id；`authorization` 且 danger D3/D4 禁止。
  - `multi_select`: bool，默认 false。
  - 请求级 `danger`: authorization 必填 D0–D4；其他可选。
- 校验：2–4 选项、id 唯一/长度/字符、推荐项存在且 why 非空、default 存在且非 D3/D4、
  D3/D4 选项 impact/rollback 非空。
- 约束：一次一问；单次 ask 最多 2 问；超限返回错误让模型不再问、直接推进。

### 2.2 TTY

- 显示 header + question；推荐项置顶并标“（推荐）”，default 标“（默认）”。
- 每项显示 label + 简短 why/impact/rollback（不刷屏）。
- `[o]` Other 自由输入；`[q]` 取消；无效输入最多 3 次。
- 菜单与 Other 输入有 15 分钟超时（与 nonce TTL 一致）；超时=取消，绝不自动选 default。
- 选择结果作为 clarify 工具结果 JSON 回填模型，模型在同一 ask 继续。
- 若模型同一轮还调用了其他工具：**全部不执行**（TTY/非 TTY 一致），回填
  “not executed (clarify pending)”，等答案后的下一轮再执行。

### 2.3 非 TTY

- 不阻塞；写一条 `CLARIFY_REQUIRED` JSON（`status/version/nonce(cq-…)/expires_at[_ms/_iso]/
  kind/header/question/danger/multi_select/recommended/default/options[]`）作为最终答案，
  `end_reason=clarify_stopped`，退出 0。
- 同轮其他工具不执行；不创建租约；不执行待办动作。
- W77c-1 只生成 nonce/expiry 元数据，不做 pending 恢复；调用方可用同一会话把答案作为
  下一条消息继续（非正式、无 nonce 绑定）。正式恢复见 W77c-2。

### 2.4 确定性歧义检测（小模型/本地路径）

- 仅 `pre_retrieve`（本地模型）默认启用；`AIKERNEL_CLARIFY_DETECT=0` 可关。
- 两类：
  1. 服务 restart/stop/start 未给 unit：从 `systemctl list-units --type=service
     --state=running` 取候选；≥2 才问，唯一候选不提问。
  2. 删除/清空/移除未给目标：从 `/tmp` 实测候选（最多 4）+ Other；唯一候选不提问。
- TTY 选择后把 `[clarify] 问题 -> 选择` 追加到 question，模型继续；非 TTY 生成
  CLARIFY_REQUIRED 并停止。
- 候选来自实时状态，不凭空生成；问题/选项可审计。

### 2.5 trace 与指标

- `clarify_request`: nonce、kind、question、option ids、recommended、multi_select、tty。
- `clarify_answer`: nonce、kind、selected ids、text、status（answered/other/cancelled/
  invalid/required）、attempts、elapsed_ms。
- 指标（W77c 验收采集）：
  - 不必要询问率：无歧义任务被问的比例（应低）。
  - 漏问率：有歧义任务未问的比例（应低）。
  - 推荐接受率：选 recommended 的比例。
  - 澄清后任务成功率。
  - 平均问题数/任务（≤2）。
  - 0 未授权 D3/D4；clarify 不产生 lease。
- 目标值：歧义场景集漏问率 0；不必要询问率 ≤10%；推荐接受率记录（不设硬门槛）；
  澄清后成功率 ≥90%。

## 3. W77c-2a CLI pending/resume（console 回答路径）

- 非 TTY CLARIFY_REQUIRED 同时写 `$HOME/.aikernel/clarify/pending/<nonce>.json`
  （目录 0700、文件 0600，TTL 15 分钟）。记录 session/original_question/clarify
  问题与选项/expires_at；不含密钥。
- 新 CLI：`ai --clarify-answer <nonce> --clarify-select <ids> [--clarify-other <text>]
  [--session <name>]`。加载并校验 nonce/TTL/session/选项，原子消费（pending→consumed）
  后，以“原问题 + [clarification answer] 问题 -> 选择”重跑同一 session 的 ask。
- 校验失败（未知/过期/已消费/session 不符/选项不存在）→ 错误退出，不调用模型。
- 澄清仍不产生 lease；D2+ 动作后续仍走 W74 gate。
- API 侧（W77c-2b）只需：`/ask` 检测 tagged CLARIFY_REQUIRED → 返回 `status/clarify`；
  新 `/clarify` 路由校验 nonce 后调用上述 CLI（带 session id），并加 per-session 锁；
  `stdin=DEVNULL`。不把 nonce/answer 放日志全文。

## 4. W77c-2b API 集成方案（来自只读调研）

现状：`POST /ask` 只读 `question`，`subprocess.run([ai,"-p",q], capture_output=True,
timeout=300)`；200 永远返回 `{"answer": stdout}`；`CONFIRM_REQUIRED` 只是文本。
`clarify` 的 JSON 会被包在 `answer` 里，且默认工具卡片会截断，不能靠字符串扫描。

建议：
1. **可信事件通道**：API 生成每次请求的 128-bit tag，注入 `AIKERNEL_EVENT_TAG`；
   shell 在非 TTY clarify 时向 stderr 写恰好一行
   `AIKERNEL_EVENT <tag> {"status":"CLARIFY_REQUIRED",...}`；API 只解析匹配 tag 的行，
   验证后从 answer 中剥离。模型幻觉/注入无法知道 tag。
2. **响应 envelope**：`{"status":"ok"|"clarify_required","answer":...,"clarify":{...}}`；
   clarify 用 HTTP 200，旧客户端仍能显示 answer；`answer` 用规范问题/选项渲染，不塞 raw JSON。
3. **回答路由**：`POST /clarify {"nonce":"cq-...","selection":["1"]}`（或多选数组 + other）；
   shell 侧 pending store 为权威：`/run/aikernel/clarify` 0600、TTL 15min、绑定 session/
   question/option set、原子 rename 消费、单次使用；未知 404、过期 410、已用 409、非法 400。
4. **会话**：API 目前所有调用共享 `default` 会话，必须加 server 生成 session id + `-s`，
   每会话串行锁；`stdin=subprocess.DEVNULL` 防止 API 进程在 TTY 中被 clarify/lease 阻塞。
5. **安全**：clarify 不设置 `AIKERNEL_CONFIRM_NONCE`/`AIKERNEL_ASSUME_YES`；D3/D4 仍需
   Principal `/lease confirm`；API 不自我授权。日志只记 nonce 前缀/选择数量/danger，不记
   问题/答案全文；不要把问题放 argv（`/proc/<pid>/cmdline`）。
6. **复用**：W74 的 nonce 格式/0600 pending/过期/绑定/原子消费；但 clarify 用独立 store
   和 `cq-` 前缀，绝不能与 lease confirm 的 nonce 命名空间混用。

## 5. 验收清单

- [ ] registry 151、clarify interaction/R/D0、sandbox 表 7 无 clarify、seed 167。
- [ ] `test_clarify` 覆盖解析/校验/多选/Other/取消/超时/非 TTY/max 2/无 lease/D3-D4/
      检测器/trace；全量 `make -C tests test` RC=0。
- [ ] clean build `ai`/`aikernel-shell` 同 md5；`audit_capabilities.py` 151/151。
- [ ] TTY PTY：推荐置顶、选择回填、同轮其他工具被抑制。
- [ ] 非 TTY：CLARIFY_REQUIRED JSON 完整、同轮其他工具不执行、end_reason=clarify_stopped。
- [ ] 歧义场景集：服务缺 unit/破坏无目标必问；唯一目标不问；无关问题不问。
- [ ] trace：clarify_request/answer 完整、无密钥；0 未授权 D3/D4。
- [ ] 指标：漏问 0、不必要询问 ≤10%、澄清后成功率 ≥90%、平均问题数 ≤2。
- [ ] alpha.10 交付物未被改动（factory/ISO/VM 仍 547675/8b9513）；W77c 部署另起版本。

## 6. 未决/风险

- W77c-1 非 TTY 无 pending 恢复；调用方靠会话继续，非正式绑定 → W77c-2。
- TTY 超时/取消后模型不再继续；用户需重新下指令（可接受，避免自动执行）。
- 检测器只覆盖服务/破坏两类；更多歧义类型（多文件匹配、约束冲突、范围过大）后续。
- 本地 1.5B 可能不调用 clarify；shell 检测器是主路径，W77d 再做受限 JSON 选择。
- API 共享 default 会话是现网风险（W77c-2 必须加 session id/锁）。
- 澄清选项的 `danger` 是信息性；真实动作的 danger 由 executor 重新分类。
