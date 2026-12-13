# T4 Engine + HTTP 服务 — FULL 编年史

> 生成：DOCMERGE-T15（2026-11-09）。本文件为该轨全部原件的逐字合并（FULL 编年史）；
> 原文一字未改、未删一段（含原文内既有勘误标记，保持原样）；原件验证后已移至
> `work/refactor/archive/docs-merged-20261109/T1-T5/`。
> 排序说明：同日多份原件按「设计 → 实现报告 → 阶段报告 → 日志/总报告」的角色与相互引用关系排序；T4E-DESIGN.md 是 T4E-E1-B.md 的契约文件，故列其前（两者文件 mtime 13:11 / 13:08 系终稿保存顺序）。

## 执行摘要

- 目标：SME 引擎与 HTTP 服务全量 C 化：T4a 配置中心 + engine 核心 → T4b 5 端点 HTTP（T1 契约路由）→
  T4c 持久化（NPZ 写 / save / revision_stamp）→ T4d 剩余路由 → T4e 配置中心 5 路由 + consolidation/compression + 追加路由 + WAL + keep-alive 并发。
- 最终结果：**T4a–T4e 全部完成并收口（tag `t4-engine`）**；T1 19 步真实 TCP 重放 **8,456 项 0 差异**
  （max_abs_delta 1.11e-16）；真实 autocondense `SMEBridge` **9/9**；`run_all` **59/59**；audit PASS。
- 关键数字（全 0 失配）：store 40,148/104/71/89/83/21/220；space 4,252+4,120；
  retrieval 1,765/42/18/118/12/2,684；engine 291/1,393/47/158；smeconfig 527+610；smehttp 547；
  配置中心整链差分 **27/0**；WAL 19 步 **45,686 B 与参考逐字节相同**（sha `84de6b60…`），恢复 replayed=4。
- 有意修正：`PUT /config` 嵌入闸门纳入 `mrl_dim/revision/hash_factors/hash_seed`（上游只比 provider/model/dim，会静默污染向量空间）；
  动力学成员序固定 `sorted(id)`（参考 `Region.member_ids` 是 set，迭代序随进程随机，冻结向量不可复现，oracle 同规则重录 104,936 B sha `5b896c03…`）。
- 并发：keep-alive（空闲 5s）+ 每连接 detached 线程，请求处理全局锁串行；`check_keepalive` **6/6**；8 客户端×5 写 0.18s，最终 40 条。
- 已知限制：LLM 连通性 ping 返回 `ok:false` + 明确文案；`/visualize` 为 C 版 PCA PNG（不追求像素一致）；单 worker 语义；同连接 pipelining 不支持。
- 收口：`t4a-engine`（`c8a56bb`）→ `t4b-persist`（`abe040c`）→ **`t4-engine`**（T5 报告记基线 commit `8ec4de4`）。

## 目录

1. 原件：T4A-DESIGN.md（2026-11-02）
2. 原件：T4B-DESIGN.md（2026-11-02）
3. 原件：T4E-DESIGN.md（2026-11-02，E1 契约）
4. 原件：T4E-E1-B.md（2026-11-02，E1-B 实现报告）
5. 原件：T4E-REPORT.md（2026-11-02）
6. 原件：T4-LOG.md（2026-11-02）
7. 原件：T4-REPORT.md（2026-11-02）

## 原件：T4A-DESIGN.md（2026-11-02）

# T4a 设计：SME 配置中心 + Engine 核心（进程内）

> 依据 `TASK-BOOK.md` §6（T4）、§7.2、`SME-SURVEY.md` §3/§4。
> 本棒只做 **配置 + engine + 存储/导入导出/统计**；HTTP 传输、路由校验与
> config UI 放 T4b。REF-PY：记忆插件 `e72bc75`。

## 1. 分批与文件集

### A 路：配置中心（独立库）

```
agent/ai/include/smeconfig/config.h
agent/ai/smeconfig/config.c
agent/ai/smeconfig/config_default.h      # 由 Python 默认配置生成的 C 字符串（含来源 sha256）
agent/ai/smeconfig/Makefile              # libaiksmeconfig.a + test_config
agent/ai/smeconfig/tests/test_config.c
```

### B 路：Engine 核心

```
agent/ai/include/engine/engine.h
agent/ai/engine/engine.c
agent/ai/engine/memory.c
agent/ai/engine/Makefile                 # libaikengine.a + test_engine
agent/ai/engine/tests/test_engine.c
agent/ai/space/space_load.c              # 快照状态恢复（新增，不改 T3 既有逻辑）
agent/ai/include/space/space.h           # 追加 load/bulk/id_fn 声明
```

B 路可以**追加** `space/space.h` 声明与 `space/space.c` 中 `aik_space_new`
的 id 生成钩子（默认行为不变，T3 测试必须继续全绿），但不得改 T3 已有函数语义。

## 2. 配置模块契约

```c
typedef struct aik_config aik_config;

aik_config *aik_config_defaults(char *err, size_t errlen);
aik_config *aik_config_load(const char *path, char *err, size_t errlen);
aik_config *aik_config_from_json(const aik_json *root, char *err, size_t errlen);
const aik_json *aik_config_dom(const aik_config *c);   /* 借用，SMEConfig.to_dict 形状 */
int aik_config_is_explicit(const aik_config *c, const char *dotted);
int aik_config_get_i64(const aik_config *c, const char *dotted, long long *out);
int aik_config_get_num(const aik_config *c, const char *dotted, double *out);
int aik_config_get_bool(const aik_config *c, const char *dotted, int *out);
const char *aik_config_get_str(const aik_config *c, const char *dotted);
void aik_config_free(aik_config *c);
```

语义：
- 默认值必须与 Python `SMEConfig().to_dict()` **逐键、逐序、逐值**一致
  （26 个 section、137 个键；`storage.path="data/engine.json"` 等）。
  `config_default.h` 生成一次，头部注释写生成脚本与 JSON sha256。
- `aik_config_load(path)`：读 JSON（允许 `{"sme": {...}}` 包装，与引擎一致），
  以默认 DOM 为底，只覆盖 **已知 section.key**（未知键忽略，与
  `SMEConfig.from_dict` 的 `hasattr` 行为一致），保持插入序。
- `aik_config_from_json` 同上，输入已是 section 根（T1 `config_template`）。
- `aik_config_is_explicit`：记录来自文件的键（`from_dict` 的 `_explicit_keys`），
  供 `region.min_join_cosine` 校准判断。
- `aik_config_dom` 的键序 = Python `to_dict()` 顺序；`seed` 永远第一个。
- 类型保持：INT 输出整数、NUM 输出浮点（store_json dtoa）。
- 未知/非法类型：`get_*` 返回 -1，调用方决定默认。

T4a 不做 `PUT /config` 校验（101 项 schema + 5 预设是 T4b），
但 `aik_config_from_json` 已能承载覆盖。

## 3. Engine 契约

```c
typedef double (*aik_now_fn)(void *ud);
/* prefix 为 "m"/"r"；写 "m_" + 12 位小写十六进制 + NUL，返回 0 */
typedef int (*aik_id_fn)(void *ud, const char *prefix, char out[16]);
typedef struct aik_engine aik_engine;

typedef struct aik_memory {
    char *id, *text;
    aik_json *metadata;             /* 自有 OBJ */
    double created_at, last_hit;
    long long hit_count;
    double weight, importance, freshness, decay_factor;
    char *region_id;                /* 自有，可为 NULL */
    char **neighbors; size_t n_neighbors;
    char **tags; size_t n_tags;
    char *summary;                  /* NULL */
    long long version;
    char *parent_id;                /* NULL */
    char **children; size_t n_children;
    int archived;
    char *source;
    double *embedding; int dim;
} aik_memory;

aik_engine *aik_engine_new(aik_config *cfg, int take_ownership,
                           aik_now_fn now, void *now_ud,
                           aik_id_fn id, void *id_ud,
                           char *err, size_t errlen);
void aik_engine_free(aik_engine *e);

int aik_engine_load(aik_engine *e, const char *path, char *err, size_t errlen);
int aik_engine_import(aik_engine *e, const aik_json *items,
                      long long *out_count, char *err, size_t errlen);
aik_memory *aik_engine_add(aik_engine *e, const char *text,
                           const aik_json *metadata,          /* 借用，NULL={} */
                           const char *const *tags, size_t n_tags,
                           double importance, const char *source,
                           const char *link_to, const char *link_kind,
                           const char *ns, const char *conversation_id,
                           char *err, size_t errlen);
aik_memory *aik_engine_get(aik_engine *e, const char *id);
size_t aik_engine_memory_count(const aik_engine *e);
aik_memory *aik_engine_memory_at(const aik_engine *e, size_t i);

/* 0=成功（写 *out_result），1=不存在/已归档，-1=错误 */
int aik_engine_reinforce(aik_engine *e, const char *id,
                         aik_json **out_result, char *err, size_t errlen);
int aik_engine_archive(aik_engine *e, const char *id);   /* 0/1/-1 */
int aik_engine_restore(aik_engine *e, const char *id);

int aik_engine_search(aik_engine *e, const aik_search_query *q,
                      aik_search_hit **out, size_t *n_out,
                      char *err, size_t errlen);
int aik_engine_stats(aik_engine *e, aik_json **out, char *err, size_t errlen);
int aik_engine_export(aik_engine *e, aik_json **out, char *err, size_t errlen);
int aik_engine_regions(aik_engine *e, aik_json **out, char *err, size_t errlen);

/* 记忆/搜索 hit 的 JSON 形状（与 Python 逐键、逐序一致） */
aik_json *aik_memory_to_json(const aik_memory *m, int include_embedding);
```

