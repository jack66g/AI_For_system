# user/ — 一方用户态程序（AI 运行时、控制台、桌面、服务与共享面）

本目录收全部一方用户态件：AI 运行时（OCC 会话与任务核心、模型与工具层、执行器、
沙箱）、文字控制台、桌面、输入法、系统服务、C 长期记忆服务和用户态共享面。
逐目录放置内容的真值见[工程文件树手册 §2](../../docs/tree/source-tree-handbook.md)；
模块间依赖只许向下、公共头文件唯一面在 `user/shared/include/` 的约定见手册 §4a
与 §5a；OCC 对外协议见 [OCC 协议 v0](../../docs/design/architecture/ai-runtime/occ-protocol-v0.md)。

| 子目录 | 内容 |
| --- | --- |
| `ai-runtime/` | OCC 入口、会话与任务核心（`occ/`）、模型层与传输（`runtime/`、`provider/`、`local/`、`cloud/`）、工具执行器与注册表正典（`executor/`，顶层 `tools.json` 等是其符号链接）、沙箱与 QEMU 夹具（`sandbox/`）、上下文压缩与观察（`context/`、`observation/`），以及策略、追踪、配置、语言表与旧执行器（`shell/`，已退役，不进构建与出厂） |
| `console/` | 文字控制台：VGA/串口启动与身份（`session/`）、文字界面与 PTY 夹具（`tui/`）、图形登录卡（`greeter/`） |
| `desktop/` | 原生 AI 操作台、超级画布与可选 X11 兼容件（`native/`）；回环 Web 桌面前端与 C 后端（`web-demo/`，冻结状态见 DEC-08） |
| `input-method/` | 输入法 `aikime/` 与调用契约（条件件构建） |
| `services/` | 系统服务：`aikctl/`（用户、策略、会话、配额、审计 CLI）、`aipd/`（影子与金丝雀）、`api/`、`automount/`、`event-stream/`（事件流）、`tls-gateway/`、`aik-auditd/` |
| `shared/` | 用户态共享面：`include/`（唯一公共头文件面）、`storage/`（JSON、SQLite、快照存储）、`audit/`、`lang/` |
| `sme/` | C 长期记忆服务及 `client/`、`config/`、`engine/`、`retrieval/`、`service/`、`space/` |

相关规范：[工程文件树手册](../../docs/tree/source-tree-handbook.md) · [树宪章](../../docs/tree/tree-charter.md) · [OCC 协议 v0](../../docs/design/architecture/ai-runtime/occ-protocol-v0.md)
