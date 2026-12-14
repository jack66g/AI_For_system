# T8-FULL · Parquet 落盘链 C 化 · 编年史（逐字合并本）

> 2026-11-09 由 T8 轨 2 份文档逐字合并（域 2：T6–T8 + W）。原件验证后移 `archive/docs-merged-20261109/T6-W/`。

## 执行摘要（数字抄自原文）

- 轨迹：T8-PREP（2026-11-05 立项前亲查；11-06 用户拍板**方案 A 保留 Parquet 兼容**）→ T8 实现（含 2026-11-06 主会话打回补丁 §10）。
- 对象：`agent/ai/aikd/aikd_lib.py`（460 行，pyarrow+snappy 落盘）→ C **writer-only**（宿主=aistreamd），零第三方库；出厂镜像内该链 T7 后无人写 Parquet（登记在案缺口）。
- 交付：as_snappy.c（299 行）、as_parquet.c（1789 行，thrift compact 手写+PLAIN+snappy）、as_pq_sink.c（497 行）、test_parquet.c（624 行）、pq_dump.c（241 行）+ conf/stats/event/守护集成（5 个 PARQUET_* 键）。
- 三 schema：tel 9 / dec 23 / idx 6 列；布局 `telemetry/YYYY-MM-DD/<cat>_NNNN.parquet` + `index.parquet`；UTC 日界；65536 行分块；REF 对齐含序号旋转与覆盖语义。
- 验收：差分 **8/8 ALL PASS**（pyarrow 读回逐值）+ 负向 **7/7 检出**；单测 **8/8**；run_all **58/59**（audit=K3 在册基线，干净树归属对照在案）。
- e2e：152 行 26 文件逐项命中；PARQUET_ENABLED=0 零影响（A 侧零目录零分配）；真压缩率 0.584-0.619。
- 打回补丁（§10）：policy 行跨文件"重复"= e2e 工具链缺陷（root 属主清场失效 + id 碰撞 + 对账不严），产物写链零缺陷；e2e v2 五档分布轮全绿 + 脏重跑检出 PASS。
- 出厂：PARQUET_ENABLED 默认 0（alpha.15.3 起出厂默认开，见 W153-REPORT）；基线 `4f94016`（k3-ai-adapt）→ tag `t8-parquet`。
- 本件 2 节 = 2 原件。

## 目录

1. 原件：T8-PREP.md（2026-11-05~06）
2. 原件：T8-REPORT.md（2026-11-06）

---

## 原件：T8-PREP.md（2026-11-05~06）

# T8 立项前备忘（Parquet 落盘链 C 化）— 2026-11-05 亲查事实

## 现状链（出厂镜像里这条链是断的，非静默降级而是登记在案的 T8 缺口）
1. `agent/ai/aikd/aikd`（319 行，**无扩展名** Python 脚本，T7 时代参考版）
   `import aikd_lib as A`（aikd:36）→ 旧链：aikd 收遥测/决策 → aikd_lib 落盘。
2. `agent/ai/aikd/aikd_lib.py`（460 行）：pyarrow + snappy 落盘
   - `telemetry/YYYY-MM-DD/<cat>_NNNN.parquet` + `index.parquet`
   - `decisions/YYYY-MM-DD/decisions.parquet`、`decisions/chains_YYYY-MM-DD.parquet`
   - schema **固定且文档化**（"AI 训练直接消费"，all-ai 数据原则：原始内容不脱敏）
   - 自身只 glob 读文件名取序号（:259-260），**不解析 Parquet** → C 版只需 writer
3. T7 后：C `aikerneld-api`（agent/ai/apic/）接管 36 路由，但 telemetry/decisions
   路由只是 /proc/ai 透读（apiv2.c:598,603），**无人再写 Parquet**；出厂镜像
   无 python3 → aikd_lib.py 在工厂形态不可运行。
4. aikd_lib.py 的 git 历史：alpha.11 基线后无实质改动（0c51412）。

## 格式取舍（待用户拍板）
- **A. 保留 Parquet 兼容（推荐）**：schema 固定 3 套 + 单 row group + PLAIN
  编码 + snappy → 手写 C writer-only ~2k 行量级，已知向量单测（pyarrow 能读回
  即验收）；保住「AI 训练直接消费」文档化原则；不做读路径。
- **B. 换存储**（SQLite/JSONL/自定义 + 训练导出转换器）：C 实现更省，但破坏
  文档化数据契约，训练侧要加转换步骤，与 all-ai 原则相悖。