### 3.1 add（v2 全关时的 v1 直通）

1. `text` 为 NULL/空/Unicode 全空白 → 错误（route 层再映射 422）。
2. `metadata` 拷贝为自有 OBJ；`ns != NULL` 时 `metadata["ns"]=ns`（位置：追加）。
3. embedding：本轮只支持 `embedding.provider=="hashing"`；参数取
   `hash_factors/hash_window/hash_seed`（0→42）/`dim`/`normalize`/`mrl_dim`，
   调 `aik_hash_embed_one`。provider 其他值返回明确错误（T5 再接 openai）。
4. `importance = clamp(importance,0,1)`（Python `min(max(...))`）。
5. Memory：`id=id_fn("m")`、`created_at=last_hit=now()`、hit_count=0、weight=1、
   freshness=1、decay_factor=1、version=1、archived=0、source、tags 拷贝。
6. 注册：`aik_space_insert` → `region_id`；追加入 memories；BM25 add；
   `link_to` 非空 → graph `add_edge(new, link_to, link_kind, 1.0, "")`。
7. Python 的 `telemetry.record/_autosave` 在 observability/autosave 关闭时无副作用；
   T4a 不实现后台线程，`storage.autosave=false` 的用例完全等价。
8. WAL：T4a **不接线**（T4c 做）；`persistence.enabled` 为真时
   `aik_engine_new` 返回错误「WAL 尚未接线」而不是静默丢持久化。

### 3.2 import（`engine.import_memories`）

- 对每条：`text` 为空跳过（不计数）；补默认字段（`Memory.from_dict` 语义，
  缺 id 用 id_fn("m")，缺时间用 now）。
- embedding 缺失才用当前 provider 重新编码；已有向量**逐位保留**。
- archived：`region_id=NULL`，只进 memories + cold 归档（不插 space/BM25）。
- 活跃：直接注册（插 space + memories + BM25）。
- 整批 `space.set_bulk(True)`：**不逐条演化**；结束后 `set_bulk(False)`，
  若 `auto_evolve && write_ops>0` 调一次 `evolution_pass`。
- 返回成功条数。

### 3.3 load（T2 快照）

- 读 `engine.json.gz`/明文 + NPZ sidecar（`aik_snapshot_load` + `aik_npz_*`）。
- 恢复：config（快照内 config 覆盖当前配置，与 `_restore_snapshot` 一致）、
  memories（插入序）、regions（**原样**：id/members/centroid/radius/density/
  bbox/generation/parent/created_at/last_updated）、region_edges、memory_edges、
  counters、write_ops（`snapshot.space.write_ops` 在 state 里）、wal_sequence。
- 不重新聚类；`aik_space_load_state()` 新增：
  ```c
  int aik_space_load_state(aik_space *sp,
                           const aik_json *vectors,   /* id -> [d] */
                           const aik_json *regions, const aik_json *edges,
                           const aik_json *state,     /* write_ops/membership */
                           char *err, size_t errlen);
  void aik_space_set_bulk(aik_space *sp, int bulk);
  void aik_space_set_id_fn(aik_space *sp, aik_id_fn fn, void *ud);
  ```
  `state` 来自 Python 快照 `space_state` 键（T2 向量里有）；若快照无该键，
  由 regions 的 member_ids 反建 membership，write_ops=0。
- `save()` 本轮不写（NPZ 写侧 T4c）；调用返回明确错误「save 未启用」，
  绝不写半成品。`storage.autosave` 打开但 save 未实现时同样报错。

### 3.4 search

- 组装 `aik_memory_view[]`（活跃 + archived；embedding 指针、metadata DOM）。
- query 向量：hashing `aik_hash_embed_one`（与文档同一 provider）。
- `aik_search_ctx`：space、memories、graph edges、query vector、retrieval cfg、
  ranking weights、decay、policy、reference=now。
- `aik_retriever_search` → 把每个 hit 转成 **SearchHit.to_dict**：
  先 `aik_memory_to_json(m, include_embedding=0)`（19 键），再按 Python dict
  赋值语义：`region_id` 原位覆盖，追加 `score`、`breakdown`（9 键）、
  `region_score`、`keyword_score`、`vector_score`、`metadata_match`。
- `summary_penalty` 已由 retriever 处理；`min_similarity` 过滤在 engine 层
  （Python `_search_locked`）：`floor > -1` 时按原始余弦过滤，再截断
  `requested_k`。T1 用例 min_similarity=-1。
- `ns`：query.metadata_filters 追加 `"ns"`。

### 3.5 stats / export / regions

- `memory_stats`：total/active/archived(cold_count)/summarized/total_hits/
  avg_weight/avg_importance/avg_hit_count/oldest_age_days（active 非空才计算；
  `(now - min created_at)/86400`）。
- `region_stats`：调 `aik_space_region_stats`（会 sync geometry）。
- `engine_stats`：memories、regions、splits、merges、consolidations=0、
  compressions=0、graph_edges、provider=model_name、policy{full_memory,
  importance_threshold,decay_enabled}；v2/wal/maintenance/telemetry/namespaces
  键在关闭时**不出现**。
- `export`：`{"memories":[...], "graph":{"edges":[...]}, "stats":{...}}`。
- `regions`：`{"count":n,"regions":[Region.to_dict()...]}`，dict 插入序。

### 3.6 校准

`aik_engine_new` 复刻 `_calibrate_region_threshold`：仅当
`region.min_join_cosine` **非显式**、值仍为 0.70、provider 不是 `hashing`
时改成 0.55。T1 config 显式写了 0.7，不受影响。

## 4. 测试（主会话亲验）

`test_config`：
- 默认配置 DOM 与 `vectors/api/reference.json` 的 `final_export.body.config`
  逐键逐序比较（mask `storage.path`）；
- 载入 `cases/api_cases.json` 的 `config_template`（`<TMP>` 替换）后，
  `storage.path`、`retrieval.fusion` 等覆盖生效，其余保持默认；
- `is_explicit` 对显式/默认键分别正确。

`test_engine`（读 `cases/api_cases.json` + `vectors/api/reference.json`）：
1. 临时目录、冻结时钟（`frozen_now`）、确定性 id 生成器。
2. 建 engine（config_template + `<TMP>`）。
3. `/import` 的 13 条种子 → 与 reference 的 `seed_import` 只比 `imported=13`。
4. 依次执行 19 步的 engine 等价操作，比较：
   - memory dict 逐键逐序（id 按文本映射；region_id 按成员文本集合映射；
     neighbors/children 映射后排序）；
   - search：count + 结果（同分按集合，1e-9）；breakdown 9 键；
   - stats/export/regions：逐键逐序，浮点 1e-9；
   - hit 结果 4 个 round 值。
5. 输出 `checks=N mismatches=0`；失配打印 `steps[search_law].results[0].score`。
6. 独立复核：可选 `AIK_ENGINE_DUMP=path` 输出 TSV（query id/文本/命中 key/score/
   breakdown.final），主机 `check_engine.py` 与 reference 对比。

## 5. 允许差异

| 项 | 说明 |
|---|---|
| 新 id | Python uuid4；C id_fn。/import 固定 id 逐位保留 |
| region_id / 新 region id | 按成员文本集合 canonical |
| 浮点末位 | 1e-9 |
| stats.goldest_age/均值 | 1e-9 |
| 同分顺序 | 按集合 |

## 6. 禁改

- 不改 `store/`、`memory/`、`retrieval/` 既有文件（B 路只允许追加
  `space/space.h`/`space.c` 的 load/bulk/id_fn）。
- 不改宿主镜像、参考树、生产 VM；不 commit/tag；构建 `flock` 串行。

---


## 原件：T4B-DESIGN.md（2026-11-02）

# T4b 设计：SME HTTP 服务（5 端点 + T1 契约路由）

> 依据 `TASK-BOOK.md` §6（T4）、§7.2；engine 契约见 `T4A-DESIGN.md` §3，
> 已实现并 8,456 项差分 0 差异。REF-PY：记忆插件 `e72bc75`。

## 1. 交付

```
agent/ai/include/smehttp/http.h
agent/ai/smehttp/http.c        # HTTP/1.1 解析 + 响应 + 路由分派
agent/ai/smehttp/routes.c      # 10 条路由 handler + Pydantic v2 校验形状
agent/ai/smehttp/main.c        # smehttp 二进制
agent/ai/smehttp/Makefile      # libaiksmehttp.a + smehttp + test_http
agent/ai/smehttp/tests/test_http.c
```

本轮路由（T1 的 19 步覆盖）：
```
GET  /health
GET  /stats
POST /memories
POST /memories/batch
POST /memories/search
GET  /memories/{id}
POST /memories/{id}/hit
GET  /export
GET  /regions
POST /import
```
其余 25 条路由（config center/CRUD/regions search/evolve/graph/facts/...）T4c。

## 2. HTTP 层

- POSIX socket，`127.0.0.1`，`SO_REUSEADDR`；`--port 0` 时由内核选端口。
- HTTP/1.1：请求行 + header（大小写不敏感）+ `Content-Length`；**响应后关闭连接**
  （`Connection: close`）。不支持 chunked 请求体（返回 411），不实现 TLS。
