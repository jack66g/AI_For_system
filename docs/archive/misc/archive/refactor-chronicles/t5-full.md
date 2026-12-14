# T5 autocondense 全 C 重构 — FULL 编年史

> 生成：DOCMERGE-T15（2026-11-09）。本文件为该轨全部原件的逐字合并（FULL 编年史）；
> 原文一字未改、未删一段（含原文内既有勘误标记，保持原样）；原件验证后已移至
> `work/refactor/archive/docs-merged-20261109/T1-T5/`。

## 执行摘要

- 目标：autocondense v0.3.0 运行时包（**3,742 行**）全量 C 化：acstate / acconfig / acsignals / acdigest / acsme /
  acserv（12 端点）/ acmcp（7 工具）/ achook（`agent/ai/autocondense/` 新目录）。
- 架构结论：服务本体**零 LLM**（判定表由调用方 agent `POST /judge` 提交，服务是纯状态机），
  "LLM 录制回放"落地为判定矩阵/触发序列的确定性差分，无需模型桩。
- 最终结果：**全部收口（tag `t5-autocondense`）**；五套核心库 **185 checks 0 失配**（52/47/41/19/26）；
  REST 生命周期 **38/38 步响应 + 7 磁盘文件逐字节 + 无多余文件**；MCP **10/10 行逐字节**；hook **8/8 对拍**；SME 桥 8 组流量逐字节；`run_all` **59/59**。
- 关键实现：project_hash = sha1(normcase(normpath(abs)))[:10]；原子写 `<name>.tmp-<pid>` + rename；
  判定 8 分支固定顺序中文 reason 逐字；DEFERRED 指数退避 `5*2^streak` 封顶 20；delta 链恢复（深度 = merge_every+1，锚点必须并入）。
- 冻结时钟：epoch **1775000000** = 2026-04-01T07:33:20（Asia/Shanghai）。
- 已知限制：MCP 拉起旧版本接管简化为「pid 文件 + SIGTERM」；Windows 分支未实现（目标 Linux）；SME 开启的完整 TCP 端到端留待 T7 镜像验证。
- REF-PY：autocondense `42466f1`（v0.3.0，只读）；基线 T4 `8ec4de4`（tag `t4-engine`）；收口 tag **`t5-autocondense`**。

## 目录

1. 原件：T5-DESIGN.md（2026-11-02）
2. 原件：T5-LOG.md（2026-11-02）
3. 原件：T5-REPORT.md（2026-11-02）

## 原件：T5-DESIGN.md（2026-11-02）

# T5 设计（autocondense 全 C 重构）

> 2026-11-02 · REF-PY `Windows 用户目录\Desktop\autocondense` @ **`42466f1`**（v0.3.0，只读）
> 运行时包 `plugins/autocondense/autocondense/` = **3,742 行**：
> service 831 · mcp_server 644 · digest 638 · state 583 · config 308 ·
> sme_bridge 289 · signals 271 · hooks/ac_hook 178 · \_\_init\_\_ 5

## 0. 架构结论（摸底）

- **服务本体零 LLM**：判定表由调用方（agent 即大模型）`POST /judge` 提交，
  服务端是纯状态机。T5 门禁"LLM 录制回放比对"落地为**判定矩阵 + 触发序列
  的确定性差分**，无需 LLM 桩。
- 两层进程：常驻 REST 服务（service.py，12 端点，默认 127.0.0.1:8761）+
  stdio MCP 薄代理（mcp_server.py，7 工具，自动拉起服务）+ Claude Code hooks
  适配器（ac_hook.py）。
- 数据落盘全在 data/ 下（见 §3），**老数据必须原地可读**。
- SME 桥只调 5 条端点（health/memories/memories/batch/memories/search/
  memories/{id}/hit）——T4 的 C `smehttp` 已逐位对齐。

## 1. C 目标布局（`agent/ai/autocondense/`，新目录）

