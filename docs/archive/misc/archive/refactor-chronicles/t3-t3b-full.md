# T3/T3b 嵌入与检索 — FULL 编年史

> 生成：DOCMERGE-T15（2026-11-09）。本文件为该轨全部原件的逐字合并（FULL 编年史）；
> 原文一字未改、未删一段（含原文内既有勘误标记，保持原样）；原件验证后已移至
> `work/refactor/archive/docs-merged-20261109/T1-T5/`。

## 执行摘要

- 目标：T3a 纯函数/索引层（hashing 嵌入 + Unicode 13.0 全量小写 + tokenize + 增量 BM25）；
  T3b Region 几何 / Space 生命周期 / Region 图 / 两阶段检索 / ranker / PPR+BFS 图扩展。
- 最终结果：**全部验收通过、0 失配**；`run_all` **59/59**；向量连跑两次：space 逐字节相同、search 0 差异。
- 关键数字：`test_embed_hash` 1,765、`test_text` 42、`test_bm25` 18、`test_ranker` 118、`test_ppr` 12、
  `test_space` 4,252、`test_retrieval` 2,684——全 0 失配；独立 TSV 校验（`check_hits.py`）**37 queries / 163 hits，0 差异**。
- 差分向量：`space.vectors.json` 216,454 B（38 状态 + 14 事件 + 6 组 region 查询）；
  `search.vectors.json` 256,288 B（31 memories、23 边、37 queries、10 组 ranker、3 组 PPR）。
- 修正的真语义偏差：① archived 节点不得中继（PPR/BFS 两条路径，合成用例 `synthetic.relay` 锁定）；
  ② metadata 过滤 bool/int 等价（`True == 1`，q28–q31 四条向量覆盖）。
- 已知风险：`split_c` 近似平局依赖 long double（x86-64 Linux 目标平台无此问题）。
- 收口：T3a commit **`f5f2030`** / tag **`t3a-hashing`**（快照 84,646,567 B，md5 `993ccba9…`）；
  T3b tag **`t3b-retrieval`**（commit/快照见 TASK-BOOK §4）。

## 目录

1. 原件：T3-DESIGN.md（2026-11-02）
2. 原件：T3-LOG.md（2026-11-02）
3. 原件：T3B-DESIGN.md（2026-11-02）
4. 原件：T3B-LOG.md（2026-11-02）
5. 原件：T3B-REPORT.md（2026-11-02）

## 原件：T3-DESIGN.md（2026-11-02）

# T3a 设计：hashing 嵌入 + Unicode 小写 + tokenize + BM25

> 依据 `TASK-BOOK.md` §7.1、`SME-SURVEY.md` §6。T3a 只做**纯函数/索引层**，
> 不做 Region/两阶段检索（T3b）。

## 1. 交付物（L1 新文件）

```
agent/ai/include/memory/embed_hash.h
agent/ai/memory/embed_hash.c
agent/ai/memory/blake2b.c / blake2b.h          BLAKE2b-512 内核，输出长度可配
agent/ai/memory/unicode.c / unicode.h          UTF-8 解码 + 全量小写 + is_space
agent/ai/memory/unicode_lower_table.h          由 vectors/embed/unicode_lower.tsv 生成的数据表
agent/ai/include/retrieval/text.h
agent/ai/retrieval/text.c                      tokenize
agent/ai/include/retrieval/bm25.h
agent/ai/retrieval/bm25.c                      增量 BM25
agent/ai/retrieval/Makefile                    libaikretrieval.a + 3 个测试
agent/ai/retrieval/tests/test_embed_hash.c
agent/ai/retrieval/tests/test_text.c
agent/ai/retrieval/tests/test_bm25.c
```

构建：`.NOTPARALLEL:`、`-Wall -Wextra -Werror -std=c11 -O2 -g -I../include`；
测试链接 `../store/libaikstore.a -lz`（读 JSON 向量）。构建 `flock /tmp/aik-build.lock`。

## 2. API

```c
/* embed_hash.h */
typedef struct {
    int dim, factors, window;
    unsigned long long seed;     /* 已解析：0 已在上层折成 42，本层不再折 */
    int normalize_output, mrl_dim;
} aik_hash_params;
int aik_hash_effective_dim(const aik_hash_params *p);
int aik_hash_embed_one(const aik_hash_params *p, const char *utf8,
                       double *out, size_t out_cap,
                       char *err, size_t errlen);   /* 返回有效维数，失败 -1 */
int aik_blake2b64(const void *data, size_t len, unsigned char out[8]);

/* unicode.h */
char *aik_unicode_lower_alloc(const char *utf8, char *err, size_t errlen);
int aik_unicode_is_space(unsigned int cp);
size_t aik_utf8_decode(const char *s, size_t len, unsigned int *cp); /* 返回消耗字节，失败 0 */

/* text.h */
typedef struct { char **items; size_t count; } aik_token_list;
int aik_tokenize(const char *utf8, int cjk_bigram, aik_token_list *out,
                 char *err, size_t errlen);
void aik_token_list_free(aik_token_list *t);

/* bm25.h */
typedef struct aik_bm25 aik_bm25;
aik_bm25 *aik_bm25_new(double k1, double b, int cjk_bigram, char *err, size_t errlen);
void aik_bm25_free(aik_bm25 *ix);
int aik_bm25_add(aik_bm25 *ix, const char *id, const char *text, char *err, size_t errlen);
int aik_bm25_remove(aik_bm25 *ix, const char *id);
size_t aik_bm25_n_docs(const aik_bm25 *ix);
int aik_bm25_scores(aik_bm25 *ix, const aik_token_list *query,
                    const char *const *ids, size_t n_ids, int normalize,
                    double *out, char *err, size_t errlen);
int aik_bm25_top(aik_bm25 *ix, const char *query_text, size_t limit,
                 const char *const *allowed, size_t n_allowed,
                 char ***out_ids, size_t *out_n, char *err, size_t errlen);
```

## 3. 语义（逐条对齐 REF-PY）