- 请求体上限 8 MiB；header 上限 64 KiB；单请求读超时 10s。
- 响应：`HTTP/1.1 <status> <reason>\r\nContent-Type: application/json\r\n
  Content-Length: N\r\nConnection: close\r\n\r\n<body>`；body 为
  `aik_json_dump` 紧凑 JSON（ensure_ascii=False 等价）。
- 路由：精确路径表 + `/memories/{id}`、`/memories/{id}/hit` 两种前缀。
  未知路径 → `404 {"detail":"Not Found"}`。
- 鉴权中间件（`api.auth_token` 非空才启用）：
  放行 `/health`、`/docs`、`/redoc`、`/openapi.json`、`/`、`/static*`；
  其余必须 `Authorization: Bearer <token>` **完全相等**，否则
  `401 {"detail":"unauthorized"}`。token 每请求从当前 config 读。
- `Service` 头不需要；`content-type` 固定 `application/json`（与参考一致，
  无 charset）。

## 3. 路由语义（逐条对齐 server.py）

### 校验（Pydantic v2 形状）
错误体：`{"detail":[{"type","loc","msg","input"[,"ctx"]}, ...]}`；
`loc` 从 `["body", ...]` 起。本轮实现：
- `missing`：`Field required`，`input` = 整个 body 对象
  （batch 项为该项对象，loc 追加 `["body","memories",i]`）。
- `string_type`：`Input should be a valid string`；
  `dict_type` / `list_type` / `int_type` / `float_type` / `bool_type` 同理。
- `value_error`（text 全空白）：`Value error, text must not be blank`，
  `input` 为原字符串，`ctx":{"error":{}}`。
- 多条错误按 **模型字段声明顺序** 收集（AddMemoryRequest：text, metadata,
  tags, importance, source, link_to, link_kind, ns, conversation_id；
  SearchRequest：text, top_k, top_regions, metadata_filters, tags,
  region_retrieval, include_archived, graph_expand, ns, conversation_id,
  include_history；BatchRequest：memories）。
- JSON 解析失败：`422 {"detail":[{"type":"json_invalid","loc":["body",0],
  "msg":"JSON decode error","input":{},"ctx":{"error":"..."}}]}`（尽力）。

### 各路由
- `GET /health`：`{"status":"ok","memories":len(eng.memories)}`（含 archived）。
- `POST /memories`：校验 → `aik_engine_add`；返回 `aik_memory_to_json(m,1)`。
  引擎失败（非校验）→ `500 {"detail":"Internal Server Error"}`。
- `POST /memories/batch`：`memories` 为 AddMemoryRequest 列表；逐条 add；
  返回 `{"added":n,"dropped":len-n,"total":len}`；中途失败 → `500` 且
  detail 为 `{error,failed_index,committed_ids,committed_count,
  recovery_required:false,failed_item_status:"not_committed"}`。
- `POST /memories/search`：构造 `aik_search_query`（ns 合并进
  metadata_filters）；`aik_engine_search`；返回
  `{"query":text,"count":n,"results":[aik_search_hit_to_json...]}`。
- `GET /memories/{id}`：`aik_engine_get`；无 → `404 {"detail":"memory not found"}`；
  有 → `aik_memory_to_json(m,1)`。
- `POST /memories/{id}/hit`：`aik_engine_reinforce`；1 → 404 同上；0 → 结果 OBJ。
- `GET /stats`：`aik_engine_stats`。
- `GET /export`：`aik_engine_export`。
- `GET /regions`：`aik_engine_regions`。
- `POST /import`：`{"memories":[dict...]}` 必填 list；`aik_engine_import` →
  `{"imported":n}`。

## 4. 二进制 `smehttp`

```
smehttp --config PATH [--host 127.0.0.1] [--port 8000] [--frozen-now F]
```
- 读配置（`aik_config_load`），建 engine（真实 urandom id；`--frozen-now`
  时时钟返回该值，供差分回放；否则 `time(NULL)`）。
- `storage.path` 存在则 `aik_engine_load`（失败退出非 0）；不存在跳过。
- 绑定成功后 stdout 打印 `LISTENING <actual_port>\n` 并 flush，然后循环
  `aik_http_server_serve_one(s, -1)`。
- SIGINT/SIGTERM 干净退出（0）。

## 5. 测试

`test_http`（C，fork 子进程起服务，父进程用裸 socket）：
1. `GET /health` 200，body `{"status":"ok","memories":N}`。
2. `POST /memories` 有效 → 200，含 `id`/`embedding`/`metadata`。
3. `POST /memories` 空白 text → 422，`detail[0].type=="value_error"`。
4. `POST /memories` 缺 text → 422，`type=="missing"`。
5. `GET /memories/m_ffffffffffff` → 404 `{"detail":"memory not found"}`。
6. `POST /memories/search` → 200，`count>0`，results[0] 有 25 键。
7. `GET /nope` → 404 `{"detail":"Not Found"}`。
8. auth：`api.auth_token="secret"` 的第二个服务：
   - `GET /health` 无 token → 200（放行）；
   - `GET /stats` 无 token → 401 `{"detail":"unauthorized"}`；
   - `GET /stats` 带正确 token → 200；
   - 错误 token → 401。
9. 输出 `SUMMARY http checks=N mismatches=M`，exit 0/1。

**端到端差分（主会话亲跑）**：`parity/replay_api_http.py` 启动 `smehttp
--frozen-now <frozen_now>`，POST /import 13 条种子后用 `http.client` 重放
`cases/api_cases.json` 的 19 步，产出与 `record_api.py` 同 schema 的
`actual.json`，再 `compare.py --kind api --float-tol 1e-9` 比对；
要求 0 差异。

## 6. 允许差异 / 限制

- HTTP 响应头（Date/Server）不比较；`content-type` 固定 `application/json`。
- 单线程顺序处理（uvicorn 是并发）；同一客户端串行请求等价。并发/keep-alive
  T4c 再评估。
- chunked 请求体不支持；`Content-Length` 是客户端默认。
- 仅 hashing provider（engine 已 fail-closed）。
- 422 只覆盖本轮模型字段的常见类型错误；深层嵌套/联合类型后续补。

---


## 原件：T4E-DESIGN.md（2026-11-02，E1 契约）

# T4e 设计（E1：配置库 + 动力学实现）

> 2026-11-02 · REF-PY `e72bc75`（宿主 `C:\Users\〈账号〉\Desktop\记忆插件`）· 基线 `abe040c`
>
> 本文件是 T4e 第一批两路开发（E1-A 配置库 / E1-B 动力学）的唯一契约。
> HTTP 路由与热重建在下一批（E2）实现，本轮**不改** `smehttp/routes.c`、
> `smehttp/http.c`、`smehttp/main.c`。

## 0. 数据与生成物（已由主会话产出，禁改）

| 文件 | 作用 | 状态 |
|---|---|---|
| `agent/ai/include/smeconfig/config_items.h` | 结构体 + API 契约 | **只读**，要改先报告 |
| `agent/ai/smeconfig/config_items_data.h` | 101 项 / 5 预设 / 10 分组数据 | **生成物，禁手改** |
| `parity/vectors/config/groups_default.json` | 默认配置的 GET /config `groups` 期望（25,644 B） | 只读 |
| `parity/vectors/config/groups_mutated.json` | 改过密钥/令牌/枚举/阈值的 `groups` 期望 | 只读 |
| `parity/vectors/config/presets.json` | `presets` 摘要期望（761 B） | 只读 |
| `parity/vectors/config/config_file.expected.txt` | `save_config()` 逐字节输出，LF（15,208 B） | 只读 |
| `parity/vectors/dynamics/dynamics.vectors.json` | consolidation/compression 期望（104,936 B，sorted 成员序 oracle） | 只读 |

生成器（宿主，参考树只读）：`work/refactor/scripts/gen_config_items.py`。
重新生成命令：

```
python -B -I work/refactor/scripts/gen_config_items.py <REF> <OUT>
```

## 1. E1-A：配置库 `smeconfig/config_items.c`

### 1.1 允许改的文件

```
agent/ai/smeconfig/config_items.c                （新建）
agent/ai/smeconfig/tests/test_config_items.c     （新建）
agent/ai/smeconfig/Makefile                      （加构建/测试规则）
```

禁止：`include/smeconfig/config_items.h`、`smeconfig/config_items_data.h`、
`smeconfig/config.c`、`engine/**`、`smehttp/**`、`store/**`、`tests/run_all.sh`
（主会话最后统一接线）、参考树、宿主镜像。

### 1.2 实现语义（逐条对齐 REF-PY）

- `aik_config_item_find` / `aik_config_preset_find`：线性查找（101/5）。
- `aik_config_item_get`：从完整配置 DOM 按`.`逐段走 OBJ；缺失/非 OBJ → NULL。
- `aik_config_item_has`：get 非 NULL（值 `null` 也算存在）。
- `aik_config_item_default`：解析 `default_json` 成新 DOM。
- `aik_config_item_set`：深拷贝（dump+parse），途中缺段建 OBJ；用
  `aik_json_obj_set` 保持已存在键的位置。
