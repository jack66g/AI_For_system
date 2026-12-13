# W77d 设计：本地模型生命周期（客户可替换、同能力、无特权差异）

> 状态注记（2026-10-23，alpha.12.0）： 本文为初版设计快照，含“1.5B 占位/预装、local_model_* 工具命名”等前提；**战略已于 2026-10-23 重塑**（移除预装、云端优先、`aik model` 生命周期 + `model_*` 总线工具 D0/D1/D2），实现契约见 `W77D-DESIGN-ADDENDUM.md`，结果见 `W77D-IMPL.md`/`ALPHA12-RELEASE.md`。

- 日期：2026-10-22
- 状态：设计 + 只读硬件盘点完成；实现待下一棒
- 上游：W77c/alpha.11.0 已发布（clarify + API v3）；B-059 1.5B 工具评测
  仍 FAIL，仅作占位
- 原则：本地模型与云端模型拥有**同一套系统能力、工具、lease、审计**；
  模型大小/硬件是路由策略，不是权限上限。AI 识别需求、申请 lease；
  人授权；系统执行并留痕。

## 1. 目标 / 非目标

**目标**

1. 客户可替换本地模型（0.3B/0.5B/1.5B/3B/7B 量化），AI 自己完成
   list/install/benchmark/switch/rollback/remove。
2. 模型 manifest 是唯一事实源：来源、量化、上下文、大小、哈希、
   能力/基准、隐私、回退顺序；安装/切换可审计、可回滚。
3. 大下载/磁盘变更走 D2/D3 lease；AI 申请、Principal 确认；
   API/CLI 不自我授权。
4. 本地/云同工具面、同 lease、同审计；按任务/能力路由，不按
   “本地=降级”。benchmark 不达标自动回退云端（可配置）。
5. 1.5B 作为占位；专用小模型（如 0.3B/0.5B 运维域）可成为某域主脑。

**非目标**

- 本波不把 1.5B 训到达标（B-059），不做微调/蒸馏；只做生命周期与
  评测框架。
- 不引入 GPU 依赖；无 GPU 时 CPU 量化模型可用即可。
- 不改变内核/沙箱内部；不把本地模型做成“受限模式”。

## 2. 生产目标机盘点（2026-10-22，只读）

证据：`longterm/evidence/w77d/w77d-hardware.json`
（`w77d_inventory.py`，VM `~t/w77d-hardware.json` 600）

- CPU：8 vCPU，13th Gen Intel i9-13900HX，AVX2 + AVX-VNNI，无 AVX-512
- RAM：7.74 GiB（可用 7.35 GiB），Swap 2 GiB
- GPU：**无 PCI GPU / 无 nvidia-smi**
- 磁盘：`/` 31G，已用 5.2G，可用 **24.1 GiB**
- Ollama：active，`qwen2.5:1.5b`（986 MB，`/var/lib/ollama/models`），
  `OLLAMA_CONTEXT_LENGTH=4096`，`OLLAMA_NUM_PARALLEL=1`，
  `OLLAMA_KV_CACHE_TYPE=q8_0`
- 模型配置：`[local] enabled=true`、`base_url=127.0.0.1:11434/v1`、
  `model=qwen2.5:1.5b`；生产 `prefer_local=false`、
  `offline_intents=true`、`failover=true`
- 估算上限（仅估算，非基准）：Q4 约 **7B** 参数可放入 RAM，
  但 CPU 推理慢；0.3B/0.5B/1.5B/3B 更现实。无 GPU，7B 只作
  “能装/能跑”候选，不作默认运维主脑。

## 3. Manifest（唯一事实源）

路径：`/var/lib/aikernel/models/manifest.json`（0600 root）；
模型文件目录由 provider 管理（Ollama `/var/lib/ollama/models` 或
客户自备目录）。manifest 不含任何 API key。

