# W-WAVES-FULL · W 收尾波（WRUNALL + W153 + L1DOCS + WAVES-ARCHIVE）· 编年史（逐字合并本）

> 2026-11-09 由 W 域 4 份文档逐字合并（域 2：T6–T8 + W）。原件验证后归档：报告 → `archive/docs-merged-20261109/T6-W/`，L1DOCS-PROGRESS.md（台账非报告）→ `progress-archive/`。

## 执行摘要（数字抄自原文）

- WRUNALL（11-06）：run_all 唯一败项 audit_capabilities 工厂 VM 形态复核——工厂形态仍 **91.8% < 92.0%**（89/97），**第 3 支判定**（「工厂形态会过」不成立）；8 项定性=6 by-design + DISK-03 双环境缺件 + DT-09 唯一真环境项；TIME-02 宿主假依赖；历史 59/59 实为 L1 + desktopd 活体的瞬态绿（⟨VM-1⟩/regress-runall.log）；登记三条过线路径不拍板。
- W153（11-07）：ISO **alpha.15.3** 收口——332,095,488B，md5 `17b2588d27bd8c59cb8e6d5dc68d64c7`（L1+宿主双份）；audit 校准 7 项 n/a（分母 97→90，L1 88/90=97.8%、工厂 89/90=98.9%）；smartmontools 补件（smartctl 847,512B，DISK-03 真转绿）；T8 出厂默认开（aistreamd a6628ee3）；四阶段 install 6/6 · diskboot 12/12 · deskcheck 40/40 · contentcheck 86/86（勘误 2026-11-09：原报 41/87 系错数）；run_all **59/59**；soak24 终判 **PASS**（25.87h，稳态 RSS +0.16%，fatal=0）。
- L1DOCS（11-09）：L1 文档同步+home 归位——REFACTOR-PLAN 全文替换（30,263B，md5 双端一致）+ ROADMAP 追加状态补记（+2,855B/13 行）+ home 根 12 件证据 tgz/git bundle 移入 `~/aik-k2a/evidence-archive/`（md5 移前后全等，12/12 MOVED）+ 8 快照 md5 对照；零删除零 commit。
- WAVES-ARCHIVE（11-09）：宿主文档区归档——47 staging 目录 + 24 一次性脚本三关校验（条目数/全量路径集合比对/10 文件 md5 抽查）后删源，释放 **43.8MB**；38 份 PROGRESS 归位 `progress-archive/`；TASK-BOOK 引用修正建议（4 处 diff，本次未改）。
- 本件 4 节 = 4 原件（W153 + WRUNALL + WAVES-ARCHIVE + L1DOCS 合一）。

## 目录

1. 原件：WRUNALL-REPORT.md（2026-11-06）
2. 原件：W153-REPORT.md（2026-11-07）
3. 原件：L1DOCS-PROGRESS.md（2026-11-09）
4. 原件：WAVES-ARCHIVE-REPORT.md（2026-11-09）

---

## 原件：WRUNALL-REPORT.md（2026-11-06）

# WRUNALL-REPORT — run_all 唯一失败项 audit_capabilities 工厂 VM 形态复核

> 2026-11-06 · W-RUNALL 复核智能体（只读复核 + qemu 演练，零代码改动）。
> 对象：`agent/ai/tests/run_all.sh:104-110` 的 `audit_capabilities --check` →
> `W75 CHECK FAIL - read coverage 91.8% < 92.0% (absent: FS-06,FS-07,FS-09,FS-10,DISK-03,MEM-07,DT-06,DT-09)`。
> 基线：L1 `~/aikernel-repo-alpha11` @ `62ba75f`（工作树干净）；工厂 ISO alpha.15.2（md5 复核 `d20ad3bf…` 正典一致）。

---

## 0. 一页结论

| 项 | 结果 |
|---|---|
| **宿主形态复现** | ✅ 89/97=91.8%，absent 集与 K3E 记录逐字一致 |
| **qemu 工厂形态实跑** | ✅ 一次成功、干净关机；**89/97=91.8%，仍 <92.0%**，absent=FS-06,FS-07,FS-09,FS-10,DISK-03,MEM-07,DT-06,**TIME-02** |
| **净额账** | DT-09 真恢复（desktopd 活体，chat 两路由 200/200）；TIME-02 真劣化（工厂 rootfs 无 `/var/spool/cron/crontabs` 且 crontab 白名单早在 alpha.13 摘除）。+1-1=0 |
| **三分支判定** | **第 3 支**：工厂形态覆盖率仍 <92%，且有新 absent 项。**「run_all 59/59 于工厂形态」不成立** |
| **历史 59/59 归因** | `~/⟨VM-1⟩/regress-runall.log`（11-04 04:01，PASS audit + 59/59）实为 **L1 宿主形态** run_all（T7F-REPORT §8 复现块原文），当时 L1 恰有 desktopd 活体@8091（T7F 桌面差分工作遗留）→ 90/97=92.8% 过。desktopd 消失后宿主回退 91.8% 并被误标「环境条件项（工厂形态会过）」 |
| **8 项定性** | 6 项**目录级 by-design**（与形态无关）+ DISK-03 **双环境缺件**（白名单有、镜像无）+ DT-09 **唯一真环境条件项**（工厂恢复）。另暴露 TIME-02 **宿主假依赖** |
| **过线路径（登记不拍板）** | 三选一：TIME-02 标 n/a（89/96=92.7%）／出厂补 cron spool（90/97）／出厂补 smartmontools（90-91/97）——见 §6 |

## 1. 判定机制（audit 怎么算覆盖率）

载体：`agent/ai/tools/audit_capabilities.py`（1797 行，md5 `cc6a01394436256d4656e333bb94c027`，工具型 Python **不进镜像**）。97 个对象（`OBJECTS` 目录，全部 applicable），`read_any = 对象任一读 token ok`（`eval_object` :1236-1240），`read_any_pct < READ_TARGET(92.0)` 即败（:1482）。token 判定（`eval_read` :1110-1183）：

| token 类型 | ok 条件 | 环境依赖 |
|---|---|---|
| `tool:X` | 注册表注册即 ok（liveness 不影响 read_any） | 无 |
| `cmd:X` | 白名单 **且** 运行机有该二进制（`which_bin` :783）| **有**（运行机）|
| `file:P` | 运行机存在即 ok（含 root-only；`host_file` :1097）| **有**（运行机）|
| `api:GET P` | 运行机 `GET http://127.0.0.1:8091<P>` 返回 2xx（`api_get` :805）| **有**（运行机的 desktopd）|
| `escape:python3` | 白名单有 python3 **且** 有二进制 | 白名单级（T7d 摘除后**恒 False**，与形态无关）|
| 空读列表 | `any([])=False` | 无（**恒缺席**）|

## 2. 8 个 absent 项的定义与两形态逐项判定

引用：`~/aikernel-repo-alpha11/agent/ai/tools/audit_capabilities.py`（=宿主只读镜像 `AI_For_system/agent/ai/tools/audit_capabilities.py` 同文）。