### hashing（`sme/embedding/hashing.py` + `base.py`）
- `lowered = str.lower(text)`；若 `lowered.strip()` 为空（Unicode 空白）→ 用 `"_empty_"`；
- 对 lowered 的**码点**做 `i=0..n-1`、`w=1..window`（`i+w<=n`）、`f=0..factors-1`：
  `feat = lowered[i:i+w]`（码点切片）；`h = blake2b(f"{seed}:{f}:{feat}", digest_size=8)` 按 **little-endian uint64**；
  `idx = h % dim`；`sign = ((h >> 8) & 1) ? +1 : -1`；`v[idx] += sign * (1 + 0.5*w)`；
- 后处理：若 `0 < mrl_dim < dim` 先截前 mrl_dim 维；再 pad/truncate 到 `effective_dim`；`normalize_output` 时 L2 归一化（norm<1e-12 不动）。
- 浮点：raw 值是 0.5 的整数倍；归一化必须与 numpy 结果**逐位**（测试会逐元素比 hex）。

### Unicode lower
- 数据表由 `vectors/embed/unicode_lower.tsv`（1,393 条，Python 3.10 / Unicode 13.0）生成，按码点升序二分；
- 多字符展开（如 İ → i + U+0307）按表输出；
- **希腊词尾 sigma**：U+03A3 在后接"非 cased"、前有"cased"时输出 U+03C2，否则 U+03C3（cased = Lu/Ll/Lt；跳过 Mn/Me/Cf/Lm/Sk 等 case-ignorable）；
- 表外码点原样复制；非法 UTF-8 返回错误（不静默替换）。

### tokenize（`sme/utils.py:123-144`）
- `lowered = str.lower(text)`；按**码点**匹配 `[a-z0-9\u4e00-\u9fff]+`（只认 CJK 基本区）；
- 每个 run：若 `len>1` 且含 CJK → 逐字符追加，并（`cjk_bigram`）追加所有相邻二元组；**不追加原 run**；
- 否则整段追加；空输入返回 0 个 token。

### BM25（`sme/retrieval/retriever.py:85-234`）
- 文档 token 列表；`n_docs`、`sum_len`、`avg_len = sum_len / max(1, n_docs)`；
- `df` 增量；`idf(t) = ln(1 + (N - df + 0.5) / (df + 0.5))`；
- `score = Σ_t idf(t) * f*(k1+1) / max(f + k1*(1 - b + b*dl/max(avg_len,1)), 1e-9)`，仅 f>0；
- `normalize=true` 时除以候选池峰值（峰值 0 则不动）；
- `scores` 的输出顺序 = 调用方 `ids` 顺序；`top` = 仅含至少一个 query token 的文档，按 `(-score, id)` 排序取前 limit。

## 4. 测试与门禁

向量目录 `$AIK_PARITY_VECTORS`（默认 `$HOME/aikernel-longterm/parity/vectors`）：
- `embed/reference.json`：45 例（5 参数组 × 9 文本）→ 每维 double 与 `hex` **逐位相同**；
- `embed/blake2b.tsv`：300 例 → `aik_blake2b64` 输出与 digest 完全一致；
- `embed/unicode_lower.tsv` + `unicode_lower_cases.tsv`：1,393 表项 + 27 上下文（含 ΑΣ/ΑΣΑ/1Σ/中Σ文）；
- `text/text.vectors.json`：42 tokenize 用例逐 token 一致；18 组 BM25 的 raw/normalized 分数 `rel_err ≤ 1e-12`、`top5` 完全一致。

门禁：3 个测试全绿 + 向量逐位/1e-12 + `run_all` 不降（T3a 不改产品构建）。

## 5. 风险

| # | 风险 | 对策 |
|---|---|---|
| U1 | BLAKE2b 参数/字节序错 | 300 条 digest 向量；空串/长串/二进制全测 |
| U2 | 归一化与 numpy 末位差 | raw 先比（0.5 倍数）；归一化比 hex，若差记录具体维 |
| U3 | 希腊 sigma 上下文规则 | 27 条用例含前后 cased/数字/CJK/emoji |
| U4 | Python `strip()` 空白集 | 显式 is_space 表（Zs + 0x09-0x0D/0x1C-0x1F/0x85/0x2028/0x2029…） |

## 6. 实现偏差（2026-11-02 验收，已接受）

1. **cased / case-ignorable 判定**：CPython 的 cased 包含 `Other_Uppercase/Lowercase`（U+2160、U+00AA 等），
   case-ignorable 含 MidLetter（U+2019）。实现按 Python 3.10.6 逐码点实测导出区间（139/410 段），
   并在全部 1,114,112 码点上比对 `chr(cp).lower()`；27 条上下文向量通过。
2. `unicode.h` 额外导出 `aik_utf8_encode` / `aik_utf8_decode_all` / `is_cased` / `is_case_ignorable`
   供 embed_hash/text 复用；设计列出的三个签名不变。
3. `aik_bm25_top` 的 `*out_ids` 为**单块 malloc**（指针数组 + 字符串连续存放），调用者 `free(*out_ids)` 一次释放。

---


## 原件：T3-LOG.md（2026-11-02）

# T3 执行日志（嵌入与检索）

## 2026-11-02 00:56 — T3a（hashing / Unicode / tokenize / BM25）验收通过

**交付**（L1，15 个新增文件，4,999 行）：
`memory/{embed_hash,blake2b,unicode}.c`、`unicode_lower_table.h`（1,985 行）、
`retrieval/{text,bm25}.c`、头文件、`retrieval/Makefile`、3 个测试。

**主会话亲验**（`flock make -C agent/ai/retrieval -j1 clean all test`，`-Werror` 零告警）：
| 测试 | 检查项 | 失配 | 覆盖 |
|---|---|---|---|
| `test_embed_hash` | **1,765** | 0 | 45 嵌入逐位（含 5 参数组/mrl16）+ 300 BLAKE2b + 1,393 lower 表 + 27 上下文 |
| `test_text` | 42 | 0 | tokenize（bigram on/off，CJK/ASCII/emoji/空串）逐 token |
| `test_bm25` | 18 | 0 | raw/normalized `rel_err ≤ 1e-12` + top5 全等 |

**负向对照（我亲自做）**：
- 改坏 `reference.json` 首个 hex `a8d0…`→`18d0…` → `MISMATCH embed dim=0`，exit 1
- 改坏 `text.vectors.json` 首个 token `e59088`→`e69088` → `MISMATCH d01 token 0`，exit 1
- 恢复原向量 → 三套全部 0 失配

