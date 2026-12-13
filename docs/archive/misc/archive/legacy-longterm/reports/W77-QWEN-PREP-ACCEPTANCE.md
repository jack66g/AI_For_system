# W77 qwen2.5:1.5b 评测准备——主会话独立验收（soak-safe）

- 日期：2026-10-21 10:45 +08:00
- 结论：**评测运行器准备通过主会话复核**；真实 qwen 成功率/P95 仍未测（B-059，soak 后执行）。
- 未启动 ollama、未跑真实推理、未部署/重启生产 VM。

## 1. 交付物与 md5（L1）

| 文件 | md5 |
|---|---|
| `~/aikernel-longterm/fix-w77/eval/qwen_eval.py` | `5994a0e0802e21e11b51a5cdef28fdee` |
| `~/aikernel-longterm/fix-w77/eval/README.md` | `b0474023c6bd68fb6fb992419de0df15` |
| `qwen-eval-prep/prepare.json` | `f2118733d200f0cf0c6c06be7d1aa117` |
| `qwen-eval-prep/self-test.json` | `bc55afcb30cfdb57c18dd629c940e24f` |

主会话复核证据：`fix-alpha10/qwen-prep-review/{prepare.json,self-test.json}`。

## 2. 独立复跑

- `--prepare-only`：**18/18 PASS**，rc=0；ollama 二进制/权重 layer/`tools.json`/`ai` 存在；临时 HOME 700、model.toml 600、`api_key=""`；11434 未监听（未启动 ollama）。
- `--self-test`：**39/39 PASS**，rc=0；mock 仅随机 loopback 端口（非 11434），进程内关闭；覆盖 native/OpenAI 兼容协议、num_ctx=32768、tools=7、tool_call→exec_run→第二轮、500 重试、明确降级、P95/成功率和五类失败分类、no-key 扫描。
- `--run --post-soak` 在 2026-10-21T10:38 被 **拒绝**（rc=2，0 模型请求）；双闸门：必须显式 `--post-soak` 且系统时间晚于 2026-10-21T21:25。
- 11434 未监听；`pgrep -x ollama` 无进程；harness 不启动/杀死 ollama。
- 任务集：20 条文本 + 15 条工具，内容与 `qwen-eval-plan.md` 一致；文本 q01–q20，工具 t01–t15。
- 工具门槛只统计“期望工具”的合法 tool_call，`memory_search` 等其它合法调用不能刷分（self-test 合成验证 legal=10 / any_legal=12）。

## 3. 发现并修正（B-072）

1. 计划里的 model.toml 缺 `[models.local]`，按原样启动会 “Failed to initialize model 'local'”；harness 已补全。
2. 原计划称 20 条文本均为“非离线”，实际 **7/20**（q03/q06/q08/q10/q14/q15/q16）会命中确定性离线意图；15 条工具任务有 **12/15** 会被拦截。harness 在 `--run` 对每条任务设 `AIKERNEL_OFFLINE_INTENTS=0`，测的是纯 qwen 能力，不代表生产完整路由；生产仍优先离线。
3. 3/15 工具任务（`memory_add`、`sandbox_create`、`sandbox_status`）不在默认激活集，需 SME 预检索命中；10/15 门槛仍可由其余 12 条达成。

## 4. soak 后执行（主会话）

```bash
# 仅主会话启动 ollama（建议 nohup/setsid，避免 SSH 退出带走）
nohup ollama serve >/tmp/ollama-w77.log 2>&1 &
# 确认
curl -s http://127.0.0.1:11434/api/tags | head -c 500

cd ~/aikernel-longterm/fix-w77/eval
python3 qwen_eval.py --prepare-only --agent-dir ~/linux-6.18.39/agent/ai \
  --out ~/mbedtls-trim-evidence/logs/fix-w77/qwen-eval-prep/prepare-post-soak.json

OUT=~/mbedtls-trim-evidence/logs/fix-w77/qwen-eval-$(date +%Y%m%d-%H%M%S)
python3 qwen_eval.py --run --post-soak --agent-dir ~/linux-6.18.39/agent/ai \
  --out-dir "$OUT" 2>&1 | tee ~/mbedtls-trim-evidence/logs/fix-w77/qwen-eval-prep/run.log
```

门槛：文本成功率 ≥80%（16/20）、文本 P95 ≤8000ms（全部 20 条；另报成功样本 P95）、期望工具合法调用 ≥10/15。rc=0 三项全过；rc=1 有门槛未过；rc=2 拒绝/前置不满足；rc=3 warm-up 失败。

## 5. 保留风险

- 1.5B 能力上限；P95≤8s 在 CPU/L1 上可能不现实，失败需分类为 capability/format/context/timeout/route。
- 评测期间 `AIKERNEL_OFFLINE_INTENTS=0` 是纯模型口径，不能直接等同生产体验。
- 真实结果出来前，不得把 mock P95 108.6ms 当结论（B-059）。