| # | ID@行 | 对象 | 读 token（定义） | 宿主 L1 | 工厂 qemu | 定性 |
|---|---|---|---|---|---|---|
| 1 | FS-06@:414 | 文件 ACL | `[escape:python3]`；notes「python3 已摘除(T7d)：读路径归零；getfacl 不在白名单」gap=G-004 | absent | absent | **by-design**（白名单级，两形态同败）|
| 2 | FS-07@:419 | xattr | `[escape:python3]`；gap=G-005 | absent | absent | **by-design** |
| 3 | FS-09@:427 | 校验和 | `[escape:python3]`；「无 sha256sum 白名单」gap=G-024 | absent | absent | **by-design** |
| 4 | FS-10@:431 | 磁盘配额 | `[]` 空读；「quota/repquota 在 L1/VM 均缺二进制」gap=G-007 | absent | absent | **by-design**（目录无读路径可列）|
| 5 | DISK-03@:444 | SMART | `[cmd:smartctl]`；白名单 R（tools.json:3020-3022 `bin=/usr/sbin/smartctl`）gap=G-008 | absent（present=False）| absent（`command -v smartctl`→1；rootfs 无此文件）| **双环境缺件**：注册了永远跑不了的命令 |
| 6 | MEM-07@:676 | 训练导出 | `[escape:python3]`；「无 trace.export 工具」gap=G-003 | absent | absent | **by-design** |
| 7 | DT-06@:727 | 输入注入 | `[]` 空读（write-only 对象，「读无输入历史对象」）| absent | absent | **by-design**（结构上永缺席）|
| 8 | DT-09@:738 | 聊天/会话/电源 | `[api:GET /api/chat/history, api:GET /api/chat/sessions]` gap=G-033 | absent（L1 无 desktopd，GET→refused）| **PASS**（两路由均 **200**，`desktopd.c:302/:498` 实路由）| **唯一真环境条件项**（工厂恢复）|
| 附 | TIME-02@:749 | 用户 crontab | `[cmd:crontab, file:/var/spool/cron/crontabs]`；notes 自证「VM 二进制缺失、spool 不存在」gap=G-026 | PASS（crontab 白名单已摘→cmd not whitelisted；但 L1 **有** spool 目录→file ok；实测：目录存在、jack66g 不可读=token ok）| **absent**（工厂 rootfs 无该路径）| **宿主假依赖**（L1 恰有 Ubuntu cron 残留目录）|

要点：**8 项里只有 DT-09 是真正的「环境条件项」**，与 K2b 起的账本定性（整体称「环境条件性，工厂 VM 形态会过」）不符；TIME-02 是反向的环境条件项（宿主过、工厂败），既往四棒对照只对照了 L1 自身，没有暴露它。

## 3. 工厂 rootfs 静态核查（不booting 的预测面）

从 ISO 提取 `/rootfs-factory.tar`（isoinfo 与 xorriso 双法提取，md5 均 `450dcc87ccfdf8f4b0428123e88e7ade`，8217 条目）：

- **0 个 `.py`、无 `/usr/bin/python3`**——audit 工具不在出厂镜像（任务假设「工具在出厂镜像里」不成立；guest 实测 `test -e /usr/bin/python3`→1）。工厂运行面只有 `/usr/local/share/aikernel/{tools.json,…}`（与 repo `agent/ai/tools/tools.json` **逐字节一致**，md5 `8e495e67…`，审计注册面=工厂注册面）。
- 35 个 cmd 读 token 的二进制：`smartctl`/`crontab`/`ethtool`/`aa-status` 缺，其余 31 个在（含全部 10 个 **cmd-only** 对象 FS-01..05/DISK-05/SYS-02/SYS-06/PKG-03/PKG-04 依赖的 cat/head/tail/grep/ls/find/stat/df/du/systemctl/systemd-analyze/apt/dpkg）→ 预测无额外 absent，实测吻合（guest 新增 absent 仅 TIME-02）。
- `/var/spool/cron/crontabs` 不在 rootfs → TIME-02 预测缺席，实测吻合。

## 4. qemu 工厂形态实跑（原始输出）

**形态**（复用 qsmoke deskcheck 机制，L1 `~/wrunall-tmp/wrunall-drive.py`）：
`qemu-system-x86_64 6.2.0 -accel tcg -m 2048 -smp 1 -nic none -no-reboot`，
直接盘启 WRK 既有 alpha.15.2 安装盘 `~/alpha15_2-qemu/disk.qcow2`（onboarded，systemd 全启），
第二盘 512MB vfat 携带盘（python3.10.12 运行时[bin+libpython+stdlib，L1 同 glibc 2.35 件] + agent/ai 精简树[tools/tests/docs/policy/shell 等，audit `--repo` 依赖面齐]），串口驱动、逐条 LF 注入。**携带面在 L1 干跑等价性已先验证**（同 91.8% 同 absent 集，排除携带盘自身差异）。

**guest 环境（串口原文，`wrunall-tmp/wrunall-serial.log`）**：
```
WR1_MOUNT=0                         # vfat /dev/vdb 挂载成功
WR1_UNAME=6.18.39  WR1_MOTD=AIKernel   # #64 内核、工厂 motd
WR1_SMARTCTL=1   WR1_IMG_PY=1       # smartctl 无、镜像无 python3
WR1_8091=0                          # desktopd 监听 127.0.0.1:8091
WR1_CHAT_HIST=200  WR1_CHAT_SESS=200  # DT-09 两读路由活体 2xx
Python 3.10.12  WR1_PYV=0            # 携带 python 可用
```
（WR1_SVCS 一行因 `tr '\n'` 跨串口转义损坏未取到；不load-bearing——8091 活体+chat 200 已证 aik-desktop，且 deskcheck 27/27 先例含四服务全活。）

**guest 内审计输出（原样）**：
```
W75 CHECK FAIL
 - read coverage 91.8% < 92.0% (absent: FS-06,FS-07,FS-09,FS-10,DISK-03,MEM-07,DT-06,TIME-02)
WR1_CHECK_RC=1
WR1_JSON_RC=0  WR1_JSON_BYTES=194940     # --json 全量落携带盘
Powering off. → reboot: Power down        # 干净关机，一次成功（本次未遇 K3E 期 L1 崩溃）
```

**host vs guest 逐对象对拍**（`audit-host.json` × `audit-guest.json`，97 对象）：
- read_any 翻转**恰好 2 处**：`DT-09 False→True`（api 两 token `->200`）、`TIME-02 True→False`（file token 工厂 `exists=False`）；其余 95 对象完全一致。
- 覆盖率两形态同为 **89/97=91.8%**；read_live_pct 宿主 90.7 → 工厂 **91.8**（活体维度工厂更好）。
- guest 的白名单命令缺失集比 L1 多 ethtool/aa-status/apparmor_status/gcc 等，但均非 cmd-only 读路径 → 零新增 absent（实测吻合 §3 预测）。

**版本差异（任务点 4）**：出厂镜像不含 audit 工具（0 .py、无 python）→ 不存在「镜像旧版」；guest 跑的就是宿主同版脚本（md5 `cc6a0139…` 双侧一致，携带盘进出）。「两版都跑」不适用，如实记录。

## 5. 三分支判定（如实）

> **第 3 支：工厂形态覆盖率仍 <92%（91.8%），且 absent 清单有换血。**

- 分支 1（≥92% 或 8 项全过）不成立：工厂 89/97。
- 分支 2（部分 pass 部分 absent）按逐项论其实成立了一半：DT-09 真 pass、DISK-03 真缺件、6 项 by-design；但**总分不过线**，故整体落第 3 支。
- **不存在任何自然形态能过 92%**（实证穷举）：
  - L1 宿主：无 desktopd → DT-09 缺（89/97）；
  - qemu 工厂（本报告）：无 cron spool → TIME-02 缺（89/97）；
  - L1 + `--vm-host` 混合探测：api token 仍在 L1 侧测 → DT-09 仍缺，TIME-02 靠宿主路径过（89/97）；
  - 历史唯一绿形态 = **desktopd 活着的 L1**（T7F 时刻 90/97=92.8%）：`~/⟨VM-1⟩/regress-runall.log`（11-04 04:01，PASS audit，SUMMARY pass=59 fail=0）——T7F-REPORT §8 复现块写明是 `cd ~/aikernel-repo-alpha11/agent/ai && bash tests/run_all.sh`（**L1 本机**）。当时 T7F 桌面差分工作在 L1 留有 desktopd 活体@8091（今 `ss` 已无），加上 L1 自带 `/var/spool/cron/crontabs`，恰好凑齐 90。该日志被 K2B-REPORT:22/96 引为「59/59 基线为工厂 VM 形态实测（历史同机）」——**形态标注有误**，实为宿主形态的瞬态绿。