**关键发现（写进实现）**：
1. CPython 的 “cased” 不只 Lu/Ll/Lt：`Other_Uppercase/Lowercase`（U+2160 Ⅰ、U+00AA ª）也算；
   “case-ignorable” 含 MidLetter（U+2019）。为逐字节对齐，按 Python 3.10.6 实测导出区间（139/410 段），
   并在全部 1,114,112 个码点上验证 `chr(cp).lower()` 与模型一致；表头记录 TSV sha256 `b27aff92…`。
2. BLAKE2b 首版漏装 `m[8..15]`、`_empty_` 回退后仍从原串取特征——由向量测试抓住并修复。
3. `aik_bm25_top` 的 `*out_ids` 是单块 malloc（指针 + 字符串连续），一次 `free`。

**仓库**：HEAD `ba01c5a`；15 个未跟踪文件；构建产物已清理；宿主与参考树未动。

**收口**：commit **`f5f2030`** / tag **`t3a-hashing`**；`MANIFEST.sha256` 1,142 行自检全 OK；
GitHub `main` 已推送（`ba01c5a..f5f2030` + tag）；宿主镜像 fast-forward 到 `f5f2030`；
源码快照 `~/snapshots/aikernel-src-20261102-t3a.tar.gz`（**84,646,567 B**，md5 `993ccba9…`），宿主 `archive/snapshots/` 同 md5。

**下一步**：T3b — Region 几何/两阶段检索/ranker/PPR/并列 tie-break。

---


## 原件：T3B-DESIGN.md（2026-11-02）

# T3b 设计：Region 几何 + 两阶段检索 + ranker + PPR

> 依据 `TASK-BOOK.md` §7.1、`SME-SURVEY.md` §6。向量已冻结：
> `parity/vectors/retrieval/{space,search}.vectors.json`（Python 连跑两次，
> `compare_retrieval.py` 0 差异；space 逐字节可复现）。
> 参考实现 commit：记忆插件 `e72bc75`（SME 1.3.0）。

## 1. 分批交付（并发 ≤2，文件集互斥）

### 第一波

**A：space / region（几何与生命周期）**
```
agent/ai/include/space/region.h
agent/ai/include/space/space.h
agent/ai/space/region.c
agent/ai/space/space.c
agent/ai/space/Makefile                 libaikspace.a + test_space
agent/ai/space/tests/test_space.c
```

**B：ranker / PPR（纯函数）**
```
agent/ai/include/retrieval/ranker.h     aik_memory_view + 打分/breakdown
agent/ai/include/retrieval/ppr.h        aik_ppr_rank
agent/ai/retrieval/ranker.c
agent/ai/retrieval/ppr.c
agent/ai/retrieval/tests/test_ranker.c  读 search.vectors.json 的 ranker_cases
agent/ai/retrieval/tests/test_ppr.c      读 search.vectors.json 的 ppr_cases
agent/ai/retrieval/Makefile             追加两个测试目标
```

### 第二波（A/B 合入后）

**C：retriever（两阶段 + 图扩展）**
```
agent/ai/include/retrieval/retriever.h
agent/ai/retrieval/retriever.c
agent/ai/retrieval/tests/test_retrieval.c
agent/ai/retrieval/Makefile
```

## 2. 语义（逐条对齐 REF-PY，行号为记忆插件 1.3.0）

### 2.1 Region 几何（`sme/models.py:178-216`、`sme/utils.py:62-89`）

- `centroid = mean(member vectors)`；`radius = max‖v-centroid‖₂`；
  `bbox = min/max per axis`，每个轴 `span<1e-6` 时向两侧各扩 `1e-6`；
  `density = size / (1 + mean(dist))`；无成员时 centroid=zero、radius=density=0、bbox=zero。
- 写入路径：加入成员时质心走**增量** `(n*c+v)/(n+1)` 并 `mark_stale()`（只置 stale 位，
  `last_updated=now`）；`sync_geometry()` 对 stale 的 Region 全量重算（含 radius/density/bbox），
  清 stale 位。`split/merge/create/remove 剩余成员` 走全量重算。
- 事件（`EvolutionEvent`）：`region_created`（detail `"{n} members"`）、
  `split`（detail `"{keep} -> {other} members (density {density:.1f})"`，density 为分前值）、
  `merge`（detail `"absorbed {absorbed} ({n} members)"`）、`region_deleted`（detail `""`）。
  **C 的 dump 用 `absorbed [canonical_key] (n members)`**（录制器已把随机 id 换成 `[key]`）。

### 2.2 Space（`sme/space/space.py`）

- `insert(id,v)`：幂等 guard——若 `id` 已有向量且 membership 指向仍存在的 Region，
  只刷新向量并返回原 Region（**不**再累加质心）；否则写入向量 → `absorb_member`;
  `write_ops++`；`write_ops % evolve_interval == 0` 时 `evolution_pass`。
- `absorb_member`：无 Region → `create_region([id])`；否则 `nearest_region`（精确扫描，
  严格 `<` 取最小，argmin 首个）；`cos(v, centroid) >= min_join_cosine` → 加入 +
  增量质心 + `note_region`；否则 `create_region([id])`。
- `remove(id)`：删向量、删 membership（hook）、`member_ids.discard`；
  空则 `delete_region`，否则 `refresh_geometry` + `_maybe_evolve`。
- `note_region`：`size>=split_threshold` 进 split 候选；`size<min_region_size` 进 small 候选。
- `delete_region`：删 Region、清指向它的 membership、删相关边、`note_region`、事件。
- `sync_geometry()` 调用点：`region_stats`、`update_edges_for`、`evolution_pass`、
  引擎 `save`（T4 接）。**漏一个就分叉**。

### 2.3 Region 图（`sme/space/region_manager.py:130-186`）

`update_edges_for(ids)`：先 `sync_geometry`；删除任一端在 `ids` 的旧边；
对每个 id 与所有其它 Region：`dist <= (r1+r2)*neighbor_factor` → 有向存储的
`RegionEdge(source=id,target=other,distance)`；`dist < merge_distance` 记入 close 集合，
否则移出；不满足则删边。边在消费侧按无向处理。

