# T6-FULL · desktop/server.py 全 C 重构 · 编年史（逐字合并本）

> 2026-11-09 由 T6 轨 7 份文档逐字合并（域 2：T6–T8 + W）。原件验证后移 `archive/docs-merged-20261109/T6-W/`。

## 执行摘要（数字抄自原文）

- 轨迹：摸底（T6-SURVEY，本件附录）→ T6-DESIGN → T6a 录制 → T6b 核心库+非 chat → T6c chat/VM enabled → T6-LOG/T6-REPORT 收口。
- 对象：`desktop/server.py` 2,172 行（sha256 `7c50ba21…`，只读）→ C `agent/ai/desktop/`+`include/desktop/`（8,122+427 行）。
- 路由面：GET 21 支 + POST 18 支 = 39 分支；`vm/act` 恒 403、`power` 恒 501；状态文件 indent=2 无尾换行、tmp+replace、0600。
- 录制：七套向量（core/static/stateops/windows/apps/chat/vm），冻结 epoch 1775000000 / TZ Asia/Shanghai，25 子场景 235 步。
- 结果：七套重放 **229 步 / 1455 文件全绿** + 负向检出；单测 150 断言（21+42+87）全 PASS；run_all **59/59**。
- 实测纠偏三处（向量>摸底）：`.js→text/javascript`、`.xyz→chemical/x-xyz`、裸 `?refresh` 被丢弃。
- 遗留移交 T7：vm enabled 真靶差分、screenshot 200 路径、出厂 data/ 四件套真件、LLM direct 成功路径、freedesktop 图标命中正例。
- 收口：基线 T5 `253b6fe`（tag `t5-autocondense`）→ tag `t6-desktop`；验收命令见 T6-REPORT §6。
- 本件 7 节 = 7 原件（T6-SURVEY 为附录节）。

## 目录

1. 原件：T6-DESIGN.md（2026-11-03）
2. 原件：T6A-REPORT.md（2026-11-03）
3. 原件：T6B-REPORT.md（2026-11-03）
4. 原件：T6C-REPORT.md（2026-11-03）
5. 原件：T6-LOG.md（2026-11-03）
6. 原件：T6-REPORT.md（2026-11-03）
7. 附录原件：T6-SURVEY.md（2026-11-03）

---

## 原件：T6-DESIGN.md（2026-11-03）

# T6 设计：desktop/server.py 全 C 重构

> 2026-11-03 · 基线 T5 `253b6fe`（tag `t5-autocondense`）· 参考 `_ref-desktop/desktop/server.py`
> 2,172 行（sha256 `7c50ba21…`，只读）· 行为依据 = `T6-SURVEY.md`（已亲验：GET 21 支 / POST 18 支 /
> `vm/act` 空白名单恒 403 / `power` 恒 501 / `write_state_json` indent=2 无尾换行 tmp+replace 0600 /
> `desktop/data/` 在仓库与 git 均不存在，66 跟踪文件与 MANIFEST 一致）

## 1. 目标与边界

- **做**：`desktop/server.py` → C，39 个分发分支行为等价（含 404 兜底、未覆写方法 501、
  未捕获异常=连接关闭）；状态文件逐字节；静态资源服务等价（content-type 表、缓存头、防穿越）。
- **不做**（边界，均有依据）：
  - `agent/ai/aikd/aikd_lib.py`（pyarrow/Parquet）——无构建脚本装入镜像，按 TASK-BOOK §5 不占排期，留 T8；
  - 前端静态资源（66 文件 17,733,397 B）原样打包，不改一字节；
  - `static/screenshot.py` 是独立验收脚本非运行时依赖，原样保留（T7 决定去留）；
  - 镜像/systemd/去 python3 归 **T7**（qsmoke 的 server.py md5 断言届时改为 C 二进制）。

## 2. C 代码布局（L1 `agent/ai/desktop/` + `include/desktop/`）

| 模块 | 职责 | 对应 server.py |
|---|---|---|
| `desktopd.c` | main：env 校验（中文报错同文案）、ensure_state、监听、housekeeping | main/模块级 |
| `dthttp.c` | HTTP 壳：线程/连接 + keep-alive、`_send` 头序（Content-Type→Content-Length→Cache-Control）、501 模板、异常=关连接 | Handler/_send |
| `dtjson.c` | JSON 写出三模式：**python 默认分隔符 `", "`/`": "`**（HTTP 响应）、indent=2（状态文件）、紧凑（无）；最短往返浮点（试精度 1..17 `%.*g` 回读法）；读侧宽容 | json.dumps |
| `dtstate.c` | STATE_ROOT 布局、种子/默认、desktop.json（虚拟窗口状态机）、notifs、pin 状态机、chats 整文件读改写、`write_state_json`（tmp 无 pid 后缀+replace+先 fchmod） | 112-149,980-991,1125-1336 |
| `dttheme.c` | load_theme 自愈、_BASE_THEMES、build_custom_theme（混色系数）、壁纸 >10240 规则 | 829-960 |
| `dtapps.c` | .desktop 扫描、freedesktop 图标链+复制、zh 映射、demo catalog 合并、120s 缓存 | 734-821,1185-1191 |
| `dtchat.c` | 9 正则意图表+19 组别名、match_open_app、demo_reply、call_llm（**复用 `cloud/http` https_post**）、`[[...]]` 动作抽取、上下文组装 | 181-413,2031-2150 |
| `dtvm.c` | disabled 分支全量（出厂黄金路径）；enabled：`sshpass -e ssh` 子进程（exec/隧道），vm_api 错误映射 | 426-655,1006-1109 |
| `dtstatic.c` | unquote→normpath 防穿越、双 root、mimetypes 静态表（.js=application/javascript）、缓存头 | 1457-1487 |

复用：smehttp 线程模型与锁粒度（desktop/theme/chat/apps/zh/screenshot/vm/log 八把 + stats 补一把；
锁序 `_DESKTOP_LOCK→_THEME_LOCK` 不变）、aik_json 解析侧；新增 python-default 分隔符模式。
测试挂 `tests/Makefile` + `run_all.sh` 数组（现 59 项）。

## 3. 差分方案（延续 T4/T5 口径）

- **冻结**：epoch **1775000000**、TZ=Asia/Shanghai；录制 = **in-process import server.py**
  （参考树 `python -B` 只读）+ monkeypatch：`time.time/time_ns/strftime`（含无参调用）、
  `random.random`（定序序列）→ `built`/窗口 `created/updated`/通知 `time/id`/`sid`/`salt` 全部真冻结，
  不靠事后归一。C 侧 `--frozen-now/--frozen-random`（T5 先例）。
- **沙箱**：每场景独立 `AIK_DESKTOP_ROOT` + fixture `AIK_DESKTOP_APPS_DIR`（少量 .desktop + 图标）+
  `HOME=沙箱`（`~/.aikernel/model.toml` fixture）。**api_key 一律字面占位符，绝无真 key。**
- **LLM mock**：本地假 OpenAI HTTP 服务，model.toml 的 `base_url` 指向它；mock 记录收到的请求体
  （断言 `model,messages,temperature=0.6,max_tokens=500,stream=false` 键序）并回固定 choices JSON。
  覆盖：forwarder 成功 / 无 api_key→直接 demo / forwarder 500→demo 兜底 / `?fallback=`。
  direct 分支若 URL 是模块级常量则内存补丁指向 mock 录制（T4e sorted-oracle 同法，落报告声明）；
  是字面量则该分支只做代码级对齐并列为已知限制。
- **两套 BASE**：A=仓库树（无 `data/`，种子走默认——与 L1 现实一致）；B=整树拷贝进沙箱并补
  `data/{notifs,desktop,pin}.json + apps-catalog.json`（覆盖种子路径 + <5 应用 catalog 合并）。B 不碰参考树。
- **归一白名单（仅这些）**：`Server`/`Date` 响应头（C 版必然不同，有意差异）；`/api/stats` 标量与
  demo_reply 内嵌实况（正则归一）；screenshot 200 路径只做形态断言（页面含实时时钟），**503 分支逐字节**。
- **静态资源**：大文件按 sha256 断言，小文件（favicon.svg、theme.json）逐字节；content-type 表逐项探测。
- **负向对照**：replay 差分器每套至少 1 例篡改检出（T4/T5 惯例）。
- VM enabled：disabled 分支逐字节；enabled 路径 C 用 sshpass+ssh 真实现，差分联调留 T7 qemu
  （参考侧 paramiko 无法在 L1 无害起真 SSH 靶；如实写入报告，不冒充覆盖）。

## 4. 向量（L1 录制，`parity/vectors/desktop/`）

| 文件 | 覆盖 |
|---|---|
| `core.vectors.json` | health/wallpaper/theme(GET+自愈重写)/model/notifs(GET)/pin(status) + env 校验退出 + 404/400 形态 + OPTIONS/PUT 501 模板 + 异常输入=连接关闭 |
| `static.vectors.json` | `/`、`/static/*`（content-type 表、缓存头、sha）、`/favicon.ico`、防穿越（`%2e%2e`、`/static/`、越 root）、mimetypes 边角 |
| `stateops.vectors.json` | notifs 两分支（含 `[:100]` 丢尾 vs `[-100:]` 保尾不对称、坏文件回 `[]`）、pin set/clear/verify 全形态（含锁定 30s 分支）、种子默认 vs data/ 四件套 |
| `windows.vectors.json` | launch（geometry 公式/w-0001/focus 唯一/z 递增）、close（多窗/无匹配 404）、focus、input（type/key 全键集/ctrl+l/u/Delete=Backspace/4096 上限/409）、clipboard、windows 视图、desktop.json 逐字节 |
| `apps.vectors.json` | fixture 扫描、NoDisplay/Hidden 跳过、图标命中/复制/gen 兜底/null、zh 映射、refresh、<5 应用+catalog 合并（BASE B）、120s 缓存 |
| `chat.vectors.json` | 意图 9 正则+别名、`[[...]]` 抽取与剔除、demo_reply、LLM mock 三态、fallback、会话非法回落 default、2000 截断、history 40/sessions 排序/rename/delete/new、chats 文件逐字节（≤200 条） |
| `vm.vectors.json` | disabled 全分支逐字节（ai/aiops/status/tools/act 403/power 501） |

## 5. 分批与并发（≤2 路，构建 flock `/tmp/aik-build.lock`）

1. **T6a 录制**（1 智能体）：recorder 落 host `parity/rec/record_dt_*.py` → scp L1 →
   `~/aikernel-longterm/` 运行 → 向量拉回 host 双份；产出 `T6A-REPORT.md`（逐向量字节/sha）。
2. **T6b 核心库+非 chat 路由**（1 智能体，串行于 a）：dtjson/dtstate/dttheme/dtapps/dtstatic/dthttp/
   desktopd + core/static/stateops/windows/apps/vm 七套向量中的六套（vm disabled 含在内）单测对拍。
3. **T6c chat + 集成路径**（1 智能体，串行于 b）：dtchat（chat.vectors）+ LLM 接 cloud/http + vm enabled
   sshpass 实现（编译通过+结构对齐+单测桩），不打扰 b 的文件。
4. **T6d 收口**（我 + replay）：真实 TCP 重放全量（含负向）、`run_all.sh` 挂接、
   `t6_closeout.py`（MANIFEST/SOURCE-MANIFEST 重算、tag `t6-desktop`）、快照 tar+md5 双端、
   GitHub main 推送（宿主中转）、TASK-BOOK §11/§12 与 HANDOFF-PROMPT 更新。

## 6. 有意差异 / 已知限制（预告，验收前逐条落实）

| # | 项 | 口径 |
|---|---|---|
| 1 | `Server`/`Date` 头 | 差分器忽略；C 版自带同位头 |
| 2 | `/api/stats` 标量、demo_reply 实况、screenshot 200 | 归一/形态断言（页面实时时钟不可冻结） |
| 3 | VM enabled 路径 | C=sshpass+ssh 真实现；逐字节差分留 T7 qemu 联调 |
| 4 | direct LLM 分支 | 常量可补丁则录制；字面量则代码对齐+列限 |
| 5 | HEAD/OPTIONS 501 | 按录制模板逐字节复刻 |
| 6 | 未捕获异常 | C 直接关连接（与参考观测等价） |
| 7 | `data/` 四件套 | 录制覆盖「默认种子」与「BASE B 补种」两态；出厂文件字节 T7 从镜像取 |

## 7. 验收标准

- 单元：七套向量函数级对拍全绿（预计 200+ checks，以实际为准，不凑数）；
- 集成：真实 TCP 重放 **N/N 步响应逐字节 + 状态文件逐字节 + 无多余文件**，负向对照检出；
- 回归：`run_all.sh` 全绿；`make -C desktop clean all` 0 warning（-Wall -Wextra）；
- 我亲跑验收命令，不以智能体自报为准。

---


## 原件：T6A-REPORT.md（2026-11-03）

# T6a 录制报告:desktop/server.py 差分行为向量(7 套)

> 2026-11-03 · 录制智能体 T6a · 参考 `_ref-desktop/desktop/server.py`
> sha256 `7c50ba2158749f1756137a1d5b186916843f5826a77d35d1df1b3c561a35f9ac`
> (91,152 B,与 L1 `~/aikernel-repo-alpha11/desktop/server.py` 逐字节一致,录制全程只读)
> L1 = ⟨USER@HOST-1⟩,Python 3.10.12,`python3 -B`,未碰 138。

## 1. 交付物

- 录制器(源码真身,宿主 = L1 同路径副本):
  - `work/refactor/parity/rec/dt_common.py` —— 共享台架(冻结 shim/场景子进程/HTTP 步录/状态树快照/LLM mock/BASE B 拷贝)
  - `work/refactor/parity/rec/record_dt_{core,static,stateops,windows,apps,chat,vm}.py`
  - `work/refactor/parity/rec/check_dt_vectors.py` —— 自检脚本(双端可跑)
  - L1 副本:`~/aikernel-longterm/parity/rec/`(同名 9 文件)
- 向量(双端一致,sha256 逐文件核对通过):

| 向量 | 字节 | sha256(前 16) | 场景 | 步骤 | 末态文件 |
|---|---|---|---|---|---|
| core.vectors.json | 201,935 | `c3dfbd35df907deb` | 7(S1/S2/S3+E1-E4) | 42(+4 env_exit) | 12 |
| static.vectors.json | 14,003,724 | `f163249f5f2e3758` | 1 | 20 | 8 |
| stateops.vectors.json | 301,008 | `c74a75830f76de85` | 5 | 38 | 20 |
| windows.vectors.json | 1,303,296 | `5738acc234c6c395` | 2 | 52 | 9 |
| apps.vectors.json | 88,488 | `8660f9813b5f1d5a` | 2 | 10 | 10 |
| chat.vectors.json | 1,344,195 | `3fc96cea3b5e597b` | 6 | 59 | 46 |
| vm.vectors.json | 68,350 | `bd73ea6f635d68eb` | 1 | 14 | 4 |

完整 sha256:`c3dfbd35df907deb15893c79405b79b3cf1abf49ad415e9d7841205760805564`(core)/
`f163249f5f2e3758eda9638951f18983343c323538ef48d69456196c06199a53`(static)/
`c74a75830f76de85fd5a5d5084483bda3e304d35507e69afea19660a95683`(stateops)/
`5738acc234c6c3953420c0baaa8e852e79d95ebfd4d7ce6acf8a384c360a672b`(windows)/
`8660f9813b5f1d5a87b1e2e2adc49bda4b8cb5f3c4fdc5f6a16b3bd6a448c656`(apps)/
`3fc96cea3b5e597bf13113c93d0f7d229114845ced5ffeff8cae07709e60059d`(chat)/
`bd73ea6f635d68eb9b0541b98d0b0a07c2128e7f44b432a7cc874795644e3ff0`(vm)

宿主 `work/refactor/parity/vectors/desktop/`;L1 `~/aikernel-longterm/parity/vectors/desktop/`。

### 向量 JSON 结构(与 T5 的差异声明)

T5 是单场景平铺 `meta/steps/disk`;本批每套向量含多场景/多 BASE/env 退出子进程,
故为 `meta` + `scenarios[]` 二层:每场景 `{name, kind, base, port, env, steps[], files{},
dirs[], logs, stderr_capture, llm_mock_seen[], fixture_files, model_toml,
frozen_counters, notes[]}`。每步 `{name, method, path, req_body, status,
resp_headers[](收到原序), resp_body_b64(原始字节), resp_body_text, files_after{}}`;
连接被关的步骤 `status=null, conn_closed=true, conn_detail=RemoteDisconnected…`。
T6b/T6c 消费时按此结构取数。

## 2. 冻结验证(全部为录制实测值,非归一)

- **冻结参数**:epoch **1775000000**,TZ=Asia/Shanghai(固定 +08:00,无夏令时),
  本地时刻 **2026-04-01 07:33:20**(与 L1 `tzset` 实测一致);`random()` 定序序列
  `0.042/0.123/0.314/0.5/0.618/0.7/0.777/0.85/0.913/0.966`(循环);
  `time_ns() = 1775000000*10^9 + 第n次调用*10^6`。
- **实现**:仅在 `exec_module(server.py)` 窗口内把 `sys.modules["time"/"random"]`
  换成 shim,完成后立即恢复——只有 server 模块全局 time/random 持桩,`START_TS`
  导入即冻结;urllib/http.server/线程全用真模块。坑:CPython `datetime.strftime`
  内部会回调 `time.strftime`,shim 若用 datetime 格式化即自递归——改用
  **真 time.strftime + 冻结 struct_time**(`dt_common.py` TimeShim,已注释)。
- **冻结实例**(全部从向量断言通过):
  - `health.built` = `health.time` = **"2026-04-01 07:33:20"**,两次 GET 逐字节一致;
  - pin `salt` = `d310cb367d99` = `md5("0.5")[:12]`(第 4 次 random),
    `hash` = `c2671f645856…` = `sha256("<salt>:135713")`,实测重算相等;
  - notif `id` = **`n-1775000000001000000`**(第 1 次 time_ns),`time` = `07:33`;
  - `chat/new` sid = **`20260401-073320-4ab355`**(`md5("0.042")[:6]`);
  - 窗口 `created`/`updated`、`clipboard_updated`、聊天 `ts`、日志 `[07:33:20]`
    全部同一冻结时刻;`took_ms` 恒 0;
  - 全向量时间形字符串扫描:运行期生成的时间**全部**为 `2026-04-01 07:33:20`,
    其余 2026-03-xx 均为录制方预置 fixture(会话种子/BASE B desktop.json),见 §7。
