# T1 差分骨架 — FULL 编年史

> 生成：DOCMERGE-T15（2026-11-09）。本文件为该轨全部原件的逐字合并（FULL 编年史）；
> 原文一字未改、未删一段（含原文内既有勘误标记，保持原样）；原件验证后已移至
> `work/refactor/archive/docs-merged-20261109/T1-T5/`。

## 执行摘要

- 目标：冻结 Python 参考实现（REF-PY），搭差分录制/比对台架，录第一批向量（依据 TASK-BOOK §6/§7/§12，底稿 SME-SURVEY.md）。
- 最终结果：**T1 门禁 8/8 通过**；T1 出口判据（TASK-BOOK §12）5 项全部 ✅，差分台架可录 Python、可比 C。
- 关键数字：嵌入 45 例 = 5 组参数 × 9 条文本，两次一致性 **5,077 项逐位相同，max_abs_delta = 0**；
  API 19 步（13 条种子导入成功），两次一致性 **8,456 项零差异，max_abs_delta = 0**；参考源码树 125 文件 sha256 前后一致。
- REF-PY 冻结：记忆插件（SME 1.3.0）`e72bc75bb86de12c0ddf713bfda10c37087c68ab`（2026-11-01）；
  autocondense `42466f166aa1a40c1b58605111baa1d058455cc4`（2026-10-27）。
- 允许差异（写死，不许临时放宽）：并列顺序（同分区间）、C↔Python `--float-tol 1e-9`、uuid id 映射、
  `PUT /config` 嵌入闸门（§5.4）、K3b `/sense` sched/vfs 路径有意修正（§10，2026-11-05，受影响 6 步 C-anchored 重录）。
- 验收结论：全部 PASS；未覆盖项（鉴权 401、WAL 崩溃恢复、Region 演化、v2 模块、`/visualize` 等）移交后续轨。
- 收口：T1 为录制/冻结阶段，无独立 commit/tag；T2 收口时 `run_gate.py` 复核 8/8 通过。

## 目录

1. 原件：PARITY-REPORT.md（2026-11-01 23:41 +0800；§10 于 2026-11-05 增补）

## 原件：PARITY-REPORT.md（2026-11-01 23:41 +0800；§10 于 2026-11-05 增补）

# T1 差分骨架 — 差分报告

> 日期：2026-11-01 23:41 +0800
> 依据：`TASK-BOOK.md` §6/§7/§12；底稿 `SME-SURVEY.md`
> 结论：**T1 门禁 8/8 通过**。Python 参考实现已冻结，差分台架可用，第一批向量已录。

## 1. 冻结的参考实现（REF-PY）

| 仓库 | commit | 日期 | 工作树 |
|---|---|---|---|
| 记忆插件（SME 1.3.0） | `e72bc75bb86de12c0ddf713bfda10c37087c68ab` | 2026-11-01 22:09:45 +0800 | 仅未跟踪 `.zcodeignore` |
| autocondense | `42466f166aa1a40c1b58605111baa1d058455cc4` | 2026-10-27 13:07:16 +0800 | 干净 |

宿主环境：Python 3.10.6 / numpy 1.26.2 / fastapi 0.141.1 / starlette 1.7.0 / httpx 0.28.1 / pydantic 2.13.5。

## 2. 产物与指纹

| 产物 | 大小 | sha256 |
|---|---|---|
| `parity/vectors/embed/reference.json` | 109,912 B | `62a4f0d4b57bd068570882985490d69849a27e2c404b387112adf17b6f22a494` |
| `parity/vectors/api/reference.json` | 228,146 B | `e4f5538838dacc3860252136f89b0b62e4fac47c364d84fde75b950ccac409ea` |
| `parity/gate-report.json` | 8,509 B | `1e48083b2acfcc46223f5a7a1fdf9718582ec6763c2f8031f1e782b4cca3f1b4` |