```json
{
  "schema": "aik-local-model/1",
  "updated_at": "2026-10-22T11:30:00+08:00",
  "hardware_fingerprint": "sha256:cpu+ram+gpu+disk-class",
  "models": [
    {
      "id": "qwen2.5:1.5b",
      "display_name": "Qwen2.5 1.5B (placeholder)",
      "provider": "ollama",
      "source": {"type": "registry|file", "uri": "<opaque>",
                 "sha256": "<file or manifest hash>"},
      "quant": "Q4_K_M",
      "params_b": 1.5,
      "context": 4096,
      "size_bytes": 986066891,
      "privacy": "local-only",
      "capabilities": {"chat": true, "json": true, "tools": false,
                       "ops": "weak", "reasoning": "weak"},
      "benchmark": {"suite": "aik-local-bench/1", "pass": false,
                    "tool_ratio": 0.20, "p95_s": 13.44,
                    "measured_at": "2026-10-21T..."},
      "fallback": ["cloud"],
      "status": "installed|benchmarked|active|disabled|removed",
      "installed_at": "...", "last_used_at": "...",
      "lease_id": "<issuing lease>"
    }
  ],
  "active": {"chat": "cloud", "operational": "cloud",
             "reasoning": "cloud", "local_fallback": "qwen2.5:1.5b"}
}
```

- `id` 唯一；`sha256` 必填（file/模型 blob）；安装前校验。
- `context` 必须与 provider 启动参数一致（当前 Ollama 4096；shell
  `ctx_len=32768` 是会话预算，不是模型上下文，需在 UI 明示差异）。
- `capabilities` 由 benchmark 写入，不靠模型自报；`tools=false` 的
  模型不得承担工具型任务（路由回 cloud/离线意图）。
- `status=removed` 只做墓碑；删除模型文件是独立 D3 动作。

## 4. 工具面（7 件，D0/D1/D2/D3）

| 工具 | risk/danger | 作用 | lease |
|---|---|---|---|
| `local_model_hardware` | R/D0 | CPU/RAM/GPU/VRAM/磁盘/模型容量估算 | 无 |
| `local_model_list` | R/D0 | 读 manifest + provider 实际模型 + active/能力 | 无 |
| `local_model_install` | W/D2-D3 | 下载/导入、哈希校验、写 manifest；大文件/磁盘变更 D3 | D2 短租约可装小模型；>2GiB 或改系统目录 D3 |
| `local_model_benchmark` | W/D1 | 跑标准套件（文本/JSON/工具/运维）写回指标 | D1；只写 manifest/temp |
| `local_model_switch` | W/D2 | 切换 active/route 配置，保存上一版快照 | D2；D3 不必要 |
| `local_model_rollback` | W/D2 | 恢复上一 active/manifest 快照 | D2 |
| `local_model_remove` | W/D3 | 删除模型文件/墓碑；磁盘不可逆 | D3 必须 Principal 确认 |

共同规则：

- 全部走 executor/registry，与云模型相同；本地模型调用这些工具时
  同样需要 lease，不因“本地”降级或提权。
- 安装/删除的确认面板给：模型 id、来源、大小、目标目录、哈希、
  预计磁盘余量、回滚方式、lease id。
- 禁止把 token/key 写入 manifest/日志/trace；来源 URI 可脱敏。
- 工具失败必须结构化（`E_PARAM_*` / `E_LEASE_*` / `E_DISK_*`），
  不静默回退。

## 5. 生命周期状态机

```
discovered -> validated -> installed -> benchmarked -> active
                                  \-> disabled
active -> rolled_back -> (previous active)
any -> removed (D3, tombstone)
```

- `install`：解析来源 -> 校验哈希/大小/磁盘余量 -> 下载/导入 ->
  写 manifest（status=installed）-> audit/trace。
- `benchmark`：固定套件（至少：中文摘要、JSON 结构化、2 个只读
  工具调用、1 个 D1 文件写、1 个服务状态）；记录 `tool_ratio`、
  `json_ok`、P95、失败样例；不达标 `pass=false`，不阻止安装，
  但默认不路由工具型任务。
- `switch`：校验目标 `benchmarked`；保存旧 `active` 快照；写
  `[models.local] model`/route；重启/重载 provider（若需要）；
  smoke 一次；失败自动 rollback。
- `rollback`：从快照恢复 active + provider 配置；audit。
- `remove`：D3；先 switch 走；删除模型文件（或 `ollama rm`）；
  写墓碑；保留 manifest 记录与审计。

## 6. 路由（本地/云同能力）