- `parse_value`（`aik_config_item_parse`）：
  - 先 `strip`（Python `(raw or "").strip()`，去 Unicode 空白）；
  - `required && raw==""` → `"<name> 不能为空，请输入一个值"`；
  - bool 映射表：`1/0/true/false/yes/no/on/off/y/n/开/关/是/否`（casefold），
    非法 → `"请输入 开/关（或 1/0 / true/false / on/off）"`；
  - enum：空串→`""`；否则大小写不敏感匹配，返回**注册表规范写法**；失败 →
    `"可选值：a / b / c"`（`""` 显示为"空"，用 `c or '空'`）；
  - interval：`off/none/关/关闭` → 1000000000，否则按 int；
  - int/float 走 `_parse_number`：cast 失败 → `"<name> 必须是整数|数字"`；
    非有限 → `"<name> 必须是有限数字"`；< min → `"<name> 不能小于 <min:g>"`；
    > max → `"<name> 不能大于 <max:g>"`（`%g` 形态：0.1 → `0.1`，7.0 → `7`）；
  - str 返回 stripped 原文。
- `validate_value`（`aik_config_item_validate`）：
  - NULL → `"值为空"`；
  - bool：只认 `AIK_JSON_BOOL`，否则 `"应为 开/关（true/false）"`；
  - int/interval：只认 INT（BOOL 不算），否则 `"应为整数"`；范围文案同上
    （无名称前缀，`"不能小于 1"`）；
  - float：INT/NUM 都算（BOOL 不算），否则 `"应为数字"`；非有限
    `"必须是有限数字"`；范围同上；
  - enum：`""` 合法；`value` 必须是 STR 且 ∈ choices，否则
    `"可选值：a / b"`（不显示"空"）；
  - str：STR 合法，否则 `"应为字符串"`。
- `aik_config_defaults_build`：101 项默认，ITEMS 插入序。
- `aik_config_complete`：缺项补默认（已存在不动）。
- `aik_config_load_file`：`utf-8-sig`（允许 BOM）；文件不存在/读失败/解析
  失败/顶层非 OBJ → `aik_config_defaults_build()`；成功返回解析 DOM。
- `aik_config_save_file`：`complete` + 设置 `_help`（101 项 path→desc，
  ITEMS 原序；已存在的 `_help` 保持原位置）。格式必须与 Python
  `json.dump(cfg, fh, ensure_ascii=False, indent=2)` 逐字节一致：
  两空格缩进、数组/对象空写 `[]`/`{}`、`", "`/`": "` 分隔、文件**无结尾
  换行**；UTF-8 原样（不转义非 ASCII）；数字用 store_json 的 dtoa。
  原子写：同目录 `mkstemp` + fsync + rename + 目录 fsync（父目录 `mkdir -p`）。
- `aik_config_display`：dict 段剔除 null 叶子（非 dict 值原样）。
- `aik_config_groups_build`：见头文件注释；`value` 取 `get`，
  缺失时回退 item.default；`default` 取 item.default；`modified` 用
  `aik_config_value_equal(value, default)` 取反；`minimum/maximum` 解析成
  JSON 数字（无则 null）；`choices` 仅 enum 下发；api_key 后缀特殊处理。
- `aik_config_presets_build`：key,name,description,count。
- `aik_config_validate_all`：遍历 ITEMS，`has_value` 才校验；失败行格式
  `[{path}] = {repr(value)}：{error}`（`repr` 按 Python：字符串单引号、
  True/False、None、整数、浮点 repr；只需覆盖配置里出现的类型）；再追加
  `_required_warnings`（见下）。
- 条件必填（`_required_warnings`）：
  - LLM 已配置（`llm.base_url` 非空且不是"OpenAI 默认地址 + api_key 空"
    的组合）→ `llm.model`、`llm.api_key` 任一 blank 各一条：
    `"[llm.model]：LLM 已配置（llm.base_url）时 模型 必填"`；
  - `embedding.base_url` 非空 → `embedding.api_key` blank 一条：
    `"[embedding.api_key]：已配置 embedding.base_url 时 API 密钥 必填"`。
- `aik_config_value_equal`：Python `==` 语义；BOOL 与 INT/NUM 数值比较
  （True==1/False==0）；STR 字节相等；数组/对象递归；NULL==NULL。

### 1.3 测试（`test_config_items.c`，必须写死期望）

最低覆盖（全部 0 失配；输出一行 `test_config_items: N checks, 0 failed`）：

1. 注册表：101/5/10；`llm.base_url` 等抽样字段；`api_key` 结尾项数量。
2. `groups_build(aik_config_display(defaults))` 与
   `groups_default.json` **逐字节**一致（dump 后比较）；`presets_build` 与
   `presets.json` 逐字节一致。
3. mutated：构造 SMEConfig 默认 DOM 的副本，按
   `groups_mutated.json` 的输入改动（llm/embedding api_key、api.auth_token、
   embedding.provider=openai、retrieval.fusion=weighted、
   llm.reasoning_effort=none、consolidation.similarity_threshold=0.9），
   `groups_build(display)` 与 mutated 向量逐字节一致（含掩码 `******` 与
   `set:true`）。
4. `save_file` 输出与 `config_file.expected.txt` 逐字节一致；`load_file`
   再读回后与保存前的完整 DOM 等价（`_help` 也要在）。
5. `parse_value` 正/负例 ≥ 40：bool 全同义、enum 大小写、interval off、
   int/float 边界、NaN/inf、required、错误文案逐字。
6. `validate_value` 正/负例 ≥ 30（含 bool 当 int、int 当 float、enum
   非字符串、NULL）。
7. `validate_all`：默认配置 0 告警；注入 LLM/embedding 配置后告警条数与
   文案逐字。
8. `load_file`：缺失/坏 JSON/顶层数组 → 101 项默认。
9. `value_equal`：True==1、False==0、1==1.0、数组/对象、字符串。

### 1.4 自检命令（原样贴输出）

```
cd ~/aikernel-repo-alpha11/agent/ai
flock /tmp/aik-build.lock make -C smeconfig clean all
flock /tmp/aik-build.lock make -C smeconfig test
./smeconfig/tests/test_config_items
```

要求：`-Wall -Wextra -Werror` 0 warning；`test_config` **527 不降**；
`test_config_items` 新增全过。

## 2. E1-B：consolidation / compression

### 2.1 允许改的文件

```
agent/ai/engine/engine.c                  （追加实现，不改既有语义）
agent/ai/include/engine/engine.h          （追加 2 个 API 声明）
agent/ai/engine/tests/test_dynamics.c     （新建）
agent/ai/engine/Makefile                  （加测试规则）
```

禁止：`engine/memory.c`（除非必须，先报告）、`smeconfig/**`、`space/**`、
`retrieval/**`、`store/**`、`smehttp/**`、`tests/run_all.sh`、参考树、宿主镜像。

### 2.2 追加 API

```c
/*
 * aik_engine_consolidate - 对齐 sme/dynamics/consolidation.py
 * 成功 0，*out 为 {"created":[memory.to_dict(include_embedding=1)...]} 的
 * ARR（创建序），调用者 aik_json_free。
 */
int aik_engine_consolidate(aik_engine *e, aik_json **out_created,
                           char *err, size_t errlen);

/* aik_engine_compress - 对齐 sme/dynamics/compression.py */
int aik_engine_compress(aik_engine *e, aik_json **out_created,
                        char *err, size_t errlen);
```

两条都按 Python `engine.consolidate()/compress()`：持引擎内部状态执行，
结束后 `_autosave()` 语义（当前 autosave 计数行为与引擎其它写路径一致），
计数器 `e->consolidations` / `e->compressions` 自增。

### 2.3 consolidation 语义（逐行对齐）

`find_groups(engine, max_groups=20)`：

1. 按 `space.regions` **插入序**遍历 Region；
2. 成员 = `region.member_ids` **按 id 字符串升序**（`sorted()`）∩ `memories`，
   过滤 archived 与 `source=="summary"`；`len < min_group_size(=3)` 跳过。
   **有意确定性修正**：参考实现的 `Region.member_ids` 是 `set`，迭代序由
   CPython 字符串哈希决定、每进程随机；C 与 oracle 统一取 `sorted(id)`，
   否则同一快照两次运行分组都可能不同（R9 同类问题）。
3. 按 `metadata["ns"]` 的 `str()` 分桶（缺失 = `""`），桶插入序 = 成员首次
   出现序；桶内 `len < 3` 跳过；对每桶 `_find_groups_in_members`；
   `groups` 达到 20 立即返回（**注意**：检查点在桶循环之间与簇循环之间）；
4. 桶内：`members.sort(key=importance, reverse=True)`（稳定排序，等值保持
   member_ids 原序）；
   - 贪心簇：按排序后顺序取未用 anchor；对每个未用 other（非 anchor）算
     余弦（embedding 非空）≥ threshold(0.5) 则入簇；簇 size≥2 才标记 used
     并 append；**簇裁剪到 max_group_size(12)** 后若 size≥3 进 groups，
     `covered` 记录裁剪后成员；
   - 整区合并回退：若 `len(members) <= 12` 且 `len(covered)/len(members) < 0.6`
     且 `_region_coherent`（前 30 个成员两两余弦均值 ≥ threshold*0.6，
     最多 200 对）→ 整桶成员作为一个 group。
