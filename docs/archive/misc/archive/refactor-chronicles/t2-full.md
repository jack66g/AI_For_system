# T2 存储层 — FULL 编年史

> 生成：DOCMERGE-T15（2026-11-09）。本文件为该轨全部原件的逐字合并（FULL 编年史）；
> 原文一字未改、未删一段（含原文内既有勘误标记，保持原样）；原件验证后已移至
> `work/refactor/archive/docs-merged-20261109/T1-T5/`。

## 执行摘要

- 目标：C 存储层逐字节对齐 REF-PY：T2a 读路径（store_json / gzip / NPZ / snapshot）+ T2b-1 写/WAL/崩溃恢复 + T2b-2 sqlite。
- 最终结果：**T2a + T2b-1 + T2b-2 全部亲验通过**；6 套 C 测试 0 失配；产品回归 `run_all` **59/59 PASS，0 FAIL**。
- 关键数字：`store_json` **40,148**（canonical **6,897,081 B 逐字节相同**）、`store_npz` **104**、`store_snapshot` **89**、
  `store_wal` **57**（基准 `engine.json.wal.lf` 2,347 B，sha256 `cb29081c…`）、`store_snapshot_write` **21**、`store_sqlite` **220**。
- Python 互读（非 C 自证）：C 写快照经真实 `load_snapshot()` 读回 549 memories / 226 regions / 1487 edges，剔除参考
  `from_dict` 本就丢弃的 `embedding_file`/`embedding_generation` 后与 canonical **逐字节相等（6,886,137 B）**；C 写 sqlite 被真实 `SqliteBackend().load()` 读回。
- 平台产物/语义修正：WAL **只写 LF**（CRLF 是 Windows 录制产物，产品目标 Linux），replay 兼容读 LF/CRLF；
  空行跳过、缺 `seq` 视为 0、文件不存在返回 0；sqlite checkpoint 按 **op 内嵌 seq** 判定（表内 seq 只是主键/顺序）。
- 收口：commit **`ba01c5a`**，tag **`t2-storage`**，GitHub `main` 已推送（`0e9140c..ba01c5a` + tag）；
  源码快照 84,505,096 B（md5 `73fad6fb…`）。

## 目录

1. 原件：T2-DESIGN.md（2026-11-01/02；§7.1/§7.2 契约于 2026-11-02 追加）
2. 原件：T2-LOG.md（2026-11-01 23:52 – 2026-11-02 00:37）
3. 原件：T2-REPORT.md（2026-11-02）

## 原件：T2-DESIGN.md（2026-11-01/02；§7.1/§7.2 契约于 2026-11-02 追加）

# T2a 设计：C 存储层读路径（JSON / gzip / NPZ）

> 依据：`TASK-BOOK.md` §6/§7、`SME-SURVEY.md` §5。本轮**只做读路径与编码地基**，
> 写路径/WAL/sqlite/崩溃恢复归 T2b。目标：C 能逐字节复刻 Python 的 JSON 文本，
> 并能从 gzip + npz 读出与参考实现完全一致的值。

## 1. 产物与文件布局

新增（不修改任何既有文件，T4 再接入构建）：

```
agent/ai/include/store/store_json.h      DOM + dtoa + 序列化
agent/ai/include/store/store_gzip.h      gzip inflate/deflate（zlib）
agent/ai/include/store/store_npz.h       zip + npy 读取（本轮只读）
agent/ai/include/store/store_snapshot.h  engine.json.gz → 文本/DOM
agent/ai/store/store_json.c
agent/ai/store/store_gzip.c
agent/ai/store/store_npz.c
agent/ai/store/store_snapshot.c
agent/ai/store/Makefile                  静态库 libaikstore.a + 自测
agent/ai/store/tests/test_store_json.c
agent/ai/store/tests/test_store_npz.c
agent/ai/store/tests/test_store_snapshot.c
```

约束：C11、`-Wall -Wextra -Werror`、零第三方依赖（zlib 除外）、GPL-2.0 SPDX、
与仓库现有风格一致（tab 缩进、中文注释可）。构建串行（`.NOTPARALLEL:`）。

## 2. JSON API（`store_json.h`）