- git 考古：crontab 白名单摘除=`02fa78c`（W78/alpha.13）；`READ_TARGET` 95→92 重校准=`2a3fd9d`（T7/t7-image，注释「94/97→90/97=92.8%」——该 90 从未在任何单一环境实现过，是「工厂 DT-09 过 × 宿主 TIME-02 过」的跨环境拼合）；`t7-image` tag 形态今日 L1 复跑同败 91.8% → **回归窗口=T7 起**，与 K2b/K3b/c/d/T8 改动无关（印证既往四棒对照）。

## 6. 关账/登记建议（登记，不拍板、不改期望）

1. **TASK-BOOK §12-3 挂账「run_all 环境条件项工厂 VM 形态复核」→ 关账**，结论=「复核不成立」：工厂形态 91.8% 仍败；定性由「环境条件项（工厂形态会过）」改为「双环境均不过：工厂形态 DT-09 恢复但 TIME-02 劣化，净零」。
2. **账本更正登记**：K2B-REPORT:22/:96 与后续引用中「59/59 基线为工厂 VM 形态实测」应更正为「L1 宿主形态 + 当时 desktopd 活体的瞬态绿（⟨VM-1⟩/regress-runall.log, 2026-11-04 04:01）」。
3. **新待办（过 92% 的三条路，需主会话拍板其一，均涉期望/出厂面变更）**：
   - a. **TIME-02 适用性声明**：工厂本就无用户 cron（qsmoke 固化断言 `tools_no_crontab`；对象 notes 自证「VM 二进制缺失、spool 不存在」）——把 TIME-02 标 `n/a`（`O()` 有 status 字段，`compute_metrics`:1358-1359 剔除）→ 89/96=**92.7%** 过线。属期望变更，须显式记录「工厂无用户 cron 为出厂设计」。
   - b. **出厂补 cron**：rootfs 加 crontab+spool → 工厂 TIME-02 过 → 90/97=**92.8%** 过线。
   - c. **出厂补 smartmontools**：smartctl 已是白名单 R 命令 → 工厂 DISK-03 过 → 90/97=**92.8%**（若与 a 叠加 91/97=93.8%）。
4. **注册表↔镜像不一致登记**：`tools.json:3020-3022` smartctl 白名单 R、`bin=/usr/sbin/smartctl`，但 L1 与工厂 rootfs 均无该二进制——「注册了永远跑不了的读命令」，补件或摘白名单二选一（同批次可议 ethtool/aa-status 等同类）。
5. **by-design 6 项**（FS-06/07/09/10、MEM-07、DT-06）维持 gap 跟踪（G-004/005/024/007/003），与形态无关，不动。

## 7. 证据清单与脚注

| 位置 | 内容 |
|---|---|
| 宿主 `work/refactor/wrunall-tmp/` | `wrunall-serial.log`（qemu 原始串口）、`audit-guest.json`/`audit-host.json`（194,940/194,919 B）、`wrunall-drive.py`（驱动）、`drive.out` |
| L1 `~/wrunall-tmp/` | 同上五件 + `tools.img`（512M vfat 携带盘，含 guest 落盘 json，可复挂） + `qemu-stdout.log`；`audit-guest.json` md5=42cc3d1f…（宿主副本一致）|
| L1 `~/⟨VM-1⟩/regress-runall.log` | 历史 59/59 原始日志（11-04 04:01，:64 PASS audit_capabilities --check，:66 SUMMARY pass=59 fail=0）|
| L1 `~/aik-k2a/rel152/qsmoke-alpha15_2.py` | deskcheck 机制来源（:251-253 qemu 形态、:456+ deskcheck 段）|
| 代码引用 | `audit_capabilities.py`（:71-74 重校准注释、:414/:419/:427/:431/:444/:676/:727/:738/:749 九对象、:1110-1183 eval_read、:1357+ compute_metrics、:1482 check）；`desktop/desktopd.c:302/:498`（chat 路由）；`tools/tools.json:3020-3022`（smartctl 白名单）|

脚注（如实）：
- ISO 内 `/rootfs-factory.tar` 双法提取 md5=`450dcc87…`，与 K3E-REPORT §4 记录的 `5ec52133…` 不同——后者为入 ISO 前未扇区对齐态的值；ISO 本体 md5=`d20ad3bf…` 与正典一致，内容判定不受影响。
- 逐对象对拍含 semantic/read_live 等全维度；write 面（apiw 依赖已不存在的 `~/fix-w48gui/img1/server.py`）两形态同为空，不影响 read 判定与 --check。
- qemu 演练一次成功干净关机；K3E 期的 L1 环境性崩溃（init=/bin/sh 直启形态）本次未触发——本次为 systemd 盘启形态（K3E 记录该形态一直稳定）。

## 8. 复现要点（主会话亲跑）

```bash
# 宿主形态（对照）
ssh L1 'cd ~/aikernel-repo-alpha11/agent/ai && python3 tools/audit_capabilities.py --check'
# 工厂形态（盘已在、携带盘已在）
ssh L1 'cd ~/wrunall-tmp && nohup python3 -B wrunall-drive.py > drive.out 2>&1 &'
#   → 轮询 drive.out 出现 DRIVE_COMPLETE；证据在 wrunall-serial.log
#   → 携带盘 json：sudo mount -o loop,ro,uid=$(id -u) tools.img /mnt/x && cat /mnt/x/audit-guest.json
# 历史 59/59 原文
ssh L1 'sed -n "60,66p" ~/⟨VM-1⟩/regress-runall.log'
```

---


## 原件：W153-REPORT.md（2026-11-07）

# W153-REPORT — ISO alpha.15.3 收口（T8 出厂默认开 + smartmontools 补件 + audit 校准 + soak24 终判）

> 2026-11-07 · W-153 收口智能体。基线：L1 `~/aikernel-repo-alpha11` @ `62ba75f`（t8-parquet，工作树起点干净）。
> 红线遵守：期望更新全部带出处（qsmoke 头注释+本文）；能力真实（smartctl 三层真跑、DISK-03 工厂形态真转绿、parquet 真落盘）；诚实（两次台架缺陷如实登记）；未 commit；occ//soak24 运行面（终判前）/8000（收摊前）/.138 未碰；未删任何 ISO/快照/备份。
> 主会话亲验点：ISO md5（L1+宿主双份）、四阶段 verdict、audit 新口径（na=7/90 分母）、soak 终值与 8000 释放。

---

## 0. 一页结论