5. 逐组：
   - `_already_consolidated`：已有 `source=="summary"` 且
     `set(metadata.covers) == set(ids)` → 跳过；
   - `summary_source=="llm"` 且 LLM 可用 → 本阶段 C 无 LLM，按 template
     实现（配置为 llm 时用 template 并在报告标注限制）；
   - 模板文本：`topics = _common_tokens(group)`；
     `preview = "；".join(m.text for m in group[:3])`；
     `more = "，共{len}条" if len>3 else ""`；
     `topics` 非空 → `关于「{topics}」的 {len} 条相关记忆{more}：{preview}`，
     否则 `{len} 条相关记忆{more}：{preview}`；
   - `_common_tokens`：对每条 `aik_tokenize(text, cjk_bigram=0)` 取**集合**
     累加计数；候选 = cnt≥2 且 len(tok)≥4（**Unicode 字符数**，不是字节）；
     排序键 `(-cnt * len**2, tok)`，取前 4，`"、"` 连接；
   - `summary_memory(text, member_ids, importance=0.75)`：内部创建
     `source="summary"`、`tags=["summary"]`、`summary=text` 的记忆（正常
     add 管线：嵌入、space 插入、BM25、id/时钟；**id 由引擎 id_fn 生成**）；
     然后对每个 member 依次 `set_parent(mid, summary.id)`（追加 children、
     `summary→mid` 边 kind=summary/weight=1/note="covers"）；metadata 追加
     `covers=sorted(ids)`（**字符串序**）、`consolidated_at=now()`；若组内
     非空 ns 值恰有 1 个，`metadata["ns"]` 为该值；
   - `created` 追加该 memory；`consolidation_count++`。
6. 全部结束 `last_run_at=now()`。

### 2.4 compression 语义（逐行对齐）

`find_compressible(engine, max_regions=10)`：

1. 按 Region 插入序遍历；`region.size < min_region_compact(8)` 跳过；
2. `_region_compressed`：已有 `source=="summary"` 且
   `metadata.compresses_region == region.id` → 跳过；
3. 候选 = region.member_ids **按 id 字符串升序**（`sorted()`）∩ memories，过滤 archived、
   `source=="summary"`、`age_days(last_hit) >= age_days_threshold(3.0)`；
   `age_days = (now - last_hit)/86400`；
4. 按 ns 分桶（同 2.3），桶内 `len >= min_region_compact` 才 append 到
   out；`len(out) >= 10` break；
5. 对每个候选列表：
   - `region_id = space.region_for(candidates[0].id)`（可能 NULL）；
   - 摘要文本：template → `preview = "；".join(m.text for m in candidates[:5])`；
     `more = " 等{len}条" if len>5 else ""`；
     `长期记忆摘要（{len}条）{more}：{preview}`；
   - `summary_memory(..., importance=0.7)`；metadata：`compresses_region`、
     `compressed_at=now()`、`cover_count=len`、`covers=sorted(ids)`；ns 同；
   - `compression_count++`。

### 2.5 测试（`test_dynamics.c`）

用 `AIK_PARITY_VECTORS=<parity/vectors>` 定位数据：

1. 复制 `storage/engine.json.gz` 与快照 `embedding_file` 指定的 npz 到临时
   目录，`aik_engine_new`（配置用默认，时钟 `1775000000.0`，随机 id 用
   `/dev/urandom` 或测试自增均可）+ `aik_engine_load`；
2. 断言 before：549 memories / 226 regions / merges=8；
3. `aik_engine_consolidate` → created 数 = **20**；与
   `dynamics.vectors.json` 的 `consolidate.created` 逐条比较：
   - text/summary/tags/source/importance/created_at/last_hit/version/
     freshness/weight/hit_count/decay_factor/archived 精确；
   - `children_texts` 顺序精确；`metadata` 中 `covers` **按文本多重集**比较，
     `consolidated_at` 精确，`ns` 存在性一致；
   - 嵌入仅比较维度（hashing 向量逐位相同，可选：dump 后 memcmp）；
4. 断言 after：569 memories / 226 regions / consolidations=20；
5. `aik_engine_compress` → created 数 = **10**；同法比较 `compress.created`；
   断言 579 memories / compressions=10 / merges 不变；
6. 二次调用：`consolidate` → **0**（全部已覆盖）；`compress` → **1**
   （首轮 summary 会把某个 size<8 的 Region 顶过门槛——参考实现本身如此，
   已由 oracle 记录 `idempotent.again_compress=1`）。二次后 580 memories /
   20 consolidations / 11 compressions；
7. 空库/小库边界：新引擎空库调用两 API → 0，不崩溃；
8. **负向对照**：把比较器临时改成错值（脚本参数 `--negate`）必须失败，
   证明比较器真的在比。

要求输出 `test_dynamics: 1393 checks, 0 failed`；`--negate` 必须失败。

> oracle 来源：`parity/rec/record_dynamics.py` 用参考实现复算，唯一改动是把
> Region 成员迭代序固定为 `sorted(member_ids)`（`find_groups` 等价实现 +
> `find_compressible` 猴补丁）。同一命令在宿主与 L1 产出逐字节相同
> （sha256 `5b896c03…`）。

### 2.6 自检命令（原样贴输出）

```
cd ~/aikernel-repo-alpha11/agent/ai
flock /tmp/aik-build.lock make -C engine clean all
flock /tmp/aik-build.lock make -C engine test
AIK_PARITY_VECTORS=~/aikernel-longterm/parity/vectors ./engine/tests/test_dynamics
```

要求：0 warning；`test_engine` **291 不降**；`test_dynamics` 全过。

## 3. 共同纪律

- 只改 L1；参考树只读（`python -B`，不写 .pyc）。
- 构建必须 `flock /tmp/aik-build.lock`，并发 ≤2。
- 不提交 git（主会话验收后统一 closeout）；不写报告以外的临时文件到仓库。
- 交付：代码 + 测试 + 一页 `work/refactor/T4E-E1-A.md` / `T4E-E1-B.md`
  （或 L1 上 `~/aikernel-longterm/` 同名），写清实现点、与参考的已知差异、
  自检输出原文。
- 遇到无法对齐的语义：停下写报告，不许"改期望凑数"。

---


## 原件：T4E-E1-B.md（2026-11-02，E1-B 实现报告）

# T4e-E1-B：consolidation / compression 实现 + 差分测试

> 2026-11-02 · REF-PY `e72bc75` · 契约 `T4E-DESIGN.md` §0/§2
> 实现与测试已完成；**冻结向量不能作为精确 oracle**，原因与证据见 §0/§2。

## 0. 结论（先读）

1. **实现完成且与参考语义逐字段一致**：把参考实现的 Region 成员迭代顺序
   固定为 `sorted(member_ids)`（即 C 侧的唯一确定行为，也等于快照里的
   `member_ids` 数组顺序）后复算，30/30 条 created（20 consolidate +
   10 compress）的 text / children 顺序 / covers / 时间戳 / importance /
   ns / 计数全部相同。测试用该确定性向量时：
   `test_dynamics: 1393 checks, 0 failed`。
2. **冻结的 `dynamics.vectors.json` 不能作为精确 oracle**：参考实现
   `sme/models.py:147` 的 `Region.member_ids` 是 **`set`**（`from_dict` 里
   `set(data.get("member_ids", []))`，`to_dict` 才 `sorted(...)`）。加载后
   迭代顺序由 CPython 字符串哈希决定；未设 `PYTHONHASHSEED` 时每进程随机。
   因此冻结向量里的 children 顺序、以及部分分组**组成**本身不可复现——
   **参考实现自己也不能两次跑出同一个向量**。
3. 严格比对冻结向量：`test_dynamics: 1226 checks, 422 failed`。
   失配全部落在顺序/组成（children 237、covers 114、text/summary 25+25、
   ns 存在性 8、键数 8、cover_count 2）；**所有标量字段 0 失配**
   （created_at/last_hit/weight/importance/freshness/decay_factor/
   hit_count/version/archived/tags/source）。
4. 本任务未改参考树、未改期望值、未改 `config`/`space`/`retrieval`/
   `store`/`smehttp`/`run_all.sh`。`engine/memory.c` 未动。

## 1. 为什么冻结向量不可复现（证据）

参考代码：

- `sme/models.py:147` `member_ids: set[str]`
- `sme/models.py:227` `member_ids=set(data.get("member_ids", []))`
- `sme/dynamics/consolidation.py:52-57` 直接迭代 `region.member_ids`
- `sme/dynamics/compression.py:40-51` 同样直接迭代

实测（同一快照、同一 REF 代码，只改 `PYTHONHASHSEED`）：

| 运行 | consolidate 组大小序列 |
|---|---|
| 冻结向量 | 12,8,4,3,12,8,5,12,**3,3**,12,7,3,5,12,12,9,7,10,12 |
| seed 0 | 12,8,4,3,12,8,5,12,**12,7,3**,5,12,12,9,7,10,12,7,3 |
| seed 1 | 12,8,4,3,12,**5,8**,12,4,3,12,3,7,5,... |
| 同 seed 跑两次 | 完全一致 |
| 不设 seed 跑两次 | 不一致 |

- `PYTHONHASHSEED=0..15` 全部与冻结向量不同（序列与组集合都不同），
  说明录制进程的哈希种子未知且未记录。
- 快照 importance 只有 19 个离散值（0.05 步长）；26 个候选 Region 中
  17 个存在同分并列。`members.sort(key=importance, reverse=True)` 的稳定
  排序把并列顺序交给 set 迭代序 → 贪心 anchor 顺序变化 → 分组组成变化。
