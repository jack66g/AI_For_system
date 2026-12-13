# W77d 实现契约（2026-10-23 战略重塑版）

在 `longterm/reports/W77D-DESIGN.md`（原设计）基础上按用户新战略重塑。原设计的
manifest/list/hardware → install/benchmark/switch/rollback/remove 骨架保留，
但**预装 1.5B 占位的前提作废**。

## 战略（用户拍板，不可偏离）

1. **移除预装 qwen2.5:1.5b**：ISO/工厂树不再捆绑任何模型权重；ollama 二进制与服务保留（按需安装用）。
2. **云端优先**：首次引导直接引导用户填云端大模型配置（endpoint/key/model），连通验证通过才算完成；本地模型变成"可选的后续步骤"。
3. **本地模型按需安装**：`aik model recommend/install/...` 或用户在对话里让云端大模型帮忙装（注册为能力总线工具）。
4. **推荐清单**：7B 级 + 讯飞星火 X2.5（原生 100 万 token 上下文，Apache-2.0）。

## A. 移除预装 1.5B 的连锁点（6 处，全部要动）

| # | 位置 | 动作 |
|---|---|---|
| 1 | `w7i-rootfs/var/lib/ollama/models/`（941MB blobs+manifests+metadata） | 删除（ISO 从 1.94GB 降到约 1.0GB） |
| 2 | `w7i-rootfs/usr/local/sbin/aik-reset` L64/L84 模板 | 去掉 qwen2.5:1.5b；出厂模板 [default]=cloud、[local].enabled=false、无本地模型名 |
| 3 | `w7i-rootfs/root/.aikernel/model.toml` 出厂副本 | 同上：cloud-first，本地段 enabled=false、model 留空/注释 |
| 4 | `agent/ai/tools/build_guest_initramfs.sh` | 去掉 qwen 引用（guest 测试 initramfs） |
| 5 | `agent/ai/shell/commands/cmd_onboarding.c`（onboard_model_local L300 等） | 见 B |
| 6 | `agent/ai/runtime/ai_route.c` ai_route_ensure_local_model L305 | 不再探测 qwen：无本地模型 → 保持 cloud 路由 + 离线走确定性层；绝不伪造本地可用 |

## B. onboarding 云端优先（cmd_onboarding.c 重排）

流程改为：语言 → setup-password → **云端配置（必经）** → 本地模型（可选）→ 完成。

- 云端步骤（原 onboard_model_cloud L336 强化）：
  - provider 预设列表（openai 兼容/custom + 常见：deepseek/qwen/doubao/glm 等，只预填 base_url 模板，**不内置任何 key**）；
  - base_url + api_key（隐藏输入，不回显）+ model 名；
  - **live 连通测试**：真实发一个 1-token 补全请求，成功才写入 model.toml；失败给原因（DNS/401/超时）并允许重试或跳过；
  - 跳过 = onboarding 未完成标记保留（.onboarded 不写），下次启动再引导；绝不静默假装配好。
- 本地步骤（改写 onboard_model_local）：不再"探测已装 ollama 就用 qwen"；
  - 提示"本地模型可选，可稍后 `aik model recommend` 或直接在对话里让 AI 帮你装"；
  - 选"现在装"→ 展示 top-3 推荐（硬件门控）→ 确认 → `model install`（D2 确认：多 GB 下载）→ 完成后可 `model switch local`；
  - 选"跳过"→ 正常完成 onboarding。
- 文案全部走 i18n（lang.c 中英双语）。

## C. `aik model` 生命周期（cmd_model.c 扩展 + 新文件 shell/commands/cmd_model_lifecycle.c 或并入）

子命令（shell 层，人可直接用；工具层见 D）：

- `model catalog`：读 `/usr/local/share/aikernel/model-catalog.json`，列出全量条目（名称/参数量/上下文/磁盘/RAM 门/标签/为什么推荐）。
- `model recommend`：硬件盘点（内存、磁盘空闲、GPU 有无、CPU 核）→ 目录过滤+排序 → top-3，每条给理由（含上下文长度、端侧适配）。硬件数据可复用 `harness/w77d_inventory.py` 的口径，但 C 侧要自读 /proc/meminfo、statvfs、/sys/class/drm 或 lspci 有无 GPU。
- `model install <name>`：D2（lease 或确认；多 GB 下载+写盘）→ 查目录 → `ollama pull <ollama_ref>`（走 ollama API /api/pull 流式进度）→ **装后验证**（manifest 存在 + 一次小推理 ping）→ 注册 [models.local]（model=名字、enabled=true）→ 可选 `--bench` 快速基准。失败：清理半成品（ollama rm）、诚实报错、建议目录中替代项。**不许把失败说成成功。**
- `model remove <name>`：D2；若是当前 [default]=local 的活动模型需二次确认；ollama rm + 注销 [local]（enabled=false）。
- `model switch cloud|local|<name>`：切换 [default]，**记录上一状态到 `~/.aikernel/model-state.json`**；`model rollback` 恢复上一状态。
- `model benchmark [name]`：N=3 条固定提示测 p50/p95/tok-s，落 `~/.aikernel/model-bench.json`；recommend 排序可参考本地基准历史。

