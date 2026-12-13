> 归档说明（2026-12-13，R04 / 合并对照表 include-topology 行 / §20 总则 3）：本件是 2026-11 的 `agent/ai` include 拓扑侦察稿，自工作区 `docs/architecture/engineering/` 归档进仓（落点 docs/archive/architecture/）。进仓前按 G4 清地址：家目录前缀 `~/` 一处改泛称（机械替换，逐行 diff 留证于交付目录 `diff-include-topology.txt`）；手册链接改指 standards 新址；行尾按 G3-D1 入库为 LF。其 §4.1 四条仍成立约定已核后补进 [docs/standards/source-tree-handbook.md](../../standards/source-tree-handbook.md) §5a。工作区原件保留原位，登记待工作区清理。归档件随归档索引登记（单 F）。

> **2026-11-30 状态**：本文记录 2026-11 的 `agent/ai` include 拓扑设计，作为历史分析保留。实际归属已按 [工程文件树手册](../../standards/source-tree-handbook.md) 迁到 `user/ai-runtime/`、`user/shared/include/` 与 `third_party/`；迁移后拓扑验证见该手册与当天台账。

# INCLUDE-TOPO-DESIGN — agent/ai include 拓扑正典化方案

> 棒 1–3 于 2026-11-10 落地（`b3c2683`、`385cc0f`、`8e53959`）。
> 2026-11-25 核对：旧 C4 功能去重归任务书 ENG-12，内核/用户态同名头的 ABI 核查
> 归 ENG-04(i)。仓根构建与无预建 mbedTLS 的引导由 ENG-06 管理。下文模块矩阵保留
> `e082a11` 的调查口径，施工前按当前 include、调用者及构建目标复查。

> 生成：2026-11-09，REVIEW3 侦察智能体（纯只读侦察，零改动）。
> 基线：L1 工作树 `aikernel-repo-alpha11` @ `e082a11`（wave2 收口后），工作区 clean。（2026-12-13 归档时按 G4 去家目录前缀）
> 扫描范围：`agent/ai/**`（剔除 `third_party/`、`third_party_ui/`、`build/`），
> 全部 18 个 Makefile + 约 350 个 .c / 130 个 .h 的 `#include "…"` 关系。
> 所有 file:line 均在 L1 实地核实（本机不复述记忆）。

## 0. 一页结论

1. **同名头零重复**：全树无两个同名 .h（basename 去重扫描 0 命中）——问题不在「同
   名双份」，在**三种路径形态并存 + 跨模块偷引私有头（约 30 处产品代码引用点）+
   功能性近重复（HTTP 客户端 3 套 / HTTP 服务端 4 套 / JSON 4 栈）**。
2. **两套构建体系并行**：守护族（T2–T8+occ 产物）已按「`-I../include` + 模块私有
   头留本目录」干净约定走；legacy 树（`ai`/`aikernel-shell` 双入口 = shell/
   runtime/cloud/local/memory/tools/policy）靠顶层 Makefile 平铺多目录 `-I`
   （含 `-I.` 逃生舱，Makefile:193 注释明文认可跨目录引私有头）。
3. **正典化建议三棒**（形态归一 → 事实公共头提升 → legacy 树收编），
   估 4–5 个工作日；产物二进制 md5 前后一致作强回归门。
   功能性去重（http/json 归一）超出 include 正典化，建议单独立项（棒 4，另计）。

---

## 1. 现状：模块清单与构建面

### 1.1 模块盘点（agent/ai/ 下，c/h 计数含子目录递归，loc 剔 tests/）