### 2.4 split（`region_manager.py:187-252`）

`size>=4` 且 centroid 存在；`seed_a = max dist(v, centroid)`；
`seed_b = max dist(v, v[seed_a])`；相等返回失败；其余成员按到两个 seed 的欧氏距离
`<=` 归 A，否则 B；A/B 非空。**较大的一侧保留原 id**（相等取 A），另一侧新 id，
`generation = old+1`，新侧 `parent_region = 原 id`，保留侧 `parent_region = 原 parent`；
两侧全量几何；重指被移动成员的 membership；`update_edges_for({原id,新id})`；
`split_count++`；事件 detail 用**分前**的 `region.density`。

### 2.5 merge（`region_manager.py:257-295`）

keeper = `a.size >= b.size ? a : b`；成员并集；keeper 全量几何；
被吸收成员的 membership 重指 keeper；删 absorbed；`update_edges_for({keeper})`；
`_merge_ops[keeper]=write_ops`、`_merge_recently`、`merge_count++`；事件 detail
`absorbed <absorbed-key> (<absorbed.size> members)`。

### 2.6 evolution_pass（`region_manager.py:317-404`）

1. `sync_geometry`。
2. splits：遍历 split 候选（集合序；C 用插入序即可），至多 8 次：
   `size>=split_threshold && density>=max_density &&
    write_ops - merge_ops.get(rid, -4*interval) >= 4*interval` → split。
3. small merges：遍历 small 候选（至多 8 次）：`size<min_region_size` →
   最近 Region（质心欧氏距离，严格最小）→ 若 `cos(centroids) >= min_join_cosine`
   才 merge；否则跳过。
4. close edges：遍历 close 集合（至多 8 次）：两端都存在且
   `combined >= min_region_size && combined <= split_threshold*2` → merge。
5. `_merge_ops` 超过 64 项时按 `write_ops - 8*interval` 裁剪。

### 2.7 阶段 1：`query_regions`（`space.py:246-301`）

```
q̂ = q / max(‖q‖, 1e-12)
for region (centroid != NULL && size>0, 插入序):
    cos  = (centroid·q̂) / max(‖centroid‖·‖q̂‖, 1e-12)
    dist = ‖q - centroid‖₂
    score = 0.6*(cos+1)/2 + 0.4*(1/(1+dist))
stable sort by score desc                       # 相等保持插入序
refine_n = min(max(top_k*4,12), len(coarse))
for hit in coarse[:refine_n]:
    max_cos = max_{m∈members}( m̂·q̂ )           # 无成员时沿用 hit.score
    final   = 0.4*hit.score + 0.6*max_cos
stable sort by score desc; return [:top_k]
```

### 2.8 ranker（`sme/retrieval/ranking.py:63-132`、`sme/dynamics/decay.py`）

见 `ranker.h` 契约。关键：
- `age_days = max(0,(ref-last_hit)/86400)`；
- `factor(mem, floor)`：decay 关闭 → 1.0；`age<1e-6` → 1.0；
  否则 `floor + (1-floor)*exp(-ln2*age/half_life)`；
- `importance = importance * factor(1-max_importance_decay)`；
- `freshness = freshness / (1 + age/max(half_life,1e-9))`；
- `weight = (weight*factor(1-max_weight_decay)) / (1 + 同上)`；
- `decay = factor(1-max_weight_decay)`；`hit_count = hc/(1+hc)`；
- `recency = 1/(1+age/7)`；`region = region_score`；
  `final = Σ wᵢ·signalᵢ`（权重 0.40/0.12/0.10/0.10/0.08/0.08/0.06/0.06）。
- `detailed`：每项 `round(clamp(x),4)`、`final=round(final,4)`；
  非 detailed：只给 `final=round(final,4)`，其它字段 0。
- **round = Python `round(x,4)`**：正确舍入 + 半偶。C 用
  `snprintf("%.4f")`（glibc 正确舍入，FE_TONEAREST）再 `strtod`；不要用
  `floor(x*1e4+0.5)`。

### 2.9 retriever（`sme/retrieval/retriever.py:304-498`）

候选池：
1. `query_regions(query_vec, k_regions)` 的 top-N Region 全体成员（有 filters 时先过滤）；
2. 全局补池：`pool_target = max(top_k*2, candidate_window)`；不足则对所有非候选、
   可见、有向量、满足 filters 的记忆算余弦，按 `argsort(sims)[::-1][:budget]`
   （降序，tie 取 **后者**，numpy 稳定排序反转）补入；这些记忆的 `region_score`
   取 `region_scores.setdefault(region_id or "", region_dampening)`。
3. `keyword_candidates>0 && keyword_weight>0` 时 BM25 全局召回
   （`score>0`，`sorted(-score, id)`，top N），同样 dampening。

通道分数：
- vector：`minmax` 时对候选池余弦做 min-max（全等→0.5）；`weighted` 时 `clamp((cos+1)/2,0,1)`；
- keyword：BM25 原始分；`minmax` 时只对 **raw>0** 子集做 min-max；`weighted` 时除以池峰值；
- metadata：`minmax` 权重折算进 v/k（`vw=v/(v+k)`、`kw=k/(v+k)`、`mw=0`；v+k<=0 → (1,0,0)）；
  `weighted` 用配置 0.6/0.3/0.1。
- 候选过滤顺序：archived/policy → metadata/tags → 通道分数。

排序与后处理：
- 每候选 `hybrid = vw*vs + kw*ks + mw*meta`，`ranker.score(detailed=false, semantic=hybrid)`；
- `source=="summary"` → `final *= summary_penalty`；
- `stable sort by score desc`；取 `[:top_k]`；
- `graph_expand>0 && graph.edges` → 图扩展（2.10）；
- 仅最终 top-k 重算 `detailed=true` breakdown；summary 命中再
  `breakdown.final *= summary_penalty`（**只乘 final，不乘信号字段**）。

### 2.10 图扩展（`retriever.py:519-780`）

