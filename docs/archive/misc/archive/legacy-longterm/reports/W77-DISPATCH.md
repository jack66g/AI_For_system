# W77 派发词（本地大脑/离线模式，W76 后执行）

## 目标
断网时核心运维仍可用；云只做重推理。AI 仍是最高执政者，离线降级不能把 AI 变成“只会报错”。

## 先读
- MASTER-PLAN §0/§4 W77/§7；BUGS；W75 报告 §10.4（语义 67.0%/typed 10.3%/28 raw；trace CLI-only；先复用 W74 租约）；W74 `docs/W74-LEASE.md`。
- 代码：`local/provider_local.c`、`local/local_chat.c`、`local/ollama_native.c`、`local/local_http.c`、`provider/provider_core.c`、`runtime/runtime.c`、`shell/commands/cmd_ask.c`、`config/config_manager.c`、`include/ai_provider.h`、`include/ai_runtime.h`、`include/ai_config.h`。
- 配置：`$HOME/.aikernel/model.toml`；VM ollama active，`qwen2.5:1.5b`（tools 能力）；L1 有 ollama 二进制但无模型。

## 环境/红线
- L1 构建 `flock ~/aik-build.lock`；不部署/重启生产 VM；**soak 期间不在生产 VM 跑重推理**（可只读 `/api/tags`，真实 qwen 评测留 soak 后）。
- 用 L1 mock 本地 HTTP 服务/录制响应做路由/降级单测；如 L1 有可用 ollama 模型可用，否则 mock。
- 不碰宿主「记忆插件」；不打印/落盘密钥；不改 `tools/tools.json`/executor/desktop/W74 lease 核心；不扩工具面。
- 文件集（允许）：`local/**`、`provider/**`、`runtime/**`、`shell/commands/cmd_ask.c`、`config/**`、`include/ai_config.h`、`include/ai_provider.h`、`include/ai_runtime.h`、`i18n/lang.c`、`tests/**`、`Makefile`、`docs/W77-OFFLINE.md`、`reports/W77.md`、`fix-w77/**`。
- W76 已落定（tools 150/8 域）后再动 `Makefile/tests`；不要改 desktop/tools/policy lease。

## 交付
1. **模型路由**：`auto|local|cloud`（env/config），按任务类型/延迟/隐私/成本选择；云失败自动切本地；本地失败明确降级；切换 <2s；trace 记录 route/decision/reason/latency/provider，不泄漏 key。
2. **本地 provider**：qwen2.5 工具调用（tools）或 prompt-based JSON tool fallback；超时/重试/流式；上下文 32768 上限；P95 本地 ≤8s。
3. **离线意图**：常见状态/诊断/文件/服务/沙箱/记忆查询不依赖模型；从 `/proc`、systemctl、文件、SME 生成结构化答案（带来源/缓存年龄）；缓存最近计划；不把 raw `cat` 当世界模型。
4. **降级 UX**：明确“离线/能力受限”，给可执行替代；不丢会话；失败可重试；D0/D1 离线自动，D2+ 仍走 W74 lease/确认，不得离线绕过。
5. **测试**：断网/DNS 失败/云 500/超时/429、本地 mock、切换 <2s、路由 trace、无会话丢失、核心意图集 ≥80%（mock/录制；真实 qwen 留 soak 后）；P95 本地 ≤8s（mock/实测）。
6. **文档/证据**：`docs/W77-OFFLINE.md`（路由表/降级矩阵/失败语义）；`reports/W77.md`（数字先行）；`fix-w77/`（STATUS、build/test、路由 transcript、trace sample、mock server、qwen eval 计划、md5）。

## 验收
- 断网核心意图 ≥80%（mock/录制；真实 qwen 标注待 soak 后）；P95 本地 ≤8s；切换 <2s；无会话丢失；trace route 完整。
- D2+ 离线仍走 lease/确认，0 绕过；全量测试 PASS/0 warning；不部署 VM。
- 报告如实写：qwen 1.5b 能力上限、真实评测待 soak 后、mock 与实测差异、云依赖残余。

## 完成定义
最终消息给出：路由模式/核心意图通过数、P95/切换数字、测试数字、真实 qwen 待办、未解风险、报告/证据路径。