```c
typedef enum { AIK_JSON_NULL, AIK_JSON_BOOL, AIK_JSON_INT, AIK_JSON_NUM,
               AIK_JSON_STR, AIK_JSON_ARR, AIK_JSON_OBJ } aik_json_type;
typedef struct aik_json aik_json;

aik_json *aik_json_parse(const char *buf, size_t len, char *err, size_t errlen);
void      aik_json_free(aik_json *v);
aik_json_type aik_json_typeof(const aik_json *v);
int       aik_json_bool(const aik_json *v);
long long aik_json_int(const aik_json *v);
double    aik_json_num(const aik_json *v);      /* INT 也转 double */
const char *aik_json_str(const aik_json *v);    /* NUL 结尾 UTF-8 */
size_t    aik_json_strlen(const aik_json *v);
size_t    aik_json_count(const aik_json *v);    /* ARR/OBJ 元素数 */
const aik_json *aik_json_at(const aik_json *v, size_t i);        /* ARR */
const char    *aik_json_key_at(const aik_json *v, size_t i);     /* OBJ */
const aik_json *aik_json_val_at(const aik_json *v, size_t i);    /* OBJ */
const aik_json *aik_json_get(const aik_json *v, const char *key);/* OBJ 首次出现 */

aik_json *aik_json_new_null(void);
aik_json *aik_json_new_bool(int b);
aik_json *aik_json_new_int(long long i);
aik_json *aik_json_new_num(double d);
aik_json *aik_json_new_str(const char *utf8);
aik_json *aik_json_new_arr(void);
aik_json *aik_json_new_obj(void);
int aik_json_arr_push(aik_json *arr, aik_json *v);              /* 转移所有权 */
int aik_json_obj_put(aik_json *obj, const char *key, aik_json *v);
int aik_json_obj_set(aik_json *obj, const char *key, aik_json *v); /* 有则替换 */

int aik_json_dump(const aik_json *v, char **out, size_t *outlen); /* malloc，调用者 free */
int aik_json_dtoa(double v, char *buf, size_t buflen);            /* 返回长度，失败 -1 */
```

语义（与 Python `json.dumps(..., ensure_ascii=False, separators=(",",":"))` 对齐）：

| 项 | 规则 |
|---|---|
| 对象键序 | **插入序**，解析时保留出现顺序 |
| 重复键 | 与 Python 一致：首次出现的位置、最后一次的值 |
| 整数/浮点 | 词法无 `.`/`e`/`E` 且落在 int64 → INT；否则 NUM（double）；dump 时 INT 输出整数、NUM 走 dtoa |
| 浮点 repr | `aik_json_dtoa`：`p=1..17` 试 `snprintf("%.*e", p-1, v)` + `strtod` 回读，首个往返成功者即最短；再按 CPython 规则输出（`decpt<=-4` 或 `>16` 用科学计数，指数至少两位；定点时整数补 `.0`）。**该算法已在宿主用 20 万随机 double + 10 的幂边界验证 0 失配** |
| 字符串 | 解析 `\uXXXX`（含代理对）→ UTF-8；dump 时 `"` `\` 与控制字符按 Python 转义（`\b\f\n\r\t`，其余 `<0x20` → `\u00xx` 小写），`>=0x80` 原样 |
| 非有限浮点 | 引擎不应产生；dump 输出 `Infinity`/`-Infinity`/`NaN` 以对齐 `json.dumps` 默认行为 |
| 错误 | 解析失败返回 NULL，`err` 给出 `offset=N: reason`，绝不部分成功 |
| locale | dtoa/解析数字时必须与 locale 无关（`LC_NUMERIC` 为 C，或 `uselocale` 包裹） |

## 3. gzip API（`store_gzip.h`）

```c
int aik_gzip_inflate(const void *in, size_t inlen, unsigned char **out,
                     size_t *outlen, char *err, size_t errlen);  /* malloc */
int aik_gzip_deflate(const void *in, size_t inlen, int level,
                     unsigned char **out, size_t *outlen,
                     char *err, size_t errlen);                  /* malloc，mtime=0 */
```
- inflate：`inflateInit2(16+MAX_WBITS)`，支持多 member；输出上限由调用方给（默认 256 MiB 防炸弹）。
- deflate：level 9、gzip 头 mtime=0（字节级不要求与 Python 相同，解压后必须相同）。

## 4. NPZ API（`store_npz.h`）

```c
typedef struct aik_npz aik_npz;
aik_npz *aik_npz_open(const char *path, char *err, size_t errlen);
void aik_npz_close(aik_npz *z);
size_t aik_npz_count(const aik_npz *z);              /* 条目数 */
const char *aik_npz_name_at(const aik_npz *z, size_t i); /* 条目名（去 .npy） */
int aik_npz_has(const aik_npz *z, const char *name);
int aik_npz_read(const aik_npz *z, const char *name, unsigned char **data,
                 size_t *len, char *err, size_t errlen);          /* 解压后 .npy 字节 */