- 主路 PPR：seed 权重 = 每个 direct hit 的 `hybrid`（同 2.9 的 `_hybrid(vector_score,
  keyword_score, metadata)`，注意 hit 里的分数是 **round 4** 后的值，Python 就是这么用的）；
  归一化 `p_i = w_i/Σw`（全 0 → 均匀）。子图 = 从 seeds（按权重降序）出发
  `graph_expand` 跳内的节点（archived 不出现也不中继），节点上限 500。
  邻接：遍历 `graph.edges`，两端都在子图内则 **双向**累加权重；`n_edges` 是边对象数；
  `n_edges < 5` → 退化 BFS。PPR 参数 `d=0.85, iters=20, tol=1e-6`（L1）。
  扩展候选 = 子图内不在 direct top 且 `ppr>0` 且可见的记忆；
  `final *= 0.5 * ppr[i]/max(ppr[candidates])`。
- BFS（退化）：从 direct top 出发，深度 ≤ graph_expand，上限 `max(top_k*6,30)`，
  archived 不出现不中继；`final *= 0.5**depth`。
- 合并（两路一致）：`reserved = max(1, top_k//5)`，`reserved = min(reserved, max(0, top_k-1))`；
  `merged = scored[:top_k-reserved] + expanded_hits[:reserved]`；整体 stable sort；
  取 `[:top_k]`。
- `graph_expand=1` 且子图边 <5 时必须走 BFS 并记录 `graph_paths=["ppr","bfs"]`。

## 3. C API 契约（头文件按此实现）

### 3.1 `space/region.h`

```c
typedef struct {
    int min_region_size;
    double min_join_cosine;
    int split_threshold;
    double max_density;
    double merge_distance;
    double neighbor_factor;
    int auto_evolve;
    int evolve_interval;
} aik_region_config;

typedef struct aik_region aik_region;

const char *aik_region_id(const aik_region *r);
size_t aik_region_size(const aik_region *r);
const char *aik_region_member(const aik_region *r, size_t i);
const double *aik_region_centroid(const aik_region *r);
double aik_region_radius(const aik_region *r);
double aik_region_density(const aik_region *r);
const double *aik_region_bbox_min(const aik_region *r);
const double *aik_region_bbox_max(const aik_region *r);
int aik_region_generation(const aik_region *r);
const char *aik_region_parent(const aik_region *r);   /* NULL allowed */
double aik_region_created_at(const aik_region *r);
double aik_region_last_updated(const aik_region *r);
```

### 3.2 `space/space.h`

```c
typedef struct aik_space aik_space;

typedef struct {
    char *kind;              /* region_created|split|merge|region_deleted */
    char *region_id;
    char *other_id;          /* split: new child; merge: absorbed; else NULL */
    char **region_members; size_t n_region_members;
    char **other_members; size_t n_other_members;
    double density;          /* split: pre-split density; else 0 */
} aik_space_event;

typedef struct { const aik_region *region; double score, distance; } aik_region_hit;

typedef struct {
    int count; double avg_size, avg_density, avg_radius, avg_neighbors;
    int max_size, min_size, edge_count, split_count, merge_count;
} aik_region_stats;

aik_space *aik_space_new(const aik_region_config *cfg, int dim,
                         char *err, size_t errlen);
void aik_space_free(aik_space *sp);
int aik_space_insert(aik_space *sp, const char *memory_id,
                     const double *vec, char *err, size_t errlen);
int aik_space_remove(aik_space *sp, const char *memory_id);
void aik_space_sync_geometry(aik_space *sp);
const char *aik_space_region_for(const aik_space *sp, const char *memory_id);
size_t aik_space_region_count(const aik_space *sp);
const aik_region *aik_space_region_at(const aik_space *sp, size_t i);
const aik_region *aik_space_region(const aik_space *sp, const char *region_id);
size_t aik_space_edge_count(const aik_space *sp);
int aik_space_edge_at(const aik_space *sp, size_t i,
                      const char **a, const char **b, double *distance);
int aik_space_query_regions(const aik_space *sp, const double *query, int top_k,
                            aik_region_hit **out, size_t *n_out,
                            char *err, size_t errlen);
int aik_space_evolution_pass(aik_space *sp, aik_space_event **events,
                             size_t *n_events, char *err, size_t errlen);
void aik_space_events_free(aik_space_event *events, size_t n);
int aik_space_split(aik_space *sp, const char *region_id,
                    char **keep_id, char **new_id, char *err, size_t errlen);
int aik_space_merge(aik_space *sp, const char *a, const char *b,
                    char **keeper_id, char *err, size_t errlen);
int aik_space_region_stats(const aik_space *sp, aik_region_stats *out);
int aik_space_write_ops(const aik_space *sp);
```

实现要求：
- Region 存储保持**插入序**（dict 语义）；members 用动态数组（加入序）；
- 向量按 memory_id 存储，支持重复 insert 刷新；
- 所有 malloc 失败返回 -1 且 `err` 写明；无全局状态；
- `aik_space_query_regions` 返回的 `*out` 单块 malloc，调用者 `free`；
- 事件里 members 是深拷贝（事件数组一次 free）。

### 3.3 `retrieval/ranker.h`

```c
typedef struct {
    const char *id;
    const char *text;
    const aik_json *metadata;      /* store_json DOM, borrowed */
    const char *const *tags;
    size_t n_tags;
    double importance, weight, freshness;
    int hit_count;
    double last_hit;
    const char *source;
    int archived;
    const double *embedding;
    int dim;
} aik_memory_view;

typedef struct {
    double semantic, importance, freshness, weight;
    double decay, hit_count, recency, region;
} aik_ranking_weights;

typedef struct {
    double half_life_days, max_weight_decay, max_importance_decay;
    int enabled;
} aik_decay_config;

typedef struct {
    double semantic, importance, freshness, weight;
    double decay, hit_count, recency, region, final;
} aik_score_breakdown;

typedef struct { double score; aik_score_breakdown breakdown; } aik_rank_result;

int aik_rank_score(const aik_ranking_weights *w, const aik_decay_config *d,
                   const aik_memory_view *mem, double region_score,
                   double reference, int has_semantic, double semantic,
                   int detailed, aik_rank_result *out);
double aik_round_half_even4(double value);   /* 供测试直接调用 */
```

`aik_rank_score` 返回 0；`out->score` 是未舍入 final。