| 模块 | .c | .h | loc(剔tests) | 角色与构建归属 |
|---|---|---|---|---|
| occ (+occ_tui) | 67 | 29 | 24,416 | opencode C 重实现；自有 Makefile（-I 五源 + 特例规则） |
| aistreamd | 27 | 14 | 9,542 | 六路事件流守护（K3c/T8/I-10/SENSE）；自有 Makefile |
| apic | 9 | 1 | 5,428 | 8761 API 守护；自有 Makefile |
| autocondense | 18 | 2 | 14,960 | 压缩守护（T5/T9d）；自有 Makefile |
| shell (+commands) | 30 | 5 | 17,000 | legacy 双入口主体；顶层 Makefile |
| tools | 17 | 16 | 52,567 | 236 工具实现；顶层 Makefile（tests 单列时 65 文件属 tests/） |
| runtime | 12 | 4 | 6,050 | 通信/路由/netlink 客户端/六流订阅器；顶层 Makefile |
| local | 6 | 4 | 4,772 | 本地 provider + local_http 客户端 + offline_intent；顶层 |
| cloud | 3 | 1 | 2,095 | 云 provider + TLS http 客户端；顶层 |
| memory | 4 | 4 | 4,623 | sme_client 共享客户端 + 嵌入哈希；顶层 |
| policy | 2 | 2 | 4,979 | lease/用户策略；顶层 |
| config | 1 | 1 | 1,149 | Kconfig 镜像；顶层 |
| provider | 1 | 0 | 110 | provider 注册薄层；顶层 |
| trace / i18n / core | 1/1/1 | 0/0/0 | 1,731/1,573/78 | trace、多语言、CONFIG_AIKERNEL_AGENT 内核模块 |
| engine | 6 | 0 | 7,218 | SME engine；守护族 Makefile |
| store | 14 | 0 | 4,663 | 存储层；守护族 Makefile（vendored sqlite3） |
| retrieval | 11 | 0 | 3,417 | 检索层；守护族 |
| space / smeconfig / smehttp | 5/4/7 | 1/2/0 | 3,310/3,130/6,515 | 空间/配置中心/SME HTTP；守护族 |
| desktop | 13 | 0 | 10,696 | 桌面后端（头全数导出 include/desktop/）；守护族 |
| tlsgw | 5 | 0 | 2,461 | TLS 网关；守护族 |
| tests | 65 | 2 | 30,428 | 集成台架（run_all 59 套）；自有 Makefile |
| aikd / api | 0 | 0 | — | **仍是 Python**（aikd_lib.py 460 行；aikd/Makefile 仅 py_compile+install） |
| include | 0 | 53 | 6,379 | 公共头树（13 个顶层 ai_*.h + 12 个模块子目录） |

### 1.2 include/ 公共树现状（53 头）

- 顶层 13 个：`ai_types/ai_json_util/ai_config/ai_provider/ai_stream/ai_chat/
  ai_commands/ai_shell/ai_lang/ai_runtime/ai_shell/ai_toolname_map/ai_trace/ai_ui`。
- 模块子目录 12 个：`apic/ autocondense/ desktop/ engine/ memory/(仅 embed_hash.h)
  retrieval/ smeconfig/ smehttp/ space/ store/ tlsgw/`。
- **事实缺口**：`memory/` 只导出了 embed_hash.h，而 memory 真正被全树共享的
  `sme_client.h` 留在模块私有；`local/ cloud/http/ policy/ tools/ runtime/netlink/
  aistreamd/` 完全无公共位（详见 §3 越界清单）。

### 1.3 -I 形态盘点（18 个 Makefile 全量核实）

| Makefile | -I 集合 | 形态判定 |
|---|---|---|
| **顶层 agent/ai/Makefile** | `-Iinclude -I. -Icloud -Iruntime -Imbedtls`（:194-198）+ `-Ilinenoise`（:276） | **`-I.`（SRC_DIR）是全树逃生舱**：任何 `<模块>/<私有头>` 都可被引。:193 注释明文：「允许 backend 等跨目录包含内部头（如 local/local_chat.h）」——越界是**被认可的现状** |
| aistreamd:26 | `-I. -I.. -I../include -I../runtime -I../local` | 3 个逃生舱（`-I..`+runtime+local），对应 as_sme/as_streams 越界 |
| occ:33,42,52,186,198,202,214 | `-Iocc_llm -Iocc_tools -I. -I.. -I../include -Itests` + http 特例 `-I.. -I../cloud -Imbedtls` + 逐规则 `-I../local`(:186) `-I../aistreamd`(:198,202) `-Iocc_tui` | `-I..` 逃生舱 + 两条显式跨模块规则（occ_telemetry 编 aistreamd 源、occ_ac 用 local_http，T9D/T9d 有意为之并留注释） |
| desktop:21,29 | `-I../include -I../cloud`（http 构建再加 `-I..`） | 半净 |
| apic / autocondense / engine / retrieval / smeconfig / smehttp / space / store / tlsgw / occ_tui:18 | 仅 `-I../include`（occ_tui 仅 `-I.`；store 另 `-I$(SQLITE_DIR)` vendored） | **正典形态**（守护族约定） |
| tests/ | 逐目标 `-I.. -I../runtime -I../shell/commands -I../local -I../cloud -I../shell` 且**直接编他模块源码**（`../shell/repl_paste.c` :219、`../trace/ai_trace.c` :300、`../runtime/ai_types.c` :230、`../tools/net_chain.c` :386） | 台架豁免（可接受，建议保持） |

