# W77c-1 控制台澄清协议 验收报告

日期：2026-10-22 02:40 +08
结论：**W77c-1 主会话独立验收通过**。clarify 工具/TTY 菜单/非 TTY CLARIFY_REQUIRED/
确定性歧义检测/同轮副作用抑制/测试全部通过；**未部署到生产 VM**，alpha.10 交付物未改动。
W77c-2（API pending/resume + session/nonce）仍待做。

## 1. 交付

- `clarify` 工具：channel `interaction`，risk R，danger D0，domain `sysadmin`；
  kind `intent|scope|strategy|authorization|recovery`；2–4 选项，每项
  id/label/description/why/impact/rollback/danger；唯一 recommended（推荐项 why 必填）；
  default 可选但任一有效 danger D3/D4 时禁止；multi_select；header。
- TTY：推荐置顶/标注、why/影响/回滚子行、`[o]` Other、`[q]` 取消、最多 3 次重试、
  15 分钟超时按取消（绝不自动选 default）。
- 非 TTY：返回 `CLARIFY_REQUIRED` JSON（`nonce` 前缀 `cq-`、`expires_at[_ms/_iso]`、
  options、recommended、multi_select），停止本轮 ask，不执行待办动作。
- 澄清不是授权：clarify 不创建 lease、不调用 executor；D2+ 仍走 W74
  lease/CONFIRM_REQUIRED。
- 同轮安全：模型把 clarify 与任意其他工具放在同一轮时，其他工具**一律不执行**
  （TTY/非 TTY 一致），回填 `ERROR: not executed (clarify pending)`，答案后下一轮重试。
- 单次 ask 最多 2 问；超限返回错误要求模型直接推进。
- 确定性检测（默认仅 pre_retrieve/本地模型，`AIKERNEL_CLARIFY_DETECT=0` 可关）：
  服务 restart/stop/start 缺 unit；删除/清空无目标；候选唯一不提问。
- trace：`clarify_request` / `clarify_answer`（nonce/kind/选项/推荐/选择/status/attempts/
  elapsed_ms），无密钥。

## 2. 注册表/语料

| 项 | 值 |
|---|---|
| tools.json | **151**（+clarify），names sha 由生成器断言 |
| tools.openai.json | 151，含 clarify |
| tools-sandbox.json | **7**，**无 clarify**（worker 不得向人提问） |
| seed | **167** 行（+clarify 语料） |
| capability audit | 注册/实现差异 **0（151/151）**，P0=0 |

## 3. 构建/测试

- clean build（flock，`make clean && make -j1`）RC=0；
  `ai`/`aikernel-shell` md5 **`77352ce3646d8f5643a941bba1556293`**；
  `--version 0.1.0-alpha.10.0`（W77c 功能，未 bump 版本）。
- `make -C tests test` **RC=0**，0 个 `RESULT: FAIL`；
  `test_clarify` **83 pass / 0 fail**；lease 89/0、gate 98/0、desktop 56/0、
  W77 route 53/0、offline 31/0、offline_gate 18/0、sysctl ALL PASS。
- `make -C tests test-e2e` **RC=0**：真实 `ai` 二进制 + mock OpenAI 服务，
  **9/9 PASS**：
  - 非 TTY：rc=0、CLARIFY_REQUIRED、header、why、**只发 1 次模型请求**（停止）。
  - PTY：rc=0、菜单显示推荐/子行、选择 2、CLARIFY_ANSWER 回填、终答、正常退出。
- 安全边界：D3/D4（含选项级/继承）禁止 default；推荐项 why 必填；D3/D4 选项
  impact/rollback 必填；同轮其他工具抑制；clarify 不建 lease。

## 4. 指标（小样本，记录口径）

| 指标 | 值 | 说明 |
|---|---|---|
| 歧义检测漏问率 | **0/2** | 服务缺 unit、破坏无目标均提问 |
| 不必要询问率 | **0/5** | 明确 unit、名词“启动时间”、唯一服务、明确路径、唯一安全根均不问 |
| 推荐接受率 | 0/1（E2E 选了 sshd） | 小样本，不作硬门槛 |
| 澄清后成功率 | 1/1（E2E 终答成功） | 小样本 |
| 平均问题数 | 1 | E2E；max 2 由单测覆盖 |

注：指标目前来自 `test_clarify` 的检测器用例 + 1 条 E2E，不是生产语料统计；
W77c-2/后续用真实会话扩样本。

## 5. 残余/未解

- **W77c-2**：非 TTY 只返回 JSON，无 pending store/resume；nonce 仅元数据。
  API `/ask` 仍把 stdout 包进 `answer`，共享 default session，无法安全回答。
  需要：tagged stderr event、`status/clarify` envelope、`POST /clarify`、
  nonce 绑定/过期/单次消费、session id+锁、`stdin=DEVNULL`。
- 检测器只覆盖服务/破坏两类；多文件匹配、约束冲突、范围过大未做。
- 检测器默认仅本地 pre_retrieve；云模型依赖自己调用 clarify。
- TTY 取消/超时后结束本轮，用户需重新下指令（安全优先）。
- 未部署 VM；alpha.10 factory/ISO/VM 仍是 547675/8b9513/150/166，未被本波改动。
- 顶层 `ai` 是 `aikernel-shell` 的符号链接；下一版打包需确认安装为常规文件
  （alpha.10 安装脚本把 shell 复制到 ai/shell 两处，部署时应继续这样做）。

## 6. 证据

- `longterm/evidence/w77c/{build-final.log,test-final.log,test-clarify.log,clarify-e2e.log,clarify-e2e.json,W77C1-MANIFEST.txt}`
- L1：`~/mbedtls-trim-evidence/logs/fix-w77c/`
- 设计/API 方案：`reports/W77C-DESIGN.md`
- 代码：`shell/commands/ask_clarify.c/.h`、`shell/commands/cmd_ask.c`、
  `tools/gen_registry.py`、`tests/test_clarify.c`、`tests/test_clarify_e2e.py`、
  `trace/ai_trace.c`、`include/ai_trace.h`。

## 7. 下一步

1. **W77c-2**：API 集成（事件通道/响应 envelope/`POST /clarify`/pending store/
   session id+锁/`stdin=DEVNULL`），然后部署 W77c 到 VM 并跑 50/workday 新门禁。
2. 之后 **W77d** 本地模型生命周期。
