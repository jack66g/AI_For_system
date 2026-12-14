# W77c-2b 验收报告：API 结构化澄清集成

- 日期：2026-10-22
- 结论：**W77c-2b L1 验收 PASS**；随后已 bump **alpha.11.0**
  （binary `adb71f65…`）并部署生产 VM，见 `reports/ALPHA11-RELEASE.md`
- 版本链：W77c 源码树；验收时 binary
  `9decb63c70ae1361b9f638d8ef2af1cd`；`api/aikernel-api`
  `e007a7d9d9e8cd9e81ec977d92bd9056`
- 计数：tools **151**（desktop 20、clarify 1）、domains 8、seed **167**
- 验收时生产 VM 零变更：`547675eb…` / API `dffa0818…` / boot_id
  `be478eca-3d85-4d2a-afc7-d247c0fab8e1`；failed 0；
  `prefer_local=false`、`offline_intents=true`；0 lease、0 pending
- 验收时 alpha.10 冻结未动：factory `547675eb…`；ISO
  `8b951320a4c567c67c1c52a4605945cd`；alpha.11 发布后已刷新为
  factory `5f26e2bf…`、ISO `550c003d…`（见 ALPHA11-RELEASE）

## 1. 交付

### 1.1 shell 可信事件通道

- `ask_clarify_event_tag_init()`：启动时读取 `AIKERNEL_EVENT_TAG`，
  只接受 `[A-Za-z0-9._-]{1,64}`；**读取后立即 unsetenv**，后续工具
  子进程不可见；非法 tag fail closed（进程直接报错退出）。
- `ask_clarify_emit_event()`：仅非 TTY 澄清时向 stderr 写**恰好一行**
  `AIKERNEL_EVENT <tag> {CLARIFY_REQUIRED JSON}`；JSON 含换行/回车
  则丢弃；`ask_clarify_state.event_sent` 保证单轮最多一行。
- 事件不是授权：不创建 lease、不设置 confirm nonce、不执行动作。

### 1.2 问题/回答不进 argv

- 新增 `ai -p -`：从 `AIKERNEL_PROMPT` 读取完整问题（保留空格/换行），
  作为单个 argv 传给 `cmd_ask`；随后 unsetenv。
- 新增 `AIKERNEL_CLARIFY_SELECT` / `AIKERNEL_CLARIFY_OTHER` 环境入口；
  shell 复制后立即 unsetenv，恢复 ask 的工具子进程不可见。
- `/proc/<pid>/cmdline` 现在只含 `-p -`、nonce、session，不含问题、
  选项或 Other 文本。

### 1.3 API v3（`api/aikernel-api`）

- `POST /ask`：
  - 每次请求生成 128-bit tag，注入 `AIKERNEL_EVENT_TAG`；
  - 调用 `ai -p - -s <session>`，`stdin=subprocess.DEVNULL`；
  - 只解析匹配 tag 的 stderr 行；多行/坏 JSON/非法事件 -> 502；
  - 200 envelope：`{"status":"ok|clarify_required","session":"api-...",
    "answer":...,"clarify":{...}}`；
  - clarify 用 HTTP 200，`answer` 为规范渲染文本（问题/选项/推荐理由/
    回复示例），**不把原始 CLARIFY_REQUIRED JSON 当最终答案**；
  - 已消费/过期/pending 缺失或 session 不一致 -> 502（事件与状态
    不一致 fail closed）。
- `POST /clarify`：
  - body `{"nonce":"cq-...","session":"api-...","selection":[...],
    "other":"..."}`；selection 支持选项 id 或菜单序号；
  - 未知 404、过期 410、已消费 409、session 不匹配 409、非法选项/
    缺选择 400；
  - pending 记录由 API 只读探针校验（0600、O_NOFOLLOW、≤64KiB、
    status/version/nonce/session/TTL），shell 的 C pending_load/consume
    仍是权威（原子 rename、单次使用）；
  - 同一 session 串行锁；不同 session 可并发；
  - 回答经环境变量传入，不进 argv；返回同一 envelope；二次澄清
    同样以 tagged event 返回。
- 会话：API 生成 `api-<32hex>` 或接受同前缀 session；拒绝 `default`
  共享会话；per-session 锁表有上限。
- 安全：`ai_env()` 显式移除 `AIKERNEL_ASSUME_YES` /
  `AIKERNEL_CONFIRM_NONCE` / 事件与澄清环境残留；审计只记
  question 长度、nonce 前缀、选项数/选择数/danger，不记问题/
  答案全文。
- 版本：`API_VERSION=3`，`Server: AIKernelAPI/3.0`。

### 1.4 审计基准修复（W77c-1 遗留）

- `tools/audit_capabilities.py` 的 `EXPECTED_TOOL_NAMES_SHA256` 仍为
  150 工具哈希，导致 `--check` 失败；已更新为 151 工具哈希
  `52cbbc49…`。