typedef struct {
    char descr[16];       /* "<f8" / "<U14" / "<U32" */
    int  fortran_order;
    int  ndim;
    long long shape[8];
    const unsigned char *data;   /* 指向 aik_npz_read 的缓冲区 */
    size_t data_len;
} aik_npy;
int aik_npy_parse(const unsigned char *buf, size_t len, aik_npy *out,
                  char *err, size_t errlen);
size_t aik_npy_nelem(const aik_npy *npy);
int aik_npy_get_f8(const aik_npy *npy, size_t idx, double *out);
int aik_npy_get_ustr(const aik_npy *npy, size_t idx, char *out, size_t outlen);
size_t aik_npy_itemsize(const aik_npy *npy);   /* <f8→8，<U<n>→4n */
```
- ZIP：只读 EOCD + 中央目录 + local header；method 0（store）与 8（deflate）；校验 CRC32。
- NPY：`\x93NUMPY` 1.0/2.0 头；`descr`、`fortran_order`、`shape`。
- `<U14`/`<U32`：UTF-32LE code point 序列，读到 0 截止，转 UTF-8；`<f8`：LE double。
- 实现补充（2026-11-02 亲验）：条目名枚举 `aik_npz_count/name_at`（“entries 恰为三条”的断言需要）；`<U1..U64>` 通用、非小端 descr 拒绝；`aik_npy_parse` 拒绝元素数为 0 的数组（本轮向量不含，T3 接空库时再评估）；`fortran_order=1` 不做重排（`np.savez` 写 C 序）。

## 5. Snapshot API（`store_snapshot.h`）

```c
typedef struct {
    unsigned char *json;   /* malloc，解压后的 UTF-8 JSON 文本 */
    size_t json_len;
    aik_json *root;        /* DOM */
} aik_snapshot;

int  aik_snapshot_load(const char *path, aik_snapshot *out,
                       char *err, size_t errlen);   /* 自动识别 .gz/.json */
void aik_snapshot_free(aik_snapshot *s);
int  aik_snapshot_validate(const aik_snapshot *s, char *err, size_t errlen);
/* 校验 schema_version==2、memories/regions/region_edges/memory_edges/config
   齐备、embedding_file 是 basename 且无路径穿越 */
```

## 6. 测试与门禁（T2a）

数据（宿主生成，禁止用用户私有库）：`parity/vectors/storage/`
- `engine.json.gz`（605 KB，549 条 / 226 Region / 1487 边 / dim 1024）
- `engine.embeddings.npz`（305 KB，`ids:<U14(549)`、`matrix:<f8(549,1024)`、`generation:<U32()`）
- `snapshot.canonical.json`（6.9 MB，Python 紧凑序列化结果，sha256 `55342912…`）
- `snapshot.meta.json`（计数、键序、npz 指纹）
- `dtoa.vectors.tsv`（20k+ 行：bits + CPython repr）

C 自测（在 L1 跑，路径经 `AIK_STORE_VECTORS` 传入）：

1. `test_store_json`：内置 fixture（转义/嵌套/重复键）；dtoa 表逐行比对；**读 `snapshot.canonical.json` → parse → dump，要求与输入逐字节相同**，失败打印首个差异偏移与上下文。
2. `test_store_npz`：打开 npz，断言 entries/descr/shape/fortran；`ids` 逐元素与 meta 一致；`matrix` 按 LE 字节算 sha256 与 `matrix_sha256_le` 一致；`generation` 标量一致。
3. `test_store_snapshot`：inflate gz → parse → dump 与 canonical 逐字节相同；validate 通过；计数与 meta 一致。

门禁：三个测试全过 + `dtoa` 0 失配 + canonical 0 字节差异；参考树仍逐字节未变（T1 的 `run_gate.py` 复核一遍）。

## 7. T2b 预告（不在本轮）

快照写、WAL 逐字节（同样的 dtoa/序列化复用）、NPZ 写、sqlite（R12 待定）、kill -9 恢复。

## 7.1 T2b API 追加（T2b-1 契约，2026-11-02 定）

```c
/* store_snapshot.h */
int aik_snapshot_save(const aik_json *root, const char *path, int gzip,
                      char *err, size_t errlen);   /* tmp+fsync+rename 原子写 */