## 关联
- K3 若把「记忆/压缩吃内核事件流」接上（I 轨候选 a/b），落盘点天然复用 T8
  这条 telemetry/decisions 持久层 → **T8 先行或与 K3 并轨做更顺**，设计时对齐。

## 拍板记录（2026-11-06，用户确认）
- **格式方案 A（保留 Parquet 兼容）正式生效**："继续吧，按照你的推荐来"。
- T8 已派（单路后台）：writer-only C（thrift compact 手写+PLAIN+snappy 真压缩）、
  布局逐字节对齐 REF 语义、pyarrow 读回差分验收、aistreamd 集成
  （PARQUET_ENABLED 默认 0 保守出厂，下轮 ISO 拍板默认开）。
- 同期：aistreamd 24h 观察 soak 已起（~/aik-k3/soak24/，出厂默认配额，
  5 路真流 + event 路诚实降级，采样 600s 一轮）。

---


## 原件：T8-REPORT.md（2026-11-06）

# T8-REPORT — Parquet 落盘链 C 化（aikd_lib.py → C，宿主=aistreamd）

> 智能体：T8 实现智能体。基线：L1 `~/aikernel-repo-alpha11` @ `4f94016`（k3-ai-adapt）。
> 格式方案 A（保留 Parquet 兼容，用户拍板）：pyarrow 读回即验收。
> 全部命令与输出在 L1 实跑；过程见 `T8-PROGRESS.md`。
> 红线遵守：真 Parquet（pyarrow 真读回逐值对账）；mock 仅单测；
> schema 保真优先；不顺手改超范围；未 commit。
> **本报告不自报验收——主会话将亲跑差分与 e2e 复核，复跑命令在 §8。**

---

## 1. 交付物清单（L1 仓库内，未 commit）