在 `runtime/ai_route.c` 现有 `privacy/prefer_local/failover/task`
决策上增加 manifest 事实：

1. 任务类别（chat/operational/reasoning）与所需能力（tools/json/ops）。
2. 候选模型 `capabilities` 是否满足；`tools=false` 的本地模型不得
   接工具型任务。
3. 隐私任务：`privacy=1` 只选 `local-only`；若本地无胜任模型，
   明确拒绝/询问，不静默出网。
4. 可用性/延迟/成本：本地可用且能力满足时可优先（策略
   `prefer_local`）；否则 cloud；云失败按 `failover` 切本地。
5. 任何模型都使用同一 executor/lease/audit；route trace 记录
   `target/model/capability/why`。
6. benchmark `pass=false` 只影响“能力满足”判定，不影响模型安装/
   列举/切换权限。

## 7. 文件集与实现计划

允许：

- 新增 `local/model_lifecycle.c/.h`（manifest 解析/校验/原子写/快照/
  provider 操作）。
- `tools/gen_registry.py` + 生成物：7 件工具（registry/seed/catalog）。
- `include/ai_config.h`、`config/config_manager.c`：manifest 路径、
  route 字段、模型列表接口。
- `runtime/ai_route.c`：capability 事实与路由。
- `tests/test_local_model_manifest.c`、`test_local_model_lifecycle.c`、
  E2E mock provider；`tests/Makefile`。
- 文档：`docs/LOCAL-MODELS.md`、本报告更新。

禁止：内核、沙箱内部、W76 desktop、API 鉴权模型；不改
`-y`/lease 语义；不把 key 落盘。

实现顺序：

1. manifest 读写/校验 + hardware/list（D0）。
2. install(file 来源优先；registry 可选) + D2/D3 lease + 哈希。
3. benchmark 套件 + 写回能力。
4. switch/rollback（快照+smoke+自动回退）。
5. remove（D3）+ 墓碑。
6. route capability 接入 + 本地/云同工具/lease 对照测试。

## 8. 验收

- **硬件/清单**：VM 盘点 JSON（已完成）；`local_model_list` 151+7
  工具注册、manifest 0600。
- **安装**：客户自备 file 源安装成功；sha256 不符拒绝；磁盘不足
  拒绝；D3 无 lease 时 CONFIRM_REQUIRED；`-y` 不绕过 D3。
- **基准**：1.5B 结果如实写 `pass=false/tool_ratio=0.20`；不因此
  阻塞安装；工具型任务路由回 cloud。
- **切换/回滚**：切换后 smoke 通过；注入 provider 500/模型缺失，
  自动 rollback 到上一 active；audit 有旧/新/原因。
- **删除**：D3 确认后删文件、写墓碑；未确认不删。
- **同能力**：本地与云在相同工具/lease 下完成同一只读任务；
  audit 记录模型 target，无权限差异。
- **无泄漏**：manifest/trace/日志/报告无 API key/password。
- **回归**：全量 tests RC=0；50/workday 不回归（本地仍
  `prefer_local=false`，除非显式切换）。

## 9. 风险

- 8GB RAM/无 GPU：7B Q4 可能可装但慢；默认 1.5B/3B；不承诺 7B
  生产吞吐。
- Ollama context 4096 vs shell 32k：长上下文任务会截断；manifest/UI
  必须显式显示。
- 模型供应链：哈希/签名/来源校验；registry 下载走 D3；不信任
  model 自报能力。
- benchmark 代表性问题：套件固定、可复现；1.5B 只作占位。
- 磁盘：24G 可用；安装/删除需预留；`local_model_remove` D3。
- B-059：1.5B 工具能力 FAIL 是已知事实，W77d 不掩盖；专用模型
  可用同一生命周期替换。

## 10. 当前进度与下一步

- 完成：只读硬件/模型盘点（`w77d_inventory.py` + JSON 证据）；
  本设计；生产 alpha.11.0 未变（无工具/配置改动）。
- 下一步（独立一棒）：按 §7 实现 manifest/list/hardware，再
  install/benchmark/switch/rollback/remove；主会话独立验收。
- 不在本波改 registry，避免打断刚发布的 alpha.11.0 交付物。