| C 模块 | 替代 | 说明 |
|---|---|---|
| `acstate.c` | state.py | StateStore：sessions-state.json / sessions.jsonl / snapshots/{hash}/index.json / delta-state.json；project_hash=sha1(normcase(normpath(abs)))[:10] |
| `acconfig.c` | config.py | Config+SMEConfig、default/load/save/validate/deep_merge/原子写 |
| `acsignals.c` | signals.py | collect/decide/urgency（纯函数；CJK token 启发式） |
| `acdigest.c` | digest.py | 模板/章节切分/分段画像/validate/恢复包打包/delta 合并链 |
| `acsme.c` | sme_bridge.py | POSIX socket HTTP 客户端（health 60s 缓存、批量、去重、检索） |
| `acserv.c` + `autocondensed.c` | service.py | HTTP/1.1 服务（复用 T4 smehttp 的解析/keep-alive/线程模式）+ 12 路由 |
| `acmcp.c` + `autocondense-mcp` | mcp_server.py | stdio JSON-RPC（MCP initialize/tools/call），7 工具 |
| `ac_hook.c` | hooks/ac_hook.py | 宿主钩子 → /events/hook |

构建进 `agent/ai/Makefile` 链；测试 `tests/test_ac*.c` + 差分重放脚本。

## 2. 12 条 REST 端点契约（响应字段序 = FastAPI dict 插入序）

```
GET  /health          {app,status,version,sme_connected,data_dir}
POST /session/start   SessionStartReq → s.summary()
POST /report          ReportReq → 流水线结果（含判定表）
POST /events/hook     HookReq → 按 event 分派（见 service.py:361-450）
GET  /check?session_id= → bump_turn + 流水线
POST /judge           判定矩阵（urgent/normal × 批准/延迟；指数退避）
POST /begin           {mode,template,guidance,required_sections[,previous_digest]}
POST /commit          validate → save_snapshot → SME 桥 → {snapshot_path,mode,sme,...}
GET  /restore?cwd=&query=&top_n= → {project,snapshots,restore,next_actions,sme_results}
GET  /status          {enabled,judge_defer_turns,judge_defer_max_turns,sessions,config,recent_events}
GET  /config / PUT /config  to_dict / validate+deep_merge+save
```

错误体：400 `{"errors":[中文...]}`；Pydantic 422 形状同 T4（loc 从 body 起）。

## 3. 磁盘格式（逐字节；LF；原子写 = tmp+rename）

- `sessions-state.json`：`{"version":1,"saved_at":ISO,"sessions":{sid:asdict(s)}}`
  indent=2；损坏容忍（quarantine 后清空重来）。
- `sessions.jsonl`：每行 `{"ts":ISO,"event","session_id","cwd","data"}` 紧凑。
- `snapshots/{hash}/index.json`：条目 `{file,ts(毫秒),trigger,session_id,title,
  char_count,sme_memory_id,delta}` indent=2，按 (ts,file) 倒序。
- `snapshots/{hash}/{YYYYmmdd-HHMMSS}-{safe_trigger}[-N].md`：摘要原文。
- `snapshots/{hash}/delta-state.json`：`{"delta_since_full":N}\n`。
- `service.pid`：`{"pid","version","port","started"}` + "\n"。
- `config.json`：Config.to_dict()（asdict 顺序）。

## 4. 判定语义（C 必须逐分支对齐）

- `decide` 顺序：in_progress→NO；cooldown→NO；plan 全完成→CANDIDATE(plan_done)；
  跨度≥task_min_rounds→CANDIDATE(task_done)；水位≥water_threshold→
  CANDIDATE(water_level)；idle≥idle_signal_rounds→CANDIDATE(idle)；
  turns≥turns_threshold→CANDIDATE(turns)；否则 NO。reason 文案逐字。
- `collect`：token 来源 reported(10 轮新鲜)>estimated(transcript)>reported(过期)；
  water=round(tokens/usable,4)；rounds_to_full 采样≥2 轮估算，不足 None。
- `/judge` 矩阵：urgent=safe∧impact≠high；normal=safe∧finished∧impact=low。
  DEFERRED 退避 `judge_defer_turns*2^streak` 封顶 `judge_defer_max_turns`。
- 流水线：enabled=false→NO；NO→NO；延迟窗口(turns<defer_until)∧非 urgent→NO；
  候选→JUDGE+judgment_form。

## 5. 差分口径