参考源码树基线：125 个文件（`sme/**` 含 `__pycache__` + `pyproject.toml` + `requirements.txt`），
manifest `d1fe1475527fa93c85ed057a6641ce5c2be2bb85856c4699e8e78384e4d48d51`。

## 3. 门禁明细（主会话亲跑 `python -B run_gate.py`）

| # | 检查 | 结果 | 证据 |
|---|---|---|---|
| 1 | 比对器自检 | PASS | 17/17；每处故意破坏都报出精确 JSON 路径（含 embedding 逐位、键序、状态码、未知 id） |
| 2 | 嵌入录制两次 | PASS | 45 例 = 5 组参数 × 9 条文本 |
| 3 | 嵌入一致性 | PASS | **5,077 项逐位相同，max_abs_delta = 0** |
| 4 | API 录制两次 | PASS | 19 步，13 条种子导入成功；状态序列 `[200×13, 404, 422, 422, 200×3]` |
| 5 | API 一致性 | PASS | **8,456 项零差异，max_abs_delta = 0**（id 映射后，含 6 条并列同分） |
| 6 | 参考源码树未变 | PASS | 125 文件全部 sha256 前后一致，0 增删改 |
| 7 | 参考 `data/` 未变 | PASS（信息项，不判死） | 5 文件 (size, mtime) 未变；该目录属用户活着的记忆服务 |
| 8 | 参考仓库 git 状态未变 | PASS | 前后均 `?? .zcodeignore` |

只读保障：`python -B` + `sys.dont_write_bytecode` + `PYTHONDONTWRITEBYTECODE=1`；临时数据目录独立，`storage.path` 指到临时目录；录制结束 `chdir` 回原目录再删除。

## 4. 覆盖范围

**端点**：`GET /health`、`GET /stats`（前后两次）、`POST /import`（种子）、`POST /memories`、`POST /memories/batch`、`POST /memories/search`（6 种）、`GET /memories/{id}`（命中前后）、`POST /memories/{id}/hit`、`GET /export`、`GET /regions`。

**负向**：404 缺失记忆、422 空文本、422 缺字段、`top_k=0`、标签过滤、归档记忆不参与检索。

**观测到的参考行为（C 侧必须复现）**：

- 种子 13 条 → `/export` 16 条（含 1 条 archived）；10 个 Region，大小 `[1×9, 6]`；
- 6 条完全相同的记忆得分逐位相同：`0.784064423974487`；
- `hit` 于 `last_hit=2 天前`：`retention=0.8181`、`weight_delta=0.0818`、`importance_delta=0.0409`；
- 冻结时钟下 `stats.memories.oldest_age_days = 10.0`；
- 404 `{"detail":"memory not found"}`；422 为 pydantic v2 形状（`type/loc/msg/input/ctx`）；
- `/memories` 响应含 20 字段（含 64 维 `embedding`）。

## 5. 允许差异（写死，不许临时放宽）

1. **并列顺序**：Python 侧 `candidate_ids` 是 `set[str]`，同分顺序随 `PYTHONHASHSEED` 变；比对器只在"同分区间"内放宽，跨分倒序仍判失败。C 侧自定稳定 tie-break（建议 `score desc, id asc`）。
2. **分数末位**：Python↔Python 逐位；C↔Python 用 `--float-tol 1e-9`（BLAS 求和顺序）。
3. **uuid id**：memory 按 text、region 按成员文本多重集映射后比较；未知 id 直接报错，不静默放过。
4. **`PUT /config` 闸门**：C 版将补 `mrl_dim/revision/hash_factors/hash_seed`，标为有意修正（SME-SURVEY §7.3）。
5. **K3b `/sense` sched/vfs 路径**（2026-11-05）：C 版指真实文件 `/proc/ai/{sched,vfs}/stats`（Python 参考版指目录，真机恒 500），受影响 6 步期望为 C-anchored 局部重录——详见 §10。

**绝不放宽**：嵌入向量、API 内嵌 `embedding`、JSON 键序、状态码、错误文案。

## 6. 未覆盖（后续批次）

