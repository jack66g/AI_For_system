# W77 主会话独立验收结果（本地大脑/离线）

- 日期：2026-10-21 00:45 +08:00（L1 时间）
- 结论：**W77 实现与确定性离线层通过主会话验收**；真实 qwen2.5:1.5b 的 P95/成功率按计划留 soak 后（条件项）。
- 未部署生产 VM；未在 VM 跑重推理；tools 150/8 未变。
- 版串说明：本报告测试的 `f4c21163` 当时仍报 `alpha.8.0`；2026-10-21 10:33 已修 B-071，最终 alpha.10 binary 为 `4e80e9d6`（B-071）→ `12ba538f`（B-077 preactivation）（`--version` alpha.10.0），全量测试已重跑 RC=0。

## 1. 独立构建/测试

- `flock` + `make clean && make -j1`：RC=0，0 warning；binary md5 `f4c2116309f3a2906f55b1ce4f834efb` 可复现。
- 全量 `make test`：**33/33**（30 既有 + 3 新增）；`test_w77_route` 53/0、`test_w77_offline` 31/0、`test_w77_offline_gate` 18/0；`test_lease` 89/0、`test_lease_gate` 98/0、`test_desktop_tools` 56/0；manifest 150/150 ALL PASS。
- `test_w77_e2e.py` 独立复跑：**30/0**；离线意图 0 模型请求；DNS/云 500/429/断连/超时均切本地；P95 mock 107ms；switch_ms 0；本地 tools=7/num_ctx=32768/流式/tool_calls 闭环；trace 无 key。
- 离线意图确定性集 **30/30=100%**（17 类；状态/内存/磁盘/负载/服务/日志/文件/沙箱/租约/记忆/计划/路由/配置/网络/内核/uptime）。
- 路由隐私约束：`privacy=1` 强制本地（即使 forced cloud）；本地不可用→明确离线，不发云。
- 路由/离线不绕过租约：auto/local/cloud × D1/D2/D3/D4/-y **18/0**，D2/D3 仍确认、`-y` 仅 D2。
- 真实失败时延：云 500 195ms、429 194.6ms、DNS 165.9ms、断连 193.6ms；云读超时总 30.26s（客户端固定 30s；切换 0ms）。

## 2. 生产零变更

- VM `/usr/local/bin/ai`/`aikernel-shell` 仍 `aa58b09f`；tools 仍 `a44f4045`/`e7f909d6`；uptime 连续、0 failed；未部署/未重启/未跑重推理。
- `AIKernel/**`/`sandbox/**` 0 变更；tools.json md5 `8c663baf`（150/8）与 W76 一致；W77 未改工具面/desktop/lease 核心。

## 3. 条件项/未解风险

- **真实 qwen2.5:1.5b 未跑**：L1 有权重（~941MB），ollama 未启动；soak 后按 `fix-w77/qwen-eval-plan.md` 跑 20 个非离线任务 + 15 个工具调用任务，替换 mock P95/成功率。当前本地 P95 108.6ms/107ms 是 mock，不是真机结论。
- 云读超时总 30.26s（云客户端固定 30s；切换本身 0ms）；用户感知仍是 30s 后才降级。
- 非流式云错误 status 丢失，runtime 用 error.message 数字边界推断；无状态码退化 `api_error`，仍会切本地。
- SME 不可用时记忆查询只降级到“最近计划”，不伪造记忆。
- VM 未部署 `[local].enabled`/ollama/32768 配置；部署后门禁复核。
- qwen 1.5B 能力上限；mock ≠ 真机；工具调用真实成功率可能低于 mock。

## 4. 下一步

1. W76b：桌面 demo 打包进 factory/ISO/systemd（127.0.0.1:8091），生产 VM/ISO 才有一等桌面。
2. soak 结束（2026-10-21T21:25）：W74+W76+W77 部署 + seed166 + 50 场景/workday + 真实 qwen 评测。
3. 全部通过后构建 alpha.10 ISO。

## 5. 证据

- `~/aikernel-longterm/reports/W77.md`；`longterm/docs/W77-OFFLINE.md`
- `fix-w77/`（build/test、e2e-result、route transcript、trace sample、mock、qwen plan、md5、diff、orig）
- 主会话：`fix-w77/main-accept/`（build/tests/e2e）
- 代码：`runtime/ai_route.c`、`local/offline_intent.c/.h`、`cmd_ask.c`、`config_manager.c`、`runtime.c`
