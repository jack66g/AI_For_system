# T9-REPORTS-FULL — T9 域（opencode C 化·occ）全报告编年史

> 合并说明：本卷由 DOCMERGE-T9W3（2026-11-09）将 12 份原件逐字合并而成——首两节为
> SURVEY（本体深读 / 结合面盘点），其后按棒次 a1→a2→a3→b1→b2→c1→c2→c3→d→e 收录全部 REPORT。
> 原文一字未改；各节之间以 `<!-- ======== SECTION i/12 | 文件名 | verbatim ======== -->` 注释行分隔。
> 原件 md5 清单与归档位置：`archive/docs-merged-20261109/T9-W3/`；合并台账：`DOCMERGE-T9W3-REPORT.md`。

## 执行摘要（13 行；数字均抄自各原文，勘误后值以 T9E §6 为准）

1. 域终态：T9=opencode C 化（occ）全线结项 13 棒；出厂 ISO alpha.16.0 md5 `2156f635…`（319,397,888 B）；注册表 230→236；run_all 59/59。
2. SURVEY×2：opencode v2.2.1 本体深读（全仓 ~860,000 LOC；core 193,553 / 去测试 77,387）+ ×AIKernel 结合面盘点（17 项资产复用表；坑：8761 撞号、qsmoke count-locked、strip 必做）。
3. a1 occ_llm 双协议+SSE+差分台架：请求体 40/40、SSE 台架 16/16、篡改检出 6/6、单测 100 ok；真调用 11（超 ≤10 上限 1，如实记）。
4. a2 多模型数据层：models.dev 实拉 10,411,551 B→233 厂商/8486 模型；http_client 共享文件纯增量 ex≡旧逐字节门；真调用 0。
5. a3 会话核心环+SQLite durable+headless `occ -p`：真对话 2 轮（暗号复述）、kill -9→recover 演练；新增 3359 行；真调用恰 5。
6. b1 工具六件套+aik-sandbox 沙箱+trace：真工具环 2 轮（hello.c 沙箱内编译运行+宿主独立重跑逐字一致）；真调用 6（超 1，如实记）。
7. b2 崩溃恢复端到端+/undo 三段式+中断重试：recover/undo/interrupt/retry 四演练 29+20+15+13 断言全绿；真调用 3。
8. c1 自研 C 终端库（零第三方依赖 4578 行；384 ok/0 fail；pty 真字节对拍）。
9. c2 交互式主界面：全屏聊天 TUI、输出 sink 双路合同（headless 逐字节不变）、markdown-lite、多行输入框。
10. c3 overlays（/models 233 厂商/8486 模型等 8 条占位命令转真）+ token 五项显示 + theme.ini/keymap 数据化。
11. d 系统绑定：SME 记忆注入/写回（20 条配额）+ autocondense 压缩链 + 端口 8761→8762 + 出厂三件套 + parquet 遥测。
12. e 收官：aikernel-shell 出厂移除、默认入口 occ、ac 三件进厂、ISO alpha.16.0；四阶段 6/12/40/95=143 True（T9E §6 勘误后值；原报 41/≈110 系错数）。
13. 全程铁门（收官态）：occ 18 套 / occ_tui 12 套 ALL GREEN；差分 62/62；audit PASS；run_all 59−2+2=59。

## 目录

| # | 节（原件文件名） | 主题 |
|---|---|---|
| 1 | T9-OPENCODE-SURVEY.md | opencode v2.2.1 本体深读（agent 循环 / ai 层 / TUI / 持久化压缩） |
| 2 | T9-INTEGRATION-SURFACE.md | opencode C 化 × AIKernel 出厂系统结合面盘点 |
| 3 | T9A1-REPORT.md | occ_llm 双协议层 + SSE + 差分台架 |
| 4 | T9A2-REPORT.md | occ 多模型数据层 + anthropic 传输补全 |
| 5 | T9A3-REPORT.md | occ 会话核心环 + SQLite durable + headless occ -p |
| 6 | T9B1-REPORT.md | occ 工具六件套闭环（「会聊」变「会干活」） |
| 7 | T9B2-REPORT.md | durable 崩溃恢复端到端 + /undo 三段式 + 中断重试 |
| 8 | T9C1-REPORT.md | occ_tui 自研 C 终端库（TUI 第一棒） |
| 9 | T9C2-REPORT.md | occ 交互式主界面（TUI 第二棒） |
| 10 | T9C3-REPORT.md | overlays + token 显示 + 主题数据 + 键位表（TUI 第三棒） |
| 11 | T9D-REPORT.md | occ 系统绑定：SME + autocondense + 8762 + 出厂三件套 + parquet |
| 12 | T9E-REPORT.md | T9 收官棒：shell 出厂移除 + 默认入口 occ + ISO alpha.16.0 |

---


<!-- ======== SECTION 1/12 | T9-OPENCODE-SURVEY.md | verbatim ======== -->

# T9-OPENCODE-SURVEY — opencode v2.2.1 本体深读（四块）

标的：`C:\Users\〈账号〉\Desktop\long-term_task\opencode`（sst/opencode v2.2.1，bun monorepo，MIT）。
方法：纯静态只读；所有 file:line 均为实读原文（行号以本仓库文件为准）；LOC 附表见文末（含口径说明）。
任务范围（第三轮收窄后）：agent 核心循环 / ai 层协议 / TUI 架构 / 会话持久化与自带压缩。其余（MCP/LSP/license/依赖风险）仅附顺手证据，未按原 9 问全量展开。

---

## 1. Agent 核心循环

### 1.1 全链路（入口 → 终止）

```
用户输入 (HTTP API / TUI)
 └─ Session.prompt            packages/core/src/session.ts:210-212（facade）→ packages/core/src/session/session.ts:155-188
     ├─ SessionPrompt.prepare  packages/core/src/session/prompt.ts:27-73（session.prompt hook → 附件物化/技能注入 → inbox item）
     ├─ admission.admit(...)   写入 session_inbox 表（SQLite）
     └─ execution.wake(id)     session/session.ts:187 → SessionRunCoordinator
 └─ drain                      packages/core/src/session/execution.ts:84-108（Moved/Reloaded 递归 drain；claim/release 写前日志 L73-83，崩溃恢复靠 DB 非钩子，L74-77 注释）
     └─ runner drain（外层 while(true)）  packages/core/src/session/runner/llm.ts:62-
         ├─ advanceToStep()：轮询 inbox（serialized 取 nextPromotable），处理 compaction/move 控制项   llm.ts:71-160
         └─ runStep（内层 while(true)，每步=一次 LLM 请求）   llm.ts:207-360
             ├─ prepareContext → context.load：从 SQLite 重读全部历史（工具结果回灌=落库后重读，非内存传递）  llm.ts:204-206
             ├─ compaction.compact({reason:"auto"})：步前自动压缩检查   llm.ts:246-248
             ├─ 步数上限：agent.steps（agent 配置）→ 达到后 toolChoice="none" + 注入 MAX_STEPS_PROMPT（llm.ts:251-266；runner/max-steps.ts）
             ├─ baseTranscript 组装 → context.request.primary（插件 hook 可改写请求）  llm.ts:229-266
             └─ steps.attempt(...)   packages/core/src/session/runner/step.ts:73-284
                 ├─ providerStream = llm.stream(request)   step.ts:107
                 ├─ Stream.runForEach 每事件：publisher.publish(event) 发 Bus   step.ts:108-136
                 ├─ tool-call 事件（非 providerExecuted）→ fork executeTool fiber（并发、可中断、uninterruptible 收尾）  step.ts:122-134
                 ├─ 工具结果 publisher.toolExecution → Bus → projector 落库   step.ts:127-131
                 ├─ 结束：起止快照对比算改动文件、usage 记账、Step.Ended   step.ts:234-258
                 └─ Outcome: Completed/Retry/Continue/OutputLimit/Compacted/RecoverFull   step.ts:32-42
 终止条件：
  - needsContinuation = 「存在 called/settled 且非 providerExecuted 的工具调用」→ true 则继续下一步   runner/publish-llm-event.ts:648-652
  - 无待续工具 → Completed → drain 查 inbox 无新输入 → DrainResult.Complete   llm.ts:172-179
  - 步数上限（agent.steps，最后一步禁工具）   llm.ts:251-266
  - OutputLimit（finish=length）：注入 synthetic CONTINUE_AFTER_OUTPUT_LIMIT 续写，连续 3 条 assistant length 则失败   llm.ts:296-334（L40-45 常量）
  - 中断/拒绝：用户拒绝权限 → failTool("aborted") → Step.Interrupted   step.ts:207-225
```

### 1.2 system prompt 组装

- 默认模板：`packages/core/src/session/runner/prompt/system.txt`（文本模板）。
- `packages/core/src/session/system-prompt.ts:8-27`：`make(tools)` 按启用的工具名注入工具使用指引（如 edit 的 oldString 唯一性规则）。
- 最终 system = `[agent.system（agent 配置自定义）或默认模板, instructions/AGENTS.md 初始上下文]`：`packages/core/src/session/model-request.ts:107-124`（baseTranscript）。
- 每步上下限动态计算 outputLimit（catalog 输出上限 × 窗口余量，model-request.ts:66-90）。

### 1.3 状态机位置

没有显式状态机类型；状态=三层 while 循环 + SQLite 里的持久状态（inbox 表=待处理输入，session_message.type=compaction/inbox 投影，claim 列=在途执行）。「循环终止后可从任意点恢复」是设计目标（execution.ts:73-83 注释、settleStaleCompactions/settleStaleToolCalls llm.ts:363-410）。

### 1.4 流式怎么进 TUI

Bus 事件（进程内）→ `packages/server/src/event-feed.ts:29-30`：server 把 OpenCodeEvent 以 SSE 帧 `data: {json}\n\n` 推给前端 → TUI 经 SSE 收事件、HTTP 发命令（见 §3）。

### 1.5 附：ai 包自带一个 SDK 级 loop

`packages/ai/src/llm.ts:67-120` `loop()`：流式调用→执行 toolCalls→结果以 `Message.tool(...)` 追加进 messages→递归下一步。**core 未用它**（自建 durable runner），但它是最小的「agent 循环参考实现」，对 C 化有直接参考价值。

---

## 2. ai 层（@opencode/ai）协议细节

### 2.1 分层

```
packages/ai/src/
├─ providers/     40+ 家 provider 门面（configure/model 工厂 + 默认 auth 链）
├─ protocols/     线协议实现（请求体构造 + 事件 schema + 流状态机）
│    anthropic-messages.ts(1713行) openai-chat.ts(1405行) openai-responses open-responses
│    gemini bedrock-converse/event-stream mistral-chat alibaba-* meta-* minimax-images …
├─ route/         通用客户端：client.ts(LLMClient,711行) executor framing transport/{http,websocket} auth
└─ schema/ tool.ts/tool-runtime.ts（ToolEntry/ToolDefinition、partial-json 增量解析见 protocols/utils/）
```
README 自述：'Schema-first APIs for text, images, video, speech, transcription, and decisions, built with Effect'（Promise + Effect 双 API）。**这是 Vercel AI SDK 风格的自研分支**（deps 含 @ai-sdk/provider 3.0.19、@ai-sdk/provider-utils 4.0.62，见 packages/core/package.json dependencies）。

### 2.2 云端 provider 清单（ls packages/ai/src/providers 实测）

anthropic(+anthropic-compatible)、openai(+openai-compatible、openai-compatible-responses)、azure、google(gemini)、google-vertex(+chat/messages/interactions/mistral/responses 全家)、amazon-bedrock(+mantle)、alibaba、deepseek、moonshot、minimax、mistral、groq、togetherai、openrouter、xai、zai(+zai-coding-plan)、cerebras、deepinfra、fireworks、cohere、cloudflare-ai-gateway、cloudflare-workers-ai、digitalocean、baseten、venice、vercel-ai-gateway、typesafe-ai、meta、opencode(自家网关)、assemblyai/cartesia/deepgram/elevenlabs/runway(语音/媒体)。

### 2.3 请求体与 tool calling 两格式差异（实读）

**Anthropic Messages**（protocols/anthropic-messages.ts）：
- 工具定义 `{name, description, input_schema}`：L271（schema）、L564（lowering）。
- `tool_choice`：L393、L574-588（auto/any/tool + disable_parallel_tool_use）、L1082-1107（无工具时省略）。
- 流式必开：`stream: Schema.Literal(true)` L394。
- 原生压缩：`context_management` L377/L1127（native compaction，见 §4.4）。

**OpenAI Chat Completions**（protocols/openai-chat.ts）：
- 工具定义 `function.parameters`：L412；`parallel_tool_calls` L228。
- assistant 消息携带 `tool_calls[]`：L186（完整）、L582（lowering）；增量 delta：L291/L305。
- tool 结果=独立 `role:"tool"` 消息：L589（lowerToolMessages）。

两协议在 ai 层都被 lower 成统一的内部 `Message`（含 `Message.tool(...)` 构造，llm.ts:110-118），工具入参增量用 partial-json 增量解析（protocols/utils/partial-json.ts、tool-stream.ts）。

### 2.4 SSE 流解析

- 统一 seam：`packages/ai/src/route/framing.ts`——`Framing` 是 transport(字节流) 与 protocol(事件 schema) 之间的一层（L8-21 注释）。
- `sseFraming` L38-83：UTF-8 decode → `effect/encoding/Sse` 的 makeParser → 逐 `data:` 事件输出；实测容错：丢 `[DONE]`（默认）、丢代理的 `data: null` 空刷、丢 Vertex `data: : keepalive`（L56-60 注释）；AWS event stream 为长度前缀+CRC 二进制帧（framing.ts:13-15）。
- 传输：`route/transport/http.ts`（145 行，sseJson=L142-144）+ `route/transport/websocket.ts`（435 行，会话级有状态 WS；core 侧 model-request.ts 的 `webSocket:"session"` 选项）。
- 客户端入口 `route/client.ts` LLMClient（stream/generate，711 行）。

### 2.5 本地 ollama 怎么接

`packages/core/src/plugin/provider/ollama.ts`（全文实读）：
- 本地发现插件：GET `http://127.0.0.1:11434/api/tags` 列模型 + POST `/api/show` 查能力（tools/vision/context），带 digest 缓存。
- `stripPathSuffix: /\/(?:v1|api)$/` + `createLocalProviderPlugin`（plugin/provider/local.ts）→ 实际推理走 **openai-compatible 端点**（`/v1`）。即：发现用 ollama 原生 API，调用用 OpenAI 协议。

### 2.6 auth / config

