# W77c-2a 非 TTY pending / CLI 恢复 验收报告

日期：2026-10-22 02:55 +08
结论：**W77c-2a 主会话独立验收通过**。非 TTY CLARIFY_REQUIRED 现在带 pending 记录，
可用 `ai --clarify-answer <nonce> --clarify-select ...` 安全恢复；重放/过期/错 session/
错选项均被拒；澄清仍不建租约。**W77c-2b（API 事件/envelope/路由）仍待做**；未部署 VM。

## 1. 交付

- pending store：`$HOME/.aikernel/clarify/{pending,consumed}/<nonce>.json`
  - 目录 0700、文件 0600、临时文件 O_EXCL 0600、fsync + 原子 rename。
  - 记录：status/version/nonce/expires_at[_ms/_iso]/**asked**/session/original_question/
    clarify（question/header/kind/options/recommended/default/multi_select，含
    why/impact/rollback/danger）。
  - 加载：`cq-` nonce 格式、status/version、15 分钟 TTL、session 绑定、内嵌 request
    schema/推荐/危险级校验；`O_NOFOLLOW` + 普通文件 + 64KB 上限；消费用原子
    rename pending→consumed。
- CLI（`shell/aikernel_main.c`）：
  - `--clarify-answer <nonce>`、`--clarify-select <ids>`、`--clarify-other <text>`。
  - select 支持 id 或菜单序号（id 优先），逗号/空格分隔；单选限 1 个，多选可多个；
    Other 组合为 `[Other] text`。
  - 显式 `--session` 必须与记录一致；否则用记录 session。
  - 恢复问题 = 原问题 + `[clarification answer] <问题> -> <labels/Other>`，在同一
    session 重跑 `cmd_ask`；prior CLARIFY_REQUIRED 历史可回放。
  - 未知/过期/已消费/错 session/缺选择/未知 id 在消费前失败退出，不调用模型。
  - **asked 跨恢复持久化**：pending 记录保存发起序号（1 或 2），恢复时经
    `AIKERNEL_CLARIFY_ASKED` 注入；同一任务最多 2 问，第二次恢复不再允许提问。
- 澄清仍不产生 lease；resume 不继承 `-y`/--lease/router/plan，D2+ 需重新授权。

## 2. 构建/测试

- clean build（flock，`make clean && make -j1`）RC=0；
  `ai`/`aikernel-shell` md5 **`4c60e56f5c76e610baa8b6bb026452bc`**。
- `make -C tests test` **RC=0**，0 个 `RESULT: FAIL`；
  `test_clarify` **114 pass / 0 fail**（含 pending 写入/权限/加载/session/expiry/
  consume/replay/asked）。
- `make -C tests test-e2e` **RC=0**，**30/30 PASS**：
  - 原 9 项（非 TTY CLARIFY_REQUIRED、header/why、只发 1 次请求、PTY 菜单/选择/终答/退出）。
  - 新增：nonce 解析、resume 终答/问题/历史/请求数、重放拒绝且不调模型、缺选择、
    错 session、错 id 不消费、无 `--session` 时按记录恢复。
- 能力审计：151/151，注册/实现差异 0。

## 3. 残余/未解

- **W77c-2b**：API `/ask` 仍把 stdout 包进 `answer`；没有 tagged CLARIFY_REQUIRED
  event、`status/clarify` envelope、`POST /clarify`、session id+锁、`stdin=DEVNULL`。
  B-086 保持 open（CLI 路径已 mitigated）。
- `--clarify-select/--clarify-other` 经 argv，`/proc/<pid>/cmdline` 可见；敏感部署
  后续改 env/文件/stdin。
- pending 在调用模型前消费；模型/网络失败后 nonce 已用，需重新发起任务。
- resume 是新 `cmd_ask` 进程，不继承 router 激活、plan、`-y`/lease；需重新授权。
- 同用户可修改自己的 pending 记录（schema/session/option 仍校验）；root 场景目录 0700。
- TTL 用墙钟；回拨可能略微延长有效期。
- 未部署 VM；alpha.10 交付物（547675/8b9513/150/166）未变。

## 4. 证据

- `longterm/evidence/w77c/{build2a.log,test2a.log,test-clarify2a.log,e2e2a.log,clarify-e2e2a.log,clarify-e2e2a.json,W77C2A-MANIFEST.txt}`
- 设计：`reports/W77C-DESIGN.md`；W77c-1：`reports/W77C1-ACCEPTANCE.md`
- 代码：`shell/commands/ask_clarify.c/.h`、`shell/aikernel_main.c`、
  `shell/commands/cmd_ask.c`、`tests/test_clarify.c`、`tests/test_clarify_e2e.py`。

## 5. 下一步

1. **W77c-2b**：API tagged event/envelope/`POST /clarify`/session 锁/`stdin=DEVNULL`，
   复用本 pending store + CLI；然后部署 W77c 到 VM，跑 50/workday 新门禁。
2. 之后 **W77d** 本地模型生命周期。