| 产物 | 标准 |
|---|---|
| signals/digest 纯函数 | 输入→输出 JSON **完全一致**（含 None/精度） |
| REST 响应 | 字节级（FastAPI 紧凑 JSON、字段序、中文原文） |
| 磁盘文件 | 逐字节（冻结时钟；sessions/快照文件名含时间戳 → 同冻结点） |
| SME 桥 | 对同一 C `smehttp` 的请求序列（方法/路径/体）逐字节；桥结果一致 |
| 并发 | 单写者语义（服务内锁），状态文件不撕裂 |

冻结时钟：epoch **1775000000**（TZ=Asia/Shanghai）；录制端 monkeypatch
`datetime`/`_now_iso`，C 端 `--frozen-now <epoch>` + TZ 固定。

## 6. 分段

- **T5a（本棒）**：设计 + 录制器 + 向量（units / lifecycle / sme bridge）。
- **T5b**：acstate + acconfig + acsignals + 单测（磁盘逐字节、判定全分支）。
- **T5c**：acdigest + acsme + 单测（分段/恢复包/delta 链；桥流量差分）。
- **T5d**：autocondensed 12 端点 + 真实 TCP 生命周期重放（对照 lifecycle 向量）。
- **T5e**：acmcp stdio 代理 + ac_hook + 收口 tag `t5-autocondense`。

## 7. 边界

- 参考树只读；宿主已装的 autocondense 插件/服务**一个字节都不许动**（录制
  一律临时 data 目录 + 临时端口）。
- MCP 层 C 化后，宿主 ZCode 插件配置不动（那是用户的运行环境）；C 版只进
  L1 仓库与镜像，是否切换由用户验收后决定。
- uvicorn 并发差异：C 版与 T4 相同（keep-alive + 每连接线程 + 处理串行）。

---


## 原件：T5-LOG.md（2026-11-02）

# T5 执行日志（autocondense）

## 2026-11-02 — T5a 摸底/设计/录制

- 参考 `42466f1`（v0.3.0），运行时 3,742 行；**零 LLM**：判定表由调用方
  （agent 本身）提交，服务是纯状态机 → "LLM 录制回放"落地为判定矩阵/触发序列
  的确定性差分，无需模型桩。
- 5 份向量（L1 录制，冻结 epoch 1775000000 / TZ=Asia/Shanghai）：
  `units` 81,633 B、`lifecycle` 54,565 B（38 步 + 7 磁盘文件）、
  `stateops` 15,172 B（17 组 + 6 文件）、`smebridge` 15,684 B（8 组流量）、
  `mcp` 43,646 B（init/tools/8 calls）。
- 踩坑：uvicorn `port=0` 不报实际端口 → 录制器改为预绑定 socket 打印 `PORT n`；
  mcp 2.3.0 的 wire 是**紧凑 + 键字母序**，init/tools 直接从向量生成 C 数据。

## 2026-11-02 — T5b/T5c 核心库

- acstate/acconfig/acsignals：**140 checks**（52/47/41）；stateops 6 文件逐字节。
- acdigest/acsme：**45 checks**（19/26）；SME 桥 8 组请求流量逐字节。
- 踩坑：任务书写 httpx `ensure_ascii=True` 有误，实测向量与 httpx 0.28.1 均为
  **ensure_ascii=False + 紧凑分隔符**；以向量为准（T5C 报告 §3）。
- 踩坑：restore 向量含 Windows 录制路径 → 测试按路径长度对齐后在本地复建。

## 2026-11-02 — T5d REST 服务

- `acserv.c` 3,840 行 + `autocondensed.c` 267 行：12 端点、流水线/判定矩阵/
  退避/delta begin/commit/SME 链/delta 链 restore。
- 真实 TCP 重放 **38/38 步响应逐字节 + 7 磁盘文件逐字节 + 无多余文件**；
  负向对照第 37 步检出。
- 对拍修复 3 处：judgment_form 键序、422 用 `{"detail":[...]}`、commit 的
  trigger/mode 先拷贝再 mark_condensed（C 指针悬垂）。

## 2026-11-02 — T5e MCP/hook 收口

- `acmcp.c`：stdio JSON-RPC、7 工具中文格式化、会话映射、服务拉起；
  `acmcp_data.h` 由向量生成（init 1,292 B / tools 6,277 B）。
- `achook.c`：SessionStart 9000 字截断、Stop 15 分钟闩锁、异常静默。
- MCP 重放 **10/10 行逐字节**（`mcp-<hash>-<hex4>` 归一）；hook 与参考
  `ac_hook.py` 同服务同输入 **8/8 对拍**。