### 目录文件 `/usr/local/share/aikernel/model-catalog.json`

仓库放 `agent/ai/tools/model-catalog.json`（源），工厂树装入 /usr/local/share/aikernel/。条目字段：
`name, ollama_ref, params_b, ctx_tokens, disk_gb, ram_min_gb, gpu_hint, tags[], why, notes`。

初始条目（实现时用 `ollama pull` 实测/官网核对 ollama_ref 与大小，核对不了的写 notes 里如实标注）：
1. `spark-x2.5:4b` — `SparkLLM/Spark-X2.5-4B`，4B，ctx 1M，~8GB 级磁盘，ram_min 8；tags: [long-context, agent, 推荐第一]；notes: spark2_5 自定义架构，需 ollama 新版支持；install 必须预检，失败如实报告。讯飞词元星火 2026-09-01 开源，Apache-2.0。
2. `spark-x2.5:1.7b` — 同上 1.7B，低配长上下文，ram_min 4。
3. `qwen3:8b` — ollama library 官方，7B 级通用旗舰推荐，ctx 32k+，ram_min 8。
4. `qwen2.5:7b` — 稳定通用，ram_min 8。
5. `llama3.1:8b` — 西文生态备选，ram_min 8。
（若实现时查到 `SparkLLM/Spark-X2.6-4B` 等更新可用条目，可加入并注明。）

### D. 能力总线工具（云端大模型可帮用户下载）

tools.json 新增 5 个（域 model）：`model_catalog_list`(D0)、`model_recommend`(D0)、
`model_install`(D2)、`model_remove`(D2)、`model_benchmark`(D1)。
executor 对 install/remove 走 ai_lease_gate D2 确认；描述里写清"安装失败会如实报告"。
同步再生成 tools.openai.json、tools-sandbox.json 不变、tool_catalog.txt；**gen_registry.py
的工具数防呆断言要同步加 5**（主表从 151 → 156，注意脚本里的期望值）。

### E. 路由与离线语义（ai_route.c）

- `ai_route_ensure_local_model`：本地未配置/未安装 → 返回不可用，路由保持 cloud；离线 → 确定性意图层（offline_intent.c，已有）应答并提示"可用 aik model install 配置本地模型后离线仍可对话"。
- 不改动 D2/D3 lease 语义；不产生"本地假装可用"。

### F. 测试（全部 mock，不真实下载）

- `tests/test_model_lifecycle.c`：目录解析/推荐排序（低 RAM 机不推荐 8B）/硬件门控/switch+rollback 状态文件/卸载活动模型需确认。
- `tests/test_w77_route.c` 更新：ensure_local_model 无模型时返回不可用（原用例若绑定 qwen 需改）。
- onboarding：mock stdin 走云端优先流程（成功/失败重试/跳过）。
- `tools/mock_ollama.py` 扩展 /api/pull 流式 mock + 失败分支，install 流程测试用。
- 既有 40/40 run_all 必须保持全绿（新增测试计入）。

### G. 版本与产物

- `aikernel_main.c` AIKERNEL_SHELL_VERSION → `0.1.0-alpha.12.0`；w73-build-iso.sh VERSION、grub-iso.cfg、/etc/motd 版本串同步。
- 出厂 tar 重打（无模型 blob），contentcheck 增加"工厂树不含 /var/lib/ollama/models/*.blob"断言。
- B-059（真实 1.5B 工具能力 FAIL）随预装移除而关闭，改记"本地模型改为按需安装+装后验证"。

## 红线（给实现子智能体）

- 绝不打印/复制 model.toml 的 key 值；测试一律假 key。
- 不碰宿主 Windows「记忆插件」；不碰生产 VM（部署由主会话做）。
- 构建 `-j1` + `flock ~/aik-build.lock`；0 warning。
- 不接受"看起来能跑"：每个新命令至少一条自动化测试；失败路径必须测到。