### 3.4 `retrieval/ppr.h`

```c
int aik_ppr_rank(size_t n_nodes, const double *personalization,
                 const size_t *src, const size_t *dst, const double *prob,
                 size_t n_edges, double *out);
```
`personalization` 已归一（总和 1）；`src/dst/prob` 是展平的转移表；
dangling = 无出边的节点；damping 0.85 / 20 轮 / `Σ|Δ|<1e-6`；`out` 由调用者分配。

### 3.5 `retrieval/retriever.h`（第二波）

```c
typedef enum { AIK_FUSION_WEIGHTED = 0, AIK_FUSION_MINMAX = 1 } aik_fusion;

typedef struct {
    int top_regions;
    int top_k;
    double vector_weight, keyword_weight, metadata_weight;
    double region_dampening, summary_penalty;
    int cjk_bigram;
    int candidate_window;
    aik_fusion fusion;
    int keyword_candidates;
} aik_retrieval_config;

typedef struct {
    const char *source, *target, *kind;
    double weight;
} aik_graph_edge;

typedef struct {
    const char *text;
    int top_k;
    int top_regions;              /* -1 = 用 config */
    const aik_json *metadata_filters;   /* OBJ 或 NULL */
    const char *const *tags; size_t n_tags;
    int region_retrieval;         /* 0=off, 1..5 = topN */
    int graph_expand;
    int include_archived;
} aik_search_query;

typedef struct {
    char *memory_id;              /* malloc */
    double score;
    char *region_id;              /* malloc, "" allowed */
    double region_score, keyword_score, vector_score;
    int metadata_match;
    aik_score_breakdown breakdown;
} aik_search_hit;

typedef struct {
    aik_space *space;
    const aik_memory_view *memories; size_t n_memories;
    const aik_graph_edge *edges; size_t n_edges;
    const double *query_vector; int dim;
    const aik_retrieval_config *cfg;
    const aik_ranking_weights *weights;
    const aik_decay_config *decay;
    int policy_full_memory;
    double policy_importance_threshold;
    double reference;
} aik_search_ctx;

aik_retriever *aik_retriever_new(const aik_retrieval_config *cfg,
                                 char *err, size_t errlen);
void aik_retriever_free(aik_retriever *r);
int aik_retriever_index(aik_retriever *r, const aik_memory_view *mems,
                        size_t n, char *err, size_t errlen);
int aik_retriever_search(aik_retriever *r, const aik_search_ctx *ctx,
                         const aik_search_query *q,
                         aik_search_hit **out, size_t *n_out,
                         char *err, size_t errlen);
void aik_search_hits_free(aik_search_hit *hits, size_t n);
```

注意：
- BM25 复用 `aik_bm25_*`；`aik_retriever_index` 只索引 `!archived`；
  测试里 archived 记忆在 index 前已标记，且不入 space。
- 候选集合用**有序数组 + 去重**；最终同分排序用 `(score desc, memory_id asc)`
  作为 C 的稳定 tie-break（允许差异，见 §5）。
- 全局补池的 `argsort(sims)[::-1]` 是 **stable 反转**：Python 中等分时后出现者优先。
  实现：先按 `(sim asc, index asc)` 稳定排序再反向遍历，取 budget 个。
- PPR 邻接按 `edges` 数组顺序、双向累加同一对节点的权重。
- 子图收集：seeds 按 `(weight desc, memory_id asc)`；邻居按 `memory_id` 升序。

## 4. 测试与门禁

向量目录 `$AIK_PARITY_VECTORS`（默认 `$HOME/aikernel-longterm/parity/vectors`），
本阶段用 `retrieval/`。

- `test_space`：读 `space.vectors.json`；按 `ops` 重放 38 个操作；每个 `states[i]`
  比较 region 集合（按 canonical key：成员 key 升序以 `+` 连接）、几何 1e-9、
  parent/generation、边、write_ops；比较 `history`（kind/region_key/detail 精确）；
  比较 6 组 `query_regions`（分数/distance 1e-9，同分区间按集合）；
  比较 `region_stats` 1e-9。输出 `checks=N mismatches=M`，失配打印路径。
- `test_ranker`：读 `search.vectors.json` 的 `ranker_cases`，逐项比较
  `final` 与 9 个 breakdown 字段（1e-9），共 10 组（含 detailed=false、decay=false）。
- `test_ppr`：读 `ppr_cases`，3 组、13 个节点质量，1e-9。
- `test_retrieval`（第二波）：读 `search.vectors.json`；
  1. 按 `memories` 顺序**全部** `aik_space_insert`（用录制 embedding），随后对
     `archived` 列表里的记忆 `aik_space_remove` + BM25 remove（严格复刻
     engine.add 后 archive 的顺序）；再按 `graph` 数组顺序建边；
  2. 对每个 query 设置 config 覆盖，调用 `aik_retriever_search`；
  3. 比较 `count`、hit 集合/顺序（同分区间按集合）、score/breakdown/通道分
     （1e-9）、`region_id`（canonical key）。`pools`/`graph_paths` 留在向量里，
     由 T4 引擎级差分复验（它们不是搜索输出契约；图扩展路径的差异会通过
     q25 的 m27 命中与分数暴露）；
  4. 区域查询走 `aik_space_query_regions`，比较 4 组（qr01–qr04）；
  5. `AIK_PARITY_DUMP=/path/hits.tsv` 时输出（**独立于自检的比较逻辑**）：
     ```
     S <qid> <memory_key> <score> <breakdown.final> <region_score> <keyword_score> <vector_score>
     R <qid> <region_key> <score> <distance>
     ```
     `%.17g`，每个 hit 一行，按返回顺序。
- 负向对照（主会话做）：改坏向量里一个 centroid/score → 测试必须 exit 1 且打印路径。

## 5. 允许差异（写进报告）

| 项 | 说明 |
|---|---|
| 同分顺序 | Python 是 `set` 迭代序（UUID/哈希随机）；C 用 `score desc, memory_id asc` |
| 浮点末位 | 几何/分数 1e-9；Python 连跑两次末位也会不同 |
| Region id | 随机；一律按成员 canonical key 比较 |
| 事件 absorbed id | 录制器已换成 `[key]`；C dump 同格式 |