- 踩坑（本棒真实教训）：
  1. 生成器把 C 字符串拆行时每行必须重新加引号，否则 `missing terminating "`；
  2. 通过 Python 脚本写含 `\0`/`\n` 的 C 源时，heredoc 转义会被吃掉 →
     用 `bytes([92])+b'n'` 或 Edit 工具落盘，写完 `grep -c $'\x00'` 检查；
  3. MCP 重放前必须把录制环境的 `sme.enabled=false` 预置为 config.json，
     否则 status 的 SME 行不一致；
  4. 随机会话 id 需正则归一后再比，属于允许差异。

## 2026-11-02 — 收口

- 全量：五套 185 checks + lifecycle 38/38 + MCP 10/10 + hook 8/8 + run_all 59/59；
  tag `t5-autocondense`；快照与推送见 TASK-BOOK §4。

---


## 原件：T5-REPORT.md（2026-11-02）

# T5 阶段报告：autocondense 全 C 重构

> 2026-11-02 · REF-PY `Windows 用户目录\Desktop\autocondense` @ **`42466f1`**（v0.3.0，只读）
> 基线 T4 `8ec4de4`（tag `t4-engine`）· 收口 tag **`t5-autocondense`**

## 1. 交付概览

运行时包 3,742 行 → C：`agent/ai/autocondense/`（新目录）+ `include/autocondense/`

| C 模块 | 行数 | 替代 | 证据 |
|---|---|---|---|
| `acstate.c` | 2,235 | state.py | `test_acstate` **52**；17 组操作 + 6 磁盘文件逐字节 |
| `acconfig.c` | 1,328 | config.py | `test_acconfig` **47**；默认/校验/深合并/落盘字节 |
| `acsignals.c` | 641 | signals.py | `test_acsignals` **41**；collect/decide/urgency/estimate 全用例 |
| `acdigest.c` | 2,022 | digest.py | `test_acdigest` **19**；分段/校验/恢复包/delta 链逐字节 |
| `acsme.c` | 1,281 | sme_bridge.py | `test_acsme` **26**；8 组请求流量逐字节 |
| `acserv.c` + `autocondensed.c` | 3,840 + 267 | service.py | 12 端点；**38/38 步 + 7 磁盘文件逐字节** |
| `acmcp.c` + `mcp_main.c` | 1,882 + 9 | mcp_server.py | **10/10 行逐字节**（随机 session id 归一） |
| `acmcp_data.h` | 生成 | mcp 静态 wire | 从向量原样生成 init/tools |
| `achook.c` + `hook_main.c` | 391 + 10 | hooks/ac_hook.py | 与参考 hook **8/8 对拍** |

二进制：`autocondensed`、`autocondense-mcp`、`autocondense-hook`（`make -C autocondense all`）。

## 2. 差分口径与结果

| 产物 | 标准 | 结果 |
|---|---|---|
| signals/cfg/state 纯函数与磁盘 | 逐字节（冻结时钟 1775000000，TZ=Asia/Shanghai） | 185 checks 0 失配 |
| 12 端点 REST | status + 响应体逐字节；磁盘 7 文件逐字节 | 38/38 + 7/7 |
| SME 桥 | 方法/路径/请求体逐字节；返回 JSON 逐字节 | 8/8 组流量 |
| MCP stdio | 10 行 stdout 逐字节（init/tools/8 calls） | 10/10；负向对照有效 |
| hooks | 与参考 `ac_hook.py` 同输入同服务 stdout 逐字节 | 8/8（SessionStart/Stop/latch/静默/未知事件/断连） |
| 回归 | 既有全部 C 套件 + shell 套件 | run_all **59/59** |

冻结时钟：epoch **1775000000** = 2026-04-01T07:33:20（Asia/Shanghai）。

## 3. 关键实现点

- **project_hash** = sha1(normcase(normpath(abs)))[:10]，内置 SHA-1；快照/索引/delta 全按此分目录。
- **原子写**：`<name>.tmp-<pid>` + rename；`sessions-state.json` indent=2 无尾换行、
  `index.json` indent=2、`sessions.jsonl` 紧凑逐行、`delta-state.json` + LF、
  `mcp-session-map.json` indent=2 + LF。