- `docs/OBSERVABILITY-MATRIX.md` 工具/seed 行更新为 151/167 并写入
  clarify。

## 2. 验收证据

| 项 | 结果 | 证据 |
|---|---|---|
| clean build | RC=0；`ai`/`aikernel-shell` 同 md5 `9decb63c…` | `fix-w77c/build-w77c2b.log` |
| 全量 C 测试 | `make -C tests test` RC=0 | `fix-w77c/tests-w77c2b.log` |
| clarify 单测 | **121 pass / 0 fail**（新增 7 条事件通道断言） | 同上 |
| 既有 console E2E | **30/30**（非 TTY + PTY + pending/resume/replay） | `fix-w77c/e2e-w77c2b.log` |
| API mock 集成 | **33 pass / 0 fail** | `fix-w77c/api-test-w77c2b-r4.log` |
| API 真 shell E2E | **21/21**（真实 ai + mock OpenAI） | `fix-w77c/api-e2e-w77c2b-r2.log` |
| 能力审计 | `audit_capabilities.py --check` **PASS**；151/151、desktop 20/20、seed 167 | `fix-w77c/audit-w77c2b-r2.log` |
| 注册表 manifest | ALL PASS（原样/改名/删/加/删一加一） | 本轮运行 |
| 语料别名 | PASS（含 memory 区头同义问法） | 本轮运行 |

API mock 覆盖：tagged event 解析/伪造事件拒绝、ok+clarify 两种
envelope、session 生成/拒绝 default、pending 0600、错 session、
错选项、缺选择、未知/过期/已消费、渲染 answer 不含裸 JSON、
同 session 并发串行、stdin=DEVNULL、无 confirm/assume 环境、
问题/回答不出现在 argv。

API 真 shell E2E 覆盖：`/ask`（`-p -` + 环境问题）→ clarify 工具 →
非 TTY tagged stderr → `clarify_required` → `/clarify`（环境选择）→
shell 原子消费 pending → 同 session 恢复 → 最终答案；错 session
不消费/不调模型；重放 409/不调模型；会话历史保留
CLARIFY_REQUIRED。

## 3. 安全性质

- 澄清不产生 lease：`test_clarify` 的 `test_no_lease` PASS（0 lease
  文件、last_lease 为空）。
- D3/D4 仍需 Principal `/lease confirm`；API 不设置
  `AIKERNEL_CONFIRM_NONCE`/`AIKERNEL_ASSUME_YES`。
- 事件 tag 读取后 unsetenv，工具子进程无法伪造可信事件；事件只
  用于“非 TTY 澄清”通道，不是权限凭据。
- 回答文本经环境传递，不出现在 argv；pending 0600、O_NOFOLLOW、
  单次消费、15 分钟 TTL、session 绑定。
- 审计不落问题/答案全文，只落长度/前缀/计数/danger。

## 4. 未部署与残余风险

- **验收时未部署**：W77c-2b 验收时 production 仍是 alpha.10
  `547675eb` + API `dffa0818`；验收后 alpha.11.0 已部署
  `adb71f65`/API `e007a7d9`（boot_id 未变，见 ALPHA11-RELEASE）。
- 下一版必须 **shell 与 API 同步升级**：旧 shell 不支持 `-p -`，
  新 API 的 `/ask` 会退化为字面问题 `-`；旧 API 遇到新 shell 的
  tagged event 会忽略并按原样返回 stdout。
- 旧客户端忽略 `status` 时仍可读 `answer`（clarify 为渲染文本，
  不是裸 JSON）。
- 二次澄清路径（`/clarify` 再次返回 clarify_required）与首次共用
  同一解析/校验代码；shell 的 max 2 由 W77c-2a 单测覆盖，本轮
  live E2E 只跑了一次澄清。
- 事件 tag 防的是模型输出/工具输出伪造，不是同 uid root 进程的
  主动读环境；shell 已在执行工具前 unsetenv。

## 5. 下一步

1. 版本 bump（建议 alpha.11.0 或 alpha.10.1，报告中明确）。
2. factory refresh（binary 151/167/desktop20/sandbox 7）、API 打包、
   qsmoke/ISO 断言更新；不覆盖 alpha.10 证据。
3. 宿主中转部署 VM（逐件 md5、不重启、备份旧件、model.toml 600），
   部署后 `/ask` clarify + `/clarify` + replay 冒烟。
4. 新门禁：50/workday + clarify 场景 + 指标；qemu 四件套；
   通过后才可宣称下一版达标。

## 6. 证据索引

- Windows：`longterm/evidence/w77c/`（日志、API/tests 源码、
  `w77c2b-EVIDENCE-MANIFEST.md5`）
- L1：`~/mbedtls-trim-evidence/logs/fix-w77c/`
- 备份：`~/w77c2b-backup-20261022T095343/`