鉴权 401、`PUT /config` 与 101 项配置中心、WAL 行序列与崩溃恢复（T2）、Region 拆分/合并演化（T2/T3）、v2 模块（extraction/qapair/factgraph/profile/noise/factversion）、`GET /visualize`、LLM 端点、`/metrics`。

## 7. 复现

```bash
cd work/refactor/parity
python -B run_gate.py          # 8 项门禁，写 gate-report.json 与 vectors/*/reference.json
python -B selftest.py          # 只跑比对器自检
python -B compare.py --kind api --expected A.json --actual B.json --float-tol 1e-9   # C 版比对
```

## 8. T1 出口判据（对照 TASK-BOOK §12）

| 判据 | 状态 |
|---|---|
| 记下两个 REF-PY commit | ✅ |
| 差分测试器可录 Python、可比 C | ✅（同一 schema，C 侧只需产出 `id_maps`） |
| 第一批向量：hashing 逐位 / 5 条最小端点 / 检索并列 | ✅（45 例 + 19 步） |
| Python 两次跑一致（除已知随机项） | ✅（嵌入 0 差异；API 0 差异） |
| 差分器能定位不一致 | ✅（17 项自检，路径级定位） |

## 9. 下一步

**T2 存储层**：`engine.json.gz` 读写、WAL 追加/重放、NPZ 读写、sqlite 三表、崩溃恢复。
门禁：老数据原地读、WAL 行逐字节一致、断电恢复一致。

## 10. K3b 有意修正（2026-11-05，I-1：/sense sched/vfs 路径）

**性质**：与 §5.4（T4 `PUT /config` 嵌入闸门）同类的**有意修正**，非等价回归。Python 参考版（`agent/ai/api/aikernel-api`，只读冻结不改）的 sense 表把 `sched`/`vfs` 指到**目录** `/proc/ai/sched`、`/proc/ai/vfs`——读文件接口拒收非普通文件 → 真机 `/sense?what=sched|vfs` 自 Python 时代起恒 500 `sense_unreadable`（T7b 录制时 fixture 把这两处造成**普通文件**才凑出 200；亲验记录见 K3-LOG 2026-11-05）。内核真实面是 0444 文件 `/proc/ai/sched/stats`（`AIKernel/sched/ai_sched_procfs.c:181`）与 `/proc/ai/vfs/stats`（`AIKernel/vfs/ai_vfs_procfs.c:164`）。C 版 `apic/apiv2.c` SENSE_WHAT 表改指真实文件路径；响应 JSON schema 不变（仅 `node` 字段换新路径）。

**受影响用例与重录**（仅 `vectors/aikapi/v2.vectors.json`，其余步与其余向量文件字节不动；重录器 `parity/rerecord_k3b_i1.py`，支持 `--dry-run`）：

- `sense_present`：`sched-empty` / `sched-empty-limit` / `vfs-badutf8` / `vfs-limit-2` —— fixture 由 `$FAKE/ai/{sched,vfs}`（普通文件）改为 `$FAKE/ai/{sched,vfs}/stats`（`rec/record_aik_v2.py` SENSE_FILES）；期望 200 + 同 schema（`what`/`truncated`/`total_bytes`/`content` 均不变，内容仍来自 fixture 文件）。
- `sense_absent`：`sched` / `vfs` —— 期望**仍为 500** `sense_unreadable`（新路径在无内核时同样 ENOENT，重录实测确认；错误文案中路径换为新路径）。
- 期望值锚点：参考版表未改（仍指目录，对改后 fixture 会录出 500 IsADirectoryError），故上述 6 步期望为**修复后 C 实现的实测输出**（C-anchored）；scenario notes 与 meta.extra_notes 已就地标注；两场景 files/dirs 快照随 fixture 布局同步。

**复现**：`python3 -B replay_aikapi_http.py` 全量 ALL GREEN（273 http 步 + 16 file + 40 fn_probe + 2 probe，race_accepted 2 与历史一致）；`--negative` 3/3 检出。