- **判定**：8 分支固定顺序与中文原因逐字；token 三级来源（reported 10 轮新鲜 >
  transcript 估算 > 过期 reported）；`round(x,4)` 用十进制格式化回读。
- **判定矩阵**：urgent=safe∧impact≠high；normal=safe∧finished∧impact=low；
  DEFERRED 指数退避 `5*2^streak` 封顶 20。
- **begin/commit**：delta 模式（已有快照且 delta_count<5）→ 增量摘要 +
  previous_digest；commit 后 delta_state 计数、mark_condensed 清延迟窗口/退避/模式。
- **恢复**：delta 链（深度=merge_every+1，锚点必须并入，链不完整只用最新）→
  merge_delta_chain → 预算打包（7 档优先级 + 指针行 + reread + todo_open）。
- **SME 桥**：httpx 形态请求（紧凑 JSON、UTF-8 原文、无 `\uXXXX`）、health 60s
  缓存、≥2 段 batch、失败回落逐条、去重 160 码点 + 阈值/项目/类型匹配 + hit、
  软预算 10s。
- **MCP**：mcp 2.3.0 wire 为紧凑 + 键按字母序；init/tools 从向量原样生成；
  7 工具中文格式化逐字；随机会话 id `mcp-<hash8>-<hex4>` 并写映射。
- **hook**：转发 7 字段（仅非 null）、SessionStart 9000 字截断 + 完整快照提示、
  Stop 15 分钟闩锁、异常静默 exit 0。
- **HTTP 服务**：复用 T4 模式（keep-alive + 每连接线程 + 处理互斥 + Content-Length）。

## 4. 有意差异 / 已知限制

| # | 项 | 说明 |
|---|---|---|
| 1 | MCP 服务拉起 | C 版拉起同级 `autocondensed`，旧版本接管简化为「pid 文件 + SIGTERM」；参考的 lsof/netstat 反查未实现 |
| 2 | `/check` query 缺失 422 | 未录制；按 FastAPI `missing` loc `["query","session_id"]` 实现 |
| 3 | 其它 Pydantic 422 形态 | 类型类/JSON 非法等从简实现，lifecycle 已录的 start_422/report_422 逐字节通过 |
| 4 | 钩子闩锁时间 | 用真实 `time(NULL)`（参考同）；冻结时钟不覆盖 hook 阶段 |
| 5 | 数据目录 | `AUTOCONDENSE_DATA_DIR` 优先，默认 `~/.autocondense`（与参考一致）；Windows 分支未实现（目标 Linux） |
| 6 | SME 开启的 TCP 端到端 | 桥层流量逐字节 + /commit 全链请求序列已覆盖；完整 S​ME 服务联调留待 T7 镜像验证 |
| 7 | 并发 | 单 worker 语义（请求处理串行），与 T4 相同 |

## 5. 文件与向量

- 代码：`agent/ai/autocondense/`（ac*.c + 3 个 main + Makefile）、
  `agent/ai/include/autocondense/`（8 个头）、生成物 `acmcp_data.h`
- 测试：`agent/ai/autocondense/tests/{ac_vec.h,test_acstate,test_acconfig,test_acsignals,test_acdigest,test_acsme}.c`
- 录制器：`parity/rec/record_ac_{units,lifecycle,state,sme,mcp}.py`
- 重放/对拍：`parity/replay_ac_http.py`、`parity/replay_ac_mcp.py`、`parity/check_ac_hook.py`
- 向量：`parity/vectors/ac/{units,lifecycle,stateops,smebridge,mcp}.vectors.json`
- 生成器：`scripts/gen_acmcp_data.py`

## 6. 验收命令

```
cd ~/aikernel-repo-alpha11/agent/ai
flock /tmp/aik-build.lock make -C autocondense clean all
flock /tmp/aik-build.lock make -C autocondense test
cd ~/aikernel-longterm
TZ=Asia/Shanghai python3 -B parity/replay_ac_http.py
TZ=Asia/Shanghai python3 -B parity/replay_ac_mcp.py
TZ=Asia/Shanghai python3 -B parity/check_ac_hook.py
cd ~/aikernel-repo-alpha11 && bash agent/ai/tests/run_all.sh
```