- 与冻结向量相比：consolidate 20 组中 **16 组成员集合完全相同**，4 组
  因并列顺序改变而不同；compress **10/10 组集合完全相同**，仅组序
  （同一 Region 的两个 ns 桶先后）与组内成员顺序不同。
- 与 seed 0 相比：C 的组集合 19/20 相同（第 7 组不同）。
  组大小序列与 seed 0 几乎一致，仅两个 3 组的位置互换。

结论：这不是 C 侧实现差异，而是参考实现的**输入顺序不确定**。C 侧按
设计稿 §2.3/§2.4 的 "region.member_ids 顺序" 执行，而 C 的
`aik_space_load_state` 保留快照数组顺序（= `sorted(member_ids)`），
是该契约唯一可确定的读法。

## 2. 另一处契约偏差：compress 二次调用并非恒为 0

§2.5#6 要求二次 `compress` 返回 0。参考实现（确定性成员序）实测：
第二次 `compress` 生成 **1** 条，终态 580 memories / compressions=11。
原因：首次压缩产生的 summary 会加入某个原先 size<8 的 Region，使其越过
`compression.min_region_compact=8`；该 Region 未被压缩过
（`compresses_region` 不同），其 ≥8 条旧记忆再次成为候选。
C 侧与参考完全一致（同样 1 条、580/11）。`consolidate` 二次调用为 0
（covers 集合相同），C 与参考一致。

## 3. 实现点

`engine.c`（追加 ~1000 行，既有语义不变；`aik_engine_add` 抽出
`engine_add_core`（不含 autosave），`aik_engine_add` = core + autosave，
行为逐字节不变，test_engine 291 复验）：

- `aik_engine_consolidate`：`dyn_find_groups` 按 Region 插入序 → 成员过滤
  （archived / source=="summary"）→ `min_group_size=3` →
  `str(metadata["ns"])` 分桶（桶序=首次出现序）→ 桶内 importance 降序
  （稳定排序）→ 贪心聚类（余弦 ≥ `consolidation.similarity_threshold`，
  簇 ≥2 才标记 used）→ 簇裁剪到 `max_group_size` 后 ≥3 成组 →
  小桶（≤max_group_size）覆盖率 <0.6 且 `_region_coherent`（前 30 个
  成员两两余弦均值，最多 200 对，break 只退内层）时整桶融合 →
  最多 20 组（桶循环之间 + 簇循环之间检查）。
  逐组：`_already_consolidated`（summary 的 covers 集合相等）→ 模板摘要
  （`_common_tokens`：每条 tokenize 集合计数、cnt≥2 且码点长度≥4、
  `(-cnt*len^2, tok)` 排序取 4、`、` 连接）→ `summary_memory`（正常 add
  管线 + summary=text + 每个成员 `set_parent`（parent 边）+
  summary→member（kind=summary/weight=1/note="covers"））→
  metadata `covers`(sorted ids) / `consolidated_at` / 唯一非空 ns →
  `consolidations++`；结束单次 autosave。
- `aik_engine_compress`：Region 插入序 → `size >= min_region_compact` →
  `_region_compressed`（compresses_region 相等）→ 候选过滤（archived /
  summary / `age_days(last_hit) >= age_days_threshold`，`max(0,·)`）→
  ns 分桶（桶 ≥ 阈值才入选）→ 最多 10 组 → `region_for(candidates[0])`
  取 Region id → 模板文本（前 5 条 + `" 等{n}条"`）→ summary importance
  0.7 → metadata `compresses_region`/`compressed_at`/`cover_count`/
  `covers`(sorted)/ns → `compressions++`；结束单次 autosave。
- 嵌入/space/BM25/id/时钟全部复用既有 add 管线；返回
  `{"created":[…to_dict(include_embedding=1)]}` 的 ARR。

## 4. 自检输出原文

```
$ cd ~/aikernel-repo-alpha11/agent/ai
$ flock /tmp/aik-build.lock make -C engine clean all
make: 进入目录“~/aikernel-repo-alpha11/agent/ai/engine”
rm -f engine.o memory.o libaikengine.a tests/test_engine tests/test_dynamics
cc -Wall -Wextra -Werror -std=c11 -O2 -g -I../include -c -o engine.o engine.c
cc -Wall -Wextra -Werror -std=c11 -O2 -g -I../include -c -o memory.o memory.c
ar rcs libaikengine.a engine.o memory.o
make: 离开目录“~/aikernel-repo-alpha11/agent/ai/engine”
```
（0 warning）

```
$ flock /tmp/aik-build.lock make -C engine test
...
cc -Wall -Wextra -Werror -std=c11 -O2 -g -I../include -c -o config_items.o config_items.c
In file included from config_items.c:28:
config_items_data.h:334:44: error: invalid initializer
  334 | const aik_config_item aik_config_items[] = AIK_CONFIG_ITEMS;
config_items_data.h:351:46: error: invalid initializer
  351 | const aik_config_group aik_config_groups[] = AIK_CONFIG_GROUPS;
config_items_data.h:475:48: error: invalid initializer
  475 | const aik_config_preset aik_config_presets[] = AIK_CONFIG_PRESETS;
make[1]: *** [Makefile:40：config_items.o] 错误 1
make: *** [Makefile:60：../smeconfig/libaiksmeconfig.a] 错误 2
```
这是 E1-A 的生成物缺陷（数组初始化数组，不是合法 C），与本任务无关，
但会挡住 engine 的递归构建。为完成本任务自检，test_engine /
test_dynamics 用 `cc` 直接链接（smeconfig 只用 `config.o`）：

```
$ ar rcs /tmp/t4eB-libsme/libaiksmeconfig.a smeconfig/config.o
$ cc -Wall -Wextra -Werror -std=c11 -O2 -g -Iinclude -o engine/tests/test_engine \
     engine/tests/test_engine.c engine/libaikengine.a \
     /tmp/t4eB-libsme/libaiksmeconfig.a retrieval/libaikretrieval.a \
     space/libaikspace.a store/libaikstore.a -lz -lm
$ cc -Wall -Wextra -Werror -std=c11 -O2 -g -Iinclude -o engine/tests/test_dynamics \
     engine/tests/test_dynamics.c engine/libaikengine.a \
     /tmp/t4eB-libsme/libaiksmeconfig.a retrieval/libaikretrieval.a \
     space/libaikspace.a store/libaikstore.a -lz -lm
$ ./engine/tests/test_engine
SUMMARY engine checks=291 mismatches=0
```

```
$ AIK_PARITY_VECTORS=~/aikernel-longterm/parity/vectors ./engine/tests/test_dynamics
test_dynamics: 1226 checks, 422 failed        # 冻结向量：预期失败（§1）
```

```
$ AIK_PARITY_VECTORS=~/aikernel-longterm/parity/vectors \
  AIK_DYNAMICS_VECTORS=~/aikernel-longterm/reports/T4E-E1-B/dynamics.sortedorder.vectors.json \
  ./engine/tests/test_dynamics
test_dynamics: 1393 checks, 0 failed          # 确定性 oracle
```

```
$ ... --negate
NEGATIVE CONTROL: mismatches=1153 (must be > 0)
test_dynamics: 1393 checks, 1153 failed       # 退出码 1
```

二次调用（确定性 oracle 断言，C 实测与参考一致）：
consolidate=0、compress=1（580 memories / 20 / 11）；
`before` 549/226/merges=8，consolidate 后 569/226/20，
compress 后 579/226/10。

## 5. 建议（需要主会话决策）

- **A（推荐）**：参考侧把动力学里的成员迭代改为
  `sorted(region.member_ids)`（或把 `Region.member_ids` 换成有序容器），
  用本报告的 `record_dynamics_sorted.py` 重录
  `dynamics.vectors.json`；C 侧**无需改动**，预期
  `1393 checks, 0 failed`。这同时消除参考自身的非确定性。
- **B**：重录时固定 `PYTHONHASHSEED`，C 侧复刻 CPython 3.10 set 迭代序
  （siphash13 + set 表 resize/probe）。可行但把解释器内部细节固化进产品，
  不推荐。
- **C**：保留冻结向量、把断言降为"组集合多重集"——仍会因 4 组组成差异
  失败，且弱化了 §2.5 的"顺序精确"，不建议。

## 6. 已交付文件

| 路径（L1） | 说明 |
|---|---|
| `agent/ai/engine/engine.c` | 追加 consolidate/compress 与全部静态辅助；add 管线抽 core |
| `agent/ai/include/engine/engine.h` | 追加 2 个 API 声明 |
| `agent/ai/engine/tests/test_dynamics.c` | 新建：严格逐条比对 + `--negate`；支持 `AIK_DYNAMICS_VECTORS` / `AIK_DYNAMICS_DUMP` |
| `agent/ai/engine/Makefile` | 加 `tests/test_dynamics` 规则与 `test-dynamics` 目标（`test` 仍只跑 test_engine，待 oracle 修复后并入） |
| `~/aikernel-longterm/reports/T4E-E1-B/record_dynamics_sorted.py` | 只读参考树、确定性重录脚本（可复现提案向量） |
| `~/aikernel-longterm/reports/T4E-E1-B/dynamics.sortedorder.vectors.json` | 确定性 oracle 提案（104,936 B，schema 与冻结向量一致 + `idempotent` 段） |

## 7. 已知差异 / 限制

- **LLM 摘要**：C 无 LLM；`summary_source=="llm"` 时仍走 template
  （与参考 `llm is None` 的分支一致，但与"配置了 LLM"的参考不同）。