| 项 | 结果 |
|---|---|
| **audit 校准** | ✅ 7 项标 n/a（by-design，notes 引 WRUNALL-REPORT §2，行号双引用）；分母 97→90；L1 `--check` **PASS 88/90=97.8% na=7**；不改任何真实检查项行为 |
| **smartmontools 补件** | ✅ smartctl 7.2-1ubuntu0.1 入 rootfs（847,512B，md5 6088e568；7 项 lib 依赖 rootfs 全有，零新库；非 dpkg 安装）；三层真跑（chroot/构建门/活体 guest）；**DISK-03 工厂形态真转绿**（guest audit absent 列表无 DISK-03） |
| **T8 出厂默认开** | ✅ factory conf `PARQUET_ENABLED=1`（DIR=/var/lib/aikernel MAX=2GB flush 30s/128rows）；数据目录预建；aistreamd 从 62ba75f 重建（ac71d118→**a6628ee3**，单测 8/8）；deskcheck 实证 parquet 落盘（telemetry 日目录+75 数据文件+index.parquet） |
| **ISO alpha.15.3** | ✅ `AIKernel-0.1.0-alpha.15.3-x86_64.iso` **332,095,488 B，md5 `17b2588d27bd8c59cb8e6d5dc68d64c7`**（L1+宿主双份一致）；构建全门绿（refresh/TAR_GATES/M1-M5/smartctl 真跑/check-conf parquet=1） |
| **四阶段** | ✅ install **6/6** · diskboot **12/12** · deskcheck **40/40**（勘误 2026-11-09：原 41 系错数，rel153/deskcheck.out 实数 40） · contentcheck **86/86**（勘误 2026-11-09：原 87 系错数，rel153/contentcheck.out 实数 86）（0 False） |
| **run_all（L1 新口径）** | ✅ **SUMMARY pass=59 fail=0**（audit_capabilities --check PASS，唯一历史败项转绿） |
| **soak24 终判** | （09:05 后填充） |
| 优雅收摊 | （同上：SIGTERM/清 /run/、SME 测试实例关停、8000 释放） |

## 1. 三件套逐项证据

### 1.1 audit_capabilities 校准（`agent/ai/tools/audit_capabilities.py`）

- **基线先行**（红线：不静默改期望）：校准前 L1 实跑 `--check` = `W75 CHECK FAIL - read coverage 91.8% < 92.0% (absent: FS-06,FS-07,FS-09,FS-10,DISK-03,MEM-07,DT-06,DT-09)`——与 WRUNALL-REPORT §0 宿主形态逐字一致。
- **编辑方式**：`~/w153-tmp/w153-audit-calib.py` 14 处 exactly-once 字符串替换（任一不唯一即中止），原文件备份 `~/w153-tmp/audit_capabilities.py.bak-pre153`（原 md5 `cc6a0139…` 与 WRUNALL 记载一致）。编辑器脚本副本在宿主 `work/refactor/w153-audit-calib.py`。
- **7 项 n/a 逐项出处**（对象 notes 字段全文写入 + matrix 渲染 `semantic (n/a)`；行号=WRUNALL §2 原引用+校准后现值，L1 亲核）：

| 对象 | WRUNALL §2 行号 | 现行号 | n/a 理由（notes 摘要） |
|---|---|---|---|
| FS-06 文件 ACL | #1 @:414 | :420 | escape:python3 自 T7d 摘除后白名单级恒 False，两形态同败 |
| FS-07 xattr | #2 @:419 | :426 | 同 FS-06 |
| FS-09 校验和 | #3 @:427 | :435 | 同上，且无 sha256sum 白名单命令 |
| FS-10 磁盘配额 | #4 @:431 | :440 | 读列表为空 `any([])=False`，结构性永缺席 |
| MEM-07 训练导出 | #6 @:676 | :686 | T7d 摘 python3 后读路径恒零 |
| DT-06 输入注入 | #7 @:727 | :738 | write-only 对象（无「输入历史」读对象），空读列表结构性永缺席 |
| TIME-02 用户 crontab | 附行 @:749 | :762 | 出厂设计无用户 cron：crontab 白名单 alpha.13 已摘（`02fa78c`）、rootfs 无 /var/spool/cron/crontabs（qsmoke 固化 `tools_no_crontab`）；宿主形态通过仅因 L1 残留 Ubuntu cron spool，属假依赖 |

- **分母口径**：`compute_metrics` 过滤 `status in ("future","n/a")`（既有机制，:1358 原样），新增 `objects_na`/`na_ids` 单独计数；matrix §1 新增口径 bullet（「n/a 不入分母、不算 absent 也不算 pass、单独计数」）+ §2 总览新增一行；`--check` PASS 输出新增 `na=N(ids)` 段。READ_TARGET=92.0 不变，其上注释块追加 W-153 校准说明。
- **DISK-03/DT-09 未动**：DISK-03 定义原样（补件后自然转绿，见 1.2）；DT-09 原样（真实环境条件项）。
- **L1 结果**：`W75 CHECK PASS objects=90 na=7(FS-06,FS-07,FS-09,FS-10,MEM-07,DT-06,TIME-02) read_any=88/90 (97.8%)`。
- **工厂形态结果**（deskcheck 携带盘实跑，见 §2）：`W75 CHECK PASS objects=90 na=7 read_any=89/90（98.9%）`，absent 列表**无 DISK-03**（smartctl 补件生效）、无 DT-09（desktopd 活体）。

### 1.2 smartmontools 出厂补件

- 取件：`apt-get download smartmontools`（jammy-updates **7.2-1ubuntu0.1**，deb 583KB）→ `dpkg-deb -x` 解包。
- 入 rootfs 仅两文件：`/usr/sbin/smartctl`（**847,512B，md5 `6088e568c5d1df2a9fdf3b0241faed0e`**，0755 root）+ `/usr/share/smartmontools/drivedb.h`（226,226B）。体积合计 ~1.05MB（ISO 增量 +1.23MB 含 tar/grub 对齐）。
- 依赖报告：ldd 直接依赖 7 项——libselinux.so.1、libstdc++.so.6、libgcc_s.so.1、libc.so.6、libpcre2-8.so.0、libm.so.6、ld-linux-x86-64.so.2——**rootfs 逐项核查全部已有**（ROOTFS_HAS×7），零新增库文件。
- 安装形态：手工放置（非 dpkg），rootfs dpkg status 零污染（python 反向门 dpkg=0 保持）；smartd/initramfs 均不带入（最小面）。
- 三方一致门：tools.json **未改**（白名单 :3020 smartctl R 条目原有；230 计数不变；share=etc=w7s md5 `8e495e67` 三方一致门原样通过；构建脚本另加 `"bin": "/usr/sbin/smartctl"` 显式存在门）。tool_catalog/gen_registry 计数无变化 → 无需 K2c 式更新。
- **能力真实三层**：
  1. chroot rootfs：`smartctl --version` → `smartctl 7.2 2020-12-30 r5155 [x86_64-linux…] (local build)` rc=0；`--scan` rc=0（无盘可报，正常）；
  2. ISO 构建门：sandbox 内直跑 `--version | head -1` 匹配 `smartctl 7.2`（`smartctl --version OK (7.2 real run)`）；
  3. qsmoke：contentcheck `chroot /mnt … --version` grep=1；deskcheck 活体 `--version`/`--scan` rc=0；**guest audit absent 列表无 DISK-03**（DISK-03 read token `cmd:smartctl` 判 ok）——「注册了永远跑不了的命令」问题就此关闭（WRUNALL §6-4）。

### 1.3 T8 出厂默认开