- pin 锁分支:`lock_until=1775000030` > 冻结 now → `retry_after=30` 恒可复现。

## 3. LLM mock 与请求体证据

- mock 为录制进程内 ThreadingHTTPServer(假 OpenAI,`/v1/chat/completions`),
  按最后一条 user 消息中的 marker 回 canned 内容;500 模式恒回 500。
  `<沙箱>/.aikernel/model.toml` 指向 mock;`api_key` 字面 `PLACEHOLDER-KEY-NOT-REAL`。
- **mock 收到的请求体键序(T6c 断言依据)**:
  `["model", "messages", "temperature", "max_tokens", "stream"]`,
  值 `temperature=0.6 / max_tokens=500 / stream=false`(json.dumps 默认分隔符)。
  Authorization 头只记 `{"present": true, "value_len": 31}`,不记内容。
- 上下文组装证据(llm_ok 场景 llm_mock_seen,9 条):
  - tagdemo 连续 5 问:请求 messages 逐次增长 `system+2/4/6/8/10 条`(服务端持久
    历史优先,末 20 条封顶未触);第 8 次请求 12 条仍不含客户端 history;
  - ctxdemo(无服务端历史):`system + 客户端 history 末 6 条 + 当前消息`,
    其中 900 字条目 content **截 800**(mock 收到 800);
  - session="!!" 非法 → 静默回落 `default`(响应 session=default)。
- 三态:llm_ok 9 条全 200;llm_nokey **0 条**(无 key 不发起任何调用);
  llm_500 恰 **1 条**(forwarder 500 后 direct 失败,demo 兜底)。日志附证:
  `[07:33:20] LLM forwarder(http://127.0.0.1:56321/v1/chat/completions) 失败: HTTPError`
  `[07:33:20] LLM direct(https://api.deepseek.com/v1/chat/completions) 失败: URLError`
  `[07:33:20] chat: src=demo acts=[] took=0ms msg='五百标记'`
  (mock 端口仅出现在 logs/model.toml,不进任何响应字节。)

### direct 分支结论

`https://api.deepseek.com/v1/chat/completions` 是 **`call_llm` 函数内字符串字面量**
(server.py:193),非模块级常量 → 按任务书口径**不做补丁录制,列为已知限制**
(C 版代码级对齐)。llm_500 场景中该尝试经 `https_proxy=http://127.0.0.1:1`
(录制期环境手段,非代码补丁)在本机即时 ConnectionRefused,全程不出网、不依赖
L1 网络状态;参考侧行为完整走完"两次尝试→demo 兜底"。

## 4. 两套 BASE 与 fixture

- **BASE A** = 参考仓库树直接 exec(只读);**BASE B** = 整树 tar 拷入沙箱 +
  录制方补 `data/` 四件套(notifs 2 条/desktop 出厂态/pin 三键/apps-catalog.json
  7 项含 1 重复 id),`base_b_server_sha256` 与参考一致已记入向量。
- 种子两态全字节:BASE A `theme.json` 1737B(sha `619ab4c5…` = 仓库种子)、
  `notifs.json` `[]`、`desktop.json` 109B 默认、`pin.json` `{"enabled": false}`;
  BASE B 四件套为 fixture 原字节(desktop.json 146B,mode=desktop)。
- fixture 应用(full=5 可见 + NoDisplay/无 Name 各 1;reduced=4 可见,供 BASE B
  触发 <5 合并):alpha-demo(绝对路径 Icon→**复制链命中**,STATE_ROOT
  `icons/apps/alpha-demo.png` sha=fixture png sha)、demo-calculator/settings/terminal
  (Icon 名未命中→`icon: null`)、info(gen 兜底命中 `/static/icons/gen/info.png`
  + zh_CN.json 命中 name_zh=`TeXInfo 文档`)。alias 覆盖:设置/终端/计算器 →
  demo-settings/demo-terminal/demo-calculator。BASE B 合并实测:4 真实 + 7 目录项
  (1 重复 id 跳过)= **count=10**,virtual/source 键补尾,二次调用与 `?refresh=1`
  逐字节一致。

## 5. 关键实测行为记录(供 T6b/T6c 直接消费)

- **mimetypes(L1 实况,/etc/mime.types 2218 行)**:`.js → text/javascript`
  (SURVEY §1.1 预测 py3.10 应为 `application/javascript`,**实测不符,以向量为准**);
  `.xyz → chemical/x-xyz`(系统表命中);`.zzq → application/octet-stream`(未命中
  兜底)。C 版静态表须按录制值,勿按摸底预测。
- **`?refresh` 裸参数被 parse_qs 丢弃**(keep_blank_values=False)→ 不触发重扫;
  `?refresh=1` 才强制重扫(apps 向量两种都录,含负向证据)。同理 `?fallback=` 空
  值 → 404。
- notifs 不对称:整表 `[:100]` **丢尾**(105→100,丢最新 5);单条追加 `[-100:]`
  **保尾**(100+1→100,丢最旧 1)。两分支同向量内对照。
- Delete 与 Backspace 同为删末字符;ctrl+l/ctrl+u 清空 changed=1;Escape/F5 记
  last_key/updated 但 changed=0;type 分支 room=0 时 changed=0 且 updated 不刷新。
- 未捕获异常(`{"custom": ["x"]}`):无 HTTP 响应,客户端 RemoteDisconnected;
  socketserver 回溯进 `stderr_capture`(客户端端口为噪声)。
- env 校验退出(rc=1,stderr 中文全文逐字录入):`AIK_DESKTOP_PORT 必须是整数` /
  `AIK_DESKTOP_PORT 越界: 70000` / `AIK_DESKTOP_PORT=8000 与 AIKernel 既有端口冲突` /
  `AIK_DESKTOP_BIND 只允许 loopback: '0.0.0.0'`。
- L1 `power.logind_seats` = **true**(`/run/systemd/seats` 存在)——已列归一清单。
- 501 模板为 py3.10.12 实际 HTML(`<!DOCTYPE HTML PUBLIC …`),逐字节录入。

## 6. 录制方法补充声明

- 台架**未调用 `main()`**(其内 srv 局部量无法回收),而是逐句复刻:
  `ensure_state()` + 与 main 逐字节同文的两条启动日志 + `ThreadingHTTPServer` +
  `vm_housekeeping` 线程;main 无其它逻辑,差异仅"日志由台架代发"(字节相同)。
- 每场景独立子进程(`record_dt_*.py --child <name>`,父进程汇总写向量),
  隔离 `_STATS_HIST`/apps 缓存/zh 缓存;沙箱用后即删;http.client 每步新开连接
  (自动头 Host、Accept-Encoding: identity)。
- 大文件(>200,000B,如 gen 大图/壁纸)在 files/steps 里只记 sha256+size 不带
  b64;`.png` 一律只记 sha+size;其余状态文件全字节(含 65536 字剪贴板后的
  desktop.json ~66KB)。
- 台架坑两枚(已修):`datetime.strftime` 回调 `time.strftime` 自递归(见 §2);
  http.client 请求行仅 ASCII,中文查询值按浏览器惯例百分号编码(`parse_qs` 解码
  等价,已在向量中注明)。

## 7. 已知噪声清单(重放器归一白名单,仅这些)

| # | 项 | 说明 |
|---|---|---|
| 1 | `Server`/`Date` 响应头 | C 版必然不同(设计 §3) |
| 2 | `health.state_root`/`health.port` | env 派生;建议重放与录制同机同端口 |
| 3 | `/api/stats` 标量与 `hist`、demo_reply 内嵌 /proc 实况 | 已原样录入实际值,不造假 |
| 4 | `took_ms` | 冻结时钟下恒 0(两版同值,无需归一亦可) |
| 5 | `power.logind_seats` | 宿主 /run/systemd/seats 派生(L1=true) |
| 6 | fixture/model.toml/logs 中沙箱绝对路径与 mock 端口 | 输入侧证据,不入响应字节 |
| 7 | `stderr_capture` 中 socketserver 回溯的客户端端口 | 未捕获异常步骤附证 |
| 8 | logs(`[HH:MM:SS] msg`)整体 | 附证,不做逐字节差分(任务书口径) |

时间字段抽查:向量中所有运行期时间均为 2026-04-01 07:33:20;2026-03-xx 字样
全部来自录制方预置(会话种子 ts、BASE B desktop.json `clipboard_updated`
2026-03-30 10:00:00、close_multi 预置窗口 created 2026-03-29),为输入而非噪声。

## 8. 覆盖缺口(如实声明,不静默降级)

1. **LLM direct 分支**(字面量 URL):未录制成功路径;C 版按 server.py:181-221
   代码级对齐,500 场景仅证"两次尝试+兜底"控制流。
2. **VM enabled 全路径**(paramiko 隧道/exec):未录制——参考侧无法在 L1 无害
   起真 SSH 靶(设计 §3 原口径,留 T7 qemu)。
3. **/usr/share/icons、/usr/share/pixmaps 硬编码查找链**:沙箱不可写,实测为
   "未命中";图标复制链用绝对路径 Icon 覆盖,gen 兜底用真 static 树覆盖。
   C 版 freedesktop 查找链只能代码级对齐,向量不含"系统主题目录命中"正例。
4. **出厂 data/ 四件套真身**:BASE B 用录制方按 SURVEY §2.1 键序自造的 fixture
   (内容已在向量 base_b_data 全文记录);出厂镜像真件 T7 补(设计 §6-7 口径)。
5. **screenshot 200 路径**:AIK_DESKTOP_SCREENSHOT=0 恒 503(黄金分支已逐字节);
   200 路径需真 playwright+chromium,设计 §3 明示只做形态断言,本批未录。
6. **P1/P2(theme/wallpaper POST)**:任务书七套清单未列,已作为 core S3 场景
   补录(声明为超出清单的增补,14 步全覆盖)。

## 9. 自检(全部通过)

1. **向量可解析**:7/7 双端 `json.loads` OK(宿主与 L1 各跑一遍
   `check_dt_vectors.py`,SELF-CHECK PASS;脚本随 rec/ 交付)。
2. **双端一致**:7 文件 sha256 逐文件核对,宿主 = L1(§1 表)。
3. **L1 仓库干净**:`git -C ~/aikernel-repo-alpha11 status --porcelain` 输出空;
   `desktop/` 下无 `__pycache__`(python3 -B,全程只读)。
4. **无真实密钥**:7 向量 grep,`PLACEHOLDER-KEY-NOT-REAL` 共 3 处(均为字面
   占位符:两份 model.toml 证据 + meta 声明);无任何真实 key/token/password 值。
5. **冻结时间抽查**:§2、§7——全部 2026-04-01 时段,断言通过。
6. 未碰 ⟨ADDR-1⟩;未读 VM model.toml;未写任何 C;全程单路并发。

---


## 原件：T6B-REPORT.md（2026-11-03）

# T6B 报告:desktop/server.py 非 chat 部分 C 化(dtjson/dthttp/dtstate/dttheme/dtapps/dtstatic/desktopd)

> 2026-11-03 · 实现智能体 T6b · 参考基线 = L1 `~/aikernel-repo-alpha11/desktop/server.py`
> (sha256 `7c50ba21…`,2,172 行,全程只读) · L1 = ⟨USER@HOST-1⟩(Ubuntu 22.04,gcc 11.4.0)
> 行为依据 = T6a 六套向量(core/static/stateops/windows/apps/vm)+ T6-SURVEY;向量与摸底冲突处一律以向量为准。

## 1. 交付物

- **L1 `~/aikernel-repo-alpha11/agent/ai/desktop/`**(全新,`git status` 仅此两新路径):