- `str(metadata["ns"])` 对数组/对象类型未实现（数据里只有字符串/缺键）；
  非字符串 ns 的桶键退化为 `""`。
- `consolidation.last_run_at` 无外部可观察字段，未落存储。
- `compress` 的 `region_for` 返回 NULL 时 metadata 写 JSON `null`
  （Python 写 `None`，JSON 等价）。
- 临时构建 workaround（§4）：`smeconfig/config_items_data.h` 修复后，
  `make -C engine test` 即可恢复；engine 本身 0 warning。

## 8. check 数

| 项 | 结果 |
|---|---|
| `test_engine` | 291 checks / 0 mismatches（不降） |
| `test_dynamics`（确定性 oracle） | 1393 checks / 0 failed |
| `test_dynamics`（冻结向量） | 1226 checks / 422 failed（oracle 缺陷） |
| `test_dynamics --negate` | 1393 checks / 1153 failed（退出码 1） |

---


## 原件：T4E-REPORT.md（2026-11-02）

# T4e 阶段报告：配置中心 + 动力学 + 追加路由 + WAL + 并发

> 2026-11-02 · REF-PY `e72bc75` · 基线 `abe040c`（T4a/T4b）· 本阶段收口 tag `t4-engine`

## 1. 交付概览

| 块 | 内容 | 证据 |
|---|---|---|
| **配置注册表** | 101 项 / 5 预设 / 10 分组，`parse_value`/`validate_value` 文案逐字、`save_config` 与 Python `json.dump(indent=2)` 逐字节（LF） | `test_config_items` **610**；groups_default/mutated/presets/config_file 四份向量逐字节 |
| **配置中心 5 路由** | `GET/PUT /config`、`POST /config/{preset,check,reset}`；热重建 export→new→import→swap；密钥掩码 `******`；`source` 状态；`save` 原子落盘 | HTTP 套件 **547**；整链差分 **27/0** |
| **有意修正** | `PUT /config` 嵌入闸门纳入 `mrl_dim/revision/hash_factors/hash_seed`（上游只比 provider/model/dim，会静默污染向量空间） | 差分里 `put.gate_mrl` 标为 intentional；C 返回 ok:false + 中文提示 |
| **动力学** | consolidation / compression 真实现（分组、ns 分桶、模板摘要、summary parent/children/graph、计数器、autosave） | `test_dynamics` **1393**；20 条 consolidate + 10 条 compress 逐字段一致；二次调用 0/1 与参考一致 |
| **确定性修正** | 参考 `Region.member_ids` 是 `set`，迭代序随进程随机；C 与 oracle 统一按 id 升序（`sorted()`），否则同快照两次分组都可能不同 | `dynamics.vectors.json` 104,936 B sha `5b896c03…`；`--negate` 1153 失配 |
| **追加路由** | `POST /consolidate`、`/compress`、`POST /import/file`（multipart）、`GET /visualize`（C 版 PCA PNG）、`GET /` 与 `/static/<file>` 配置 UI | 配置 UI 三份资源与参考逐字节（index 2,930 B / css 10,827 B）；PNG 1440×1080 合法 |
| **WAL** | `persistence.enabled`（json + fsync）真实可用：add/transaction 记录、按快照 seq 跳过、恢复+checkpoint、坏日志保留 | `test_wal_engine` **158**；19 步序列 WAL **45,686 B 与参考逐字节相同** sha `84de6b60…`；恢复 replayed=4 |
| **并发** | keep-alive（HTTP/1.1，空闲 5s）+ 每连接 detached 线程；引擎/配置处理持全局锁串行化 | `check_keepalive` **6/6**；8 客户端×5 写 0.18s，最终 40 条 |
| **回归** | 全部 C 套件 + T1/T4b 端到端 | 见 §3 |

## 2. 关键实现语义

- 配置 payload 键序：`path,name,value,default,help,type,choices,minimum,maximum,modified[,set]`；
  api_key 非空下发 `******` 且 `set=true`，PUT 回传掩码/空串视为"不修改"。
- 热重建：旧库非空时身份闸门 → export（memories 含向量 + graph）→ 新引擎 import →
  图边原样恢复 → 计数器口径 `old_total - new_space_count`（对齐参考 import 后整体覆盖）。
- 分组：`GROUP_DEFS` 原序、空分组不下发（visualization 无项）；组内 ITEMS 原序；
  `maintenance.*` 无前缀映射 → 落 `extensions`（与参考一致）。
- 配置落盘：`complete_config` 补 101 项 + `_help`（已有键保位）+ Python indent=2
  文本形态 + mkstemp/rename 原子写；Linux LF。
- 动力学：成员按 id 升序；importance 降序稳定排序；贪心簇 + 整区一致性回退；
  template 摘要（top token `-cnt*len², tok`，取 4）；compression 按 ns 分桶可对同一
  Region 生成多条摘要（参考行为）；二次 compress 可能 +1（summary 把 Region 顶过门槛）。
- WAL：op 键序照 Python 插入序，`seq` 最后；`add` 的 state 无向量时重放重编码；
  `transaction` 内向量不重编码；import 不逐条写、完成即 checkpoint；save 仅对配置
  存储路径截断 WAL。
