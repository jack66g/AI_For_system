# SENSE-REDACT-DESIGN — SENSE 遥测脱敏设计（多用户前提）

> 登记簿条目：「SENSE 遥测脱敏（多用户前）」（TASK-BOOK §12 下一波①）。
> 侦察基线：repo `4313b8b` + I-10 工作区改动（叠加其上，零 commit）。
> 文件集：`user/services/event-stream/**`、`user/services/api/**`（独占）；aikd/occ/
> autocondense/factory/内核面禁改（只读或移交）。

> **2026-11-25 口径，17.12 及更早的历史快照**。17.11.1 与 17.12 候选分别按其出厂证据核对两侧 `soft`；17.13 系列的两侧状态以 ENG-03 的装机证据为准。
> 141 留作 `off` 口径长跑，跨机归档单独标注版本、采样区间和脱敏口径。
> `6175dbb` 中 `AIKernel/senses/ai_netlink.c` 的 SENSE 读路检查
> `netlink_net_capable(..., CAP_SYS_ADMIN)`。权限闸、内核载荷级脱敏和用户态两侧策略分开记账。

## 0. 一页结论

1. **敏感面侦察结论**：SENSE 遥测有两处用户态出口——①apic `/sense`
   HTTP 端点（9 个 what，直读 /proc/ai/* 全文出 JSON）；②aistreamd
   事件管道（六路流 → SME 记忆 + T8 parquet **落盘持久化**）。两处
   字段清单全表见 §2。内核侧 payload「全量原始零脱敏」（ai_proc_payload.h
   原文），进程名/路径/argv+env/网络地址/tty 内容均有落面。
2. **选型：两道防线**（不是二选一）——aistreamd 产生侧管**落盘前**
   （at-rest：写进 SME/parquet 就追不回来），apic 暴露侧管**出网前**
   （in-flight：HTTP 边界最后一道闸，且它直读内核 procfs，是 aistreamd
   覆盖不到的路径）。**一张权威策略表**（本文 §3）驱动两侧同语义实现。
3. **五档策略引擎**：透传 pass / 哈希 hash / 截断 trunc / 掩码 mask /
   丢弃 drop（drop=键保留值置 `-`，**不静默吞字段**）。开关三态
   `SENSE_REDACT=off|soft|strict` + 可选盐 `SENSE_REDACT_SALT`。
4. **出厂默认建议：off**（=单用户现状零字节变化），理由 §5；多用户
   形态落地时翻 soft（推荐）/strict（多租户/不可信消费方）。
5. 残余缺口（文件集外，§7 登记）：内核 /proc/ai 原始文件本机 root 直读、
   aikd 轮询落 Parquet（禁改只读）、NETLINK SENSE 原始通道——本轮
   不动，登记移交。

## 1. 侦察：SENSE 流的完整数据面（谁产生、谁暴露、谁消费）

```
内核遥测 ring（AIKernel/core/ai_telemetry.c，18 类/101 子类，
  record = ts/pid/tgid/cpu/cat/ev/sev/data[≤4096B 原始 payload]）
  ├─ /proc/ai/telemetry（human 行：ts pid tgid cpu cat ev sev len data=<前16B hex>）
  ├─ /proc/ai/{status,latency,hitrate,sched/stats,vfs/stats,control,chains,decisions}
  │     ↑ apic /sense（apiv2.c:595-711，SENSE_WHAT 9 项，token 闸后全文出 JSON）
  │     ↑ aikd（Python 轮询落 Parquet——禁改，只读消费方）
  └─ NETLINK SENSE(16)（工具层按需，现行源码检查 CAP_SYS_ADMIN）
用户态独立流（不经内核遥测 ring）：
  aistreamd 六路 socket（EVENT/proc(CN_PROC)/RTNL/uevent/nflog/taskstats）
  → as_event 规范化一行（k=v，冻结格式）→ 去重 → 配额
  → SME POST /memories（localhost:8000 记忆库）
  → T8 parquet（data 列=行全文，「零脱敏」为已文档契约）
```

关键事实（逐条核实过的出处）：
- 内核 payload 结构 `AIKernel/core/ai_proc_payload.h`（420 行）：
  `tty_input`（**终端输入完整内容**）、`exec_command`（**argv 全量 +
  envp 采样**）、`shell_command`（cmdline+cwd）、`script_exec`
  （脚本路径+前 256B 内容）、`process_exec.full_path[256]`、各
  `comm[TASK_COMM_LEN]`、`cgroup_path[256]`、`fd_details`（fd:type:path）、
  `cred_change`（uid/gid/euid/egid 全迁移）、`focus.window_title`——
  头注释原文「全量原始零脱敏」。
- /proc/ai/telemetry human 行（ai_procfs.c:337-358）：`data=` 只显
  **前 16 字节 hex**——但 payload 前 16B 恰是 `tty_name`/`device`/
  `comm` 等字符串字段起始区，**进程名/设备名直接可读**；`pid/tgid`
  明文。
- /proc/ai/status（ai_procfs.c:57-84）：`model_path: <绝对路径>`（含
  用户名/home 目录）、`models: name=<模型文件名>`。
- /proc/ai/{chains,decisions}（ai_procfs.c:143-161，0400+CAP_SYS_ADMIN）：
  数值型审计链 16 字段；`data=` 8 个冒号分隔数**可能内嵌 pid**（决策
  参数全量，如 nice 调整携带目标 pid）。
- aistreamd 事件行（as_event.c 构造器，冻结格式）：`comm=`（进程名）、
  `addr=/dst=/gw=`（IP/路由）、`dev=`（uevent 路径）、`prefix=/uid=`
  （nflog）、`name=`（模型名）、`pid=/parent=/child=`、`ruid=/euid=` 等
  id 迁移值。
- apic /sense 已有 token 凭据闸（K2b「SENSE 凭据闸」）——单用户下
  暴露面有界；多用户下 token 共享即跨用户可见，这是本设计的前提。

## 2. 敏感字段全表（字段 × 来源 × 敏感级 × 策略）

敏感级：**H**=跨用户身份/内容直泄（多用户下必须处理）；**M**=轮廓/
关联信息（可推断用户行为）；**L**=系统语义（计数/拓扑，无用户归属）。
策略列 = `off → soft → strict`（off 全透传，表列只写 soft/strict）。

### 2.1 apic /sense（暴露侧；what × 字段）

| what.字段 | 来源 | 级 | soft | strict | 说明 |
|---|---|---|---|---|---|
| telemetry.pid / tgid | ring 头 | H | hash | hash | 跨用户关联键；hash 保聚合口径 |
| telemetry.data（hex≤16B） | payload 头 16B | H | trunc(8 hex) | drop | comm/tty_name/device 起始区 |
| telemetry.ts/cpu/cat/ev/sev/len | ring 头 | L | pass | pass | 时序/分类语义，无身份 |
| status.model_path | startup 配置 | M | hash | drop | 绝对路径含用户名 |
| status.models.name | model registry | M | hash | drop | 模型文件名可含用户目录 |
| status 其余（runtime_state/enabled/log_level/ring/drain/计数） | 内核状态 | L | pass | pass | |
| chains.id/trig_ts/dec_ts/exec_ts/outcome_ts | 审计链 | L | pass | pass | 审计链时序，decision_id 口径原样（§3.4） |
| chains.trig_evid | 事件类别复合 | L | pass | pass | (cat,ev) 复合非 pid |
| chains.type/data（8 数） | 决策参数全量 | M | pass | mask | 可能内嵌 pid（nice 等） |
| chains.outcome/delta/ver/conf/domain/src/executed/safety_clamped | 决策结果 | L | pass | pass | |
| decisions.* | 同 chains | — | 同上 | 同上 | 同构行（ai_proc_dec_record 共用） |
| control.domain/params/min/max/current | 27 旋钮值 | L | pass | pass | 旋钮词汇表+数值 |
| latency/hitrate/sched/vfs 全字段 | 计数器 | L | pass | pass | 纯计数 |
| **未知字段**（内核新增行/键） | — | — | **pass+计数** | **pass+计数** | 不静默吞（§3.5） |

### 2.2 aistreamd 事件行（产生侧；stream × 字段）

| 流.字段 | 构造器出处 | 级 | soft | strict | 说明 |
|---|---|---|---|---|---|
| proc.pid / fork parent/child pid | as_event_proc_* | H | hash | hash | 含 T8 parquet pid 列（§4.2） |
| proc.comm（comm/名称迁移 old/new） | as_event_proc_comm | H | hash | drop | 进程名=用户行为轮廓 |
| proc.uid/gid/euid/egid 迁移值 | as_event_proc_id | H | hash | drop | 用户身份直泄 |
| proc.exit code/signal、prio/nice 值 | as_event_proc_exit/other | L | pass | pass | 系统语义 |
| event.decision_id | as_event_ai_policy | L | **pass（例外）** | **pass（例外）** | K3-DESIGN §K3c 审计链原样透传，冻结契约 |
| event.param（旋钮名）/executed/sev | 同上 | L | pass | pass | 静态词汇表 |
| event.model name | as_event_ai_model | M | mask | drop | 模型文件名可含路径 |
| event.device dev | as_event_ai_device | M | pass | mask | 设备名（可含序号） |
| event.cpu/mce | as_event_ai_cpu/mce | L | pass | pass | |
| net.addr（IP 地址） | as_event_net_addr | H | mask | drop | |
| net.dst / gw（路由/网关） | as_event_net_route | H | mask | drop | 网络拓扑 |
| net.if（ifindex）/iface name | as_event_net_link | L | pass | pass | 系统接口 |
| uevent.dev（devpath） | as_event_uevent | M | mask | drop | 设备路径（串号/拓扑） |
| uevent.subsystem | 同上 | L | pass | pass | |
| nflog.prefix | as_event_nflog | M | mask | drop | 内核任意字符串 |
| nflog.uid | as_event_nflog | H | hash | drop | |
| nflog.hook/mark | 同上 | L | pass | pass | |
| taskstats 全部（聚合值） | as_event_taskstats | L | pass | pass | 无个体 pid |
| **未知键**（未来构造器新键） | — | — | **pass+计数** | **pass+计数** | 不静默吞 |

### 2.3 文件集外残余（登记，§7 移交）

| 面 | 现状 | 处置 |
|---|---|---|
| /proc/ai/* 本机 root 直读（chains/decisions 0400+CAP_SYS_ADMIN；telemetry 0644） | 内核面，无脱敏 | 内核禁改；多用户靠文件权限+uid 隔离，登记 K 轨 |
| aikd 轮询落 Parquet（aikd_lib.py） | 原始落盘 | 禁改只读消费方；多用户形态=已落盘数据治理问题，移交 |
| NETLINK_AI SENSE(16) | 原始二进制 | 现行源码要求 CAP_SYS_ADMIN，运行时覆盖按冻结内核实证 |
| T8 parquet 存量文件 / SME 存量记忆 | 已落盘 | 出厂默认 off 的理由之一（§5）；翻档不追溯 |

## 3. 策略引擎规格（两侧同语义）

### 3.1 五档策略（值级变换，输入任意字符串/整数）

| 策略 | 输出 | 例（输入 `chrome`） |
|---|---|---|
| pass | 原值 | `chrome` |
| hash | `h:<FNV-1a64 16hex>`，盐参与（§3.3） | `h:9f3ab07c11d2e845` |
| trunc(N=8) | 前 8 字符 + `~<原长>` | `chrome~6`（≤8 原样） |
| mask | 首字符 + `***`（空值→`***`） | `c***` |
| drop | **键保留**，值置 `-` | `comm=-`（可见的删除，不静默） |

- hash 基 FNV-1a64（与 as_event digest 同族，无新依赖）；**诚实声明：
  无盐时 pid 这类低熵值可枚举反查，hash 定位是「去标识化/保关联」
  而非密码学匿名**——需要匿名强度时配 SENSE_REDACT_SALT（per 部署）。
  - **LT-3.3 勘误（2026-11-11 实机对拍，SENSE-REDACT-REPORT §4）**：
    本表例值 `h:9f3ab07c11d2e845` 为示意、**非规范输出**。实现事实
    （as_redact.c == apiredact.c，两侧一致）：offset 基 =
    `1469598103934665603`（与标准 FNV-1a 基 14695981039346656037 不同）；
    **无盐也含 0x01 分隔字节**（`h ^= 0x01` 后不乘）。外部工具按标准
    FNV 复算会得到不同值——对拍请以 as_redact_fnv64 实现为准。
- trunc 只用于 telemetry.data（hex 串再截一半，保「有载荷」事实）。
- 数值字段的 hash：先按十进制字符串散列，输出同 `h:` 格式（pid 关联
  在 soft/strict 下仍可等值 join）。

### 3.2 开关三态

- `off`：恒等透传，**零字节变化、计数器不动**（差分/重放门的前提）。
- `soft`（温和默认档）：H 级 hash/mask、M 级 hash/mask、L 级全过——
  保聚合分析与时序语义，去身份与内容。
- `strict`（强档）：H 级 drop（pid 仍 hash 保对账）、M 级 drop/mask、
  L 级全过——面向不可信消费方/多租户。
- 配置键：aistreamd `SENSE_REDACT=`/`SENSE_REDACT_SALT=`（as_conf，
  坏值启动拒绝既有语义）；apic model.toml `sense_redact =`/
  `sense_redact_salt =`（api_load_config 既有解析）+ env
  `AIK_SENSE_REDACT`/`AIK_SENSE_REDACT_SALT` 覆盖（测试用，先例
  AIK_DISABLE_URANDOM）。**默认 off**（§5）。

### 3.3 盐

`FNV-1a64(salt || 0x01 || value)`；盐空=确定性格式（跨重启可 join，
测试可对拍）。盐非空时 journal/启动行明示「salted」。盐本身不落遥测。

从控制台收口第三批起，出厂 `aikernel-streams.service` 通过 systemd 创建私有
状态目录 `/var/lib/aikernel-streams`（0700），并用 `--salt-dir` 交给产生侧
`aistreamd`。首次启动用系统随机源生成 32 字节独立盐，编码为十六进制写入
`sense-redact.salt`（0600）。服务重启、系统重启及用户态升级沿用本机状态。
管理员显式设置有效的 `SENSE_REDACT_SALT` 时优先使用该值。直接运行且未指定
`--salt-dir` 时保留既有配置行为，配置检查只校验配置。出厂镜像构建拒绝预置盐
或私有状态目录，普通 OCC 文件读取和摘要入口拒绝该目录。这个改动覆盖产生侧
遥测去标识化，散列仍沿用 FNV-1a64。

### 3.4 审计链例外（写死，不可配）

`decision_id`（aistreamd event.policy 行 + apic chains/decisions 的
id 字段）**恒原样**：K3-DESIGN §K3c 冻结契约，outcome 回填（I-10）与
decisions 对账依赖它。设计上它是内核生成的序号，不含用户数据。

### 3.5 未知字段行为（写明）

未知键/行**透传 + 计数**（aistreamd stats `sense_redact.unknown_pass`；
apic 进程内计数，`level != off` 时随启动行打出一次累计口径说明）。
理由：不静默吞字段（消费方自行判断）；内核面演进（新增遥测键）不会
因旧版脱敏器丢数据。**风险登记**：未知敏感字段在 soft/strict 下会漏
过——由计数暴露（unknown_pass>0 即提示升级字段表）。

### 3.6 原则：最小化 + 可配置

- 最小化：L 级字段一律 pass（不碰系统语义/审计链/计数器——它们是
  SENSE 的核心价值）；只动身份与内容字段。
- 可配置：三档全局开关 + 盐，够覆盖单用户→多用户→多租户谱系；
  per-field 覆盖（`SENSE_REDACT_RULES`）**本轮不做**（YAGNI，字段表
  是代码内静态表，改表=发版；登记 §7 若真有需求再加）。

## 4. 实施选型与结构

### 4.1 两道防线（选型理由）

| | aistreamd 产生侧 | apic 暴露侧 |
|---|---|---|
| 防什么 | **at-rest**：SME 记忆/parquet 落盘后无法追溯脱敏 | **in-flight**：HTTP 出网最后一闸 |
| 为何必须 | 写入即持久（SME 跨会话检索、parquet 训练语料） | 直读内核 procfs（aistreamd 不经手该路径） |
| 挂点 | as_event 构造器内、行冻结前（值进 `snprintf` 前过策略） | apiv2.c api_do_sense：utf8 解码后、limit 截断前 |
| off 成本 | 每值一次 level 判断（int 比较） | 每请求一次 level 判断 |

一处权威 vs 两道防线：**策略表权威只有一张（本文 §2，代码内两侧
静态表逐字段对齐，测试用同一组假样例对拍两侧语义一致）；实现两份**
（数据格式不同：k=v 事件行 vs 多格式 procfs 文本——status 是
`key: value` 冒号风、telemetry 是 `k=v` 空格风、chains 是 `k=v` 风），
跨目录共享一个 .c 会耦合两套独立构建（各自 Makefile/测试/差分门），
得不偿失；一致性由共享向量夹具+对拍测试锁住。

### 4.2 aistreamd 落点（user/services/event-stream/）

- 新 `as_redact.c/h`：level/salt 全局（单线程守护，与既有全局一致）；
  `as_redact_set(level, salt)`；`as_redact_str(out,cap,strategy,v)`、
  `as_redact_pid(int)`（→hash 时 `h:` 串；ev->pid 列取
  `(u32)(fnv64 & 0x7FFFFFFF)`，0=无主体的既有语义不占用——0 值
  pid 原样 0）；计数器 struct（applied/hashed/masked/truncated/
  dropped/unknown_pass）。
- `as_event.c`：14 个构造器内对 §2.2 的 H/M 字段过策略后再拼行
  （decision_id 例外直拼）；**off 路径字节不变**（既有冻结 fixture
  零改动就是回归证明）。
- `as_conf.c/h`：2 新键（严格校验：level ∈ {off,soft,strict}、盐
  ≤64 字节无空白）；`--check-conf` 打印。
- `as_stats.c/h`：追加 `sense_redact.*` 段（旧键零位移，outcome.*
  先例）。
- `aistreamd.c`：conf 后 `as_redact_set` + journal 一行（level/salt/
  版本）；版本串 1.3→1.4。
- `aistreamd.conf`：新段（默认 off + 注释说明三态语义与多用户建议）。
- `tests/test_sense_redact.c`：§6。

### 4.3 apic 落点（user/services/api/）

- 新 `apiredact.c/h`（进 libaikapi.a）：level 解析（toml→env 覆盖→
  默认 off，进程启动读一次缓存在 g_api 旁静态）；`api_sense_redact_
  text(what, text, len) -> malloc`：按 what 分派——telemetry 逐行
  解析 k=v 重建；status 解析 `key: value` 与 `name=` 值；chains/
  decisions 解析 k=v；其余 what 原文返回（L 级）；未知键 pass+计数。
- `apiv2.c` api_do_sense：`decoded` 生成后、cap 截断前插
  `redact(what, decoded)`；off 时零调用零字节差（重放门前提）。
  `total_bytes` 如实计脱敏后码点（服务口径=所见口径）。
- `apimain.c`：启动时 level != off 打一行 stderr（重放台架比 stdout/
  listening 行——off 无输出，门不受扰）。
- `Makefile`：LIB_SRCS + apiredact.c；TESTS 自动 wildcard。
- `tests/test_sense_redact.c`：§6。

### 4.4 兼容性红线

- off=字节零变化：aikapi 重放门（v1/v2/misc 逐字节）、aistreamd 冻结
  fixture、occ 差分 62、T8 parquet parity、run_all 59——全部在默认
  下复跑。
- 非 off 时响应 schema 不变（只 content 文本内字段值变）；truncated/
  total_bytes 语义=脱敏后文本（诚实口径）。

## 5. 出厂默认建议：off（主会话审定）

**建议出厂默认 `off`**，多用户形态落地时翻 `soft`。理由：

1. **单用户出厂是现产品形态**：/sense 已有 token 凭据闸（K2b）、
   aistreamd 只写 localhost SME 与本地 parquet——单用户下无跨用户
   暴露，脱敏收益≈0，而行为变化风险>0。
2. **契约保全**：T8 parquet `data=` 列「零脱敏」是已文档的训练数据
   契约（aistreamd.conf 注释原文）；默认 soft 会在用户无感知下改变
   训练语料。
3. **门体系保全**：差分/重放/对拍全部按字节锁现状；默认非 off 等于
   每次构建都跑「新基线」，门失去「变化检测器」意义。
4. **翻档成本恒定**：多用户 ISO 出厂配置写 `SENSE_REDACT=soft` 一行
   即达温和默认；与「先有开关、后有翻档」的演进顺序一致（I-10
   OUTCOME_ENABLED=0 同款先例）。

否决的备选：默认 soft——单用户无收益、破坏上述 2/3；默认 strict——
连 L 级以外的 M 级都 drop，单用户调试/训练场景自残。登记：默认翻档
时点=多用户立项轮，主会话拍板。

> **翻档落定（2026-11-22，主会话拍板记录）**：多用户形态（P-2）当日
> 落地验收=时点到点。产生侧 aistreamd.conf `SENSE_REDACT=soft`
> （435ad37）；暴露侧出厂 model.toml 模板 `[api] sense_redact="soft"`
> （646fb31）；142 真机双面布防+红队三面全过（DEV-LOG（六十六）：
> alice 侧 /sense 明文零命中+哈希形+401；at-rest parquet off/soft
> 同型对照）。§5 两理由的基线处置：141 保持 off（LT-6 窗+重放门
> 保全）；142 自 11-22 15:37Z 起机上捕获=soft 口径（一次性基线重置
> 留档）；repo 门=测试钉显式态，不受默认档影响。

## 6. 测试设计（test_sense_redact ×2）

假数据样例集（两侧共用，敏感样例全部虚构）：用户名 `alice`、路径
`~/secret.bin`、进程名 `chrome`、IP `⟨ADDR-1⟩`、uid `1000`、
模型名 `mlp-v3-alice.bin`、devpath `/devices/pci0000:00/serial42`、
nflog prefix `DROP user-a`。

每侧至少断言：
1. **五档策略各 ≥1**：engine 直测（hash/trunc/mask/drop 精确串；
   pass 恒等）。
2. **三态开关**：同一敏感样例 off（逐字节=基线）/soft（§2 表逐字段
   期望）/strict（同上）。
3. **未知字段**：aistreamd 未知 what 的 id 事件、apic telemetry 行
   加 `newkey=x` → 透传 + unknown_pass 计数 +1。
4. **前后对拍**：off vs soft vs strict 三份输出对拍——soft/strict 输出
   中 `alice/⟨ADDR-1⟩/chrome/1000` 等原文零命中（敏感样例泄漏扫描）。
5. **decision_id 例外**：soft/strict 下原样。
6. **盐**：同值加盐/不加盐 hash 不同；同盐稳定。
7. apic 侧加：status 冒号风、chains data= mask、telemetry data= trunc
   8 hex、total_bytes=脱敏后码点、schema 键序不变。
8. aistreamd 侧加：ev->pid 列在 soft=hash 派生值、off=原值；stats
   sense_redact.* 段渲染；--check-conf 新键。

## 7. 登记/移交（文件集外）

1. 内核面脱敏（payload 级）：本轮明确不做（内核禁改）；多用户 K 轮
   候选——/proc/ai/telemetry human 行 data= 截 4B、tty_input 类事件
   per-类脱敏开关。
2. aikd Parquet 落盘治理：禁改只读；多用户=存量数据治理+uid 隔离，
   移交主会话。
3. NETLINK SENSE 权限历史待办：现行读路源码已有 CAP_SYS_ADMIN。产物和运行时证据
   按各自内核版本对账。
4. per-field 规则覆盖键（SENSE_REDACT_RULES）：真实需求出现再立项。
5. 出厂默认翻档（off→soft）已按 §5 落地，141 长跑维持旧口径。
6. I-3 的 ws_labels 已有 `as_outcome.c` 消费者，出厂回填默认关闭。多用户读者权限与
   按 uid 可见性仍按任务书 CON-03、AIF-08 和 [I 轨登记](../../ledger/registers/interface-integration.md) 对账。
