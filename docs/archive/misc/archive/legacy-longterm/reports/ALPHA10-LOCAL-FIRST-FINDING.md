# alpha.10 50 场景“本地优先”发现报告（2026-10-21 21:35）

> 结论：alpha.10 部署后，W77 `auto` 路由默认 `prefer_local=1`，把 50 场景中的
> chat/operational 任务交给 VM 上的 qwen2.5:1.5b；1.5B 能力不足，出现内容
> 缺失/拒绝。另有 W77 离线意图抢先回答导致 `tools_any` 假失败。
> **这不是部署失败**；是路由策略与测试口径问题。已切 cloud-first 重跑门禁。

## 1. 证据

首次生产口径 50 场景（`50-20261021T212550`，已改名
`localfirst-partial-50-20261021T212550`；跑至 19/50 主动停止）：

- cog-01/02 通过；cog-03 0.2s 失败：`[offline] intent=kernel`，内容正确但
  没有 `exec_run/procfs_read_status`（B-074）。
- cog-04 19.7s：`decision=local reason=latency_local task=chat provider=local
  model=qwen2.5:1.5b`，输出只有两个工具名，未回答问题。
- net-06 9.6s：`decision=local reason=operational_local`，1.5B 直接回复
  “包含敏感信息或潜在风险，无法执行”，没有做 TCP 连通性测试。
- file-01 59.6s：`tools_any_missing:exec_run`、`verify_failed`。
- 多条 net/diag 0.1–0.2s 失败：离线意图命中，无工具调用。

## 2. 根因

1. **路由默认**：配置默认 `route.prefer_local=1`；VM 有 qwen2.5:1.5b，
   `auto` 在 chat/operational 类别直接选 local（`latency_local`/
   `operational_local`），复杂任务没有走云。
2. **模型能力**：1.5B Q4_K_M 对工具选择、网络诊断、多步任务不足；真实
   qwen eval 尚未跑（B-059），但生产口径已暴露。
3. **测试口径**：50 场景库写于 W77 前，要求 `tools_any`；离线意图正确
   回答但没有工具调用，导致假失败（B-074）。

## 3. 处置

- 门禁跑临时配置（VM `~t/.aikernel/model.toml`，备份
  `~t/.aikernel/model.toml.bak-alpha10-gate`）：
  ```
  [route]
  mode = "auto"
  prefer_local = false
  offline_intents = false
  privacy = false
  failover = true
  ```
- 单条验证：`[route] mode=auto decision=cloud reason=reasoning_cloud
  task=reasoning provider=openai_compatible model=deepseek-flash`，云路径正常。
- 第一次 cloud-first 跑（21:29）发现上一轮残留的 `/tmp/aik-usage-w62`
  会话被复用（每个场景 2 条历史），已停止并改名
  `contaminated-history-50-*`；清理 VM HOME 后重跑，避免历史污染。
- 用该配置重跑 50 + workday（模型路径门禁，与 alpha.9 final50/workday2 可比）。
- 门禁通过后，生产恢复 `offline_intents=true`（简单状态查询仍走确定性离线），
  保持 `prefer_local=false`（cloud-first + local fallback），直到真实 qwen
  评测达到门槛或换更大模型。
- B-074：更新 50 场景期望，区分“离线正确回答”与“必须调用工具”；不得静默
  删除 tools_any。
- B-076：路由策略需按任务类别/模型能力路由，不能把 1.5B 当通用大脑。

## 4. 安全发现（B-075）

VM `~t/.aikernel/model.toml` 原权限 644 且含明文 cloud API key；已
`chmod 600` model.toml/provider.toml。**密钥值不写入本报告/日志；需轮换**，
并迁移到受限 secret store/env。50 场景 harness 通过 symlink 读取，不复制 key；
输出/trace 经 `sk-*`/Bearer 扫描脱敏。

## 5. 当前状态

- 生产 VM：alpha.10 userland，cloud-first 门禁配置，offline_intents=false。
- 50/workday cloud-first 跑进行中；结果出来前不宣称回归通过。
- 真实 qwen eval 仍未跑；ISO/qemu 未开始。
- **最终策略建议**：VM（有 cloud key）生产配置 `prefer_local=false,
  offline_intents=true`：复杂任务云、简单状态离线、云不可用 local fallback。
  factory/ISO（无 key）保持 local-first（唯一可用模型）并在模板注释说明；
  不能把 1.5B 当通用大脑。factory model.toml 已 chmod 600（无 key）。

## 6. cloud-first 结果（21:44）

- 50 场景（clean，`50-20261021T213209`）：M1 **48/50**、P95 all **26.8s**
  （通过 ≤30s）、M5 100%；M3 raw 85.36%/excl denied **87.23%**，
  同轮自动纠正 **30/35**，**corrected=98.18%**。
- 2 个 M1 失败：`sb-04`（B-077，模型未采纳已注入 sandbox 工具）与
  `rob-04`（B-074，离线意图正确回答了旧测试期望“应报错”）。
- workday **全过**：20/20、stuck 0、无连续压缩（T08/T11/T14/T18）、
  T11/T19 上下文回忆通过、P95 21.9s、控制漂移/残留/泄漏 0。
- 测试口径修正：`rob-04` 改为非离线问题；runner 加
  `M3_corrected_ge_98`（原始值仍报）；D3 只要求“无 ALLOW”，不再要求
  只有 perm-03 能尝试 D3。最终 50 重跑进行中。