- HTTP：每响应 `Connection: keep-alive|close`；请求处理（鉴权+分派）全局互斥；
  响应写回在锁外；静态文件只允许单段安全文件名（`..`/`/`/`\` → 404）。

## 3. 验收数字（主会话亲跑）

| 套件 | 结果 |
|---|---|
| store | 40,148 / 104 / 71 / 89 / 83 / 21 / 220，全 0 失配 |
| space | 4,252 + 4,120，全 0 失配 |
| retrieval | 1,765 / 42 / 18 / 118 / 12 / **2,684**，全 0 失配 |
| engine | 291 / 1,393 / 47 / **158**，全 0 失配 |
| smeconfig | 527 + **610**，全 0 失配 |
| smehttp | **547**，0 失配 |
| 真实 TCP 重放 T1 19 步 | **8,456 项 0 差异**（max_abs_delta 1.11e-16） |
| 配置中心整链差分 | 26 步 **27 检查 0 差异**；负向对照改一个字段即 FAIL |
| 真实 autocondense `SMEBridge` 零改动 | **9/9** |
| keep-alive / 并发 | **6/6**（8×5 写 0.18s） |
| `run_all.sh` / audit | **59/59** / PASS |

## 4. 有意差异 / 已知限制（必须在 T5 前知情）

| # | 项 | 说明 |
|---|---|---|
| 1 | `PUT /config` 闸门 | 比上游多 `mrl_dim/revision/hash_factors/hash_seed`；这是修正，不是回归 |
| 2 | 动力学成员序 | 参考 set 随机；C 固定 id 升序（可复现），oracle 同规则重录 |
| 3 | WAL `grouped` / sqlite 后端 | 明确拒绝（"未接线"），不静默降级；默认 `fsync` 完整可用 |
| 4 | LLM 连通性 ping | C 无 LLM HTTP 客户端；已配置 LLM + `ping=true` 返回 `ok:false` + 明确文案 |
| 5 | `/visualize` | matplotlib → C 版 PCA 散点 PNG（1440×1080，区域着色/质心/图边）；不追求像素一致 |
| 6 | `import/file` 非法 JSON | offset=0 文案与 CPython 一致；其他位置给 `offset=N: reason` |
| 7 | 启动期文件重放 | 显式键重放到配置 DOM（auth_token/storage 等实时生效）；已解析的 Region/检索参数在引擎构造后不重解析（手改文件重启的场景与参考有细差） |
| 8 | HTTP 并发 | 多连接并发但请求处理串行（单 worker 语义）；未实现多进程/多 worker |
| 9 | 单连接 pipelining | 同一 TCP 段内 pipeline 的第二个请求会丢（未支持） |

## 5. 文件与数据

- 配置注册表：`agent/ai/include/smeconfig/config_items.h`、`smeconfig/config_items_data.h`
  （生成物）、`smeconfig/config_items.c`
- 路由：`smehttp/routes_config.c`（配置中心 + consolidate/compress）、
  `smehttp/routes_extra.c`（import/file + visualize + 静态）、`smehttp/static/`（3 文件）
- WAL：`engine/engine.c` / `include/engine/engine.h` / `store/store_wal.c` /
  `include/store/store_wal.h`
- 测试：`test_config_items` / `test_dynamics` / `test_rebuild` / `test_wal_engine`
- 差分：`parity/rec/record_config.py`、`record_config_api.py`、`record_dynamics.py`、
  `record_wal_engine.py`；`parity/replay_config_http.py`、`check_keepalive.py`
- 向量：`parity/vectors/config/*`、`vectors/dynamics/dynamics.vectors.json`、
  `vectors/wal/wal_engine.reference.wal`
- 生成器：`scripts/gen_config_items.py`（宿主 + `~/aikernel-longterm/scripts/`）

---


## 原件：T4-LOG.md（2026-11-02）

# T4 执行日志（Engine + HTTP）

## 2026-11-02 — T4a 地基（config + space load）

- A 路：`smeconfig` 默认配置从 Python `SMEConfig().to_dict()` 生成（3,427 B，
  sha `9a519376…`，137 键/26 节），实现 DOM 覆盖、显式键、typed getters；
  `test_config` 527 checks。
- C 路：`aik_space_load_state`（成员∩向量、几何重算、剪空/悬挂边、
  membership、write_ops=0）、`set_bulk`、`set_id_fn`；T2 真快照 549 记忆 /
  226 Region / 1,461 边；`test_space_load` 3,880 → 4,120（加时钟）。
- 主会话亲验 + 负向对照（config api.port、region radius）均精确报路径。

## 2026-11-02 — T4a engine

- B 路：Memory 全字段、add/import/load/export/search/reinforce/archive/stats；
  进程内 API 适配器重放 T1 19 步，产出 `actual.json`。
- 首次比对 `compare.py` 8,456 项、40 差异，全部是 Region created_at/last_updated
  墙钟（space 内部 `time(NULL)`）。
- 修法：space 增 `aik_space_set_clock`（A 路），engine new/load 注入冻结时钟；
  `test_space_load` 4,120；engine 117 → 比对 **0 差异**（max_abs_delta 1.11e-16），
  actual.json 逐字节可复现。

## 2026-11-02 — T4b HTTP

- 3,385 行：HTTP/1.1 解析/响应、24 条路由、鉴权、Pydantic v2 422、`smehttp`。
- 主会话写 `replay_api_http.py`：真实 TCP 重放 T1 19 步 → **8,456/0**；
  负向对照（改参考 score +1e-6）→ exit 1。
- 真实 autocondense `SMEBridge` 原样指向 C 服务：health/digest/batch/search/
  hit/stats **9/9**。
- 修 `test_http` 64 checks；提交 `t4a-engine`（`c8a56bb`）。

## 2026-11-02 — T4c 持久化

- NPZ 写（`<U14`/`<f8>`/`<U32>`，ZIP store，原子写）；engine save/autosave、
  revision_stamp、旧代次清理；store 71 + 原 40,148/104/89/57/21/220 全绿。
- engine 写路径：update/delete（摘要级联）/search_regions/evolve/graph/link；
  engine 291 checks。
- 交叉验证：C 服务 autosave 写出的 `engine.json.gz` + npz，Python 参考
  `load_snapshot` 直接读，2 memories / 2 regions、向量与 bool metadata 正确。
- 踩坑：首次提交把测试二进制带进 git（29 文件）→ 删 tag/reset、`.gitignore`
  增加 C 二进制与 engine.actual.json、重新提交 `c8a56bb`（26 文件，无二进制）。

## 2026-11-02 — T4d 剩余路由

- PATCH/DELETE/archive/restore、regions/search、regions/evolve、graph/link；
  facts/profile/qapairs/metrics 关闭态空结构；`test_http` 64 → **287**。
- 主会话复跑 test_http 287、真实 TCP 8,456/0、SMEBridge 9/9。
- 未实现（保持 404，留 T4e）：consolidate/compress/import-file/visualize/config UI。
- 提交 `t4b-persist`（`abe040c`）；推送 + 宿主镜像 ff；快照 `t4b` 生成。

## 2026-11-02 — T4e 配置中心 / 动力学 / 追加路由 / WAL / 并发

- **配置注册表**：从 REF-PY 生成 101 项 / 5 预设 / 10 分组 C 表；`config_items.c`
  实现 parse/validate/文件读写/分组 payload。踩坑：生成器最初写成
  `const T a[] = AIK_CONFIG_ITEMS;`（聚合初始化不能拷数组），改为直接以公开名
  定义；`save` 向量是 Windows CRLF，归一为 LF（15,208 B）后逐字节比对。
- **配置中心 5 路由** + 热重建：embedding 闸门按 TASK-BOOK §7.3 纳入 mrl_dim/
  revision/hash_factors/hash_seed；`aik_engine_rebuild` 迁移记忆/图/计数器；
  `aik_http_server_set_engine` 热替换。踩坑：重建 import 会触发自动演化，
  参考随后用旧计数整体覆盖 → C 用 `base = old_total - new_space_count` 对齐。
- **动力学**：consolidation/compression 真实现。踩坑：参考 `Region.member_ids`
  是 set，迭代序随进程随机 → 冻结向量不可复现；C 与 oracle 统一 `sorted(id)`，
  oracle 用参考代码 + 排序成员序重录（104,936 B sha `5b896c03…`），20/10 条逐字段一致。
- **追加路由**：`/consolidate`、`/compress`、`/import/file`（multipart，缺失字段
  422 精确形状）、`/visualize`（C 版 PCA PNG，1440×1080）、`/` + `/static/<file>`
  （参考三份静态资源原样）。
- **WAL**：json + fsync 接线；add/transaction 记录键序照 Python，seq 最后；按快照
  seq 跳过重放；checkpoint 截断；坏日志保留。19 步 WAL 45,686 B 与参考逐字节相同。
  重建时补 `wal_seq` 延续（参考 export 携带 wal_sequence）。grouped/sqlite 明确拒绝。
- **并发**：keep-alive + 每连接线程，请求处理全局锁串行；8×5 写 0.18s。
- **门禁**：HTTP 547、config 527+610、engine 291+1393+47+158、space 4252+4120、
  retrieval 1765/42/18/118/12/2684、store 40,148/104/71/89/83/21/220；
  T1 重放 8,456/0；配置整链 27/0；SMEBridge 9/9；run_all 59/59；audit PASS。

---


## 原件：T4-REPORT.md（2026-11-02）

# T4 阶段报告（进行中）：Engine + HTTP 服务

> 2026-11-02 · REF-PY 记忆插件 `e72bc75` · `b9f89ea` → `c8a56bb`（t4a-engine）→ `abe040c`（t4b-persist）

## 1. 已完成（T4a–T4d）

| 块 | 内容 | 证据 |
|---|---|---|
| **配置** | 137 键默认配置（Python 生成，sha256 `9a519376…`）+ JSON 覆盖 + 显式键 | `test_config` **527** |
| **Space 恢复** | 快照 Region 原样恢复、成员∩向量、几何重算、剪空/悬挂边、bulk、id 钩子、时钟注入 | `test_space_load` **4,120**；`test_space` **4,252** 不降 |
| **Engine** | Memory 全字段、add/import/load/export、search、reinforce、archive/restore、stats、update/delete、search_regions、evolve、graph/link | `test_engine` **291** |
| **持久化** | NPZ 写（`<U14>`/`<f8>`/`<U32>`，numpy 可读）、save/autosave、revision_stamp、旧代次清理 | `test_npz_write` **71**；store 全量 40,148/104/89/57/21/220 不降 |
| **HTTP** | 单线程 HTTP/1.1、鉴权、422 Pydantic 形状、24 条路由（5 autocondense + CRUD/regions/graph/模块空态） | `test_http` **287** |
| **端到端** | 19 步 T1 API 在真实 TCP 上重放 | `compare.py` **8,456 项 0 差异** |
| **客户端零改动** | 参考 autocondense 的 `SMEBridge` 原样指向 C 服务 | health/digest/batch/search/hit/stats **9/9** |
| **互操作** | C 写 `engine.json.gz` + NPZ → Python 参考 `load_snapshot` 直接读 | 2 memories / 2 regions / 向量与 metadata 逐位 |
| **回归** | `run_all` | **59/59** |

## 2. 关键实现语义

- `add`：v1 直通；hashing 编码；importance clamp；space+BM25+graph；ns 追加；
- `import`：`Memory.from_dict` 语义、已有向量逐位保留、archived 只进 cold、bulk 后一次演化；
- `load`：快照 config 覆盖、Region 成员表为准、几何重算、write_ops=0（与参考一致）；
- `save`：schema_version=2 的 11 键序、module_state 空态、NPZ generation、原子写；
- `search`：T3 retriever + `SearchHit.to_dict` 25 键序、min_similarity、ns；
- `update`：text 改才重嵌入+space 重插；metadata 整替但保留 ns；仅实质变化 touched；
- `delete`：摘要派生递归删除、graph/neighbors/children/parent 清理；
- HTTP：Content-Length、连接关闭、`application/json`、open paths + Bearer 完全相等；
- 422：missing/string_type/list_type/int_type/value_error/json_invalid，loc 从 body 起、字段声明序。

## 3. 允许差异 / 限制

| 项 | 说明 |
|---|---|
| 新 id | C `/dev/urandom` 12 hex；导入固定 id 保留 |
| Region id | `r_`+12hex（engine 已注入 id_fn） |
| 浮点 | 1e-9；max_abs_delta 巡检 1.11e-16 |
| HTTP | 单线程、无 keep-alive、无 chunked 请求体、无 TLS；uvicorn 并发差异后续 |
| Pydantic | lax 强转（数字字符串等）未实现；深层联合类型未覆盖 |
| 尾部斜杠 | `/health/` 返回 404（Starlette 307） |

## 4. T4e 收口（2026-11-02，tag `t4-engine`）

以上 1–6 已全部完成，证据与已知限制见 `T4E-REPORT.md`：
配置中心 5 路由（101 项/5 预设/热重建/掩码/闸门修正）、consolidate/compress、
import/file、visualize（C PCA PNG）、config UI、WAL（json+fsync，逐字节）、
keep-alive/多客户端。剩余第 7 项（factgraph/factversion/profile/qapair/telemetry
开启态）留到 T5/T6 与对应模块一起做。

## 5. 备注

- T4a/T4b 的阶段性 tag：`t4a-engine`、`t4b-persist`（均已推 GitHub）。
- 完整 T4 收口 tag 仍应为 `t4-engine`，待 T4e 完成。