/* store_wal.h */
typedef struct aik_wal aik_wal;
aik_wal *aik_wal_open(const char *path, int fsync_each, char *err, size_t errlen);
int aik_wal_append(aik_wal *w, const aik_json *op, char *err, size_t errlen);
int aik_wal_close(aik_wal *w);   /* 返回 0/-1 */

typedef int (*aik_wal_visit)(void *ctx, const aik_json *op,
                             char *err, size_t errlen);
int aik_wal_replay(const char *path, long long checkpoint,
                   aik_wal_visit fn, void *ctx,
                   char *err, size_t errlen);   /* 失败不截断日志 */
```

语义：
- `aik_wal_append` = `aik_json_dump(op)` + **`"\n"`（LF，只写 LF，不写 CRLF）**，`fsync_each` 时 write+flush+fsync；返回 0/-1。
- `aik_wal_replay`：逐行 parse；空行/纯空白行**跳过**（参考 `if not line.strip(): continue`）；缺失 `seq` 视为 **0**（旧日志兼容，参考 `op.get("seq", 0)`）；`seq` 非 int 或 <0 视为损坏；`seq<=checkpoint` 跳过；文件不存在返回 **0**（无积压）；回调失败或任一行损坏 → -1，err 给出 `record N: ...`，**不删除/不截断**文件。读取必须同时接受 LF 与 CRLF（参考实现的文本模式读取两者都接受）。
- `aik_snapshot_save`：`gzip=1` 时 deflate（mtime=0），否则明文；同目录 tmp → fsync → rename → 目录 fsync。

> **换行基准（2026-11-02 实测）**：冻结向量 `engine.json.wal` 的 CRLF 是 Windows 文本模式录制产物；把同一份 REF-PY 包复制到 L1（Linux）跑同样的 add，WAL 是 **0 CRLF / 纯 LF**。产品目标是 Linux，因此字节基准用 `engine.json.wal.lf`（`wal.sha256_lf`），CRLF 原件只用于验证读取兼容。

T2b-1 测试（不依赖引擎）：
1. 读 `wal.vectors.json` 的每行 `parsed` → `aik_wal_append` 到临时文件 → 与 `engine.json.wal.lf` **逐字节相等**，sha256 与 `wal.sha256_lf` 相等；另用原始 CRLF 的 `engine.json.wal` 跑 `replay`，必须接受并恢复 2 条（读取兼容）。
2. 快照写：load 参考 gz → save 为临时 `.json.gz` → inflate 后与 `snapshot.canonical.json` 逐字节相等；明文路径同样。
3. 重放：最小状态机（id→memory DOM；`add`/`transaction` 含 patches/deleted/edges；`update`/`delete`/`archive`/`restore`），输出 `{"memories":[按 id 排序],"graph":{"edges":[规范化排序]}}`，与 `wal.vectors.json` 的 `expected_export` 投影逐字段一致。
4. 崩溃：子进程 append 两条并 `_exit(9)`，父进程 replay(checkpoint=7) → 两条都恢复；把最后一行截断 → replay 必须 -1 且日志保留。
5. kill -9 语义不依赖引擎：验证 fsync 后的记录不丢、无 fsync 的缓冲丢失属预期。

## 7.2 T2b-2 sqlite 契约（2026-11-02 定）

- vendoring：`agent/ai/third_party/sqlite3/`（3.37.2 amalgamation，`sqlite3.c` sha256 `f316e712…`、`sqlite3.h` `c0d27886…`）；编译 `-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1`，链接 `-lpthread -lm`
- 表：`snapshots(id INTEGER PRIMARY KEY, payload TEXT, saved_at REAL)`、`vectors(memory_id TEXT PRIMARY KEY, blob BLOB NOT NULL)`、`wal_ops(seq INTEGER PRIMARY KEY AUTOINCREMENT, op TEXT NOT NULL)`；open 时 `PRAGMA busy_timeout=5000`
- snapshot save：单事务 `DELETE snapshots` + `DELETE vectors` + INSERT payload/saved_at；向量随后逐条 put（各自事务 `DELETE WHERE id` + `INSERT OR REPLACE`）
- load：`ORDER BY id DESC LIMIT 1`
- `wal_append`：INSERT op，`seq` 返回 `last_insert_rowid()`
- **`wal_replay`：按表内 seq 排序迭代，但 checkpoint 判定必须用 op 内嵌 `"seq"`（缺失=0）**——表内 seq 只是主键/顺序；C 新建库从 1 开始，与引擎单调 seq（8/9…）不相等，用表 seq 判 checkpoint 会错误跳过
- `wal_clear`：DELETE 行，**不清** `sqlite_sequence`
- 错误前缀 `sqlite: `

## 8. 风险

| # | 风险 | 对策 |
|---|---|---|
| S1 | `%e` 舍入与 glibc 版本相关 | 用 dtoa 表回归；若 L1 上出现失配，记录具体值再修，不放宽 |
| S2 | locale 改变小数点 | dtoa 与数字解析显式走 C locale |
| S3 | 6.9 MB canonical 解析内存膨胀 | 只做 1 份 DOM + 1 份 dump；峰值 < 200 MB；测试里打印 RSS |
| S4 | 归档记忆也进 npz（参考实现行为） | 照抄语义，不"修正"；meta 记录 549 行 |

---


## 原件：T2-LOG.md（2026-11-01 23:52 – 2026-11-02 00:37）

# T2 执行日志（存储层）

> 每棒只记：做了什么、证据在哪、门禁结果、偏差。验收一律主会话亲跑。

## 2026-11-01 23:52 — T2a-1 `store_json` 验收通过

**交付**（L1 `~/aikernel-repo-alpha11`，全部新增、未 commit）：
- `agent/ai/include/store/store_json.h`（103 行）
- `agent/ai/store/store_json.c`（1,373 行）
- `agent/ai/store/tests/test_store_json.c`（617 行）
- `agent/ai/store/Makefile`（42 行）

**主会话亲验**（`make -C agent/ai/store -j1 clean all test`，gcc 11.4.0 `-Wall -Wextra -Werror -std=c11 -O2`）：
- 编译零告警；`libaikstore.a` + 测试二进制生成
- dtoa baseline：`checked=20000 mismatch=0`
- dtoa setlocale(zh_CN.UTF-8)：`checked=20000 mismatch=0`
- dtoa de_DE（小数逗号，LOCPATH 临时 locale）：`checked=20000 mismatch=0`，总 `checked=60149 mismatch=0`
- canonical：`6897081 bytes identical`（`snapshot.canonical.json`，sha256 `55342912…`）
- 峰值 RSS 68,352 kB（设计上限 200 MB）

**负向对照（主会话亲自做）**：
| 操作 | 退出码 | 结果 |
|---|---|---|
| 截断 canonical 末尾 1 字节 | 1 | `mismatch=3`（解析失败） |
| canonical 首个 `:` 后插一个空格 | 1 | `mismatch=1`（长度不等） |
| 改坏 `dtoa.vectors.tsv` 一行期望值 | 1 | `mismatch=2`（baseline + setlocale 各 1） |
| 恢复原文件 | 0 | `mismatch=0`，`6897081 bytes identical` |

> 第一次负向对照用 `"seq":0 → "seq":1`，属**合法 JSON** 的往返，测试当然通过——是测试设计错误，不是实现问题；已换成非规范 JSON 后重做。

**仓库状态**：HEAD `0e9140c` 未变；仅 4 个未跟踪源文件；构建产物已 `make clean`。

**与设计偏差**：无 API 偏差。嵌套上限 512、孤立代理按 Python 语义接受、`aik_json_int()` 对 NUM 截断（头文件已注明）。

## 2026-11-01 23:56 — R12（sqlite 静态链接）定案

- L1 可访问 Ubuntu 镜像；下载 `sqlite3` 3.37.2 源码包（orig tar sha256 `3157723d…`）
- 官方工具链生成 amalgamation：`./configure --disable-shared --enable-static && make sqlite3.c sqlite3.h`
  - `sqlite3.c` 8,387,177 B，sha256 `f316e712031efa690161e2f717d78c4a683953974a4608a87be8d922b16ebf94`
  - `sqlite3.h` 595,850 B，sha256 `c0d27886483ecc4527fc06cacaa1ee4a2766cc57c17e100864dac0f26edcd79c`
- L1 静态编译 + `:memory:` 建表查询实测通过（`sqlite=3.37.2 value=42`，0 告警）
- 暂存 `~/aikernel-longterm/vendor/sqlite3-3.37.2/`（含 PROVENANCE.md / SHA256SUMS）
- 决策：T2b 落入 `agent/ai/third_party/sqlite3/`，编译 `-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1`，链接 `-lpthread -lm`

## 2026-11-02 00:05 — T2a-2 `gzip` / `npz` / `snapshot` 验收通过

**交付**（L1，新增；`Makefile` 唯一修改）：
`store_gzip.h/.c`（40/237）、`store_npz.h/.c`（88/932）、`store_snapshot.h/.c`（45/242）、`test_store_npz.c`（935）、`test_store_snapshot.c`（611）、`Makefile` 47→61 行。

**主会话亲验**（`make -C agent/ai/store -j1 clean all test`，gcc 11.4.0 `-Werror`）：
- 编译零告警；3 个测试全过
- `store_json`：`checked=40148 mismatch=0`，canonical `6897081 bytes identical`
- `store_npz`：`ids n=549 sha256=a3160e81…`、`matrix 549x1024 sha256_le=a4741e7a…`、`generation 7d2dede0… (len=32)`；`checked=104 mismatch=0`
- `store_snapshot`：`validate ok`，canonical 逐字节相同；counts 549/226/1487/0；gzip 往返 + 多 member；`checked=89 mismatch=0`；峰值 RSS 75,964 kB

**负向对照（主会话自己做，均在 `$TMPDIR` 副本）**：
| 操作 | 退出码 | 结果 |
|---|---|---|
| npz 中部 156083/312166 字节翻位 | 1 | `deflate error -5`，`mismatch=2` |
| `embedding_file` → `../evil.npz` | 1 | `embedding_file is not a safe basename` |
| `schema_version` 2 → 3 | 1 | `schema_version != 2` |
| 恢复原始向量 | 0 | npz `104/0`；snapshot `89/0`，`6897081 bytes` |

**独立指纹核对（宿主 numpy，不经 C）**：`ids` sha256 与 `matrix` LE 字节 sha256 均与 `snapshot.meta.json` 完全一致；`vectors/storage/SHA256SUMS` 5/5 通过。

**仓库状态**：HEAD `0e9140c` 未变；仅 13 个新增源文件（构建产物已 `make clean`）。

## 2026-11-02 00:25 — WAL 换行基准纠正（T2b-1 返工）

**发现**：T2b-1 首版让 `aik_wal_append` 写 CRLF，理由是冻结向量 `engine.json.wal` 是 CRLF。但那是 **Windows 文本模式**的录制产物；把同一份 REF-PY `sme/` 包只读复制到 L1（Linux）跑同样的 `add`，实测：
```
WAL bytes=553 CRLF=0 LF=1 CR=0
```
产品目标是 Linux，参考实现在 Linux 写 **纯 LF**。写 CRLF 会在产品上与 Python 分叉。

**纠正**：
- 新增 `engine.json.wal.lf`（2,347 B，sha256 `cb29081c…`）作为字节基准；`wal.vectors.json` 增 `bytes_lf` / `sha256_lf` / `newline`；原 CRLF 文件保留，仅用于读取兼容测试
- `T2-DESIGN.md` §7.1 改为：append **只写 LF**；replay 必须同时接受 LF 与 CRLF
- T2b-1 返工：`store_wal.c` 去 CRLF，测试比对 `.lf`，并新增"原始 CRLF 文件可重放"兼容用例

## 2026-11-02 00:18 — T2b-1 快照写 + WAL + 崩溃恢复 验收通过

**交付**（L1，新增/契约内修改）：
- `store_wal.h/.c`（68/298）、`test_store_wal.c`（590）、`test_store_snapshot_write.c`（969）
- `store_snapshot.h/.c` 加 `aik_snapshot_save`（45→55 / 242→405）
- `Makefile` 61→74（5 个测试）

**主会话亲验**（`flock make -j1 clean all test`，零告警）：
- 5 个测试全过：`40148/0`、`104/0`、`89/0`、`wal 39/0 (2,347 B)`、`snapshot_write 21/0`
- WAL 字节：`sha256=cb29081c…`（与 `wal.sha256_lf` 一致）；C 写的 `crash.wal` **2,347 B / CRLF=0 / LF=2**
- **真实 Python 读回**：L1 上 `/tmp/refpy-linux` 的 `load_snapshot()` 读取 C 写的 `snapshot.json.gz` → 549 memories / 226 regions / 1487 edges；剔除参考 `from_dict` 本就会丢弃的 `embedding_file`/`embedding_generation` 后，序列化逐字节相等
- 负向对照：`expected_state` offset 44 改位 → exit 1；`wal.lf` offset 100 改位 → exit 1；恢复后全绿

**仓库**：HEAD `0e9140c` 未变；16 个未跟踪源文件；构建产物已清理；证据存 `~/aikernel-longterm/evidence/t2/`。

## 2026-11-02 00:37 — T2 最终门禁（主会话亲跑）

- 六套存储测试：**40,148 / 104 / 89 / 57 / 21 / 220**，全部 0 失配，编译零告警（证据 `evidence/t2/store-tests-final.log`）
- 产品回归 `run_all`：**59/59 PASS，0 FAIL**（`evidence/t2/run_all-final.log`）
- T1 差分台架复核：**8/8 PASS**；参考源码树 125 文件逐字节未变、`data/` 未动
- 仓库：HEAD `0e9140c`；23 个未跟踪文件，全部在允许集内；无构建产物
- 收口：`MANIFEST.sha256` 1127 行自检全 OK；commit **`ba01c5a`**；tag **`t2-storage`**；GitHub `main` 已推送（`0e9140c..ba01c5a` + tag）；宿主镜像 fast-forward 到 `ba01c5a`
- 源码快照：`~/snapshots/aikernel-src-20261102-t2.tar.gz`（**84,505,096 B**，md5 `73fad6fb…`），宿主 `archive/snapshots/` 同 md5

## T2 状态：✅ 完成

证据：`T2-REPORT.md`、本日志、`evidence/t2/`、`parity/vectors/{storage,wal,sqlite,embed}`。
下一阶段：T3 嵌入与检索。

---


## 原件：T2-REPORT.md（2026-11-02）

# T2 存储层 — 差分报告

> 日期：2026-11-02
> 依据：`TASK-BOOK.md` §6/§7、`T2-DESIGN.md`；日志 `T2-LOG.md`
> 结论：**T2a（读路径）+ T2b-1（写/WAL/崩溃）+ T2b-2（sqlite）全部亲验通过**；6 套 C 测试 0 失配；`run_all` 59/59 未降。

## 1. 交付（L1 `~/aikernel-repo-alpha11`）

| 文件 | 行数 | 说明 |
|---|---|---|
| `agent/ai/include/store/store_json.h` / `store/store_json.c` | 103 / 1,373 | DOM 解析、CPython repr dtoa、紧凑序列化 |
| `store_gzip.h` / `.c` | 40 / 237 | gzip inflate（多 member）/ deflate（mtime=0） |
| `store_npz.h` / `.c` | 88 / 932 | ZIP/NPY 只读（`<U<n>`、`<f8>`），CRC/穿越/zip64 拒绝 |
| `store_snapshot.h` / `.c` | 55 / 405 | 读 + 原子写（tmp→fsync→rename→dir fsync） |
| `store_wal.h` / `.c` | 68 / 298 | LF 追加、fsync、逐行重放（不截断） |
| `store_sqlite.h` / `.c` | 164 / 657 | 三表读写、busy_timeout、WAL 内嵌 seq 判定 |
| `third_party/sqlite3/` | 8.39 MB + 596 KB | SQLite 3.37.2 amalgamation（public domain）+ PROVENANCE |
| 测试（6 个） | 6,4xx 行 | json/npz/snapshot/wal/snapshot_write/sqlite |
| `store/Makefile` | 98 | 独立静态库 + 6 测试；`.NOTPARALLEL` |

## 2. 门禁结果（主会话亲跑）

| 测试 | 检查项 | 失配 | 关键断言 |
|---|---|---|---|
| `store_json` | **40,148** | 0 | dtoa 20k×2（含 `zh_CN`/`de_DE` locale）；canonical **6,897,081 B 逐字节相同** |
| `store_npz` | 104 | 0 | ids `a3160e81…`、matrix `a4741e7a…` 与 Python 独立计算一致；5 类负向拒绝 |
| `store_snapshot` | 89 | 0 | validate；canonical 逐字节；7 类非法 `embedding_file`/schema 拒绝 |
| `store_wal` | **57** | 0 | 字节 = `engine.json.wal.lf`（2,347 B，sha256 `cb29081c…`）；空行/缺 seq/文件不存在/CRLF 兼容 |
| `store_snapshot_write` | 21 | 0 | 读旧写新 → canonical 相同；重放状态 1,720 B 逐字节；fork→`_exit(9)` 恢复 |
| `store_sqlite` | **220** | 0 | 三表/DDL/busy_timeout=5000；payload/向量/`wal_ops` 指纹；C 写库 `ckpt7=2` |
| 产品回归 | **59/59** | 0 | `bash agent/ai/tests/run_all.sh`（含 audit 与 Python 契约测试） |

## 3. Python 互读（不是 C 自证）

1. **C 写快照 → 真实 Python**
   `load_snapshot()`（L1 `/tmp/refpy-linux`，与 REF-PY 同 commit）读取 C 写的 `snapshot.json.gz`：
   `memories=549 / regions=226 / region_edges=1487`；剔除参考 `EngineSnapshot.from_dict` 本来就会丢弃的
   `embedding_file`/`embedding_generation` 后，`to_dict` 序列化与 canonical **逐字节相等**（6,886,137 B）。
2. **C 写 sqlite → 真实 Python**
   `SqliteBackend().load()` 读 C 写的 `engine.db`：表 `snapshots/vectors/wal_ops`，行数 1/2/2，
   `memories=2 / regions=1 / embedding=64×2`。
3. **C 写 WAL → 真实 Python 语义**
   字节为纯 LF；参考实现 Linux 下同样写 LF（实测 `bytes=553 CRLF=0 LF=1`）。

## 4. 本轮修正的“平台产物 / 参考语义”（重要）

| # | 问题 | 处置 |
|---|---|---|
| 1 | Windows 录制的 WAL 是 CRLF，C 首版照抄 | **C 只写 LF**（Linux 目标）；新增 `engine.json.wal.lf` 基准，CRLF 仅作读取兼容 |
| 2 | WAL 重放空行/纯空白行应跳过 | 已改，57 项断言覆盖 |
| 3 | 旧日志缺 `seq` 应视为 0，且 0 不被 checkpoint 跳过 | 已改并加用例 |
| 4 | WAL 文件不存在应返回 0（无积压） | 已改并加用例 |
| 5 | sqlite replay 用表内 seq 判 checkpoint（C 建库 1/2，op 内嵌 8/9） | 改为 **op 内嵌 seq**；C 写库 `ckpt7=2` 回归断言 |
| 6 | Python 快照写用带空格 separators，C 用紧凑 | 不逐字节比 `.gz` 文本；按 §7.1 结构化/规范化比对；Python 可读回 |

## 5. 允许差异（不掩盖）

- gzip 压缩字节不同（mtime/OS/实现），**解压后一致**；
- 快照文本 C 紧凑、Python 带空格，**结构一致且可互读**；
- `uuid4` memory/region id 仍随机（T1 映射规则不变）；
- sqlite 文件字节不可比（页布局），按表/行/值比对。

## 6. 未覆盖（后续阶段）

- 嵌入与检索（T3）：BLAKE2b/hashing 逐位、Unicode lower、BM25、Region/检索、并列排序；
- HTTP 路由与 engine 编排（T4）；autocondense（T5）；desktop/aikd（T6/T7）；
- `store` 尚未接入产品构建（T4 接线，`run_all` 不变）。

## 7. 复现

```bash
# L1
flock /tmp/aik-build.lock -c 'make -C ~/aikernel-repo-alpha11/agent/ai/store -j1 clean all test'
AIK_PARITY_VECTORS=$HOME/aikernel-longterm/parity/vectors \
AIK_STORE_VECTORS=$HOME/aikernel-longterm/parity/vectors/storage \
  ~/aikernel-repo-alpha11/agent/ai/store/tests/test_store_sqlite
bash ~/aikernel-repo-alpha11/agent/ai/tests/run_all.sh
```
向量：`~/aikernel-longterm/parity/vectors/{storage,wal,sqlite,embed}`（均含 `SHA256SUMS`）。

## 8. 下一步

**T3 嵌入与检索**：先做 hashing（BLAKE2b-64bit + Unicode 13.0 lower + n-gram 同序累加）逐位一致，
再做 tokenize/BM25/ranker，然后是 Region/两阶段检索与并列 tie-break。基准向量已备：
`vectors/embed/reference.json`（45 例）、`blake2b.tsv`（300 例）、`unicode_lower*.tsv`（1,393 + 27）。