| 路径 | 内容 |
|---|---|
| `agent/ai/aistreamd/as_snappy.c/.h`（新建 299+38 行） | snappy 块格式压缩器（canonical hash 匹配）+ 解压器 |
| `agent/ai/aistreamd/as_parquet.c/.h`（新建 1789+160 行） | thrift compact 手写序列化子集；三 schema 表；单表 writer（单 RG/PLAIN/snappy/DataPageV1/OPTIONAL+全1 def-levels/statistics）；REF 对齐 write_telemetry/decisions/chains + 序号旋转 + index 重建；footer FileMetaData 统计读取（读边界仅此，不做数据页读取） |
| `agent/ai/aistreamd/as_pq_sink.c/.h`（新建 497+80 行） | 守护集成：事件→行映射（见 §3）、批缓冲（FLUSH_SEC/FLUSH_ROWS 节流）、PARQUET_MAX_GB 保留策略（只删布局内文件+journal 列名台账） |
| `agent/ai/aistreamd/tests/test_parquet.c`（新建 624 行） | 单测（snappy 电池/日界/旋转/分块/序号跳/footer 统计/decisions/chains/覆盖/sink 映射/默认关零影响/保留策略/conf 键） |
| `agent/ai/aistreamd/tests/pq_dump.c`（新建 241 行） | 差分向量驱动 CLI（只链 writer 库，零 aistreamd 依赖） |
| `agent/ai/aistreamd/as_conf.c/.h`（修改） | 新键：PARQUET_ENABLED(0)/PARQUET_DIR(/var/lib/aikernel)/PARQUET_MAX_GB(2)/PARQUET_FLUSH_SEC(30)/PARQUET_FLUSH_ROWS(128)，严格校验（as_conf.c:115-116/131-132/223/263-275/286-289/351-367） |
| `agent/ai/aistreamd/as_stats.c/.h`（修改） | parquet.* 计数段（as_stats.c:128-146；旧键零位移）：enabled/btime/fed/buffered/rows_written/files/bytes/flushes/errors/retained_files/retained_bytes |
| `agent/ai/aistreamd/as_event.c/.h`（修改） | struct as_event 增补 `int pid`（proc 构造器填、去重槽透传、聚合记录带出；**行文本格式冻结零改动**——既有 test_event 冻结 fixture 照过） |
| `agent/ai/aistreamd/aistreamd.c`（修改） | sink init（:335）/feed（:112,:132，去重窗口之后、SME 配额之前）/flush 定时器（:392-398，poll timeout 收缩 :409-411）/优雅退出 close（:444）/--check-conf 打印 |
| `agent/ai/aistreamd/Makefile`（修改） | OWN_SRCS +3 源、TESTS +test_parquet、pq_dump 目标（只链 snappy+parquet 两对象） |
| `agent/ai/aistreamd/aistreamd.conf`（修改） | T8 键段（全注释样例+映射说明） |
| `factory/etc/aikernel/aistreamd.conf`（修改） | T8 键段（出厂默认 PARQUET_ENABLED=0——出厂默认开留收口轮 ISO 拍板，按任务书） |
| `~/aikernel-longterm/parity/vectors/parquet/`（新目录） | 8 向量 + 种子（cases/*.vec）、gen_vectors.py、run_parity.py、SHA256SUMS、parity-run.log、e2e/（脚本+日志+stats 证据） |

`git status --porcelain`：tracked 修改恰上述 8 文件（aistreamd.conf/as_conf/as_stats/as_event/aistreamd.c/Makefile/factory conf）；untracked 为新源 + 构建产物（obj/、测试二进制与 .d——K3 收口同款可再生产物，收口轮防呆门处理）。禁改区（aikd/、autocondense/、apic/、tools/、AIKernel/、kernel-overlays/、~/linux*、.138）全程未触碰；soak24（/run/aistreamd-soak.*、8000 端口）全程未碰（测试用 8010/独立 conf/pid/stats/lock//tmp/t8-*）。

## 2. 架构（文字版）

```
 aistreamd 管道（K3c 既有）                       T8 新增（虚线右侧）
 ─────────────────────────────  ─────────────────────────────────
 六路 socket → 解析 → 规范化(as_event)
        → 热插拔 tap(K3d-2)
        → 去重窗口（首条+聚合）
              │ PASS/聚合
              ├──→ as_pq_sink_feed（缓冲行，默认关=零操作零分配）
              │         │ FLUSH_SEC 秒 或 FLUSH_ROWS 行
              │         ▼
              │    as_pq_sink_flush → as_pq_write_telemetry
              │         （类别分组↑ / 组内 ts 稳定排序 / UTC 日目录 /
              │          序号旋转 _next_seq / 65536 分块 / 写后重建 index）
              │         ▼
              │    as_pq_retain（超 PARQUET_MAX_GB 删最老天目录；
              │         当天永不删；journal 逐文件列名；异物目录跳过）
              ↓
        配额 → SME POST（不变）
```

事件→行映射（as_pq_sink.h 注释即文档，as_pq_sink.c:77-123 实现）：

| telemetry 列 | 来源（as_event） | 备注 |
|---|---|---|
| timestamp_ns | (ts_real_ms − btime×1000)×1e6 | 墙钟→单调 ns（REF 遥测语义；btime 可逆） |
| pid | ev->pid | proc 类构造器填；其余 0 |
| tgid / cpu | 0 | 归一化行无此信息 |
| category | 流→ai_category 固定表 | event→18(ai) proc→6(process) net→4(net) uevent→16(hw) nflog→8(security) taskstats→1(sched)（全部落在既有 CAT_NAMES 条目，不发明新号） |
| event_type | 0 | 0=非内核 ai_event_type（aistreamd 行专用；REF 内核记录 1..103）——文档化哨兵 |
| severity | info=0/warn=1/error=2 | |
| data_len/data | ev->line 全文 | 零脱敏（all-ai 原则） |

## 3. 规格 6 条落实位置（file:line，L1 实树，agent/ai/aistreamd/ 内）

| # | 规格 | 落实 |
|---|---|---|
| 1 | Parquet writer-only，C，零第三方库 | pq_write_table as_parquet.c:465（单 RG、PLAIN、snappy 页、DataPageV1、OPTIONAL 全 1 def-levels、statistics min/max/null_count）；thrift compact 手写子集 as_parquet.c:170-315（writer）/:1310-1705（reader）；snappy 真压缩 as_snappy.c:127（canonical 64KB 分块+乘法哈希 0x1e35a7bd+1<<14 表、最小匹配 4、emitLiteral/emitCopy 决策对齐 canonical）+解压 as_snappy.c:231；schema 三套逐字段对齐 REF：tel_cols as_parquet.c:324（9 列）/dec_cols :336（23 列）/idx_cols :362（6 列）；created_by 自家串 :49 `aistreamd as_parquet 1.0 (T8 writer-only)` |
| 2 | 落盘布局逐字节对齐 REF 语义 | `telemetry/YYYY-MM-DD/<cat>_NNNN.parquet`（as_pq_write_telemetry as_parquet.c:934：类别升序 :945-961、组内 ts 稳定插入排序 :963-977、最小 ts 定日 :995、next_seq 旋转 :871 `_(\d+)\.parquet$` 语义含 `sched_1_2` 取 2、65536/文件分块每块重扫序号）+ `index.parquet` 重建 as_pq_update_index :1167（扫 `*_*.parquet` 去 index、行序路径字典序、统计来自 footer as_pq_file_stats :1708 跨 chunk/RG 合并 min/max）；`decisions/<日>/decisions.parquet`（首条 decision_ts 定日 :1083-1085，同名覆盖）；chains 写日目录内 `chains_<日>.parquet`（**对齐 REF write_chains 代码**；REF 头注释的 `decisions/chains_*.parquet` 与其代码不符——按代码，见 §5 有意差异）；日界 UTC（as_pq_day_from_ts :779 整数 `floor((btime*1e9+ts)/86400e9)`，btime≤0 退"今天"同 REF；REF float64 与整数实现仅在距午夜 <1µs 分歧，向量避开） |
| 3 | aistreamd 集成 | 新 conf 键 5 个（§1）；PARQUET_ENABLED 默认 0=零影响（init 不建目录不分配 as_pq_sink.c:54-67，e2e A 侧实证零目录）；PARQUET_DIR/PARQUET_MAX_GB 默认 2；批写节流 30s/128 行（aistreamd.c:392-398）；事件→行映射 §2；保留策略 as_pq_retain as_pq_sink.c:317（布局文件判定 :135-160、异物目录整体跳过 :162-190、删前 journal 逐文件列名 :219-252、当天永不删 :333-336） |
| 4 | 差分验收 | 8 向量+种子 cases/*.vec（gen_vectors.py 生成，字段数自检断言）；harness run_parity.py：同批记录喂 Python REF（in-process import aikd_lib）与 C（tests/pq_dump）→ pyarrow 读回两侧全树 → 文件集合/schema（名/类型/nullable）/逐值比较；index 行按 file 列排序归一（REF=readdir 序 vs C=字典序，登记差异）；write_* 返回值逐条对账；负向：篡改 C 侧数据文件 timestamp_ns 页 1 字节 → 7/7 检出（pyarrow OSError 或值不一致）；SHA256SUMS 在目录内 |
| 5 | e2e | e2e/e2e.sh（L1 独立实例：conf/pid/stats/lock/SME 8010 全独立）+ e2e_readback.py（pyarrow 对账）；B 侧 152 行 26 文件逐项命中；A 侧零文件零目录 |
| 6 | 回归 | aistreamd 单测 8/8（K3 七套零回归 + test_parquet）；run_all 58/59（§5 归属证明） |

## 4. 测试与验收证据

### 4.1 单元测试（`flock /tmp/aik-build.lock make test`，全部实跑）

```
PASS test_quota / test_ring / test_conf / test_event / test_sme /
     test_shutdown / test_hotplug          ← K3 既有 7 套零回归
PASS test_parquet                          ← 新增（624 行）：
  snappy：空(1B varint0)/1B/全零(压缩 <1/8)/随机(膨胀≤max_len 合法)/
    重复文本 300KB(<1/3)/64KB 块边界/篡改必检出；全部往返逐字节相等
  日界：UTC 午夜 ±（23:59:59.9 同日 / 恰 24h 次日 / +1ms）
  旋转：二次写 _0001；预置 sched_0007 占位 → 写 _0008（序号跳）；
    chunk_max=2 五行 → _0002/0003/0004 三文件
  footer：自产文件 rows/ts min-max/cat max；0 字节占位 skipped 计数=1、
    index rows=可解析文件数
  decisions/chains：首条定日/跨日同文件/同名覆盖（rows 递减实证）
  sink：feed 5 行→flush→文件+index+计数（fed/buffered/rows/files/bytes/
    flushes）；enabled=0 → feed+flush+close 全零影响（无目录）
  保留策略：预算 0 → 干净天目录删除（B/C）、异物天整体保留（含
    keepme.txt 原样）、当天保留、计数 retained_files=6
  conf：默认值/合法覆盖/ENABLED=2、DIR 相对路径、MAX_GB=0、
    FLUSH_ROWS=0、FLUSH_SEC=坏值、未知键——全拒绝
```

构建零告警（-Wall -Wextra -Werror -std=c11 -O2）。

### 4.2 差分（灵魂项；~/aikernel-longterm/parity/vectors/parquet/parity-run.log）

```
== chains_basic        PASS  files=1  rows=1   writes=[2,1]  neg=DETECTED
== decisions_basic     PASS  files=2  rows=2   writes=[2,1,1] neg=DETECTED
== empty_batch         PASS  files=0  rows=0   writes=[0,0,0] neg=skipped*
== mixed_all           PASS  files=5  rows=7   writes=[2,1,1,1] neg=DETECTED
== telemetry_basic     PASS  files=8  rows=16  writes=[7,2]  neg=DETECTED
== telemetry_chunk65537 PASS files=4 rows=65543 writes=[65540] neg=DETECTED
== telemetry_crossday  PASS  files=3  rows=6   writes=[3,1]  neg=DETECTED
== telemetry_seqskip   PASS  files=7  rows=13  writes=[2,1]  neg=DETECTED
RESULT: ALL PASS
* empty_batch 无数据文件，负向由有数据场景覆盖（7/7 检出）
```

覆盖面：三 schema ×（schema 列名序/类型/nullable + 全列逐值 + 行数）；
乱序输入稳定排序；同 ts 不同序；非 UTF-8 payload；空 payload；未知类别
（cat20 → `cat20_0000.parquet`）；二次调用序号旋转；**65537 行跨 REF 真实
65536 分块边界**（两侧各产 process_0000=65536 行 + process_0001=1 行）；
跨 UTC 午夜同批全落最小 ts 日 + 次日批新目录；**序号跳场景种子为 pyarrow
写的文件**（C 侧 index 重建必须读 pyarrow footer 统计——实证可读）；
decisions/chains 同日同名覆盖（整文件替换，行数递减双侧一致）；空批
零文件零目录；write_* 返回值逐条相等。

负向（每场景）：复制 C 侧数据文件 → 翻转 timestamp_ns 列数据页 1 字节 →
pyarrow 读回 100% 抛 OSError（解码失败）——篡改必被检出。

### 4.3 run_all

```
SUMMARY: pass=58 fail=1
FAILED: audit_capabilities --check   （W75 read coverage，K3 在册基线）
```
**归属证明**：移除 T8 全部痕迹（新文件 mv 走 + tracked 文件 git
checkout）后干净树跑 run_all：**逐字相同**（58/59、唯一失败
audit_capabilities、同缺项）——与 K3c/K3d 报告基线一致；恢复 T8 改动复跑
58/59 相同。附注：本轮第一次跑 run_all 曾出现一次性 mbedtls 静态库链接
失败（BUILD FAILED），干净树与复跑均不可复现，判定为环境瞬态（未持 flock
时与我自己的 aistreamd 构建竞争），与 T8 改动无关——两次对照在案。

### 4.4 e2e（L1 独立实例；真流/mock 逐路标注）

环境：aistreamd 独立 conf（pid/stats/lock=/tmp/t8-e2e/*，SME=自起 aikd
127.0.0.1:8010 独立数据目录，AI_MOCK_PROTO=2，PARQUET_ENABLED=1，
FLUSH 2s/8rows，PARQUET_DIR=/tmp/t8-e2e/data-b）；root（CN_PROC）。

| 检查 | 结果 |
|---|---|
| 注入（proc comm×3 真流 / net add+del 真流 / event policy×3 mock 通道） | 152 事件 → parquet.fed=152 |
| pyarrow 读回 schema | 列名序/类型逐项 == REF（int64/int32/int32/int16/int8×3/int16/binary） |
| comm t8bmark1..3 | 3/3 命中且 pid 列 >0（proc 主体 pid 落列实证） |
| net t8bnet0 | net(cat=4) 3 行 + uevent(cat=16) 命中，无其它流误挂 |
| policy decision_id=7000x | 3/3，category=18、event_type=0（哨兵） |
| 布局 | telemetry/2026-11-06/（UTC 当天）+ index.parquet；index rows=26 == 数据文件数 26 |
| 计数闭环 | fed=152=rows_written；files=26；flushes=18；errors=0 |
| 优雅退出 | SIGTERM → graceful shutdown → bye；退出前缓冲 flush 落盘 |
| **A 侧（PARQUET_ENABLED=0，默认关）** | 同法注入同标记 → **data 目录不存在**（零文件零目录零分配）；parquet.* 计数全 0 |

### 4.5 压缩率（真压缩实测——无字面量块降级，无需豁免标注）

e2e 真事件数据（aistreamd 归一化行，模板重复度高）：
列数据（含页头口径）uncompressed=17748 → compressed=10993，**0.619**；
process 模板行文件 0.584。单测另断言：全零数据 <1/8、重复文本 <1/3、
随机数据膨胀 ≤ canonical 上界（格式合法）。

## 5. 有意差异清单（相对 REF=pyarrow 产出；逐值读回等价）

1. **created_by**：`aistreamd as_parquet 1.0 (T8 writer-only)`（不冒充
   parquet-cpp）。
2. **编码**：REF 默认 dictionary+PLAIN 混合；C 全 PLAIN（规格指定；读回
   值等价，差分按值不按字节）。
3. **index.parquet 行序**：C=路径字典序（确定性）；REF=glob/readdir 序
   （文件系统序，非稳定）。差分按 file 列排序归一。
4. **分页**：C 每列单数据页；REF 大列按 ~1MB 拆多页（读回值等价）。
5. **total_*_size 口径**：C 含页头长度；pyarrow 不校验（读回不受影响）。
6. **statistics 细节**：distinct_count 等可选字段缺省（读回值等价）。
7. **REF 文档-代码不符的两处按代码**：chains 实际落 `decisions/<日>/`
   子目录（任务书写的 `decisions/chains_*.parquet` 沿袭了 REF 头注释的
   错误表述）；日期边界 UTC（任务书写"本地时区（同 REF）"，REF 代码实为
   UTC——差分硬口径以代码为准）。
8. **离谱 ts 防御**：负/超 1e18 的 ts 钳到 btime（REF 对此直接
   OverflowError 崩溃）；向量不覆盖该输入。
9. **index 重建 footer 失败的文件**：C 计数上报（as_pq_update_index 的
   *skipped，单测断言=1）+ journal 可见；REF 静默跳过——C 更诚实的超集。

## 6. 新发现问题（只登记，不顺手修）

1. **aikd_lib.py:11 的 schema 文档引用挂空**：注释称"见 README.md"，该
   文件在 aikd/ 与 git 全历史均不存在——schema 唯一载体是 aikd_lib.py
   自身。禁改区，登记。
2. **T8-PREP 的"aikd_lib 不解析 Parquet"只对一半**：_next_seq 只 glob ✓，
   但 _update_index（aikd_lib.py:354）用 pq.read_table 读全文件取统计——
   C 化必须有 footer 读取（本轮已实现 FileMetaData 统计子集）。
3. **REF write_chains 代码与自身头注释不符**（§5.7）——上游文档债。
4. **run_all 首跑 mbedtls 一次性链接失败**（§4.3）——环境瞬态已归档；
   若收口轮复现，查 third_party 产物与 flock 纪律。
5. **pyarrow 25 footer 含新字段**：Statistics f7/f8（is_*_value_exact）、
   ColumnMetaData f16（SizeStatistics）——已按 thrift 前向兼容跳过；老版
   parquet-cpp 产物同理可读（未知字段跳过）。

## 7. 遗留（按优先级）

1. **出厂默认开**：PARQUET_ENABLED 出厂默认 0（任务书本轮保守）；开成
   默认留收口轮 ISO 拍板（factory conf 已就位，改一行）。
2. **aistreamd 侧 decisions/chains 数据源**：守护只喂 telemetry 行（事件
   流无 /proc/ai/decisions 全字段；L1 无 AIKernel 内核面）。writer 能力
   已由差分覆盖（decisions/chains 三向量全绿）；接内核决策源需 qemu/工厂
   内核轮（/proc/ai/decisions 轮询或 NETLINK_AI 扩展，I 轨另立）。
3. **每次 flush 一文件**：REF 语义（write_telemetry 不追加旧文件）决定
   低流量时段小文件多（e2e 26 文件/152 行）。ISO 默认 30s/128 行节流下
   ~2.9k 文件/天/类上限，PARQUET_MAX_GB=2 约束总量；合并写需读回路径
   （超出 writer-only 规格），留待需要时立项。
4. **pq_dump/向量格式无版本号**：字段数自检断言已加（gen_vectors.py），
   若未来扩列需同步两侧（pq_dump.c + run_parity.py 头注释有对齐警示）。
5. **SIGHUP 不热更 parquet 键**（与路径类键同策略，journal 已含初值）。

## 8. 主会话复核命令表（亲跑）

```
# 0) 仓库状态（应只见 §1 文件 + 构建产物）
cd ~/aikernel-repo-alpha11 && git status --porcelain | sort

# 1) 构建 + 单测（8/8）
cd agent/ai/aistreamd && flock /tmp/aik-build.lock make test

# 2) 差分（8 向量 ALL PASS + 负向 7/7 检出；含 pyarrow 25.0.1）
cd ~/aikernel-longterm/parity/vectors/parquet && python3 run_parity.py

# 3) 单向量细看（可选）
python3 run_parity.py --case telemetry_seqskip

# 4) e2e v2 复跑（五档分布轮 + 脏重跑检测轮；独立 8010/独立目录，
#    sudo 清场+唯一 id+manifest 强对账；不碰 soak24）
bash /tmp/t8-e2e-upload/e2e.sh all
# 单轮：E=/tmp/t8-e2e-x COMM_N=3 POLICY_N=3 DIRTY=0 bash .../e2e.sh one
# （v2 存档于 ~/aikernel-longterm/parity/vectors/parquet/e2e/，
#  全轮日志 e2e/e2e-all-v2.log；事故现场原件 /tmp/t8-e2e 未动）

# 5) run_all（58/59；audit 失败=K3 在册基线，干净树对照见 §4.3）
cd ~/aikernel-repo-alpha11/agent/ai && flock /tmp/aik-build.lock \
  timeout -k 3 900 bash tests/run_all.sh

# 6) pyarrow 读回任意 C 产物抽查
python3 -c "import pyarrow.parquet as pq,sys; t=pq.read_table(sys.argv[1]); print(t.schema); print(t.to_pydict())" \
  /tmp/t8-e2e/data-b/telemetry/2026-11-06/process_0000.parquet
```

## 9. 与任务书验收口径对照

| 验收项 | 结果 |
|---|---|
| pyarrow 读回即验收（方案 A） | ✓ 差分 8/8 逐值 + e2e 读回对账 |
| 三 schema 逐字段对齐（含 index.parquet） | ✓ tel 9/dec 23/idx 6 列，类型/序/nullable 全等 |
| REF 布局逐字节对齐（glob 序号/UTC 日界/覆盖语义/65536 分块） | ✓ 含 65537 边界向量与 pyarrow 种子的序号跳向量 |
| snappy 真压缩（非字面量降级） | ✓ hash 匹配，实测 0.584-0.619；官方 google testdata 未内嵌（以 pyarrow 互操作+往返电池+压缩率断言代偿，如实标注） |
| 负向：篡改必检出 | ✓ 7/7 |
| PARQUET_ENABLED=0 零影响 | ✓ e2e A 侧零目录零文件；单测 disabled 计数全 0 |
| 单测 7 套 + run_all ≥58/59 | ✓ 8/8 + 58/59（归属对照在案） |
| 不 commit / 不越界 / 不碰 soak | ✓ |

---

## 10. 打回补丁（2026-11-06 主会话亲验：policy 行跨文件"重复"）

> 主会话复跑 e2e 打回：ai_0000(3 行=70000/1/2) + ai_0001(2 行=70000/1) +
> ai_0002(1 行=70002) = 6 行对应 3 事件。以下为根因/修复/证据；全部 L1 实证。

### 10.1 根因（证据链闭合；**不是 sink 缓冲残留重写，产物写链无此 bug**）

四条独立证据排除 sink 重复写：
1. **时间戳不同**：ai_0001/0002 各行 timestamp_ns 与 ai_0000 对应行**不同**
   ——缓冲残留重写必携带原 ts（行是 feed 时从事件复制的）；
2. **ts→墙钟与 mtime 逐毫秒吻合**：ai_0000 = 10:15:43.650（=T8 首轮
   e2e），ai_0001/0002 = 10:22:23.47 起（=复跑轮），两轮相隔 399.8s
   ——文件由**两个守护生命周期分两轮**写入；
3. **复跑轮自身账目自洽**：as-b.log 单次 starting banner，
   event.received=3/written=3，graceful bye；stats fed=143==
   rows_written=143 且其中 ai 行恰 3（=ai_0001+ai_0002）；
4. **无幸存进程**：现场 ps 仅 soak24（二进制在 ~/aik-k3/soak24/bin/，
   与 /tmp/t8-e2e 无关）。

真根因链（e2e 方法学缺陷，两因叠加）：
- **因 1（清场静默失效）**：e2e 守护以 root 运行 → PARQUET_DIR 树为
  **root 属主**（实测 `drwxr-xr-x root root .../data-b/telemetry`）；
  e2e.sh v1 的 `rm -rf $E` 以 jack 执行 → **权限不够删不掉**
  （实测 `rm: 无法删除 ... 权限不够`，目录幸存）——复跑"清场"失效，
  首轮 ai_0000 留在原地；
- **因 2（id 碰撞）**：v1 inject() 硬编码 decision_id 基数 **70000** →
  复跑注入同样的 70000-70002，next_seq 排在幸存的 0000 后 → 0001/0002。
- **漏网原因**：readback v1 只查存在性不查总数/多重性（主会话判断正确）。
- 2+1 拆分形态 = 复跑轮 3 个 policy 事件跨过一次 8 行 flush 阈值
  （REF 语义：每次 flush 一文件，序号旋转），非重复写。
- 首轮 152 行不触发：全新目录首次运行，无旧文件可幸存、无第二轮注入。

### 10.2 修复

| 面 | 修复 |
|---|---|
| e2e.sh v2 | ① `sudo -n rm -rf` + **删除断言**（残留即 PREP-FAIL 大声报错——把"清场成功"从假设变成检查）；② 每轮唯一 run tag：decision_id 基数/comm 标记/net 设备名轮内唯一（撞 id 物理不可能）；③ manifest（base/mark/count）；④ stop 真退出验证（kill -0 轮询，失败 STOP-FAIL）；⑤ DIRTY=1 检测证明轮 |
| e2e_readback.py v2 | 总数/多重性强校验：policy decision_id **集合精确相等且每个恰一次**（多/少/重复任一 FAIL 并打印明细）；comm 标记每个恰一次（**词边界匹配**——v2 首版子串匹配让 mk1 命中 mk10-19，前缀碰撞假阳性 11/7 行形态与 CN 逐项吻合，已修，与事故 id 碰撞同构的教训）；总行数==fed（丢行/重写行必失配）；index==文件数；schema/日目录不变 |
| as_pq_sink.c | 防御性加固：close() 末尾置 `enabled=0`（幂等；close 后误 feed/flush 零操作）。守护行为不变（close 仅退出路径调用一次） |
| test_parquet.c | 新冻结用例（test_sink 内）：空 flush 连打三次零操作（无新文件、flushes/rows/files 计数不动）；5+3 行两批 + close drain **恰 8 行 2 文件**（drain 文件恰 3 行=后批，证明 stale buffer 从不重写）；close 后 feed+flush 不再落盘 |

产物写链（as_parquet/as_pq_sink 的 flush 路径）**零改动需求**——经上述
证据与确定性单测复核无重复写缺陷；唯一产物级改动是 close 幂等加固。

### 10.3 回归证据（打回后全量重跑，L1 实跑）

- 单测 `make test`：**8/8 PASS**（含新边界用例）；
- 差分：**8/8 ALL PASS**（复跑，parity-run.log 刷新）；
- e2e v2 五档分布轮全绿（每轮独立目录+唯一 id+强对账）：

| 轮 | 配置 | fed==rows_written==读回行数 | 文件数 | 判定 |
|---|---|---|---|---|
| r0 极低 | proc/taskstats 关，3 policy+net | 12==12==12 | 7 | ALL OK |
| r1 | 3 comm+3 policy+net | 126==126==126 | 23 | ALL OK |
| r2 | 45 comm+5 policy | 292==292==292 | 44 | ALL OK |
| r3 | 55 comm+5 policy | 333==333==333 | 49 | ALL OK |
| r4 高 | 120 comm+20 policy | 600==600==600 | 81 | ALL OK |
| r5 脏重跑 | 同守护同目录同 id 故意二注 | 读回>fed | — | **检出=PASS** |

  每轮 policy decision_id 集合精确、comm 标记恰一次、index==文件数。
- run_all：58/59（audit 基线不变，§4.3 归属证明仍有效）。

### 10.4 归因修正声明（诚实红线）

首轮报告中 e2e.sh 的 `rm -rf` 被当作有效清场（隐含假设）——root 属主
树使其实效，本轮把该假设升级为断言（PREP-FAIL）。主会话提出的
"flush 后缓冲未清干净"假设被四条证据否定；真实缺陷在 e2e 工具链
（清场失效 + id 碰撞 + 对账不严），已全部修复并用检测证明轮回归。