- 请求级 auth：`packages/ai/src/route/auth.ts`——Credential 链（`orElse` 组合、bearer()/header(name)）+ `Auth.config("ENV_VAR")`（Effect Config 读环境变量）。Anthropic 实例：providers/anthropic.ts:35-40 `Auth.optional(apiKey).orElse(Auth.config("ANTHROPIC_API_KEY")).pipe(Auth.header("x-api-key"))`；authToken 则 bearer。
- 凭据存储：**SQLite 表**（packages/core/src/credential.ts + credential/sql.ts，drizzle）；支持 OAuth（jose）、flock 并发锁、按 integration 分组。
- 遗留 `auth.json`：仅在 DB 迁移 `packages/core/src/database/migration/20260805200742_import_legacy_credentials.ts:39` 一次性导入 `global.data/auth.json`。**v2 的活动凭据存储是 DB，不是 auth.json 文件**。
- opencode.json：JSONC 文档（allowTrailingComma，config.ts:137-141），发现链 project/global/system 目录 + `~/.claude`、`~/.agents` 兼容读取（config.ts:57-66 Options；L413 项目目录 fallback `opencode.jsonc`）。子 schema 在 packages/schema/src/config/*（mcp.ts、lsp.ts、compaction.ts、model.ts…）。
- provider 动态加载：packages/core/src/provider.ts:49+ `@opencode/ai/providers/*` 动态 import 映射表 + npm 安装的自定义 provider（util/npm）+ models.dev 目录快照（core/src/models-dev/snapshot.txt + v1.ts）。

---

## 3. TUI 架构

### 3.1 框架与渲染

- **@opentui/core + @opentui/solid + @opentui/keymap + solid-js**（packages/tui/package.json:62-71 实测）——sst 家自研终端渲染器（OpenTUI），**不是 blessed/ink**；组件用 SolidJS 响应式写 TSX。
- 渲染配置（tui/src/app.tsx:255-262 附近，实读）：`targetFps: 60`、`useKittyKeyboard`、`useMouse`、`exitOnCtrlC: false`、`externalOutputMode: "passthrough"`、terminalHandoff（终端交接协议）。备用屏/增量重绘等由 OpenTUI CliRenderer 内部负责（tui 包内未见手写 alternate buffer 控制——**渲染核心在 @opentui 外部依赖里，未随本仓库源码分发**，此点标注：OpenTUI 仓库未读，本仓库内只见调用面）。
- 平台分叉用 package.json `imports` 条件导出（L21-45）：bun/node 各有 attention-sounds、string-width、zed-sqlite、runtime-plugin-support 实现。

### 3.2 与 core 的进程/通道边界

- **TUI 与 server 分离**：CLI 可把 server 托管为 service 守护（app.tsx:186-192 TuiInput.server.service {reconnect, restart}；L234-242 reconnect 重建客户端；根 package.json dev:live `--server $(opencode service status)` 佐证）。
- 通道=**HTTP RPC + SSE 事件流**：tui/src/app.tsx:219-226 `OpenCode.make({baseUrl: server.endpoint.url, headers, fetch})`（@opencode/client SDK，deps 仅 schema+protocol，L38-41）；事件经 server SSE（§1.4）。另有反向 MCP WebSocket（client/src/mcp.ts:60-72 `/api/experimental/client-mcp`，TUI 把自己工具暴露给 server）和模型会话级 WebSocket（§2.4）。
- 鉴权头：`Service.headers(endpoint)`（app.tsx:220）。

### 3.3 视图清单（ls 实测）

- 路由：`src/routes/home.tsx`、`src/routes/session/`（主战场）：composer/、dialog-execute、dialog-fork、dialog-message、dialog-timeline、form、group-view、sidebar、permission、message-parts、message-navigation、anchors、thinking-syntax、activity-summary、location-missing 等 22 项。
- 通用 UI：`src/ui/`：dialog-{alert,confirm,prompt,select,help,export-*}、pane-resize、toast、layout、link、animation、subcell（亚字符渲染）等 20 项。
- 迷你模式：`src/mini/`（独立入口 exports "./mini"，最小化 TUI）。
- 命令面：app.tsx:160-186 注册 25+ 全局命令（agent.cycle、provider.connect、theme.switch、diff.open、app.console、terminal.suspend…）。

---

## 4. 会话持久化与自带压缩

### 4.1 落盘格式与位置

- **SQLite（drizzle ORM）**，三平台实现分叉：`packages/core/src/database/sqlite.{bun,node,workerd}.ts`（bun:buildin/node:better-sqlite3 类 binding/workerd）。
- 文件位置：`database/database.ts:72-78`——相对路径数据库放在 `Global.data` 下（XDG：`~/.local/share/opencode`，util/src/global-roots.ts:4-20；Windows fallback home）；默认 `:memory:`（测试）。文件库按 path 加锁（L55-66）。
- 核心表（session/sql.ts 实读）：
  - `session_v2` L28-84：id/project/workspace/parent/fork、slug、directory、title、cost、tokens_{input,output,reasoning,cache_read,cache_write}、time_{busy,idle,viewed,compacting,archived}、执行 claim（time_suspended L61）、permission、agent、model。
  - `session_message` L86-105：(session_id,seq) 唯一，type + data JSON（user/assistant/compaction/inbox 等类型，history.ts:35-44）。
  - `session_part` L107-128：assistant 内容分片（message_id,ordinal），大消息拆片。
  - `session_inbox` L130+：待处理输入队列（steer/queue 两种投递）。
  - instruction_* / blob / blob_ref L154-197：指令状态与二进制大对象（图片等）。
- 迁移：database/migration/（drizzle 生成）+ migration.gen.ts。

### 4.2 有没有自带 context 压缩？——**有，且相当完善**（compaction.ts，1236 行）

- 触发：每步前 `compact({reason:"auto"})`（runner/llm.ts:246-248）；后台预计算在上下文达窗口 85%（PRECOMPUTE_RATIO=0.85，最小 64k tokens）时启动（compaction.ts:151-153, L331-374）；provider 拒绝 overflow 时强制 `reason:"overflow"`（step.ts:155-167 → llm.ts:325-332）。
- 阈值：RESERVE_SHARE=0.15（窗口留 15% 余量即触发，compaction.ts:130-137）；unknown 窗口按 200k 估。
- 摘要：结构化模板（L165-193）——Objective/Requirements/Decisions/Work State(Completed/Active/Blocked)/Next Move/Relevant Files(≤15)/Important Context；规则段 L198-206（保留精确路径/符号/命令/URL，勿复述 AGENTS.md）；更新型摘要（checkpoint 增量合并）L206-240。
- 保留策略：`keep` tokens 近期原文逐字保留 + 摘要替换更早历史（keepID 引用，L110-113）；transcript 裁剪 5 级（整体→剪工具输出→去工具输出剪输入→仅用户文本→省略，L142-147；每端保留 2000 字符）。
- native compaction（provider 原生）：Anthropic `context_management`（anthropic-messages.ts:377/L1127）与 OpenAI Responses `response.compaction`（protocols/utils/responses-compaction.ts:61）——回放 provider 侧窗口而非本地摘要；仅同模型可回放（history.ts:52-56）。
- 配置：`compaction {auto, keep{tokens}, buffer}`（packages/schema/src/config/compaction.ts 全文）；手动压缩走 inbox "compaction" 控制项（llm.ts:126-151）。
- 落库形态：`session_message` 里 type="compaction" 消息（status running/completed/failed，崩溃恢复 settleStaleCompactions llm.ts:363-387）。

### 4.3 与 autocondense 的关系（事实陈述，不定案）

- opencode 压缩 = **会话内、窗口水位触发**的摘要 checkpoint：摘要写回 session_message、只在会话历史里生效，跨会话不共享，无强化/遗忘模型。
- autocondense = **跨会话**快照 + SME 记忆库（Ebbinghaus reinforce）。两者摘要模板高度同构（目标/决策/状态/下一步/文件清单），触发器不同（水位 vs 任务边界/轮次）。
- 事实：opencode 的压缩入口全部收敛在 SessionCompaction.Service 一个服务里（compaction.ts:245-），插件 hook 有 compaction 干预点（history.ts:34 注释提及 compaction hook 改写 native 窗口）。替换或旁路该服务是结构上可行的单点。

---

## 5. 顺手证据（非本轮四问全量）

- 内置工具 18 个：`packages/core/src/tool/plugin/`（edit/patch/write/read/glob/grep/shell/subagent/webfetch/websearch/todo/question/skill/schedule/image-generate/file-diff/mcp-resource/opencode），注册于 plugin/internal.ts:72-92。edit=精确字符串替换（oldString/newString/replaceAll，CRLF 归一，tool/plugin/edit.ts:28-32/168-173）；shell=子进程（cross-spawn spawner，core/src/shell.ts:1-20），默认 2 分钟超时、支持后台+完成通知（tool/plugin/shell.ts:23-53）；交互 shell 走 PTY（pty/、persistent-pty/，node-pty/bun-pty 三个 binding 分叉）。
- MCP 客户端：core/src/mcp/ 共 2458 行（client 504、index 1010、oauth 543、stdio 196、socket 88、instructions 117）。
- LSP：配置 schema 存在（schema/src/config/lsp.ts），core 内 LSP 引擎深读未做（未确认项）。
- `packages/process-daemon`：Rust 包（Cargo.toml、ghostty-revision），用途未深读（未确认项；ghostty 引用提示与终端仿真/pty 相关）。
- License：根 LICENSE=MIT（主会话已核）。

## 6. 不确定项（诚实清单）

1. OpenTUI 渲染器内部实现（alternate buffer/增量重绘细节）——在 @opentui/* 外部依赖里，不在本仓库源码中，未读。
2. core 内 LSP 实现（v2 是否还有独立 LSP 引擎，还是只留配置兼容）——未深读。
3. process-daemon（Rust）具体职责——未深读。
4. server 的 handlers 全量路由清单——只确认 event-feed(SSE) 与 RPC 框架，未逐条列。
5. app/desktop/console/stats/gui-plugins 等大包内部——本轮任务范围外。

---

## 附：LOC 表

### 主会话实测口径（任务书给定，附后）

| 包 | 净 LOC |
|---|---|
| core | 193,553 |
| app | 155,776 |
| ai | 86,008 |
| tui | 40,872 |
| codemode | 32,946 |
| ui | 29,466 |
| cli | 24,943 |
| 其余 28 包 | ~200,000 |
| 全仓合计 | ~860,000 |

### T9 复测（find+wc，*.ts/*.tsx，排除 node_modules/dist/.next/*.d.ts）

两种子口径差异主要来自**测试文件**（core 的测试/夹具约占六成）：

| 包 | 含测试 | 去测试(strict) |
|---|---|---|
| core | 193,522 | 77,387 |
| app | 214,712 | 193,002 |
| tui | 113,561 | 66,032 |
| ai | 85,999 | 34,754 |
| ui | 47,790 | 46,149 |
| codemode | 32,937 | 11,740 |
| cli | 25,790 | 14,913 |

（app/tui 与主会话数字差异未逐包归因——可能含 .css/.js 或测试计入规则不同；两表并列供裁量，均为实测非估算。）

其余包（T9 复测，含测试口径）：gui-plugins 62,014 / session-ui 40,736 / stats 30,107 / console 24,264 / client 24,061 / merman 22,229 / desktop 16,372 / server 11,114 / plugin 10,834 / schema 8,177 / util 5,806 / protocol 5,096 / patchmark 4,861 / web 4,812 / httpapi-codegen 4,792 / simulation 4,227 / http-recorder 3,286 / sdk 2,847 / latex 2,654 / theme 2,051 / plugin-browser 1,948 / stories 1,395 / plugins 927 / function 300 / script 295 / posts 179 / process-daemon 31(TS) / identity 0 / effect-drizzle-sqlite 0。sdks 98 / services 2,357 / infra 286 / script 6,584（顶层目录）。


<!-- ======== SECTION 2/12 | T9-INTEGRATION-SURFACE.md | verbatim ======== -->

# T9 — opencode C 化 × AIKernel 出厂系统：结合面盘点（INTEGRATION SURFACE）

> 生成：2026-11-07 · T9-OCB 只读分析棒（不写代码、不定方案）
> 基线：宿主镜像 `AI_For_system` = GitHub main **`62ba75f`**（T8 后）；出厂 **ISO alpha.15.2**（`d20ad3bf`，内核 #64，实尺寸 330,866,688 B @ L1）
> 证据格式：`文件:行`（相对 `AI_For_system/`，个别标注 L1 实读）。
> 红线遵守：全文不复述任何 key/密码/token 值；只写键名与格式。未确认项单独标注。

---

## Q1 当前默认入口（登录链）与「默认进去就是 opencode」的替换面

### 1.1 现状登录链（证据链）

1. **getty autologin root**：tty1 + 串口 ttyS0 两个 drop-in `autologin.conf` 用 `agetty --autologin root`（源头 `agent/ai/build-rootfs.sh:86-98`，W4A 建立，rootfs 态延续至今）。root 密码锁定（`passwd -l root`，:62），SSH 仅密钥（:65-67）。
2. **root 登录 shell 仍是 bash**（不是 aikernel-shell）：登录后 bash 读 `/root/.profile`。`build-rootfs.sh:100-125`：`.profile` source `.bashrc` 后，若 `[ -t 0 ]` 且 `tty` 是 `/dev/ttyS0|/dev/tty1` 且 `/usr/local/bin/aikernel-shell` 可执行 → **`exec /usr/local/bin/aikernel-shell`**（exec 替换 bash）。**SSH 会话（/dev/pts/*）不命中，保持 bash 运维通道**。
   - 佐证（alpha.15.2 实况，L1 `~/aik-k2a/rel152/qsmoke-alpha15_2.py:144`）：contentcheck 会把出厂盘上 `/root/.profile` 的 `^[[:space:]]*exec /usr/local/bin/aikernel-shell` 行注释掉——证明**出厂 rootfs 至今带这行接管**。
3. **aikernel-shell = /usr/local/bin/ai 同一程序双入口**（`agent/ai/Makefile:117-119,292-307` install-ui-link；qsmoke EXPECT `md5_shell == md5_ai = 6da63e61…`）。入口注解见 `agent/ai/shell/aikernel_main.c:1-16`（「AIKernel OS 默认 Shell」）。
4. **motd**（`factory/etc/motd:1-2`）：指路 `cat /root/README.md` 或「直接问 AI: ask "这个系统怎么用"」。`ask` 是 **aikernel-shell REPL 命令**（`agent/ai/shell/commands/commands_registry.c:53`，实现 `cmd_ask.c` 3225 行，AI 工具调用闭环；完整路径见 `SYSTEM-ARCHITECTURE.md` §4：路由激活→clarify→lease 闸门→executor 26 通道→审计）。
5. **首启 onboarding**（出厂态必触发）：`shell/commands/cmd_onboarding.c:1-24`——`/etc/aikernel/.onboarded` 不存在 + 交互 TTY → AI 欢迎语 → **强制 root 密码**（setup-password 内置命令，chpasswd 只走 stdin）→ **云端配置必经**（预设只填 base_url 不带 key：deepseek/dashscope/火山 ark/智谱 glm/自定义，`cmd_onboarding.c:293-300`；1-token 补全连通测试过关才写 model.toml）→ 本地模型可选 → 落 `.onboarded`。出厂化时删标志（`w6i-tools/export-rootfs.sh:31`）。
6. **REPL 面**：17 命令（help/exit/status/config/chat/ask/model/network/netlink/session/compact/setup-password/shell/lang/plan/unplan/tools/sandbox/trace/lease，`commands_registry.c:13-176`）；linenoise 行编辑、历史 `~/.aikernel/history`、会话 `~/.aikernel/sessions/<name>.jsonl`（`cmd_session.c:5`）、单发 `ai -p "问题"`。
7. **退出后去哪**：`exit`/Ctrl+D → 进程退出（`aikernel_main.c:1218,1252` repl_exit）。因为 bash 已被 exec 替换，会话直接结束 → **getty 重拉 autologin → 又进 aikernel-shell**（循环）。逃生口：REPL `shell` 命令 fork/exec /bin/bash（`cmd_shell.c:1-13`），exit 返回 REPL。SSH 登录则始终是 bash。

### 1.2 qemu/qsmoke 对登录形态的断言（「默认进去就是 opencode」会被波及的硬门）

qsmoke-alpha15_2（L1 `~/aik-k2a/rel152/qsmoke-alpha15_2.py`）四阶段中**三阶段咬住登录形态**：

| 阶段 | 断言 | 行 |
|---|---|---|
| diskboot | 串口等 motd 版本串 `AIKernel 0.1.0-alpha.15.2`；等 onboarding 横幅 **'初始化引导'**；发 `^C` 中止 onboarding；发 **`shell`** 命令，4 次内必须出现 bash 提示符 `root@aikernel:~#`（checks `onboarding`/`lsm_shell`） | :374-393,445 |
| contentcheck | 把 `/root/.profile` 的 `exec /usr/local/bin/aikernel-shell` 行 sed 注释掉（供下一阶段落 bash）；ELF 白名单 8 件里含 `aikernel-shell`+`ai`；md5_shell/md5_ai 白名单 | :144,109,174,39-40 |
| deskcheck | 复用 contentcheck 改过的盘 → autologin 落 **bash** 后直接敲 curl/systemctl 探针 | :560+ |

**替换/包裹清单（「默认进去就是 opencode」）**：
- 最小面 = 换 `.profile` 的 exec 目标（或包一层 wrapper 再 exec opencode-C）；`/etc/passwd` root shell 无需动（现状就不是 aikernel-shell）。
- 必须提供等价物或改 qsmoke：① 首启 onboarding 横幅含「初始化引导」（diskboot 硬断言）；② 一个进 bash 的逃生命令（现 `shell`，diskboot 硬断言）；③ `.profile` 接管行的 sed 匹配模式（qsmoke:144，模式写死 `exec /usr/local/bin/aikernel-shell`）；④ md5_shell/md5_ai/ELF 名单 EXPECT 更新；⑤ SSH 通道保持 bash（现状语义，建议保留）。
- 进程形态选择：a) 前台 REPL 型（同 aikernel-shell：无 unit，.profile exec 拉起，TTY 归它）；b) 守护 + 前端（则 .profile exec 的是前端客户端）。exit 行为需定义（回 getty 循环 or 回 bash）。

---

## Q2 LLM 云端路径现状

### 2.1 model.toml / provider.toml（键名与格式；值不复述）

位置 `$HOME/.aikernel/model.toml`（root 即 `/root/.aikernel/model.toml`，权限 600——qsmoke EXPECT `model_mode:'600'`）。解析器 `agent/ai/config/config_manager.c`，节清单：

| 节 | 键 | 证据 |
|---|---|---|
| `[default]` | `model` | :387-389 |
| `[models.<id>]` | `provider_type`/`model_name`/`base_url`/`api_key`/`max_tokens` | :480-496 |
| `[route]` | `mode`(auto\|local\|cloud)/`privacy`/`prefer_local`/`failover`/`offline_intents`/`local_ctx`/`local_p95_ms`/`switch_budget_ms`/`probe_timeout_ms`/`cloud_down_ttl_ms` | :416-479 |
| `[local]` | `enabled`/`base_url`/`model`/`timeout_ms`/`api_key` | :566-598 |
| `[ui]` | `ctx_len`/`max_tokens`/`stream`/`local_api`/`color`/… | :497-516 |
| `[routing]` | SME 路由 `mode`(autonomous\|pre_retrieve\|auto)/`local_catalog` | :390-415 |
| `[clarify]` | clarify_auto_default 等 | :497-499 |
| `[api]` | `token`/`cert`/`key`（aikernel-api 的 Bearer 与可选 mTLS 客；**最小 TOML 解析在 `apic/aikapi.c:290-333`**，独立于 config_manager） | aikapi.c:290-333；apimain.c:139-158 |

- `provider.toml`：`[providers] available=[…]` + 各 provider `type/description/supports`（生成逻辑 `config_manager.c:247-261`）。
- 云 key 配置入口只有两个：onboarding 交互（关回显，`cmd_onboarding.c` read_secret_line）与 `model add` 命令。**出厂镜像不含任何 key**（factory/README.md:41「本目录不含 model.toml、API token…」；`[api] token` 装机时由安装器/aik-token 生成——deskcheck 断言 TOKEN_FOUND=1）。
- 历史出厂默认（W77d 起）：`[default] model="cloud"`、`[local] enabled=false`（`build-rootfs.sh:254-278` 旧稿；「出厂云端优先」从那时定型）。

### 2.2 谁在直连云 LLM（C 代码）

| 组件 | 路径 | 说明 |
|---|---|---|
| aikernel-shell（ai） | `cloud/provider_openai_compatible.c`（461 行） | OpenAI Chat Completions v1 兼容（DeepSeek/OpenAI/Qwen…），`https_post` 自研 mbedtls 客户端（:7-8,90-100）。路由层 `[route]` cloud/local/auto + failover（`runtime/ai_route.c`、config `[route]`） |
| desktopd（8091 聊天） | `desktop/dtchat.c:1495-1560` call_llm | 现读 model.toml → **无 key 直接不出网**；**forwarder→direct 双尝试**（先配的 base_url，后兜底 `https://api.deepseek.com/v1/chat/completions`）:1517-1531；底座 `cloud/http https_post_stream`；**全局互斥串行化**（mbedtls ctr_drbg 非线程安全，:1463 g_llm_http_lock——**并发约束，opencode C 多会话要注意**） |
| aikernel-api（8761） | `apic/apiask.c:8,219-280,1155-1164` | /ask **不自建 TLS**：fork+execve `/usr/local/bin/ai -p - -s <session>`，问题经 `AIKERNEL_PROMPT` 环境变量（绝不进 argv/stdin） |

**mock_w77：不存在该 C 组件**。`tools/mock_ollama.py` 是开发期 mock（W4A 曾装镜像；alpha.15 起 py_files=0 已不在镜像）。

### 2.3 tlsgw 是干嘛的 / 能否当云端 TLS 通道

- **入站 mTLS 网关**：`127.0.0.1:8443 → 127.0.0.1:8761`（aikernel-api），Bearer 透传，缺证书即退出，**出厂 disabled**（`factory/etc/systemd/system/aik-tls-gateway.service`；C 实现 `agent/ai/tlsgw/tlsgw.c`，差分 68/0，T7-REPORT §1）。旧 Python 版留档 `cloud/tls_gateway/README.md`（历史决策记录）。
- **不能直接当「出站云端 TLS 通道」用**（方向反了：它是 TLS 服务端 + 反向转发）。但它有两个可复用点：① mbedtls **服务端**链接先例（SSL_SRV_C 为它回开）；② 远程安全接入本机任意 loopback HTTP 服务的现成模板（opencode 若要远程访问，套同款改 BACKEND 即可）。
- **出站云端 TLS 正典底座 = `cloud/http/http_client.{h,c}`（1258 行）**：`https_post` / `https_get` / `https_post_stream`（真增量 SSE+chunked 解码回调）/ `https_set_timeout`，支持明文 http:// 与 TLS1.2/1.3。**opencode C 云端优先的直接复用件**。

### 2.4 mbedtls 集成方式（第三方目录 + 链接先例）

- Vendored 全树：`agent/ai/third_party/mbedtls/`（upstream 完整源 + library/ 静态库产物）。
- 裁剪配置：`agent/ai/config/mbedtls-trim.h`——`#include` 默认配置后逐批 `#undef`（B1 legacy 密码、B2 DTLS/ticket/ALPN/PSK、B3 X.509 写侧+PKCS5/12、B4 弃用曲线）；**W78 回开 `MBEDTLS_SSL_SRV_C`** 供 mTLS 入站。注入方式：`-DMBEDTLS_CONFIG_FILE="config/mbedtls-trim.h"` + `-I` 指向 agent/ai（所有编译单元同配置保 ABI）。
- 链接先例（三静态库 libmbedtls.a/libmbedx509.a/libmbedcrypto.a）：主 `Makefile:20,52,188,209-212`（ai/aikernel-shell/aistreamd）；`desktop/Makefile:8,24-33`；`tlsgw/Makefile:6-28`。主构建 `make mbedtls` 目标自举（:207-212）。
- sqlite3 同目录 vendoring（`third_party/sqlite3/`，T2 决案，供 SME 存储后端）。

### 2.5 ollama.service 的角色（本地兜底）

`factory/etc/systemd/system/ollama.service`：`127.0.0.1:11434`，专用用户 ollama，**出厂不预装模型**（qsmoke `ollama_blob_n:'0'`）；调优 env：`OLLAMA_NUM_PARALLEL=1 / KV_CACHE_TYPE=q8_0 / FLASH_ATTENTION=1 / CONTEXT_LENGTH=4096 / LOAD_TIMEOUT=10m / KEEP_ALIVE=10m`。按需 `aik model install`（目录源 `factory/usr/local/share/aikernel/model-catalog.json`，6 条，ram_min_gb 硬件门控）。
本地客户端：`local/local_http.c`（回环纯 HTTP 客户端，chunked 解码，无 TLS 依赖）+ `local/ollama_native.c`（**原生 /api/chat** 才能传 `options.num_ctx` 做上下文窗口治理；/api/show 查模型上限并钳制）+ `local/provider_local.c` + `local/offline_intent.c`（离线意图兜底）。

---

## Q3 SME 结合面

### 3.1 C 版 SME HTTP 面（36 路由全表）

- 服务 = `/usr/local/sbin/aikd`（smehttp 产物同名部署，`smehttp/main.c:4-9`「同一二进制以 aikd 名义部署」）；unit `aikernel-memory.service`：`ExecStart=/usr/local/sbin/aikd --config /opt/sme/data/sme.config.json --import-seed /usr/local/share/aikernel/sme-seed.jsonl --static-dir /usr/local/share/aikd/static`，**127.0.0.1:8000**，Restart=always（factory unit 实文）。数据 `--data-dir`/AIKD_DATA_DIR 覆写 storage.path（main.c:15-19）；`--import-seed` 启动期幂等差量导入（seed.c，/export 求差 + /memories/batch 语义）。
- **36 路由**（`smehttp/http.c:766-881` dispatch 全表）：

| # | 路由 | 方法 | # | 路由 | 方法 |
|---|---|---|---|---|---|
| 1 | /health | GET | 19 | /config | GET |
| 2 | /memories | POST | 20 | /config | PUT |
| 3 | /memories/batch | POST | 21 | /config/preset | POST |
| 4 | /memories/search | POST | 22 | /config/check | POST |
| 5 | /regions | GET | 23 | /config/reset | POST |
| 6 | /regions/search | POST | 24 | /consolidate | POST |
| 7 | /regions/evolve | POST | 25 | /compress | POST |
| 8 | /stats | GET | 26 | /import/file | POST |
| 9 | /export | GET | 27 | /visualize | GET |
| 10 | /import | POST | 28 | /（index/配置 UI） | GET |
| 11 | /graph | GET | 29 | /memories/{id} | GET |
| 12 | /graph/link | POST | 30 | /memories/{id} | PATCH |
| 13 | /facts | GET | 31 | /memories/{id} | DELETE |
| 14 | /facts/history | GET | 32 | /memories/{id}/hit | POST |
| 15 | /facts/multi_hop | POST | 33 | /memories/{id}/archive | POST |
| 16 | /profile | GET | 34 | /memories/{id}/restore | POST |
| 17 | /qapairs | GET | 35 | /static/<file> | GET |
| 18 | /metrics、/metrics/report | GET×2 | 36 | （合计 35 端点 + /static 挂载 = 36 面） | |

- **鉴权**（`http.c:707-740`）：可选 `api.auth_token`（来源 env `SME_API_AUTH_TOKEN` 或配置文件）；未配置=放行（出厂仅回环绑定）；配置后除 open path（/health /docs /redoc /openapi.json / /static*）外需 `Authorization: Bearer <token>`。
- 传输形态：64KiB 头/8MiB 体上限、拒绝 chunked 请求（411）、keep-alive 5s、FastAPI 形态错误体（`routes.c:1-48` 头注）。

### 3.2 现成客户端（opencode C 可复用）

| 客户端 | 文件 | 形态 | 用途先例 |
|---|---|---|---|
| 薄客户端 | `memory/sme_client.{c,h}` | 4 函数 health/add/search/stats + `SME_URL` env（默认 http://127.0.0.1:8000）；原始 JSON 直透 | shell 的记忆注入 + executor memory 通道（**13 端点**封装） |
| autocondense 桥 | `autocondense/acsme.c` | /memories/batch 批量、/{id}/hit 命中强化、dedupe 查询（160 码点截断+score 阈值）、health 60s 缓存、逐请求新建 TCP | 会话快照入库（T5 语义 8/8 对拍） |
| aistreamd 写手 | `aistreamd/as_sme.c:77-127` | 内核事件→POST /memories，**metadata `{"src":"kernel_evt","ts":…,category…}` + tags `["kernel_evt","stream:<名>","cat:<类>"]`**（字段序冻结，检索/审计依赖） | 系统事件成记忆（K3c） |

**回滚面**：按 src/tags 批量删除走既有 /memories/{id} DELETE + /export 差量（K3-DESIGN「写入的记忆可按 src 标记批量删除」）。

### 3.3 autocondense 的 MCP stdio + hook 集成（T5；ZCode 当年怎么接的）

三件套（`autocondense/Makefile` BINS）：`autocondensed`（REST 常驻）、`autocondense-mcp`（MCP stdio 薄代理）、`autocondense-hook`（宿主钩子适配器）。

- **MCP stdio**（`acmcp.c` + `acmcp_data.h` + `mcp_main.c`）：7 工具 `condense_check / condense_report / condense_judge / condense_begin / condense_commit / condense_restore / condense_status`；initialize/tools/list 走**静态 wire 数据**；工具调用转 REST（api_call→/report 等）；**服务不可达时懒拉起 `autocondensed --port`**（acmcp.c:509-515）；端口解析 `AUTOCONDENSE_PORT` env → argv0 同目录 → **默认 8761**（acmcp.c:37,189-191；autocondensed.c:12「缺省取配置，初始 8761」）。⚠️ **8761 与 aikernel-api 撞号**——同机部署时必须显式设端口（当前出厂两者都未同机跑，见 §3.4）。
- **hook**（`achook.c` + `hook_main.c`）：`argv[1]`=事件名，合法集 **PostToolUse / Stop / SessionStart / PreCompact / PostToolUseFailure**（achook.c:282-302）；stdin JSON 字段 `session_id/cwd/transcript_path/source/tool_name/tool_input/context_tokens`（:21-24）；转 `POST /events/hook`；Stop 有 15min 闩锁防重复 block（:271）；超时 3s。日志 `/tmp/autocondense_hook.log`。
- **ZCode 的接法（现状范本）**：宿主（ZCode）把 `autocondense-mcp` 注册为 MCP server（用户级 plugin），把 `autocondense-hook` 注册为 5 个事件的 hook；压缩判定提示词引导模型调 `condense_judge/begin/commit`（「无需询问用户」的 action hint 文案在 acserv.c:56-66）。**本质：MCP 层只是 REST 的薄代理**——host 侧唯一不可省的是「谁在正确时机发事件/调工具」。
- opencode C 的两条路：① **当 MCP host**：spawn `autocondense-mcp` 子进程说 stdio（协议面已备）；② **更短路径**：跳过 MCP，opencode C 直接调 12 个 REST 端点 + 自己在 PostToolUse/Stop/SessionStart 等价时机发 `POST /events/hook`（省一层进程与协议；hook 的判定提示词逻辑可内嵌）。这是设计决策，本报告只列事实。

### 3.4 部署现状（重要）

autocondense 三件套**已 C 化、有差分背书（TASK-BOOK §11 T5 行），但未进出厂镜像**：build/、factory/ 全树无引用；qsmoke ELF 白名单 8 件不含它。出厂部署位空缺——opencode 若消费它，需一并解决部署（unit/端口/data-dir）。

---

## Q4 autocondense 触发面

### 4.1 12 端点（`acserv.c:3574-3587` dispatch 全表）

| 端点 | 方法 | 语义 |
|---|---|---|
| /health | GET | 探活 |
| /session/start | POST | 会话登记（session_id/cwd/transcript_path/source；source∈{compact,clear,resume} 触发恢复，acserv.c:22-23） |
| /report | POST | 事件上报（turn/tokens/context_tokens 等，喂信号） |
| /events/hook | POST | 宿主 hook 事件入口（achook 的落点；判定流水线复用 :1478 注） |
| /check | GET | 该不该压缩（判定流水线） |
| /judge | POST | 提交判定决策 |
| /begin | POST | 开始压缩（返回 digest 模板：必需段 `## 目标、## 已完成、## 未完成、## 文件变更清单、## 恢复指针`，:61-62） |
| /commit | POST | 提交 digest_md 落快照（SME 桥入库） |
| /restore | GET | 恢复最近快照 |
| /status | GET | 状态 |
| /config | GET/PUT | 配置（52 项 acconfig；PUT 含 PSI 段透传） |

**会话上下文压缩的现成 API** = `/check → /judge → /begin →（模型写 digest_md）→ /commit`，压缩后原生 compact 由宿主执行（COMMIT_NEXT_INSTRUCTION 文案：`/compact 或 /clear` 后新会话自动恢复，:68-70）。注意 SME 侧另有 `/consolidate` `/compress`（记忆库整理，T4e），与会话上下文压缩是两回事。

### 4.2 信号源（`acsignals.c`）

- 轮次（turns）、空闲（FILE_EDIT_TOOLS=Edit/Write/MultiEdit/NotebookEdit 最近活动，acserv.c:45-47）、水位 water_level（`ac_urgency_of`：≥AC_URGENT_WATER 即 urgent，:164-170）。
- token 估算三级来源：新鲜上报 context_tokens > **transcript 文件估算**（`ac_estimate_transcript_tokens` 读 transcript_path，:77-92）> 过期上报（:235-256）。
- **PSI 触发源（K3d-1 / I-7，已落地）**：`acpsi.c`——/proc/pressure avg10 解析 + 高/低阈值滞回抑制状态机；配置 `[psi]` 段（enabled/period_s/high_threshold/low_threshold），**默认关**（配置无 psi 段则不输出，保证 T5 向量逐字节不变；`acconfig.c:678-709,818-830`）。busy 时抑制压缩、闲时放开。
- aistreamd 侧另有 AI_EV_PSI 遥测（内核 1s 采样，I-TRACK I-7 行），二选一消费（K3-DESIGN 倾向守护单订阅）。

### 4.3 opencode 会话怎么喂给它

- **状态键**：session_id + cwd + **transcript_path**（`include/autocondense/acstate.h:32,114-124` `ac_store_set_session`）；落盘 `sessions-state.json` + `snapshots/{hash}/{时间戳}-{trigger}.md` + delta-state.json（acstate.h:6-12）。
- 即 opencode C 需要：① 每会话 start 时报 cwd 与**会话转录文件路径**（token 估算与快照锚点都靠它）；② 在工具调用后/回合结束/上下文水位变化时上报（等价 hook 事件或 /report）；③ 执行压缩动作链（begin→写 digest→commit）；④ 原生 compact 后以 source=compact 触发恢复。opencode 自持会话 JSONL 可直接当 transcript_path 喂（格式宽松：按文件体积估 token）。

---

## Q5 工具执行基础设施

### 5.1 注册表（单源 tools.json，三方同步）

- **230 工具 / 26 通道**（本机实数；channel 分布 procfs-read 36、memory 30、netlink-act 27、sysfs-write 25、desktop 20、macro 13、workspace 8、netadmin 7、stream 6、netintent 6、device 6、model 5、sched 5、range 5、appctl 5、sandbox 4、bpf 4、compat 4、sysctl 3、appprofile 3、sysfs 2、netlink-sense/exec/shell/interaction 各 1）。顶层含 `tool_names_sha256`/`channel_counts`/`risk_counts`/`exec_command_tiers`/`blocked_sysctl`。
- **三方逐字节同步门**：`/usr/local/share/aikernel/tools.json` == `/etc/aikernel/tools.json` == `/opt/w7s/tools.json`（qsmoke `tools_3way`）。另有 `tools.openai.json`（LLM 面）与 `tools-sandbox.json`（沙盒子集：sandbox_create/destroy/spawn/status）。
- `tool_catalog.txt` 人读目录。gen_registry.py/audit_capabilities.py 是**工具型** Python（不进镜像）。

### 5.2 执行器（`tools/executor.c`）

- 通道路由头注（:1-60）：procfs-read（注册表固定路径直读）、sysfs-write（固定节点+value）、netlink-act（struct ai_nl_act 下发，param 定向 + 客户端 value_min/max 钳制）、netlink-sense、**exec（fork+execv 不经 shell；白名单单源=tools.json `exec.commands` 内嵌 bin/args_template/timeout/risk/path_check/args0；子进程 stdin→/dev/null；默认 30s 超时 SIGKILL）**、memory（sme_client 13 端点）、shell（降入 bash）、sandbox（包装 aik-sandbox）等。
- 风险分级：R 只读 / W1 低危写（目标限 /root /tmp /var/ai）/ W2 高危写；exec_command_tiers 实数 R:52/W1:13/W2:34；blocked_sysctl 12 条硬黑名单（kernel.sysrq/panic 族/core_pattern/modules_disabled…，bypass=false）。
- **租约闸门 D0-D4**（`policy/ai_lease.h:1-45`）：lease JSON（lease_id/principal/subject/scope/risk_ceiling D0-D4/mission/expires_at…）；存 `/var/lib/aikernel/leases`（0700）与 `/run/aikernel/confirm`；两目录在 executor 写目标黑名单内。用户分级 `factory/etc/aikernel/policy.conf`：root=privileged（W1 自动/W2 确认）、wheel=confirmed、default=restricted。沙箱 worker 仅 D0/D1。
- ask 闭环全路径见 SYSTEM-ARCHITECTURE §4：路由激活（常驻 R 级+SME 检索扩入上限 32；cloud=autonomous/local=pre_retrieve，即 `[routing]`）→ clarify 2.0 → lease 闸门 → executor → 内核承接（sysfs/NETLINK_AI ACT→策略引擎→可控参数表）→ 审计。

### 5.3 aik-sandbox（`sandbox/aik-sandbox.c`，W42/W64/W71）

- **怎么起**：独立工具二进制 `/usr/local/bin/aik-sandbox`，子命令 `create <name> [cpu.max/memory.max/pids.max/net]` / `run <name> [--keep] -- <cmd>` / `destroy` / `status` / `export`（spawn 子智能体=run 内跑 `ai`）。
- **什么隔离**：clone(CLONE_NEWNS|NEWPID|NEWUTS[|NEWNET])；tmpfs 空根 + /usr ro bind + **新挂 procfs/sysfs**（宿主 PID 与 /proc/1/root 逃逸面关闭；/proc/ai 照常可读）；/etc 白名单 ro（resolv/hosts/nsswitch/ca-certificates/aikernel 策略，shadow/passport 不进）；/dev 最小集；`$HOME/.aikernel` 的 model.toml/provider.toml **拷贝**（拿得到引擎配置但宿主 /root 不可见）；网络默认保留宿主（子智能体要访问 8000/8761），`--net none` 才隔离；PR_SET_NO_NEW_PRIVS + 能力裁到仅 CAP_NET_RAW；mount 传播 MS_REC|MS_PRIVATE；产物唯一 rw 通道 `/var/ai/sandbox-artifacts/<name>`（export 用 openat2 RESOLVE_BENEATH 拒 symlink 逃逸）；meta 原子落盘 + cgroup.kill 回收。
- 单实例锁/审计：executor 调用时 AIKERNEL_SANDBOX_DEBUG 留证；trace 记录。

### 5.4 审计链

- **trace JSONL**（`trace/ai_trace.c:1-30`）：单例单写、O_APPEND 原子行、统一脱敏 trace_redact、按大小轮转；头字段 ts/mono_ms/session_id/turn/event_seq/event；配置 `/etc/aikernel/trace.toml`、输出 `/var/log/aikernel/trace`（两字符串在 aikernel-shell 二进制里有 qsmoke 断言 trace_toml_string/trace_dir_string）。
- **决策审计**（内核）：每 ACT 有 decision_id + rollback（/sys/kernel/ai/policy/rollback），decisions/chains 只读日志（I-TRACK I-10 行）；写前读旧值→审计→写→回读（SYSTEM-ARCHITECTURE §4）。
- aikernel-api 另有自身审计（apic；非 root 不可观测——T7-REPORT §5.4）。

---

## Q6 出厂约束（体积/门禁/断言波及面）

### 6.1 体积现状

| 项 | 值 | 证据 |
|---|---|---|
| ISO alpha.15.2 | **330,866,688 B**（md5 d20ad3bf） | L1 `ls ~/AIKernel-0.1.0-alpha.15.2-x86_64.iso` 实读；TASK-BOOK §11 K3 行 |
| 出厂 rootfs tar | **285.1MB**（alpha.15.0 自 704.9MB −59.6%） | T7-REPORT §2 |
| 磁盘 | 8G raw ext4 整盘（build-rootfs.sh:25-27），swapfile 2G | build-rootfs.sh:5-8 |
| 内存建议 | qemu `-m 4096`（ollama 在机时；2G 会连环 OOM） | build-rootfs.sh:5-10 |

### 6.2 ELF/魔数/无解释器门（qsmoke-alpha15_2 实录）

- **ELF 魔数白名单 8 件**（`elf_magic8:'8'`，循环 dd+xxd 查 `7f454c46`）：`/usr/local/bin/aikernel-shell`、`/usr/local/bin/ai`、`/usr/local/bin/aik-sandbox`、`/usr/local/sbin/aikd`、`/usr/local/sbin/aikernel-api`、`/usr/local/sbin/aik-tls-gateway`、`/usr/local/sbin/aistreamd`、`/opt/aikdesktop/desktopd`（qsmoke:174-179）。
- **无 python 五连**：py_files=0 / py_pyc=0 / python3_absent=1 / py_dpkg=0 / **units_python=0**（/etc/systemd/system 下 ExecStart 含 python 的文件数）。
- **解释器白名单**：仅 7 个合法 sh（T7-REPORT §2「python-shebang=0 + 解释器白名单」）。
- **md5 白名单**（EXPECT 全表摘录）：shell/ai `6da63e61…`、sandbox `05e60998…`、aikd `0dfa53cd…`、api `8a373944…`、tlsgw `6aae460f…`、aistreamd `ac71d118…`、desktopd `5b8710f7…`、units（api `92041c9b…`/aikd `64877e50…`/desktop `2533f8e7…`）、tools.json `8e495e67…`、seed `1cf5979c…`、model-catalog `07fd7274…`、apps-catalog `ac773a53…`、vmlinuz `15a49029…`、upgrade `6d3392d2…`。
- **计数/形态键**：tools_len=230、seed_lines=247、channels=26、names_sha256=92431396…、desktop_files=69、memory_n=30、desktop_n=20、SANDBOX_NAMES=sandbox_create,destroy,spawn,status、state_mode=700/state_uid=998（aikdesk）、model_mode=600、root_authkeys=0/root_ssh_files=0（15.2 出厂不带 SSH key）、tls_gateway_enabled=0、softdog 331424/RuntimeWatchdogSec=15s、streams_unit/conf/enabled=1。

### 6.3 四阶段与波及清单

阶段与现值（alpha.15.2：**install 6/6 · diskboot 12/12 · contentcheck 75/75 · deskcheck 23/23**，TASK-BOOK K3 行）：

| 阶段 | 内容 | 「新默认入口+新二进制」波及 |
|---|---|---|
| install | 安装器横幅+中文确认 y×2 等 6 项 | 若 onboarding/横幅文案变化需复核 |
| diskboot | grub/k64/softdog/ai_lsm/watchdog/**motd100 版本串**/**onboarding '初始化引导'**/**lsm_shell（`shell` 命令→bash）**/lsm 顺序/命令行 12 项 | **直接命中**：motd 版本、onboarding 横幅、bash 逃生口三断言 |
| contentcheck | init=/bin/sh 挂 /mnt 全量 CHECK_SH（md5/ELF/py 反向/计数/三方同步/**.profile exec 行 sed 注释**:144）+ 断电后 L1 挂盘核 JSON | **直接命中**：md5_shell/md5_ai、ELF 名单 8→N、.profile 匹配模式、（若 opencode 带配置/数据文件）新增键 |
| deskcheck | 复用被 contentcheck 中和 .profile 的盘 → autologin 落 bash → curl 探针（desktop 8091、aikd 8000、api 8761 Bearer、/tools=230、ss rtt、streams active/NRestarts、sense 200） | 间接：落 bash 的前提=接管行被注释成功；若 opencode 改变 unit 面（新增服务）需加探针 |

**流程性约束**：出厂树改动走 refresh 脚本（`build/w78_factory_refresh.py` 先例：EXPECT md5 校验→backup→install→text_replace 版本串→tools 三方断言）+ qsmoke 重新生成（`work/refactor/t7_make_qsmoke_alpha15.py` 派生法，count-locked）。**二进制必须 strip 后进镜像**（未 strip 特定 ELF 布局在 AIKernel 内核上 SIGSEGV，build-rootfs.sh:129-131）。

### 6.4 其他硬约束

- **无 node/go/python 运行时**（镜像内），一切新组件必须 C（静态链接先例：ai/shell `-static`，Makefile:20）。
- loopback-only 服务面 + nftables（factory/etc/nftables.conf）。
- `aik-upgrade` A/B 槽机制（upgrade-commit.timer）——rootfs 变更要过健康门。

---

## Q7 进程编排现状（systemd 全家福 + opencode 插入位）

### 7.1 单元表（factory/etc/systemd/system/ 实文）

| unit | ExecStart | 端口 | 依赖/After | 出厂 | 备注 |
|---|---|---|---|---|---|
| aikernel-memory | /usr/local/sbin/aikd --config … --import-seed … --static-dir … | **8000** | After=network.target | enabled | Restart=always 5s；日志 append /tmp/sme.log；qsmoke 断言 active+/health 200+NRestarts=0 |
| aikernel-api | /usr/local/sbin/aikernel-api | **8761** | After+Wants=ollama,aikernel-memory | enabled | Restart=always；env AIKERNEL_TOOLS_JSON；Bearer [api] token |
| aikernel-streams | /usr/local/sbin/aistreamd --conf /etc/aikernel/aistreamd.conf | —（客户端） | After+Wants=aikernel-memory | enabled（15.2 起） | 单实例 flock /run/aistreamd.lock；Restart=on-failure；HOME=/root LC_ALL=C |
| ollama | /usr/local/bin/ollama serve | **11434** | After=network.target | enabled | User=ollama；调优 env（见 Q2.5）；无预装模型 |
| aik-desktop | /opt/aikdesktop/desktopd | **8091** | After=network.target + ConditionPathExists | enabled | User=aikdesk；**最强加固模板**（NoNewPrivileges/ProtectSystem=strict/IPAddressAllow loopback/StateDirectory 0700/RestrictAddressFamilies…） |
| aik-tls-gateway | /usr/local/sbin/aik-tls-gateway | 8443→8761 | After+Wants=aikernel-api | **disabled** | 缺证书即退；mTLS 入站 |
| ssh-keygen | ssh-keygen -A | — | Before=ssh | enabled oneshot | 首启补 host key |
| aikernel-health(.timer) | aikernel-health.sh | — | After=network-online,ollama,memory,ssh | timer 5min | 自愈：ollama/SME/ssh+根分区水位 |
| aikernel-backup(.timer) | aik-backup | — | After=local-fs | timer | ~/.aikernel+/etc/aikernel→/var/backups 留 7 |
| aikernel-upgrade-commit(.timer) | aik-upgrade auto-commit | — | After=multi-user,ollama,memory | OnBootSec=90 | A/B 试运行槽健康门 |
| aik-disk-check(.timer) | df -h→log | — | — | timer | 水位记录 |

（历史 sme-seed.service 已退役——seed 导入并入 aikd `--import-seed`；factory/README.md:17 的 14 件表是 alpha.12 口径，现行=11 service+4 timer。）

**multi-user.target.wants**（factory README:47 + 15.2 EXPECT 推断）：api、memory、ollama、streams（15.2 新增）、ssh-keygen、aik-desktop、nftables、networkd、resolved、timesyncd、ssh；timers.target.wants：health/backup/upgrade-commit/disk-check。⚠️ 实机 wants 列表未直读（未确认项）。

**依赖序要点**：memory(8000) 是 streams 的前置；api 在 ollama+memory 之后；desktop 独立；全部 loopback。

### 7.2 opencode C 版插入位（事实性选项，不替用户定）

1. **前台 REPL 型（同 aikernel-shell 先例）**：不需要 unit——由 `.profile` exec 在控制台 TTY 拉起，TTY 生命周期=进程生命周期；依赖服务（8000/8761）由 boot 顺序天然就绪（After=network.target 已在 multi-user）。
2. **守护型**：新 unit 模板二选一——对齐 `aikernel-streams`（轻量：After+Wants=aikernel-memory，Restart=on-failure，flock 单实例）或对齐 `aik-desktop`（重加固：专用 User+StateDirectory+IPAddressAllow loopback）。插入点 After=aikernel-memory（若消费 SME）/After=ollama（若本地推理）。
3. **端口景观**：已占用 8000(SME)/8091(desktop)/8761(api)/8443(tlsgw)/11434(ollama)；**8761 同时是 autocondense 的默认端口（撞号，部署必须改）**；qemu/user-net 下无其他约束。

---

## 结合机会清单（系统能力 → opencode 侧需求 → 复用/新建判断）

| # | 系统能力（证据） | opencode 侧对应需求 | 判断 |
|---|---|---|---|
| 1 | 登录接管机制：getty autologin + `/root/.profile` TTY 分流 exec（build-rootfs.sh:100-125；qsmoke:144 证实在厂） | 「默认进去就是 opencode」 | **复用机制**：改 exec 目标或加 wrapper。须同步：qsmoke diskboot 三断言（onboarding 横幅/bash 逃生口/.profile sed 模式）+ md5/ELF 门。SSH 通道建议保持 bash |
| 2 | onboarding 首启引导（cmd_onboarding.c：密码→云端必经→本地可选；.onboarded 标志） | opencode 首启配置（云端优先） | **复用语义**：opencode C 自带或调起等价引导；预设表（deepseek/qwen/doubao/glm/custom）与「不带 key」原则直接沿用 |
| 3 | `cloud/http/http_client.c`（mbedtls HTTPS：post/get/SSE 流式/超时） | 云端 LLM 传输底座（云端优先） | **直接复用**（链接先例三处）。注意 ctr_drbg 非线程安全——并发会话需串行化或每线程初始化（dtchat g_llm_http_lock 先例） |
| 4 | model.toml/provider.toml + config_manager.c + `[route]` cloud/local/auto+failover | provider/模型配置与路由 | **复用格式与管理器**（键名见 Q2.1）；`[api] token` 段已被 aikapi 独立解析，注意双解析器并存 |
| 5 | ollama.service + local/（local_http + ollama_native num_ctx 治理 + offline_intent）+ model-catalog.json | 本地兜底推理 | **直接复用**（本地其次的现成实现；不预装模型=零体积代价） |
| 6 | SME aikd 36 路由（8000）+ 三个客户端形态（sme_client/acsme/as_sme） | opencode 长期记忆 | **复用服务+客户端模式**；写记忆带 src 标签（as_sme 先例）保可回滚；检索命中扩入工具面（ask 闭环先例，`[routing]` mode） |
| 7 | aistreamd（内核六路事件→SME，kernel_evt 标签；PSI/热插拔建议流水线） | 系统感知上下文（记忆里已有内核事件） | **被动受益**（已 enabled）；若 opencode 要 PSI 联动压缩→接 acpsi（默认关，配置即开） |
| 8 | autocondense 12 端点 + MCP stdio 代理 + hook 协议（T5 全 C，差分背书） | 会话自动压缩 | **复用**：opencode C 当 MCP host（spawn autocondense-mcp）**或**跳 MCP 直调 REST+自发 /events/hook（更短路径，二选一属设计决策）。**须先解决部署**：三件套未在镜像、默认端口 8761 撞号、需定 data-dir |
| 9 | transcript_path 状态锚 + token 三级估算（acsignals.c:77-92,235-256） | opencode 会话喂给 autocondense | **复用协议**：opencode 会话 JSONL 直接当 transcript_path；每次 turn 上报 context_tokens |
| 10 | tools.json 230 工具注册表 + executor 26 通道路由 + exec 白名单（单源内嵌） | opencode 的工具执行面 | **整体复用**：opencode 的 LLM 工具调用直接驱动同一注册表（tools.openai.json 已是 LLM 面）；不新建执行器 |
| 11 | lease D0-D4 + policy.conf 用户分级 + blocked_sysctl 黑名单 | opencode 操作授权/风险闸门 | **复用**（ai_lease.c 判定与 IO 分离，可嵌任何 host） |
| 12 | aik-sandbox（namespace+cgroup+能力裁剪+产物通道） | opencode 子智能体隔离 | **复用**（sandbox_spawn 先例：子 agent 进沙盒干活回传尾部 4KB） |
| 13 | trace JSONL（脱敏+轮转）+ 内核 decision_id 审计链 | opencode 审计 | **复用 ai_trace.c**；netlink-act 类操作自动进内核决策审计 |
| 14 | aikernel-api 8761（/ask→fork `ai -p`；/tools /sense /act /clarify）+ tlsgw 8443 mTLS 入站 | 远程/程序化访问 opencode | **可选结合**：opencode 前端可换 /ask 背后实现，或自带面后用 tlsgw 同款做 mTLS 前置（改 BACKEND 即可的模板） |
| 15 | aik-desktop 8091（desktopd + dtchat LLM 聊天） | opencode 的图形面（可选） | **可选**：desktop 是 Web demo 非完整桌面；dtchat 的 LLM 调用模式（无 key 不出网）可参考 |
| 16 | systemd 槽位与加固模板（streams 轻量型/desktop 重加固型） | opencode 守护化（若需要） | **复用模板**（Q7.2） |
| 17 | 出厂流水线（refresh 脚本 EXPECT + qsmoke count-locked 再生成 + strip 纪律） | opencode 进 ISO | **必须走既有流程**：新二进制 md5+ELF 名单、无 python 三连、tools 三方同步、ISO 体积预算充裕（rootfs 285MB/盘 8G/ISO 330MB） |

### 事实性风险/坑（不定方案，只列）

- **8761 撞号**：autocondense 默认端口 = aikernel-api 端口。
- **mbedtls 单线程约束**：多会话并发出网需锁或隔离（dtchat 先例）。
- **qsmoke 是 count-locked 派生链**：任何登录面/文件面改动都要重新生成，漏一处即红灯。
- **strip 必做**：未 strip ELF 在 AIKernel 内核上 SIGSEGV（build-rootfs.sh:129-131）。
- **factory/README.md 与 factory 树有版本漂移**（sme-seed 退役、14→11+4 件），以树和 qsmoke 为准。
- **run_all 基线 59/59、audit_capabilities PASS** 是每棒门禁（TASK-BOOK §9），opencode 合入不得使 run_all 下降。

## 未确认项（诚实清单）

1. alpha.15.2 rootfs `/root/.profile`、`/etc/passwd` 的逐字内容（推断依据：qsmoke:144 sed 模式 + build-rootfs.sh:100-125 + diskboot 落 bash 行为；未启 live VM 直读——soak 在跑，避免打扰）。
2. `/root/README.md` 逐字内容（rootfs 态文件；motd 指路对象，refresh 脚本递增版本号）。
3. 出厂实机 multi-user.target.wants 列表与各服务 live 状态（未探活）。
4. autocondense 在出厂的**计划**部署位（无任何在册文件；TASK-BOOK §12 下一棒清单亦未含）。
5. `[api] token` 由安装器哪个环节写入（aik-token 存在、deskcheck 断言装机后 TOKEN_FOUND=1；写入点未逐一核对）。


<!-- ======== SECTION 3/12 | T9A1-REPORT.md | verbatim ======== -->

# T9A1 报告 — occ_llm 双协议层 + SSE + 差分台架

> 棒次：OPENCODE-PLAN §13 T9a1。产物在 L1（不 commit）：
> 代码 `~/aikernel-repo-alpha11/agent/ai/occ/`（新目录，未挂 agent/ai/Makefile
> all——留 T9e）；差分资产 `~/aikernel-longterm/parity/vectors/occ/`。
> 行号均为 L1 实文件 `grep -n` 实测。opencode 行号指
> `C:\Users\〈账号〉\Desktop\long-term_task\opencode`（v2.2.1，SURVEY 同源，
> 本棒逐段复读核实）。

## 0. 硬门达成（先给结论）

| 门（方案 §12 T9a，a1 范围） | 结果 |
|---|---|
| 请求体逐字节差分（冻结 20 组 ×2 协议 vs 真录制） | **40/40 PASS**（8 组 vs deepseek 真发送字节；12 组 openai + 20 组 anthropic vs Python 参考构造器——anthropic 无真源，构造基明标） |
| SSE fixture 回放（正常/[DONE]/keepalive/坏块截断/负向篡改检出）×2 协议 | 单测 **100 ok**（5 套件）；台架 **16/16 PASS**（8 条真 SSE + 8 条构造基） |
| 负向篡改必检出 | **6/6 PASS**（usage 翻位/文本注入/finish 换值/参数破坏/JSON 块损坏/中段截断，施于真录制流） |
| 构建 | `-Wall -Wextra -Werror -std=c11` **零诊断**（14 条编译/链接命令）；`-MMD -MP` 已开；`make clean && make all` RC=0 |
| 三厂商真对话 | **未达**：L1 仅 1 个云位（deepseek）——glm/ark 无 key（任务书「4 个 key/base_url 位」与 L1 实况不符，§6）；occ C 全链真调用已验（`occ_smoke` 200，含 usage/finish/[DONE]） |
| 真调用预算 | **11 次 > ≤10 上限 1 次**（如实记账 budget.json `_note`：第 2 次 smoke 为补丁脚本失败后误重跑；详见 §5） |

## 1. 交付物清单

```
~/aikernel-repo-alpha11/agent/ai/occ/
  Makefile                     独立构建（flock 兼容；all/test/clean；不挂 ai/Makefile all）
  occ_llm/occ_llm.h            公共 API：协议枚举/请求模型/事件模型/usage 口径
  occ_llm/occ_provider.h       provider 最小注册表 + occ_llm_call
  occ_llm/occ_proto.h          内部：协议解析器分派
  occ_llm/occ_sse.c            SSE framing 层（framing.ts 语义）
  occ_llm/openai.c             OpenAI 兼容：请求构造 + 流事件状态机
  occ_llm/anthropic.c          Anthropic：请求构造 + 流事件状态机
  occ_llm/provider.c           [models.cloud] 读取 + 协议映射 + URL 拼接 + 分派
  occ_llm/llm_call.c           传输层（cloud/http https_post_stream 只读复用）
  tests/test_provider.c        单测：toml 解析/协议映射/URL
  tests/test_openai_build.c    单测：golden 字节 + 逐字段（A-E + R requireReasoning）
  tests/test_anthropic_build.c 单测：golden 字节 + 逐字段（F-H）
  tests/test_sse_openai.c      单测：正常/容错/坏块/截断/[DONE]后/finish后/usage合并/切分等价
  tests/test_sse_anthropic.c   单测：全链/ping/[DONE]丢弃/EOF/missing type/截断/finish映射
  tests/occ_norm.[ch]          事件流→规范化 JSON（台架共用）
  tests/occ_reqbuild.c         驱动：组 JSON → occ 请求字节（台架用）
  tests/occ_ssereplay.c        驱动：SSE 文件 → 规范化 JSON（exit 3=检出错误）
  tests/occ_smoke.c            驱动：occ C 全链真调用（forwarder→direct 双尝试）
合计 ~4.0k 行 C（wc -l 4019）。

~/aikernel-longterm/parity/vectors/occ/
  inputs.json（冻结 20 组）/ cases/（8 真 ×{body,sse,meta} + 40 参考体）/
  fixtures/（8 构造 SSE）/ tampered/（6 负向物化）/ recorder.py / refnorm.py /
  diff_run.py / gen_inputs.py / diff-report.json / budget.json /
  README.md / SHA256SUMS（127 文件，`sha256sum -c` 全 OK）
```

## 2. 规格落实（任务书六项 → file:line）

### 2.1 provider.c（最小注册表，不越界 a2）
- 协议枚举 `OCC_PROTO_OPENAI_COMPAT/ANTHROPIC`：occ_llm.h:22-25。
- `[models.cloud]` 读取（provider_type/model_name/base_url/api_key；行扫描
  语义对齐 dtchat.c:1183-1233 先例）：provider.c:171（occ_provider_load_cloud）。
- provider_type 映射含 anthropic 兼容位：provider.c:26-37
  （occ_protocol_from_type；「完整目录/catalog 是 a2」——仅留枚举与映射，未建目录）。
- **key 红线**：api_key 只进 `occ_provider.api_key` 堆内存（occ_provider.h:19），
  全部代码零 printf/log；occ_provider_free 清零后释放（provider.c:217-224）。
  单测用临时 fixture toml（/tmp，mkstemp），不触真实 model.toml。

### 2.2 openai.c（chat completions + tools）
- 请求体序（openai-chat.ts:901-925 实读对齐）：
  `model, messages, tools, stream:true, stream_options{include_usage:true},
  max_tokens, temperature, parallel_tool_calls`——openai.c:188-312
  （occ_build_request_openai）；`stream_options` 常开（:910 streamUsage 默认
  true）；`max_tokens` 而非 max_completion_tokens（deepseek compatibility，
  providers/deepseek.ts:49-52 实读）。
- 工具定义 `function.parameters`：openai.c:153-186（build_tool_def；
  `{type:"function",function:{name,description?,parameters,strict:false}}`——
  strict 位置对齐 lowerTool :410-418 + deepseek 不在 strict 排除表 :824-831）。
- **无 tools 但有工具历史 → `tools:[]`**（openai-chat.ts:903-906 的隐蔽语义）：
  openai.c:253-262。
- assistant 空 content+tool_calls → `content:null`（:560-562）：openai.c:72-152
  （build_msg_assistant）。
- tool 结果独立 `role:"tool"` 消息（lowerToolMessages :620-625）：openai.c:130-151。
- **requireReasoning（真 400 实证后补）**：deepseek 系 assistant 回放后置
  `reasoning_content`（openai-chat.ts:529-570/:662-672）：openai.c:113-121；
  库层判定（base_url/model 含 deepseek）：llm_call.c:147-163。
- SSE 消费（step :1112-1260）：occ_openai_event @ openai.c:446——
  delta.content/refusal→文本；reasoning_content|reasoning|reasoning_text
  （序对齐 reasoningDelta :1016-1027）→思维链；tool_calls 按
  index→id 匹配→latest→position 归位累积（:1192-1240 的容错链）；
  finish 后工具增量→错误（:1138-1146）；finish_reason 映射（:949-972）。

### 2.3 anthropic.c（messages + {name,input_schema}）
- 体序（anthropic-messages.ts:1108-1129）：`model, system[], messages,
  tools, stream:true, max_tokens, temperature`——anthropic.c:171-366
  （occ_build_request_anthropic）。
- 工具 `{name, description?, input_schema}`（:271/:561-566）：anthropic.c:320-344。
- **tools 无则整体省略**（:1083）：同上（不产空数组）。
- `max_tokens` 必填、默认 32000（:40 DEFAULT_MAX_TOKENS）：anthropic.c:349-351。
- system 顶层 text 块数组（:1091-1097）：anthropic.c:183-201。
- tool_use id 清洗 `[^a-zA-Z0-9_-]→_`（scrubToolCallID :592-596）：anthropic.c:50-65。
- 连续 tool 消息并入同一 user 轮（:1017-1032）：anthropic.c:266-322。
- 空白文本 part 跳过（:930-932/:975-977）：anthropic.c:34-48（text_is_blank）。
- SSE（step :1560-1616）：occ_anthropic_event @ anthropic.c:451——
  message_start/content_block_start(tool_use)/content_block_delta
  （text_delta/thinking_delta/input_json_delta）/message_delta(stop_reason+usage)/
  message_stop/ping；usage 字段级右偏合并、inclusive input=非缓存+读+写缓存
  （mergeUsage :1189-1200/mapUsage :1150-1178）：anthropic.c:386-415。

### 2.4 传输（只读复用 cloud/http）
- 全部经 `https_post_stream`（真增量 SSE，chunked 解码）：llm_call.c:123-186
  （occ_llm_call）。
- http_client.c 编进 `occ/obj/reuse/http_client.o`（mbedtls-trim +
  CONFIG_AI_STREAM_MODE，参数照 desktop/Makefile:24-33 先例；不改 cloud/ 源）：
  Makefile:28-38, 87-89。
- 出网互斥照 dtchat.c:1466 先例（ctr_drbg 线程安全）：llm_call.c:36-37。
- 状态码语义（:1065-1083 头先于 body 回调）：>=400 的 body 不进 SSE、聚合为
  `{"error":{message}}` 人话错误：llm_call.c:68-77, 108-117。
- **限制（诚实）**：http_client 只发 `Authorization: Bearer`
  （build_http_request:199-210），Anthropic 原生 `x-api-key` 头 a1 拿不到
  → anthropic 真调用链路留 a2（§6 遗留 #1）。

### 2.5 usage 账本钩子（a3 挂点，不做账本本体）
- 事件模型 `OCC_EV_USAGE` 即钩子：occ_llm.h:101（含口径注释 :82-95——
  openai prompt_tokens inclusive + deepseek prompt_cache_hit_tokens 链
  :984-996 / anthropic inclusive 合成 :1165-1168）。
- 每次 usage 回传解析出 input/output(±cache_read/cache_write) 并回调：
  openai.c:366-385（字段级合并保留先前值，对齐 `?? state.usage` :1125-1127）；
  anthropic.c:386-415。真流实证：g04 复放 `input:305,output:65`；occ_smoke
  真调用 `input:38,output:15`。

### 2.6 单测（SSE fixture 回放 ×2 协议 + 逐字段断言）
- openai：test_sse_openai.c（正常 golden 规范化/逐字节与 7 字节切分喂入
  三态等价/keepalive+data:null+data:": keepalive" 容错/坏 JSON 中止（后续块
  不交付、无 DONE）/EOF 截断检出/[DONE] 后数据检出/finish 后工具增量检出/
  choice.usage（Moonshot 风格）/usage 字段级合并）。
- anthropic：test_sse_anthropic.c（全链 golden/切分等价/[DONE] 丢弃+
  message_stop 终结+终结后 null 丢弃/EOF done_src=eof/error 事件/
  missing type/截断/stop_reason 映射）。
- 请求构造：test_openai_build.c（A-E+R 六用例：golden 字节 strcmp +
  aik_json 逐字段走查）、test_anthropic_build.c（F-H 三用例）。
- 计 100 条 `ok:` 断言，`make test` RC=0。

## 3. 差分台架（本棒灵魂）

### 3.1 录制器（recorder.py）
- Python 参考构造器（build_openai/build_anthropic）按 opencode 行级语义
  独立实现——**与 C 侧双实现**，对拍才有意义；冻结正典含键序。
- 真录制：读 `~/.aikernel/model.toml`（key 仅进程内，Bearer 头，绝不落盘/
  argv/日志）；配置 base_url 为 loopback 9443（未监听）→ 按 dtchat
  forwarder→direct 先例直连 `https://api.deepseek.com/v1/chat/completions`；
  请求体原字节 + 响应 SSE 原字节（chunked 解码后）落 cases/<gid>/openai/。
- 预算台账 budget.json（≤10 硬闸）；冻结实录组 8：g01/g03/g04/g05/g06/
  g07/g08/g16（覆盖最小/中文/单工具/多工具/代码/回灌/长文/maxtok）。

### 3.2 对拍器（diff_run.py）三段
1. **请求逐字节**：`occ_reqbuild`（从 occ_llm 真实现编译）vs 基线字节
   （实录组=真 request.body；其余=参考构造器 request.ref.body）。
   **易变字段豁免表：无**（体不含 timestamp/request_id；model 冻结随向量库）。
   首差偏移逐案落 diff-report.json。40/40。
2. **SSE 规范化逐值**：`occ_ssereplay` vs `refnorm.py`（occ_sse 语义的
   Python 镜像）吃同一份原字节：text/reasoning/tool_calls/usage/finish/
   done/done_src 全等 + errors 按类别多重集（bad-json/truncated/after-end/
   after-fatal/after-finish/missing-type——occ 与 Python 错误明细文本不同
   属预期，类别一致）。8 真 + 8 构造 = 16/16。
3. **负向篡改必检出**：对真录流（g04）施加 6 种确定性篡改并物化 tampered/：
   断言 (a) occ 输出可观测变化或检出错误（rc=3）；(b) 篡改流上 occ 与参考
   仍逐字段一致（两实现不串供）。6/6。

### 3.3 Anthropic 无真源（如实标注）
- L1 model.toml 仅 1 云位（openai_compatible/deepseek），无 Anthropic 兼容
  端点 → fixtures/anthropic/*.sse 按 anthropic-messages.ts 行级语义**手工构造**，
  每文件首行 `:` 注释明标「构造基/无真源录制」；README 同标。
- 请求体侧：anthropic 20 组全部 vs 参考构造器（refbody.meta.json 标 real:false）。

### 3.4 证据
`README.md`（环境/预算/判定/复跑/发现）+ `SHA256SUMS`（127 文件，
`sha256sum -c` 全 OK）+ `diff-report.json`（逐案结果）。

## 4. 真实发现（录制/实现过程实证）

1. **deepseek-flash 为 thinking 模型**（任务书未言明）：真 SSE 含
   `reasoning_content` 增量（g04 真录：reasoning 先行 → tool_calls 增量 →
   finish=tool_calls → usage 末块 → [DONE]）；occ 的 reasoning 通道与
   usage 口径在真数据上验证通过。
2. **assistant(tool_call) 回放必须带 reasoning_content**：g07 首录 HTTP 400
   `"The reasoning_content in the thinking mode must be passed back to the
   API."`（响应体原样存档于重录前 meta 之外，错误文本在此引述；重录覆盖了
   response.sse）。依 opencode requireReasoning 语义（openai-chat.ts:662-672，
   assistant 回放后置空串）修复后重录 200。**occ 与参考构造器双双侧实现**，
   单测 R 用例 + 差分 40/40 覆盖。这正是差分台架的价值实证：没有真录制，
   C 实现会带着这个 bug 直到 a3 联调才炸。
3. deepseek SSE 方言实测：`role` 仅首 delta；usage 在 choices:[] 末块
   （include_usage 生效）；[DONE] 后可跟 `data: null` 空刷——occ_sse 按
   framing.ts:56-60 全容错（真流 16/16 复放零错误）。
4. model.toml 实况与任务书描述不符：仅 1 个 key/base_url 位
   （`[models.cloud]`），非 4；glm/ark 无配置 → 三厂商真对话未达（§0）。
5. 任务书说的「智谱 anthropic 兼容端点若在配置中则真录」——配置中不存在，
   故 anthropic 全构造基（已明标）。

## 5. 诚实清单（失败/越限/偏差，全量）

1. **真调用 11 次 > ≤10 上限 1 次**：recorder 9（含 g07 首录 400 与重录）
   + occ_smoke 2。第 2 次 smoke 是驱动补丁（norm 复用清洗）本地脚本断言
   失败后、命令链仍继续执行了重跑所致——我的命令编排失误，非有意。
   已停一切真调用；budget.json `_note` 逐笔记录。
2. **g07 首录 400 的响应字节已被重录覆盖**（recorder 覆盖写 cases/）：
   错误文本已在 §4.2 与 README 引述，但原字节未存档。属流程瑕疵，如实交代。
3. **三厂商真对话未达**（环境无 glm/ark key）——T9a 整期硬门由 a2/a3 或
   环境补 key 后补做；a1 范围内 deepseek 真对话全链（python 录制 + C occ_smoke）已绿。
4. **occ_smoke 对 anthropic 协议不可真调**（x-api-key 头限制 + 无端点）；
   occ_llm_call 的 anthropic 分支只在单测/fixture 层验证。
5. **aik_json_dump 不接受 NULL outlen**（store API 契约）：本棒两处初版
   踩坑（builders/occ_norm），已全部改为本地 dummy——教训移交 a2。
6. git status 显示仓库另有 2 个既有文件带修改（audit_capabilities.py、
   aistreamd.conf，mtime 02:48/02:49 早于本棒首次写仓 03:27）——**非本棒
   所为**（本棒写路径仅 occ/ 新目录与 vectors/occ/ + /tmp），疑为主会话或
   并行腿所为，如实报告不擅动。

## 6. 有意差异清单（对齐 opencode 的例外，记录在案）

1. **EOF 未终结 data 块**：opencode（effect SSE parser）静默丢弃；occ_sse
   报 `truncated final SSE block`（occ_sse.c:262-268）——durable agent 的
   账本/工具参数不能被静默截断污染（负向 truncate_mid 6/6 实证检出）。
2. **occ_llm_call 无 dtchat 式自动 direct 兜底**：dtchat 的 forwarder→direct
   是 aikernel 产品策略（硬编码 deepseek）；occ 是多 provider 正典，兜底
   策略放驱动层（occ_smoke 演示），库层只走配置端点。
3. **出网全局互斥**（llm_call.c g_occ_http_lock）沿 dtchat 先例（mbedtls
   ctr_drbg 限制）——并发多会话出网是 a3 议题。
4. **strict:false 对所有 openai_compatible 一视同仁**（含 deepseek 实证）；
   opencode 按厂商探测（moonshot/together 等排除）——厂商探测表留 a2
   目录棒（届时按 models.dev 兼容位细化）。
5. reasoning 回放只支持 `reasoning_content` 键（deepseek 系实证需求）；
   opencode 另有 reasoning_details/Kimi 变体（:529-570 全逻辑）——a1 冻结
   语料未覆盖，留 a2。

## 7. 遗留移交

1. **a2**：Anthropic 真调用传输（x-api-key 头——需 occ 自有传输薄层或网关
   Bearer 透传方案）；model.toml 多 provider 正典/目录/catalog；strict/
   reasoning 变体的厂商兼容位表；智谱 anthropic 兼容端点真录（若届时配 key）。
2. **a3**：usage 账本本体挂 `OCC_EV_USAGE`（occ_llm.h:101 已留钩子与口径）；
   多会话出网并发策略（现全局互斥）。
3. **T9e**：occ/ 挂 agent/ai/Makefile all（现独立目标，flock 构建可复现：
   `flock /tmp/aik-build.lock make -C agent/ai/occ -j1 all`）。
4. 环境侧：若补 glm/ark key，直接 `python3 recorder.py record .`（预算闸
   按 provider 计）即可扩三厂商真源。

## 8. 复核指引（主会话亲验用）

```
# L1：
flock /tmp/aik-build.lock make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 clean all   # 0 诊断
make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 test                                  # 100 ok
cd ~/aikernel-longterm/parity/vectors/occ && python3 diff_run.py . \
    ~/aikernel-repo-alpha11/agent/ai/occ                                               # 62/62, RC=0
LC_ALL=C sha256sum -c SHA256SUMS                                                       # 全 OK
cat budget.json                                                                        # 11 次逐笔账
# 真字节抽验（任意组）：
cmp <(tests/occ_reqbuild openai deepseek-flash < <(python3 -c "import json;print(json.dumps([g for g in json.load(open('inputs.json'))['groups'] if g['id']=='g04_one_tool'][0]))")) cases/g04_one_tool/openai/request.body && echo BYTE-EQUAL
```


<!-- ======== SECTION 4/12 | T9A2-REPORT.md | verbatim ======== -->

# T9A2 报告 — occ 多模型数据层 + anthropic 传输补全

> 棒次：OPENCODE-PLAN §13 T9a2。产物在 L1（不 commit）：
> 代码 `~/aikernel-repo-alpha11/agent/ai/occ/`（在 a1 目录上扩展）+
> **唯一共享文件例外** `agent/ai/cloud/http/http_client.{c,h}` 纯增量。
> 宿主 stage（含 .orig 基线 + 完整 263 行 diff）：
> `work/refactor/_t9a2_stage/`。行号均为 L1 实文件 `grep -n` 实测；
> opencode 行号指 `C:\Users\〈账号〉\Desktop\long-term_task\opencode`（v2.2.1）。

## 0. 硬门达成（先给结论）

| 门 | 结果 |
|---|---|
| http_client 共享文件纯增量，默认 NULL 行为逐字节不变 | **达成**：mock 对拍 `https_post_stream_ex(key,NULL头)` 与旧 `https_post_stream` 输出 `strcmp` **逐字节相同**（test_http_headers `ex-null-byte-identical`）；旧公共符号签名不变（薄包装转 impl） |
| 三回归（改后） | **2 绿 + 1 环境性不可用**：`replay_aikapi_http.py` **ALL GREEN**（29 场景，stats http=273 file=16 fn_probe=40 probe=2）；desktop `make test` **3/3 PASS**（http_client.o 强制重编）；`check_tlsgw.py` py 参考腿**环境性不可用**（W8x 棒已把工厂原件 `~/w7i-rootfs/.../aik-tls-gateway` C 化为 ELF，脚本拷出后以 python 启动即 SyntaxError——非本棒所为；tlsgw Makefile 零 http_client 引用，不在受影响面；补强证据 tlsgw `make test` **148 PASS / fail=0**） |
| models.dev 快照真来源 | **达成**：`curl -m 20` HTTP 200 实拉 10,411,551 字节（13.86s），原始 sha256 `5919dab6...dac59` 入 `_meta`；裁剪 233 厂商/8486 模型（chat+decision）→ 2.8MB 数据文件 |
| 构建与单测 | `make clean all` **-Wall -Wextra -Werror -std=c11 真诊断 0**；单测 a1 五套（100 断言）+ 新三套（**38+80+25=143 ok**，真快照模式 41）全绿；真快照冒烟 **8486 模型 0 跳过** |
| a1 资产不回退 | 差分台架 `diff_run.py` **62/62 PASS**（40 请求体 + 16 SSE + 6 负向篡改检出） |
| 真调用预算 | **0 次**（L1 无 anthropic 端点/key，真验不可行——mock 断言到字节 + a1 构造基差分覆盖，如实记录） |

## 1. 交付物清单

```
~/aikernel-repo-alpha11/agent/ai/occ/
  models.dev.snapshot.json      快照数据文件（2.8MB 单行 JSON；_meta 注明
                                来源/拉取时间 UTC/原始 sha256/裁剪口径）
  occ_llm/occ_catalog.h         目录数据结构 + 查询 API（78 行）
  occ_llm/catalog.c             解析器+查询（324 行）
  occ_llm/occ_provider.h        扩展：多 provider 正典结构+写辅助 API（125 行）
  occ_llm/provider.c            扩展：段扫描/引用链/原子写（857 行，a1 222 行保留在前）
  occ_llm/occ_registry.h        注册表+分组视图+state API（121 行）
  occ_llm/registry.c            三方并集/分组/fuzzy/持久化（612 行）
  occ_llm/llm_call.c            anthropic x-api-key 头通道（235 行）
  tests/test_catalog.c          247 行（正常/坏 JSON/空/缺字段/查询/真快照冒烟）
  tests/test_registry.c         470 行（读层/resolve/写往返/分组/fuzzy/ollama/state）
  tests/test_http_headers.c     389 行（fork mock 断言请求字节；ex≡旧门）
  Makefile                      新对象/目标接入（a1 目标不动）
agent/ai/cloud/http/http_client.{c,h}   共享文件纯增量（diff 摘要 §3）
合计新增 ~2.3k 行 C（不含数据文件与 a1 既有）。
```

## 2. 规格落实（任务书五项 → file:line）

### 2.1 http_client 增量头支持（最小侵入）
- **设计**：新增 `https_post_ex` / `https_post_stream_ex`（http_client.h 追加
  40 行声明 + 规则注释）；旧符号 https_post/https_post_stream **签名与行为
  完全不变**——原函数体提取为 static `_impl`（签名加 `extra_headers`），旧
  公共函数变 3 行薄包装传 NULL（http_client.c:518/663/670/1013/1332）。
- `build_http_request` → `build_http_request_ex`（:192，加参数）：
  extra_headers==NULL 走**原 snprintf 模板与 cap 公式**（逐字节等价，
  :201-216）；非 NULL 走动态拼接（:218-263，单头 4KB 上限、截断/越界
  全检）。
- **Bearer 让位规则**：extra 数组含 `Authorization:`（大小写不敏感）项 →
  不自动加默认 Bearer（调用方自备认证，如 anthropic x-api-key）；否则
  api_key 非空加 / NULL·空不加（ex 容忍 NULL key）——规则写死于头注释。
- anthropic 消费端：occ_llm/llm_call.c:189-208——anthropic 分支组
  `{"x-api-key: <key>", "anthropic-version: 2023-06-01"}` 经 ex 通道发送
  （头名/版本对齐 opencode anthropic.ts:36 `Auth.header("x-api-key")` +
  anthropic-messages.ts:1710 `headers`）；openai 分支保持旧通道零改动。
  key 只进栈缓冲，全链零打印。
- **回归门**（见 §0）：mock server 落盘请求字节，六组用例断言到行级
  （Bearer 在/让位/共存/anthropic 双头/无 Authorization/`ex+NULL≡旧`
  strcmp 全等）。

### 2.2 models.dev 快照
- **真拉取**：L1 `curl -sS -m 20` 一次成功（HTTP 200 / 10.4MB / 13.86s）；
  原始文件 sha256 `5919dab6a18334592a2021a5ffb3be30cbe173f1de732bf6991d33264fedac59`
  记入快照 `_meta.original_sha256`（**未动用兜底路径**；OCD-SPEC 记录的
  兜底=opencode 仓 `packages/core/src/models-dev/snapshot.txt`，宿主本地仓
  存在该机制，本棒未动用——网络可用）。
- **裁剪**（L1 /tmp/t9a2_trim_snapshot.py）：保留 chat+decision（OCD-SPEC
  §4.3 目录请求 `?type=chat,decision,image` 的会话相关子集；image 对 occ
  会话模型列表无意义未留，如实声明）；字段=id/canonical_id(别名一)/name
  (别名二)/type/context_limit/max_output/cost 四路（cache_write 分档取 5m）
  /tools/reasoning/status/release_date。233 厂商 8486 模型，10.4MB→2.8MB。
- **catalog.c**：`occ_catalog_load`（catalog.c:148，aik_json DOM 一次构建
  后释放；坏 JSON/非 obj → -1；条目缺 id 跳过计 nskipped，其余字段缺省
  容错）；查询：`occ_catalog_find`（:239，id/canonical_id+厂商）、
  `occ_catalog_by_provider`（:261）、`occ_catalog_search`（:302，大小写
  不敏感子串 + deprecated 过滤位）。
- 真数据证据：冒烟 `OCC_SNAPSHOT=` 真文件 → 8486 模型 **0 跳过**，
  anthropic/claude-sonnet-4-5、deepseek/deepseek-flash 均命中。

### 2.3 model.toml 多厂商完整化
- 读层 `occ_provider_load_all`（provider.c:529）：通用段扫描器
  `toml_split_sections`（:272，head_off/seg_end 记段范围）解析全部
  `[models.<id>]`（直填式 provider_type/model_name/base_url/api_key +
  引用式 provider="<name>"）与 `[provider.<name>]`（type/key/base_url，
  type 缺省 openai_compatible，未知类型容错降级）；坏段（无类型无引用）
  跳过计 malformed 不炸。a1 的 `occ_provider_load_cloud` 保留零改动。
- provider.toml 对齐：`[providers] available=["openai_compatible","local"]`
  数组 → 类型表（L1 真实文件实测解析 navailable=2）；缺/坏文件不影响
  槽位。
- `occ_provider_resolve`（provider.c:578）：槽位 → occ_provider 引用链
  解析（base_url/key 槽位优先、provider 段补缺；槽位协议优先、def 兜底；
  引用不存在 → -1）。
- 写辅助（向导用）：`occ_provider_toml_add_slot`（:817）/
  `occ_provider_toml_add_provider`——段整段替换或尾追加、同名段不重复、
  值含引号/反斜杠拒收、`<path>.tmp` → chmod 0600 → rename 原子写
  （`toml_replace_section` :715）。**toml 读写往返**单测覆盖（写→读回
  字段一致/替换不重复/权限 600 断言）。
- **兼容验证**：L1 真实 `~/.aikernel/model.toml`（单 deepseek 旧式）+
  provider.toml 只读解析 → nslots=1（cloud 直填式）、resolve rc=0、
  proto=openai_compat、key 存在（只验长度 35 不落值）；a1 occ_llm 调用链
  （test_provider 20 ok + 差分台架 62/62）不回退。

### 2.4 运行时注册表
- 三方并集 `occ_registry_build`（registry.c:90）：model.toml 槽位（分组键
  =provider 引用名优先，直填式退槽位名）∪ 目录快照 ∪ ollama 发现占位
  `occ_registry_add_ollama`（:137，吃 /api/tags 响应 JSON，去重，
  base_url=http://127.0.0.1:11434/v1 对齐 model.toml [local] 先例，
  坏 JSON 零新增）。同 provider+id 去重（配置即真相）。
- 分组视图（OCD-SPEC §4.1 dialog-model.tsx:102-201）：Favorites
  （收藏快照序，:223）/ Recent（LRU 且排除收藏，:243）/ ByProvider
  （(provider_name,provider,id) 字典序稳定排，:284——TUI 按 provider 边界
  切段即得分组；deprecated 过滤位）。`occ_registry_touch`（:578，
  model.set {recent:true} 语义）与 `occ_registry_toggle_favorite`（:588）。
- 过滤 `occ_registry_fuzzy`（:363）：子串+子序列合一打分（连续命中 run²
  奖励、首字母命中 +8、短目标优先）——对齐 fuzzysort「连续命中优先」
  观感，不逐位复刻（任务书明示允许）。target="provider/id display"。
- Recent/Favorites 持久化：`~/.occ/state.json`（occ-state/1 格式；
  `occ_state_save` :428 原子写 600 / `occ_state_load` :534，坏文件拒收
  由调用方重建）。读写往返+权限+坏文件单测覆盖。

### 2.5 单测
- test_catalog：正常解析（字段逐断言）/ 坏 JSON / 空对象 / 空 providers /
  缺字段默认值 / 无 id 跳过计数 / find（精确+别名+厂商失配）/ by_provider
  / search（大小写/deprecated/空串/未命中）/ 真快照冒烟（可选
  OCC_SNAPSHOT）→ 38 ok（真快照 41）。
- test_registry：多段读层（直填/引用/坏段/available）/ resolve 三形态+两
  负例 / 写往返（新建/追加/替换/600/值安全）/ 并集分组序 / Favorites
  排除语义 / Recent LRU / fuzzy（子串/子序列/大小写/未命中）/ ollama
  并入+去重+坏 JSON / state 往返+坏文件 → 80 ok。
- test_http_headers：fork mock（明文 http://127.0.0.1:0 内核分配端口）
  落盘请求原始字节：旧通道基线六断言 + **ex+NULL≡旧 strcmp 全等** +
  anthropic 双头且无 Authorization 且各只一次 + Authorization 自备让位 +
  Bearer/extra 共存 + 空 key 无认证 → 25 ok。

## 3. 共享文件 diff 摘要（http_client.{c,h}）

git diff：**+159 / -26**（.h +40 纯追加；.c +119/-26）。完整 263 行 diff
存宿主 `_t9a2_stage/t9a2-http-client.diff`。要点：

| 位置 | 改动 | 性质 |
|---|---|---|
| http_client.h:80-119（新增块） | ex 双函数声明 + extra_headers 规则注释 | 纯追加 |
| http_client.c:192-263 | build_http_request → build_http_request_ex（原函数体保留为 NULL 快路径 :201-216；新增 extra 拼接路径） | 签名行改+追加 |
| http_client.c:265-270（原 build_http_request 薄包装） | 删除 | 唯一"删函数"：static 死代码（4 调用点全改 _ex 后无人调用，-Werror 下必须处理） |
| http_client.c:518/663/670 | https_post 体提取为 _impl + 旧名薄包装 + https_post_ex | 签名行改+追加 |
| http_client.c:1013/1332/1345 | https_post_stream 同上 + https_post_stream_ex | 同上 |
| http_client.c:563/614/1082/1200 | 4 处 build_http_request 调用点改 _ex（+extra_headers 实参） | 调用行改 |

**行为不变论证**：旧公共函数 = 同一 _impl 传 extra_headers=NULL；NULL 路径
与原 build_http_request 共用同一 snprintf 模板与 cap 公式（api_key 恒非
NULL 的旧语义保持，含空串仍发 `Authorization: Bearer ` 的既有行为）；mock
对拍 `ex-null-byte-identical` strcmp 全等为实证。**三回归全绿为门**（§0）。

## 4. 三回归证据（改前基线 + 改后复跑）

| 回归 | 改前基线 | 改后 |
|---|---|---|
| replay_aikapi_http.py（29 场景对拍 aikerneld-api） | ALL GREEN（http=273 file=16 fn_probe=40 probe=2，race_accepted=2） | **ALL GREEN**（stats 同） |
| desktop `make test`（test_dtchat 唯一 http_client 消费者 + dtjson/dtstate） | 3/3 PASS | **3/3 PASS**（http_client.o 删除强制重编，-Werror 零诊断） |
| check_tlsgw.py | FAIL（py 工厂原件 ELF 化：`~/w7i-rootfs/usr/local/sbin/aik-tls-gateway` 为 ELF 64-bit，脚本 copyfile 后以 python 启动 SyntaxError）——**改前即坏，环境性** | 同状（补强：tlsgw `make test` 148 PASS/fail=0；`grep -c http_client tlsgw/Makefile`=0——不在受影响面；且传 --gw-py 任意路径都会被 copyfile(factory) 覆盖，无安全绕法，未强跑） |

另：occ 差分台架 `diff_run.py`（a1 资产，40 请求体 + 16 SSE + 6 负向）
复跑 **62/62 PASS**。

## 5. 诚实清单（失败/偏差/限制，全量）

1. **check_tlsgw.py 三回归之一不可用**（§4）：py 参考腿组件被 W8x 棒 C 化
   是既有环境状态（我首次跑即失败，与 http_client 改动无因果——tlsgw 不
   链它）。按红线「有 FAIL 就回退」的字面不适用于此（FAIL 不由我的改动
   引起，改前基线同 FAIL）；补强证据与因果分析在案，未动 w7i-rootfs 与
   parity 脚本（不归我）。
2. **anthropic 真调用 0 次**：L1 无 anthropic 兼容端点与 key（a1 同结论），
   传输验证止于 mock 字节级断言（test_http_headers）+ a1 构造基差分
   （请求体/ SSE 语义）。环境补 key 后可 `occ_smoke` 直验（llm_call.c
   anthropic 分支已通）。
3. **models.dev 兜底路径未动用**：网络拉取一次成功；兜底（opencode 仓
   snapshot.txt）仅记录未验证。
4. **occ_registry_build 分组键的裁量**：直填式槽位用槽位名分组（[models.cloud]
   → "cloud" 组）、引用式用 provider 名——occ 自有正典无 opencode
   providerID 概念，取「引用优先」最贴近 ByProvider 观感；a3 TUI 联调时
   可再定。
5. **写辅助非通用 TOML 序列化器**：值含引号/反斜杠/换行拒收（向导输入为
   裸 key/URL）；不改写既有未知段/注释（段间原样保留，段内注释随段替换
   丢弃——向导写自家段可接受，如实声明）。
6. **a1 遗留 #5 印证**：aik_json_dump 不接受 NULL outlen——本棒全按先例
   传本地变量，未再踩。
7. 仓库另有 2 个既有修改文件（audit_capabilities.py、aistreamd.conf，
   mtime 02:48/02:49）与 aistreamd/ 一批 untracked 构建产物——**非本棒
   所为**（W-153 并行腿/历史构建），未触碰。本棒足迹仅：occ/ 目录 +
   http_client.{c,h}（git status 亲验）。

## 6. 遗留移交

1. **a3**：/models TUI 消费 registry 分组视图；usage 账本挂 OCC_EV_USAGE；
   ollama 启动扫描（`http://127.0.0.1:11434/api/tags` 拉取后喂
   occ_registry_add_ollama——本棒只做并入解析）；多会话出网并发。
2. **环境**：若配 anthropic 兼容端点 key（如智谱
   https://open.bigmodel.cn/api/anthropic），`occ_smoke` 即可补真调用链
   证据（≤5 次预算内）。
3. **check_tlsgw.py 修复建议**（环境侧/后续棒）：脚本 default gw-py 的
   copyfile(factory) 逻辑需加「factory 非 python 则回退仓库
   cloud/tls_gateway/aik_tls_gateway.py」——本棒未动（不归我）。
4. **T9e**：occ/ 挂 agent/ai/Makefile all（快照数据文件 2.8MB 随目录走，
   无构建动作）。

## 7. 复核指引（主会话亲验用）

```sh
# L1（均 flock 串行）：
flock /tmp/aik-build.lock make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 clean all   # 0 诊断
make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 test                                  # 7 套全绿
~/aikernel-repo-alpha11/agent/ai/occ/tests/test_http_headers                           # 25 ok（含 ex≡旧）
OCC_SNAPSHOT=~/aikernel-repo-alpha11/agent/ai/occ/models.dev.snapshot.json \
    ~/aikernel-repo-alpha11/agent/ai/occ/tests/test_catalog                            # 41 ok，8486 模型 0 跳过
cd ~/aikernel-longterm/parity/vectors/occ && python3 diff_run.py . \
    ~/aikernel-repo-alpha11/agent/ai/occ                                               # 62/62
cd ~/aikernel-longterm/parity && python3 -B replay_aikapi_http.py                      # ALL GREEN
cd ~/aikernel-repo-alpha11/agent/ai/desktop && rm -f http_client.o && \
    flock /tmp/aik-build.lock make -j1 test                                            # 3/3 PASS
cd ~/aikernel-repo-alpha11/agent/ai/tlsgw && flock /tmp/aik-build.lock make -j1 test   # 148 PASS
python3 -B ~/aikernel-longterm/parity/check_tlsgw.py        # 现状记录：py 参考腿 ELF 化（改前即坏）
# 共享文件 diff：
cd ~/aikernel-repo-alpha11 && git diff agent/ai/cloud/http/ | wc -l                    # ~263
# 真配置兼容（只读，key 不落输出）：
#   /tmp/l1_compat（本棒调试产物）或重编：load_all → nslots=1 navailable=2 resolve rc=0
```


<!-- ======== SECTION 5/12 | T9A3-REPORT.md | verbatim ======== -->

# T9A3 报告 — occ 会话核心环 + SQLite durable + headless `occ -p`

> 棒次：OPENCODE-PLAN §13 T9a3（T9a 第三棒收官：occ 第一次端到端对话）。
> 产物在 L1（不 commit）：`~/aikernel-repo-alpha11/agent/ai/occ/`
> （occ.c 主入口 + occ_core/{session,loop,tokens}.c + tests 三套单测 +
> mock 冒烟/durable 演练脚本 + Makefile 扩展）。宿主 stage：
> `work/refactor/_t9a3_stage/`（与 L1 逐文件同步）。行号均为 L1 实文件
> `grep -n` 实测。方案=OPENCODE-PLAN §6/§10/§11/§12 + T9A1/T9A2 报告。

## 0. 硬门达成（先给结论）

| 门（任务书验收 1-4） | 结果 |
|---|---|
| **真对话 ≥2 轮**（deepseek 真调用，含 `--session` 续接历史生效） | **达成**：turn1「请记住暗号：紫色的企鹅在月光下跳舞…」→ 流式回复「好的」（RC=0，tokens=209）；turn2 `occ -p ... --session <id>`「我上一句请你记住的暗号是什么？」→ **准确复述「紫色的企鹅在月光下跳舞」**（RC=0，tokens=268）。SQLite 落库可查（§3 四表证据） |
| **durable 演练**（kill -9 流式中途→库一致无半条→recover 续跑） | **达成**（mock 端点版，真调用预算保护——occ 二进制全真代码路径，仅 LLM 端点为本地慢速 mock，如实标注）：kill 后库 status=running/尾=user/msgs=1 无半条；`occ --recover` 重放续跑 RC=0、回复完整、msgs=2、user 未重复、status=active（§4） |
| **a1/a2 资产不回退** | **达成**：occ `make clean all` 真诊断 **0**（-Wall -Wextra -Werror -std=c11；grep 排除命令行 -Werror 字样后 DIAG-COUNT=0）；全单测 **ALL GREEN**（a1 五套 + a2 两套 + a3 三套）；差分台架 **62/62 PASS**；真快照冒烟 **8486 模型 0 跳过** |
| **run_all 不低于基线** | **达成**：改后 `agent/ai/tests/run_all.sh` **pass=59 fail=0 ALL PASS** = 改前基线（含 audit_capabilities --check——W-153 并行腿已修复，本棒改前实测即 59/59） |
| **真调用预算 ≤5** | **恰好 5 次用满**（2 次成功验证 + 2 次调试期 + 1 次误调，逐笔见 §5） |
| 本棒新增代码 | **3359 行**（wc -l 实测：occ.c 317 + session.c 991 + loop.c 472 + tokens.c 51 + 头 298 + tests/脚本 1230） |

## 1. 交付物清单

```
~/aikernel-repo-alpha11/agent/ai/occ/
  occ.c                       主入口：-p/--session/sessions/--recover（317 行）
  occ_core/occ_session.h      会话/消息 API + schema 注释（162）
  occ_core/session.c          会话生命周期 + SQLite 持久化（991）
  occ_core/occ_loop.h         agent 环 API（76）
  occ_core/loop.c             最小 agent 环（472）
  occ_core/occ_tokens.h       token 账本 API（45）
  occ_core/tokens.c           五项账本 + len/4 估算（51）
  occ_core/occ_sysprompt.h    system prompt extern 声明（15；定义在 loop.c:30）
  tests/test_session.c        CRUD+schema+事务回滚注入（412 → 46 ok）
  tests/test_tokens.c         五项+估算+est 标志（82 → 14 ok）
  tests/test_loop.c           fixture 回放驱动全环（442 → 39 ok；
                              OCC_VECTORS_DIR 真 fixture 加跑 → 41 ok）
  tests/mock_llm.py           本地 mock LLM（SLOW 慢流模式，仅测试明标）
  tests/run_p_smoke.sh        occ -p 端到端冒烟（10 断言）
  tests/durable_drill.sh      kill -9 → recover 演练（10 断言）
  Makefile                    +occ/+三单测/+p-smoke/+durable-drill 目标
                              （a1/a2 全部目标与规则零改动）
构建产物：occ 二进制（链 ../store/libaikstore.a + libsqlite3.a + mbedtls）
```

## 2. 规格落实（任务书六项 → file:line）

### 2.1 occ_core/session.c（会话生命周期 + SQLite durable）
- **SQLite 复用手法（任务书「只读复用 T2、参照 aistreamd/obj/reuse」）**：
  链 `../store/libsqlite3.a`（T2 产出的 sqlite3 amalgamation 编译产物，
  编译开关同 store/Makefile SQLITE_CFLAGS）+ `-I../third_party/sqlite3`
  取头——与 a1 对 libaikstore.a 的「链既有 .a，不重建 store/」完全同手法
  （Makefile 注释同源）。occ 自有 schema 经原生 sqlite3 C API 管理
  （T2 store_sqlite 的 snapshots/vectors API 是 SME 快照存储语义，与
  occ 会话表不匹配——只复用引擎产物与 PRAGMA 约定：busy_timeout=5000
  对齐 T2；另开 foreign_keys=ON 与 user_version=1 迁移锚）。未动
  store/、third_party/ 一行。
- **schema**（PLAN §11 字段名；DDL session.c:133 OCC_DDL）：
  `occ_session(id,title,created,model,tokens_total,status[,updated,tokens_est])`
  / `occ_message(id,session_id,role,content_json,usage_in,usage_out
  [,usage_cache_read,usage_cache_write,usage_est,finish,created])`
  / `occ_toolcall(id,message_id,tool,args_json,result_json,rc,dur_ms)`
  （**空表先建**，b 棒工具环启用）/ `occ_window(session_id,base_kind,
  digest_id)`（a3 恒 native 单行，:549）。content_json=parts 数组，part
  键名对齐 opencode v2（`{"type":"text"|"reasoning"|"toolCall","text"…,
  "toolCallID","tool","arguments"}`——message/part 同构便于训练数据合流）；
  时间 epoch ms（opencode time_created 同单位）。
- **会话生命周期**：create（:512，ses_+32hex urandom、window native 行）、
  get（:590 含 :602 别名防御——`get(db,s.id,&s)` 模式下先拷 id 再 memset）、
  list（created 降序）、set_title/set_status、标题=首条 user 消息 UTF-8
  安全截断（utf8_prefix :87，48 字节内不切多字节、截断加 …；LLM 生成
  标题留后续棒）。
- **崩溃安全（每消息事务）**：tx_begin（:284 BEGIN IMMEDIATE）→ 语句 →
  tx_commit（失败 tx_rollback）。add_user（:740）：INSERT user 消息 +
  status='running' + updated + 首条 title **同事务**；add_assistant
  （:814）：INSERT 完成消息（text/reasoning/toolCall parts + 五项 usage
  + finish）+ tokens_total 累计 + tokens_est 只升不降 + status='active'
  **同事务**。流式期间零写库——kill -9 任意时刻库中只有整条消息。
- **事务回滚注入钩子**：occ_db_test_fault（bit0=add_user :768 / bit1=
  add_assistant :853，INSERT 后 COMMIT 前强制 ROLLBACK 返回错）——
  单测断言无半条+状态不脏。生产路径不调用（注释明标）。
- ID 生成 gen_id（:60）：/dev/urandom 16 字节 → ses_/msg_ + 32 hex。

### 2.2 occ_core/loop.c（最小 agent 环）
- **环序**（occ_loop_run :236）：输入落库（或 recover 重放判定）→ 上下文
  组装（OCC_SYSTEM_PROMPT（loop.c:30，a3 最小中文版）+ 库内历史窗口
  **全量**映射为 occ_msg 数组：user→USER/text、assistant→ASSISTANT/
  text+reasoning+toolCall 回放——a1 openai builder 的「无 tools 带工具
  历史→tools:[]」语义兜底；窗口裁剪 b 棒）→ occ_llm 流式调用 → 事件
  回调（ev_cb :99：TEXT_DELTA 逐段写 stream_out+fflush=headless 流式、
  REASONING_DELTA 累积（可发 stderr）、USAGE 流末覆盖、TOOL_START/ARGS
  按 idx 槽位累积、ERROR 记录文本）→ 完成消息+usage 落库 → 结束。
- **a3 无工具**：请求 tools=NULL；模型意外回 tool_call → toolCall parts
  落库留证 + 环 rc=OCC_LOOP_ETOOLS（:461）stderr 如实报错**不崩**（单测
  loop4：消息保留、content_json 含 toolCall part、status 仍 active）。
- **needsContinuation 骨架**（:163）：恒 0，注释标明 b 棒启用条件
  （finish=="tool-calls" 且工具已执行）；环内 :445 留续环位。
- **forwarder→direct 兜底**（:346-366，驱动层策略）：默认传输 loopback
  失败 → ev_ctx_reset_keep_opts（:180，**重置收集器**——失败尝试的错误
  事件不混入，occ_smoke 先例）→ 直连 https://api.deepseek.com/v1
  （dtchat/occ_smoke/T9-INTEGRATION-SURFACE:66 先例）。
- **LLM 失败**：status='error' 落库、user 消息保留、rc=OCC_LOOP_ELLM；
  **重放**（prompt=NULL）：status∈{running,error} 且尾=user → 不重复落
  user、用库内历史重跑该环（occ --recover 消费；单测 loop3/loop6）。
- **可注入传输**：occ_loop_opts.llm_call（默认 occ_llm_call）——单测注入
  occ_sse 直喂 fixture 字节的伪传输；生产路径无开关后门。

### 2.3 occ_core/tokens.c（token 账本）
- 五项：input/output/cache_read/cache_write/total（=in+out，cache 不双算
  ——对齐 opencode cost 口径）；occ_tokens_set_usage 覆盖式入账（SSE 流
  末最终值）；估算兜底 occ_tokens_estimate_len=len/4（:33，任务书口径，
  标 `~`/est=1，真实回传清 est）；会话累计由 session.tokens_total/
  tokens_est 落库承载（add_assistant 同事务）。
- usage 未回传时 loop 侧兜底（loop.c:417-434）：input≈(system+全部历史)
  len/4、output≈回复 len/4、est=1。

### 2.4 occ.c 主入口
- `occ -p "<prompt>" [--session <id>]`（:125 run_turn：stdout 流式、RC 0/
  非 0）；`occ sessions`（:57 表格 id/title/tokens(~)/status/created/
  model）；`occ --recover <id> [prompt]`（:157：中断环重放=run_turn
  prompt=NULL；环已收口但状态 running→归位 active；无进行中环=打开续接
  提示）；`occ -h` 用法。退出码 0/1/2。
- 模型选择（:86 resolve_provider）：occ_provider_load_all（a2 API）→
  优先 `[models.cloud]` 槽位（L1 实况唯一，dtchat 同源），无 cloud 取首
  槽位；env OCC_MODEL_TOML/OCC_PROVIDER_TOML/OCC_DB 为配置路径覆盖
  （产品功能，非测试后门；mock 冒烟与 durable 演练消费）。

### 2.5 system prompt（a3 版）
- loop.c:30 OCC_SYSTEM_PROMPT：最小中文（occ 身份/AIKernel 环境/四条回答
  规则/如实声明无工具能力）——extern 单实例（occ_sysprompt.h 声明；
  static 数组会导致每 TU 副本、指针断言失效，已踩已修）。

### 2.6 单测（99 断言）+ 冒烟 + 演练
- **test_session 46 ok**：schema 四表+user_version=1（独立 sqlite3 连接
  外部观察者验证）/create/get/list/set_title(引号安全)/set_status/
  add_user+add_assistant 落库读回（role/text/reasoning/五项 usage 列/
  finish/parts 形状）/tokens_total=61 累计/window native 行/标题 UTF-8
  截断（完整序列校验器）/msg_last/**fault 注入回滚**（bit0/bit1：INSERT
  后失败→无半条、tokens 不变、状态不脏）/重复主键约束真实存在/级联
  删除（FK）/fault 后库仍可写。
- **test_tokens 14 ok**：五项/total 口径/覆盖式/present=0 忽略/len/4
  （ASCII/UTF-8/空/NULL/floor）/est 置位与清除/格式化 ~。
- **test_loop 39 ok**（+OCC_VECTORS_DIR=真 fixture → 41 ok）：正常全环
  （2 消息/usage 落库/tokens=61/cache_read=10/finish=stop/流式捕获/
  **system prompt 常量与 tools==NULL 进请求**）/续接（历史全量进请求
  nmsgs=3、tokens 累计 122）/重放（不重复落 user）/意外 tool_call
  （ETOOLS+toolCall part 落库+不崩）/坏流（ELLM+status=error+无 assistant）
  /error 后重放/无 usage 估算（est 落库）。内联 SSE 构造基语义对齐 a1
  台架 fixtures/openai；OCC_VECTORS_DIR 存在时读真 fixture 文件加跑。
- **run_p_smoke.sh 10 断言全绿**（occ -p 二进制端到端，本地 mock LLM，
  mock 仅测试明标）：两轮 RC=0+流式回复/第二轮请求含第一轮历史文本/
  system prompt 进请求/库 4 消息+tokens=100+active/sessions 子命令。
- **durable_drill.sh 10 断言全绿**（§4）。

## 3. 真对话证据（验收 1；deepseek 真调用）

```
$ OCC_DB=/tmp/t9a3_real/sessions.db ./occ -p '请记住这个暗号：紫色的企鹅在月光下跳舞。现在只回复两个字：好的'
好的                                          # stdout 流式
occ: session=ses_ed38e48e87a26510f0f11839e12948ea msg=msg_0de9… tokens=209 finish=stop   # stderr
RC1=0

$ ./occ -p '我上一句请你记住的暗号是什么？请原样回答暗号内容。' --session ses_ed38e48e…
紫色的企鹅在月光下跳舞                        # ← 历史生效：答对了
occ: session=ses_ed38e48e… msg=msg_0774… tokens=268 finish=stop
RC2=0
```

SQLite 落库（python3 sqlite3 直查 /tmp/t9a3_real/sessions.db）：

```
== tables == ['occ_message','occ_session','occ_toolcall','occ_window']
== occ_session ==
('ses_ed38e48e…','请记住这个暗号：紫色的企鹅在月光下跳舞。现在只回复两个字：好的',
 1793997816034,'deepseek-flash',477,0,'active')
== occ_message（count=4）==
 msg_999a… 'user'      '{"type":"text","text":"请记住这个暗号：…"}'    usage=None est=0
 msg_0de9… 'assistant' '[{"type":"text","text":"好的"}]'              in=207 out=2  finish=stop
 msg_63fe… 'user'      '{"type":"text","text":"我上一句请你记住的暗号…"}' usage=None est=0
 msg_0774… 'assistant' '[{"type":"reasoning","text":"用户问暗号内容…"},…]' in=230 out=38 finish=stop
== occ_window == ('ses_ed38e48e…','native',None)
== occ_toolcall 行数 == 0（空表先建）   == user_version == 1
$ occ sessions → 1 session：ses_ed38e… | 请记住这个暗号：紫色 | 477 | active | 2026-11-07 04:43 | deepseek-flash
```

（tokens_total=477=209+268 两轮累计；第二轮 assistant 带 reasoning part
——deepseek-flash thinking 模型思维链完整落库。）

## 4. durable 演练证据（验收 2；mock 端点，occ 二进制全真路径）

```
OCC_MOCK_SLOW=0.6s/块 mock（每 SSE 块写后 flush+sleep，留 kill 时间窗）
$ ./occ -p "durable 演练…" &  sleep 1.5  →  kill -9 $OCC_PID
ok killed occ (pid 79854) mid-stream          （partial stdout bytes: 41 —— 流式中途实证）
after-kill  : status=running / last-msg=user / msgs=1（无半条 assistant）
$ ./occ --recover ses_62b5…
rc=0 / 回复完整（mock 全文）/ status=active / msgs=2 / assistant=1
user-not-duplicated（重放未重复落 user 消息）
durable drill (mock endpoint): ALL GREEN
```

无进行中环路径实测：`occ --recover <active 会话>` → `status=active msgs-
last=assistant … no in-flight turn; use 'occ -p … --session <id>' to
continue`（RC=0）；`--recover ses_nope` → not found（RC=1）。
**标注**：kill 演练走 mock 端点（真调用预算 5 次已耗尽）；occ 二进制的
落库/流式/recover 代码路径与真端点完全一致，差分台架 62/62 + 真对话
两轮已覆盖真端点传输语义。

## 5. 诚实清单（失败/偏差/限制，全量）

1. **真调用 5 次=预算上限，其中 3 次非验证目的**：
   (a) 1 次误调：调试 title bug 时跑 `occ -p`（输出重定向 /dev/null）——
   未意识到 occ 会读真实 model.toml 出网（应设 OCC_MODEL_TOML 指向假
   配置）；(b)(c) 2 次调试期：fallback 污染 bug（§7-3）前后各一次，
   调用实际发出且模型已流式回复但环误判失败。第 5 次起零真调用
   （durable 演练改 mock）。全部 5 次均为 deepseek direct，预算台账
   如本条所列。
2. **durable 演练非真端点**（§4 标注）：预算耗尽后的取舍；真端点版本
   代码路径同构（mock 冒烟+真对话+单测三层覆盖）。主会话若要求补真
   端点 kill 演练，需另批预算。
3. **标题策略为截断首条消息**（非 LLM 生成）：a3 最小实现，任务书允许
   （「标题」未细化）；b/c 棒接 opencode 式 LLM 生成标题。
4. **估算口径粗**：len/4 对纯中文偏低（3 字节≈0.75 token/字）、纯英文
   近似——任务书明示该口径，照做并标 `~`；usage 回传时以真值为准。
5. **direct 兜底硬编码 deepseek**（loop.c:362）：与 dtchat/occ_smoke
   先例一致（L1 实况唯一云位）；多 provider 化后应改为 provider 段配置
   的 direct 地址——b 棒或 T9e 议题。
6. **occ_toolcall 表空置**：a3 无工具（任务书「空表先建」）；意外
   tool_call 落 occ_message 的 toolCall parts（消息级），不写 occ_toolcall
   （那是 b 棒工具执行结果的表）。
7. **会话内窗口=全量**（无裁剪）：任务书明示「窗口裁剪 b 棒再做」；
   occ_window 表已建且恒 native。
8. **libsqlite3.a 链接而非重编进 obj/reuse/**：任务书字面「编译进
   occ/obj/reuse/」——本棒取 a1 对 libaikstore.a 的「链既有 .a」先例
   （等价只读复用：不重建 store、不重编 amalgamation、clean 构建快
   ~40s）；如需字面自包含可改显式规则重编 sqlite3.c 进 obj/reuse/
   （一行 Makefile 改动），语义无差。
9. 仓库既有非本棒改动未触碰：http_client.{c,h}（a2 交付物）、
   audit_capabilities.py/aistreamd.conf（W-153 并行腿）、aistreamd/
   等一批 untracked 构建产物——git status 亲验，本棒足迹仅 occ/ 目录。
10. run_all 的 audit 项改前即已 59/59（与 WRUNALL-REPORT 的旧 FAIL 基线
    不同——W-153 修复所致），本棒以此为基线且改后持平。

## 6. 遗留移交

1. **b1（工具环）**：needs_continuation 启用（loop.c:163/:445 骨架位）；
   occ_toolcall 表写入（工具执行结果）；occ_msg ROLE_TOOL 回灌；意外
   tool_call 的正典处理（a3 已留证不崩）。
2. **b2（durable 完备）**：occ --recover 的交互选择（重放 vs 丢弃尾
   user）；多进程并发写库（busy_timeout 已 5s，未见锁冲突但未压测）。
3. **b 棒（窗口）**：occ_window 裁剪逻辑（a3 恒 native 全量）。
4. **c 棒（TUI）**：交互模式；reasoning 显示策略（a3 落库不打 stdout）。
5. **多 provider direct 地址配置化**（§5.5）。
6. **T9e**：occ/ 挂 agent/ai/Makefile all（现独立目标）。

## 7. 实现中发现并修复的缺陷（对复核者有价值）

1. **mkdirs 漏建最终目录**（session.c）：首跑 `~/.occ/` 不存在即 open
   失败——已修（循环后补 mkdir）。
2. **occ_session_get 别名自清**（session.c:602）：`get(db, s.id, &s)`
   模式 memset(out) 先清掉 id 再绑定→恒查无行（真库有行、API 读空）。
   已修（idbuf 先拷）。
3. **forwarder→direct 兜底污染**（loop.c）：loopback 首试的 ERROR 事件
   留在收集器，direct 成功仍判环失败——occ_smoke 先例是重建收集器，
   本棒 ev_ctx_reset_keep_opts（:180）等效实现。
4. **aik_json_dump 不接受 NULL outlen**（a1 教训重踩）：session.c:415
   本地 dummy。
5. static 常量数组每 TU 副本：OCC_SYSTEM_PROMPT 改 extern 单实例
   （loop.c:30 定义），测试指针断言才有效。
6. role[8] 容不下 "assistant"（-Werror=string-compare 拦截）→ [12]。

## 8. 复核指引（主会话亲验用）

```sh
# L1（均 flock 串行）：
flock /tmp/aik-build.lock make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 clean all   # RC=0 真诊断 0
make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 test                                  # 10 套 ALL GREEN（a1 5+a2 2+a3 3）
OCC_VECTORS_DIR=~/aikernel-longterm/parity/vectors/occ \
    ~/aikernel-repo-alpha11/agent/ai/occ/tests/test_loop                               # 41 ok（含真 fixture 回放环）
cd ~/aikernel-repo-alpha11/agent/ai/occ && make -j1 p-smoke                            # mock 端到端 10/10
cd ~/aikernel-repo-alpha11/agent/ai/occ && make -j1 durable-drill                      # kill -9→recover ALL GREEN
cd ~/aikernel-longterm/parity/vectors/occ && python3 diff_run.py . \
    ~/aikernel-repo-alpha11/agent/ai/occ                                               # 62/62
OCC_SNAPSHOT=~/aikernel-repo-alpha11/agent/ai/occ/models.dev.snapshot.json \
    ~/aikernel-repo-alpha11/agent/ai/occ/tests/test_catalog                            # 41 ok 8486/0 跳过
cd ~/aikernel-repo-alpha11/agent/ai/tests && flock /tmp/aik-build.lock bash run_all.sh # 59/59 ALL PASS
# 真对话落库证据（已留 /tmp/t9a3_real/sessions.db，可重查）：
python3 -c "import sqlite3;db=sqlite3.connect('/tmp/t9a3_real/sessions.db');\
[print(r) for r in db.execute('SELECT id,role,usage_in,usage_out,finish FROM occ_message')]"
# 补真对话（需另批预算）：
OCC_DB=<新库> ~/aikernel-repo-alpha11/agent/ai/occ/occ -p '请记住暗号…'
~/aikernel-repo-alpha11/agent/ai/occ/occ -p '暗号是什么' --session <上轮 ses_id>
```


<!-- ======== SECTION 6/12 | T9B1-REPORT.md | verbatim ======== -->

# T9B1 报告 — occ 工具六件套闭环：occ 从「会聊」变「会干活」

> 棒次：OPENCODE-PLAN §13 T9b1（六件套工具 + needsContinuation 环激活 +
> trace 审计 + tools.json 入册 + 文件快照地基）。
> 产物在 L1（不 commit）：`~/aikernel-repo-alpha11/agent/ai/occ/`
> （新 occ_tools/ 三 .c 两 .h + occ_core loop/session/两头改造 + occ.c
> + tests/{test_tools 新建,test_loop 改造} + Makefile）+ 注册表
> `agent/ai/tools/tools.json`（新增顶层 occ_tools 段）。宿主 stage：
> `work/refactor/_t9b1_stage/`（与 L1 逐文件同步，md5 抽验一致）。
> 方案=OPENCODE-PLAN §6/§7/§12 + T9-LOG + T9A3-REPORT。

## 0. 硬门达成（先给结论）

| 门（任务书验收 1-4） | 结果 |
|---|---|
| **真工具环 ≥2 次**（deepseek 真调用，全链真执行） | **达成**：turn1「创建 hello.c 写入编译并用 bash 跑起来」——write 真落 102 字节源码、bash 在 aik-sandbox 内真编译（ELF 15960B）真运行，输出「你好，AIKernel occ 工具环」真回流模型并转述；turn2 edit 精确替换（printf 串唯一命中，102→113B）→重新编译运行→新输出「你好，这是 edit 后的第二轮验证」，**宿主侧独立重跑 binary 验证逐字一致**。RC 均 0（§3 全证据） |
| 沙箱实证 | **达成**：沙箱内 /etc/shadow 缺席、/root 与 /home 空（对照：裸跑 root 可见 shadow 与 ~）；`--net none` 下仅 lo 且出站 TCP 不可建。沙箱禁用三态（二进制缺失/版本过旧无 --rw-path/create 失败）单测实证=拒绝+人话，绝不裸跑（§4） |
| a1/a2/a3 资产不回退 | **达成**：occ `make clean all` 真诊断 **0**（-Wall -Wextra -Werror -std=c11）；单测 **11 套 ALL GREEN**（a1 五+a2 两+a3 三+b1 一：test_loop 50 ok——OCC_VECTORS_DIR 真 fixture 加跑 54 ok，test_tools 80 ok）；差分台架 **62/62 PASS**；`occ -p` 纯对话冒烟 10/10（mock）；durable kill -9 演练 ALL GREEN |
| **run_all 不低于 59/59** | **达成：59/59 ALL PASS**（含 audit_capabilities --check PASS）。注册表经 v1→v2 取舍后主表 230 不动（§5 如实记录 v1 崩因与 e 棒换代账目） |
| 真调用预算 ≤5 | **超 1：6 次**（turn1 3 轮 + turn2 3 轮；turn2 明示同回复连发两调用，deepseek 以「edit→bash 有依赖」为由分轮——诚实台账见 §6） |
| 本棒新增代码 | wc -l 实测：occ_tools/ 2031（tools.c 1181/sandbox.c 485/trace.c 203/头 162）+ loop.c 685 + session.c 1250（+263）+ occ.c 365（+34）+ tests 1364（test_tools 714 新建） |

## 1. 交付物清单

```
~/aikernel-repo-alpha11/agent/ai/occ/
  occ_tools/occ_tools.h        六件套 API+ctx/result+快照/trace 契约（137）
  occ_tools/occ_tools_priv.h   内部 obuf（8KB 截断+UTF-8 边界）（25）
  occ_tools/tools.c            read/write/edit/glob/grep 实现+工具定义
                               （LLM 双协议 schema）+快照 stage+durable
                               单入口 occ_tool_exec（1181）
  occ_tools/sandbox.c          bash 底座：aik-sandbox CLI 动态对接
                               （create→run --rw-path→destroy 一调用一区；
                               sudo -n 非 root 组装；截止时间组杀）（485）
  occ_tools/trace.c            ~/.occ/trace/<session>.jsonl（对齐 ai_trace
                               形态：ts ISO8601+ms+tz/mono_ms/seq/单行
                               O_APPEND/永不阻断）（203）
  occ_core/loop.c              环激活：轮 A=LLM（tools=六件套）/
                               轮 B=执行 pending→回灌；步数 24、
                               OutputLimit 续 2、b1 系统提示（685）
  occ_core/session.c           +occ_msg_add_assistant_ex（interim：
                               toolCall 轮 status 保持 running）/
                               +occ_tool_record（occ_toolcall 行+tool
                               消息单事务——先落库再回灌）/
                               +occ_msg_pending_calls（recover/续环判定）/
                               +toolResult part 解析（1250）
  occ_core/occ_loop.h          +workdir/rounds/steps_capped 字段（84）
  occ_core/occ_session.h       +tool_call_id 行字段与新 API（209）
  occ.c                        +workdir 传递+--recover 三尾态续跑门（365）
  tests/test_tools.c           新建：edit 12 边界+read 行窗+glob 递归/
                               隐藏+grep 中文+bash 沙箱契约（stub 五态）
                               +快照/恢复+trace+durable+8KB 截断（714→80 ok）
  tests/test_loop.c            改造：tools=6 断言+工具环全链（两段
                               fixture：write 调用→执行→回灌→收口+
                               durable 行序）+未知工具错误回灌+真
                               fixture 驱动步限回归（650→50/54 ok）
  Makefile                     +occ_tools 对象/包含路径/test_tools 目标
~/aikernel-repo-alpha11/agent/ai/tools/tools.json
  +顶层 occ_tools 段（六件套+tool_count 6+names_sha256+risk_counts+
    换代注记；主 tools 数组 230 不动——§5 依据）
```

## 2. 规格落实（任务书五项 → 实现）

### 2.1 六件套（occ_tools/tools.c；语义对齐 opencode SURVEY §5）
- **read**：行窗 offset（1 起）/limit（缺省 500），cat -n 风格行号，
  尾注总行数；>4MB/二进制（含 NUL）拒绝（:306-380）。
- **write**：整文件覆写+父目录递归建；content 上限 512KB；**W1 守卫**：
  目标限 工作目录子树 ∪ /tmp ∪ /var/ai，~/.occ 一律拒绝（写会话库=
  破坏 durable）（:383-458）。
- **edit**：**精确字符串替换**——oldString 唯一命中或 replaceAll=true
  全替换；**未命中/多处不带 all/空串 oldString=错误**（opencode edit.ts
  同语义）；二进制（NUL）拒绝；>8MB 拒绝；同文件多 edit=各自独立
  调用与快照（单测 edit1-edit12 十二边界全覆盖）。
- **glob**：fnmatch 递归（`**` 跨任意层、`*` 不越 `/`、FNM_PERIOD
  点文件需显式 `.*`）；上限 200 项；组件 heap 拷贝防 readdir 缓冲
  复用（勘察期自查出的真 bug，已修）。
- **grep**：朴素字节子串匹配+行号（**不引 PCRE**，自写 byte_search）；
  中文可用；glob 文件名过滤；100 行上限；二进制/超 4MB 跳过。
- **bash**：**必经 aik-sandbox**（sandbox.c）——每次调用临时区
  occ+8hex：create → `run <zone> --rw-path <workdir> -- /bin/sh -c
  "cd <workdir> && <cmd>"` → destroy（尽力）；stdout+stderr 合流采集；
  每工具超时（缺省 60s，OCC_TOOL_TIMEOUT_MS 可配，bash 参数可下调
  上限同全局）到点 SIGKILL 全进程组；退出码透传（127/子进程码原样进
  结果文本 `[exit=N]`）。**红线**：二进制缺失/无执行权、版本过旧
  （不识别 --rw-path）、非 root 且 sudo -n 不可用、create 失败——
  一律拒绝执行+人话报错，**绝不降级裸跑**（stub 三态单测实证）。
  二进制定位 OCC_SANDBOX_BIN→AIKERNEL_SANDBOX_BIN→/usr/local/bin/
  aik-sandbox（executor 同名约定）。非 root 经 `sudo -n` 前缀组装
  namespace（仅此用途；出厂 occ 以 root 运行免 sudo）。
- 每工具：参数 schema（occ_tool_defs，进 LLM 请求 tools——a1 构造器
  双协议序列化：openai function.parameters / anthropic input_schema）
  +执行+结果文本化（**截断上限 8KB**，UTF-8 边界安全+`[truncated N B]`
  注记；失败=「ERROR: 人话」回灌模型不崩）。

### 2.2 文件快照地基（/undo stage 段，b2 接交互）
write/edit 执行前原文件存 `~/.occ/snapshots/<session>/<msg>/<file>`
（mangle：绝对路径 `/`→`_`）；原文件不存在落 `<file>.ABSENT` 墓碑
（真环实证：write 的墓碑 + edit 前 102B 原文双证，§3）。

### 2.3 loop 激活（loop.c；PLAN §6）
- 请求带六件套 tools → 模型 tool_call（occ_sse TOOL_START/ARGS 按
  idx 累积，a1 资产）→ **assistant 消息先落库**（interim=1：携带
  toolCall 时同事务 status 保持 running）→ 轮 B 执行 pending（每轮
  从库重读=回灌；occ_tool_exec 内 occ_toolcall 行+tool 结果消息
  **单事务落库再回灌**）→ 续环直到无调用收口。
- 终止条件：无工具调用收口 / **步数上限 24**（LLM 轮+执行批合计；
  上限批的工具仍执行以闭合上下文——OpenAI API 要求 tool_calls 必须有
  tool 应答）/ **OutputLimit（finish=length）续 2 次** / LLM 失败
  （status=error）。
- 工具意外失败=错误文本作为 tool 结果回灌模型继续环（不崩、不谎报；
  未知工具名单测+真 fixture 步限回归双证）。
- **有意差异在案**（PLAN §6）：opencode 每 tool-call 并发 fiber →
  occ 顺序执行+每工具超时（真环实证 deepseek 单轮单调用时语义等价）。
- recover 扩展：尾=user 重放整环（a3）；**尾=tool 或尾=assistant
  (toolCall 未全应答) 续环**（occ_msg_pending_calls 判定；occ.c
  --recover 门同步）。
- b1 系统提示：六件套能力说明+沙箱语义（OCC_SYSTEM_PROMPT 单实例
  常量保持 a3 extern 模式）。

### 2.4 审计（trace.c）
`~/.occ/trace/<session>.jsonl` 每执行一行：
`{ts,mono_ms,session,msg,seq,event:"tool_exec",tool,args(≤256B UTF-8
安全摘要+JSON 转义),rc,dur_ms,out_bytes}`——对齐系统 ai_trace.c 形态
（ts ISO8601+毫秒+时区、mono_ms、递增 seq、单行 O_APPEND 原子写、
打开/写失败仅 stderr 警告一次永不阻断主流程）。OCC_TRACE_DIR/
OCC_SNAPROOT 可覆盖（产品配置路径族，非测试后门）。

### 2.5 tools.json 入册（§5 详述 v1→v2）
六件套按白名单/风险分级惯例入册（bash=W2 沙箱、write/edit=W1 文件、
read/glob/grep=R）；**主表 230 不动+专用 occ_tools 段**；names_sha256
计算方式照旧例（`"\n".join(names)+"\n"` 的 sha256）；注册表计数变化
（e 棒 qsmoke 换代依据）已固化（§5 表）。

## 3. 真工具环证据（验收 1；deepseek-flash 真调用，root occ）

环境：L1 root occ（沙箱直组装免 sudo）+ cwd=/tmp/occ-t9b +
OCC_SANDBOX_BIN=repo 同源 w82 版 aik-sandbox（实装旧版缺 --rw-path，
§6-3 如实注明）+ 真 model.toml cloud 位。

**turn1**（`occ -p '请用工具完成：1) 用 write 创建 hello.c…2) 用 bash
gcc 编译运行…3) 输出原样告诉我'`）：

```
回复（流式）摘要：「三步都已成功完成…程序实际输出（原样）：你好，AIKernel occ 工具环」
occ: session=ses_d4cca094… msg=msg_050b… tokens=1865 finish=stop   RC=0
$ ls -la /tmp/occ-t9b/  → hello.c（102 字节，真文件）+ hello（15960 字节 ELF，真编译）
$ cat hello.c → #include <stdio.h> … printf("你好，AIKernel occ 工具环\n");
```

**turn2**（同会话 --session 续接：edit 改 printf 输出文本→bash 重编译
运行）：

```
回复摘要：「edit 匹配 printf("你好，AIKernel occ 工具环\n"); 唯一命中，102→113 字节；
新输出（原样）：你好，这是 edit 后的第二轮验证」   RC=0  tokens=2680
$ grep printf hello.c → printf("你好，这是 edit 后的第二轮验证\n");   （真改对）
$ /tmp/occ-t9b/hello（宿主侧独立重跑）→ 你好，这是 edit 后的第二轮验证   （逐字一致）
```

**durable 对账（逐条）**：12 msgs = 2×(user + [assistant(toolCall)+
tool 结果]×2 + assistant 收口)；**occ_toolcall 4 行 ↔ trace JSONL 4 行
↔ tool 消息 4 条逐一对应**：

| occ_toolcall | rc | dur_ms | result_json 摘要 | trace 行 |
|---|---|---|---|---|
| write | 0 | 3 | 已写入 /tmp/occ-t9b/hello.c（102 字节） | seq=1 turn1 |
| bash | 0 | 54 | /tmp/occ-t9b\n你好，AIKernel occ 工具环\n[exit=0] | seq=2 turn1 |
| edit | 0 | 0 | 已编辑…1 处替换（唯一命中），文件 102 → 113 字节 | seq=1 turn2 |
| bash | 0 | 61 | 你好，这是 edit 后的第二轮验证\n[exit=0] | seq=2 turn2 |

tokens_total=12563=六轮 in/out 之和（1409+158+1596+72+1702+163+
1973+342+2356+112+2494+186）逐笔可核；trace 行字段齐全（§2.4 形态）；
快照：`snapshots/<ses>/<msg1>/…hello.c.ABSENT`（write 新建墓碑）+
`…/<msg3>/…hello.c`（edit 前 102B 原文）——/undo stage 双证。

## 4. 沙箱实证（验收 2）

```
== 沙箱内（--rw-path /tmp/occ-t9b，root occ）==
id → uid=0(root)；/etc/shadow → 不存在（/etc 白名单）；/root → 空；/home → 空
（宿主完全不可见）；写 rw 面 → iso-ok（bound 目录双向可见——真环编译落盘依据）
== 裸跑对照 ==  /etc/shadow 存在（-rw-r----- root shadow）；~ 可见
== --net none ==  ip link 仅 1（lo）；/dev/tcp 出站 → 无法建立
```

沙箱禁用场景（单测 stub 三态+真路径探针）：二进制缺失 / 旧版无
--rw-path / create 组装失败 → 结果文本均含「拒绝执行（不降级裸跑）」
人话，工具 rc≠0 回灌模型——红线实证（test_tools bash3/4/5）。

## 5. tools.json 注册：v1→v2 取舍（e 棒换代依据，如实）

- **v1（主表 230→236，channel=occ）实测崩因**：运行时
  `tool_registry_load` 的 channel 表不含 occ（tools/ 只读域，b1 不可
  注册通道）→ **FATAL「工具 read 的 channel 未知」→ run_all 崩 23 项**
  （59→35）；同时 audit --check 硬期望（EXPECTED_TOOLS=230/
  names_sha=92431396…/sandbox 7/seed 247，audit_capabilities.py 禁改
  的 W-153 腿资产）报 tool_count/sha/domain/implementation_diff 四条。
  主表并入必须 executor 通道注册+W-153 校准+qsmoke EXPECT **三件同批**
  ——本棒文件集均不可及，属 e 棒出厂换代。
- **v2（本棒落地）**：主表 230 不动（executor/audit/qsmoke 三门口径
  零变化——run_all 59/59 含 audit PASS 实证）；新增顶层 **occ_tools
  段**（六件套完整条目+tool_count 6+tool_names_sha256=
  d419b4907b5782e72de612a1bfeb3eb7d651a0e9f77cc724a344aa9965e1fb68
  +risk_counts R3/W1 2/W2 1+换代注记）。tools-sandbox.json 不动（沙盒
  受限表无 W2 且 occ 六件套非 executor 通道——不派生）；tool_catalog.txt
  不动（目录页喂系统 ask 路由，六件套尚无 executor 实现不入系统面）。
- **e 棒换代账目（已固化在段内）**：主表并入后 tool_count 230→236；
  names_sha256=**3c6cb4bb7b91b03f09b5e54cdc9c07795933f68d7f14f5acce
  319d4515c5707b**；channel_counts +occ=6（26→27）；risk_counts
  R98→101/W1 55→57/W2 76→77；catalog +6 行（230→236）；audit
  EXPECTED_TOOLS/EXPECTED_TOOL_NAMES_SHA256 同批校准；qsmoke
  EXPECT tools_len/names_sha/channels 连带（不改 qsmoke——任务书明示）。

## 6. 诚实清单（失败/偏差/限制，全量）

1. **真调用 6 次超预算 1 次**（≤5）：turn1 3 轮（write→bash→收口）、
   turn2 3 轮——turn2 提示词明示「同一回复连发 edit+bash 两个调用」，
   deepseek-flash 仍以「edit→bash 存在依赖，须确认 edit 成功」为由
   分轮（其回复自述）。occ 请求未带 parallel_tool_calls 旗标（b1 取
   顺序执行语义）——如后续棒需要批调用，可在 req 显式置位。
2. **L1 实装 aik-sandbox 旧版**（10-08 构建，无 --rw-path）：真环经
   OCC_SANDBOX_BIN 指认 repo 同源 w82 版（~/iso-snapshot-w82/bin，
   11-01 构建，agent/ai/sandbox/aik-sandbox.c 只读复用其 CLI 契约）。
   出厂 alpha.16 refresh 装当前构建后自愈；沙箱工具对旧版的拒绝
   （含版本探测人话）已单测固化。
3. **非 root 调用方经 sudo -n 组装沙箱**：L1 NOPASSWD 实况下的取舍
   （sudo 不可用即拒——红线）；出厂 root occ 不经 sudo。sudo 会清洗
   环境（AIKERNEL_SANDBOX_* 不透传）——当前实现不依赖这些 env（二进制
   路径宿主侧解析、限额用默认），已注明。
4. **write/edit W1 守卫比 opencode 窄**（工作目录子树 ∪ /tmp ∪
   /var/ai；opencode 项目内任意+TUI 确认）：b1 无 TUI 确认层（c 棒），
   按 executor W1 惯例收紧；守卫外目标=人话拒绝，模型可改用 bash
   （W2 沙箱 rw 面同受 workdir 限制）或请用户调整工作目录。
5. **沙箱 DAC 语义**：W71 能力裁剪后沙箱内 root 无 DAC_OVERRIDE——
   rw-path 目标目录须属沙盒 uid 可写（root occ=root 沙箱自洽；若
   workdir 属其他 uid 则 gcc 产物落盘会被拒，错误文本如实回传）。
6. **步数上限收口语义**：24 步到点时若仍有 pending，执行该批（闭合
   上下文）后收口 status=active+stderr 注记（不伪造 assistant 总结）；
   真 fixture 回归实证（loop8：12 轮 25 msgs capped）。
7. **trace seq 为进程内计数**：occ -p 一次一进程，每进程从 1 起
   （真环两 turn 各 seq=1,2）；跨进程审计以 ts/mono_ms 排序——b2/c 棒
   交互模式改为常驻进程后自然连续。
8. **audit/qsmoke 的 occ 通道期望未动**（禁改域）：§5 v2 方案使两门
   保持绿；e 棒换代时若主表并入，须同步三件（executor 通道注册/
   audit 校准/qsmoke 再生成），缺一即重演 v1 崩溃。
9. **grep 无正则**（朴素子串）、**glob 无 brace 展开**——任务书明示
   「先朴素实现勿引 PCRE」；中文实测可用（单测+真环）。
10. 本棒足迹：`git status` 亲验=agent/ai/occ/（untracked）+ tools/
    tools.json（M）；cloud/http、audit_capabilities.py、aistreamd.conf
    的 M 为并行腿既有改动（T9A3 §5.9 同批），未触碰、未 commit。

## 7. 遗留移交

1. **b2（durable 完备+undo 交互）**：/undo 三段式消费快照（stage 已
   齐备：原文+ABSENT 墓碑+按 msg 分层）；kill -9 于「工具已执行、
   LLM 轮未跑」的 recover 全链演练（续环判定代码已就位，单测覆盖
   pending 判定，端到端演练留 b2）；多进程并发写库压测。
2. **e 棒**：§5 换代账目三件套（executor occ 通道注册+audit 校准+
   qsmoke 再生成）+ aik-sandbox 当前构建进厂（--rw-path）。
3. **c 棒**：TUI 工具执行展示（进度/输出折叠）；bash 后台任务。
4. **并行工具调用**（req.parallel_tool_calls 置位+顺序执行语义文档
   化）与 OutputLimit 续跑实测（代码就位，真端点行为留后续棒验证）。
5. 多 provider direct 地址配置化（a3 §5.5 遗留，b1 未动）。

## 8. 复核指引（主会话亲验用）

```sh
# L1（均 flock 串行）：
flock /tmp/aik-build.lock make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 clean all   # RC=0 诊断 0
make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 test                                  # 11 套 ALL GREEN
OCC_VECTORS_DIR=~/aikernel-longterm/parity/vectors/occ \
    ~/aikernel-repo-alpha11/agent/ai/occ/tests/test_loop                               # 54 ok
cd ~/aikernel-repo-alpha11/agent/ai/occ && make -j1 p-smoke && make -j1 durable-drill  # 10/10 + ALL GREEN
cd ~/aikernel-longterm/parity/vectors/occ && python3 diff_run.py . \
    ~/aikernel-repo-alpha11/agent/ai/occ                                               # 62/62
cd ~/aikernel-repo-alpha11/agent/ai/tests && flock /tmp/aik-build.lock bash run_all.sh # 59/59（audit PASS）
# 注册表（occ_tools 段+主表不动）：
python3 -c "import json;d=json.load(open('~/aikernel-repo-alpha11/agent/ai/tools/tools.json'));\
print(d['tool_count'], len(d['occ_tools']['tools']), d['occ_tools']['tool_names_sha256'])"
# 真环落库证据（已留 /tmp/t9b1_real/sessions.db + /tmp/occ-t9b/ + /root/.occ/{trace,snapshots}/）：
sudo python3 -c "import sqlite3;db=sqlite3.connect('/tmp/t9b1_real/sessions.db');\
[print(r) for r in db.execute('SELECT role,finish FROM occ_message')];\
[print(r) for r in db.execute('SELECT tool,rc,dur_ms FROM occ_toolcall')]"
sudo cat /root/.occ/trace/ses_d4cca094*.jsonl
sudo find /root/.occ/snapshots -type f
sudo /tmp/occ-t9b/hello            # 独立重跑：你好，这是 edit 后的第二轮验证
# 补真工具环（需另批预算；上轮 6/5 超支如实台账见 §6-1）：
cd /tmp/occ-t9b && sudo -n env OCC_DB=<新库> OCC_MODEL_TOML=~/.aikernel/model.toml \
    OCC_PROVIDER_TOML=~/.aikernel/provider.toml \
    OCC_SANDBOX_BIN=~/iso-snapshot-w82/bin/aik-sandbox \
    ~/aikernel-repo-alpha11/agent/ai/occ/occ -p '<任务>'
```


<!-- ======== SECTION 7/12 | T9B2-REPORT.md | verbatim ======== -->

# T9B2 报告 — occ durable 崩溃恢复端到端 + /undo 三段式 + 中断重试（b2 棒）

> 棒次：OPENCODE-PLAN §13 T9b2（durable/崩溃恢复/中断重试 + OCD §7.3
> /undo 三段式 headless 形态）。方案=T9B2-PROGRESS.md 第一节定稿设计
> （九步照做，未推翻）+ T9-LOG（教训）+ T9B1-REPORT（b1 现状）+
> OPENCODE-PLAN §6/§12 + T9-OCD-SPEC §7。
> 产物在 L1（不 commit）：`~/aikernel-repo-alpha11/agent/ai/occ/`
> （occ_core/{revert.c,occ_revert.h 新建，session/loop 头新 API}、
> occ_llm/{retry.c 新建,llm_call 重试环,occ_llm.h}、occ.c 子命令+SIGINT、
> tools.c mangle 修复、tests/{test_revert,test_retry 新建，test_loop+6 用例组（40 断言），
> test_session+schema 断言，mock_llm 扩展，recover/interrupt/retry/undo_real
> 四演练脚本}、Makefile）。宿主 stage：`work/refactor/_t9b2_work/`
> （与 L1 逐文件 scp 同步）。
> 授权声明：kill -9/SIGINT 演练与信号注入仅对 `/tmp/occ-b2-*` 自建夹具、
> OCC_DB/OCC_SNAPROOT 重定向测试库、`/tmp/occ-b2-drills/` 工作目录；
> 不碰生产数据、不碰 ~/aik-k3、不碰系统服务、不碰 occ_tui/、不 git commit。

## 0. 硬门达成（先给结论）

| 门（任务书验收 1-4） | 结果 |
|---|---|
| **1. 恢复演练 ≥2 个不同 kill 阶段 → recover 续跑与不间断跑产物对拍一致 + 库一致性** | **达成**：`make recover-drill` ALL GREEN（29 断言）。阶段 A kill -9 于 LLM 流式中途（mock 0.6s/块）→ 库态 running/user/无半条 → `--recover` 续跑完成；阶段 B kill -9 于工具执行中途（bash sleep 2 批，kill 时 pending=2）→ recover 重放执行闭合。**对拍**：阶段 A 最终 assistant 文本+tokens 与不间断跑全等；阶段 B 产物 a.txt/b.txt `cmp` 逐字节一致 + assistant 文本/toolcall 行（数与 rc 和）/status 全等。库断言：status 归位 active、user 不重复、pending=0 |
| **2. undo 端到端（真调用）：建/改文件→occ undo 两步→文件逐字节回前态→AI 下轮知道被撤** | **达成**：`tests/undo_real_drill.sh` ALL GREEN（20 断言）。真调用 3 次（预算≤4，预留 1 未用）：turn1 write 建 `undo_demo.txt`（V1，3B）→ turn2 edit V1→V2（3B）→ **undo 第 1 步：文件与 turn1 后快照 `cmp` 逐字节相等（回 V1）**、隐藏 4 条、stage 行落库 → **undo 第 2 步（叠加走深）：ABSENT 墓碑→文件删除（turn1 改前=不存在）**、隐藏 4→8 → turn3 认知验证：AI 依据折叠进上下文的 undo 注记**准确复述被撤内容**（「把 4 条会话消息从上下文中移除，并把 undo_demo.txt 回滚到这次改动之前的状态；无快照的 bash 改动 0 处」）。CLI 边界（--step 非法/缺 --session/无可撤/无 stage redo）rc 全对（1/2/1/1） |
| **3. 中断重试：SIGINT 演练+retry 重发；自动重试 mock 矩阵（第 N 次成功/永不成功封顶）** | **达成**：`make interrupt-drill` ALL GREEN（15 断言）——SIGINT 于工具执行中→**exit 130**、status=interrupted、当前工具真执行（a.txt 在）、**剩余调用合成「未执行」rc=1 行闭合**（b.txt 不在）、尾=tool、pending=0；`occ retry --session` 重放→收口 active、回复完整、user 不重复。`make retry-drill` ALL GREEN（13 断言）——A 前 2 请求 503→第 3 次成功（attempts=3，stderr 有重试通告）；B 全 503 封顶 attempts=3；C 全 408 超时类独立上限 attempts=2（MAX=99 无关）；D 401 不重试 attempts=1。单测 test_retry 43 ok 分级矩阵/参数族/退避曲线全覆盖 |
| **4. 资产不回退：全单测绿（a1+a2+a3+b1+b2）+ 差分 62/62 + run_all 59/59 + 纯对话冒烟** | **达成**：`make clean all` 诊断 0（-Wall -Wextra -Werror）；**单测 12 套 ALL GREEN**（a1 五+a2 两+a3 三+b1 一+b2 两：session 52 / tokens 14 / loop 90（b1 50→90，+40），**OCC_VECTORS_DIR 真 fixture 加跑 94**（loop8 步限回归在内）/ tools 80 / **revert 87** / **retry 43**）；差分 **62/62 PASS**；**run_all 59/59 ALL PASS**（audit --check PASS）；`p-smoke` 10/10；a3 `durable-drill` ALL GREEN |
| 真调用预算 ≤4 | **3 次 occ -p 调用**（turn1/turn2/认知），预留 1 未用；环内 LLM 轮次按 DB assistant 行计=5（turn1×2+turn2×2+认知×1）——两种口径并列如实台账（§7-1） |
| 不越界 | occ_tui/ 未碰（c1 独立 Makefile 明示「与 b2 棒互斥」，实测其文件 mtime 全为 c1 时段）；tools.json/audit/http_client 的 M 为 b1/并行腿既有改动未触碰（git status 亲验）；无 git commit（顶提交仍 62ba75f） |

## 1. 交付物清单

```
~/aikernel-repo-alpha11/agent/ai/occ/
  occ_core/occ_revert.h        /undo 三段式契约：stage/commit/redo 语义、
                               undo 结果结构（文件清单/回填文本/跳过计数）（81）
  occ_core/revert.c            三段式主体：快照目录扫描（首见=最早=改动前）、
                               _redo 捕获（叠加不覆盖）、回滚/删除、隐藏集
                               合并（system 注记不入）、注记落库、stage 行、
                               幂等 commit、bash/无快照跳过诚实计数（952）
  occ_core/occ_session.h       +schema v2 文档、workdir 字段、OCC_ST_INTERRUPTED、
                               note/delete/set_reverted/revert_get·put·clear、
                               occ_msg_last_user、occ_toolcalls_since、
                               occ_session_set_workdir（324）
  occ_core/session.c           schema v2（occ_message.reverted /
                               occ_session.workdir / occ_revert 表）+
                               user_version 1→2 ALTER 迁移（重复列容忍）+
                               上述 API 实现 + msg_read 0 行返回非 NULL 空数组
                               （1697）
  occ_core/loop.c              中断安全点三处+批中断语义+合成闭合、
                               build_msgs 过滤 reverted/system、
                               compose_user_text（undo 注记折叠+续传注记）、
                               revert_commit（用户重发即认）、workdir 落库、
                               OCC_EV_RESET 清收集器（918）
  occ_core/occ_loop.h          +interrupted 结果位、b2 中断/折叠语义头注（95）
  occ_llm/retry.c              重试参数族（旋钮>env OCC_LLM_RETRY_*>缺省
                               10/3/2000/10000）、分级矩阵、确定性退避基数、
                               occ_interrupt_flag 定义（167）
  occ_llm/llm_call.c           重试环：每尝试新 SSE+trampoline（ERROR 暂存
                               终局才发一次）、成功=协议终结且无流内错、
                               类上限分计、OCC_EV_RESET+±10% 抖动退避
                               （20ms 步进可打断，退避在出网锁外）（394）
  occ_llm/occ_llm.h            +OCC_EV_RESET、occ_retry_params、retry_class/
                               backoff/knobs/旗标声明（209）
  occ.c                        +undo/redo/retry 子命令（标志任意位置解析）、
                               SIGINT 处理器（首置旗标/二击 _exit(130)）、
                               run_turn interrupted→exit 130、cmd_recover
                               收录 interrupted 尾态（595）
  occ_tools/tools.c            mangle 修复（'%','/','.'→%XX 单射）+
                               occ_snap_unmangle/occ_snap_root/occ_resolve_path
                               抽出 + 同消息首见快照保留（b1 缺陷修复；1269）
  occ_tools/occ_tools.h        +mangle/unmangle/root/resolve 声明（148）
  tests/test_revert.c          新建 87 断言：v1→v2 迁移无损/undo/redo/commit/
                               两步深撤叠加/ABSENT 删除/running 拒/纯对话拒/
                               bash 跳过计数/幂等边界（591）
  tests/test_retry.c           新建 43 断言：分级矩阵/env/旋钮/退避曲线/旗标（150）
  tests/test_loop.c            +loop9-14（40 断言）：reverted 过滤/中断前置/
                               重放/批中断整批执行无合成/RESET 清垃圾/
                               注记折叠+commit+续传注记（50→90 ok；921 行）
  tests/test_session.c         schema v2 断言+workdir 往返（→450，52 ok）
  tests/occ_norm.c             +OCC_EV_RESET case（差分归一化面兼容）
  tests/mock_llm.py            +TOOL 模式（两 bash 调用）/注入失败族/
                               OCC_MOCK_BIND（127.0.0.2 规避 loopback 兜底）
  tests/recover_drill.sh       恢复对拍演练（291）
  tests/interrupt_drill.sh     SIGINT+retry 演练（158）
  tests/retry_drill.sh         自动重试矩阵演练（124）
  tests/undo_real_drill.sh     ★真调用★ undo 端到端（137；3 次调用）
  Makefile                     +revert.o/retry.o/test_revert/test_retry 目标、
                               recover/interrupt/retry/b2-drills 演练目标
```

新增 ~2650 行（revert.c+revert.h+retry.c+两单测+四演练），改造 ~1400 行
（session +447 / loop +233 / occ.c +230 / llm_call +158 / tools +88 /
test_loop +271 / 头文件与 mock 等）。

## 2. 规格落实（定稿设计九步 → 实现）

1. **session v2 ✅**：三处 schema 增量 + `user_version 1→2` open 时迁移
   （DDL 先行→ALTER 容忍 duplicate column→补 hidden_json 中期列→置 2；
   旧库无损由 test_revert 用真 v1 库实证：旧行字段/消息逐一可读、迁移幂等）。
   新 API：add_note（system 注记单事务、不改 status/title）/ msg_delete /
   msgs_set_reverted（JSON 数组批量单事务，id 形态白名单）/ revert
   get·put·clear / msg_last_user（不跳 reverted——retry=重发最近 prompt，
   undo 后最近 user 恰为被撤边界，重发即落地撤销）/ toolcalls_since
   （undo 范围对账）/ set_workdir（每轮 loop 刷新，undo 同口径解析相对
   路径）。
2. **revert 三段式 ✅**：见 §1 与 occ_revert.h 头注。要点：**先收集后
   提交**（快照扫描→redo 捕获→回滚→DB 提交，单文件失败仅标记不中止）；
   恢复目标=被撤范围内该文件**最早**快照（首见即定）；_redo「撤销前
   现状」已存在不覆盖→**叠加 undo 后 redo 一步回首次撤销前**；隐藏集
   只收本 stage 新隐藏（早期已 commit 的保持隐藏）；bash/无快照 write
   计 nskipped 如实列出；纯对话轮/快照缺失→人话报错不改库（设计 §9-2
   字面执行）；status=running 拒绝。
3. **loop ✅**：中断安全点=每轮 LLM 前/每工具后/LLM 轮失败时；**LLM 轮
   已产出 toolCall 时该批仍整体执行**（应答不变量），执行中才观察到的
   中断→当前工具后停、剩余合成「未执行（用户中断）」tool 行（rc=1）；
   中断优先于错误（半截 assistant 不落库，status=interrupted，尾态可
   重放）；中断位进 res.interrupted（不冒充收口产物）；新 user 落库前
   三件套=折叠 undo 注记+续传注记（OCD runner 同语义）+revert_commit；
   上下文组装过滤 reverted/system（messagesFromRevert 同语义）；
   OCC_EV_RESET 清空收集器+stderr 通告。
4. **occ_llm 重试 ✅**：OCD §7.2 数值（2s 起步/封顶 10s/常规 10 次/超时
   3 次/抖动±10%）；408/429/409/5xx/传输错/流内坏块可分级重试，其余 4xx
   立即人话；两类独立计数封顶；RESET 语义按设计（消费方清 text/
   reasoning/calls/usage/finish）；旋钮族 OCC_LLM_RETRY_MAX/TIMEOUT_MAX/
   BASE_MS/CAP_MS（缺省即产品值，单测/演练毫秒级）；Retry-After 未接
   （诚实差异 §7-4）。
5. **occ.c ✅**：`occ undo --session <id> [--step N]`（缺省 1，非法值 rc2）、
   `occ redo --session <id>`、`occ retry --session <id>`（尾=user/tool 且
   状态在途→重放（避免连续 user——anthropic 角色交替硬约束）；尾=
   assistant/active→原消息+新尝试双记录）；SIGINT 环内安装/环外还原
   （首置旗标、二击 _exit(130)）；interrupted 退出码 130。
6. **tools mangle 修复 ✅**：'/'→'_' 碰撞缺陷（/tmp/a_b vs /tmp/a/b）
   改百分比编码单射（%25/%2f/%2e），unmangle 支持 undo 扫描；'.ABSENT'
   后缀与编码后的 '.' 不歧义；b1 旧快照不兼容（从未被消费，设计裁定）。
   **首见快照保留**（同消息多次 write/edit 不推进快照到中间态——recover
   重放 write 也依赖此）。
7. **单测三件 ✅**：§0 表（revert 87 / retry 43 / loop 50→90（+40 断言））。
8. **演练三脚本 ✅**：§0 表（recover/interrupt/retry，夹具全在
   /tmp/occ-b2-drills/，mock 明标非真网）。
9. **全量回归 ✅**：§0 表。

## 3. 恢复演练证据（验收 1）

```
$ make -j1 b2-drills            # 最终二进制上重跑
recover drill: FAIL=0 … ALL GREEN
  阶段 A（LLM 流式中 kill）：kill→running/user/msgs=1（无半条）
    → --recover rc=0 回复完整 → active/msgs=2/user=1
    → 对拍：assistant 文本+tokens 与不间断跑全等
  阶段 B（工具执行中 kill）：kill→running/assistant(带 toolCall)/pending=2
    → --recover rc=0（重放两枚 bash）→ a.txt/b.txt 存在
    → 对拍：cmp a.txt、cmp b.txt 逐字节一致；assistant 文本+toolcall
      (COUNT,SUM(rc))+status 与不间断跑全等；pending=0、user=1
interrupt drill: FAIL=0 … ALL GREEN        （15 断言，§5）
retry drill: FAIL=0 … ALL GREEN            （13 断言，§5）
```

## 4. undo 端到端真调用证据（验收 2；3 次调用）

```
turn1 (real, deepseek cloud)：write → undo_demo.txt = "V1"（3B）
turn2 (real)：edit V1→V2 → "V2"（3B）
occ undo #1 → [还原] /tmp/occ-b2-drills/real/wd/undo_demo.txt
              文件 cmp ref_v1 逐字节相等；hidden=4；stage 行=1
              被撤输入回填（headless 版输出被撤 user 原文）
occ undo #2 → [删除] 同文件（ABSENT 墓碑）；hidden 4→8；叠加边界走深
turn3 (real, 认知验证)：
  AI 回复（原样）：「1) 撤销的内容：只撤销了 1 步操作：把 4 条会话消息
  从上下文中移除，并把 …undo_demo.txt 回滚到这次改动之前的状态；没有
  快照的 bash 类改动有 0 处，未被回滚。2) …」——注记折叠进 user 文本
  生效（DB 断言：system 注记=0 已折叠删除、stage 行=0 即 commit、
  user=3、status=active）
台账：LLM 调用 3 次（≤4，预留 1 未用）；assistant 轮次=5（b1 口径如实列）
证据留档：/tmp/occ-b2-drills/real/（t1/t2/t3.out+err、undo1/2.out、
ref_v1/ref_v2、sessions.db、snapshots/）
CLI 边界：--step abc→rc2；缺 --session→rc2；无可撤→rc1 人话；无 stage
redo→rc1 人话（单前缀，非双写）
```

## 5. 中断重试证据（验收 3）

```
interrupt drill（mock，SIGINT 于 call_t1 的 sleep 中）：
  kill -INT → exit=130、stderr 含 interrupted
  status=interrupted、tail=tool、pending=0（应答不变量）
  a.txt=KILL-A（当前工具真执行完）、b.txt 不存在（安全点后停）
  toolcall 行：call_t1 rc=0 真跑 + call_t2 rc=1 结果含「未执行」（合成闭合）
  occ retry --session → mode=replay、回复完整、status=active、user 不重复
retry drill（mock 127.0.0.2，OCC_LLM_RETRY_* 毫秒级）：
  A 前 2×503 → 第 3 次成功：rc=0、attempts=3、stderr「重试：第 …」
  B 全 503、MAX=3：rc=1、attempts=3、stderr「HTTP 503: mock injected failure」
  C 全 408、TIMEOUT_MAX=2、MAX=99：rc=1、attempts=2（超时类独立封顶）
  D 全 401：rc=1、attempts=1（4xx 不重试，立即人话）
单测：test_retry 43 ok（分级 20 例含大小写/文案、参数族 8 例、退避 9 例、
旗标契约）；test_loop loop10-13（中断前置/重放/批中断/RESET 清垃圾）
```

## 6. 资产不回退证据（验收 4）

```
make clean all            RC=0，-Wall -Wextra -Werror 诊断 0
make test                 12 套 ALL GREEN：
  provider/openai_build/anthropic_build/sse_openai/sse_anthropic/
  catalog/registry（a1+a2）+ session 52 + tokens 14 + loop 90 + tools 80
  + revert 87 + retry 43 → "occ unit tests (a1+a2+a3+b1+b2): ALL GREEN"
OCC_VECTORS_DIR=…/occ ./tests/test_loop          → 94 ok（loop8 步限回归）
diff_run.py … → total {pass:62, fail:0}          （最终二进制复跑）
run_all.sh → SUMMARY: pass=59 fail=0 / ALL PASS（audit --check PASS）
make p-smoke → 10/10 ALL GREEN；make durable-drill → ALL GREEN
（以上均在最后一次 occ.c 修正后的最终二进制上复跑；run_all 不含 occ
 目标，其 M 文件为既有并行腿改动，本棒零触碰）
```

## 7. 诚实清单（失败/偏差/限制，全量）

1. **真调用两种口径**：按 occ -p 调用=3（任务书括注口径，≤4 达成，
   预留 1 未用）；按 LLM 请求轮次（b1 台账口径）=5——两 tool turn 各需
   「工具轮+收口轮」2 轮、认知 1 轮，是该验收形态的结构下限。
2. **认知验证的保留意见**：AI 对「撤销了什么」复述准确（验收达成），
   但对「文件存在与否」给出两难推断且倾向错误（「注记有快照说明此前
   已存在」）——因注记只写「回滚到改动前」未写具体落点（删除/还原值）。
   注记文本具体化（含每文件动作：删除 vs 还原为快照）列为遗留改进；
   本棒不烧第 4 次调用复验（如实说明：认知验证跑的是当前注记文本）。
3. **SIGINT 不打断在途 HTTP 请求**（http_client 无中断钩子）：安全点=
   当前 LLM 轮/工具完成后；重试退避 20ms 步进可打断；长流场景 Ctrl+C
   需等本轮流结束（OCD「当前轮完成后」语义的 headless 实现边界）。
   二击 SIGINT=_exit(130) 强退兜底。
4. **Retry-After 未接**（http_client 不透传响应头）——设计在案的诚实差异。
5. **供应商级错误（finish_reason=error）现按常规类重试**至多 10 次
   （最坏 ~84s）才终局报错——旧行为立即失败；属分级设计（类 1 含流内
   错）的代价，记录在案。
6. **重试期间 ERROR 事件暂存不转发**（否则消费方 llm_error 误置位把可
   重试失败当终局），终局才发一次；RESET 清收集器。**headless stdout
   已流出的字节不可收回**（TUI 才能整屏重置）——有意差异。
7. **bash 改动无快照**（b1 只对 write/edit 快照）→ undo 不回滚、计
   nskipped 如实列出，不谎称全量回滚；纯对话轮 undo 按设计拒绝（不改
   库）。写/编辑工具链之外的副作用（进程、网络）不在回滚面。
8. **undo 后 occ_msg_last 的尾态=system 注记**（注记可见待折叠）：
   recover/retry 按 role 正确分派（system→无进行中环→归位 active /
   retry→双记录重发）——单测与真调用实证；注记被折叠进下一条 user 后
   消失。
9. **沙箱 DAC（b1 §6-5 已知语义，非本棒回归）**：非 root occ 的沙箱内
   uid 无 DAC_OVERRIDE，775 目录拒写（首次演练实测「Permission denied」）
   ——演练夹具 workdir chmod 777 承接；产品语义未改。
10. **kill 中途 bash 的沙箱区泄漏**：孤儿 `aik-sandbox run` 进程随 sleep
    自行结束，zone 未 destroy（occ+8hex 随机名不冲突，新跑自建新区）；
    演练未做系统性回收——如实注明（设计允许「尽力清理」）。
11. **msg_read API 微调**：0 行返回非 NULL 空数组（原「空=错」使
    compose_user_text 在首条 user 前查注记、空会话 undo 判定无法区分
    空与真错——首跑全挂+段错误抓出）。occ_msg_last 对空会话由 -1 变 0
    （语义更正确），全部调用方与单测核过。
12. **演练期修复的实现缺陷（全在测试期抓出，已修）**：①revert.c 对
    aik_json_str 悬垂指针（free 后用→跳过项误计）；②occ_revert_commit
    未初始化 terr 被当字符串打印（段错误）；③mock TOOL_SSE 括号缺失
    （JSON 坏块）；④mock 监听/连接地址不一致；⑤undo/redo 错误双前缀。
13. **occ.c CLI 修正后的复跑**：occ.c 末次修正（错误输出单前缀+retry
    错误分级）后，单测/p-smoke/durable/b2-drills/diff 全部在最终二进制
    上复跑全绿；run_all 不构建 occ 目标（复跑确认 59/59）。
14. **mangle b1→b2 不兼容**：b1 的 '/'→'_' 快照与新百分比编码不通用
    （b1 快照从未被消费，无兼容负担——设计裁定在案）。
15. **并行腿 M 文件**：tools.json（b1 occ_tools 段）/audit_capabilities.
    py/cloud/http/aistreamd.conf 为 b1/既有改动，本棒零触碰、未 commit；
    occ_tui/（c1）零触碰。

## 8. 遗留移交

1. **注记文本具体化**（§7-2）：undo 注记列出每文件动作结果
   （「删除（改动前不存在）」/「还原为 N 字节快照」），并把该落点
   写进认知可判的措辞——需真调用复验（预算另批）。
2. **c 棒（TUI）**：/undo /redo /retry 交互层——数据面 API 已备
   （occ_undo/occ_redo/occ_revert_commit/occ_msg_* 直接可链）；
   中断键位接 occ_interrupt_flag 同款语义（Esc 安全点）。
3. **e 棒**：tools.json 换代账目照 b1 §5（主表 230 不动本棒未触碰）。
4. **b1 遗留顺延**：并行工具调用旗标（req.parallel_tool_calls）与
   OutputLimit 续跑真端点实测；多进程并发写库压测；多 provider direct
   地址配置化。
5. **Retry-After**：依赖 cloud/http 响应头透传（跨层，非本棒文件集）。
6. **演练沙箱区回收**：interrupt/recover 演练后对孤儿 zone 的系统性
   `aik-sandbox destroy`（需要时）。

## 9. 复核指引（主会话亲验用）

```sh
# L1（均 flock 串行）：
flock /tmp/aik-build.lock make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 clean all  # RC=0 诊断 0
make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 test            # 12 套 ALL GREEN
OCC_VECTORS_DIR=~/aikernel-longterm/parity/vectors/occ \
    ~/aikernel-repo-alpha11/agent/ai/occ/tests/test_loop          # 94 ok
cd ~/aikernel-repo-alpha11/agent/ai/occ && make -j1 p-smoke && make -j1 durable-drill
cd ~/aikernel-repo-alpha11/agent/ai/occ && make -j1 b2-drills    # 三演练 ALL GREEN
cd ~/aikernel-longterm/parity/vectors/occ && python3 diff_run.py . \
    ~/aikernel-repo-alpha11/agent/ai/occ                          # 62/62
cd ~/aikernel-repo-alpha11/agent/ai/tests && flock /tmp/aik-build.lock bash run_all.sh  # 59/59
# ★真调用 undo 端到端（3 次调用，会新建 /tmp/occ-b2-drills/real/）：
bash ~/aikernel-repo-alpha11/agent/ai/occ/tests/undo_real_drill.sh
# 证据（本棒留档）：
#   /tmp/occ-b2-drills/real/{t1,t2,t3}.{out,err}、undo{1,2}.out、
#   ref_v1/ref_v2、sessions.db、snapshots/、trace/
# 真环落库抽查：
python3 -c "import sqlite3;db=sqlite3.connect('/tmp/occ-b2-drills/real/sessions.db');\
[print(r) for r in db.execute('SELECT role,reverted,substr(content_json,1,60) FROM occ_message ORDER BY rowid')]"
# 边界（不触网）：
OCC_DB=/tmp/occ-b2-drills/real/sessions.db <occ> undo --step abc   # rc=2
# 越界核查：
cd ~/aikernel-repo-alpha11 && git status --short | grep -E "occ_tui|tools.json"  # 仅既有 M，无新触碰
git log --oneline -1                                                # 仍 62ba75f（无 commit）
```


<!-- ======== SECTION 8/12 | T9C1-REPORT.md | verbatim ======== -->

# T9C1 报告 — occ_tui 自研 C 终端库（occ TUI 第一棒）

> 任务：occ TUI 第一棒——零第三方依赖的自研 C 终端库 `agent/ai/occ/occ_tui/`。
> 规格=OPENCODE-PLAN.md §4.1/§4.2（终端库）+ T9-OCD-SPEC.md §1/§2（布局与
> 键位，本棒是其底层原语，视图层归 c2）+ T9-LOG.md（教训）。
> 红线兑现：能力真实（伪终端真跑、golden 真字节）；诚实（wcwidth 简化范围
> 如实标注）；不越界（视图/聊天渲染/主题加载不做——归 c2/c3）；不 git
> commit；未改 occ/ 任何既有文件、未碰 occ/ 顶层 Makefile（与 b2 棒互斥）。
> 文件行号均以宿主 staging `_t9c1_stage/occ_tui/`（与 L1 逐字节同步，唯一
> 例外见 §7-遗留1）为准。

## 1. 交付清单

L1 落点：`~/aikernel-repo-alpha11/agent/ai/occ/occ_tui/`（宿主 staging：
`C:\Users\〈账号〉\Desktop\AIKernel_rescue\work\refactor\_t9c1_stage\occ_tui\`）。

| 文件 | 行数 | 职责 |
|---|---:|---|
| `tui_core.h` | 232 | 颜色/样式、SGR、cell/screen、sink/renderer、scrollback、theme 槽、term 模式管理 API |
| `tui_core.c` | 951 | SGR 最小切换生成器、cell 缓冲写入（双宽/组合符/截断/撕裂修复）、脏行 flush、滚动环、模式进出与信号双保险 |
| `tui_utf8.h` | 57 | 解码/编码/wcwidth/组合符判定 API |
| `tui_utf8.c` | 207 | 严格 UTF-8 解码（非法→U+FFFD）、简化 East Asian 宽表+组合表（诚实注释在头注） |
| `tui_input.h` | 158 | `tui_key`/`tui_mod`/`tui_event` 枚举、状态机结构、feed/tick/next、keystr、kitty 辅助 |
| `tui_input.c` | 825 | 字节流→事件状态机（GROUND/ESC/CSI/SS3/STR/PASTE/MOUSE）、Esc 超时、kitty CSI-u、bracketed paste |
| `tui_frame.h` | 49 | 30fps 节流器、SIGWINCH flag API、resize 检查 |
| `tui_frame.c` | 72 | 假时钟可注入节流、`volatile sig_atomic_t` winch flag、TIOCGWINSZ 消费 |
| `Makefile` | 47 | 独立构建（`-Wall -Wextra -Werror -std=c11 -O2 -g -MMD -MP -D_DEFAULT_SOURCE`），`make test` 一键全绿 |
| `tests/test_utf8.c` | 178 | UTF-8 宽度矩阵/解码边界 |
| `tests/test_render.c` | 469 | SGR golden、屏结构、脏行字节级 golden、span diff、scrollback、theme |
| `tests/test_input.c` | 731 | 输入 fixture 回放（CSI/SS3/kitty/paste/Esc 超时/溢出/keystr） |
| `tests/test_frame.c` | 95 | 节流边界、winch flag、check_resize |
| `tests/test_pty.c` | 507* | pty 集成：进/退序列字节对拍、SIGTERM 恢复、非 tty rc=2、真实 SIGWINCH、atexit、get_size |
| **合计** | **4578** | （\*宿主副本为台架修复前行数；L1 权威版含 §3-2 修复，见遗留1） |
| `probe_winch.c` | 111 | 一次性诊断探针（SIGWINCH 投递路径定位用），**不入 Makefile**，可删 |

无任何第三方依赖：只用 libc（termios/ioctl/signal/poll/POSIX pty 三件套
posix_openpt/grantpt/unlockpt/ptsname——避免 -lutil）。

## 2. 规格落实对照（PLAN §4.1 + 任务规格八点 → file:line）

| # | 规格项 | 落点（file:line） |
|---|---|---|
| 1 | alternate screen 进/退 | 进 `tui_core.c:862-936`（ENTER_SEQ `tui_core.c:867`=`ESC[?1049h ESC[0m ESC[2J ESC[H ESC[?25l ESC[?2004h ESC[?u`）；退 `tui_core.c:814-826`（LEAVE_SEQ `tui_core.c:816`=`ESC[?2004l ESC[?25h ESC[0m ESC[?1049l`），幂等（`entered` 门） |
| 2 | raw 模式（关 ECHO/ICANON，ISIG 取舍在案） | `tui_core.c:884-896`（tcgetattr 保存→`~OPOST`、`~(ECHO\|ECHONL\|ICANON\|ISIG\|IEXTEN)`→TCSAFLUSH）；**ISIG 关闭理由**：OCD 键位要求 ctrl+c 分「退出/清空」、ctrl+d/z/j 以字节到达解析器，文件头注 `tui_core.c:6-11` |
| 3 | 恢复双保险：atexit + SIGINT/SIGTERM/SIGHUP | 信号处理器 `tui_sig_fatal tui_core.c:835-852`（leave→SIG_DFL→re-raise）；atexit `tui_core.c:856-860` + 注册 `tui_core.c:924-926`；sigaction 安装 `tui_core.c:905-913`、还原 `tui_core.c:823-825` |
| 4 | 光标隐藏/恢复 | ENTER/LEAVE 序列内含 `ESC[?25l/h`；显式 API `tui_term_hide/show_cursor tui_core.c:794-802` |
| 5 | 无 TTY 降级：拒绝全屏、人话报错、rc=2 | `tui_core.c:874-879`（isatty 失败→stderr 中文报错含 "TTY"/"occ_tui"，返回 2，不动任何状态） |
| 6 | cell 缓冲（双宽占位） | `tui_cell tui_core.h:72-77`（utf8[16]+width：1=窄 2=宽基 0=续格）；写入 `tui_screen_put tui_core.c:318-397`（组合符合并、撕裂修复、cell 边界截断、控制符跳过、非法→U+FFFD） |
| 7 | 脏行增量重绘 + 最小 SGR 切换 | front/back 双缓冲 `tui_core.h:122-129`；`tui_renderer_flush tui_core.c:494-583`（逐行 diff→仅重画变化行→CUP→SGR 过渡 `tui_core.c:552`）；SGR 生成器 `tui_sgr_transition tui_core.c:105-166`（只发变化参数，需清样式才 `ESC[0`） |
| 8 | 30fps 帧节流（opencode 60→occ 30，有意差异在案） | `TUI_FRAME_MS=33 tui_frame.h:19`；`tui_frame_due tui_frame.c:23-28`、`mark/wait_ms tui_frame.c:30-43`；时钟可注入（单测假时钟）；差异记录=PLAN §4.1 原文 + 本报告 §5-2 |
| 9 | 滚动视口原语（scrollback 环+viewport+follow-latest） | 结构 `tui_core.h:155-167`；实现 `tui_core.c:585-725`（push 挤旧+dropped 计数、scroll 钳位、follow 恢复、jump_latest、view_index 越界 -1 留白） |
| 10 | UTF-8 完整解码，非法→替换符不崩 | `tui_utf8_decode tui_utf8.c:36-`（严格：overlong/代理/>10FFFF→INVALID，截断→NEEDMORE）；`tui_utf8_seqlen tui_utf8.c:19-33`；替换符 `TUI_REPLACEMENT 0xFFFD` |
| 11 | 双宽表（简化 East Asian，诚实标注） | `wide_tbl tui_utf8.c:144`、`comb_tbl tui_utf8.c:129`、`tui_wcwidth tui_utf8.c:189-200`；**简化范围与不承诺逐点一致的声明：`tui_utf8.c:5-18`**（详见本报告 §4） |
| 12 | 组合符策略（零宽跟随前一 grapheme） | 判定 `tui_is_combining tui_utf8.c:206`；落位=同 put/跨 put 附着前一 cell（每 cell 上限 3，超出丢弃），行首孤立零宽丢弃——`tui_screen_put tui_core.c:318` 内实现，注释 `tui_core.h:97-107` |
| 13 | cell 边界截断（绝不撕半个汉字） | `tui_screen_put`：剩余列放不下双宽→停止不写；写入续格→先拆左邻宽基为窄空格（`tui_core.c:318-397`，测试 `put-trunc-stop-10cols`/`put-wide-last-col-refused`/`put-on-cont-left-cleared`） |
| 14 | SGR 生成器：256 色+default、样式位 | `tui_color/tui_attr tui_core.h:37-55`（`TUI_ST_BOLD/DIM/ITALIC/UNDERLINE`）；`tui_sgr_transition tui_core.c:105`（golden：`ESC[1;38;5;1m`、`ESC[0m`、`ESC[1;2;3;4m`…） |
| 15 | 调色板结构（theme=数据加载归 c3） | 槽枚举+结构 `tui_core.h:182-196`（FG/BG/MUTED/ACCENT/BORDER/ERROR/OK/WARN/USER_BG/ASSISTANT_BG）；`tui_theme_default tui_core.c:730`（内置 256 色默认，非文件加载） |
| 16 | 输入：可打印字符（UTF-8 装配） | `u8_start/append tui_input.c:133-163`（跨 feed 半截保留、慢速半截超时→FFFD `tui_input.c:166`） |
| 17 | 控制键与 Ctrl+A..Z | `ground_byte tui_input.c:180-240`（0x0d→return、0x09→tab、0x7f→backspace、0x01-0x1a→CHAR+CTRL、0x1c-0x1f→ctrl+\\ ] ^ _、0x00→ctrl+space） |
| 18 | 方向/Home/End/PgUp/PgDn/Delete/Insert/F1-F12 | CSI `tui_input.c:404-431`、SS3 `tui_input.c:567-602`、`~` 形式（2~delete/5~pageup/6~pagedown/1~home/4~end/3~delete/15~f5…17~f6/18~f7/19~f8/20~f9/21~f10/23~f11/24~f12）、backtab `CSI Z` |
| 19 | ESC 状态机 + 孤立 Esc 超时 ~25ms 可配 | 状态 `tui_input.h:73-81`（GROUND/ESC/CSI/SS3/STR/STR_ESC/PASTE/MOUSE）；分派 `handle_byte tui_input.c:491-642`；超时默认 25 `tui_input.c:30`、可配 `tui_input.c:33-35`（0 回退 25）、结算 `tui_input_tick`/`esc_deadline tui_input.c:94-108`；Alt+key=ESC 前缀；双 Esc 立即发第一个 |
| 20 | kitty 协议探测→优雅降级 | 进全屏发查询 `ESC[?u`（ENTER_SEQ `tui_core.c:867`）；回复解析 `tui_input.c:380-388`→`TUI_EV_KITTY_FLAGS` 事件；CSI-u 键形式 `CSI cp;mods u`（`tui_input.c:424-428`）与 `CSI 27;mod;cp ~`（`tui_input.c:442-446`）与 legacy 并行解析；无回复→只走 legacy（CSI/SS3/Esc 超时），不硬依赖 |
| 21 | bracketed paste | 开 `CSI 200~`（`tui_input.c:433-436`→PASTE 态）；终止符 `\x1b[201~` 字节级前缀缓冲匹配、可跨 feed（`paste_byte tui_input.c:258-287`）；内容按 CHAR+paste=1 回放，控制字节当字面量（`paste_content_byte tui_input.c:241-256`） |
| 22 | 鼠标留 API（本棒不做） | `tui_mouse_enable tui_core.c:806-812` 返回 `TUI_ERR_UNSUPPORTED`；解析器吞传统 X10 3 字节与 SGR CSI 不产事件（`tui_input.c:630-638`） |
| 23 | resize：SIGWINCH→只置 flag（零嵌套信号安全问题） | 处理器仅写 `volatile sig_atomic_t g_winch tui_frame.c:45-58`；消费 `tui_frame_check_resize tui_frame.c:60-71`（flag→TIOCGWINSZ→1/0/-1）；handler 注册 `tui_core.c:915-919` |
| 24 | golden 测试五件套 | 见 §3（宽度矩阵/脏行 diff/输入回放/resize flag/退出恢复 pty 字节对拍） |

## 3. 测试矩阵与计数

### 3-1 全绿计数（`flock /tmp/aik-build.lock make -C agent/ai/occ/occ_tui test`）

| 套件 | 断言数 | 覆盖 |
|---|---:|---|
| `test_utf8` | **61 ok, 0 fail** | 宽度矩阵（ASCII=1、CJK/假名/谚文/全角=2、emoji 主区块=2、半角片假名=1、组合/控制=0）；解码边界（截断/overlong/代理/>10FFFF/孤立续字节）；编码回环；seqlen；is_combining |
| `test_render` | **91 ok, 0 fail** | SGR golden 字节（含 `ESC[1;38;5;1m`、`ESC[0;38;5;1m`=11B、`ESC[1;2;3;4m`）；屏结构（双宽占位/截断不撕字/撕裂修复/组合符附着/控制跳过/非法→FFFD）；脏行 flush golden（`ESC[1;1HHi`、SGR 三段行、`ESC[3;6HESC[39m!`、clear/resize=`ESC[0mESC[2JESC[H`）；span diff；scrollback 视口语义；theme 默认 |
| `test_input` | **181 ok, 0 fail** | fixture 回放：纯文本/UTF-8 跨 feed/非法→FFFD；控制键矩阵；Esc 超时 25→15→+25 触发、超时后字节、Alt+键、Alt+UTF-8、双 Esc；CSI 箭头+修饰（`1;16C`=四修饰全开）、`~` 键、F 键 CSI/SS3、`CSI Z`；kitty CSI-u（`233;4u`=é shift+alt）、`27;5;97~`、探测回复 `CSI ? 5 u`、push=`ESC[>1u`(5B)/pop=`ESC[<u`；bracketed paste 全程/跨 feed/UTF-8/假前缀回放/换行字面量；OSC/DCS/SGR 鼠标/X10 鼠标/焦点/DEC 私有吞没；队列溢出 600→cap 512 丢 88；keystr 长度表（ctrl+shift+x=12、ctrl+alt+z=10、全修饰=22、alt+up=6、ctrl+home=9、pageup=6、pagedown=8、paste-end=9）；超时配置 0→25 回退 |
| `test_frame` | **23 ok, 0 fail** | 节流边界（首发 due、+32 不 due、+33 due、wait_ms 提示、set_interval(50)、0→回退 33）；winch flag set/take 幂等；check_resize 无 flag=0、坏 fd=-1 且 flag 已消费 |
| `test_pty` | **28 ok, 0 fail** | ①正常进出：ENTER+MARK+LEAVE+RESTORED **逐字节对拍** + 子进程内断言 ICANON/ECHO 关→开 + leave 幂等；②SIGTERM：LEAVE 字节可见且 WTERMSIG==SIGTERM；③非 tty：rc=2、stdout 零字节、stderr 含 "TTY"/"occ_tui"；④真实 SIGWINCH：TIOCSWINSZ→flag→`SZ30x100` 字节对拍；⑤atexit：exit(0) 路径 LEAVE 字节可见；⑥get_size：40x120、0→24x80 兜底、坏 fd -1 |
| **合计** | **384 ok, 0 fail** | `occ_tui tests: ALL GREEN` |

### 3-2 winch 三连败的根因与修法（**台架修复，非产品缺陷**）

- **现象**：`winch-got-mark`/`winch-child-exit0`/`winch-bytes` 三败，子进程 rc=17（3s 等 flag 超时）。
- **根因（主会话 strace 定位）**：测试台架 `read_until_need` 复用了 `read_until_eof` 的合同——必须读到 **EOF**（=子进程退出）才返回，既没先检查 `have>=need` 就提前返回，也不自带超时预算。父进程于是阻塞到子进程 3 秒等 flag 超时退出、master 关闭之后才醒，把「读 MARK」误判为失败，继而 kill/字节断言瀑布三连败。
- **修法（主会话完成）**：`read_until_need` 改为自带 poll 循环 + 单调时钟总预算，**凑够 need 字节即返回**，不等 EOF。
- **产品侧无改动**：`tui_term_enter/leave`、SIGWINCH flag、`tui_frame_check_resize`、ENTER/LEAVE 黄金字节均未变；修复后 `test_pty 28 ok/0 fail`，信号恢复（SIGTERM/atexit）与进/退字节对拍在修复前就已通过——失败面仅在读辅助函数的合同。

### 3-3 两证据：occ 既有套件零回归（只跑不改）

1. `LC_ALL=C flock /tmp/aik-build.lock make -C agent/ai/occ test` → **occ 核心 a1-b1 ALL GREEN（11 套）**（本棒未改 occ/ 任何既有文件与顶层 Makefile）。
2. `python3 ~/aikernel-longterm/parity/vectors/occ/diff_run.py .` → **62/62 向量通过**。

## 4. wcwidth 表简化范围（诚实标注）

声明原文在 `tui_utf8.c:5-18`（`tui_utf8.h:43-44` 复述），要点：

- **宽(2) 简化区间**：CJK 统一表意 4E00-9FFF、扩展A 3400-4DBF、兼容 F900-FAFF、扩展B+ 20000-3FFFD、假名 3040-30FF、谚文音节 AC00-D7A3、谚文 Jamo 1100-115F、全角形式 FF01-FF60/FFE0-FFE6、CJK 符号标点 2E80-303E 内宽段、emoji 主区块（1F300-1F64F、1F680-1F6FF、1F900-1F9FF、1FA00-1FAFF 等）。
- **零宽(0)**：C0/C1 控制、常用组合附加符块（0300-036F、0483-0489、0591-05BD、0610-061A、064B-065F、0900-0903、093A-094D、1AB0-1AFF、1DC0-1DFF、20D0-20F0、FE00-FE0F 变体选择符、FE20-FE2F 等）、零宽空格/方向标记（200B-200F、2028-202E、2060-206F）、U+FEFF。
- **不承诺与 glibc wcwidth 全表逐点一致**：emoji 变体选择符序列、East Asian Ambiguous（U+00B1、U+2010-201F 等）一律按 1；罕见组合符块可能漏收——**漏收按 1 不按 0（宁可宽一格不撕行）**。
- 测试矩阵（test_utf8 61 断言）只对本表负责，覆盖中/英/日/emoji/非法/组合六类。

## 5. 实现取舍记录

1. **ISIG 关闭（真 raw）**：OCD 键位表 ctrl+c 语义分裂（输入框空=退出/有字=清空）、ctrl+d/ctrl+z/ctrl+j 均需以字节到达解析器；保留 ISIG 会把这些键变成信号，c2 拿不到事件。代价：进程内不再产生 SIGINT；外部 `kill -INT` 仍送达，由 `tui_sig_fatal` 恢复终端后 re-raise，退出码语义不变。处理器内 tcsetattr 非严格 async-signal-safe——nano/vim/mc 同款业界惯例，接受并写明。
2. **30fps vs opencode 60fps**：有意差异，PLAN §4.1 原文在案（编码智能体不需要 60）；`TUI_FRAME_MS=33`，时钟可注入便于测试。
3. **kitty 探测=尽力协商，非硬依赖**：进全屏发 `CSI ? u`；收到 `CSI ? <flags> u`→发 KITTY_FLAGS 事件并按 CSI-u 解析增强键；无回复/超时→终端只发 legacy 序列，状态机照常工作（CSI/SS3 并行解析路径）。push/pop（`ESC[>flags u`/`ESC[<u`）供 c2 决定是否启用增强。
4. **bracketed paste 终止符字节级匹配**：`\x1b[201~` 前缀缓冲跨 feed 匹配，内容中出现的假前缀（如内容恰以 `\x1b[201` 开头但后续不匹配）按字面量回放，不误终结；paste 内控制字节不 remap（Ctrl+V 粘贴语义，对齐 keybind.ts prompt.paste）。
5. **孤立 Esc 超时 25ms**：双用途——既是 kitty 探测的容忍窗口，也是裸 Esc 键的判定窗；半截 CSI/SS3/STR 超时静默丢弃（多为终端回复），只有 GROUND+ESC 态超时才成 Escape 键；双 Esc 立即发第一个（OCD Esc 层叠/双击中断的底层）。
6. **鼠标**：本棒只留 API（`tui_mouse_enable`→UNSUPPORTED）；解析器对传统 X10（`CSI M`+3 原始字节）与 SGR 鼠标 CSI 做吞没，保证不把鼠标报告误判成键——c2/c3 后续接。
7. **行末不发换行**：flush 用 CUP 定位而非 `\n`，避免最后一列 pending-wrap 歧义（双宽字落最后一列直接拒绝）。
8. **组合符每 cell 上限 3**：超出丢弃（防 utf8[16] 溢出），行首孤立零宽丢弃。

## 6. c2/c3 对接面（展开自 PROGRESS 对接面节）

### 6-1 事件枚举（tui_input.h，c2 直接消费）

- `tui_event{type, key, ch, mods, paste}`（`tui_input.h:62-68`）：`type`∈`TUI_EV_KEY/PASTE_START/PASTE_END/KITTY_FLAGS`（`tui_input.h:31-36`）。
- `tui_key`（`tui_input.h:41-53`）：`CHAR/RETURN/TAB/BACKSPACE/ESCAPE/UP/DOWN/LEFT/RIGHT/HOME/END/PAGEUP/PAGEDOWN/DELETE/INSERT/F1..F12`——非打印键独立枚举。
- `tui_mod`（`tui_input.h:57-60`）：`TUI_MOD_SHIFT=1 / ALT=2 / CTRL=4 / SUPER=8` 位或。
- **可打印与修饰统一走 CHAR+mods**：Ctrl+A..Z=`CHAR('a'..'z')+CTRL`，Alt+é=`CHAR('é')+ALT`，0x00=`CHAR(' ')+CTRL`（ctrl+space）——c2 拼 keybind 字符串时与 OCD 表逐键对齐（T9-OCD-SPEC §2.2/2.3，如 `ctrl+c`、`shift+return`、`alt+end`、`ctrl+shift+t`）。
- **规范字符串**：`tui_event_keystr`（`tui_input.c:721-`）产出 keybind 规范名，前缀固定序 `ctrl+`→`alt+`→`super+`→`shift+`，键名 `tui_key_name`（`tui_input.c:684-`）=`return/escape/pageup/pagedown/up/f5...`——正是 keymap.tsx 别名归一的目标形（`enter→return`、`esc→escape`、`pgup→pageup`、`pgdn→pagedown`）；非键事件返回 `paste-start/paste-end/kitty-flags`。
- **驱动合同（c2 主循环）**：
  ```c
  tui_input_feed(&in, buf, n, now_ms);      /* 字节→事件队列 */
  tui_input_tick(&in, now_ms);              /* 结算孤立 Esc/半截序列 */
  while (tui_input_next(&in, &ev)) { ... }  /* 消费；超时用 esc_deadline 定 poll 超时 */
  ```
  `tui_input_feed tui_input.c:644`、`tick/next tui_input.c:79-91`、`esc_deadline tui_input.c:94`；队列环 `TUI_INPUT_QMAX=512`（溢出丢最旧，有计数）。
- kitty：`tui_kitty_push_seq/pop_seq tui_input.h:150-153`（进屏后是否启用由 c2 依 `KITTY_FLAGS` 事件裁决）。

### 6-2 渲染 API（tui_core，c2 画、库出字节）

- `tui_renderer_create(rows, cols, sink)`（`tui_core.h:131`）；`tui_renderer_front()` 取绘制面，c2 写 `tui_screen_puts/put`（`tui_core.h:107-110`）→ `tui_renderer_flush(r, cur_row, cur_col)`（`tui_core.c:494`）增量出字节到 sink（fd sink：`tui_sink_init_fd tui_core.h:119`）。
- `tui_renderer_resize/clear`（`tui_core.c:477-492`）：重建几何/下一帧发 `ESC[0m ESC[2J ESC[H`。
- SGR：`tui_attr{fg,bg,style}` + `tui_color_idx(0-255)/tui_color_default()`；样式位 `TUI_ST_BOLD/DIM/ITALIC/UNDERLINE`。
- 写入规则（c2 需知）：宽字占 2 cell；截断在 cell 边界；组合符自动附着前一 cell；`\n` 等控制符被跳过（**分行归 c2**）。

### 6-3 视口原语（OCD「Jump to latest」「尾 40 挂载/60 回填」的底层）

`tui_scrollback`（`tui_core.h:160-180`）：`push`（环挤旧+`dropped` 绝对偏移）、`scroll(+上/-下, 钳位)`、`jump_latest`、`at_bottom`（follow-latest 位）、`view_index(i)`（视口第 i 行绝对号，无内容 -1→留白）、`line(abs)`、`top/count/dropped`。c2 用 `view_rows=视口高`（OCD 尾 40 行），回填从 `dropped` 边界起。

### 6-4 帧与 resize

- 30fps 门：`tui_frame_due(f, now_ms)` + `mark/wait_ms`（`tui_frame.c:23-43`），`set_interval` 可调。
- resize：SIGWINCH→`tui_frame_winch_take()`（`tui_frame.c:53`）或一步 `tui_frame_check_resize(fd,&rows,&cols)`（`tui_frame.c:60`，返回 1=新尺寸/0=无/-1=ioctl 失败）→ c2 调 `tui_renderer_resize` 重绘。**信号处理器只置 flag，c2 不得在 handler 里做任何事**。

### 6-5 模式管理（c2/c3 共用）

`tui_term_init/enter/leave/is_entered/get_size/write/hide_cursor/show_cursor`（`tui_core.h:207-224`）；`enter` 已含 isatty rc=2、raw、alt screen、清屏、光标隐藏、bracketed paste 开、kitty 查询、双保险注册——**c2 只需 enter/leave 配对，异常路径库自恢复**。`tui_mouse_enable` 现为桩。

## 7. 遗留

1. **宿主 staging 副本滞后**：`_t9c1_stage/occ_tui/tests/test_pty.c`（507 行）为主会话修复 `read_until_need` 之前的版本；**L1 权威版已修复且 28/28 全绿**。如需宿主-L1 逐字节一致，收尾时从 L1 回拉一次（本棒按指令未再动 L1 代码）。
2. **`probe_winch.c`**：SIGWINCH 投递路径诊断探针，不入 Makefile、不参与构建，可删（保留在 staging 供追溯）。
3. **kitty 增强未在真实 kitty 终端联测**：协议解析有 181 断言的 fixture 回放兜底，但 push/探测在真实 kitty/alacritty/iTerm2 上的手工联测归 c2 集成时做。
4. **鼠标实现**：API 已留（`tui_mouse_enable`→UNSUPPORTED），真解析+事件产出生 c2/c3。
5. **theme 文件加载**：本棒只有结构+内置默认（`tui_theme_default`），数据文件加载归 c3。
6. **视图层**：markdown 流式、消息行、标签侧栏、输入框、leader 2s 序列等全部归 c2（本棒只提供事件/渲染/视口/帧原语）。
7. **wcwidth 表**：简化区间表，不与 glibc 逐点一致（§4）；若后续 c2 遇到真实宽度错配（如 emoji ZWJ 序列），按「宁可宽一格」策略评估扩表。

---

**验收回执**：`flock … make -C agent/ai/occ/occ_tui test` → 384 ok/0 fail（五套 ALL GREEN）；occ 零回归两证据（11 套 ALL GREEN + 差分 62/62）；pty 进/退序列与 SIGTERM/atexit 恢复均为真字节对拍。能力真实、范围诚实、未越界。

---

## 主会话验收签核（2026-11-07）

- 测试亲跑复核：test_pty 28/0（修复后）、occ_tui 五套 ALL GREEN（384 ok）、
  occ 核心 a1-b1 ALL GREEN、差分 62/62 —— 全部主会话实跑，非收自报。
- §6-1 staging 漂移项**已消解**：修复版 test_pty.c（含 read_until_need
  新实现）已从 L1 回拉覆盖 `_t9c1_stage/occ_tui/tests/test_pty.c`。
- 结论：**T9c1 验收通过**（生产代码零改动，唯一修复在测试台架，根因与
  修法 strace 证据在案）。


<!-- ======== SECTION 9/12 | T9C2-REPORT.md | verbatim ======== -->

# T9C2-REPORT — occ 交互式主界面（TUI 第二棒）

> 任务：occ 从 headless 变成全屏聊天体验。方案 = OPENCODE-PLAN.md §4.2
> （视图清单，T9-OCD-SPEC 实测修正版）+ T9C1-REPORT §6「c2/c3 对接面」
> + T9-OCD-SPEC §1 布局 + T9-LOG 教训。
> 台账（设计裁定 12 条 + 执行记录）：T9C2-PROGRESS.md。

## 1. 交付物

| 文件 | 性质 |
|---|---|
| `occ_tui/tui_theme.h` | 新增：256 色默认调色板常量 + braille spinner（编译期常量，非数据文件——主题文件加载归 c3） |
| `occ_tui/tui_chat.h/.c` | 新增：转写区双段结构 + markdown-lite 渲染 |
| `occ_tui/tui_inputbox.h/.c` | 新增：多行输入框（编辑/历史/Tab 补全/粘贴归一） |
| `occ_tui/tui_sidebar.h/.c` | 新增：会话侧栏最小版（22 列固定） |
| `occ_tui/tui_view.h/.c` | 新增：视图框架（布局+事件队列+30fps 主循环） |
| `occ_tui/tests/test_chat.c` | 新增：转写区单测 25 断言 |
| `occ_tui/tests/test_inputbox.c` | 新增：输入框单测 32 断言 |
| `occ_tui/tests/test_view_pty.c` | 新增：pty 集成 14 断言 |
| `occ.c` | 交互入口（+453 行；headless 路径零改动） |
| `occ_core/occ_loop.h` / `loop.c` | 输出 sink 抽象（T9c2 前置，双路合同） |
| `tests/test_sink.c` | sink 双路对拍 15 断言 |
| `Makefile` ×2 | occ 链入 8 个 TUI 对象；occ_tui 挂新测试 |

## 2. 规格八点逐条落实

1. **交互入口**：`occ`（无参）+ `isatty(0)&&isatty(1)` → 全屏 TUI；
   非 tty → `occ: 交互模式需要 TTY…` 人话报错 rc=2、stdout 零字节
   （实测）。既有子命令（-p/--session/sessions/--recover/undo/redo/
   retry/-h）零改动。**TUI 不回放历史**：每进屏转写从空开始，首条
   提交建新会话，侧栏过往会话只读（裁定 12）。
2. **输出 sink 抽象**：`occ_loop_opts.sink`；`sink.fn==NULL` 走缺省
   file sink（headless 逐字节不变），非空 → 一律回调（防 alt-screen
   污染）。test_sink 同 fixture 双路对拍：正常流 TEXT 逐字节相等、
   RESET 流 A 路 stderr 字节合同/B 路 stderr 零字节。
3. **聊天视图**：双段结构——定稿消息推 c1 `tui_scrollback`
   （follow-latest/PgUp 视口/dropped 回填 = OCD 尾 40/60 的 C 等价），
   live 块每帧重渲钉底。markdown-lite：围栏状态机+行级 naive 语法色
   （40+ 关键字词表）、行内 code/bold、列表 →•、引用 dim 斜体、
   标题 accent、空格回绕 CJK 硬断。assistant 尾行
   `OCC · model · 时长 · tok/s`（tokens.c 账本）。工具行
   `✓/✗/spinner + name + summary`。推理折叠单行
   `✻ thinking… (N chars)`。
4. **输入框**：c1 tui_input 事件驱动多行编辑；↑↓ 历史（光标在
   首/末行才翻，编辑即脱离）；Enter 提交 / shift+ctrl+alt+return 与
   ctrl+j 换行；Tab 补全 14 指令常量表；bracketed paste 原样入缓冲
   （\r\n 归一、C0 控制丢）。元数据行 `occ · model · 12.3k/200k (N%)`
   （70 黄 / 90 红）；状态行运行中 `spinner + esc interrupt`、
   空闲 `cwd:branch`（branch=cwd 末段，不接 git）。
5. **侧栏最小版**：固定 22 列、宽 <60 隐藏、当前会话反白、id 截
   8 位、底部 `tokens · pct%`。**取舍**：宽度拖拽/Pinned/服务端
   搜索归 c3；`/sessions` 同时以 notice 打进转写区（窄屏可用）。
6. **中断**：运行中裸 Esc → `occ_interrupt_flag=1` +
   `pthread_kill(worker, SIGINT)`（sa_flags=0 → 阻塞读 EINTR，复用
   b2 通路）；进屏后 SIGINT 覆盖为仅置旗标处理器，退屏自动恢复。
   **取舍**：OCD 双击 Esc 5s 武装窗口简化为单 Esc 立即中断。
7. **/exit 与 Ctrl+D**：空缓冲=退出、非空=清空（OCD §7 语义）；
   整行 `exit`/`quit`/`:q` 直接退出。**取舍**：OCD 的 ctrl+d=
   delete-forward 让位于任务书的 clear 语义（任务书优先）。
8. **slash 命令**：/exit /clear /help view 内置；/new /sessions
   /status 真实现（db）；其余 8 条（/models /rename /tools /sandbox
   /trace /lease /compact /shell）notice 诚实占位「归 c3」；14 条
   全进 Tab 补全。

## 3. 线程与事件架构（裁定 2/3）

```
worker 线程                          主线程（视图循环）
occ_loop_run ──sink 回调──► tui_view_post（互斥事件环 QMAX=512
                              + 自唤醒 pipe）──► poll(stdin ∪ pipe)
                                               → drain → 帧门渲染
                                               → 键派发 → Esc 结算
```

- 队列满 → cond_timedwait 100ms×3 后丢弃计数（`tui_view_dropped`）；
  closing 置位后 post 立即拒收——防 shutdown join 时 worker 卡满队列
  死锁。
- 关闭序：quit → closing=1+broadcast → on_shutdown（中断+join
  worker）→ term_leave → 销毁。
- 30fps 门（c1 tui_frame；OCD 60fps → occ 30fps 有意差异）；运行中
  常刷保 spinner 与流式即时性；SIGWINCH 只置 flag，循环内消费。

## 4. 写码期修掉的缺陷（5 处，2 处为 pty/真对话取证抓到的真 bug）

1. **chat_last 指错消息（真 bug，pty D 场景抓到）**：turn 中途 NOTICE
   插到 live 块后，`end_assistant`/`append_*` 按「最后一条」取到
   NOTICE → 空转不收口、footer 丢。修：`chat_live()` 回扫定位
   （4 处调用点 + live_empty）。
2. **中断误分级 RESET 清空 live（真 bug，真对话字节流抓到）**：
   中断的 EINTR 读错被传输层分级为可重试 → 发 RESET → view 清掉
   已流出正文 → 空块被 TURN_END 丢弃 → **footer 与正文双丢**。
   真 archive 实证（`tui-real-…095831.bin`：有正文有 notice 无
   footer）。修：view 增 `interrupted` 标志，Esc 后到达的 RESET
   一律忽略（真重试不受影响、新 submit 解除）。全链验证见 §6。
3. **状态行截断**：`" esc interrupt"` 传 13 字节（实为 14）→ 渲染
   `esc interrup` 缺 t——真字节流取证发现，改 `sizeof-1`。
4. **footer 分段错误**：`strtok_r(" · ")` 按字符集切会把
   `34.5 tok/s` 切碎 → 改 `strstr(" · ")` 精确切段（4 字节）。
5. **输入框粘贴 \r\n 双换行** + 测试 type_str 按字节喂码点（CJK 必炸）
   → last_cr 归一 + 测试按码点解码。

## 5. 铁门与回归（最终态二进制上全跑，输出见台账 2.5）

| 门 | 结果 |
|---|---|
| 13 套单测（a1+a2+a3+b1+b2+c2，含 test_sink 15） | **ALL GREEN** |
| `occ -p` p-smoke（mock） | **10/10 ALL GREEN** |
| recover / interrupt / retry 三演练 | **FAIL=0 ×3 ALL GREEN** |
| durable 演练（kill -9 流式中途） | **FAIL=0 ALL GREEN** |
| 差分对拍 diff_run.py | **62/62（fail=0）** |
| run_all.sh | **59/59 ALL PASS** |
| occ_tui 8 套（c1 五套 + chat/inputbox/view_pty） | **455 断言 ALL GREEN** |
| 非 tty 入口 | rc=2、stderr 人话、stdout 0 字节 |

run_all 首跑 57/59：两个 clarify 测试因 `aikernel-shell` 二进制
缺失失败（无扩展名文件，疑 clean_artifacts 同类误删，与 occ 无关）
→ `make aikernel-shell` 重建后 59/59。

## 6. 真对话取证（真 API 调用 = 3 次，预算内）

- **路径**：t3-proxy（127.0.0.1:9443 → api.deepseek.com）+
  真 `~/.aikernel/model.toml`（deepseek-flash）。**调用计数以代理
  reqs 落盘为地面真值：3 次 chat 补全**（0 字节 req 是 /v1/models
  探活，不计）；首跑两次 rc=28 未产生 chat 请求。
- **archive 全字节流**（`~/aik-k2a/`）：
  - `tui-real-20261108-094428.bin`（36813B）：进屏序列、初始渲染、
    turn1 完整流式 + footer `OCC · deepseek-flash · … · 311.4 tok/s`、
    转写滚动。
  - `tui-real-20261108-095831.bin`（5317B）：中断轮 7/7——运行态
    状态行、Esc 中断 notice `interrupted (safe point)`、空闲回切、
    leave 序列、rc=0。**该 archive 暴露了 §4-2 的 RESET 缺陷**
    （修复前二进制）。
  - `tui-mock-20261108-105432.bin`（2886B）：**修复后全链验证**
    （真 occ + 本地 mock 慢流，0 真调用）——流式正文保留 +
    `OCC · interrupted` footer 渲染 + notice + 双状态行 + leave +
    rc=0，7/7。
- **pty 集成测试**（test_view_pty，14 断言，3× 稳定）：进屏字节/
  输入编辑回显/提交跨线程流式/中断（注入 RESET 序列作永久回归，
  精确断言 footer 字节 `OCC · interrupted`）/ctrl+d 与整行 quit 两路
  退出。

## 7. 取舍清单（如实）

| # | 取舍 | 理由 |
|---|---|---|
| 1 | 单 Esc 立即中断（非双击 5s 武装） | 任务书允许；防误触收益 < 复杂度 |
| 2 | 转写不回放历史（每进屏从空开始） | 历史回放归后续棒；侧栏只读列出过往会话 |
| 3 | markdown-lite 不做表格/链接渲染/跨行 emphasis/嵌套列表/CommonMark | 原文保留不丢信息；渲染器复杂度与收益不匹配 |
| 4 | 推理折叠无展开交互（单行常驻） | 展开依赖鼠标，c1 鼠标 API 留桩 UNSUPPORTED，归 c3 |
| 5 | 尾行只挂回合收口一条 | 中间轮挂尾行会在 spinner/工具行间插空行 |
| 6 | 侧栏固定 22 列、宽<60 隐藏 | 宽度拖拽归 c3；窄屏用 /sessions notice |
| 7 | 状态行 branch=cwd 末段（不接 git） | 不引 git 依赖；仓库名即 cwd 末段 |
| 8 | 输入框不折行长行（横移保光标） | 折行只在转写区；输入区横移实现简单且光标准确 |
| 9 | 8 条 slash 命令占位归 c3 | 本棒范围最小闭环；占位诚实提示不谎报已实现 |
| 10 | TUI 中断后 RESET 过滤 | 中断误分级的 RESET 会清掉已流出正文（§4-2）；真重试不受影响 |
| 11 | 尾行宽度降级 <36 去时长、<28 去 model | 对齐裁定 7；按 " · " 精确切段 |
| 12 | headless 双击 SIGINT 强退不适用 TUI | raw 模式 Ctrl+C 是字节非信号；TUI 退出走 /exit·ctrl+d |

## 8. c1 接口一致性

只消费 c1 事件/渲染/视口 API，零拷贝实现：`tui_term_init/enter/
leave`、`tui_input_feed/tick/next`+`tui_event_keystr`、
`tui_scrollback`（push/scroll/jump_latest/at_bottom/view_index/line）、
`tui_frame_due/mark/wait_ms/winch_take/check_resize`、
`tui_renderer_create/front/resize/flush`、`tui_screen_put/fill`、
`tui_theme_default`、`tui_utf8_decode/encode/wcwidth`。
禁改四件套（tui_core/utf8/frame/input）零改动（git diff 仅
occ.c + occ_core 两文件 + 新增文件）。

## 9. 已知边界（诚实）

- 真对话中断 archive 是修复前二进制产物；修复后验证走 mock 全链
  （§6 第三条）+ pty 永久回归，未再烧真调用（预算恰 3 次用尽）。
- 队列满丢弃路径仅在极端背压下触发（100ms×3 让位），dropped 计数
  可观测但当前测试未注入该场景。
- 非 tty 的 `occ`（无参）不再打印完整 USAGE，只打印 TTY 提示
  （rc=2 与原一致）；`occ -h` 不受影响。
- sqlite 同连接跨线程（worker 写 / 主线程 fill_sessions 读）依赖
  SQLITE_THREADSAFE=1 serialized 模式（store 构建已确认）。


<!-- ======== SECTION 10/12 | T9C3-REPORT.md | verbatim ======== -->

# T9C3-REPORT — occ TUI 第三棒：overlays + token 显示 + 主题数据 + 键位表

> 任务：OPENCODE-PLAN §4/§2.4/§3/§5 + T9-OCD-SPEC（UX 正典）+
> T9C2-REPORT §2-8（8 条占位清单、c1 对接面）+ T9C1-REPORT §6 +
> T9-LOG。台账（12 条设计裁定 + 执行记录）：T9C3-PROGRESS.md。

## 1. 交付物

| 文件 | 性质 |
|---|---|
| `occ_tui/tui_theme.h/.c` | 新增：TUI_THM_* 改17 槽位号 + 运行时调色板 + `~/.occ/theme.ini` 加载（整文件全对才提交，坏文件回落+notice） |
| `occ_tui/tui_usage.h/.c` | 新增：§3 公式纯函数（pct 半数进位/70-90 档/k-M/五项行/ctx 五项和） |
| `occ_tui/tui_keymap.h/.c` | 新增：键位表数据化（缺省=OCD 现值21 动作、别名归一、`~/.occ/keymap` 覆盖、leader 序列、BASE/OVERLAY 双上下文） |
| `occ_tui/tui_overlay.h/.c` | 新增：全屏覆盖层（列表/输入两态、分组头跳选、query 过滤、detail/status 行、光标管理） |
| `occ_tui/tui_data.h/.c` | 新增：/tools /trace /lease 读取器（aik_json；只入 occ 与 occ 级单测，不进 occ_tui 库） |
| `occ_tui/tui_view.h/.c` | 改：覆盖层分发 + leader 超时 + 动作域键 + meta 五项/裁剪/着色 + 动态 /help + 数据文件回落 notice |
| `occ.c` | 改（+约900 行）：cfg 常驻、catalog exe 锚定搜索链、usage 同源缓存、密钥向导四步、8 条占位命令真现、overlay 三钩子 |
| `occ_tui/tests/test_keymap.c` | 新增56 断言 |
| `occ_tui/tests/test_themefile.c` | 新增34 断言 |
| `occ_tui/tests/test_overlay.c` | 新增62 断言 |
| `occ_tui/tests/test_usage.c` | 新增33 断言 |
| `occ_tui/tests/test_view_pty.c` | 扩 F/G/H 三场景（14→23 断言，既有断言零改动） |
| `tests/test_tui_data.c` | 新增33 断言（occ 级；tools/trace/lease 夹具对拍） |
| `Makefile` ×2 | TUI_SRCS +5、test_tui_data 规则与循环、occ_tui 模式规则加 INCLUDES（**每次编辑前重读，与 T9d 两轮增量合并**） |
| `~/aik-k2a/tui_c3_evi.py` | 取证脚本（mock 全链 + real 向导/对话；带防泄漏闸） |

## 2. 规格逐条落实

1. **overlays（全屏覆盖层，复用 c1 `tui_screen_put/fill`+脏行 diff）**：
   - `/models`：消费 a2 registry（model.toml 槽 + models.dev 快照并集，
     233 厂商/8486 模型在册）——Favorites→Recent→按厂商分组、deprecated
     过滤、query 过滤（text+tag+detail 子串、搜索态去分组，OCD 语义）、
     detail 行（provider/id · ctx · 来源）；**选中 TOML 条目走
     `occ_provider_resolve` 既有路径真切换**（运行中拒绝——worker 持
     a->p，并发改会 UAF）；仅目录条目（无 key）→ 直接进向导；ctrl+f
     收藏（toggle+state.json）；ctrl+a 进向导。
   - `/sessions`：c2 notice 列表退役 → 真 overlay（id/题名/状态/tokens
     detail），Enter 切换 `session_id` + usage 回读（occ_msg_list 扫首条
     带 usage 的 assistant）+ 分隔 notice；headless `--session` 同一
     SQLite 持久层；转写不回放（c2 裁定 12 不变）。
   - **auth/密钥向导（§2.4 四步）**：①模型（catalog chat 条目+搜索）
     →②provider（预设 5=openai/anthropic/deepseek/google/moonshot，模型
     厂商匹配置顶 + 自定义 base_url）→③key（输入态 mask `*` 渲染，缓冲
     只在进程内存）→④1-token 连通实测（`occ_llm_call` 同步，预渲染
     「验证中…」帧）→ 成功经 `occ_provider_toml_add_slot` 直填式原子写
     `~/.aikernel/model.toml`（600）→ reload cfg+重建 registry+空闲即
     切换+notice；失败人话分类（401/402·429·余额/超时/404/400）留步可改
     key 重试；Esc 关面板即 `wiz_reset`（key 即刻清零）。
   - **五条占位真现**：`/tools`（AIKERNEL_TOOLS_JSON→./→tools/→exe 目录
     →/usr/local/share 链，occ 六件套6+内核注册表230 分组浏览）；
     `/trace`（OCC_TRACE_DIR/~/.occ/trace 尾部 JSONL，新在前，坏行跳过）；
     `/lease`（AIKERNEL_LEASE_DIR/`/var/lib/aikernel/leases`，valid/
     expired/revoked 排序，lstat 拒符号链接）；`/sandbox`（只读探测：
     二进制定位+`--occ-probe` rw-path 判定+euid+写面语义，notice 多行）；
     `/rename`（带参=set_title 真改；无参=输入框预填现题，空题=诚实
     提示「AI 生成归后续棒」）。
   - **/compact 占位注明「归 T9d」、/shell 占位注明「归 T9e」**（notice
     与 /help 双处）。
2. **token 显示按 §3**：`percent=round(tokens/limit.context×100)`——
   `tui_usage_pct` 整数半数进位（69.5→70、89.5→90 单测钉死）；分子=OCD
   §5.2 上下文占用五项和（in+out+cache_read+cache_write+rea）；分母=
   models.dev 快照 context（搜索链 cwd→/proc/self/exe 目录→系统位；
   未命中/不可读**兜底 200k 标 `*` + 进屏 notice 注明**）；5 项 usage 行
   `i… o… c… r–`（occ_usage 无独立 reasoning 位→`–` 如实，est→`~` 前缀）
   进元数据行，**元数据行与侧栏底部同一份缓存**（turn 收口/会话切换/清空
   三时机更新）；70 黄/90 红（view 与侧栏同走 `tui_usage_tier`）；
   计费累计额退 `/status`（`billed=`）展示。
3. **主题数据文件**：出厂缺省= c2 编译期常量逐槽相等（252/235/242/81/
   238/203/114/214/236/234+186/236/81/114/179/244/75）；`OCC_THEME`→
   `~/.occ/theme.ini`；格式自定 ini：`key = 0..255`、`#` 整行注释、17 键
   名（fg…link）；**先解析进临时表、整文件全对才提交**——坏文件/未知键/
   越界/语法错 → 返回 -1 且调色板保持原样 + 进屏 notice「已回落出厂缺
   色」，不崩溃；文件不存在=静默缺省。
4. **键位表**：`tui_keymap` 数据表（缺省21 动作=OCD 现值子集：app.exit
   `ctrl+c,ctrl+d,<leader>q`、session.interrupt `escape`、dialog 标准键
   全表、model.list `<leader>m`…）；leader=`ctrl+x`、超时 2000ms（可
   `leader_timeout` 覆盖）；别名归一解析期做（enter→return、esc→escape、
   pgup→pageup、pgdn/pgdown→pagedown、del→delete、修饰序 ctrl+alt+
   super+shift+、字母小写）；`OCC_KEYMAP`→`~/.occ/keymap`
   `action = key1, key2`（`none`=取消绑定），坏文件整表拒绝回落默认+
   notice；**BASE/OVERLAY 双上下文**（escape 各归 interrupt/close）；
   leader 序列 pending+2s 超时+Esc 取消+无匹配取消重放。
5. **占位归属**：/compact→T9d、/shell→T9e（notice+help 双注明）；其余
   c2 八条占位全部转真（上条1）。

## 3. 自检矩阵（最终二进制；2026-11-08 收尾全绿）

| 门 | 结果 |
|---|---|
| `make -C agent/ai/occ -j1 test` | **ALL GREEN**（末行 `occ unit tests (a1+a2+a3+b1+b2+c2+c3+d1)`；新增 test_tui_data33；含 T9d 的 sme52/ac49/telemetry22 同绿） |
| `make -C agent/ai/occ/occ_tui -j1 test` | **12 套649 断言 ALL GREEN**：c1 五（61/91/181/23/28）+chat25+inputbox32+view_pty**23**（F/G/H 新增，既有14 断言零改动）+ keymap56+themefile34+overlay62+usage33 |
| `make p-smoke` | **10/10 ALL GREEN** |
| 四演练 recover/interrupt/retry/durable | **FAIL=0 ×4 ALL GREEN** |
| 非 tty | rc=2、stdout **0 字节**、stderr 人话 |
| headless 铁门 test_sink | **15 ok**（FILE/sink 逐字节合同） |
| 差分 `diff_run.py` | **62/62（pass=62 fail=0）** |
| `run_all.sh` | **59/59 ALL PASS** |

新功能单测覆盖（任务书括号清单）：overlay 键导航= test_overlay62（头
跳选/边界/分页/过滤/输入态/渲染字节与光标）；token 公式边界= test_usage33
（半数进位/limit≤0→-1/档位/k-M/五项行）；theme 回落= test_themefile34
（缺省相等/坏文件三型 -1 且调色板不变/ENOENT 静默/reset）；keymap 回落=
test_keymap56（缺省=OCD/别名归一11 型/覆盖提交/坏表保持/双上下文/leader）。
**pty 集成（任务书三项）**：F `/models`→选中→元数据行模型名变化、G
OCC_KEYMAP leader=ctrl+g→ctrl+g+q 退出、H OCC_THEME accent=196→
`38;5;196` SGR 进字节流——均在 test_view_pty（真 pty、子进程全链）。

## 4. pty 取证（真 occ 二进制；`~/aik-k2a/`）

- **mock 相（0 真调用）** `tui-c3-mock-20261108-151548.bin`（46353B）：
  **44 ok / 0 fail**。覆盖：theme SGR、keymap 覆盖（/help 显示
  `leader=ctrl+g` + `exit=ctrl+c, ctrl+d, <leader>q` 动态读表 + 退出走
  覆盖 leader）、token（`o8 r–200k* (0%)` 五项+兜底星+百分比）、/help
  占位归属、/models 过滤 `[1/2] (filter)`→Enter→`model → alt/`+
  `occ · alt-model`（registry TOML 真切换）、向导全链（step1 模型→
  provider→自定义 base_url→`****` 掩码→mock 验证 `1-token 实测通过`→
  写第三槽+600→`occ · claude-opus…`）、/sessions `Enter=切换会话`→
  `── switched to`、/tools `内核工具注册表（230）`+`occ 六件套`、/trace
  `12:34:56 read rc=0 12ms`、/lease `L-C3 剩余…`、/sandbox
  `sandbox:`+`rw-path 探测`、/rename 两路、/compact//shell 归属、
  /status `ctx=`+`billed=`、toml 第三槽+`stat600` 断言。
- **real 相** `tui-c3-real-20261108-151630.bin`（11762B）：**15 ok /
  1 fail**——唯一 fail 是脚本计数法失效（proxy 进程重启计数归零+reqs
  覆盖写→文件数不增），**地面真值=proxy 落盘：`req_001.json`（141B，
  向导 1-token 实测）+ `req_002.json`（4552B，切换后真对话）= 恰2 次**
  。功能断言全过：真验证通过→`[models.deepseek]`（600）落盘→切换→
  真回复 `C3完成`+tok/s footer→干净退出。
- **真 API 调用记账：2/3**（首跑失败相零调用——卡在过滤0命中未达验证，
  有 reqs 落盘为证）。

## 5. 红线事件与处置（如实申报）

**key 泄漏事件**：real 相首跑因取证脚本缺陷（关键步等待失败仍继续发
送）把真 API key 打进了向导 step1 过滤行（明文渲染进 pty 归档
`tui-c3-real-20261108-145040.bin`）。**处置**：①当场销毁该归档并复核
余留 log/输出零命中；②脚本加防泄漏闸（归档扫 `sk-<hex20+>` 命中即删
档+FAIL）；③key 发送改为 `must("3/4 API key")` 强确认后才执行（关键步
失败即中止全链）；④重跑归档过闸保留。**报告/日志/测试输出全程零 key**。
教训入册：**含敏感能字节的注入必须由「前置强确认」门控，等待失败不得
降级为盲发**。

## 6. 写码期/联调期修掉的缺陷（9 处，2 处 pty 抓真 bug）

1. **read_file lstat 拒符号链接（真 bug）**：repo `tools.json →
   tools/tools.json` 软链被判非普通文件拒绝（残留 errno 还拼出误导
   文案）。修：读文件改 `stat()` 跟随；lease/trace 目录级 lstat 拒链
   保留（安全边界不降）。
2. **过滤不搜 id 路径（真缺口）**：`deepseek-chat` 过滤0命中（目录
   name="DeepSeek Chat" 形）。修：过滤加搜 detail（provider/id 路径）。
3. trace 行数组正常路径全量泄漏→逐行即用即 free。
4. `tui_utf8_seqlen` 误传指针（编译期拦下）。
5. tui_overlay 未用变量+line 缓冲 format-truncation。
6. occ.c 八处 format-truncation（96 槽←128 源、msg360→512、宏 detail
   精度、sandbox/lease notice 精度）。
7. `usleep` 非 POSIX.2008→`poll(NULL,0,100)`。
8. 取证脚本：execv arg2、Esc+`/x` 同批被 c1 正确解析成 **Alt+/**（产品
   行为对，脚本违反人类时序）、锚点撞 diff 增量渲染/自动题名/预填追加
   ——锚点改实测唯串+关键步 must 门控。
9. 见 §5 key 事件。

另：keymap 单测1 断言为我预期写错（覆盖 app.exit 后 ctrl+c 仍归
prompt.clear），修测试非产品。

## 7. 取舍清单（如实）

| # | 取舍 | 理由 |
|---|---|---|
| 1 | 全屏覆盖层（非 OCD 会话帧上浮窗） | 任务书原话「全屏覆盖层」；整屏 diff 重绘零新问题 |
| 2 | 过滤=子串（text+tag+detail）非 fuzzysort | 8486 条线性毫秒级；收益不匹配（台账裁定2） |
| 3 | keymap 不含输入框编辑键（字符/光标/Tab/return/ctrl+j 保持 c2 内置） | test_inputbox 零回归合同；表管「动作」，输入框管「编辑」（裁定3）。动作域键（escape/pgup/pgdn/ctrl+c/d）未绑定=吞（keymap 权威，不落回输入框） |
| 4 | 向导验证同步阻塞（最长~10s 界面静止，先画「验证中…」帧） | 异步验证归后续棒（裁定7） |
| 5 | /rename 空题不生成标题 | occ MVP 无标题生成链，诚实提示归后续（OCD 空题=AI 生成） |
| 6 | lease 展示级校验（lstat 拒链+字段抽读）≠ ai_lease_load 全套 fail-closed | 避免跨目录链接 policy；签发/撤销仍走系统命令（裁定9） |
| 7 | meta 五项窄屏按 UTF-8 边界截断（pct 后缀保底前移） | 80 列+侧栏22 下长模型名必然放不下；宽屏全显（c2 尾行降级同思路） |
| 8 | ctrl+f 收藏后列表重开、选择复位 | occ.c 重开即重建；保位需跨层回写选择态，收益低 |
| 9 | 运行中拒绝切模型；向导保存运行中→下轮生效 | worker 持 a->p 指针，并发改 UAF |
| 10 | reasoning 显示 `–` | occ_usage 归一化无独立 reasoning 位（两协议计入 output），不谎报0 |
| 11 | 侧栏底部语义改为上下文占用（OCD 口径），计费累计退 /status | 两者口径不同必须分家（裁定5） |
| 12 | /models 目录含非 chat 条目（registry 无 is_chat 位） | a2 结构如此；选中 image 类模型会在验证步被 API 人话拒绝 |

## 8. c1/c2 接口一致性与并行协同

- 只消费 c1 API（enter/leave、feed-tick-next+keystr、scrollback、
  frame、renderer、screen、utf8、term 光标对），c1 四件套零改动。
- c2 合同保持：sink/headless 路径零改动（test_sink15+diff62+psmoke10
  三重证）；inputbox/chat 单测零回归；view_pty 既有14 断言零改动。
- **Makefile 并行**：occ/Makefile 本棒期间被 T9d 两轮增量（sme/ac/
  telemetry/parquet），每次编辑前重读 L1 现行版重放合并；终态双方增量
  并存（echo `(a1+…+c2+c3+d1)`）。

## 9. 已知边界（诚实）

- 差分/run_all 为收尾统一跑（协调者许可口径），于最终二进制上通过。
- real 相脚本计数法（文件数 delta）对「proxy 重启覆盖写」失效——已用
  reqs 落盘 mtime+size 复核为恰2 次；脚本内计数断言保留为弱门。
- 向导验证为同步阻塞；阻塞期间 SIGINT 可使调用以 EINTR 失败（人话显
  示），不挂死。
- `~/.aikernel/model.toml` 留有向导产物 `[models.deepseek]`（600，
  既有 key 的复制，无新增暴露面；resolve_provider 仍优先 cloud）——
  如需回退整段删除即可。
- 会话自动题名=首条用户消息（a3 既有行为）；取证夹具 db 跨跑累积多条
  同题会话（测试环境现象，非产品缺陷）。
- meta 行在长模型名下五项被截断（取舍7），`/status` 永远完整。


<!-- ======== SECTION 11/12 | T9D-REPORT.md | verbatim ======== -->

# T9D-REPORT — occ 系统绑定：SME 长期记忆 + autocondense 压缩链 + 8762 + 出厂三件套 + parquet

> T9d（OPENCODE-PLAN §8/§9/§12/§13）。台账（10 条设计裁定 + 执行记录）：
> `T9D-PROGRESS.md`。L1 HEAD 仍 `46e14da`，**0 commit**；staging↔L1
> **md5 25/25 全等**；key 零泄漏（T9d 文件全量扫 `sk-…`/`Bearer …` 空）。

## 1. 交付物

| 文件 | 性质 |
|---|---|
| `occ_core/occ_sme.h/.c` | 新增：SME 检索注入 / 里程碑写回（20 条会话配额）/ 诚实降级（~300 行） |
| `occ_core/occ_ac.h/.c` | 新增：transcript 行流 / 水位上报 / /check 轮询 / 全链驱动 / **换窗** / `occ_ac_compact_now`（~750 行） |
| `occ_core/occ_telemetry.h/.c` | 新增：会话遥测 → T8 parquet（缓冲 128 条 + 换窗即刷 + atexit） |
| `occ_core/loop.c` | 改：绑定总闸 + SME 注入块进 system prompt + transcript 三挂点 + 30s 水位门 + 收口块（写回/链/遥测/状态通告） |
| `occ_core/session.c` `occ_session.h` | 改：+`occ_session_set_tokens`、+`occ_session_set_window_digest`（换窗四证的地基） |
| `occ/tests/test_sme.c` | 新增：**52 断言**（注入块 / 降级 / 配额 20 / 开关 / 环路端到端） |
| `occ/tests/test_ac.c` | 新增：**49 断言**（transcript 三行 / 全链请求序列与体 / 换窗四证 / 上下文级正确性 / 手动 compact / 降级 / 开关 / 总闸四象限） |
| `occ/tests/test_telemetry.c` | 新增：**22 断言**（节流 / 落盘路径 / **footer 读回** / index / 开关） |
| `occ/tests/t9d_factory_gate.sh` | 新增：出厂部署门（repo/image 双模式，独立可迁移） |
| `occ/tests/mock_ac_llm.py` | 新增：换窗演示用本地 mock LLM（**仅测试，明标**） |
| `occ/Makefile` | 改：+3 源、SME/PQ 复用对象规则、+3 测试、5 条链接行（与 c3 合流） |
| `autocondense/{acconfig,acmcp,autocondensed}.c`、`include/autocondense/{acmcp,achook}.h` | 改：**8761→8762**（缺省/宏/注释三处+同步） |
| `autocondense/tests/{test_acconfig,test_acpsi}.c` | 改：断言随改号；`test_acconfig` 加 `bump_port_lit()` 只对齐向量里那一个字面量 |
| `autocondense/autocondensed.c` | 改：**修缺省启动 UAF**（`cfg2.host` 被 cleanup 后仍被使用） |
| `factory/etc/systemd/system/autocondense.service` | 新增：出厂单元（`--port 8762` 显式） |
| `factory/usr/local/sbin/aik-ac-hook` | 新增：钩子转发脚本（755，异常静默 exit 0） |
| `factory/README.md` | 改：三件套表 + 单元表 15 件 + 启用关系 |

## 2. A · 端口改号 8761→8762（只改 ac 侧）

- 改动点：`acconfig.c:691` `c->port = 8762`；`acmcp.c` `DEFAULT_PORT "8762"`
  与 `get_port()` 两处缺省；`autocondensed.c` 用法注释/缺省注释/缺省值；
  `acmcp.h`/`achook.h` 注释同步。**`achook` 不用单独改**——它经
  `ac_http_call → get_port()` 自动跟随。
- **aikernel-api 侧 8761 一个字节没动**（`apic/api.h API_BIND_PORT 8761`、
  `aikernel-api.service`、`aik-tls-gateway.service`、`aikernel-health.sh`
  均未触碰；factory 门里专设 `api-unit-still-8761` 断言钉死）。
- 测试适配：`test_acconfig.c` 2 处 + `test_acpsi.c` 1 处；`test_acconfig`
  新增 `bump_port_lit()`——T5 向量（`aikkernel-longterm/parity/vectors/ac/`，
  文件集外、ref 冻结只读）内嵌 ref 的 8761，**只改写 `"port"` 键后那一个
  字面量，其余字节仍逐字节断言**。

**8762 四证（实测）**

| 证 | 结果 |
|---|---|
| ac 监听 8762 | `LISTEN 127.0.0.1:8762` + `/health` `{"app":"autocondense","status":"ok","version":"0.3.0"}`；启动行 `LISTENING 8762` |
| 8761 空出 | ac 单独起时 `8761` 无监听（`FREE`） |
| aikernel-api 8761 照常 | `aikernel-api v3 listening on 127.0.0.1:8761`（Bearer 401 属正常鉴权），**与 ac 同时并发监听、互不冲突** |
| 测试绿 | ac 6 套 **287 checks 0 failed**；`t9d_factory_gate` 16/16（repo）+13/13（image） |

另：**T5 parity 三套复跑全绿**（`replay_ac_http` 38/38 + 磁盘 7/7、
`replay_ac_mcp` 10/10 + 负向命中、`check_ac_hook` 8/8）——改号未击穿既有差分门。

**顺带修掉的真 bug**：`autocondensed` 缺省启动 `host_arg = cfg2.host` 后
`ac_config_cleanup(&cfg2)` 把 host free → `cannot resolve host '<垃圾>'`
服务起不来（四证实测抓到；此前回放都带 `--host` 故未暴露）。改拷栈缓冲。

## 3. B · ac MCP/hook 三件套出厂部署

- `autocondense.service`：`ExecStart=/usr/local/sbin/autocondensed --port 8762`
  （显式传端口——旧 data-dir 残留 8761 的 config.json 也照 8762 监听，
  杜绝「起来了却撞 API 端口」这类静默降级）；`After/Wants=aikernel-memory`。
- `aik-ac-hook`：稳定入口脚本（转发 `autocondense-hook <Event>`，缺二进制/
  服务不可达一律**静默 exit 0 + 记一行日志**——钩子绝不拖垮宿主）；
  基地址缺省 `http://127.0.0.1:8762`。
- 第三件 `autocondense-mcp`：stdio 进程无单元，与 `aikernel-api` 同款
  「源在仓库、发布脚本装 `/usr/local/sbin/`」，README 写明。
- **构建门 `agent/ai/occ/tests/t9d_factory_gate.sh`**（独立断言，16 项）：
  单元在/ExecStart/端口 8762/生效行零 8761、hook 在且可执行/转发/端口、
  三二进制在且可执行、acconfig/acmcp 缺省 8762、头文件注释同步、
  `api-unit-still-8761`。**双模式实测全绿**：
  - repo 模式 `bash t9d_factory_gate.sh` → `FAIL=0 ALL GREEN`
  - image 模式 `--root <假 rootfs>` → `FAIL=0 ALL GREEN`（另加
    `ac-unit-binary-installed`：单元里的 ExecStart 二进制必须真存在）
- **qsmoke contentcheck 接线**：qsmoke 生成器在 `build/`（**不在我的文件集**，
  且 T9e 会换代），故按任务书交付「可迁移的独立断言」——e 棒一行接入：
  ```
  bash agent/ai/occ/tests/t9d_factory_gate.sh --root "$CHROOT"
  ```

## 4. C · SME 绑定（§8，零配置）

- **底座复用不重写**：`memory/sme_client.c`（36 路由正典 C 客户端）+
  `local/local_http.c`，按 `aistreamd/Makefile` 先例以只读对象链进 occ。
- **注入**：新会话首条消息后 search（首条消息+会话名，`top_k=8`，
  `tags=["occ","user"]`）→ 命中段落组装 `〈记忆〉…〈/记忆〉` 块并进
  `req.system`（单条截 400B、整块封顶 6KB；无命中/不可达 → 不改 system，
  **字节级不污染**）。每进程每会话至多一次，成功才缓存、失败下轮重试。
- **写回**：里程碑 = 用户含「记住/记下/别忘/要记得/remember」或
  AI 总结段（≥300 字且含 总结/综上/结论/总之）→ `sme_add_ex`
  （tags `occ/user/occ_session`、`importance 0.5`、metadata 带 session/ts）；
  **会话级 20 条配额**（计数落 `<会话侧目录>/<sid>.smeq`，跨进程一致），
  读不限。经环路自动发生（单测实证：提示词含「记住」→ mock 收到 1 条写回）。
- **降级**：不可达 → 状态 `✉sme:off` + **继续对话**（绝不静默空结果）。
- 环境：`OCC_SME=off` / `SME_URL` / `OCC_BIND` / `OCC_STATE_NOTICE`。

## 5. D · ac 绑定（§9，occ 只做三件事）

1. **① transcript 实时落** `<会话侧目录>/<id>.jsonl`：`{ts,role,content,tool?,usage?}`
   行流（user/assistant/tool 三类挂点；JSON 转义自写）。ac 侧
   `ac_estimate_transcript_tokens` 按行字符计费，格式只要求「一行一条」。
2. **② /check 轮询**：每轮结束必查 + 轮间 30s 门；上报走
   `POST /session/start {session_id,cwd,transcript_path,context_tokens}`
   （`ac_store_upsert` 语义：只更新水位/路径、不重置轮次）。
3. **③ 收到 digest → 换窗**：`〈会话摘要〉` system 注记 → 旧消息
   `reverted=1`（不删行，审计/undo 留档）→ token 账本重置为
   `len/4(system + 摘要)` 新基线（`tokens_est=1`）→ `occ_window.base_kind='digest'`。
   注记在下一条 user 落库前由**既有注记折叠机制**并入其文本——不留连续
   user，两协议安全；崩溃序 = 先落注记再隐藏（最坏只是历史没隐藏，不丢数据）。

链驱动（不重写 ac 内核，等价把 MCP 那条链在进程内走一遍）：
`session/start → /check → [JUDGE] /judge → /begin → 摘要生成 → /commit → 换窗`。
`occ_ac_compact_now()` = `/compact` 的 C API（跳过 check/judge，直接 begin；
命令行/slash 条目归后续棒，**未碰 occ.c**）。状态 `⊙ac:idle/working/ok/off`。

**设计修正（写码期发现）**：填表调用是**新上下文**，原 prompt 只带模板不带
会话 → 模型瞎写=桩。补 `ac_session_material()` 把库内可见消息喂进 judge/digest
两个 prompt。

## 6. E · parquet 沉淀（§9.6）

- **接入面侦察（报告要求写明路径）**：aistreamd 是 **netlink 事件驱动**，
  进程内没有任何 HTTP ingest 路由——「8080 现有管线」是事件**出口**
  （SSE/统计），不是可写入水口。故走「同一条 T8 writer」：
  **只读复用 `aistreamd/as_parquet.c` + `as_snappy.c`（零第三方库，只依赖
  libc）**，写同一套 telemetry 9 列 schema 与同一套目录布局
  `<root>/telemetry/<UTC 日>/ai_NNNN.parquet` + `index.parquet`。
- `category=18`（CAT_NAMES 的 `ai`）、`event_type=0`（aistreamd 归一化行
  语义）、`data` = 一行 UTF-8 JSON：
  `{"ev":"turn","sid":…,"tokens":…,"rounds":…,"finish":…}` /
  `{"ev":"compact","sid":…,"digest_chars":…,"tokens":…}`。
- 节流：缓冲 128 条 / **换窗事件即刷** / 进程退出 atexit 刷（避免每回合
  重建 index）。缺省 root `~/.occ/telemetry`（不与 aistreamd 抢
  `next_seq` 的跨进程扫描）；`OCC_PARQUET_ROOT` 可指到 aistreamd root 合流
  （同 schema 同布局，目录共享方自行保证互斥）。
- **读回**：T8 读面**有意收窄**到 footer FileMetaData 统计 + index 重建，
  数据页读取不在 T8 读面内——本棒按该读面验收：`as_pq_file_stats` 实测
  `num_rows=3 / cat_max=18 / ts_min≤ts_max`，`index.parquet` footer
  `num_rows=1`（一源文件一行）。
- 演示期真实落盘：`~/.occ/telemetry/telemetry/2026-11-08/ai_0003..0020.parquet`
  （p-smoke/演练/A-B/换窗演示共 20 个文件）。

## 7. 自检（全绿才算完）

| 门 | 结果 |
|---|---|
| `make -C agent/ai/occ -j1 test` | **18 套 ALL GREEN**（a1/a2/a3/b1/b2/c2/**c3**/d1；含新增 test_sme **52**、test_ac **49**、test_telemetry **22** = **123 断言**） |
| `make p-smoke`（最终二进制） | **10/10 ALL GREEN** |
| 四演练 recover/interrupt/retry/durable | **FAIL=0 ×4 ALL GREEN** |
| occ_tui | **12 套 649 断言 ALL GREEN**（含 c3 新增 keymap/themefile/overlay/usage；**我未动视图层**） |
| 差分 `diff_run.py` | **62/62（fail=0）** |
| `run_all.sh` | **59/59 ALL PASS** |
| ac 侧单测（改号后复跑） | **6 套 287 checks 0 failed** |
| T5 ac parity 三套 | **38/38 + 磁盘 7/7 · MCP 10/10 + 负向命中 · hook 8/8**（全绿） |
| 出厂门 `t9d_factory_gate.sh` | repo **16/16**、image **13/13**（`FAIL=0 ALL GREEN`） |
| **铁门：headless `occ -p` 输出逐字节不变** | p-smoke 全断言不变；diff 62/62；`test_sink` **15/15**（A/B 双路 TEXT 逐字节 + stderr 字节合同 + **B 路零 NOTICE**） |
| 8762 四证 | 见 §2 表（并发双服务实测） |
| parquet 读回 | footer `num_rows/cat_max/ts` + index footer（见 §6） |
| staging↔L1 md5 | **25/25 全等** |
| git | HEAD `46e14da`，**0 commit**；key 扫描空 |

**字节不变的实现方式（如实）**：注入只在「检索真有命中」时改 `req.system`
（mock/无命中 → system 与改前**逐字节相同**）；状态通告在 headless 默认只在
stderr 是终端时发（重定向/管道=机器在读，保字节合同），`OCC_STATE_NOTICE=1`
可强制开。这一条是 D2 裁定，见台账。

## 8. 真调用账（预算 3，**恰好 3**）

地面真值 = t3-proxy 落盘日志 `/tmp/t9d-t3.log`（逐条打印请求体前 60 字节）：
`req_001` A/B 无记忆 · `req_002` A/B 有记忆 · `req_003` 换窗后真答 ——
**恰 3 条 chat 补全，0 超支**（mock LLM 侧另有 5 条本地请求，不计）。

### 8.1 SME A/B 实证（同一问法「我们之前约好的暗号是什么？」）

| 腿 | 条件 | 回答 |
|---|---|---|
| **B 无记忆** | `OCC_SME=off` | 「不知道。我们这次会话里没有约定过任何暗号，历史记录中也没有相关内容，所以我无法给出答案，也不会编一个。」（tokens 1403） |
| **A 有记忆** | SME 在线（aikd:8000 起，种子记忆 tags=`[occ,user]`） | 「我的长期记忆里有一条记录：**暗号是 blue-whale-42**…（并如实声明它来自注入、无法验证）」（tokens 1702） |

差异可归因：A 比 B 多 ~300 tokens = 注入块；B 明确「不知道」而 A 精确复述
种子事实。种子检索实证：`tags:["occ","user"]` 过滤下 `count=1` 命中。

### 8.2 ac 换窗正确性（真 ac 服务 8762 + 本地 mock LLM 填表 + 1 次真答）

链（全部走**真 `autocondensed`**，只有 judge/digest/chat 的 LLM 是 mock）：

1. turn1（mock LLM）：「暗号是 blue-whale-42，请记住它」→ `⊙ac:idle`；
2. `POST /report`（计划全完成）→ `{"should":"JUDGE","trigger":"plan_done"}`；
3. turn2（mock LLM）→ 环内自动跑
   `session/start → /check → /judge → /begin → digest → /commit` →
   **`⊙ac:ok`**；mock 请求序列 `chat,chat,chat,judge,digest`；
4. **库四证（实查）**：4 条旧消息 `reverted=1`、`〈会话摘要〉` 注记在且
   未被撤、`tokens_total=486 / tokens_est=1`（重置为新基线）、
   `occ_window=(digest, msg_be12b9…)`；
5. **上下文级正确性**：换窗后 turn3 的**真实请求体**（proxy 落盘）只有
   `m[0]=system` + `m[1]=user`（`〈会话摘要〉…`）——**旧 turn 一条不剩**，
   关键事实只经摘要存在；
6. turn3（**真 deepseek**，唯一 1 次真调用）问「暗号是什么？」→
   **答 `blue-whale-42`** ✓；`⊙ac:idle`（check 未再判 JUDGE，无多余 LLM 调用）。

transcript 实证：`~/.occ/sessions/ses_51e6….jsonl` 4 行，
`{"ts":…,"role":"user","content":"暗号是 blue-whale-42…"}` 等，
assistant 行带 `"usage":{"in":…,"out":…}`。

## 9. 取舍与已知边界（诚实）

| # | 项 | 说明 |
|---|---|---|
| 1 | **状态通告的 headless 可见性** | 默认只在 stderr 是终端时发（重定向/管道静默），`OCC_STATE_NOTICE=1` 强制开、`=0` 强制关；TUI 恒发。理由=与「headless 逐字节不变」铁门调和（D2）。若主会话要「headless 恒发」，改 `state_notice_ok()` 一处即可 |
| 2 | **绑定总闸 = `llm_call==NULL`** | 注入传输=回放/单测路径 → 禁外部副作用（单测零触网、`test_sink` 零 NOTICE）。代价：任何注入传输的调用方都拿不到 SME/ac——`OCC_BIND=on` 可强制开 |
| 3 | **SME 检索每进程每会话一次** | 成功才缓存；同会话跨进程会再查一次。写回无此限制（每回合判定） |
| 4 | **写回触发是启发式** | 关键词 + 总结段长度/词表；不调用 LLM 判里程碑（省预算、可预期）。误报=多写一条记忆，漏报=不写，均不影响对话 |
| 5 | **判定 JSON 解析失败 → 保守不压缩** | 绝不强行压缩（D7）；此时只停在 `⊙ac:idle` + err 走 NOTICE |
| 6 | **换窗用注记折叠而非独立摘要消息** | 依赖「下一条 user 才消费注记」：若换窗后进程直接被 `--recover`（status=active 不会触发 recover）或会话再无新消息，注记会一直留着——**不丢数据**，但上下文仍含旧历史（因为还没到「下一轮」）。首轮 LLM 调用必然伴随 add_user，故实际路径总能折叠 |
| 7 | **parquet 默认独立 root** | 不与 aistreamd 抢 `next_seq`；`OCC_PARQUET_ROOT` 合流时跨进程写入互斥由目录共享方保证（aistreamd 无 ingest，无法代管） |
| 8 | **读回只到 footer/index** | T8 有意收窄读面（不读数据页）——`data` 列内容本轮无法用现成工具回读；行数/类别/时间域已回读实证 |
| 9 | **qsmoke contentcheck 未直接改** | 生成器在 `build/`（文件集外 + T9e 换代）；交付独立门 + 一行接线（§3） |
| 10 | **T5 向量的 `port:8761` 字面量未改** | 向量=ref 冻结录音（文件集外只读）；`test_acconfig` 用 `bump_port_lit()` 只对齐该一处，其余仍逐字节；parity 三套复跑全绿 |
| 11 | **`occ_ac_compact_now` 无命令行入口** | 任务书明令后续棒接 `/compact`（occ.c 禁改）；本棒只交付 C API，已在 `occ_ac.h` 写明签名 |
| 12 | **并行棒阻塞过一次** | c3 在改 `occ.c`/`tui_data.c` 期间短暂 `-Werror` 挂红阻塞 `make all`；我改用已构建二进制先跑中间门，收口时复测两者均已修复（最终 `make all` + `make test` 全绿）。共享 Makefile 全程「先重拉 diff 再编辑」，未覆盖 c3 任何更新 |

## 10. 移交

- **c3**：`occ.c` 的 `/compact` 条目 → 调 `occ_ac_compact_now(&t, err, len)`
  （构造 `occ_ac_turn` 见 `occ_ac.h`；`db/p/session_id/cwd/tokens/context` 必填）；
  TUI 状态行如需常驻显示，消费 `occ_sme_status()` / `occ_ac_status()` 字符串
  （当前按 NOTICE 事件进转写区）。
- **e 棒**：qsmoke contentcheck 接 `t9d_factory_gate.sh --root "$CHROOT"`；
  出厂镜像需把 `autocondensed/autocondense-mcp/autocondense-hook` 装进
  `/usr/local/sbin/` 并 `systemctl enable autocondense`（README 已写）。
- **d2 后续（如需）**：与 aistreamd 合流时把 `OCC_PARQUET_ROOT` 指到其
  root，并在 aistreamd 侧加写入互斥（它当前无 ingest，属它的改造）。


<!-- ======== SECTION 12/12 | T9E-REPORT.md | verbatim ======== -->

# T9E-REPORT — T9 收官棒（aikernel-shell 出厂移除 + 默认入口 occ + ISO alpha.16.0）

> 2026-11-09 · 执行台账见 `T9E-PROGRESS.md`（461 行，逐门实跑记录）。
> 环境：L1 `⟨USER@HOST-1⟩`（key `~/.ssh/aikernel_ed25519`），
> 仓库 `~/aikernel-repo-alpha11`（HEAD 46e14da，全程 0 commit）。

## 1. 结论一览

| 交付 | 状态 | 关键证据 |
|---|---|---|
| **A · shell 出厂移除 + 默认入口 occ** | **达成** | rootfs `/root/.profile` exec 链→occ（`[ -x /usr/local/bin/occ ]` 守卫+ttyS0/tty1 分流）；`aikernel-shell`/`ai` 已删（备份 `~/w73-backup/factory-pre-alpha16/`）；build-rootfs.sh 模板同步；qsmoke 实证：**diskboot 首启即进 occ TUI**（`occ · deepseek-flash` 状态栏） |
| **A · /compact 接真 + /shell 逃逸** | **达成** | `occ_ac_compact_now` 四层前置门+usage 缓存刷新；/shell quit→fork bash→重建 view 循环；**mock 全链取证 13/13**（DB 双证：reverted=1+〈会话摘要〉注记；退屏 1049l→echo 往返→回屏）；qsmoke diskboot/deskcheck 双实证 `/shell\r` 逃逸 |
| **A · run_all 口径换代** | **达成** | 退役依赖真 ai 的 clarify e2e ×2（产品面移除，非失败）+ 新增 `test_t9e_entry.py`（11 断言）+ `t9d_factory_gate.sh`（16 断言）；**59−2+2=59**，L1 实跑 `pass=59 fail=0 ALL PASS` |
| **B · 注册表 230→236 三件套** | **达成** | `TOOL_CH_OCC` 通道注册（enum/from_str/channel_str/executor 诚实拒绝）+ gen_registry 换代（236/`3c6cb4bb…`/SUB_MAP+6/META+occ,coding/seed 过滤）+ audit 换代（236/11 域/CHANNEL_CASE+occ）；正典重生成→factory 树+rootfs 五份同步，**share=etc=w7s 一致门 PASS**；seed **247 逐字节不变**（1cf5979c）；13 测试文件 32 处 230→236 零残留；**audit PASS + run_all 59/59 + occ ALL GREEN + 差分 62/62** |
| **C · ac 三件进厂** | **达成** | 三二进制 strip 副本→`/usr/local/sbin`（853K→211K 等）+ unit（`--port 8762` 显式、生效行零 8761）+ **enable**（绝对路径 wants symlink）+ `aik-ac-hook` + gate 脚本入 share；Makefile `install-autocondense`（aistreamd 同款挂接）；**gate 镜像模式 13 断言全绿**；ac 6 套 287 checks 0 failed |
| **D · refresh/构建/qsmoke/ISO** | **达成** | `t9e_factory_refresh.py`（16.0 换代+不变量全保留+4 新门：occ 入口/shell 缺席/ac 三件/factory_gate 资产）**RC=0**；`t9e-build-iso-alpha16_0.sh`（#64/initrd/softdog pin 原样、16.0×2 拒 15.3、df≥8G 前置、ELF10、shell 缺席 tombstone）**全门绿**；`qsmoke-alpha16_0.py`（exactly-once 转换器生成、A16 命名空间、三修复回移、gate 一行）；**ISO `AIKernel-0.1.0-alpha.16.0-x86_64.iso` md5 `2156f635fde76e80f609c96ff692cf3a`（319,397,888 B）** |
| **E · 四阶段** | **达成** | install **6/6** + diskboot **12/12** + deskcheck **40/40**（原报 41 系错数，见 §6 勘误） + contentcheck **0 False（95 项）**（原报 ≈110 系估算错，见 §6 勘误）——含 `API_TOOLS_NAMES=236` 活体、**factory_gate=0**（gate 接线闭合）、heredoc_intact（0.3s/行+wc -l 修复保留）、ELF10、ac 六 md5 |
| **E · 回归铁门** | **9/10 绿** | occ 18 套 / occ_tui 12 套 / p-smoke / 四演练 / 差分 62/62 / run_all 59/59 / ac 6 套 / factory_gate image 13——**全 PASS**；**T5 parity 三套被 L1 磁盘层间歇故障阻塞**（90+ 重试全 ENOENT，非代码问题，移交补跑三条命令，见台账 E3） |
| **纪律** | **全守** | 真 API **0** 次（≤1 预算）；key 零泄漏；中间盘 `alpha16_0-qemu` 用完即删、`alpha15_3-qemu` 未碰；存量 ISO 全未删；跨层写码全程 staging→scp |

## 2. 产物清单

```
ISO   ~/AIKernel-0.1.0-alpha.16.0-x86_64.iso   md5 2156f635fde76e80f609c96ff692cf3a  319,397,888B
      rootfs tar md5 0ebfb31a6f6918f20d51a67523f2cf43 · grub.cfg 9defe6f6cb03f796dbb50900b28fc564
      内核 #64 15a49029d04cc8a5a8f16488da3054a8 (19497984B) · initrd 60403616…（pin 原样）

L1 正典  ~/aikkernel-longterm/t9e-src/{t9e_factory_refresh.py, t9e-build-iso-alpha16_0.sh, moat-gate.sh}
         ~/aikernel-longterm/qsmoke-alpha16_0.py
repo     agent/ai/{build-rootfs.sh, Makefile(+install-autocondense), tests/run_all.sh,
                   tests/test_t9e_entry.py, tools/{gen_registry.py, audit_capabilities.py,
                   tool_registry.h/.c, executor.c, tools.json, tools.openai.json, tool_catalog.txt},
                   occ/occ.c, occ/tests/t9d_factory_gate.sh(→rootfs share)}
         tests 13 文件 230→236（t9e_fix_230.py/t9e_fix_msgs.py，32 处零残留）

注册表   tools.json      5edbde606c4016e5414b6d1327a2d8eb  236 件/27 通道/occ 段已溶
         tools.openai    98485ae3e21f385001d76b22faf1c291  236 条
         tool_catalog    2952e465090d55b91da66060076f5d09  236 行
         sme-seed        1cf5979c0b6434ed4fec27e2e6981d73  247 行（逐字节不变）
         tools-sandbox   3f86884a45c73f5cfdd509b337c45c11  不变（仅 generated_at 差异已还原）
         names_sha256    3c6cb4bb7b91b03f09b5e54cdc9c07795933f68d7f14f5acce319d4515c5707b
         risk            R 98→101 · W1 55→57 · W2 76→77（+3/+2/+1，与 T9b1 §5 账目逐项吻合）

ac 三件  autocondensed b8be47d3… · autocondense-mcp a08e5f0c… · autocondense-hook 9af72dba…
         aik-ac-hook 3992eaa8… · autocondense.service 998eb7be… · t9d_factory_gate.sh 3c66b572…
         enable=multi-user.target.wants 绝对路径 symlink

证据     L1 /tmp/t9e-qs-{install,diskboot,deskcheck,contentcheck}.log · t9e-egate.log · egate-*.log
         L1 /tmp/t9e-iso-build.log（TAR_GATES_OK/MOAT_GATE_OK/ISO_BUILT）
         宿主 t9e-evi-20261108-213849.bin（mock 全链 13/13）
```

## 3. 换代账目（B 段，T9b1 §5 目标 vs 实测）

| 项 | T9b1 §5 目标 | T9e 实测 | 判定 |
|---|---|---|---|
| tool_count | 236 | 236 | ✅ |
| names_sha256 | 3c6cb4bb…5707b | 3c6cb4bb…5707b（独立重算+运行自校验双过） | ✅ |
| channel_counts | 26→27（+occ=6） | 27（occ=6） | ✅ |
| risk_counts | R101/W1 57/W2 77 | R101/W1 57/W2 77 | ✅ |
| catalog | +6 行（230→236） | 236 行 | ✅ |
| seed | 247 不变 | 247（1cf5979c 逐字节） | ✅ |
| audit | EXPECTED_TOOLS/SHA 同批 + domains 9→11 | 236/3c6cb4bb/11，--check PASS | ✅ |
| qsmoke EXPECT | tools_len/names_sha/channels 连带 | 236/3c6cb4bb/27（四阶段实证） | ✅ |
| 「段 5 条 vs 六件套」疑点 | — | 段内实为 **6 条**（tool_count=6、sha d419b490 按 6 名自洽）；T9-LOG「5 条」系误记，按 6 条并入，不为凑数改计数 | ✅ 如实 |

## 4. 已知边界与移交

1. **parity 三套补跑**（环境恢复后）：`cd ~/aikkernel-longterm && TZ=Asia/Shanghai
   python3 -B parity/replay_ac_http.py`（+`replay_ac_mcp.py`+`check_ac_hook.py`）；
   **勿外套 flock**（replay 内建 flock，同锁互等死锁已踩并解除）。
   历史绿：T9D-REPORT §2（38/38+7/7、10/10、8/8）；本轮 ac 零代码变更。
2. **/help 占位文案**：tui_view.c 仍写「/compact (归 T9d) /shell (归 T9e)」——
   occ_tui/** 禁改集，命令本体已接真（取证+qsmoke 双实证）；放开 occ_tui 时同步。
3. **aikernel-api /ask 502**：镜像内 `ai` 移除后走既有 rc==2 人话分支
   （"ai binary missing"）；出厂无 /ask 调用方（deskcheck 只探 /tools /sense /health）。
4. **aik-upgrade `install shell` 手动子命令**：SHELL_BIN 引用已移除的
   aikernel-shell——开机 auto-commit 路径零引用，手动执行诚实失败，保留不动。
5. **guest carry audit**（deskcheck 内 vfat tools.img）：校验 carry 树自洽
   （230 时代资产，audit_pass na7 obj90 仍绿）；镜像 236 表由 contentcheck
   挂盘 probe + repo run_all 双重验证。
6. **ARCHITECTURE-MATRIX tools sha**：F-009 P3 doc-drift finding（不入
   --check errors，既有 GAPS 已记）。
7. **L1 aikernel-longterm 子树磁盘层抖动**（VMware dentry 间歇故障）：
   构建/测试证据均已落 /tmp 稳定区；若复发，处置=重试环+宿主副本兜底+
   （可选）宿主侧检查 VM 磁盘。

## 5. 分母与预算

- run_all：**59 = 59 − 2（clarify e2e 退役）+ 2（entry 门 + factory gate）**
- qsmoke contentcheck：≈110 checks（15.3 基线 144 项逐项继承或注明变更：
  trace 字符串 ×2 退役、onboarding→occ_tui、ai→occ、新增 ac/gate/absent 键）
- 真 API：**0 / ≤1**
- 本棒新增/改动代码：occ.c +~120 行、gen_registry +~150、refresh 393→~470、
  qsmoke 802→837、构建脚本 275→355、Makefile +45、run_all +20、
  test_t9e_entry 新 89 行、C 通道表 +~20、测试锚点 32 处


## 6. 勘误（主会话亲验发现，2026-11-09）

1. **deskcheck 计数**：实跑 verdict 字典 **40 键全 True**（源码 AST 解析
   同为 40；与 15.3 基线 40 键仅 ai_core→occ_bin 等价换探，断言零丢失）。
   报告/台账原写「41/41」系沿袭 W153-REPORT 的历史错数——W153 实跑
   同为 40（rel153/deskcheck.out 亲核），其 41+87=146 与主会话当年
   grep 的 144 True 本就矛盾，两棒同错。
2. **contentcheck 计数**：实跑 **95 键全 True**；演化账 86（15.3 实跑）
   −5（退役：elf_magic8/md5_ai/md5_shell/trace×2）+14（新增 ac×6/
   gate/profile/absent/ELF10 等）=95 分毫吻合。原写「≈110」系估算
   未回算。
3. **事实不受影响**：四阶段全绿 0 False 属实（16.0 实跑合计
   6+12+40+95=143 True）；错的只是报告里的两个数字。