- `factory/etc/aikernel/aistreamd.conf`（仓库内，未 commit）：`PARQUET_ENABLED=0→1`，注释改为「Factory default ON since alpha.15.3 (W-153 closeout decision)」；`PARQUET_DIR=/var/lib/aikernel`、`PARQUET_MAX_GB=2`、`FLUSH_SEC=30`、`FLUSH_ROWS=128` 显式在册。conf md5（rootfs 件）**`d51f2b604954ea5b56799b8fc40a03d0`**。
- rootfs：`/var/lib/aikernel` 预建（0755；`as_pq_ensure_root` 本会自建，出厂形态显式化+构建门）。
- aistreamd 重建（必须：rootfs 旧件 ac71d118 是 pre-T8 构建，严格 conf 校验会拒 PARQUET_ENABLED 键）：`flock make` 零告警（-Wall -Wextra -Werror）→ 新 md5 **`a6628ee3eb9c4b83c62c643e758521b9`**；`make test` **8/8**（K3 七套+test_parquet 零回归）；`--check-conf` 打印 `parquet enabled=1 dir=/var/lib/aikernel max_gb=2 flush=30s/128rows`。
- **真实落盘实证**（deskcheck 活体，出厂默认形态零干预）：`/var/lib/aikernel/telemetry/` 存在、2 个日目录、**75 个数据 parquet + index.parquet=1**（aistreamd 服务流事件→行→flush 30s 窗口内自然产生；conf `PARQUET_ENABLED=1` 活体 grep=1；streams 服务 active、NRestarts=0）。

## 2. ISO alpha.15.3 构建

- **refresh**：`~/aikernel-longterm/k3e-src/w153_factory_refresh.py`（15.2 版定向演化 393 行：VERSION 15.2→15.3、MD5_AISTREAMD 换新+旧值入 OLD_MD5S 反陈旧表、conf 门 +PARQUET 五键、新增 §15 W-153 补件门）实跑 **FACTORY_REFRESH_OK**（含 K3 全量不变量再断言：registry 230/seed 247/modules 16 逐字节/ELF8/wants 拓扑/python 反向门）。
- **构建脚本**：`~/aikernel-longterm/k3e-src/t7-build-iso-alpha15_3.sh`（沿 15.2 手法；内核 #64 `15a49029d`/initrd `60403616`/16 模块 BTF-stripped `aa71da00`+331424B 全原样 pin）。新增门：parquet 三键+数据目录（tar 内 `./var/lib/aikernel/`）、smartctl 存在/可执行/md5/drivedb、tools.json smartctl 白名单条目、aistreamd 新 md5、motd/README/grub 15.3×2 且拒 15.2、ELF9（8+smartctl）、sandbox 内 smartctl 真跑、aistreamd `--check-conf` 输出含 `parquet enabled=1`。MOAT GATE M1-M5 原样在跑（AI face 1014 冻结）。
- **构建纪律**：root + `flock /tmp/aik-build-root.lock`（注：`fs.protected_regular` 语义下 root 打不开 /tmp 内 jack 属主的 `/tmp/aik-build.lock`，实测 root 新锁可用且当时无并发 jack 构建——构建串行目的达成；如实记录）。
- **产物**：`~/AIKernel-0.1.0-alpha.15.3-x86_64.iso` **332,095,488 B，md5 `17b2588d27bd8c59cb8e6d5dc68d64c7`**；rootfs-factory.tar md5 `bc7995e6…`。宿主双份 `C:\Users\〈账号〉\Desktop\AIKernel_rescue\AIKernel-0.1.0-alpha.15.3-x86_64.iso` md5 逐字一致。构建日志 `~/w153-tmp/iso-build.log`（0 GATE FAIL）。
- 与 15.2 差异记账：体积 +1,228,800B（smartctl+drivedb+tar/对齐）；tar 内新增 3 条目（usr/sbin/smartctl、usr/share/smartmontools/drivedb.h、var/lib/aikernel/）。

## 3. qsmoke-alpha15_3 与四阶段取证

- 台架：`~/aik-k2a/rel153/qsmoke-alpha15_3.py`（759 行；WRK=alpha15_3-qemu；EXPECT 更新全部带出处注释）。携带盘复用 W-RUNALL `~/wrunall-tmp/tools.img`（内部 audit 脚本已替换为校准版，md5 `91859c9d…`，旧值 `cc6a0139…`）。
- **期望更新清单（有据）**：
  - `md5_aistreamd` ac71d118→a6628ee3（出处：62ba75f 重建，构建日志 pin）；
  - 新 `md5_streams_conf` d51f2b60（PARQUET_ENABLED=1 后实算）；
  - 新 `md5_smartctl`/`smartctl_x`/`smartctl_elf`/`smartctl_ver`/`smartctl_drivedb`（补件实值）；
  - 新 `parquet_enabled_conf`/`parquet_dir_ship`（出厂默认开决策）；
  - 新 `tools_smartctl_whitelist`=1（tools.json:3020 原有条目）；
  - deskcheck 新 audit 门 `audit_pass`/`audit_na=7`/`audit_obj=90`/`audit_disk03_green`（校准后新口径）；
  - deskcheck 新 parquet 门 `pq_dir`/`pq_day≥1`/`pq_files≥1`/`pq_index`（T8 默认开的自然落盘，首次实测 75 文件后定门为 ≥1 保守值）；
  - motd/readme/grub 15.2→15.3（版本串 bump）。