## 6. 构建纪律

- `flock /tmp/aik-build.lock` 串行；`-Wall -Wextra -Werror -std=c11 -O2 -g`；
  Makefile `.NOTPARALLEL:`。
- space 测试链接 `../store/libaikstore.a -lz -lm`（读 JSON）；
  retrieval 测试链接 `../store/libaikstore.a ../space/libaikspace.a ../retrieval/libaikretrieval.a -lz -lm`
  （顺序按依赖，链接时若重复符号用 `--start-group`）。
- 不修改 T2/T3a 既有文件（`store/`、`memory/`、`retrieval/text.c`、`retrieval/bm25.c`、
  其头文件与 Makefile 的既有目标）；只允许**追加** `retrieval/Makefile` 目标。

---


## 原件：T3B-LOG.md（2026-11-02）

# T3b 执行日志（Region / 两阶段检索 / ranker / PPR）

## 2026-11-02 — 开工与向量

1. 读 `space.py` / `region_manager.py` / `ranking.py` / `retriever.py` / `memory_graph.py`，
   把事件序列、`sync_geometry` 调用点、候选池与图扩展顺序写进 `T3B-DESIGN.md`。
2. 写 `parity/rec/record_retrieval.py`：
   - `space.vectors.json`：22 段插入（A 5/3、B 5/3 近邻自动 split+merge、C 2/2、远端小对），
     显式 split/merge/remove/evolution，**38 状态 + 14 事件 + 6 组 region 查询**；
   - `search.vectors.json`：31 memories（m21/m30 archived）、23 边、**37 queries**
     （含 m23/m24 同分孪生、summary、include_archived、top_regions=0/top_k=0、
     `region_retrieval=top1`、metadata bool/int/列表、PPR 与 BFS、archived 桥），
     另录 10 组 ranker、3 组 PPR。
3. 录制器修过两次自身问题：
   - 事件 detail 里的随机 region id 在 split+merge 同 pass 时无法回溯 →
     改为包装 `manager._note_event` / `merge_regions` / `delete_region`，**事件发生时**解析 key；
   - `RegionEdge` 的 source/target 方向随 UUID set 序翻转 → dump 时按 key 排序规范化。
4. 连跑两次：space 逐字节相同；search 经 `compare_retrieval.py` 0 差异。
   写 `check_hits.py`（独立于 C 自检的 TSV 校验）。

## 2026-11-02 — 第一波（space/region + ranker/PPR）

- A 路交付 6 文件：space 4,252 checks 全绿；负向对照（centroid/history/score）精确报路径。
- B 路交付 6 文件 + Makefile 追加：ranker 118、PPR 12 全绿；舍入用 `snprintf("%.4f")`，
  150,000 个随机 double 对拍 CPython `round(x,4)` 0 差异。
- 主会话亲验：两次 clean build、零告警、负向对照 exit 1；代码审查确认无桩/硬编码。
- A 路记录偏差：split_c 的 1-ulp 平局依赖 long double；`created_at/last_updated` 用
  `time(NULL)`（测试不比较）；`_merge_recently` 是 Python 死状态，未实现。

## 2026-11-02 — 第二波（retriever）

- C 路交付 retriever 2,179 行 + 1,281 行测试：37 queries + 4 区域查询，2,684 checks。
- 主会话审查发现两个真语义偏差并打回：
  1. **archived 节点中继**：C 把 archived 邻接点 push 进下一层 frontier，REF-PY 只进 seen。
     修 `ppr_subgraph` / `bfs_expand`；补合成 `synthetic.relay`（S–B(archived)–T，
     边数<5→BFS，T 必须不出现）。buggy 构建 `synthetic.relay.count=2 exp=1`，修复后 0。
  2. **bool/int 元数据**：`True == 1` 未实现；补 `json_number_value()` + q28–q31 向量。
- 首版 q26/q27 拓扑不能区分中继（对端 ppr=0 被过滤），补 m20–m07 / m28–m07 边与
  m29–m30(archived)–m31 孤立分量，最终 q26/q32 也能观测。
- 独立 TSV 校验：37 queries / 163 hits，0 差异；q28–q31 各只命中 m01。
- 主会话负向对照：改 q32 m29 分数 → `queries[q32].results[m29].score`，exit 1。

## 2026-11-02 — 收口

- `run_all` **59/59**；space 4,252 / ranker 118 / ppr 12 / retrieval 2,684 全 0 失配。
- 清理构建产物；`git status` 仅 11 个新增 + 1 个 Makefile 追加。
- commit / tag `t3b-retrieval` / 推 GitHub / 快照（见 TASK-BOOK §4）。

---


## 原件：T3B-REPORT.md（2026-11-02）

# T3b 报告：Region 几何 + 两阶段检索 + ranker + PPR/BFS

> 2026-11-02 · REF-PY 记忆插件 `e72bc75`（SME 1.3.0）· L1 `f5f2030` → tag `t3b-retrieval`

## 1. 交付物（L1，15 个新增文件 + 1 处 Makefile 追加，8,500 行）

| 文件 | 行 | 内容 |
|---|---:|---|
| `include/space/region.h` | 52 | Region 只读访问器 |
| `include/space/space.h` | 144 | Space/事件/统计/查询 API |
| `space/region.c` | 388 | 几何：mean/radius/bbox/density、增量质心、stale |
| `space/space.c` | 2,197 | insert/remove、absorb、split/merge、evolution、query_regions、边 |
| `space/Makefile` | 50 | `libaikspace.a` + `test_space`，`.NOTPARALLEL:` |
| `space/tests/test_space.c` | 1,057 | 38 步重放 + 逐状态差分（4,252 checks） |
| `include/retrieval/ranker.h` | 116 | `aik_memory_view` + 8 信号 + breakdown |
| `include/retrieval/ppr.h` | 40 | `aik_ppr_rank` |
| `include/retrieval/retriever.h` | 147 | 两阶段检索 / 图扩展契约 |
| `retrieval/ranker.c` | 167 | 逐表达式复刻 ranking.py + decay.py；`snprintf("%.4f")` 半偶 |
| `retrieval/ppr.c` | 106 | d=0.85 / 20 轮 / tol 1e-6；bincount 边序累加 |
| `retrieval/retriever.c` | 2,179 | 候选池、minmax/weighted、hybrid、PPR+BFS、reserved 合并 |
| `retrieval/tests/test_ranker.c` | 295 | 10 组 ranker + 10 条舍入表 |
| `retrieval/tests/test_ppr.c` | 281 | 3 组 PPR（12 个节点质量） |
| `retrieval/tests/test_retrieval.c` | 1,281 | 37 queries 差分 + 合成 archived-relay + TSV dump |
| `retrieval/Makefile` | +16 | 追加 ranker/ppr/retriever 目标，原 5 测试保留 |