**绝对/相对**：全部为树内相对 -I，未发现绝对路径；vendored（mbedtls/sqlite3/linenoise）以
`third_party*/` 相对路径单列，形态健康。

---

## 2. 模块 × 依赖矩阵（产品代码，tests 计数单列）

解析规则：quote-include 先在引文件目录、后按 -I 顺序；`P:` = include/ 公共树，
`→` = 跨模块私有头（越界/事实共享），`rel` = `../` 相对形态。

| 模块 ↓ 依赖 | 公共树 P: 使用 | 自有私有头 | 跨模块私有（产品代码点数） |
|---|---|---|---|
| aistreamd | ai_types.h | as_*.h ×14 | →memory/sme_client.h（as_sme.c:12）；→runtime/netlink/ai_netlink_client.h（as_streams.c:33） |
| apic | apic/api.h、desktop/dtcore.h、desktop/dtjson.h | apiredact.h | 无 |
| autocondense | autocondense/ ×10、store/store_json.h | ac_vec.h、acmcp_data.h | 无 |
| cloud | ai_config/provider/stream/toolname_map | http/http_client.h（自有，事实共享） | 无 |
| config | ai_config.h | — | 无 |
| desktop | desktop/ ×9、（http 构建引 http/http_client.h ×2） | 无（头全导出） | →cloud/http/http_client.h（经 -I../cloud，2 点） |
| engine | engine.h、memory/retrieval/space/store/smeconfig（**三种形态**） | 无 | 无（纯 rel/-I 形态问题） |
| i18n | ai_lang.h | — | 无 |
| local | ai_chat/config/json_util/provider/runtime/stream/types | local_chat/local_http/ollama_native/offline_intent（事实共享） | 无（自己是被越界方） |
| memory | ai_json_util、ai_types | blake2b、unicode、unicode_lower_table | →local/local_http.h（sme_client.c:27）；rel 形态引自家导出头 `../include/memory/embed_hash.h` ×2 |
| occ | store/store_json.h ×16、cloud/http/http_client.h ×2 | occ_core/occ_llm/occ_tools/occ_tui（**三种形态并存**） | →local/local_http.h（occ_core/occ_ac.c:18）；→memory/sme_client.h（occ_core/occ_sme.c:16）；→aistreamd/as_parquet.h（occ_core/occ_telemetry.c:9 + occ/tests/test_telemetry.c:26） |
| policy | ai_json_util/lang/trace | ai_lease.h、ai_user_policy.h（事实共享） | →tools/tool_registry.h（1 点） |
| provider | ai_provider.h | — | 无 |
| retrieval | retrieval/ ×5、memory/embed_hash、space、store ×7 | 无 | →memory/unicode.h（text.c:13，rel `../memory/` 形态 + tests/test_embed_hash.c:15 `../../memory/`） |
| runtime | ai_* ×10 | netlink/（ai_netlink_client.h、ai_streams.h）、communication/、backend | →local/local_chat.h+ollama_native.h（communication/backend/local_backend.c:23-24）；→local/local_http.h（ai_route.c:52）；→cloud/http/http_client.h ×1 |
| sandbox | （经 runtime） | — | 无独立头 |
| shell | ai_commands ×19、ai_shell ×20、ai_lang ×17、ai_json_util ×10、ai_config ×10、ai_ui ×6、ai_types/runtime/trace/chat | ask_clarify/ask_compact/ask_context/model_lifecycle/repl_paste | →local/local_chat.h（cmd_model.c:29、cmd_onboarding.c:39）、local/local_http.h（model_lifecycle.c:31、cmd_onboarding.c:40）、local/ollama_native.h（cmd_config.c:26）、local/offline_intent.h（cmd_ask.c:88）；→memory/sme_client.h（cmd_session.c:28、cmd_ask.c:78）；→runtime/netlink/ai_netlink_client.h（cmd_netlink.c:26、cmd_ask.c:77）；→policy/ai_lease.h+ai_user_policy.h（2-3 点）；→tools/executor.h+tool_registry.h（2 点）；→cloud/http/http_client.h（1 点） |
| smeconfig | smeconfig/ ×2（两种形态）、store/store_json.h | config_default.h、config_items_data.h | 无 |
| smehttp | smehttp/http.h ×6、seed.h ×2、engine.h、smeconfig/config_items.h ×3、store_json | 无 | 无 |
| space | space/ ×2、store ×3（两种形态） | space_internal.h | 无 |
| store | store/ ×7 + vendored sqlite3.h | 无 | 无 |
| tlsgw | tlsgw.h + mbedtls | 无 | 无 |
| tools | ai_*（经 include） | 16 个自有 .h（tool_registry/executor 事实共享） | →runtime/netlink/ai_netlink_client.h（sched_tools.c:47、net_range.c:37、executor.c:66）；→memory/sme_client.h（executor.c:80）；→local/local_http.h（executor.c:84） |
| trace | ai_trace.h | — | 无 |
| **tests/** | — | — | 上述全部方向 + 直接编 4 个他模块 .c（§1.3）——台架豁免 |

矩阵读法：**越界是单向收敛的**——被偷引方集中在 6 个头族（local/* 4 头、
memory/sme_client.h、runtime/netlink/ai_netlink_client.h、cloud/http/http_client.h、
policy/* 2 头、tools/* 2 头、aistreamd/as_parquet.h），偷引方 9 个模块约 30 个
产品代码引用点（tests 另 ~15 点）。

---

## 3. 重复 / 越界清单（file:line 实证）

### 3.1 同名头重复：**0**（全树 basename 去重 0 命中）

### 3.2 越界（跨模块私有头引用）产品代码全清单

**local/* 被跨模块引用（11 点）**：
- `tools/executor.c:84` local_http.h
- `shell/commands/cmd_model.c:29` local_chat.h；`cmd_config.c:26` ollama_native.h；`cmd_ask.c:88` offline_intent.h；`model_lifecycle.c:31` local_http.h；`cmd_onboarding.c:39-40` local_chat.h+local_http.h
- `memory/sme_client.c:27` local_http.h
- `occ/occ_core/occ_ac.c:18` local_http.h
- `runtime/communication/backend/local_backend.c:23-24` local_chat.h+ollama_native.h；`runtime/ai_route.c:52` local_http.h

**memory/sme_client.h 被跨模块引用（6 点）**：`tools/executor.c:80`、`shell/commands/cmd_session.c:28`、`cmd_ask.c:78`、`aistreamd/as_sme.c:12`、`local/offline_intent.c:43`、`occ/occ_core/occ_sme.c:16`

**runtime/netlink/ai_netlink_client.h 被跨模块引用（6 点）**：`tools/sched_tools.c:47`、`tools/net_range.c:37`、`tools/executor.c:66`、`shell/commands/cmd_netlink.c:26`、`cmd_ask.c:77`、`aistreamd/as_streams.c:33`

**aistreamd/as_parquet.h 被跨模块引用（2 点）**：`occ/occ_core/occ_telemetry.c:9`、`occ/tests/test_telemetry.c:26`（Makefile:198/202 显式规则，T9D §6 有意复用并留注释）

**memory/unicode.h 被 retrieval 引用（1 点，rel 越界形态）**：`retrieval/text.c:13` `#include "../memory/unicode.h"`（唯一用 `../` 穿模块边界的产品代码）

**policy/* 与 tools/* 互引（4 点）**：shell 引 `policy/ai_lease.h`/`ai_user_policy.h`（cmd_* 2-3 处）、`tools/executor.h`/`tool_registry.h`（2 处）；policy 引 `tools/tool_registry.h`（1 处）

**cloud/http/http_client.h 被跨模块引用（7 点）**：desktop ×2、occ ×2、runtime ×1、shell ×1（+ tests ×1）——TLS 客户端事实公共件但无公共位

### 3.3 路径形态不一致（同一头多形态引用）

| 头 | 形态数 | 实证 |
|---|---|---|
| engine.h 等守护族头 | **3** | `engine/engine.c:53-63` 用 `../include/…` rel 形态（Makefile 已给 `-I../include` 却不用）；`engine/tests/test_engine.c:37-41` 用 `../../include/…`；另有 2 处用 `engine/engine.h` 目录形态 |
| retrieval/space/store 头 | 2-3 | 同上模式（`../../include/` ×6 于 retrieval/tests） |
| occ_llm.h/occ_provider.h 等 occ 子目录头 | **3** | 裸名（-Iocc_llm，Makefile:33）、`occ_llm/occ_llm.h`（-I.）、`../occ_llm/occ_llm.h`（occ_core/tests 内 rel，×9） |
| smeconfig 头 | 2 | `smeconfig/config.h` vs `../include/smeconfig/config.h`；私有 `config_default.h` vs `../config_default.h` |
| tui_*.h | 2-3 | 裸名（occ_tui 内 -I.）、`occ_tui/tui_view.h`（occ 根 -I.）、`../tui_core.h`（occ_tui/tests rel）——**注意：不是双份文件**，13 个 tui 头全部只在 `occ/occ_tui/` 一处，形态差异是目录深度+/-I 叠加产物 |

### 3.4 功能性近重复（非同名，实现重复；include 正典化不直接消除，立项时须知）

| 类别 | 实现（行数实地核实） | 使用方 | 判定 |
|---|---|---|---|
| HTTP **客户端** ×3 | `cloud/http/http_client.c`（1,351，mbedtls TLS）；`local/local_http.c`（1,090，明文 HTTP）；`autocondense/acsme.c` 内嵌 POSIX socket HTTP/1.1 薄客户端（文件 1,281 行，acsme.c:249-441 connect/send/recv 自实现） | cloud 版=desktop/occ/runtime/shell；local 版=memory/sme_client 等 11 点；acsme 版=autocondense 自用 | autocondense 自包含是 T5 设计选择（守护零外部依赖）；归一属棒 4 |
| HTTP **服务端** ×4 | `smehttp/http.c`（1,112）、`desktop/dthttp.c`（636）、`apic/apihttp.c`（906）、`autocondense/acserv.c`（4,060，应用+服务一体） | 各自守护 | 四套各自带请求解析/路由；共享解析层属棒 4 |
| JSON ×4 | `runtime/ai_json_util.c`（645）、`desktop/dtjson.c`（566，apic 也用）、`store/store_json.c`（1,373，store/engine/retrieval/occ/smeconfig/space 用）、autocondense 内嵌 `aik_json_*`（acsme.c:101-1098 等） | 见左 | store_json 已是 C 侧事实基础库（公共头互引 21 处：include/desktop ×7、smeconfig ×2、space ×1 反向依赖它） |
| FNV-1a64 ×2 | `aistreamd/as_redact.c` 与 `apic/apiredact.c`（SENSE 脱敏两侧同公式） | 两守护 | **有意复制**（进程边界+同测试集交叉锁定，SENSE-REDACT-REPORT §1-2），保留 |
| SME 客户端 ×2 | `memory/sme_client.c`（1,534，架在 local_http 上，全树共享）vs `autocondense/acsme.c`（自建） | 前者 6 模块；后者 autocondense | 同 HTTP 客户端判定，棒 4 |

### 3.5 公共树反向耦合

include/ 公共头互引 `store/store_json.h` 共 21 处（include/desktop/dtcore.h 等 7 个、
smeconfig/config.h+config_items.h、space/space.h）——store_json 已是事实「基础库」，
正典化时应明确其 L0 地位而非当成普通模块头。

---

## 4. 正典化方案草案

### 4.1 目标形态（规则四条）

1. **唯一公共面 = `include/`**。quote-include 只允许两种形态：
   同目录裸名（模块私有）与 `<模块>/<名>.h`（公共树）。`../` 形态禁止
   （tests/ 台架豁免）。
2. **模块 Makefile -I 白名单**：`-I.` + `-I../include`；vendored 显式单列
   （`-I../third_party/sqlite3` 等）；其余 -I 一律入例外登记册（带消费者清单
   与撤销条件）。aistreamd/occ 的 `-I..`、`-I../runtime`、`-I../local`、
   `-I../aistreamd` 与顶层的 `-I. -Icloud -Iruntime` 全部撤销。
3. **跨模块引用一律走 include/**：要引未公开头 → 该棒内提升进 include/
   （纯移动+改引用，不改内容），或登记例外（现有 6 头族全部建议提升，
   仅 tests 直编他模块 .c 保留豁免）。
4. **事实分层显式化**：`ai_types/ai_json_util/store_json` 标为 L0 基础件；
   其余模块头 L1；公共头互引只允许向下（L1→L0）。

### 4.2 include/ 公共层扩展清单（棒 2 内容）

```
include/
  aistreamd/   ← 新：as_parquet.h、as_snappy.h（occ 编源消费，T9D 语义）
  cloud/http/  ← 新：http_client.h（5 模块 7 点）
  local/       ← 新：local_http.h、local_chat.h、ollama_native.h、offline_intent.h（11 点）
  memory/      ← 增：sme_client.h（6 点；embed_hash.h 已在）
  netlink/     ← 新：ai_netlink_client.h（6 点，自 runtime/netlink/ 迁）
  policy/      ← 新：ai_lease.h、ai_user_policy.h
  tools/       ← 新：tool_registry.h、executor.h
  （runtime/ai_streams.h 仅 aistreamd 消费 → 留私有不提升）
```

### 4.3 迁移分棒（每棒独立可收口、独立快照）

| 棒 | 内容 | 规模 | 门 |
|---|---|---|---|
| **棒 1 形态归一** | engine/retrieval/space/smeconfig/occ 内部多形态 → 单一 `模块/名.h` 形态；删冗余 -I；含 retrieval/text.c:13 的 rel 越界改 -I 形态（并顺手改为走公共位或暂记例外） | ~40-60 个 #include 行 | 全模块 `make test` + `run_all` 59/59 + **产物二进制 md5 前后逐位一致**（纯形态改动不改语义的最强证明） |
| **棒 2 事实公共头提升** | §4.2 十头入 include/；改 ~30 产品引用点 + ~15 tests 点；6 个 Makefile 撤逃生舱（aistreamd:26、occ:33/186/198/202、顶层:194-198 的 -Icloud/-Iruntime/-I. 视棒 3 分批撤） | ~50 文件轻改 | 棒 1 门 + aistreamd 10 套/apic 2 套/occ 18+12 套/ac 6 套/store 系列单测 + occ 差分 62/62 + T8 parquet parity + aikapi 重放门 |
| **棒 3 legacy 树收编** | 顶层 `-I$(SRC_DIR)` 语义废除；local/cloud/policy/tools 公开头入 include/；ai + aikernel-shell 双入口 + 236 工具 + tests/ 全链重建；顶层 Makefile -I 收敛为 include+mbedtls+linenoise | 最大回归面（shell/runtime/tools 全量） | 棒 2 门 + `audit_capabilities --check`（236 工具三方一致）+ t9e refresh/qsmoke 构建门 + 出厂 gate 13 项 + 二进制 md5 一致 |
| **棒 4（可选，独立立项）** | 功能去重：HTTP 客户端 3→2（autocondense 保持自包含或归一）、JSON 4 栈评估收敛到 store_json+dtjson、HTTP 服务端共享解析层 | 2-3 周 | 行为差分（HTTP 向量重录），非本设计范围 |

### 4.4 风险与对策

| 风险 | 对策 |
|---|---|
| 漏改 -I / 漏改引用 → 编译红 | 编译期错误是**安全失败**（-Werror 门必炸）；棒序保证每棒全绿才收口 |
| 新增 include/ 子目录造成同名遮蔽 | 现状同名 0（§3.1）；棒 2 落地后复扫 basename 去重作固定门 |
| 顶层双入口（ai/aikernel-shell）+ 236 工具回归面大 | 棒 3 单独成棒、放最后；qsmoke/t9e refresh 出厂门全跑 |
| tests/ 直编他模块 .c 的路径假设 | 台架豁免明文入规则 1；棒 1-2 不碰 tests/Makefile 逐目标 -I |
| 差分向量/parity 资产 | 重放的是 HTTP/CLI 行为不引用源码路径，零影响（I10IMPL/SENSE 报告先例：重放门在棒 2 复跑确认） |
| git 历史/快照膨胀 | 一棒一快照（既有惯例）；头文件纯移动用 `git mv` 保 rename 追踪 |

### 4.5 工作量估计

- 棒 1：0.5 天（形态机械替换 + 门）
- 棒 2：1 天（10 头移动 + ~65 引用点 + 6 Makefile + 全门）
- 棒 3：2-3 天（含出厂门与 ISO 构建验证）
- **合计 ≈ 4-5 个工作日单智能体**；棒 4 另计（2-3 周，独立立项）。
- 前置：本设计经主会话审定 + 例外登记册建册（tests 豁免、aikd/api Python 岛、
  autocondense 自包含边界）。

## 5. 诚实边界

1. 未做编译级依赖图（compile_commands.json 级）——矩阵由 quote-include 静态
   解析 + -I 清单推演得出；`<>` 系统头未入矩阵（与拓扑无关）。
2. occ 三形态中「裸名 vs 目录名」哪些文件在用，未逐文件列全（聚合计数在案，
   点名证据已抽 9 处 rel 形态）；棒 1 执行时以 `grep -rn` 现场清单为准。
3. build/、factory/、docs/ 下的脚本未扫（非 C include 面）；aikd/api 为 Python
   岛无 include 面，正典化对其无操作。
4. 「功能性近重复」的行数是文件级 wc，未逐函数 diff 相似度（棒 4 立项前需做）。