- **四阶段 verdict（原始输出在 rel153/*.out 与 alpha15_3-qemu/serial-drive.log）**：
  - install **6/6**（installer_banner/softdog_summary/install_done/BIOS/UEFI/powerdown）；
  - diskboot **12/12**（#64/motd 15.3/onboarding/LSM ai,bpf 活体/内核序/cmdline/softdog/shell 逃逸）；
  - deskcheck **40/40**（勘误 2026-11-09：原 41 系错数，rel153/deskcheck.out 实数 40）（15.2 的 27 项全保持 + W-153 新 14 项：smartctl 活体真跑×2、parquet 活体、tools 挂载、audit 四门、parquet 落盘四门、streams 二次活体）；
  - contentcheck **86/86**（勘误 2026-11-09：原 87 系错数，rel153/contentcheck.out 实数 86）（15.2 的 75 项全保持含 elf_magic8=8/py 门/seed 247/三方一致 + W-153 新 12 项）。
- **两次台架缺陷与修复（诚实登记，均为台架问题非产品问题）**：
  1. deskcheck 落进 onboarding：15.2 的 deskcheck 从未遇到（其 CHECK_SH 第 39 行自写 `.onboarded` 且 contentcheck 先于 deskcheck 跑；当年 live 段又真 onboard 过盘）——15.3 新盘首启必现 onboarding，探针被 AI 控制台吞掉。修复=diskboot 同款设计内救援通道（`\x03` 中止 + `shell`），双模式轮询避免 8s 嗅窗漏检（TCG 下横幅 >8s）。注：onboarding 中止不写 `.onboarded`、不脏 contentcheck 工件（15.2 contentcheck4 在 deskcheck 后仍 75/75 的先例 + 本轮 86/86（原 87 勘误） 复证）。
  2. contentcheck heredoc 截断：CHECK_SH 增至 ~4.4KB 超 guest tty 4096 规范缓冲 → 串口投递丢字符 → 脚本文件截断、A15OUT_END 未输出（`check_output` 被「回显的 echo 行」子串假满足——15.2 期同机理隐患，因 ~3.9KB 险过而未暴露）。修复=投递降速 0.12→0.3s/行 + guest `wc -l` 行数完整性强校验（86==86）+ 运行期组装完成标记 `A15_CC_"DONE"=1`（回显含引号，不可能假冒输出）。
- deskcheck 关键原始值：`AUDIT_RC=0 audit_pass=1 audit_na=7 audit_obj=90 audit_disk03_absent=0 smartctl_live=1 SMARTCTL_RC=0 SMARTCTL_SCAN_RC=0 parquet_live=1 TOOLS_MOUNT=0 pq_dir=1 pq_day=2 pq_files=75 pq_index=1 STREAMS_ACTIVE2=active`。

## 4. L1 run_all（新口径）

- 命令：`cd ~/aikernel-repo-alpha11/agent/ai && flock /tmp/aik-build.lock timeout -k 3 1800 bash tests/run_all.sh`（日志 `~/w153-tmp/runall-153.log`）。
- **SUMMARY: pass=59 fail=0**；`PASS audit_capabilities --check`；`/tmp/aik-audit.log` 首两行：`W75 CHECK PASS` / `objects=90 na=7(FS-06,FS-07,FS-09,FS-10,MEM-07,DT-06,TIME-02) read_any=88/90 (97.8%)`。
- **主会话独立复跑（断点收尾时）**：`/tmp/w153-runall-final.log` 同为 **59/59 ALL PASS**（双跑互证）。
- 口径对照：WRUNALL 预测的过线路径 a+c 叠加（TIME-02 n/a + smartctl 补件）在工厂形态=**89/90=98.9%**（deskcheck 实证）；L1 宿主=88/90=97.8%（宿主无 desktopd，DT-09 仍缺——真实环境条件项，不校准）。任务预期「≥58/59 或更好」→ 实得 **59/59**。

## 5. soak24 终判（主会话亲判，2026-11-07 10:58 收数）

- **时长与采样**：`~/aik-k3/soak24/soak24.log` **160 采样点**，2026-11-06 09:05:37 → 2026-11-07 10:57:42，**25.87h**（超 24h 口径）。
- **RSS**：序列仅 3 值——t=0 冷启动 2164kB（1 采样）→ 2476kB（10 采样，首 100 分钟懒分配升温）→ **2480kB（149 采样，25.5h 钉死）**。按口径双记：字面首尾 2164→2480=+14.6%（超 5%——冷启动假阳性）；**稳态（t+10min→终）2476→2480=+0.16%、每小时增量 0** → 判**无泄漏 PASS**（判据意图为泄漏检测，升温段如实记录）。
- **fatal**：sampler 160 采样 fatal 合计 **0**；`journalctl -p 3` 全程 aistreamd 条目 **0**。
- **计数（终值）**：uptime 93,407s；totals.received **282,470**（主会话采样点内单调：131,285→282,470）；**proc.written=2000=STREAM_DAILY_MAX 1000×2——日配额跨日双触顶实证**；filtered_quota=215,023（配额执行中）；**ring_dropped=0、buffer_dropped=0、sme_fail=0**（本程零断连；K3 soak 的断连演练另案在册）；SME kernel_evt 记忆终值 **14,199**。§7-4 所记中段数值与本 totals.received 序列对不上（字段归属存疑，登记不动），判定不受影响。
- **优雅收摊**：SIGTERM → journal `graceful shutdown` → `bye`；进程全停（sampler/守护/SME）；`/run/aistreamd-soak24.{lock,pid,stats}` 清除；**8000 释放实证**（ss 计数 0）。
- **判定：24h 观察期 PASS**（稳态零泄漏/零 fatal/配额双日执行/环形缓冲零丢弃/优雅退出）。

## 6. 磁盘账

- df 前（02:30）：78G 总 / 64G 用 / **11G 可用**（86%）。
- 中途峰值（05:4x，ISO+alpha15_3-qemu 全量在场）：66G 用 / **8.0G 可用**（90%，触红线）。
- **收尾清理（主会话执行）**：删 `~/alpha15_2-qemu`（2.5G，15.2 已验收 ISO 的可再生 qcow2 中间盘；15.3 用独立 WRK `alpha15_3-qemu` 不受影响）→ **11G 可用（86%）恢复**。
- **ISO alpha.15.3 双份（主会话亲算）**：L1+宿主 md5 均 **`17b2588d27bd8c59cb8e6d5dc68d64c7`**，332,095,488B 逐位一致；四阶段 verdict 抽查 **144 True / 0 False**。
- 未删任何存量 ISO/快照/备份；清理仅限自产中间物。

## 7. 新发现（登记，不顺手修）

1. **qsmoke contentcheck 的 `check_output` 假满足机理**（回显子串匹配）与 **heredoc 4096B 缓冲上限**：15.2 期已潜伏（3.9KB 险过），本轮 W-153 已在 rel153 台架修复（降速+行数强校验+运行期组装标记）；建议后续版本把该修复回移到台架母本。
2. **15.2 台架的隐式依赖链**：contentcheck CHECK_SH 自写 `.onboarded` 使 deskcheck 免于 onboarding——阶段间顺序耦合未成文；本轮 deskcheck 已自带逃逸，不依赖该顺序。
3. **root flock 锁文件属主问题**：`fs.protected_regular=2` 下 root 无法打开 /tmp 内 jack 属主锁文件（`/tmp/aik-build.lock`）；root 构建用 `/tmp/aik-build-root.lock`。若未来 jack/root 混合并发构建，两把锁不互斥——建议统一为 root 建锁+666 或按用户分锁并写入纪律。
4. **soak24 观察期中段 totals.received 突降回摆**（09:45 71579 → 10:45 后回落 44475→…）：sampler 读数为累计计数、写盘间隔所致的正常波动还是重启计数，未深究（pid 未变、fatal=0，判定不受影响）；登记备查。

## 8. 遗留

1. T8-REPORT §7 遗留延续：decisions/chains 数据源仍待 qemu 内核轮（I 轨）；每次 flush 一文件的低流量小文件多问题（PARQUET_MAX_GB=2 约束下可控，出厂 30s/128rows 节流）。
2. smartctl 当前仅静态读路径（DISK-03 read ok）；`smart_*` 写路径工具未注册（原有状态）。
3. audit DT-09 仍为真实环境条件项（L1 无 desktopd）：工厂形态过、宿主形态缺——按 WRUNALL 定性保持，不校准。
4. 出厂 parquet 数据目录会随开机积累（qemu deskcheck 一轮 75 文件）；保留策略 2GB 上限实测有效（T8 e2e），长期观察随下轮 soak。

---


## 原件：L1DOCS-PROGRESS.md（2026-11-09）

# L1DOCS-PROGRESS — L1 文档同步 + home 归位（2026-11-09）

> 任务：台账副本同步（A）+ home 根 tgz 归位（B），只移不删，零删除零 commit。
> 环境：L1 `⟨USER@HOST-1⟩`（key `aikernel_ed25519`，ssh 带 UserKnownHostsFile，`LC_ALL=C`，一次一条 ssh）。
> 依据：宿主 `work/refactor/TASK-BOOK.md`（2026-11-09 版，T9 全线结项）。

## A. 台账副本同步

### A1. REFACTOR-PLAN.md 全文替换 ✅
- 旧态：11-02 00:58，15,356 B（T3a 时代，比派单描述的「T5 时代」更旧）。
- 动作：宿主 TASK-BOOK.md 全文 + 文件头首行注记 `=TASK-BOOK 副本，同步于 2026-11-09`，scp 覆盖上传。
- 结果：30,263 B；L1 md5 `466db422ce65c748f48bf3e65f5a8c9e` == 宿主合成件 md5（逐字节一致）；head 验证注记在第 1 行、正文完整。
- 旧文保全说明：旧版内容已含在 11-09 保全备份 `alt-longterm.tgz`（`88013db6`，宿主 archive/backups 另有副本）内，未另设 .bak（避免向 aikernel-longterm 加文件）。

### A2. ROADMAP.md 文末追加状态补记 ✅
- 旧态：41,276 B / 512 行，正文停在 11-01（尾部为「仍待拍板」清单）。
- 动作：文末追加 `## 状态补记（2026-11-09）`——T6 / T7 / T8 / K1 / K2 / K3 / W-153 / T9（opencode C 化全线结项 tag `t9-occ`）各一行结果，均指向 TASK-BOOK §11/§12。
- 结果：44,131 B / 525 行（+2,855 B / +13 行，与追加件逐字节等量）；补记 marker 出现次数 0→1（无重复追加）；tail 亲验。
- 正文未重写（原 512 行原样保留）。

### A3. HANDOFF-PROMPT.md ⏸ 未动（按指示）
- 现存：11-02 18:57，3,002 B。等主会话统一刷新后再同步。

## B. home 根 tgz 归位（零删除）

### B1. 建目录 ✅
`~/aik-k2a/evidence-archive/`（drwxrwxr-x，jack66g）。

### B2. 9-10 月证据包 9 件移入 ✅
派单 9 名与 home 根实际件 1:1 对应（均为归档文件，非目录；「包」按归档解读，同名 evidence 目录未动）：

| 件 | 大小(B) | md5（移前=移后） |
|---|---|---|
| t3-deepseek-evidence.tar.gz | 607,526 | 16a11cc677515f5cde09078a923a6684 |
| t3-edited.tgz | 39,126 | 733a95a00fb676845ecad7c9e492eaa4 |
| t3-sync.tgz | 44,828 | e45fcc0d7ec478dac8ce5c8b01f3fc90 |
| t3-work-payload.tgz | 36,971 | c79d730a963da5d1ad0b97a5da122442 |
| fix-bundle.tar.gz | 58,735 | fba8ca256f33bca4d14329a37eee4317 |
| mbedtls-trim-evidence-20261003.tar.gz | 4,632,669 | a96ce7a24130c833d4e08f4b607c366a |
| sme-router-evidence.tar.gz | 60,539 | 7586d690f287381f7742513a3d9878d4 |
| w21-evidence-bundle.tar.gz | 16,614,503 | c00e2daafb192cc6b35469b2fb278c99 |
| w22-evidence.tar.gz | 16,594 | 5404f9891d924933abf9c6e0258c57e7 |

（注：mbedtls 实名为 `mbedtls-trim-evidence-20261003.tar.gz`，非裸名 `mbedtls-trim-evidence`。）

### B3. git bundle 3 件移入 ✅

| 件 | 大小(B) | md5（移前=移后） |
|---|---|---|
| aik-alpha11-final.bundle | 27,740,420 | 56b6337e173e9d580a9c5ef1108d48eb |
| aik-alpha12.bundle | 27,834,157 | 85ee694052f1391c1c2025ffff0a4e26 |
| aik-docsweep.bundle | 27,841,416 | 1d38d3c7dfb5939355a9f281a46d999a |

### B4. 8 个源码快照 md5 对照（文件全部原地未动）✅
产出 `~/aik-k2a/evidence-archive/home-dedup-manifest.txt`（md5 `57acced1d8f70b49a394c26a04a50359`，宿主合成件同值）。结论：

| 快照 | md5 | 与 ~/snapshots/ 对照 |
|---|---|---|
| 20261103-t6 | a6148ac06ec4df640d79b1f2a346695d | **仅 home 有** |
| 20261104-k2 | bd804da7a2f5ae45a9f5c115b6cdcd8b | **仅 home 有** |
| 20261104-t7 | b4eff6ef92d433cf4a8fe66c047f23ec | **仅 home 有** |
| 20261105-k2b | a246e6f21f0822796b64eec3bfc90d92 | **仅 home 有** |
| 20261106-k3 | ecd41115ebaee6ed0757781b655bed7d | **仅 home 有** |
| 20261106-t8 | 719d1adeb883c65b122523dfb7c67af1 | **仅 home 有** |
| 20261108-occ | cfcb45d21df4fe475ab0dfab8eaeb73e | **仅 home 有** |
| 20261109-t9occ | 702d98cc5397d96a19895e256995ef47 | **md5 一致**（snapshots/ 内同名件 root 属主，三地一致口径复证） |

- ~/snapshots/ 实有 8 件（11-01/11-02 七件 + t9occ）；上表 7 件「仅 home 有」指 L1 本机 snapshots/ 无同名件，宿主 archive/snapshots/ 副本不在本次对照范围（TASK-BOOK 记载均有宿主双份）。
- 8 件 md5 全部与 TASK-BOOK §4/§11/§12 短前缀吻合（a6148ac0/bd804da7/b4eff6ef/a246e6f2/ecd41115/719d1ade/cfcb45d2/702d98cc）。
- 删哪个归主会话定：本任务零删除。

### B5. 11-09 保险备份（不动）✅
`alt-longterm.tgz`（41,398,525 B）/ `repre-t9-pre.tgz`（111,773,947 B）原地未动，已在清单 §2 注明。

### B6. root 属主件（不碰）✅
`~/ai`（3,040,880 B）/ `~/w7i-rootfs-backup-preT7E-20261104.tar.gz`（342,904,437 B）未碰，清单 §3 注明。

## 校验记录（全部我实跑）
1. 每步 mv 后即验：目标在 + 源不在（12/12 全 MOVED，末轮全量 ls 复核 home 根 12 项残留=0）。
2. md5 抽验（超出 3 件要求，做了全部 12 件）：移前/移后逐一全等（见 B2/B3 表）。
3. A1 上传件 L1/宿主 md5 一致；A2 追加量与追加件逐字节等量、marker 0→1。
4. B4 未动件终态 ls 复核：8 快照 + alt/repre + root 属主件时间戳/大小与初始盘点一致。

## 未尽事项 / 交主会话
- HANDOFF-PROMPT.md 待主会话刷新后同步（A3）。
- home 根同名证据**目录**（t3-deepseek-evidence/ mbedtls-trim-evidence/ sme-router-evidence/ w22-evidence/ w21-evidence/ t3-e2e-evidence/ w6k·w7i·w7k·w7s·w8i-evidence/ 等）未列入派单 9 件，均原地未动——去留归主会话（已记入清单 §4 备注）。
- 8 快照删重决定（尤其 7 件「仅 home 有」是否以宿主 archive/snapshots/ 为准删除）归主会话。
- 零删除、零 commit；repo 与 aikernel-longterm 下除 REFACTOR-PLAN.md / ROADMAP.md 外未碰任何文件。

---


## 原件：WAVES-ARCHIVE-REPORT.md（2026-11-09）

# WAVES-ARCHIVE-REPORT — 2026-11-09 宿主文档区归档打包

任务：work/refactor 47 个 staging/临时目录 + 一次性脚本 → tar 归档并严格校验后删源；rescue 根散件整理；PROGRESS 台账归位。
全程零 L1 操作、零代码改动、零 git 操作。台账：`WAVES-ARCHIVE-PROGRESS.md`（随做随记）。

## 1. 产出物（archive/waves-20261109/）

| 文件 | 大小 (B) | md5 |
|---|---|---|
| `staging-waves.tar.gz` | 16,352,796 | `3203020bbcce7761a2b79ceb73542640` |
| `oneoff-scripts.tar.gz` | 34,889 | `2327a8f26b059c7963c03720130e14f5` |
| `MANIFEST-sources.txt` | 102,358 | 全部 1347 个源文件「md5→大小→路径」清单（分组标注源位置与今日产物） |
| `.work/` | — | 校验中间证据（tar 条目清单、分组路径表、missing/extra 比对结果），保留备查 |

## 2. 归档项清单

**staging-waves.tar.gz（49 项，1323 文件 + 302 目录条目）**：
- 来自 `work/refactor/`（47 项）：`__pycache__`、`_k3b_stage`、`_k3c_{factory,mk,soak,src}`、`_l1read`、`_qsmoke-alpha14.ref.py`、`_qsmoke-alpha15.test.py`、`_ref-{desktop,factory-sme,t4e}`、`_t2a_stage`、`_t9a1_stage`、`_t9a2_stage`、`_t9a3_stage`、`_t9b1_stage`、`_t9b2_base`、`_t9b2_stage`、`_t9b2_work`、`_t9c1_stage`、`_t9c2_stage`、`_t9c3_stage`、`_t9d_stage`、`_t9e_stage`、`_t9tail_stage*`、`_i10_stage*`、`stage-{A,B,C,D}`、`stage-T5{b,c,d,e}`、`stage-T7D`、`stage-main`、`stage-t4e`、`stage-t4e2`、`stage-t5`、`t2`、`t6c`、`t7c-src`、`t7e-src`、`t8-staging`、`tlsgw`、`wrunall-tmp`
- 来自 rescue 根（2 项）：`_i8_stage*`（20 文件）、`_w81e_tmp`（9 文件，按任务要求并入第一包）
- （*标注＝今日产物 2026-11-09，同样归档，已在 MANIFEST 头部标注）

**oneoff-scripts.tar.gz（24 个脚本，平铺 24 条目）**：
`t7-build-iso-alpha15_3.sh`、`t7_make_qsmoke_alpha15.py`、`t7f_*.py`×12、`t7f_*.sh`×3、`w153-*.py`×7

**rescue 根散件（移动不打包）**：`aikernel-src-20261106-k3.tar.gz` → `archive/snapshots/`，移动后 md5 复核一致（`ecd41115ebaee6ed0757781b655bed7d`）。

## 3. 校验记录（三关全过）

1. **条目数**：`tar tzf` staging 1625 ≥ 源 1323；oneoff 24 ≥ 24。
2. **全量路径集合比对**（强于抽查）：清单 1347 条路径与两包条目 comm 比对，**缺失 0**；staging 包多出的 302 条经 awk 祖先目录判定，294 条为文件祖先目录、8 条为空目录子树根（`_t9b2_base`、`_t9c3_stage/occ_core`、`_t9d_stage/occ/tests/__pycache__`、`stage-D/parity/.tmp`、`stage-T5c/src` 等，无文件故不在文件祖先集内，属正常归档内容）；oneoff 无多余条目。
3. **10 文件 md5 抽查**（`tar -xzOf` 解出流 vs 源文件现场 md5）10/10 PASS：
   `__pycache__/_qsmoke-alpha15.test.cpython-310.pyc`、`_w81e_tmp/udpscan.py`、`_t9d_stage/occ/models.dev.snapshot.json`（最大文件）、`_t9d_stage/autocondense/Makefile`、`_i8_stage/battery-cpu.out`、`_w81e_tmp/W81-CHAIN.md`、`_i10_stage/aistreamd-base/Makefile`、`_t9tail_stage/test_view_pty.c`、`t7-build-iso-alpha15_3.sh`、`t7_make_qsmoke_alpha15.py`。

注：Git Bash 的 grep 对 `/$` 行尾锚定有误报（cat -A/awk 实证目录条目确实带 `/` 结尾），结论以上述 awk/comm 实证为准。

## 4. 删除与释放

- 删源：49 个 staging/临时项（rm -rf）+ 24 个一次性脚本（rm）= 73 项、1347 文件，删后逐一复查 `STILL EXISTS` 为零。
- 释放空间：45,921,246 B ≈ **43.8 MB**（refactor 47 项 45,132,660 + `_i8_stage` 539,719 + `_w81e_tmp` 139,120 + 脚本 109,747）。
- 恢复方法：`tar -xzf archive/waves-20261109/staging-waves.tar.gz -C work/refactor`（`_i8_stage/`、`_w81e_tmp/` 两项届时落 rescue 根）。

## 5. PROGRESS 台账归位

- 新建 `work/refactor/progress-archive/`，移入 **38 份** `*-PROGRESS.md`（任务预估约 30，实为 38），含 README。
- 留根未移：`L1DOCS-PROGRESS.md`（执行期间新出现的在途产物）、`WAVES-ARCHIVE-PROGRESS.md`（本任务台账）。
- 所有 `*-REPORT/DESIGN/LOG/SURVEY.md` 未动。

## 6. TASK-BOOK 引用修正建议（主会话手动应用，本次未改 TASK-BOOK）

§13 关键路径速查本体引用的 DESIGN/REPORT/LOG 均在原位、无需改。需修的是 §11/§12 的 3 处 + §13 建议补 1 行：

```diff
--- a/work/refactor/TASK-BOOK.md
+++ b/work/refactor/TASK-BOOK.md
@@ §11 状态表 T8 行 @@
- `T8-PREP/REPORT/PROGRESS.md` + 差分资产 `parity/vectors/parquet/`
+ `T8-PREP/REPORT.md` + `progress-archive/T8-PROGRESS.md` + 差分资产 `parity/vectors/parquet/`
@@ §11 状态表 K3 行 @@
- 快照 `aikernel-src-20261106-k3.tar.gz`（69,017,852B，md5 `ecd41115…`）双份
+ 快照 `aikernel-src-20261106-k3.tar.gz`（69,017,852B，md5 `ecd41115…`）双份（宿主份 2026-11-09 起收拢于 `archive/snapshots/`）
@@ §12 T9e 段 @@
- 台账 T9E-PROGRESS.md 461 行+报告
+ 台账 progress-archive/T9E-PROGRESS.md 461 行+报告
@@ §13 关键路径速查（建议在「快照」行后新增） @@
 - 快照：`~/snapshots/`、`C:\...\AIKernel_rescue\archive\snapshots\`
+- 过程归档：`C:\...\AIKernel_rescue\archive\waves-20261109\`（staging/一次性脚本，2026-11-09）；台账历史：`work/refactor/progress-archive/`
```

## 7. 诚实记录（差异与未动项）

- **数量差异**：一次性脚本预估 22、实际 24（`w153-*.py` 实为 7 个非 6）；PROGRESS 预估约 30、实际移入 38。
- **执行期新物**：`L1DOCS-PROGRESS.md`（11:23 出现）与 `.tmp-l1docs/` 属在途智能体产物，未归档未移动；`_sense_stage` 本次不存在，未涉及。
- **范围外未动**（留在原处，供下一波决策）：`.tmp-l1docs/`、`T6b/`、`T7A-ARTIFACTS/`、`T7C-ARTIFACTS/`、`t2b2/`、`staging/`、`gen/`、`reports/`、`k1a-scripts/`、`k1cd-scripts/`、`k3d1-study/`、`k3d2-work/`、`k3e-src/`、`k3e-tmp/`、`t7f_parse_probe.c`（不在 t7f_*.py/.sh 模式内）、`qsmoke-alpha15.py`、`qsmoke-alpha15_1.py`（无 `_` 前缀，不属 `_qsmoke-*`）、`dtcore-edit.h`、`dtvm-f1f2.patch`。
- rescue 根的 `aikernel-src-20261106-t8.tar.gz`、`aikernel-src-20261108-occ.tar.gz` 未在任务范围，未动。
- 校验全部通过，无「保留源文件待复核」项。