## 2. 差分向量（`parity/vectors/retrieval/`）

- `space.vectors.json`（216,454 B，sha256 `906dbb62…`）：22 段插入 + split/merge/remove/evolution，
  38 个状态、14 条事件、6 组 `query_regions`。
- `search.vectors.json`（256,288 B，sha256 `dbcba679…`）：31 memories（2 archived）、23 条边、
  **37 queries**（25 检索 + 4 区域 + 4 bool 元数据 + 2 BFS/中继 + 2 图扩展）、10 组 ranker、
  3 组 PPR；含 m23/m24 完全同分孪生、summary、include_archived、top_regions=0、top_k=0、
  `region_retrieval=top1`、`candidate_window=6`、metadata 过滤、PPR 与 BFS 两条路径。
- 录制器 `parity/rec/record_retrieval.py`（冻结时钟、`PYTHONHASHSEED=0`、临时目录）；
  连跑两次：space **逐字节相同**，search 经 `compare_retrieval.py` **0 差异**
  （10,649 + 10,903 项，1e-9）。
- 独立校验：C 的 TSV dump 由 `check_hits.py` 复核——**37 queries / 163 hits，0 差异**。

## 3. 验收（主会话亲跑）

| 测试 | 检查项 | 失配 |
|---|---:|---:|
| `test_embed_hash` | 1,765 | 0 |
| `test_text` | 42 | 0 |
| `test_bm25` | 18 | 0 |
| `test_ranker` | 118 | 0 |
| `test_ppr` | 12 | 0 |
| `test_space` | **4,252** | 0 |
| `test_retrieval` | **2,684** | 0 |

- `flock make -C agent/ai/space -j1 clean all test`、`.../retrieval ... clean all test`：
  连跑两次、`-Werror` **零告警**、exit 0。
- `run_all`：**59/59**（`audit_capabilities --check` PASS）。
- 负向对照（我亲自做）：
  - 改 `states[0].regions[s01].centroid[0]` → `states[0].regions[s01].centroid[0]`，exit 1；
  - 改 `ranker_cases[r01].final` → `rank_cases[r01].score`，exit 1；
  - 改 `ppr_cases[p01].a` → `ppr[p01].a`，exit 1；
  - 改 `q32.results[m29].score` → `queries[q32].results[m29].score`，exit 1。
- 子智能体额外证据：valgrind（retrieval）无 definite leak/error；ASan+UBSan（space）干净；
  buggy archived-relay 构建下 `synthetic.relay.count=2 exp=1`、q26/q32 变红，修复后全绿。

## 4. 发现并修正的语义偏差

1. **archived 节点不得中继**（真 bug，两条图扩展路径）：
   REF-PY 只把 archived 邻接点加入 `seen`，不加入下一层 frontier；C 首版 push 了 `nxt`。
   修复 `retriever.c` 的 `ppr_subgraph` 与 `bfs_expand`。PPR 中继节点因 personalization=0
   通常不可见，但会占用 500 节点预算；BFS 下会直接多出 0.5² 命中。
   合成用例 `synthetic.relay` 锁定 BFS 行为。
2. **metadata 过滤的 bool/int 等价**：Python `True == 1`、`False == 0`（含列表 membership）；
   C 首版按 JSON 类型区分。新增 `json_number_value()` 做 BOOL/INT/NUM 混比；
   q28–q31 四条向量覆盖（`{"flag":1}` / `{"flag":true}` / `{"tag":[1,2]}` / `{"tag":[true]}`）。
3. **q02 top-k 边界的孪生同分**：m23/m24 分数逐位相同（0.5874326702760674），
   Python set 序取 m24、C 稳定 tie-break 取 m23。属 TASK-BOOK §7.1 允许的并列差异；
   `check_hits.py` 仅对**全字段逐位相同**的记忆建等价类，其余换 key 仍判失败。

## 5. 允许差异（固定）

| 项 | 说明 |
|---|---|
| 同分顺序 / top-k 截断 | Python 是 set 迭代序；C 用 `(score desc, memory_id asc)` |
| 浮点末位 | 几何/分数 1e-9；Python 两次录音本身就有末位差 |
| Region / memory id | 随机；按成员 canonical key / 文本 key 比较 |
| Region 成员求和序 | Python set 序；C 用 long double 累加后舍入，差 ≤1 ulp |
| 事件 absorbed detail | 录制器已把随机 id 规范成 `[canonical_key]` |

## 6. 已知风险/未覆盖

- **long double 依赖**：`split_c` 的近似平局靠 80-bit 扩展精度与录制一致；
  在 `long double==double` 的平台（MSVC、部分 ARM ABI）可能翻转 keeper。
  x86-64 Linux（目标平台）无此问题；T4 若要跨平台，建议加显式 epsilon tie-break。
- **PPR curated 节点上限 500**、BFS 上限 `max(top_k*6,30)`、`_merge_ops>64` 裁剪、
  history 500 上限、OOM 分支：代码已实现，差分未覆盖（小图）。
- **PPR 中继的 500 节点截断差异**：C 按 memory key 升序、Python 按 UUID 升序；仅影响超大图截断集合。
- **metadata 嵌套对象/数组深比较**：`json_value_equal` 已实现递归；向量只覆盖标量与列表 membership。
- **T4 接线**：`save()` 时的 `sync_geometry`、真实 memory 存储、UTC 时钟注入尚未接（T4 范围）。

## 7. 回退

`git reset --hard t3a-hashing`；快照 `aikernel-src-20261102-t3b.tar.gz`（md5 见 TASK-BOOK §4）。