| 文件 | 行数 | 职责 |
|---|---|---|
| desktopd.c | 2,436 | main:旗标解析(`--frozen-now/--frozen-random`)、env 校验(中文报错 rc=1)、ensure_state、两条启动日志 + `LISTENING <port>`、vm_housekeeping、do_GET/do_POST 全路由分发(含 vm disabled 六路由、power、screenshot 503、chat 纯存储路由) |
| dtcore.c | 1,376 | 冻结时钟(time/time_ns/strftime)+ 定序随机、日志、八把锁 + stats 锁、UTF-8 码点工具、Python 值语义(truthy/str/strip)、文件 IO、MD5 + SHA-256、POSIX normpath/abspath、unquote、五张正则表 |
| dtjson.c | 566 | `dt_json_dump_default`(python 默认分隔符 `", "`/`": "`)、`dt_json_dump_indent2`(indent=2)、DOM 构造/setdefault/深拷贝、原子写(两种模式) |
| dtstate.c | 955 | ensure_state 种子、load/save desktop(六键 setdefault)、_desktop_snapshot(z 升序稳定)、_focus_window/_top_focus/_window_launch(geometry 公式)/_window_text_append(4096 码点)、notifs 条目、pin 状态机、chats 读改写(≤200)、sessions(meta 断链语义 + last 降序稳定排序) |
| dttheme.c | 417 | _BASE_THEMES 内嵌色板、load_theme 自愈(修补/整体植入/setdefault/脏重写 tmp+replace+后 chmod)、save_theme(先 chmod)、list_wallpapers(>10240)、build_custom_theme(混色系数 + banker's rounding + wallpaper_file 补尾) |
| dtapps.c | 607 | .desktop 解析(NoDisplay/Hidden/无 Name 跳过)、freedesktop 图标链(Yaru/hicolor/Adwaita/Humanity/gnome × 512→32 × png/svg/xpm → 无尺寸兜底 → pixmaps)、复制(src mtime 新才复制)、gen 四扩展兜底、zh 映射(_meta 弹出 60s 缓存)、<5 合并 catalog(virtual/source 补尾、重复 id 跳过)、120s 缓存 |
| dtstatic.c | 113 | mimetypes 内建表(录制实测:**.js=text/javascript、.xyz=chemical/x-xyz**、未命中 octet-stream)、unquote→normpath 双 root 防穿越(icons/ 前缀加查 STATE_ROOT) |
| dthttp.c | 605 | acserv 模式 HTTP 壳:listen/accept 拆分(两条日志之间 bind)、每连接 detached 线程、keep-alive、恒 Content-Length、头序 Server→Date→Content-Type→Content-Length→Cache-Control、py3.10.12 501 模板逐字节(Connection: close)、未捕获异常=关连接 |
| Makefile | 58 | 照 autocondense:wildcard dt*.c 入库、tests/ 通配、`make test`、BINS=desktopd、链 ../store/libaikstore.a;**新增 -MMD -MP 头依赖追踪**(本次踩过陈旧 .o 坑,详见 §6) |
| tests/test_dtjson.c | 163 | 21 断言:三模式黄金串(中文/转义/控制字符)、dtoa(0.52/34.2/1.5/20.0/0.042)、码点计数/截断、md5/sha256 已知向量、truthy/pystr |
| tests/test_dtstate.c | 417 | 42 断言:theme 自愈两态、build_custom_theme 向量黄金色(#0d1422/#142039/#162239/#1c2c4d/#2b57d9/#7a9cff/三段渐变/键序)、launch geometry/z/focus-only、4096 上限、snapshot、pin 三警告 + 定序随机、notifs 105→100 丢尾 vs 100+1 保尾、notif 条目键序(冻结 time_ns) |

- **L1 `~/aikernel-repo-alpha11/agent/ai/include/desktop/`**:dtcore.h(167)/dtjson.h(72)/dtstate.h(72)/dttheme.h(31)/dtapps.h(18)/dtstatic.h(20)/dthttp.h(47),共 427 行。
- **重放器** `parity/replay_dt_http.py`(宿主真身 = `work\refactor\parity\replay_dt_http.py`,scp 同步至 L1 `~/aikernel-longterm/parity/`,双端 sha256 前 16 位一致:`43c561578dde899f`):真实 TCP 差分重放向量(默认六套,可传 `向量名…` 选择、`向量名:场景名` 只跑单场景、`--negative` 只做负向),沙箱与录制同构(场景规格取自 parity/rec 录制台架,BASE A=参考树只读直指/BASE B=整树拷贝+base_b_data 四件套,fixture .desktop 内嵌的录制期绝对路径重映射到本次沙箱),env 按录制 env 重建仅重映射沙箱三路径,端口复用录制值(bind 失败回落随机端口并归一 health.port),C 进程加 `AIK_DESKTOP_BASE`(C 侧新增 env,参考侧无,不影响差分)+ 冻结旗标;chat 向量已支持 pre_chats 预置与本地 LLM mock(端口不同则重写 model.toml + 归一 /api/model base_url,供 T6c)。
- 合计 8,122 行(desktop/ 含测试与 Makefile)+ 427 行头文件。

## 2. 重放结果(六套全绿,最终完整跑)

```
=== make clean all ===        0(零告警零错误,-Wall -Wextra -Werror)
=== make test ===             test_dtjson: PASS / test_dtstate: PASS(共 63 断言)
=== replay 六套 + 负向 ===
  core     全绿:37 步 / 156 文件(S1 19 步+S2 4 步+S3 14 步;另 E1-E4 env_exit rc+stderr 逐字节 PASS)
  static   全绿:20 步 / 168 文件
  stateops 全绿:38 步 / 172 文件(notifs_single/notifs_bulk/pin_flow/seed_default_A/seed_baseb_B)
  windows  全绿:52 步 / 264 文件(window_lifecycle 50 + close_multi 2)
  apps     全绿:9 步 / 55 文件(scan_a 6 + scan_b 3)
  vm       全绿:14 步 / 60 文件(vm_disabled)
  REPLAY PASS: 6 套向量,170 步,875 文件比对全绿;负向检出
```

每步比对项:状态码、响应头(Server/Date **值**归一,其余含顺序全比;Content-Length 按重写后期望体长重算——归一白名单 §7 的路径重写所致)、body 逐字节(仅白名单归一)、`files_after`(b64 逐字节 / .png 只比 sha+size)、状态根无多余文件、目录集合一致、`tmp_leftovers` 为空、conn_closed 步骤(未捕获异常)期望连接被关、env_exit 场景 rc+stderr 逐字节(E1-E4 四条中文报错)。

归一白名单实际启用项(仅 T6A-REPORT §7):①Server/Date 头值;②health.state_root(重放沙箱路径替换;port 复用录制值,同机可比,未触发归一);③/api/stats 标量+hist(两边解析后替换 `<N>` 再按各自键序重串,键序仍受比);⑤power.logind_seats(两边替换 `<B>`;L1 实际两侧同为 true);⑧logs 不比。④took_ms 已实现正则归一(冻结下两版同 0,本六套不涉及);⑥⑦为输入侧/附证,不入响应字节比较。

**负向对照**(差分器有牙,每套跑完单独执行):对末套首个带 body 的步骤(vm_disabled 的 vm_ai)篡改期望体末字节重放整链,检出:
```
PASS 负向对照(body 篡改被检出):步骤 vm_ai:body 不一致:byte 105
```
未篡改时该步逐字节通过(即检出依赖真实差异,非误报)。

## 3. 关键行为对齐记录(全部有向量背书)

- **实测推翻摸底的三处**已按向量落实:.js→`text/javascript`、.xyz→`chemical/x-xyz`、裸 `?refresh` 被 parse_qs 丢弃(仅 `?refresh=1` 强制重扫;同理 `?fallback=` 空 → 404)。
- env 契约:E1-E4 中文报错逐字节(`AIK_DESKTOP_PORT 必须是整数`/`越界: 70000`/`与 AIKernel 既有端口冲突`/`AIK_DESKTOP_BIND 只允许 loopback: '0.0.0.0'`,注意 %r 单引号),rc=1,stdout 无输出(退出先于任何日志);BASE_DIR 从 `/proc/self/exe` 解析,`AIK_DESKTOP_BASE` 可覆盖(重放器用);`AIK_DESKTOP_ROOT` 未设回落 `<BASE>/data`。
- 冻结:`--frozen-now 1775000000` + `--frozen-random`(定序 0.042/0.123/…;`time_ns = epoch*1e9 + 第n次*1e6`;time() 为 **int 语义**——录制 shim 返回 int,故 pin `lock_until` 写出 `1775000030` 而非 `.0`);START_TS 在冻结之后计算(先 set 再 paths_init)。启动 stdout = 与参考 main 逐字节同文的两条日志 + `LISTENING <port>`(C 侧新增)。
- 响应壳:头序与 `_send` 一致;JSON 路由 `application/json; charset=utf-8` + 默认分隔符 dumps;`Cache-Control: no-store`(JSON/静态 404)/`public, max-age=300`(静态命中);静态 Content-Type 无 charset;写 body 吞 EPIPE。
- 501 模板:py3.10.12 HTML 逐字节(仅方法名代入),头序 Server→Date→Connection: close→Content-Type: text/html;charset=utf-8→Content-Length,响应后关连接;非 GET/POST 一律 501。
- 未捕获异常等价类:`{"custom": ["x"]}`(真值非对象)等 → C 直接关连接(core S1 第 19 步 conn_closed 验证通过);请求体解析为非对象(list/标量)同理。
- 状态文件:write_state_json = indent=2 无尾换行 + tmp(无 pid)+ 先 fchmod 0600 + rename;load_theme 自愈 = tmp+replace **后** chmod(照参考顺序);meta.json 非原子直写 + 写后 chmod;chats/notifs 裸数组默认分隔符原子写。desktop.json 六键 setdefault 键序、focus 后 `focused` 键追加尾部、窗口惰性键 `last_modifiers`/`updated` 追加尾序(逐字节验证于 windows 全 52 步 files_after)。
- notifs 不对称:整表 `[:100]` 丢尾(105→100 丢 t101-105)、单条 `[-100:]` 保尾(100+1→100 丢 t001)——两分支同向量对照通过。
- pin:salt=md5(str(random))[:12]、hash=sha256("salt:pin")、键序随文件演变({enabled,salt,hash,fails,lock_until} → clear 后 {enabled,fails,lock_until} → 再 set 时 salt/hash **追加尾部**)、3 错锁 30s(fails 归 0)、clear 弹 hash/salt——stateops pin_flow 17 步逐字节。
- theme 自愈两态(局部:有 bg 的残缺 dark 保留原样、缺的补入、current 保留;全损:整体植入 1424B 与种子逐字节同)与 build_custom_theme 全部混色值(core S3 14 步)。
- apps:图标复制链(绝对路径 Icon → STATE_ROOT/icons/apps/alpha-demo.png,sha=fixture png)、gen 兜底(info→/static/icons/gen/info.png)、zh 命中(TeXInfo 文档)、`?refresh=1` 后 6 项、BASE B 4 真实 + 7 目录项(1 重复 id 跳过)= count 10、virtual/source 补尾、二次调用逐字节一致。
- vm disabled 六路由 + power(恒 501,logind_seats 归一)逐字节;`/api/vm/act` 恒 403 固定中文文案。
- 并发:desktop/theme/chat/apps/zh/screenshot/vm/log 八把 + stats 一把,锁序 _DESKTOP_LOCK→_THEME_LOCK(/api/windows、/api/apps/launch);每连接线程 + keep-alive(dthttp)。
- 限额:message 2000/history 40/窗口文本 4096/input 4096/clipboard 65536/notifs 100/PIN 4-8/title 40/tag 24/title 80/body 400/chats 200 全部按码点计数落实(windows 向量 65536 剪贴板、4096 灌满等步骤背书)。

## 4. 有意差异 / 已知限制清单

1. **chat 主体归 T6c(占位声明)**:`POST /api/chat` 返回 501 `{"ok": false, "error": "chat POST: T6c"}`、`GET /api/chat?fallback=<非空>` 返回 501 `{"ok": false, "error": "chat fallback: T6c"}` 占位——意图解析/LLM/demo_reply/动作抽取归 T6c。chat 纯存储路由(new/rename/delete/history/sessions)本批已按 server.py 实现(含 meta 文件解析为非列表即中断 sessions 循环、last 降序稳定排序等细节),并用 chat.vectors.json `sessions_and_files` 场景中首个 POST /api/chat 之前的 6 步做了对拍验证:sessions_sorted(含 meta 断链后的会话集合)/history×4/chat_new_frozen_sid(冻结 sid `20260401-073320-4ab355`)**响应逐字节 + 每步 files_after 逐字节全过**(一次性脚本 `/tmp/chat_storage_check.py`,终态不比——录制终态含 T6c POST 写入)。整套 chat 向量由 T6c 用同一重放器跑 `python3 replay_dt_http.py chat`(已支持 pre_chats 预置、LLM mock 本地起服 + 端口回退时重写 model.toml 并归一 /api/model 的 base_url、`向量名:场景名` 过滤)。
2. **vm enabled 路径**:AIK_DESKTOP_VM 开启时 vm 路由返回 501 占位 `vm enabled: T6c`(六套向量全为 disabled,未受影响)。
3. **screenshot**:C 无 playwright,`screenshot_backend()` 恒 unavailable → 非 factory 模式也回 503(形态同 factory,SCREENSHOT_MODE 代入实际 env 值)。503 黄金分支逐字节;200 路径按设计 §3 留 T7 形态断言。
4. Server 头值为 `AIKernel-IMG1/1.0`(无 Python 版本串);Date 头实时 GMT——两者在归一白名单。
5. `LISTENING <port>` 启动行为 C 侧新增(供重放器取端口),不进差分。
6. 未覆盖边缘的简化(向量未触及,如实声明):窗口对象缺 `text` 键时 Backspace/Delete 视 changed=0(参考 KeyError 关连接);sessions 的 `last` 为非字符串 ts 时排序键取 ""(参考 TypeError 关连接);/api/stats `/proc` 读失败分支填默认值(参考同);str(list/dict) 的 repr 引号规则简化为恒单引号(仅错误文案路径)。

其余无差异:六套 170 步响应逐字节 + 875 文件比对全绿。

## 5. 自检

1. `make -C agent/ai/desktop clean all` 后非命令行输出 0 条(-Wall -Wextra -Werror 零告警;Makefile 带 -MMD -MP 头依赖,杜绝陈旧 .o);`make test` 两测试 PASS(63 断言)。
2. 重放六套 170 步 0 fail + 负向检出(§2)。
3. `git -C ~/aikernel-repo-alpha11 status --porcelain` 输出仅:
```
?? agent/ai/desktop/
?? agent/ai/include/desktop/
```
未改任何既有文件(desktop/ 参考树、autocondense/、store/、smehttp/、tests/run_all.sh 均未触碰;未 git add/commit)。收工前 `make clean` 已执行,desktop/ 树内仅 *.c + Makefile + tests/*.c。
4. 重放器与录制台架消费的 ~/aikernel-longterm/parity/{rec,vectors} 未修改;参考树 desktop/ 全程只读。
5. 未碰 ⟨ADDR-1⟩;密钥零出现(model.toml 由重放器按向量 fixture 还原,`PLACEHOLDER-KEY-NOT-REAL` 为字面占位符)。
6. 构建全程 `flock /tmp/aik-build.lock`;单路并发。

## 6. 过程记录(踩坑,供 T6c/T7 借鉴)

- Makefile 无头依赖导致陈旧 .o 掩盖真实状态(库内 dtapps.o 为旧版,行为与源码不符),clean 构建暴露后已加 `-MMD -MP` 并全量重编;此后重放才反映真实代码。
- SHA-256 初版误用左旋(MD5 左旋正确、SHA-2 应右旋),单测 md5/sha256 已知向量即时抓住——哈希自实现必须有已知向量单测。
- `time.time()` 冻结 shim 返回 **int**,锁定期 `lock_until` 因此无 `.0`;C 侧 dt_time() 按 long long 对齐。
- 重放器对期望体的路径/端口重写会改变体长,Content-Length 头须按重写后体长重算;归一路径(stats/power)先归一再比长度。
- parse_qs 空值丢弃需同时作用于 presence 判断(`?fallback=` 与 `?refresh` 均无效果);unquote 先于 normpath(%2e%2e 解码后仍被拦)。

---


## 原件：T6C-REPORT.md（2026-11-03）

# T6C 报告:desktop chat 主体 + VM enabled 路径 C 化

> 2026-11-03 · 实现智能体 T6c · 参考基线 = L1 `~/aikernel-repo-alpha11/desktop/server.py`
> (sha256 `7c50ba21…`,2,172 行,全程只读) · L1 = ⟨USER@HOST-1⟩(Ubuntu 22.04,gcc 11.4.0)
> 行为依据 = T6a 七套向量(chat 6 场景 59 步含 LLM mock 证据)+ T6-SURVEY §1.2-P10/§3.4;
> 向量与代码冲突处一律以向量为准。

## 1. 交付物(L1 `~/aikernel-repo-alpha11/agent/ai/`,git status 仅两允许路径)

| 文件 | 行数 | 职责 |
|---|---|---|
| desktop/dtchat.c | 2,443 | 9 条正则意图表(码点级手写匹配器,re.I 仅 ASCII、`.` 不跨 \n、`.{m,n}` 按码点、`(?<![A-Za-z0-9_])vm(?!…)` 环视)、ACTION_ALIASES(9 别名键序照抄)、match_open_app(`(?:打开|启动|运行|帮我开|launch|open)\s*(.{1,24}?)\s*[。.!]?\s*$` 惰性捕获 + _OPEN_STOP 12 词拦截 + 19 组中文别名 + 精确名/子串)、call_llm(model.toml 现读→无 key 不出网;forwarder→direct;请求体键序 `model,messages,temperature,max_tokens,stream` **ensure_ascii 转义**(\uXXXX 小写+代理对);取 choices[0].message.content)、上下文组装(服务端持久 20 条优先/800 码点截断/客户端末 6 条)、`[[...]]` 抽取(DOTALL 惰性首个 + json.loads 严格 trailing 拒绝 + sort_keys 签名去重 + 保持 LLM 键序 + 标签剔除)、demo_reply(全部分支文案逐字 + read_proc_stats 实况 + VM 关闭态固定文案)、POST /api/chat 与 GET ?fallback= 路由(message strip 空 400 无 ok 键、2000 码点静默截断、session 非法回落 default、user/assistant 双写、响应键序 reply/actions/source/took_ms/session);read_proc_stats/read_model_conf 自 desktopd.c 移入 |
| desktop/dtvm.c | 1,358 | VM enabled 全路径:**凭据** ~/.aikernel/vm138.conf k=v 逐行(缺省 138/root/空;password 只经 SSHPASS 环境变量给 `sshpass -e`,绝不进 argv/日志);**快照** = 每次独立 `sshpass -e ssh -o… <user>@<host> '<命令串>'`(命令串与 server.py:1024-1027/1074-1076/642-645 逐字一致,ConnectTimeout=8,双管道 poll,16s 总 deadline);ai/aiops 输出按 `---` 分段 + 正则表解析(enabled:/runtime_state:/name=…version=…source=…state=/cpu\d+: emitted=/dropped= 求和/遥测行 7 字段 re.match 前缀匹配);**隧道** = `ssh -N -L 18761:127.0.0.1:8761` 子进程 + ExitOnForwardFailure/ServerAliveInterval=30 + 本地端口就绪轮询(≤8s,近似 paramiko connect 完成语义);**vm_api** = 明文 `http://127.0.0.1:18761` GET + Bearer token(token经独立 SSH `cat /etc/aikernel/api-token` 现取不缓存;错误映射 `HTTP <code>`/`no token`/`tunnel failed: <ExcType 等价物>`);空闲 120s housekeeping SIGTERM 关闭;status/sandbox 双分支(chat 路径用) |
| desktop/desktopd.c | 2,203 | T6b 2,436 行基础上:去 chat/vm 501 占位,接线 dt_route_chat_post/dt_route_chat_fallback/route_vm_enabled(ai/aiops/status 快照直发 + tools 透传/502);read_proc_stats/read_model_conf/dt_resp_* 移出;housekeeping 挂 dt_vm_housekeeping_tick;main 增 https_init() |
| desktop/dthttp.c | 636 | +dt_resp_json/dt_resp_json404/dt_resp_static 三便捷构造(自 desktopd.c 移入,行为不变;测试二进制链库需要) |
| desktop/dtcore.c | 1,388 | +g_cfg.vm_conf 路径(~/.aikernel/vm138.conf,paths_init 追加计算,8 行) |
| desktop/tests/test_dtchat.c | 673 | 87 断言(见 §3) |
| desktop/Makefile | 78 | +cloud/http http_client.o(源码只读引用,对象编入本目录,**不写 cloud/**)+ third_party/mbedtls 三静态库链接 + `-I../cloud` + `CFLAGS_HTTP`(-I.. -Imbedtls/include -DCONFIG_AI_STREAM_MODE -DMBEDTLS_CONFIG_FILE="config/mbedtls-trim.h",照 agent/ai/Makefile) |
| include/desktop/dtchat.h / dtvm.h | 89 / 70 | 公共接口 |
| include/desktop/dtcore.h | 168 | +vm_conf 字段 |

宿主侧:`work\refactor\parity\replay_dt_http.py` 更新(见 §5,双端 sha256 一致
`1f1d819366415b30…`);本报告。

全部文件宿主暂存区 `work\refactor\t6c\` 与 L1 逐字节一致(sha256 抽核,§8)。

## 2. chat 重放:6 场景 59 步全绿(收工完整跑,make clean 后从零构建)

```
=== make clean all ===        0(零告警零错误,-Wall -Wextra -Werror,含 http_client.o)
=== make test ===             test_dtchat: PASS(87 断言)/ test_dtjson: PASS / test_dtstate: PASS
=== replay chat ===
  intents_demo        16 步 / 100 文件比对 PASS(意图 9 规则/别名/mega 截 4/VM 关闭态附文/400 空消息)
  open_app_demo        5 步 /  36 文件比对 PASS(别名→id 子串/name_zh 精确/无匹配)
  llm_ok              10 步 /  82 文件比对 PASS(单标签/多标签坏 JSON/非字典惰性/无 action 键/
                              意图去重/客户端末 6 条 800 截断/服务端历史优先/session 回落/
                              POST ?fallback 强制 demo)+ llm_mock_seen 9 条逐字节断言 PASS
  llm_nokey            2 步 /  16 文件比对 PASS(无 key 不发任何请求;mock 0 条即证据)
  llm_500              1 步 /  12 文件比对 PASS(forwarder 500→direct→demo 兜底)
  sessions_and_files  25 步 / 334 文件比对 PASS(2000 截断/200 条上限/存储路由回归/
                              GET fallback×3 + 空值 404 + 无 query 404)
  => chat 全绿(59 步,580 文件)
=== 七套全量(收工状态,从 clean 构建)===
  core 37+4env_exit / static 20 / stateops 38 / windows 52 / apps 9 / vm 14 / chat 59
  REPLAY PASS: 7 套向量,229 步,1455 文件比对全绿;负向检出
```

**llm_mock_seen 断言(本次新增)**:llm_ok 场景重放后,C 侧实际发出的 9 个请求体与录制
逐字节一致——证明键序 `{"model","messages","temperature","max_tokens","stream"}`、
`0.6/500/false` 值、ensure_ascii 转义(\u4f60… 小写)、python 默认分隔符、上下文组装
(system 467 码点 + 服务端末 20 条 800 码点截断 / 客户端末 6 条)全部与参考侧相同。
Authorization 头不比较(密钥红线,仅存在性)。

**负向证据**:
```
PASS 负向对照(body 篡改被检出):步骤 empty_message_400:body 不一致:byte 25
```
(chat 并入默认集后,负向自动以 chat 首个带 body 步骤为目标;`python3 -B
parity/replay_dt_http.py chat --negative` 亦可单独执行,同检出。)

## 3. 单测(test_dtchat.c,87 断言 PASS)

- 意图表逐条 22 条(变粉/暗色/dark mode/亮色浅色去重/显示应用/show apps/应用列表/
  切到桌面/回到对话/隔离区/看看vm/aikernel api/系统状态/status/内存/vm+状态双意图/
  你好/切换/svm/vmx 环视负例/mega 8 取 4);
- match_open_app 12 条(设置/终端/计算器别名、阿尔法演示 name_zh、Demo Settings 英文
  精确(含大小写)、系统设置前缀剥离、无匹配、应用/应用抽屉/主题泛指词拦截、浏览器别名
  无应用);
- 动作抽取 9 条(单标签、多对象坏 JSON 忽略、坏 JSON 忽略、无 action 键、非字典惰性组
  `[[["x1","x2"]]]` → 回复剔成 "] 数组…"、与既有意图去重、**保持 LLM 键序**
  `{theme,action}` 追加、无标签)+ canon 签名 sort_keys 等价;
- endpoint 拼法 4 形态(/v1、/v1/、裸域、子路径)+ rstrip;
- 上下文组装 10 条(服务端优先/[-20:] 首末核对/客户端末 6 条 + system 角色滤除/
  900 码点截 800/非 dict 存档条目 → crash=1 关连接等价);
- demo_reply 7 条(默认文案逐字/show_apps 计数/状态块首尾形态/VM 关闭态逐字/
  双动作空格 join/open_app 定位文案);
- 系统提示 467 码点 + LLM 请求体 ensure_ascii 黄金串
  (`{"model": "test-model", "messages": [{…"\u4f60\u662f"…}], "temperature": 0.6, …}`);
- dtvm 9 条(四条命令串逐字、ai fixture 解析黄金 dump(enabled/runtime/model/state/
  emitted=30/dropped=3/load 0.52/mem 15.6)、"/proc/ai 不可读" 分支、aiops fixture
  (decisions_size/raw/empty/2 事件/total)、sandbox 空态两例)。

## 4. cloud/http 链接方式与 proxy 结论

- **链接**:`desktop/Makefile` 将 `../cloud/http/http_client.c` 编为**本目录** `http_client.o`
  (源码只读引用,不写 cloud/),与 dt*.o 一起入 libaikdesktop.a;desktopd 与全部测试链接
  `../third_party/mbedtls/library/lib{mbedtls,x509,crypto}.a`(仓库已构建产物,未重建)。
  编译参数照 agent/ai/Makefile:`-DCONFIG_AI_STREAM_MODE`(打开 https_post_stream SSE 段,
  **必须**——无此宏该符号不存在,已实测)+ `-DMBEDTLS_CONFIG_FILE="config/mbedtls-trim.h"`
  + `-I.. -I../third_party/mbedtls/include`;cloud/ 目录零改动,git status 佐证。
- **proxy 结论**:`grep -i proxy http_client.c` 零命中——**不认 https_proxy/http_proxy**。
  后果:llm_500 场景录制侧用 `https_proxy=http://127.0.0.1:1` 让 direct 尝试即时失败;
  C 侧 direct 尝试**真实出网**(实测 L1 可达 api.deepseek.com:443,TLS 握手成功,
  占位 key `PLACEHOLDER-KEY-NOT-REAL` 被服务端 401 拒):
  `[07:33:20] LLM direct(https://api.deepseek.com/v1/chat/completions) 失败: HTTPError`
  → 双失败 → demo 兜底,**响应与录制逐字节一致**(source=demo、frozen took_ms=0)。
  差异仅为「direct 尝试真实发生 + 一次占位 key 出网请求」,列入 §6 有意差异。

## 5. 重放器改动(宿主真身改后 scp 同步 L1,双端 sha256 一致)

1. `norm_chat_stats_bytes/pair`(T6A §7-3 白名单落地):`/api/chat` 响应体与 chats
   files_after 中 demo 实况行 `load <F> / <N> cores, up <F>h`、`mem used <F>% of <N> MB`
   的时变数值两侧同样归一(键序与其余字节仍逐字节比);
2. `compare_files_after(…, norm=)`:chat 向量的 chats 文件按归一后字节比较(仅 b64 项;
   sha/size 在归一路径下不再可比);
3. **llm_mock_seen 断言**:场景含 `llm_mock_seen` 且 mock 起动时,断言 C 侧 mock 收到的
   请求数与每个请求体逐字节等于录制(§2);
4. `SETS_DEFAULT` 增补 `chat`(七套;负向对照随之以 chat 为目标,满足"给 chat 加篡改
   用例"要求),头注释更新。

## 6. 有意差异 / 已知限制

| # | 项 | 口径 |
|---|---|---|
| 1 | direct LLM 尝试真实出网 | http_client 不认 proxy;占位 key 被 401 拒,最终响应逐字节一致(§4 实测);录制侧为本地死代理快速失败 |
| 2 | LLM 并发串行化 | mbedTLS 共享 ctr_drbg 非线程安全,call_llm 出网加互斥;响应内容不变(向量顺序执行不受影响) |
| 3 | LLM 超时近似 | python timeout=25s 每次(连接+读);C https_set_timeout(25,25) 连接/读分开计,总时长可略超 |
| 4 | vm 错误类名映射 | ssh 子进程 stderr 分类映射:Permission denied/Auth→AuthenticationException、timed out→socket.timeout、Could not resolve→gaierror、Connection refused/No route→OSError、其余 SSHException(附 exit code);与 paramiko 异常类名近似等形,非逐字 |
| 5 | 隧道就绪语义 | paramiko connect() 返回即隧道可用;C 为 ssh -N 子进程 + 本地端口就绪轮询 ≤8s;超时/子进程退出 → "tunnel failed: SSHException: …" |
| 6 | ssh exec 超时 | python connect(8)+exec(8);C 统一 16s 总 deadline(poll 双管道);正常命令秒回,边界行为近似 |
| 7 | vm enabled 未逐字节差分 | 参考侧无法在 L1 无害起真 SSH 靶(设计 §3 原口径),本批以"真实子进程实现 + 纯解析单测 + 命令串断言 + 不可达烟测"验收,差分留 T7 qemu |
| 8 | mem_used_pct 修正 | T6b read_proc_stats 曾把 round(x,1) 截成 INT(被 stats <N> 归一掩蔽);本次移入时改回 NUM(round 后浮点),/api/stats 仍经归一全绿,demo_reply %.1f 语义与 python 对齐 |
| 9 | str.lower 近似 | ASCII tolower(中文无大小写;İ 等 Unicode 特例不支持,沿用 T6b 口径) |
| 10 | took_ms/LLM took 日志 | dt_time 为 int 秒语义(T6b 冻结口径),非冻结运行下 took_ms 粒度为秒;冻结重放下两版同 0 |
| 11 | 遥测行 splitlines | 按 \n(+去尾 \r)切行;python splitlines 另认单独 \r/\x0b 等,VM 遥测实际为 \n 行,近似 |
| 12 | load 段空时 | python split()[0] IndexError → 异常形;C 落 "0" → 0.0(loadavg 恒有内容,向量不覆盖) |

## 7. VM enabled 能力边界(如实声明)

- **已真实实现**(无桩、无短路):凭据解析(password 只走 SSHPASS env)、独立 SSH exec
  快照(命令串逐字)、输出解析(纯函数 + 单测黄金 dump)、隧道子进程生命周期(懒启动/
  就绪轮询/120s 空闲 SIGTERM)、本地明文 vm_api GET + Bearer、token 独立 SSH 现取、
  housekeeping 挂接、desktopd 四路由接线(ai/aiops/status/tools)。
- **烟测证据(AIK_DESKTOP_VM=1,138 无路由 → 失败路径真跑)**:
  `/api/vm/ai|aiops` → `{"reachable": false, "error": "OSError: ssh: connect to host
  ⟨ADDR-1⟩ port 22: No route to host "}`;`/api/vm/status|tools` → `tunnel failed:
  SSHException: tunnel ssh exited`;chat get_vm_status → enabled 分支文案 + 不可达附文 +
  断隧道;日志全程无 password。
- **未覆盖**(留 T7 qemu,设计 §3):对真 SSH 靶的逐字节差分、隧道数据面转发、
  vm_api 成功路径(/health//sense//tools 200 透传)在真靶上的验证。desktopd disabled
  分支一字未动,vm 向量 14 步在收工全量中仍逐字节绿。

## 8. 自检

1. `make -C agent/ai/desktop clean all`:0 告警 0 错误(-Wall -Wextra -Werror,
   http_client.o 同 flags 含 -Werror);`make test` 三套 PASS(87+21+42 断言)。
2. 七套向量从 clean 构建全量重放:229 步 / 1455 文件全绿 + 负向检出(§2)。
3. 宿主暂存 `work\refactor\t6c\` 与 L1 对应文件 sha256 逐一致(dtchat.c
   `8af74c6b…`/dtvm.c `5bcf92…`/desktopd.c `48eea6a…`/dthttp.c `4037aa…`/
   dtcore.c `9b9b5a8a…`/test_dtchat.c `57972bc…`/Makefile `d77a703b…`/
   dtchat.h `78274a9…`/dtvm.h `77b947c…`/dtcore.h `ff0588a…`)。
4. `git -C ~/aikernel-repo-alpha11 status --porcelain` 输出仅(收工 make clean 后):
```
?? agent/ai/desktop/
?? agent/ai/include/desktop/
```
   未改任何既有 tracked 文件;cloud/、desktop/(Python 参考)、autocondense/、store/、
   parity/rec、向量零触碰;未 git add/commit。
5. 未碰 ⟨ADDR-1⟩(其 SSH 端口无路由,烟测失败路径为真实结果);
   全程占位密钥 `PLACEHOLDER-KEY-NOT-REAL` / `PLACEHOLDER-NOT-REAL`,无真实凭据落任何文件或日志。
6. 构建全程 `flock /tmp/aik-build.lock`;单路并发;L1 会话一次一条命令。

## 9. 过程记录(踩坑,供 T7 借鉴)

- `http_client.c` 的 `https_post_stream` 在 `#ifdef CONFIG_AI_STREAM_MODE` 段内
  (http_client.c:780-1258):不带该宏编译则符号不存在且**零告警**(头文件照常声明)。
  链接 desktop 自有对象时必须 `-DCONFIG_AI_STREAM_MODE`。
- python `json.dumps` 默认 ensure_ascii=True:LLM 请求体里中文是 `\u4f60` 转义——
  响应体(ensure_ascii=False)与请求体转义策略**不同**,C 侧需要两套转义器;
  重放新增的 mock 请求体逐字节断言就是为此设的牙。
- `[[{"a":1},{"b":2}]]` 双对象标签在参考侧是 json.loads 失败(trailing data)→ 零动作,
  不是"解析前两个";惰性组 `(.+?)` 在 `[[["x1","x2"]]]` 处截在首个 `]]`,
  回复剔成 "] 数组…"——两条都被向量锁死,C 的字节扫描须精确复刻。
- canon 签名排序后取值必须按键索引(dt_get)而非原下标——单测首抓(值串位);
  extract 的 dict 单元素候选是 inner 本体,aik_json_at 只作用于 ARR(单测次抓)。
- route 内 `source` 曾直接指向 lr DOM 字符串,lr 释放后悬垂 → 响应偶发 "reply" 字样;
  跨 DOM 生命周期的字符串一律 strdup。
- dt_time() 为 int 秒(T6b 冻结口径):非冻结下 took_ms 粒度受限,已列差异 #10。

---


## 原件：T6-LOG.md（2026-11-03）

# T6 执行日志（desktop）

## 2026-11-03 — T6 摸底 + 设计

- 参考树：L1 `~/aikernel-repo-alpha11/desktop/`（@ `253b6fe`）拉只读副本
  `_ref-desktop/`（排除 icons/wallpapers 大图，另有 66 文件全量 sha256 清单
  `MANIFEST-full.txt`）。server.py 2,172 行，sha256 `7c50ba21…`。
- 摸底智能体产出 `T6-SURVEY.md`（约 570 行）：GET 21 支 + POST 18 支 = 39 分支、
  状态文件规格、19 项确定性盘点、8 锁模型、24 条 C 化风险。
  **亲验通过**：路由计数（`path ==`/`u.path ==` 分别点数 21/18）、`VM_ACT_WHITELIST=set()`
  恒 403（server.py:426,1808）、power 恒 501、`write_state_json`（indent=2 无尾换行、
  `tmp = path + ".tmp"` **无 pid 后缀**、先 chmod 再 replace）、Delete 键=删末字符、
  **`desktop/data/` 在 L1 仓库与 git 均不存在**（66 跟踪文件=MANIFEST 数）——data/ 四件套
  只在出厂镜像里，录制用「默认种子」+「沙箱补种」双路径覆盖。
- 设计定稿 `T6-DESIGN.md`。关键决策：
  1. **LLM/TLS 不引新依赖**：复用 `agent/ai/cloud/http`（mbedTLS 自有客户端
     `https_post`，仓库已内置 third_party/mbedtls）；
  2. **VM enabled 路径** = `sshpass -e ssh` 子进程（L1 有 /usr/bin/sshpass；
     libssh 只有运行库无头文件；出厂默认 VM=0，enabled 逐字节差分留 T7 qemu）；
  3. **C 布局** `agent/ai/desktop/`：desktopd/dthttp/dtjson/dtstate/dttheme/
     dtapps/dtchat/dtvm/dtstatic；
  4. **录制 = in-process import + sys.modules["time"/"random"] 冻结 shim**
     （exec_module 前替换、加载完恢复——server 模块全局持有 shim，START_TS 在
     import 期即冻结；比事后归一强）；epoch 1775000000 / TZ Asia/Shanghai；
  5. LLM mock 本地假 OpenAI（base_url 指过去，api_key 字面占位符）；direct 分支
     是常量则内存补丁录制，字面量则列已知限制；
  6. 分批：T6a 录制 → T6b 核心库+非 chat 路由 → T6c chat/LLM/VM enabled →
     T6d 收口（tag `t6-desktop`）。
- 基础设施盘点（写进 T6b 派发词）：`include/store/store_json.h` 有全套
  `aik_json` DOM + 紧凑 dump + **`aik_json_dtoa`（CPython repr 等价）**——浮点
  风险直接消掉；缺 python 默认分隔符 `", "`/`": "` 与 indent=2 两种 dump 模式
  （acstate.c 有 indent 先例，dtjson 补齐）。HTTP 壳照 `acserv.c` 的
  `ac_http_server` 模式（自有 listen/accept/线程，不链 engine 耦合的 smehttp）。

## 2026-11-03 — T6a 录制 + 亲验

- 七套向量双端落盘（host `parity/vectors/desktop/` = L1 `~/aikernel-longterm/parity/vectors/desktop/`）：
  core 201,935 / static 14,003,724 / stateops 301,008 / windows 1,303,296 /
  apps 88,488 / chat 1,344,195 / vm 68,350 B，7 场景组 25 子场景 235 步。
- 向量结构升级为 `meta + scenarios[]` 二层（T5 是单场景平铺），步骤含
  `resp_headers` 原序 + `resp_body_b64` 原始字节 + `files_after`；连接被关闭的步骤
  `status=null, conn_closed=true`。
- **亲验通过**：7 文件双端 sha256 逐一对上；health built/time 两请求同值
  `2026-04-01 07:33:20`（真冻结）；pin salt 链独立重算——md5 冻结 random 序列
  `[4ab355,677738,8c1d13,d310cb,0560c2]`，最终 pin.json（set_bad_int pin=12345
  第 5 抽）`sha256("0560c27cc00d:12345")=6fa02636…` 与向量逐字节相等；
  LLM mock 请求键序 `model,messages,temperature,max_tokens,stream`（0.6/500/false）；
  env 退出中文报错逐字（`AIK_DESKTOP_PORT 必须是整数` 等 4 条）；L1 仓库
  `git status` 空、无 `__pycache__`。
- **向量推翻摸底两处**（以向量为准，已写入 T6B 派发词）：
  1. L1 实测 `.js → text/javascript`（摸底预测 application/javascript，错在
     /etc/mime.types 系统表命中优先）；
  2. 裸 `?refresh` 被 parse_qs 丢弃（keep_blank_values=False）不触发重扫，
     `?refresh=1` 才触发——负向证据已录。
- direct LLM 分支 = server.py:193 字面量 → 不补丁录制，列已知限制（设计 §6 口径）。
- 台架坑：CPython `datetime.strftime` 内部回调 `time.strftime` 会自递归 →
  shim 用「真 strftime + 冻结 struct_time」。

## 2026-11-03 — T6b 核心库+非 chat 路由 + 亲验

- 交付：`agent/ai/desktop/`（desktopd 2,436 / dtcore 1,376 / dtjson 566 / dtstate 955 /
  dttheme 417 / dtapps 607 / dtstatic 113 / dthttp 605 + Makefile + tests 63 断言）
  + `include/desktop/` 7 头；重放器 `parity/replay_dt_http.py`（747 行，宿主=L1 sha 一致）。
- **亲验通过**：我亲手 `make clean all`（-Wall -Wextra -Werror 零告警）→ 亲手跑
  重放 **六套 170 步 / 875 文件比对全绿 + 负向检出**（vm_ai 篡改一字节被抓住）→
  亲手 `make test` PASS → `make clean` 后 `git status` 仅两条新路径。
- 比对器审计（我亲读代码）：归一仅白名单三处（stats 键序仍受比、power.logind_seats、
  took_ms）+ Server/Date 头**值**（顺序仍比）；Content-Length 双侧同规则重算；
  files_after 逐字节；无放水。
- 向量推翻摸底三处已落实（.js=text/javascript、.xyz=chemical/x-xyz、裸 ?refresh 丢弃）。
- 行为细节（向量背书）：time() 冻结 shim 返回 **int**（lock_until 无 .0）；pin 再 set
  时 salt/hash 追加尾部；notifs 105→100 丢尾 vs 100+1 保尾；theme 自愈 chmod 在
  replace 之后（照参考 TOCTOU 顺序）；501 模板 py3.10.12 逐字节；conn_closed 步骤
  （未捕获异常=关连接）。
- 占位声明：POST /api/chat 与 ?fallback 主体、vm enabled 路径为显式 501（T6c 范围）；
  chat 纯存储路由已实现并前 6 步对拍过。
- 智能体踩坑（记入防再犯）：Makefile 必须 -MMD -MP 头依赖（陈旧 .o 掩盖真实行为）；
  自实现 SHA-256 误用左旋——哈希自实现必须带已知向量单测。

## 2026-11-03 — T6c chat+VM enabled + 亲验

- 交付：dtchat.c 2,443（意图/别名/open_app/call_llm/上下文/动作抽取/demo_reply/
  双路由）、dtvm.c 1,358（凭据/SSH exec 快照/隧道子进程/vm_api/token 现取）、
  desktopd.c 2,203（去 501 占位接线）、test_dtchat.c 87 断言；
  cloud/http 以只读源编入本目录（-DCONFIG_AI_STREAM_MODE 必带，否则
  https_post_stream 符号不存在且零告警——T7 记牢）。
- **亲验通过**：clean 构建 grep "warning:|error:" 零诊断（grep -c 数到 11 是
  `-Werror` 命令行自匹配的假阳性，甄别方法：带冒号模式）；三套单测 PASS；
  **七套全量重放 229 步 / 1455 文件全绿 + 负向检出（我亲跑）**；mock 断言亲读
  （C 侧请求体与录制逐字节比）；mem_used_pct 修复亲核（dt_py_round1+NUM）；
  密码只走 SSHPASS env。
- llm_500 场景：http_client 不认 proxy env → C 的 direct 尝试真实出网被 401 拒
  （占位 key），最终响应逐字节一致，列有意差异。
- 智能体踩坑：响应体 ensure_ascii=False 与 LLM 请求体 ensure_ascii=True 是两套
  转义器；`[[{a},{b}]]` 双对象是 json.loads trailing 失败→零动作；跨 DOM 生命周期
  字符串要 strdup（source 悬垂偶发 "reply" 字样）。

## 踩坑（本阶段）
- 远程 GNU tar 的 `--exclude` 必须放在位置参数**之前**，否则"选项在非可选参数之后"报错退出。
- do_GET 派发用局部变量 `path`、do_POST 用 `u.path`——grep 计数两种写法，别数错。

---


## 原件：T6-REPORT.md（2026-11-03）

# T6 阶段报告：desktop 后端全 C 重构

> 2026-11-03 · REF-PY `desktop/server.py` @ `253b6fe`（2,172 行，sha256 `7c50ba21…`，只读）
> 基线 T5 `253b6fe`（tag `t5-autocondense`）· 收口 tag **`t6-desktop`**

## 1. 交付概览

`desktop/server.py` 2,172 行 → C：`agent/ai/desktop/` + `include/desktop/`

| C 模块 | 行数 | 替代 | 证据 |
|---|---|---|---|
| `desktopd.c` | 2,203 | main/路由分发 | 七套向量重放全绿 |
| `dtcore.c` | 1,388 | 冻结时钟/随机/哈希/正则基座 | 单测（md5/sha256 已知向量） |
| `dtjson.c` | 566 | json.dumps 三模式 | 黄金串 21 断言 |
| `dtstate.c` | 955 | 状态文件/窗口/notifs/pin/chats | 42 断言 + windows/stateops 向量 |
| `dttheme.c` | 417 | theme 自愈/混色 | stateops/core 向量 |
| `dtapps.c` | 607 | .desktop/图标链/catalog | apps 向量 |
| `dtstatic.c` | 113 | 静态服务/防穿越 | static 向量 20 步 |
| `dthttp.c` | 636 | HTTP 壳（acserv 模式）+501 模板 | 全量重放 |
| `dtchat.c` | 2,443 | 意图/LLM/动作抽取/demo_reply | 87 断言 + chat 59 步 + mock 请求体逐字节 |
| `dtvm.c` | 1,358 | VM enabled（sshpass+ssh 真实现） | 解析单测 + 不可达烟测；真靶差分留 T7 |

二进制：`desktopd`（`make -C agent/ai/desktop all`；链 store + cloud/http + mbedtls）。

## 2. 差分口径与结果

| 产物 | 标准 | 结果 |
|---|---|---|
| 七套向量（core/static/stateops/windows/apps/vm/chat） | 冻结 epoch 1775000000、TZ=Asia/Shanghai；TCP 真实重放：状态+头（Server/Date 值归一、序仍比）+body 逐字节+files_after 逐字节+无多余文件 | **229 步 / 1455 文件全绿**（我亲跑） |
| 负向对照 | 篡改期望体一字节必须检出 | 检出（vm_ai / empty_message_400 两例） |
| LLM 请求体 | C 侧 mock 收到的 9 个请求体与录制逐字节（键序/0.6/500/false/ensure_ascii 转义/上下文组装） | 逐字节一致 |
| env 校验退出 | rc=1 + stderr 中文逐字（E1-E4） | 逐字节 |
| 单元测试 | test_dtjson 21 / test_dtstate 42 / test_dtchat 87 | 150 断言全 PASS |
| 回归 | `tests/run_all.sh` | **59/59** |

冻结法：录制 = in-process import + `sys.modules["time"/"random"]` 冻结 shim
（比 T5 更彻底：`built`/`sid`/`salt` 真冻结不靠归一）；C 侧 `--frozen-now/--frozen-random`。

## 3. 关键实现点

- **JSON 三模式**：python 默认分隔符 `", "`/`": "`（HTTP 响应）、indent=2 无尾换行
  （状态文件）、紧凑；浮点一律 `aik_json_dtoa`（CPython repr 等价）。
- **响应壳**：头序 Server→Date→Content-Type→Content-Length→Cache-Control；
  静态 404 也带 no-store；501 = py3.10.12 HTML 模板逐字节；未捕获异常=直接关连接。
- **LLM**：接 `cloud/http` 自有 mbedTLS 客户端（零新依赖）；无 key 不出网；
  forwarder→direct 双尝试；请求体 ensure_ascii=True 转义（与响应体的 False 是两套）。
- **VM enabled**：`sshpass -e ssh`（密码只走 SSHPASS env）；独立 exec 快照
  （命令串与 server.py 逐字）；`ssh -N -L 18761` 隧道 + 120s 空闲 SIGTERM；
  token 独立 SSH 现取。
- **并发**：九把锁（desktop/theme/chat/apps/zh/screenshot/vm/log/stats），
  锁序 `_DESKTOP_LOCK→_THEME_LOCK`；每连接线程 + keep-alive。
- **实测纠偏**（向量 > 摸底）：`.js→text/javascript`、`.xyz→chemical/x-xyz`、
  裸 `?refresh` 被丢弃。

## 4. 有意差异 / 已知限制

| # | 项 | 口径 |
|---|---|---|
| 1 | Server/Date 头值 | 归一（C 无 Python 版本串） |
| 2 | `/api/stats` 标量/hist、demo_reply 实况、chat 实况行 | 白名单归一（键序仍比） |
| 3 | direct LLM 尝试 | http_client 不认 proxy env；C 真实出网占位 key 被 401 拒，最终响应逐字节一致 |
| 4 | LLM 出网互斥（mbedTLS ctr_drbg 非线程安全）/ 超时近似（25+25 分计） | 响应内容不变 |
| 5 | vm 错误类名映射/隧道就绪语义/exec 超时粒度 | 近似等形，非逐字 |
| 6 | vm enabled 逐字节差分 | 参考侧无法在 L1 无害起真 SSH 靶 → **T7 qemu** |
| 7 | screenshot 200 路径 | 需 playwright；factory 503 分支逐字节，200 留 T7 形态断言 |
| 8 | LLM direct 成功路径、freedesktop 系统图标目录命中正例、出厂 data/ 真件 | 未录制/未覆盖，T7 镜像/qemu 补 |
| 9 | took_ms 非冻结粒度 | dt_time int 秒语义（T6b 冻结口径）；冻结重放下两版同 0 |

## 5. 文件与向量

- 代码：`agent/ai/desktop/`（10 .c + Makefile + tests/）、`include/desktop/`（9 头）
- 录制器：`parity/rec/dt_common.py + record_dt_{core,static,stateops,windows,apps,chat,vm}.py + check_dt_vectors.py`
- 重放/对拍：`parity/replay_dt_http.py`（双端 sha 一致）
- 向量：`parity/vectors/desktop/{core,static,stateops,windows,apps,chat,vm}.vectors.json`
- 收口：`scripts/t6_closeout.py`

## 6. 验收命令

```
cd ~/aikernel-repo-alpha11/agent/ai
flock /tmp/aik-build.lock make -C desktop clean all   # 零告警
flock /tmp/aik-build.lock make -C desktop test        # 150 断言
cd ~/aikernel-longterm
TZ=Asia/Shanghai python3 -B parity/replay_dt_http.py  # 229 步全绿+负向
cd ~/aikernel-repo-alpha11 && bash agent/ai/tests/run_all.sh  # 59/59
```

---


# 附录：摸底报告


## 原件：T6-SURVEY.md（2026-11-03）

# T6 摸底报告:desktop/server.py(AIKernel Desktop Web Demo 后端)

- 摸底对象:`_ref-desktop/desktop/server.py`,2,172 行,sha256 `7c50ba21…`(MANIFEST-full.txt 第 72 行),VERSION=`IMG-7-W76b`
- 性质:stdlib 单文件 HTTP 服务(`BaseHTTPRequestHandler` + `ThreadingHTTPServer`,`protocol_version="HTTP/1.1"`),可选运行时依赖仅两个:`paramiko`(VM SSH 隧道,`AIK_DESKTOP_VM=0` 时不 import)、`playwright`(截图,factory 关闭)
- 出厂集成(已核实,直接采信):镜像 `/opt/aikdesktop/server.py`(qsmoke 做 md5 断言)、`aik-desktop.service`(User=aikdesk, StateDirectory=aikdesktop, ProtectSystem=strict, IPAddressAllow=127.0.0.1/32 ::1/128)。注意 unit 设 `HOME=/var/lib/aikdesktop`,故代码里的 `~/.aikernel/model.toml`、`~/.aikernel/vm138.conf` 在服务内实际解析到 `/var/lib/aikdesktop/.aikernel/` 下
- 行号引用格式 `server.py:行号`,全部相对本文件记录的 2,172 行版本

---

## 0. 启动、环境与全局常量

| 项 | 值 / 行为 | 代码 |
|---|---|---|
| `VERSION` | `"IMG-7-W76b"` | server.py:42 |
| `START_TS` | `time.strftime("%Y-%m-%d %H:%M:%S")`,**import 时固化一次**,出现在 `/api/health.built` | server.py:43 |
| `RESERVED_PORTS` | `{8000, 8080, 8761, 9443, 9999, 11434}`;端口命中即 `SystemExit` | server.py:50,53-63 |
| `AIK_DESKTOP_PORT` | 默认 8091;非整数/越界(1-65535)/保留端口 → import 期 SystemExit(中文报错) | server.py:53-63 |
| `AIK_DESKTOP_BIND` | 默认 `127.0.0.1`;仅允许 `127.0.0.1/localhost/::1`,否则 SystemExit | server.py:66-70 |
| `AIK_DESKTOP_ROOT` | 状态根;未设回落 `<BASE_DIR>/data`(出厂设 `/var/lib/aikdesktop`) | server.py:30-32 |
| `AIK_DESKTOP_APPS_DIR` | env 名(任务书里写的 APPS_DIR 即此),默认 `/usr/share/applications` | server.py:44-45 |
| `AIK_DESKTOP_VM` | `0/false/no/off/disabled` 均视为关(默认关);开才 import paramiko | server.py:76-77 |
| `AIK_DESKTOP_SCREENSHOT` | 默认 `auto`;`0/false/no/off/disabled/unavailable` → 截图后端直接 unavailable | server.py:80-81 |
| `PLAYWRIGHT_BROWSERS_PATH` | 若 `/dev/shm/ms-playwright` 存在则 setdefault 指过去 | server.py:1379-1381 |
| `LLM_TIMEOUT` / `FALLBACK_DEADLINE` | 25.0s 单次尝试 / 15.0s 降级预算 | server.py:83-84 |
| 目录常量 | `STATIC_DIR=<BASE>/static`;`STATE_ROOT` 下:`theme.json desktop.json notifs.json pin.json chats/ screenshots/ icons/apps/`;只读侧:`<BASE>/theme.json`(种子)、`<BASE>/locales/zh_CN.json`、`<BASE>/data/apps-catalog.json`、`STATIC_DIR/wallpapers`、`STATIC_DIR/icons/{apps,gen}` | server.py:26-49 |
| 日志 | `log()`:`[HH:MM:SS] msg` 写 stdout,`_log_lock` 串行;访问日志被 `log_message` 覆写为 pass(零访问日志) | server.py:86-92,1497-1498 |
| `main()` | `ensure_state()` → log 配置行 → `ThreadingHTTPServer((BIND_HOST, PORT))`,`daemon_threads=True`,起 `vm_housekeeping` 守护线程(30s tick),`serve_forever()`;KeyboardInterrupt 退出 | server.py:2153-2168 |
| `server_version` | `"AIKernel-IMG1/1.0"` → 响应头 `Server: AIKernel-IMG1/1.0 Python/<3.10.x>`(BaseHTTPRequestHandler 自动拼 `sys_version`) + 自动 `Date` 头 | server.py:1438 |

---

## 1. 路由全表

### 1.0 计数与总表

- `do_GET`(server.py:1501-1611):**21 个分发分支**(22 个路径形态,`/` 与 `/index.html` 同分支)
- `do_POST`(server.py:1613-2028):**18 个分发分支**
- 合计 **39 个分发分支**;两函数末尾各有统一 404 `{"error": "not found"}`
- `/api/chat` 同路径三形态:GET 带 `?fallback=`、POST 主体、GET 无 query(→404)

| # | 方法+路径 | 成功码 | 主要错误码 | 副作用(写) |
|---|---|---|---|---|
| G1 | GET `/` 或 `/index.html` | 200 | 404 | 无 |
| G2 | GET `/static/<rel>` | 200 | 404 | 无(见 G2 细节) |
| G3 | GET `/favicon.ico` | 200(svg) | 404 | 无 |
| G4 | GET `/api/health` | 200 | 无 | 无(读 desktop.json) |
| G5 | GET `/api/wallpaper` | 200 | 无 | 无 |
| G6 | GET `/api/chat/history?session=` | 200 | 400 | 无 |
| G7 | GET `/api/apps[?refresh]` | 200 | 无 | 首次/刷新可能复制图标到 `STATE_ROOT/icons/apps/` |
| G8 | GET `/api/theme` | 200 | 无 | **可能自愈重写 theme.json** |
| G9 | GET `/api/stats` | 200 | 无 | 进程内 `_STATS_HIST` 追加 |
| G10 | GET `/api/vm/ai` | 200 | 无(错误也 200) | VM 开时可能关隧道 |
| G11 | GET `/api/vm/aiops` | 200 | 无 | 同上 |
| G12 | GET `/api/notifs` | 200 | 无 | 无 |
| G13 | GET `/api/pin/status` | 200 | 无 | 无 |
| G14 | GET `/api/chat/sessions` | 200 | 无 | 无 |
| G15 | GET `/api/vm/status` | 200 | 无 | 无 |
| G16 | GET `/api/vm/tools` | 200/502 | 502 | 无 |
| G17 | GET `/api/model` | 200 | 无 | 无(每次读 model.toml) |
| G18 | GET `/api/windows` | 200 | 无 | 无 |
| G19 | GET `/api/screenshot` | 200 | 503/500 | 写 PNG 到 `STATE_ROOT/screenshots/`,0600 |
| G20 | GET `/api/clipboard` | 200 | 无 | 无 |
| G21 | GET `/api/chat?fallback=<msg>` | 200 | 404(无 fallback 参数) | 无 |
| P1 | POST `/api/theme` | 200 | 400 | theme.json |
| P2 | POST `/api/wallpaper` | 200 | 400 | theme.json |
| P3 | POST `/api/chat/rename` | 200 | 400 | `chats/<sid>.meta.json` |
| P4 | POST `/api/chat/delete` | 200 | 400 | 删 `chats/<sid>{.json,.meta.json}` |
| P5 | POST `/api/notifs` | 200 | 400 | notifs.json |
| P6 | POST `/api/pin/set` | 200 | 400 | pin.json |
| P7 | POST `/api/pin/clear` | 200 | 无 | pin.json |
| P8 | POST `/api/pin/verify` | 200 | 无 | pin.json(成功/失败都写) |
| P9 | POST `/api/chat/new` | 200 | 无 | 新建 `chats/<sid>.json`(1 条 system) |
| P10 | POST `/api/chat` | 200 | 400 | 追加 2 条到 `chats/<sid>.json` |
| P11 | POST `/api/vm/act` | — | **恒 403** | 无(白名单空) |
| P12 | POST `/api/apps/launch` | 200 | 400/404 | desktop.json |
| P13 | POST `/api/apps/close` | 200 | 400/404 | desktop.json |
| P14 | POST `/api/windows/focus` | 200 | 400/404 | desktop.json |
| P15 | POST `/api/windows/close` | 200 | 400/404 | desktop.json |
| P16 | POST `/api/input` | 200 | 400/409 | desktop.json |
| P17 | POST `/api/clipboard` | 200 | 400 | desktop.json |
| P18 | POST `/api/power` | — | **恒 501**(校验过即 501;400 校验失败) | 无 |
| — | 其他任意 | — | 404 `{"error":"not found"}` | 无 |

通用响应壳(`_send`,server.py:1442-1455):
- JSON 路由:`Content-Type: application/json; charset=utf-8`,body 为 `json.dumps(body, ensure_ascii=False)`(**默认分隔符,即 `", "` 与 `": "`;无 indent;非 ASCII 原样 UTF-8**),恒带 `Content-Length` 与 `Cache-Control: no-store`
- 头发送顺序:状态行 → `Server`(自动)→ `Date`(自动)→ `Content-Type` → `Content-Length` → `Cache-Control`
- 写 body 时吞 `BrokenPipeError/ConnectionResetError`
- 永不 chunked;HTTP/1.1 keep-alive 生效

### 1.1 静态与通用(GET 细节)

**G1/G2/G3 `_static`(server.py:1457-1487)**
- 先 `unquote(rel)` 再检查( `%2e%2e` 也会被解码后再防)。roots:默认 `[STATIC_DIR]`;若 rel 以 `icons/` 开头再追查 `STATE_ROOT`(运行期生成图标 `STATE_ROOT/icons/apps/<id>.<ext>`)
- 防穿越:`os.path.normpath(join(root, rel))` 必须 `== root` 或 `startswith(root + os.sep)`;两 root 都不命中或文件不存在/打开失败 → `_send(404, {"error":"not found"})`(**注意:静态 404 也带 `Cache-Control: no-store`**)
- 命中:`Content-Type = mimetypes.guess_type()[0] or "application/octet-stream"`(**不带 charset**);`Cache-Control: public, max-age=300`(index.html 也缓存 300s)
- `/static/`(空 rel)→ normpath 等于 root 本身、非文件 → 404;`/favicon.ico` 实际回 `icons/favicon.svg`(200,image/svg+xml)
- mimetypes 关键映射(Python 3.10):`.html→text/html`、`.css→text/css`、`.js→application/javascript`(3.12 起才是 text/javascript,以目标机录制为准)、`.png→image/png`、`.svg→image/svg+xml`、`.json→application/json`

**query 解析**:`parse_qs(u.query)`,**空值被丢弃**——`?fallback=`、`?refresh=` 视为无该参数。路径匹配是全等(除 `/static/` 前缀),`/api/health/` 带斜杠即 404。

**body 解析 `_body_json`(server.py:1489-1495)**:按 `Content-Length` 读 n 字节,`json.loads(utf-8, replace)`;**任何失败(缺头/坏 JSON/非对象)静默回 `{}`**。不支持 chunked 请求体。

### 1.2 GET 路由逐条(键序严格按代码字面)

**G4 `/api/health`(server.py:1510-1522)** — 读 desktop.json(无锁,见 §6)
```json
{"ok": true, "service": "img1", "version": "<VERSION>", "built": "<START_TS>",
 "bind": "<BIND_HOST>", "port": 8091, "state_root": "<STATE_ROOT>",
 "vm": "l1-tunnel|local",
 "desktop": {"backend": "web-demo", "windows": <int>, "screenshot": "playwright|unavailable", "input": "server-state", "power": "unavailable"},
 "time": "<%Y-%m-%d %H:%M:%S 每请求>"}
```
`screenshot_backend()` 每次 import 探测(`importlib.util.find_spec("playwright")`);factory(unit 显式 `AIK_DESKTOP_SCREENSHOT=0`)→ `"unavailable"`。

**G5 `/api/wallpaper`(server.py:1523-1526)**
```json
{"current": "<theme.wallpaper|gradient>", "available": ["wall-aurora", ...]}
```
`list_wallpapers()`(server.py:907-915):`STATIC_DIR/wallpapers/*.png` 且 **>10240 字节**,去扩展名,`sorted`。

**G6 `/api/chat/history`(server.py:1527-1533)**
- query `session`,缺省 `"default"`;不匹配 `^[A-Za-z0-9_-]{1,64}$` → 400 `{"error": "bad session id"}`(GET 侧唯一 400,**无 ok 键**)
- 200:`{"session": "<sid>", "messages": <末 40 条,含 system>}`

**G7 `/api/apps`(server.py:1534-1536)**
```json
{"count": <n>, "apps": [{"id","name","name_en","name_zh","comment","exec","categories","terminal","icon","virtual"}, ...]}
```
- 缓存 120s(`get_apps`,server.py:1185-1191);`?refresh`(非空值)强制重扫
- `collect_apps()`(server.py:766-821):扫 `APPS_DIR/*.desktop`(sorted),解析 [Desktop Entry];NoDisplay/Hidden/无 Name 跳过;图标先按 freedesktop 惯例找(`/usr/share/icons/<Yaru|hicolor|Adwaita|Humanity|gnome>/<尺寸>/apps/<icon>.{png,svg,xpm}`,尺寸序 512→32,再无尺寸目录兜底,再 `/usr/share/pixmaps`),复制到 `STATE_ROOT/icons/apps/<id>.<ext>`(src mtime 较新才复制);失败则找 `STATIC_DIR/icons/gen/<id>.{png,jpg,jpeg,webp}`;再无则 `icon: null`
- `name_zh` 注入:`zh_map()`(60s 缓存)取 `zh[app_id] or zh[Name]`;`name = Name[zh_CN] or Name`
- **真实应用 < 5 时**合并 `<BASE>/data/apps-catalog.json`(`_load_demo_catalog`:dict 取 `apps` 键否则原样,须为 list),去重后逐项 `dict(a)` + `virtual=True` + `setdefault("source","w76b-demo-catalog")`(即目录项键序在前,virtual/source 补尾)
- **坑:该 catalog 与种子 data/*.json 不在 MANIFEST-full.txt 66 文件内、rescue 拷贝里也没有,需从出厂镜像另行提取**(见 §5 注)

**G8 `/api/theme`(server.py:1537-1538)** — 直接返回 `load_theme()` 全量对象
- 键序:文件原样 `{"current", "themes": {"dark": {...15 键}, "light": {...}, "pink": {...}, ("custom": {...})}, "wallpaper"}`
- 主题项 15 键序:`display, bg, bg2, panel, panel_solid, text, text_dim, accent, accent_soft, accent2, border, shadow, wallpaper, bubble_ai, bubble_user`(与 theme.json 种子一致;`_BASE_THEMES` 内嵌同源,server.py:829-857)
- `custom` 主题(由 P1 生成):基色 15 键序保持 + 末尾追加 `wallpaper_file: null`
- `load_theme()`(server.py:860-894)自愈:任何内置主题缺失/无 `bg` 键 → 用 `_BASE_THEMES` 修补(保留原 `wallpaper_file`/`display` 若有);`themes` 空 → 整体植入;`setdefault wallpaper="gradient"`、`setdefault current="dark"`;**脏了就重写 THEME_FILE(GET 副作用)**

**G9 `/api/stats`(server.py:1539-1548)** — `read_proc_stats()`(server.py:343-372)读 `/proc/loadavg`、`/proc/meminfo`、`/proc/uptime`、`os.uname()`
```json
{"load1": 0.52, "load5": 0.58, "cores": 8, "mem_total_mb": 15934, "mem_used_pct": 34.2,
 "uptime_h": 1.5, "kernel": "6.18.0", "arch": "x86_64",
 "hist": {"load": [..≤60], "mem": [..≤60]}}
```
- 键序恒定(load1, load5, cores, mem_total_mb, mem_used_pct, uptime_h, kernel, arch, hist);异常分支填 `0.0/1/0/0.0` 同序
- `hist` 是**服务端环形 60 点**,每次请求 append 后裁剪;进程内单调增长
- `mem_used_pct = round(100.0*(total-avail)/total, 1)`;`mem_total_mb = MemTotal//1024`;`uptime_h = round(uptime/3600, 1)`

**G10 `/api/vm/ai`(server.py:1549-1550)** — `vm_ai_snapshot()`(server.py:1061-1109),SSH 到 VM 跑 `cat /proc/ai/status; ---; cat /proc/loadavg; ---; free -m | sed -n 2p`,正则解析
- VM 关(出厂默认):`{"reachable": false, "available": false, "error": "vm_unavailable: local desktop only (AIK_DESKTOP_VM=0)"}`
- VM 开成功:`{"reachable": true, "ai": {"enabled": <int|null>, "runtime_state": <int|null>, "model": <str|null>, "model_state": <int|null>, "telemetry_emitted": <int>, "telemetry_dropped": <int>}, "load1": <float>, "mem_pct": <float|"n/a">}`
- 失败 / 无 runtime_state:`{"reachable": false, "error": "<ExcType>: <msg[:100]>"}` 或 `"error": "/proc/ai 不可读"`;异常路径会 `vm_close()`

**G11 `/api/vm/aiops`(server.py:1551-1552)** — `vm_aiops_snapshot()`(server.py:1006-1058),SSH 跑 `wc -c /proc/ai/decisions; ---; cat …decisions|head -c 4096; ---; tail -c 4096 /proc/ai/telemetry`,按 `---` 三段解析,遥测行正则 `ts=(\d+) pid=(\d+) tgid=\d+ cpu=(\d+) cat=(\d+) ev=(\d+) sev=(\d+) len=(\d+)`
- VM 关:`{"reachable": false, "available": false, "decisions_size": 0, "decisions_raw": "", "decisions_empty": true, "events": [], "event_total_recent": 0, "error": "<同上>"}`
- 成功:`{"reachable": true, "decisions_size": <int>, "decisions_raw": "<≤2000 字符>", "decisions_empty": <bool=size==0>, "events": [<末 20 条,每条 {"ts","pid","cpu","cat","ev","sev","len"} 全 int>], "event_total_recent": <int>}`

**G12 `/api/notifs`(server.py:1553-1558)** — 直接回 notifs.json 的数组;读失败回 `[]`(200)

**G13 `/api/pin/status`(server.py:1559-1560)** — `pin_status_view()`(server.py:1125-1132)
```json
{"enabled": <bool>, "locked": <bool lock_until>now>, "retry_after": <int 秒,未锁 0>, "fails": <int>}
```

**G14 `/api/chat/sessions`(server.py:1561-1562)** — `{"sessions": [...]}`,每项(server.py:1167-1174)
```json
{"id": "<sid>", "title": "<meta.title | 首条 user 消息前 16 字 | sid>", "count": <int>, "first": "<首条 ts|null>", "last": "<末条 ts|null>"}
```
- 排序:`last` 降序(None 当 `""`),稳定排序(并列按文件名 sorted 序)

**G15 `/api/vm/status`(server.py:1563-1564)** — `vm_status_snapshot()`(server.py:608-624)
- VM 关(出厂):锁内读 desktop.json 后
```json
{"reachable": false, "available": false, "mode": "local", "error": "vm_unavailable: local desktop only (AIK_DESKTOP_VM=0)",
 "desktop": {"backend": "web-demo-virtual-window", "windows": <int>},
 "note": "factory/VM 只提供本地桌面状态;L1 VM 隧道已禁用"}
```
- VM 开:经隧道 `GET /health` + `GET /sense?what=status`(vm_api,见 §3.4);任一成功 `{"reachable": true, "status": <health json|null>, "sense": <sense json|null>}`;全败 `{"reachable": false, "error": "<health.err or sense.err>"}` 并关隧道

**G16 `/api/vm/tools`(server.py:1565-1572)**
- VM 关:200 `{"reachable": false, "available": false, "error": "<reason>", "tools": []}`
- VM 开:vm_api `GET /tools`;成功 200 **原样透传上游 JSON**;失败 502 `{"reachable": false, "error": "<上游错误>"}`

**G17 `/api/model`(server.py:1573-1577)** — 每次现读 `~/.aikernel/model.toml`
```json
{"base_url": "<str|null>", "model": "<model_name|null>", "key_loaded": <bool api_key 非空>}
```
**api_key 永不出现在任何响应里**(仅出 bool)。解析见 §3.1。

**G18 `/api/windows`(server.py:1578-1586)** — `_DESKTOP_LOCK` 内读 desktop.json + load_theme
```json
{"mode": "ai|desktop", "count": <int>, "focused": "<wid|null>", "windows": [<按 z 升序>],
 "clipboard": {"length": <int>, "updated_at": "<ts|null>"},
 "backend": "web-demo-virtual-window",
 "note": "Web demo 虚拟窗口,不启动宿主进程;真 OS 桌面见 W84",
 "theme": {"current": "<theme.current|dark>"},
 "wallpaper": "<theme.wallpaper|gradient>"}
```
窗口对象键序(launch 时建,server.py:1321-1333):`id, title, app, app_name, geometry{x,y,w,h}, focused, visible, z, text, created, last_key`;按键输入后**惰性追加** `last_modifiers`、`updated`(追加在 dict 尾部)。

**G19 `/api/screenshot`(server.py:1587-1596)** — `take_screenshot()`(server.py:1372-1434)
- 200:`dict(ok=True, **shot)` → 键序 `{"ok": true, "path": "<绝对路径>", "bytes": <int>, "sha256": "<hex>", "width": 1280, "height": 800, "ts": "<%Y-%m-%d %H:%M:%S>"}`
- 失败:msg = `"<ExcType>: <str(e)[:300]>"`;若 `"playwright"` 或 `"screenshot unavailable"`(小写化后子串)出现在 msg → 503,否则 500;body `{"ok": false, "error": "<msg>", "backend": "playwright"}`
- factory(`AIK_DESKTOP_SCREENSHOT=0`)恒 503:`{"ok": false, "error": "RuntimeError: screenshot unavailable: playwright_unavailable (AIK_DESKTOP_SCREENSHOT=0)", "backend": "playwright"}` — 这是录制时的黄金稳定分支
- 截图流程:探测后端 → `_DESKTOP_LOCK` 读模式/窗口数(force_desktop = mode=="desktop" or nwin>0)→ 文件名 `shot-%Y%m%d-%H%M%S-<time_ns%1000000>.png` → `_SCREENSHOT_LOCK` 内起 chromium(`--no-sandbox`,1280x800)→ goto `http://<BIND>:<PORT>` → 等 clock 非占位(15s)→ 需要时 `setMode('desktop')` + 等 `.win` 数(10s)→ 等 `#boot` detached(8s,best-effort)→ 500ms → 截图 → chmod 0600 → size<=0 抛 `empty_screenshot`
- 见 `static/screenshot.py`:独立的 13 张验收截图脚本(逻辑同源,不属服务行为)

**G20 `/api/clipboard`(server.py:1597-1604)**
```json
{"text": "<内容>", "length": <int>, "sha256": "<sha256(text utf-8)>", "updated_at": "<ts|null>"}
```

**G21 `GET /api/chat?fallback=<msg>`(server.py:1605-1609)** — 调试入口,强制演示应答
```json
{"reply": "<demo_reply(msg, [], apps数)>", "actions": [], "source": "demo"}
```
`?fallback=`(空值)不命中 → 404。

### 1.3 POST 路由逐条(键序严格按代码字面)

**P1 `POST /api/theme`(server.py:1615-1656)**,三互斥分支按 body 键存在性:
1. `"custom" in body`:`c = body["custom"] or {}`;`accent = str(c.get("accent",""))` 必须匹配 `^#[0-9a-fA-F]{6}$` 否则 400 `{"ok": false, "error": "accent 需为 #rrggbb 十六进制色"}`;`base = c.get("base","dark")` 必须 dark|light 否则 400 `{"ok": false, "error": "base 需为 dark|light"}`。通过:`build_custom_theme(accent, base)`(server.py:943-960,从当前主题深拷贝派生,`display="自定义(<accent>)"`,混合系数 bg .06/bg2 .10/panel_solid .08/bubble_ai .14/bubble_user=accent 混黑 .15/accent2 混白 .35,wallpaper 为三段渐变,`wallpaper_file=None`),写 theme.json,回 200 `{"ok": true, "current": "custom", "theme": {<15 键+wallpaper_file>}}`
2. `"wallpaper" in body`(旧兼容路径):`name = str(...)`;非 `gradient` 且不在 `list_wallpapers()` → 400 `{"ok": false, "error": "未知壁纸: <name>", "available": [...]}`;否则写 theme.json,200 `{"ok": true, "wallpaper": "<name>"}`
3. 否则按 `name` 切内置/自定义主题:命中 `themes` → 200 `{"ok": true, "current": "<name>", "theme": {<该主题对象>}}`;未命中 400 `{"ok": false, "error": "unknown theme: <name>", "available": [<sorted 主题名>]}`

**P2 `POST /api/wallpaper`(server.py:1657-1668)** — 与 P1 分支 2 相同(body 键 `wallpaper`),错误/成功形态一致。

**P3 `POST /api/chat/rename`(server.py:1669-1684)**
- `sid` 不匹配 `_SESSION_RE` 或 `chats/<sid>.json` 不存在 → 400 `{"ok": false, "error": "会话不存在"}`
- `title = str(...).strip()[:40]`,空 → 400 `{"ok": false, "error": "标题不能为空"}`
- 成功:写 `chats/<sid>.meta.json`(裸 `{"title": ...}`,无 indent、0600、**非原子直写**——先 open 写后 chmod),200 `{"ok": true, "session": "<sid>", "title": "<title>"}`

**P4 `POST /api/chat/delete`(server.py:1685-1697)** — `_SESSION_RE` 不过 → 400 `{"ok": false, "error": "非法会话 id"}`;否则删 `<sid>.json` 与 `<sid>.meta.json`(存在才删),200 `{"ok": <bool 有文件被删>, "session": "<sid>"}`

**P5 `POST /api/notifs`(server.py:1698-1740)** 两分支:
1. body 含 `notifs`:必须 list 否则 400 `{"ok": false, "error": "notifs 需为数组"}`;**元素不校验,原样透传深值**;截前 100(`notifs[:100]` 丢尾部,注释写"丢最旧"实为**丢尾部 100 之后**——照抄,别修)
2. 否则单条追加:`title = body.get("title","")`、`text = body.get("body","")` 必须 str 否则 400 `{"ok": false, "error": "title/body 需为字符串"}`;`title.strip()[:80]` 空 → 400 `{"ok": false, "error": "title 不能为空"}`;`text.strip()[:400]`。新条目键序:
```json
{"title": "<t>", "body": "<t>", "tag": "<str(body.tag|'ai')[:24] 或 'ai'>", "time": "<%H:%M>", "id": "n-<time_ns 十进制>", "source": "desktop.notifications.send"}
```
- 两分支最后都:读旧 notifs.json(坏则 `[]`、非 list 置 `[]`)→ 写回(裸 json、无 indent、tmp+rename、0600),回 200 `{"ok": true, "count": <int>}`(单条分支裁 `-100:` 即保末 100)

**P6 `POST /api/pin/set`(server.py:1741-1760)** — pin 必须 `^\d{4,8}$` 否则 400 `{"ok": false, "error": "PIN 需为 4-8 位数字"}`
- `salt = md5(str(random.random()))[:12]`;`hash = sha256("<salt>:<pin>")`;写 `{"enabled": true, "salt", "hash", "fails": 0, "lock_until": 0}`(键序:若文件已有 enabled 在首位,则 enabled,salt,hash,fails,lock_until)
- 200 `{"ok": true, "enabled": true, "warning": <null|"PIN 少于 6 位…"|"PIN 为重复数字…"|"PIN 为连续顺序数字…">}`(强度策略 server.py:1135-1147)
- 日志 `PIN 已设置(仅存 hash)`

**P7 `POST /api/pin/clear`(server.py:1761-1769)** — 恒 200 `{"ok": true, "enabled": false}`;文件变 `{"enabled": false, "fails": 0, "lock_until": 0}`(pop hash/salt)

**P8 `POST /api/pin/verify`(server.py:1770-1796)** — 全部 200,四种形态:
- 未启用:`{"ok": true, "enabled": false}`
- 锁定期(`lock_until>now`):`{"ok": false, "locked": true, "retry_after": <int 剩余秒>}`
- 对了(`sha256(salt:pin)==hash`):写回 fails=0,`{"ok": true}`
- 错了:fails+1;`{"ok": false, "fails": <n>}`;若累计 ≥3:`lock_until=now+30, fails=0`,回 `{"ok": false, "locked": true, "retry_after": 30}`

**P9 `POST /api/chat/new`(server.py:1797-1802)** — `sid = new_session_id()`(server.py:994-996):`"%Y%m%d-%H%M%S" + "-" + md5(str(random.random()))[:6]`;写入 1 条 `{"role": "system", "content": "会话开始", "ts": "<ts>"}`;200 `{"ok": true, "session": "<sid>"}`

**P10 `POST /api/chat`(server.py:2031-2150,`_handle_chat`)** — 核心路由
- 入参:`message`(strip 后空 → 400 `{"error": "empty message"}`,**无 ok 键**;超 2000 **静默截断**)、`session`(非法 → **静默回落 `"default"`,不报错**)、`history`(客户端兜底上下文)、query `?fallback`(非空 → 跳过 LLM)
- 意图:`parse_intents`(server.py:262-272,9 条正则规则表 server.py:226-247,别名表映射,按规则表顺序去重,`[:4]`);无意图时 `match_open_app`(server.py:306-339,打开/启动正则 + 19 组中文别名 + 精确名/子串匹配)
- LLM 上下文组装:系统提示(server.py:2056-2068,约 300 字中文,要求 ≤120 字回复与 `[[{"action":...}]]` 动作标签)+ 服务端持久历史(最近 20 条 user/assistant,每条 content 截 800)优先,否则客户端 history 末 6 条 + 当前 message
- LLM 调用 `call_llm`(server.py:181-221):
  - 凭据:每次现读 `~/.aikernel/model.toml`(`read_model_conf`,§3.1);**无 api_key → 直接 None(不尝试 direct)**
  - 尝试顺序:① `<base_url>` 拼 endpoint(tag=forwarder,model=`model_name or "deepseek-chat"`)② `https://api.deepseek.com/v1/chat/completions`(tag=direct,model=`deepseek-chat`)
  - endpoint 拼法(server.py:172-177):rstrip `/`;以 `/v1` 结尾 → `+/chat/completions`,否则 `+/v1/chat/completions`
  - 请求体键序:`{"model", "messages", "temperature": 0.6, "max_tokens": 500, "stream": false}` — **一次性非流式**;头部仅 `Content-Type: application/json` + `Authorization: Bearer <REDACTED>`;单次超时 25s
  - 响应取 `choices[0].message.content`;成功 log `LLM OK via <tag> model=<m> took=<x.x>s`,失败 log `LLM <tag>(<url>) 失败: <ExcType>` 后继续下一次
- 回复后处理:正则 `\[\[(.+?)\]\]`(DOTALL,首个)抽动作标签,`json.loads`(dict → 单元素列表),逐个含 `action` 键的去重(sig=`json.dumps(sort_keys)`)append 到 actions;**标签段从回复文本中删除**;strip
- LLM 失败 / fallback / 超预算(15s)→ `demo_reply`(server.py:375-413,内置应答器,会嵌入 read_proc_stats 的实况数据),`source="demo"`
- 动作含 `get_vm_status`/`sandbox_view` 时再追加 VM 实况终端块(`​``` 围栏`,VM 关时追加固定不可达文案)
- 持久化:user 与 assistant 双写(`append_chat`,assistant 条目多 `"source"` 键);失败仅 log
- 200 键序:
```json
{"reply": "<文本>", "actions": [{"action": "...", ...参数}, ...], "source": "forwarder|direct|demo", "took_ms": <int round(ms)>, "session": "<sid>"}
```
- 日志:`chat: src=<s> acts=[...] took=<n>ms msg='<前 40 字>'`
- 动作对象键序:本地意图来自 `ACTION_ALIASES`(server.py:249-259,如 `{"action":"set_theme","theme":"pink"}`);open_app 为 `{"action","app","name"}`;LLM 标签动作**保持 LLM 给的键序**

**P11 `POST /api/vm/act`(server.py:1805-1821)** — `VM_ACT_WHITELIST = set()`(空,server.py:426)→ **任何 action 恒 403**:
```json
{"ok": false, "error": "VM /act 实测为 W 级参数写端点,GUI 演示阶段按红线不开放任何写;隔离区视图已改为 SSH 只读实现", "hint": "用对话「看一眼隔离区」体验只读视图"}
```
(白名单若非空:vm_api `POST /act` body `{"action": <a>, "confirm": true}` timeout 12s;败 → 502 `{"ok": false, "error": …}` 并断隧道——C 版可留死代码或直接只实现 403 分支)

**P12 `POST /api/apps/launch`(server.py:1822-1842)**
- `app` 不匹配 `^[A-Za-z0-9][A-Za-z0-9._@+-]{0,127}$` → 400 `{"ok": false, "error": "app 参数非法"}`;应用不在清单 → 404 `{"ok": false, "error": "未知应用: <id>"}`
- `_window_launch`(server.py:1307-1336):同 app 已有可见窗口 → 只 focus(created=false);否则 `next_id++`,`wid="w-%04d"`(超 9999 自然 5 位,正则允许 4-10 位),geometry 公式 `x=120+((n-1)%5)*42, y=96+((n-1)%4)*38, w=520, h=320`,新建窗口(z=0)→ `_focus_window`(z=top+1,focused 唯一,`obj.focused=wid`,`obj.mode="desktop"`)
- 200:`{"ok": true, "created": <bool>, "window_id": "<wid>", "window": {<窗口对象>}, "focused": "<wid>", "backend": "web-demo-virtual-window", "note": "Web demo 虚拟窗口;未启动宿主进程(W84)"}`

**P13 `POST /api/apps/close`(server.py:1843-1873)** — `app` 与 `id` **都非法**才 400 `{"ok": false, "error": "需要合法 app 或 id"}`;匹配(app 或 wid,可关多窗)空 → 404 `{"ok": false, "error": "没有匹配的窗口"}`;成功 `_top_focus` 后 200 `{"ok": true, "closed": ["<wid>", ...], "count": <n>, "focused": "<wid|null>", "windows": <剩余数>}`

**P14 `POST /api/windows/focus`(server.py:1874-1891)** — `id` 不匹配 `^w-[0-9]{4,10}$` → 400 `{"ok": false, "error": "window id 非法"}`;不存在 → 404 `{"ok": false, "error": "窗口不存在: <wid>"}`;成功 200 `{"ok": true, "id": "<wid>", "focused": "<wid>", "windows": <n>}`

**P15 `POST /api/windows/close`(server.py:1892-1912)** — 校验同 P14;成功 `_top_focus`(最高 z 者获焦,无窗则 focused=null)后 200 `{"ok": true, "closed": "<wid>", "focused": "<wid|null>", "windows": <n>}`

**P16 `POST /api/input`(server.py:1913-1985)** — `type` 必须 `type|key` 否则 400 `{"ok": false, "error": "type 需为 type|key"}`;`modifiers` 支持 None/""/逗号串/list,元素仅 `ctrl|alt|shift|meta`(小写化),否则 400 `{"ok": false, "error": "modifiers 仅支持 ctrl/alt/shift/meta"}`
- 无焦点窗 → **409** `{"ok": false, "error": "no focused window"}`
- `type`:text 非 str → 400 `{"ok": false, "error": "text 需为字符串"}`;>4096 → 400 `{"ok": false, "error": "text 超长(>4096)"}`;`_window_text_append`(窗口文本上限 4096,`updated` 时间戳,返回实际追加长度)
- `key`:空 → 400 `{"ok": false, "error": "key 不能为空"}`;非单字符且不在 `_KEY_NAMES`(Enter/Backspace/Tab/Escape/Delete/Home/End/PageUp/PageDown/四方向/F1-F12)→ 400 `{"ok": false, "error": "key 不在允许集"}`。语义:`ctrl+l/u` 清空;**Backspace 与 Delete 同为删末字符(原样复刻)**;Enter→`\n`、Tab→`\t`、单字符直插;`last_key`/`last_modifiers` 记录;`updated` 恒刷新
- 200 键序:
```json
{"ok": true, "window_id": "<wid>", "input": {"type": "<kind>", "text": <body.text|null>, "key": <body.key|null>, "modifiers": [<规范化小写列表>]}, "changed": <int>, "text_before": "<旧>", "text_after": "<新>", "length": <int len(after)>, "last_key": "<key|null>"}
```

**P17 `POST /api/clipboard`(server.py:1986-2007)** — `text` 必须 str 且 ≤65536,否则 400 `{"ok": false, "error": "text 需为字符串"}` / `{"ok": false, "error": "剪贴板超长(>65536)"}`;写 desktop.json(`clipboard` + `clipboard_updated`)后 200 `{"ok": true, "length": <int>, "sha256": "<hex>", "previous": "<旧文本>", "previous_length": <int>, "previous_sha256": "<hex>"}`

**P18 `POST /api/power`(server.py:2008-2026)** — `action` 必须 `lock|logout|reboot|shutdown|suspend` 否则 400 `{"ok": false, "error": "action 需为 lock|logout|reboot|shutdown|suspend"}`;合法即**恒 501**(无任何真实电源动作):
```json
{"ok": false, "available": false, "executed": false, "action": "<act>", "backend": "unavailable",
 "error": "电源后端不可用: Web demo 无 logind 控制面;真桌面(W84)再接入",
 "logind_seats": <bool os.path.isdir("/run/systemd/seats")>, "rollback": "no-op(未执行)"}
```
日志 `power 请求被拒绝(unavailable): <act>`。

---

## 2. 状态文件规格

### 2.1 `ensure_state()`(server.py:112-149)
启动时幂等执行:`STATE_ROOT` chmod 0700;建 `chats/ screenshots/ icons/ icons/apps/`(0700)。种子(目标存在则只补 chmod 0600 跳过):

| 目标文件 | 种子源(只读侧) | 缺种子时默认 |
|---|---|---|
| `theme.json` | `<BASE>/theme.json`(随包) | `{}`(随后 load_theme 自愈成完整) |
| `notifs.json` | `<BASE>/data/notifs.json` | `[]` |
| `desktop.json` | `<BASE>/data/desktop.json` | `{"mode": "ai", "windows": [], "next_id": 1, "z": 1, "clipboard": "", "clipboard_updated": None}`(键序即此) |
| `pin.json` | `<BASE>/data/pin.json` | `{"enabled": False}` |

另把 `chats/` 下现有文件补 chmod 0600。**出厂镜像有 `<BASE>/data/` 四件套 + `apps-catalog.json`,但都不在 66 文件 MANIFEST 内**——C 版打包时需从镜像补齐或按上表默认值重建(catalog 形状只能按 §1.2-G7 反推)。

### 2.2 写文件语义
| 写入点 | 格式 | 原子性 | 权限 | 尾换行 |
|---|---|---|---|---|
| `write_state_json`(pin)server.py:102-109 | `json.dump(ensure_ascii=False, indent=2)` | tmp + `os.replace` | tmp 先 chmod 0600 再替换 | **无** |
| `save_desktop` server.py:1233-1240 | 同上 | 同上 | 同上 | 无 |
| `save_theme` server.py:897-903 | 同上 | 同上 | 同上 | 无 |
| `load_theme` 自愈 server.py:886-890 | 同上 | tmp+replace | **replace 后才 chmod 0600**(与上面顺序相反,TOCTOU 窗口;C 版建议统一先 chmod) | 无 |
| `append_chat` server.py:980-991 | `json.dump(ensure_ascii=False)` **无 indent**(默认分隔符 `, `/`:`) | tmp+replace | 0600 | 无 |
| rename `meta.json` server.py:1680-1683 | 裸 `{"title": ...}` 无 indent | **非原子直写** | 写后 chmod 0600 | 无 |
| notifs POST server.py:1734-1739 | 裸数组无 indent | tmp+replace | 0600 | 无 |

所有 JSON 状态文件:UTF-8、`ensure_ascii=False`、**无尾换行**、原子(tmp 同名 + replace,除 rename 外)、0600、目录 0700。

### 2.3 各文件内容规格
- **desktop.json**:`{"mode": "ai|desktop", "windows": [...], "next_id": <int>, "z": <int>, "clipboard": "<str>", "clipboard_updated": "<ts|null>"}`;`load_desktop`(server.py:1215-1230)损坏/非 dict 回默认并 setdefault 六键。窗口对象见 §1.2-G18(含惰性 `updated`/`last_modifiers`)
- **theme.json**:见 §1.2-G8;唯一会被 GET 自愈重写
- **notifs.json**:裸数组,条目键序 `title/body/tag/time/id/source`(前端整表回写时条目为前端形状 `{"title","body","tag","time"}`——**两种条目形态并存,存储层必须原样透传**)
- **pin.json**:状态机见 P6-P8;键序演变:set 后 `{"enabled","salt","hash","fails","lock_until"}` → clear 后 `{"enabled","fails","lock_until"}` → verify 失败锁后同 clear + 期间 lock_until
- **chats/<sid>.json**:裸数组,≤200 条(超丢最旧);user 条目 `{"role","content","ts"}`,assistant `{"role","content","ts","source"}`,system `{"role","content","ts"}`;sid 文件名安全靠 `_SESSION_RE`
- **chats/<sid>.meta.json**:`{"title": "<≤40 字>"}`
- **screenshots/**:`shot-*.png`,0600,只写不清(无清理逻辑,C 版同样不清理)

---

## 3. 外部依赖

### 3.1 `read_model_conf`(server.py:153-169)
- 路径 `~/.aikernel/model.toml`(unit 下即 `/var/lib/aikdesktop/.aikernel/model.toml`),UTF-8 errors=replace 读全文
- 正则截 `[models.cloud]` 段(到下一个 `[` 为止;无段名则全文),逐字段 `^\s*(base_url|api_key|model_name)\s*=\s*["']?([^"'\n#]+)` 取值后 strip(行内 `#` 起、引号后全被截)
- 任一异常 → log `model.toml 读取失败: <ExcType>`,返回全 None dict `{"base_url": None, "api_key": None, "model_name": None}`
- **api_key 仅内存使用(Bearer 头),不落日志、不回前端**

### 3.2 截图
- 后端探测 `screenshot_backend()`(server.py:1358-1369):env 关 → unavailable;否则 `importlib.util.find_spec("playwright")` 存在 → playwright;否则 unavailable。**不走 subprocess、不调 screenshot.py**(static/screenshot.py 是独立验收脚本)
- 实现见 §1.2-G19:进程内 sync_playwright + chromium,自访问 `http://<BIND>:<PORT>` 渲染后截图

### 3.3 剪贴板 / 窗口枚举 / 应用
- 无外部命令:剪贴板=desktop.json 字段;窗口=服务端虚拟状态;应用=`APPS_DIR` 的 `.desktop` 解析(§1.2-G7)+ 图标目录约定(`/usr/share/icons`、`/usr/share/pixmaps`)
- zh_CN.json:`<BASE>/locales/zh_CN.json`,`_meta` 键弹出后作 name_zh 映射,60s 缓存(server.py:734-751)

### 3.4 VM 隧道(仅 `AIK_DESKTOP_VM` 开时;出厂恒关)
- 凭据:`~/.aikernel/vm138.conf`,`k=v` 逐行(键 host/user/password;缺省 host=⟨ADDR-1⟩, user=root, password="")server.py:431-441;**password 不落日志**
- 隧道(server.py:444-526):paramiko SSH 连 22 端口(8s 超时,AutoAddPolicy,keepalive 30s),`direct-tcpip` 到 VM `127.0.0.1:8761`;本地起 `ThreadingTCPServer` 监听 `127.0.0.1:18761`,每连接一线程 select 双向转发(64KB 块,单连接 60s 无数据即断);懒启动,空闲 120s 由 housekeeping(30s tick)关闭
- `vm_api(method, path, body, timeout=8)`(server.py:578-600):`http://127.0.0.1:18761<path>`,头 `Content-Type: application/json` + `Authorization: Bearer <REDACTED>`(token 每次经**独立 SSH** `cat /etc/aikernel/api-token` 现取,server.py:555-575,不缓存);错误映射:`HTTPError.code` → `"HTTP <code>"`,否则异常类名
- ai/aiops/sandbox 走**独立 SSH exec**(不起隧道),命令串见 §1.2-G10/G11 与 server.py:627-655

### 3.5 依赖清单(C 版对应物)
| Python 侧 | 用途 | C 版替代方向 |
|---|---|---|
| ThreadingHTTPServer | HTTP/1.1 每连接一线程 | 复用 T4 `local_http.c` |
| urllib.request | LLM/VM HTTP 客户端 | 自带最小 HTTP client(需 HTTPS→LLM 直连!) |
| paramiko | SSH 隧道/exec | libssh 或子进程 ssh(factory 关闭态可先 stub) |
| playwright+chromium | 截图 | 保留 python 子进程或移植为可选后端;factory 503 分支必须先等价 |
| json/hashlib/md5/sha256 | 序列化与哈希 | 自研 JSON 写出器(键序+分隔符+float repr 需逐字节对齐) |

---

## 4. 确定性盘点表(差分录制器直接输入)

| # | 字段/行为 | 代码来源 | 录制处理建议 |
|---|---|---|---|
| 1 | `/api/health.built` | START_TS,import 一次(server.py:43) | 冻结:录制启动前设env?不可——**归一**:差分器按 `%Y-%m-%d %H:%M:%S` 正则替换 |
| 2 | `/api/health.time` | 每请求 strftime(server.py:1522) | 归一(同上格式) |
| 3 | `/api/health.{bind,port,state_root,vm}` | env 决定 | 沙箱固定:两版同 env 启动 |
| 4 | `/api/health.desktop.windows` | desktop.json | 沙箱控制:每用例重置 STATE_ROOT |
| 5 | `/api/stats` 全部标量 | `/proc/*` + `os.uname()`(server.py:343-372) | 沙箱不可控 → 建议:①差分器对 load/mem/uptime/kernel/arch 归一;②补一组"无 /proc 失败分支"用例(容器内删 /proc 可触发 0.0/1/0 分支) |
| 6 | `/api/stats.hist` | 进程内 60 点环形(server.py:1001-1003,1541-1545) | 同进程内可控;跨进程差分要么每用例重启服务,要么裁掉 hist 字段 |
| 7 | `/api/screenshot.{path,bytes,sha256,ts}` | 文件名含 strftime+time_ns;PNG 像素含页面实时时钟(app.js tickClock 每秒) | **不做逐字节差分**:只断言 ok/width/height/backend 与 bytes>0;503 分支可逐字节差分 |
| 8 | `/api/chat.reply`(LLM 路径)/`.took_ms` | 网络模型(temp 0.6)+ 计时 | LLM 出口 mock:把 model.toml base_url 指向本地假 OpenAI 服务器(固定 JSON),两版共用;took_ms 归一 |
| 9 | `/api/chat.source/actions` | 意图解析确定 | 纯函数,直接差分(demo 分支黄金稳定) |
| 10 | `new_session_id`、chat 文件名 | `%Y%m%d-%H%M%S-md5(random)[:6]`(server.py:994-996) | 归一 session 字段与 chats 文件名;或差分器预置固定 sid 绕开 |
| 11 | `pin.salt`/`pin.hash` | md5(random)[:12] + sha256(salt:pin)(server.py:1750-1753) | 差分 pin.json 时跳过 salt/hash 两键;或 LD_PRELOAD 固定 random(C 版可注入确定随机源) |
| 12 | notifs `id`/`time` | `n-<time_ns>`、`%H:%M`(server.py:1729-1730) | 归一 id(正则 `n-\d+`)/time |
| 13 | 窗口 `created`/`updated`、clipboard `updated_at` | strftime(server.py:1303,1331,1975,2000-2001) | 冻结时钟(hook time)或差分器按格式归一 |
| 14 | `/api/apps` 列表与 icon | APPS_DIR 内容 + 图标 mtime 复制 + 120s 缓存 | 沙箱固定 `AIK_DESKTOP_APPS_DIR` 指 fixture 目录;两版同冷启动 |
| 15 | `/api/model` | model.toml 内容 | fixture 固定 model.toml;key_loaded 只是 bool,无泄漏 |
| 16 | `/api/vm/*` 全部 | VM 环境 | **出厂默认全走 disabled 分支,逐字节稳定,优先全覆盖**;enabled 分支用 ssh stub |
| 17 | GET `/api/chat?fallback` reply | demo_reply 内嵌 stats | 同 #5 归一 |
| 18 | Server/Date 响应头 | BaseHTTPRequestHandler 自动 | 差分器忽略这两个头(Server 含 Python 版本串,C 版必然不同,列为有意差异) |
| 19 | chat `_handle_chat` 里的 LLM 日志耗时 | `took=%.1fs` | 日志不做逐字节差分,只差分 HTTP 响应 |

---

## 5. 静态资源清单(66 文件,MANIFEST-full.txt 两段各 66 行核对通过)

按类别统计(由 MANIFEST 计算):

| 类别 | 文件数 | 字节数 |
|---|---|---|
| 代码/配置(server.py/app.js/index.html/style.css/screenshot.py/theme.json/zh_CN.json/run.sh/service/README) | 10 | 201,677 |
| icons/apps(随包应用图标 png) | 44 | 580,465 |
| icons/gen(AI 生成大图标 png) | 7 | 9,877,819 |
| icons/favicon.svg | 1 | 524 |
| wallpapers(AI 壁纸 png,均 >10KB 才会被列出) | 4 | 7,072,912 |
| **合计** | **66** | **17,733,397** |

> 注:`data/{notifs,desktop,pin}.json`、`data/apps-catalog.json` 不在 MANIFEST-full.txt 内(rescue 拷贝也无 `data/` 目录),但 server.py 启动与 <5 应用兜底依赖它们;C 版打包必须从出厂镜像补齐。

全量表(路径 | 字节 | sha256 前 8 位):

| 路径 | 字节 | sha256[:8] |
|---|---|---|
| desktop/aik-desktop.service | 1114 | aca01d5d |
| desktop/locales/zh_CN.json | 2237 | 6743e5ab |
| desktop/README.md | 2474 | d2e817fa |
| desktop/run.sh | 580 | 788ebae6 |
| desktop/server.py | 91152 | 7c50ba21 |
| desktop/static/app.js | 51905 | 717391a7 |
| desktop/static/icons/apps/gnome-control-center.png | 16771 | 1d76b627 |
| desktop/static/icons/apps/gnome-session-properties.png | 8777 | 04cdaabb |
| desktop/static/icons/apps/gnome-system-monitor-kde.png | 6398 | 882c4cb9 |
| desktop/static/icons/apps/gnome-system-monitor.png | 6398 | 882c4cb9 |
| desktop/static/icons/apps/libreoffice-calc.png | 13148 | 9d97cb85 |
| desktop/static/icons/apps/libreoffice-draw.png | 16346 | 111f1963 |
| desktop/static/icons/apps/libreoffice-impress.png | 15620 | 60ade254 |
| desktop/static/icons/apps/libreoffice-math.png | 11397 | ff71e4b1 |
| desktop/static/icons/apps/libreoffice-startcenter.png | 7100 | ed6bbf51 |
| desktop/static/icons/apps/libreoffice-writer.png | 13890 | 6204a4b5 |
| desktop/static/icons/apps/org.gnome.baobab.png | 11728 | e6ff2d08 |
| desktop/static/icons/apps/org.gnome.Calculator.png | 4542 | d3d0d288 |
| desktop/static/icons/apps/org.gnome.Calendar.png | 11837 | 6051ce38 |
| desktop/static/icons/apps/org.gnome.Characters.png | 8453 | 9a3a8566 |
| desktop/static/icons/apps/org.gnome.Cheese.png | 16566 | fdc3770a |
| desktop/static/icons/apps/org.gnome.DejaDup.png | 8071 | 695123c7 |
| desktop/static/icons/apps/org.gnome.DiskUtility.png | 11781 | ca7af5d4 |
| desktop/static/icons/apps/org.gnome.eog.png | 15679 | d5a89685 |
| desktop/static/icons/apps/org.gnome.Evince.png | 15443 | 478076ca |
| desktop/static/icons/apps/org.gnome.FileRoller.png | 10104 | 686471ff |
| desktop/static/icons/apps/org.gnome.gedit.png | 6785 | f42001b8 |
| desktop/static/icons/apps/org.gnome.Logs.png | 11882 | ed925a6a |
| desktop/static/icons/apps/org.gnome.Mahjongg.png | 11108 | 773206b4 |
| desktop/static/icons/apps/org.gnome.Mines.png | 20862 | 807c4d02 |
| desktop/static/icons/apps/org.gnome.Nautilus.png | 10833 | 99aec34a |
| desktop/static/icons/apps/org.gnome.PowerStats.png | 12015 | 5eec9c70 |
| desktop/static/icons/apps/org.gnome.seahorse.Application.png | 21816 | 46d492b1 |
| desktop/static/icons/apps/org.gnome.Sudoku.png | 8157 | 2f37f7fb |
| desktop/static/icons/apps/org.gnome.Terminal.png | 4134 | d48a24ba |
| desktop/static/icons/apps/org.gnome.Todo.png | 9136 | 31672a69 |
| desktop/static/icons/apps/org.gnome.Totem.png | 14103 | 75823415 |
| desktop/static/icons/apps/org.remmina.Remmina.png | 35766 | 5e9c1762 |
| desktop/static/icons/apps/rhythmbox.png | 15785 | af46b76c |
| desktop/static/icons/apps/shotwell.png | 11048 | e670cc2b |
| desktop/static/icons/apps/simple-scan.png | 7194 | 77d59e71 |
| desktop/static/icons/apps/software-properties-drivers.png | 15979 | 43974c31 |
| desktop/static/icons/apps/software-properties-gtk.png | 34427 | 46b941be |
| desktop/static/icons/apps/sol.png | 11760 | 9acf49a8 |
| desktop/static/icons/apps/thunderbird.png | 32928 | deeae17e |
| desktop/static/icons/apps/transmission-gtk.png | 11691 | 4d0e129d |
| desktop/static/icons/apps/update-manager.png | 15344 | 02731766 |
| desktop/static/icons/apps/usb-creator-gtk.png | 8402 | 63f3771b |
| desktop/static/icons/apps/vim.png | 399 | bbc05da6 |
| desktop/static/icons/apps/yelp.png | 18862 | e6488fc8 |
| desktop/static/icons/favicon.svg | 524 | 5b2d2e6b |
| desktop/static/icons/gen/gnome-language-selector.png | 1356014 | d0d8eaca |
| desktop/static/icons/gen/im-config.png | 1414190 | c27016f2 |
| desktop/static/icons/gen/info.png | 1300043 | d465451c |
| desktop/static/icons/gen/nm-connection-editor.png | 1491914 | 8c8c2f9b |
| desktop/static/icons/gen/org.freedesktop.IBus.Setup.png | 1460219 | 4dfadb66 |
| desktop/static/icons/gen/org.gnome.font-viewer.png | 1433291 | c1ab3b76 |
| desktop/static/icons/gen/system-config-printer.png | 1422148 | 5017e512 |
| desktop/static/index.html | 11517 | a0e92962 |
| desktop/static/screenshot.py | 8988 | f07f3ec1 |
| desktop/static/style.css | 29973 | 01444f10 |
| desktop/static/wallpapers/wall-aurora.png | 2100686 | 0b6b9125 |
| desktop/static/wallpapers/wall-dark.png | 1670928 | bcd8c600 |
| desktop/static/wallpapers/wall-neural.png | 1701684 | 8da9bee6 |
| desktop/static/wallpapers/wall-pink.png | 1599614 | c826d713 |
| desktop/theme.json | 1737 | 619ab4c5 |

---

## 6. 线程 / 并发模型

- **每连接一线程**(`ThreadingHTTPServer`,`daemon_threads=True`,server.py:2160-2161),HTTP/1.1 keep-alive(线程占住连接直至关闭)
- 8 把显式锁:

| 锁 | 保护对象 | 临界区 |
|---|---|---|
| `_log_lock` | stdout 日志 | log() |
| `_DESKTOP_LOCK` | desktop.json 读改写 + `_desktop_snapshot` | windows/launch/close/focus/input/clipboard/screenshot(读)/vm_status(disabled) |
| `_THEME_LOCK` | theme.json 读写 + load_theme 自愈 | load/save_theme |
| `_CHAT_LOCK` | 单会话 append(读-改-写整文件) | append_chat |
| `_APPS_CACHE["lock"]` | 应用清单缓存(120s) | get_apps |
| `_ZH_LOCK` | zh_CN.json 缓存(60s) | zh_map |
| `_SCREENSHOT_LOCK` | playwright 串行 | take_screenshot |
| `_vm["lock"]` | 隧道生命周期 | vm_tunnel/close/housekeeping |

- **锁序**:`_DESKTOP_LOCK → _THEME_LOCK`(`/api/windows`、`/api/apps/launch` 内嵌 load_theme;server.py:1582);take_screenshot 先短暂持 `_DESKTOP_LOCK` 再独立持 `_SCREENSHOT_LOCK`(不嵌套)。C 版保持同序防死锁
- **无锁共享(有意或遗留,C 版建议顺手加锁,无行为差)**:
  - `_STATS_HIST`(server.py:1001,1541-1545):append/裁剪无锁(Python 靠 GIL 宽容)
  - `/api/health` 的 `load_desktop()`(server.py:1511)不在 `_DESKTOP_LOCK` 内
  - notifs.json 读改写全程无锁:并发 POST 可丢更新;GET 与 POST 并发可读到旧文件(原子 replace 保证不读半文件)
  - `_handle_chat` 的 `load_chat` 读不在 `_CHAT_LOCK` 内(tmp+replace 保证原子)
- 后台线程:仅 `vm_housekeeping`(30s tick,关空闲隧道);截图期间 chromium 回连自身 HTTP(新线程),不与 `_SCREENSHOT_LOCK` 死锁
- **C 版建议**(对照 T4/T5 处理互斥):沿用"每状态域一把互斥体"的粒度(desktop/theme/chat/apps/zh/screenshot/vm/log 八把),`_STATS_HIST` 补一把(或并入 stats 无锁原子环形槽);HTTP 层用 thread-per-connection + keep-alive,与 T4 `local_http.c` 一致;写文件统一 tmp+rename+先 fchmod。

---

## 7. C 化风险点清单

1. **JSON 键序**:全部响应键序已在 §1 逐字抄录(Python dict 插入序);C 必须按此序输出,含嵌套(input.input、desktop.clipboard、health.desktop、vm/ai 的 ai 子对象等)
2. **JSON 文本格式**:`json.dumps` 默认分隔符 `", "` / `": "`(逗号后空格、冒号后空格);`ensure_ascii=False`(中文原样);状态文件 `indent=2` 但**无尾换行**;chats/notifs/meta 是无 indent 版。C 的 JSON writer 三种模式都要
3. **浮点 repr**:`load1/load5/uptime_h/mem_used_pct/load1(vm)` 用 Python `repr(float)`(最短往返表示,如 `0.52`、`34.2`、`1.5`);C `printf("%g")` 不等价,需实现最短往返 dtoa(或对这些字段先验断言取值集合)。`took_ms` 是 `round()` 出来的 int
4. **自动头**:`Server: AIKernel-IMG1/1.0 Python/3.10.x` 与 `Date:`(RFC1123 GMT)在每个响应上;C 版建议:Server 头按有意差异处理(差分器忽略),Date 保真或忽略需在差分器声明
5. **HEAD/OPTIONS/PUT/DELETE/PATCH**:未覆写 → BaseHTTPRequestHandler `send_error(501)`,body 是 HTML 模板(`<html>…<title>Unsupported method…`),头含 `Content-Type: text/html;charset=utf-8`、`Connection: close`;C 版要么复刻模板,要么差分器跳过非常规方法
6. **未捕获异常 = 无响应**:如 `{"name": ["x"]}`(list 不可哈希)在 P1 触发 TypeError → socketserver 捕获后关连接,**客户端收到连接重置而非 500**;`{"custom": "x"}`(str 无 .get)同理。C 版决策:建议映射为连接关闭(等价)或 500(列为有意差异),差分器规避此类输入
7. **404/400 形态不统一**:GET 兜底与静态 miss 均为 `{"error": "not found"}`(无 ok 键);POST 校验失败多为 `{"ok": false, "error": …}`;但 G6/P10 的 400 是 `{"error": …}`(无 ok)。逐路由照抄,别统一
8. **Content-Length 恒有、无 chunked**;请求体只认 Content-Length,无 `Transfer-Encoding` 处理;`_body_json` 任何失败静默 `{}`
9. **路径穿越**:`unquote` 先于规范化;两 root(STATIC_DIR、icons 时加 STATE_ROOT)各自 `normpath + startswith(root+sep)`;`/static/` 空路径 → 404;不查 symlink(静态树内若有 symlink 会被跟随——出厂树只读无 symlink,C 版可保持)
10. **GET 副作用**:GET `/api/theme` 可能重写 theme.json(自愈);GET `/api/apps` 可能复制图标进 STATE_ROOT + 写缓存;GET `/api/screenshot` 写文件。差分器注意顺序效应
11. **限额常量集中**(照抄):message 2000(截断不报错)、chat 条数 200、history 40、ctx 20(存)/6(客户端)/800(每条)、窗口文本 4096、input text 4096、clipboard 65536、notifs 100(整表 `[:100]` 丢尾、单条 `[-100:]` 保尾——两个方向!见 P5)、PIN 4-8 位数字、title 40、tag 24、title 80/body 400
12. **恒定行为**:P11 恒 403;P18 恒 501;`/favicon.ico` 200 svg;`/api/vm/act` 白名单为空集
13. **`Delete` 键行为 = Backspace**(删末字符,server.py:1965-1968),复刻勿"修正"
14. **mimetypes 版本差异**:.js 在 py3.10 是 `application/javascript`;以出厂 python3.10 录制为准,C 内建静态表即可
15. **意图解析/别名表**:9 条正则 + 19 组中文应用别名 + `_OPEN_STOP` 泛指词拦截(server.py:226-339),全量照抄;正则行为差异(Python `re` vs C regex)需在用例里覆盖中文与 `(?<![A-Za-z0-9_])` 环视
16. **LLM 请求**:非流式单发,`temperature=0.6, max_tokens=500, stream=false`,双 endpoint 顺序尝试,body 键序 `model,messages,temperature,max_tokens,stream`;**direct 尝试仅在 api_key 存在时进行**(无 key 整体跳过);HTTPS(需 TLS 栈);C 版可先只做"无 key→demo"与 mock base_url 两条可测路径
17. **随机/时间源**:`random.random()`(session id、pin salt)、`time_ns()`(截图名、通知 id)、`strftime` 多处;差分策略见 §4
18. **日志**:仅 `[HH:MM:SS] msg` 到 stdout,无访问日志,无文件日志;`PYTHONUNBUFFERED=1`(unit)保证实时。C 版等价即可,不进差分
19. **import 期失败**:端口/bind 校验在 import 即 SystemExit(退出码 1,消息中文);C 版 main 里同序校验同文案
20. **状态根回落**:无 `AIK_DESKTOP_ROOT` 时用 `<BASE_DIR>/data` 作可写状态根(与只读种子同目录!)——差分测试必须显式设 env,避免写到源码树
21. **START_TS/built**:进程生命周期不变;差分器归一即可(或两版同时刻启动不可行,归一更稳)
22. **壁纸规则**:仅 `STATIC_DIR/wallpapers/*.png` 且 >10240 字节;`gradient` 恒合法;壁纸名进 `_WALLPAPER_RE` 校验未用于 POST(POST 只对 list_wallpapers 白名单 + gradient,无正则)——注意 `_WALLPAPER_RE` 定义了但当前无调用点
23. **桌面快照窗口排序**:按 `z` 升序 stable sort;`_focus_window` 保证 z 严格递增,但外部篡改 desktop.json 可造并列(C 版 stable sort 语义要对齐)
24. **chats 会话存储是整文件读改写**(非 jsonl 追加):每次 append 重写全文件;C 版保持整文件重写(与 200 条上限、原子性配套)

---

## 8. 自检

1. **路由计数**:do_GET 分发分支 21 个(server.py:1501-1611,`/`+`/index.html` 合 1 支;含 GET `/api/chat?fallback` 专属支);do_POST 分发分支 18 个(server.py:1613-2028);合计 39 分支,§1.0 总表 39+1(统一 404)行与之对应。逐支点数核对过。
2. **静态清单**:MANIFEST-full.txt 分隔符 `===HASH===` 前 66 行(字节段)、后 66 行(哈希段),`grep -c`/`tail|wc` 复核均 66;§5 表 66 行;分类统计 10+44+7+1+4=66,字节合计 17,733,397。
3. **无密钥**:本报告全文不含任何 api_key/token/password 值;涉及处一律 `<REDACTED>` 或仅 bool(`key_loaded`)/字段名。检索词 `api_key|token|password` 在本文件中仅出现于字段名与说明,无值。
4. **行号抽查**(5 处,均在本会话 Read 输出中确认):
   - `server.py:102` — `def write_state_json(path, obj):` ✓
   - `server.py:943` — `def build_custom_theme(accent, base):` ✓(G8/P1 引用)
   - `server.py:1501` — `def do_GET(self):` ✓
   - `server.py:1803` — `elif u.path == "/api/chat":` ✓
   - `server.py:2148-2150` — chat 200 响应 dict ✓
5. 摸底范围核对:server.py 2,172 行全读;app.js 1,412 行全读(确认前端调用形态与 §1 路由一一对应:`/api/theme|wallpaper|apps|windows|windows/close|windows/focus|apps/launch|chat|chat/new|chat/history|chat/sessions|chat/rename|chat/delete|notifs|pin/*|power|stats|model|vm/status|vm/ai|vm/aiops|health|screenshot` 前端均有调用点,无前端调用而服务端未实现的路由);index.html/screenshot.py/theme.json/run.sh/service/zh_CN.json/README/MANIFEST/TASK-BOOK §5 全读。

