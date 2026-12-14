# 冻结交接单（草稿）· 2026-12-12

> **状态**：草稿。冻结点落定后定稿——定稿前先填完文首的清单。登记依据：工单 `work/gui-refresh/design/release/workorder-docs-freeze-decision.md`（2026-12-12 22:00 前后派发）；用户决定与四点拍板逐字见[日账晚间批（三）](../../ledger/daily/2026/2026-12-12.md)；步骤表口径见[桌面化专项第 10 节](README.md)；治理路径的目标形态见[工程治理任务书](../governance/task-book.md) §4.7 与 §5.3。
> **适用版本**：集成头 `d0ea763`（登记时）；冻结点提交号待填。
> **最后复核**：2026-12-12 约 22:00（起草）。
> **接续文档**：定稿后本单是工程化（治理）开工时 A 类与恢复时的唯一清单；B 类待办在工程化完成后逐条派单。

## 定稿时要填的清单

1. 冻结提交号（这一波入库推送后的集成头）。
2. 基线标签名与它指向的提交（标签名任务书未规定，待验收负责人定；见 A1）。
3. 这一波每一单的去向（入库的提交号 / 转 B 类；见第一节与 B8）。
4. A 类各项的完成时刻与证据路径。
5. 待定项的裁决结果：以 root 运行的答复（A0——**12-13 更正：构建机账户免密提权、权限不缺，本项取消**）；基线标签名（A1）。
6. 构建机与候选机的定稿读数（第六节）。

## 路径约定（全文适用）

本文所有路径是冻结时刻（2026-12-12）的布局，相对工作区根。治理会搬动这些目录（任务书 §4.7：Windows 工作区内部归到 `AIKernel/`、`engineering/`、`artifacts/`、`evidence/`、`vm/`，L1 归到 `~/aik/{src,engineering,build,cache,artifacts,evidence}`，过程文档进源码仓的 `docs/`），所以每一条都用**锚**定位——提交号、文件摘要、独特的文件名——治理完成后按新旧路径对照表重定位一遍，换算不了的按锚搜（用户 12-12 晚定的第五条安排）。

## 第一节 冻结点与止损规则

**用户的决定（12-12 晚，原话逐字）**：「感觉最近一直在跑修复，我想现在固定版本跑工程化了，等你跑完这一波智能体，把剩下的事情全部变成代办吧，记入文档，然后工程化完成之后继续跑，咋样？工程化完成之后在更新一下代办事项，因为路径可能不同？讨论一下」；对验收负责人四点推荐的答复：「全部按照你的推荐来，你的推荐没什么问题」。

**冻结点的定义**：这一波（22:00 在跑的五路 + 小单甲乙）跑完并入库后的提交就是冻结点。

**验收负责人的规划口径（不是用户原话，两个概念分开写）**：**产品代码的冻结点**是这一波入库后的提交；**基线标签**指向第 0 关收口完成后的提交——其后只会有清单、文档类的不改产品行为的提交。

**入库流程与止损规则**：

1. 这一波跑完并入库：交回 → 核字节 → 独立评审 → 一轮合并门禁 → 入库推送。
2. **止损**：评审出「必须修」或要大返工的，不卡冻结——冻结副本留着，转成 B 类待办（去向记进 B8）。
3. 冻结后：集成头打标签；构建机上的工作树清掉（恢复时按提交号重建）；Windows 侧验收目录盘点，可删的中间物列清单给用户定。
4. 写冻结交接单（本文，A 类 + B 类 逐条），同步更新步骤表与剩余事项。
5. 工程化完成后做一次「路径重定位」：每条待办靠锚（提交号、文件摘要、独特文件名）定位，不靠裸路径；用治理留下的新旧路径对照表换算一遍，换算不了的按锚搜。

**状态（12-13 08:4x 登记，冻结点提交之后的实际状态）**：**冻结点已到。** 第三轮合并门禁 T3l（05:18:09–05:59:34，基线 `d0ea763`，68 个文件）`RESULT fail=0`、25 步全部通过——桌面门禁第一轮把英文档与英文词证明都跑到了，三件走查修复在其中全绿（日志 sha256 `fa1bfd70…edcd0`，969,440 字节，11,813 行；出处 `accept/logs/2026-12-13-t3l-gate-note.md`）。收尾十二笔已全部入库并推送到内部远端：第一批九笔到冻结点——**冻结点提交是 `321a2f2`**（九处体量，事件日志的读上界 64 MB）；第二批三笔 `921245c` 小单甲、`c4058e1` 治理第一批入库件、`9608742` 顶层清单（清单只提交这一次；新清单 2175 行对最终树相同 2175、对不上 0、缺行 0）；远端分支从 `d0ea763` 快进到 `9608742`；两批提交后各做过一次逐文件摘要核对（第一批 55 个、十二笔全落后 68 个，均一致；出处 `accept/logs/2026-12-13-t3l-commit-note.md` 第 19、31 行）。这一波六单的裁决与走查修复的结论见 12-13 日账凌晨批（四）：叠画采纳；OCC 主程序三处、写回、窗口单、九处四单小返工后复核通过；三件走查修复只改测试脚本写死的坐标（窗口单带进来的英文档回归），产品的缺陷没有，断言不放宽。**工程化的基线：工程化各步从 `9608742` 起做**（冻结点加第二批三笔，树与清单一致；重打镜像也从 `9608742` 做干净检出），次序是：门禁脚本补英文档一轮 → 构建机清理 → 主克隆文件夹改名 → 重打镜像等收口件 → 第 2、3、4 步施工单签发（三步的施工单都已过审，签发前文件集互斥核对通过）。GitHub 推送仍推迟到工程化完成之后。

## 第二节 A 类 · 第 0 关收口包（搬动之前做，不改产品行为；验收负责人做）

| 编号 | 是什么 | 依据（材料出处） | 完成判据 | 状态 |
| --- | --- | --- | --- | --- |
| A0 | **请用户点头——以 root 运行**。第 0 关收口包里需要 root 的四类步骤：内存盘工作区的建立与清理、打包主脚本、验收台挂盘改盘（脚本内部逐条提权）、装机侧镜像清单采集。12-08 是以 root 在构建机上做的；验收负责人这条线至今非 root。冻结后、动手前单独请用户点头；不点头就不做这三项，转成待办并如实标「第 0 关未收口」。**事实更正（12-13，出处 `work/gui-refresh/accept/rootgrant/NOTES.md`）**：构建机上验收负责人用的账户从 10 月底起就有免密提权，**不存在权限缺口**；此前「需用户给 root / 本账户不是管理员」的记载作废——它出自两份盘点报告的转述、未经实测。本条不再需要用户点头，随更正取消 | 12-12 日账晚间批（四）验收负责人的口径②；`work/gui-refresh/accept/_verify/lead-runbook/runbook.md` 第三节；12-13 更正见 `work/gui-refresh/accept/rootgrant/NOTES.md` | 用户的答复记进文首清单；点头后相关 A 类步骤才以 root 做（更正后无需答复） | 已更正（12-13）：权限不缺，本条取消 |
| A1 | **冻结与打标签**。这一波入库推送后，集成头就是产品代码冻结点。基线标签在 A 类全部完成后打在最终提交上（本地与 L1 都打，随分支推到远端）；标签名任务书未规定，待验收负责人定 | 工单第一节；任务书 §8 GOV-00（「基线标签」） | 标签存在且指向 A 类最后一笔提交；本地与 L1 一致、已随分支推到远端；提交号填进文首清单 | 待办 |
| A2 | **构建机收口**。各路的工作树、构建目录、私有临时目录在各自入库后按同一套删除规则清：删前 `ls -la` + sha256 落到 `~/k10-evidence/eng13-inventory-<日期>/`；集成历史不持有的字节先拉回 Windows 并校验；删后记 `df -h`。`~/aik-gui/tmp/` 下各路私有临时目录约 2.0 GB（`work/gui-refresh/accept/logs/2026-12-12-lead-clean-tmp-inventory.txt`，21:08，只盘点未删）。永不删的那几处照旧 | `work/gui-refresh/accept/l1-clean2/NOTES.md`（第一至第三部分）；上列 tmp 盘点日志；12-12 日账上午批与晚间批（二）的清理登记 | 清单内全部删除、0 跳过；留证齐全；删除后 `df -h` 已记 | 待办 |
| A3 | **Windows 侧验收目录盘点**。`work/gui-refresh/accept/` 下可重建的中间物（暂存包、解包副本等）列清单交用户定；冻结副本、证据、裁决、交付、日志全部保留。删除一律等用户点头。**盘点已做（12-12，出处 `work/gui-refresh/accept/_verify/lead-inventory/report.md` 与 `inventory.tsv`）**：候选删除合计 204,137,033 字节（已逐文件核对可重建的三处解包副本、10 个暂存包、备份与空目录）；必须保留 50 项；待核 211 项（来源只能凭名字推断的旧包与早期工作目录，冻结入库完成后再裁一轮）；**一个都不删，等用户定** | 工单第一节止损规则③；12-12 日账晚间批（二）tmp 盘点条；12-12 日账晚间批（四）验收目录盘点条 | 清单交用户；用户点头后才删；删前留证 | 待办 |
| A4 | **出厂清单 `MANIFEST.sha256` 统一刷新**。更正（12-13，据打包入口盘点）：顶层 `MANIFEST.sha256` 是**整个仓库文件的清单**（不是出厂 rootfs 的清单；出厂件清单是 `packaging/factory/factory_manifest.py` 的另一套）。现状：集成头 `d0ea763` 上 118 行过时、120 个路径缺行（最后刷新在 `031234a`，其后入库 22 笔；探针输出在 `work/gui-refresh/accept/_verify/lead-iso/`）。这是冻结点之后的第一笔「不改产品行为」的提交。**流程变更（12-13，验收负责人的裁决）**：清单刷新**并入这一波的门禁树**、单独成一笔提交，不再在冻结之后另跑一轮全量门禁——依据：门禁的各步与各脚本都不校验顶层清单（第一轮门禁 T3h 的日志 0 处提及、门禁脚本 0 处），原「其后要过全量门禁」由「同一棵门禁树覆盖」满足。**12-13 再补一句**：下一轮门禁的树会比这一轮多出小单甲与治理第 1 步第一批的文件，顶层清单按最终树重出——本地生成办法已验证（`accept/_verify/lead-manifest-local/mk_manifest_local.py`，对「基线加这一波」重算，与构建机上审计通过的清单逐字节相同） | `work/gui-refresh/accept/_verify/lead-iso/`（report.md 与探针输出）；`work/gui-refresh/accept/_verify/lead-manifest/report.md`（清单演练，12-13）；任务书 §8 GOV-00 缺口格第三批、第八批更新 | 在**干净检出**上（不构建；门禁的构建会改写三个入库锚件）重新生成。**条目数 2172，不是 2187**（12-13 订正，据清单演练：仓里有 15 个符号链接——factory 下 busybox 三件、`.so` 版本链接八件、`user/ai-runtime` 下指向 executor 的四件——清单历来只收普通文件，2173 个普通 blob − 清单自身 1 = 2172 行；把符号链接写进清单则「`sha256sum -c` 零失败」与「审计 stale 0」数学上不可能同时成立）。`sha256sum -c MANIFEST.sha256` 零失败；`python -I -X utf8 work/gui-refresh/accept/mk/manifest_audit.py <仓> <提交>` 报陈旧 0；**「缺行 0」按普通文件集合与清单路径集合的差来核**（`manifest_audit.py` 报的 missing 是清单行指向不存在的 blob，不检测缺行）；单独一笔提交；两道门过 | 待办 |
| A5 | **重打两版 ISO**（console 与 desktop）：同一个提交、同一个 OCC（任务书 §4.4）。主路线是仓里的发布脚本 `packaging/iso/build-editions.sh`（从出厂基座全新装配、按清单把一个提交的全部件装进去、现建 initrd、先打 console 再打 desktop），需要提权（12-13 实测更正：构建机账户从 10 月底起就有免密提权，**权限不缺**，见 A0；此前「必须 root、要用户来配」的表述作废）；输入四件（该提交 `make world` 的产物、按当前 OCC 重打的桌面组件包与 X11 组件包、Xvfb 的 deb——后者**已核清（12-13，验收负责人只读核对，出处 `work/gui-refresh/accept/_verify/lead-xvfb/NOTES.md`）**：包在构建机 `~/b7-1-build/xvfb.deb`（865,984 字节，sha256 `f857020815dd091b4331cc45b37550a92480178c2931c76b486af2202e4271ec`，与 Ubuntu 官方 jammy-updates 索引的 SHA256 逐位相同，是官方原件）；装配它要的依赖库零缺失（31 个库 `ldd` 缺失行 0）、五个配套程序与三个数据目录都在，不需要联网下载。限制照记：12-08 那轮用的是不是这一个文件没有记录可以对）。**X11 开发库已备齐并验签（12-13，出处 `work/gui-refresh/accept/x11dev/report.md`）**：构建机缺 X11 开发库（镜像预检新实测）——Ubuntu 官方开发包 11 个解到构建机私有目录 `~/aik-gui/freeze-build/x11dev/root/`（不动系统、不安装），依赖闭包与三份索引文件的签名用构建机系统自带密钥环验签通过、Windows 侧对照验过，11 个包的摘要两端逐位核对，试编通过。**入口定为仓内正式脚本 `packaging/iso/build-editions.sh`**（镜像预检的推荐，`accept/_verify/lead-isopre/`：只有它打出来的才算从冻结提交打出来的）。12-08 实际用的改造路线（`work/refactor/.o20a3/promo-1208-dictation/rebuild-editions.sh`，从上一候选的存档件改造）不适用于冻结版本：它断言 OCC 与基座里的一致。遇坑的口径（验收负责人）：属于打包链自身毛病的就地修；涉及产品行为或排不动的停下报用户，不硬做。步骤表见 `work/gui-refresh/accept/_verify/lead-runbook/runbook.md` 1B。顺序约束：构建机出厂基座里 `aikernel-api` 还是旧的手工件，小单乙入库之前打的 ISO 仍会带旧件——必须在冻结提交上打。**12-13 凌晨批（四）已完成的三件准备（原条目文字保留，本段只标注）**：重打镜像手册已由验收负责人逐行审阅并订正——七处订正另加一步「带语音时从上游固定提交编语音组件包」，订正后 `steps.sh` 语法通过、19 步干跑通读，出处 `accept/_verify/lead-iso-runbook/LEAD-REVIEW.md`；语音组件结论已查明——12-08 那版桌面镜像带语音组件、重打时保持一致并记录；上游语音组件的源码检出已取回并放到构建机（固定提交，出处 `accept/iso-inputs/NOTES.md`）。小单乙已入库（`d9cb08b`），上述顺序约束已满足 | `work/gui-refresh/accept/_verify/lead-runbook/runbook.md`；任务书 §4.4；12-12 日账晚间批（四）两份盘点条；12-13 补：`work/gui-refresh/accept/x11dev/report.md`、`work/gui-refresh/accept/_verify/lead-isopre/`、`work/gui-refresh/accept/rootgrant/NOTES.md`；12-13 凌晨批（四）补：`accept/_verify/lead-iso-runbook/LEAD-REVIEW.md`、`accept/iso-inputs/NOTES.md` | 两版 ISO 从冻结提交打出；摘要与构建记录登记 | 镜像已重打（12-13 上午 09:18–09:47，验收负责人亲做，从 `9608742` 做干净检出）：**console 419,807,232 字节 / desktop 477,380,608 字节**，落位 `artifacts/candidates/gui-refresh-9608742/`（两版 sha256 与逐步读数见 `work/gui-refresh/accept/_verify/lead-iso-runbook/EXECUTION-20261213.md`，本地 `sha256sum -c` 两行 OK）；台架：控制台版通过（`EDITION_BOOT_PASS`，68 PASS / 0 FAIL），桌面版不过（`EDITION_BOOT_FAIL`，40 PASS / 3 FAIL）——红归因**台架脚本的夹具清单落后、不是镜像的问题**（处置单 `work/gui-refresh/design/release/workorder-benchfixture.md` 09:45 已派，修复过全量门禁入库后重跑桌面版台架，镜像不用重打；现场保留在构建机 `~/aik-gui/freeze-build/qa-freeze/desktop/`）；剩余步骤：S19、S20、S16 证据拉回、S11 清内存盘、S17 清台架目录、S21 证据集五项（即 A8），另 ISO 手册 `runbook.md` 照执行中的七条订正改对（修订稿一路在出） |
| A6 | **干净虚拟机装启**（更正 12-13：撤回「console 版用哪台机器待问用户」）。两版的干净机装启用仓里的 QEMU 台架（`tests/packaging/edition_acceptance.py --edition console|desktop`，一次性盘从 ISO 装机并跑验收，判据 `EDITION_BOOT_PASS`；12-08 实测控制台版 67 项约 7 分钟、桌面版 117 项约 13 分钟）；构建机没有 `/dev/kvm`，走纯软件，可行——QEMU 一次性盘就是干净机（验收负责人的口径，12-08 的既有做法）。VMware 候选机 `AIKernel-gui-candidate-01` 只用来从 ISO 重装桌面版做真机验收与截图（重装到冻结版本，顺手把手工放好的出厂字体换成随厂的）。**重装脚本（12-13 补，出处 `work/gui-refresh/accept/_verify/lead-reinstall/report.md` 与 `rework-notes.md`）**：12-09 的三个脚本（`work/gui-refresh/reinstall_vm_part1.py`、`part2.py`、`start_candidate.py`）写死的是基线机（光驱端口 5911 也是基线机的），一字不改重跑等于重装基线机；新脚本 `work/gui-refresh/reinstall_candidate.py`——缺省干跑，真跑必须显式 `--execute`，只接受候选机（守卫拒绝基线机），装机前可对 vmx 打快照（`--snapshot-before`），四个人工确认点。重装前建议先给候选机打一个快照留底——现有快照 `before-am-accept-1210` 早于 12-12 的补件轮，回滚到它得到的是补件前的状态；重装后候选机主机密钥会变，要用新的已知主机文件。基线机 `AIKernel-gui-baseline-01`（快照 `clean-baseline-1209`）绝不碰。**12-13 再更新**：新脚本已审过两轮并改写——第四版改「分阶段 + 凭上一张关键截图的摘要（sha256 前 16 位）放行」（非交互可用，39 项守卫测试全过、七个子命令干跑全过）；第五版把开机前检查收窄为「不得有基线机 + 候选机控制台端口必须空闲」并把检查提到改动任何配置之前（42 项测试全过、七个子命令干跑全过）。**已审、未真跑**（真跑须显式 `--execute`，命令形状见 `accept/_verify/lead-reinstall-v4/NOTES.md` 与 `lead-reinstall-v5/NOTES.md`）。重装各步的提权在构建机账户上免密可用（12-13 实测，权限不缺，见 A0） | `work/gui-refresh/accept/_verify/lead-iso/`、`work/gui-refresh/accept/_verify/lead-runbook/runbook.md`；工单第一节四件事④；任务书 §8 GOV-00（两版 ISO 干净机装启）；12-13 补：`work/gui-refresh/accept/_verify/lead-reinstall-v4/NOTES.md`、`lead-reinstall-v5/NOTES.md`、`lead-reinstall-lead/v4-to-v5.diff` | 两版各在 QEMU 一次性盘装启通过（判据 `EDITION_BOOT_PASS`）；证据登记；候选机重装后的真机验收与截图登记 | 待办（12-13 上午补：两版镜像已重打、落位 `artifacts/candidates/gui-refresh-9608742/`——控制台版台架已过，桌面版台架等夹具修复入库后重跑；候选机用新桌面镜像重装与能代验的真机验收 11 步待做，出处 `work/gui-refresh/accept/_verify/lead-iso-runbook/EXECUTION-20261213.md`「还没做的」） |
| A7 | **候选机补欠的实拍**：①对话输入页英文；②Files 窗口的「弹出」；③`aikernel-api` 换件与 `systemctl restart aikernel-api`（小单乙）；④叠画修复后的重拍；⑤可移动介质尾单的验收脚本上机；⑥步骤 02 欠的浅色壁纸一组对照与石墨主题下通知分栏的同轮重拍 | `work/gui-refresh/accept/cand-0f0b487/lead/S02-THEME.md`（第六节与欠项）；12-12 日账（步骤 02 补验的「如实的限制两条」）；工单第一节四件事④ | 逐项有图有记录；与证据集用同一个版本（四件事④） | 待办 |
| A8 | **基线证据集五项**（任务书 §5.1）：测试集、AI 能力面、镜像内容、验收套件、出厂清单全表校验。采集入口（12-13 补）：测试集——门禁逐程序套件四件的读数；AI 能力面——`tools/audit_occ_capabilities.py --check`、工具注册表四件、能力基线两份、权限矩阵；镜像内容——`tests/packaging/image_manifest.py from-iso`（普通用户）→ 已装机器上 `image_collect.sh`（机器上以 root）→ `compare --expect rules.tsv`（普通用户）；验收套件——A6 的台架加桌面各步骤真机场景；出厂清单——A4。V 工具已入库 `8eca245`。归档到 L1 的证据目录与 Windows 证据目录，带校验清单。采集与打包各步的提权在构建机账户上免密可用（12-13 实测，权限不缺，见 A0；出处 `work/gui-refresh/accept/rootgrant/NOTES.md`） | 任务书 §5.1；`work/gui-refresh/accept/_verify/lead-iso/report.md` 问 4；`work/gui-refresh/accept/_verify/lead-runbook/runbook.md` 第三节；12-13 补：`work/gui-refresh/accept/rootgrant/NOTES.md` | 五项齐全并归档、带校验清单（任务书 GOV-00 验收）；采集方法与工具出处逐项写明 | 待办 |
| A9 | **门禁脚本收口**。`occ_asan_each.sh` 里还留着两个 `-Wno-error` 标志（`work/gui-refresh/accept/occ-asan-step/rulings.md`）；OCC 主程序清理单入库后试去掉并重跑那一门，0 红则去掉，有红则恢复并转 B 类（见 B11） | `work/gui-refresh/accept/occ-asan-step/rulings.md` | 0 红 → 标志去掉且那一门全绿；有红 → 恢复并转 B11 | 待办 |
| A10 | **GitHub 同步到基线**。前置项按任务书 §8 GOV-00 缺口格所列逐项收：演示机 gate 口令所在的六处归档/工具/冻结备份路径、`work/gui-refresh/accept/secrets-0012/bak-pw/`、未发布日账的行尾、11-30 的文档冻结备份 `work/refactor/.o20a3/doc-backup-2026-11-30/`；推分支与标签。不需要清洗历史（v0.8 撤销了 GOV-00b；查证见日账晚间批（三）「一条查到的事实」）。**12-13 用户定：推送推迟到工程化完成之后**（「到时候单独问。工程化完成之后再推送，因为干干净净的推送更好」）；GitHub 仓名暂时不改（「仓库暂时不改名，这个不是你管的」）；前置项里两项要用户裁决的（五份日账行尾、备份处置）随之一并推迟（现状盘点 `accept/_verify/lead-github/report.md`：公开仓落后 22 笔、基线标签未打） | 任务书 §8 GOV-00 缺口格第二批更新的前置清单；任务书 §10 v0.7、v0.8；12-13 补：`work/gui-refresh/accept/_verify/lead-github/report.md`、日账凌晨批（三） | 远端分支与标签到基线；前置项逐项收讫；登记进文首清单 | 待办（推送时点推迟到工程化完成之后） |

## 第三节 B 类 · 工程化完成之后（产品修复与功能；治理窗口内不做）

逐条：编号、是什么、依据（材料出处）、恢复时的第一步。

- **B1** 显示页两句文案。依据：工单已备未派 `work/gui-refresh/design/i18n/workorder-display-page-wording.md`（头部状态行已记冻结去向）。恢复时的第一步：按工单在冻结后的集成头上自行核行号，照常派单。
- **B2** 要设计先裁决的四件（`work/gui-refresh/accept/cand-0f0b487/lead/S02-THEME.md` 第三节）：①键盘焦点对照（底栏焦点只画在固定项上，出厂无固定项）；②「重新固定」在出厂镜像上没有东西可固定（两个 applications 目录 0 个 `.desktop`）；③主题是否管到通知分栏与其它面板；④应用列表对内置应用写「Ctrl+G 固定」却没有反应、也没有一句说明。依据：`S02-THEME.md` 第三节；步骤表 3.1 步骤 02 缺口列（`docs/plans/gui/README.md` 第 87 行）。恢复时的第一步：四件交设计裁决，裁决后立单。
- **B3** 中文档走查的两个既有红因：文件窗口名称框 4 行真截断（桌面侧）；重叠白名单缺语言维度（走查脚本）。依据：`work/gui-refresh/accept/_verify/small-a/review.md`（评审者现场复现）；评审工单 `work/gui-refresh/design/i18n/workorder-label-audit-ellipsis-review.md`「施工方请裁决的三点」。恢复时的第一步：桌面侧一条、走查脚本一条，各立单。
- **B4** 标签审计的残余盲区（已接受；用途升级为自动判红绿时再要产品侧信号）。依据：`work/gui-refresh/accept/_verify/small-a/review.md`；`label_audit.c` 文件头注释。恢复时的第一步：用途升级时先评估产品侧信号，再动判定。
- **B5** 小单乙的记一笔：R1–R3 与返工复核前的 N1–N5（见 `work/gui-refresh/accept/small-b/rulings.md` 与 `work/gui-refresh/accept/_verify/small-b/review.md`），含 `--with-api` 兼容开关将来清理时连分支一起去掉。恢复时的第一步：清 `--with-api` 时把 `stage_manifest.py` 的保留分支与开关一并移除。
- **B6** 标签审计件的两条记一笔：顶层 `tests/` 的 mock 规则对称形状；报告里的 rc 口径。依据：`work/gui-refresh/accept/_verify/small-a/review.md`（J2、J3）。恢复时的第一步：立小单补对称规则、订正 rc 口径。
- **B7** 门禁与构建的既有未结项（逐条抄录，每条带出处）：
  - `make world` 产物核对的「先链到临时名再改名」根治（`Makefile` 与各子 `Makefile`）。出处：`work/gui-refresh/accept/world-check/rulings.md` 裁决 3；12-12 日账下午批 world-check 条。**注记**：工单给的出处（`work/gui-refresh/design/release/remaining-0012.md` 与步骤表缺口列）里没有这一条，按实际出处登记。恢复时的第一步：立单改链接步。
  - 沙箱 `run.sh` 两个既有红（AIF-09 setup 相位：套件期望「基目录不可建」报 rc=2、实现对 `AIKERNEL_SANDBOX_BASE=/dev/null/aif09` 报「不可用: Not a directory」rc=1；套件静态构建与 world 动态构建两个二进制手动复现同行为；门禁从未跑过本套件、首次量到；root 分支同行为未验；`make -C user/ai-runtime/sandbox/tests check` 读数 10 pass / 2 fail / 1 skip）。出处：`work/gui-refresh/accept/_verify/gate/catalog-coverage.md` §3.7。**注记**：工单给的出处两份材料里也没有这一条，按实际出处登记。恢复时的第一步：立施工单修两红；修完再评估把 `make check` 接进门禁（该文件 §5 的 SKIP 计红口子由验收裁）。
  - 能力基线（R）重生成：`--check` 过且逐字段复算过一次、MD 与 JSON 同出一轮；sec4 已入库 `d4cbdb9`，一次重生成更省。出处：`work/gui-refresh/design/release/remaining-0012.md` 第 13 行。恢复时的第一步：冻结后做一次重生成并复算。
  - `MANIFEST.sha256` 统一刷新（G）：出处 `work/gui-refresh/design/release/remaining-0012.md` 第 14 行——已并入本文 A4，不在 B 类重跑。
  - QEMU 回归没有重跑。出处：`docs/plans/gui/README.md` 3.1 表步骤 01 缺口列（第 86 行）。恢复时的第一步：治理完成后跑一轮 QEMU 回归并登记。
  - 门禁在内存盘上那一轮没有补跑新增的语言档测试（多语言合并轮裁决第 8 条）。出处：`docs/plans/gui/README.md` 3.2 表桌面多语言缺口列（第 103 行）。恢复时的第一步：在内存盘门禁轮补跑语言档测试。
  - 两份材料里其余仍未结、上面各条未覆盖的项（逐条带出处）：候选机英文重拍（`docs/plans/gui/README.md` 第 103 行；A6/A7 重装到冻结版本时顺路办）；步骤 01 用户在 VMware 窗口前的实际观感待用户、优化方向待定（`docs/plans/gui/README.md` 第 86 行）；步骤 03 启动超时按 60 秒算只做过一次实测（第 88 行）；步骤 04 的注销入口待设计确认、合并完成后的状态句措辞、操作视频、真机专项两项 VT 切换与拔键盘（第 89 行）；LD-01 真机验收未做（第 102 行）；席位 Ctrl/Shift+点击的「Ctrl 点击后紧接双击」时序没测到、新旧桌面与代理的兼容演练没做（第 104 行；VT 切换与拔键盘并上面步骤 04 的真机专项）；设计稿对齐 12-09 拍板待派（第 107 行）；遥测脱敏行（第 108 行）——步骤表此行状态滞后（sec3 已入库 `fd9016f`，12-11 日账），剩余是否只有契约文档改写、恢复时核；`remaining-0012.md` 的 V 真机采集（第 12 行，挂第 0 关，归本文 A8）、GitHub 再推一次（第 95 行，归 A10）、Gate 0 准入逐条（第 21–29 行，归本文第二节 A 类）。
- **B8** 这一波里按止损规则转待办的交付（定稿时填：评审出「必须修」或要大返工的，冻结副本留在 `work/gui-refresh/accept/_stage/`，逐条列去向）。依据：第一节止损规则②。恢复时的第一步：照各单裁决立单。
- **B9** 步骤 05 以后的步骤（从步骤表抄当前状态，`docs/plans/gui/README.md` 3.1 表，第 90–96 行）：
  - 05 空白画布和我的组件：未开工（排在工程治理之后）；缺口：界面、预置入口清理、真机；12-11 拍板加「AI 设计开关」、组件走内置积木、设置页由描述画出（随步骤 09），见步骤表第 1.3 节。
  - 06 聊天、模型与上下文：待验（桌面 `577900b`）；缺口：出厂镜像缺模型目录快照、未改动的系统上圆环只能显示未知（联动 LD-03）；宽窄屏的长中文输入；输入框改版、厂商预设、圆环悬停按 12-09 拍板另列步骤 09、10。
  - 07 流畅度对拍：未开工；缺口：同配置前后对拍，继续盯基线里两次没有再现的偶发不重绘。
  - 08 双版集成及用户操作：未开工；缺口：等前面步骤。
  - 09 设置侧栏与厂商预设：未开工（排在工程治理之后）；缺口：等联动 LD-02、LD-03 的数据和后端；12-11 拍板并入三件。
  - 10 输入框改版：未开工（排在工程治理之后）；缺口：等联动 LD-01；12-11 加「AI 设计开关」。
  - 11 高分辨率界面缩放：未开工；缺口：单独一步，排在本轮 8 步之后。
- **B10** 批次收尾的存量注释代号清理（约 150 处，任务书 §6.1 末段与 §9 末行；12-12 用户点头定为规矩、原定批次收尾时清——冻结后转这里）。依据：任务书 §6.1 末段；只读盘点工单 `work/gui-refresh/design/release/workorder-codename-inventory.md`（12-12 10:05 派；盘点交回情况恢复时核）。恢复时的第一步：按盘点清单逐处清理，清理后过全量门禁。
- **B11** 若 A9 去不掉的两个编译标志（`occ_asan_each.sh` 里的 `-Wno-error`）。依据：`work/gui-refresh/accept/occ-asan-step/rulings.md`。恢复时的第一步：A9 试去掉有红的，恢复标志，红项逐条诊断立单。
- **B12** 审计日志被覆盖的根因待查（12-12 22:2x–22:34 审计日志 `work/governance/temp-audit.md` 被某一路施工方整体覆盖过一次，哪一路、哪一步写错没查清——是整文件写还是把 `>>` 写成 `>`；12-13 00:08 已恢复）。依据：`work/governance/temp-audit.md` 里验收负责人「审计日志被覆盖的事故与恢复」一条（行号 291 起）；`work/gui-refresh/accept/_verify/lead-audit-restore/`。写审计记录的纪律（只追加、写前读末尾、写后核行数只增不减）已从 12-13 起写进每张派单与治理任务书 §6。恢复时的第一步：逐路核它当时对审计日志的写法，查清根因。
- **B13** 这一波（12-13 评审与裁决的六单）转冻结后的待办（逐条带出处；恢复时的第一步：照各单裁决立单）。依据：各单裁决记录的「转待办」清单。
  - 叠画（`work/gui-refresh/accept/tipnotice/rulings.md` 三 2、三 3）：固定项预览下托盘的网络提示误上移 6 像素（接受现状，随提示位置的下一次改动一并收——让句子带的右缘封顶跟随当前的书写框）；有状态句且左端 X11 窗口开到底时新位置压住窗口下边框底板 11 行（1440×900）/ 9 行（1024×768）；不立「提示让开一切窗口」的通用规矩。
  - 窗口单（`work/gui-refresh/accept/x1r2/window/rulings.md` 三 3、五裁决 3）：辅助程序卡住时窗口同步挂 10 秒、没有重绘（异步化）；设备行上限 16 的语义；10 个盘以上的绘制；真悬停提示（现为点击时说明）；`test_file_ops` 导航段差 2 格的来源。
  - 九处（`work/gui-refresh/accept/rptsize/rulings.md` 三 3、五裁决 2）：**高优先级**——取近期事件的函数只保留末尾 n 条、其余解析件不释放（每查询一次泄漏与日志大小成正比的内存；根治时一并改成只读文件尾部或加轮转）；八处改按描述符取体量、五处的注释与顺序对齐；`occ_ac_snapshot_verify` 与 `seed_load` 两处短读不检查；两条新文案进语言表；终端界面那一行提示改走提示通道（约 15–20 行）；先进先出文件上的打开阻塞面；`as_parquet.c` 里 4GB 以上的强转；`read_file_all` 的出参守卫（测试架）；测试的分配计数依赖 glibc 私有符号。
  - OCC 主程序（`work/gui-refresh/accept/occclean/rulings.md` 三 4、五记一笔新增）：`-O1` 下 `tests/test_orch.c` 两处残留；`ai_lease.c` 2820（读写两侧一致钳制、生产不可达）与 3304（只喂 `openat`）；终端屏幕上的像素断言（要在 `user/console/tui/Makefile` 加一行）；OCC 的测试 Makefile 对 `test_desktop` 的手写依赖不含被并进编译单元的 `occ.c`（改了 `occ.c` 不会触发它重编，测试基建既有坑）。
  - 写回（`work/gui-refresh/accept/writeback/rulings.md` 五记一笔 3 条）：先进先出文件的快照读取会挂死（基线固有的产品行为，另立处置单）；能力审计里钉「写回收口」的字符串判据是全文存在性检查（普通文件判断那一串在别处另有一处，单改收口不会红）；9 层链接链的首跑夹具有缺陷、那一组读数作废。
- **B14** 夹具的可观测性与观察桥读失败的重试评估（12-13 T3h 诊断立的两条）：夹具在失败路径上把预览程序与观察桥的 stderr 及退出码落进异常消息或落盘（现在两个 PIPE 无人读，任何一次这类失败都看不到子进程的遗言）；评估观察桥读失败改重试而非断流（读侧超时 250 毫秒、零重试，写侧 5000 毫秒）。依据：`work/gui-refresh/accept/_verify/lead-gate-t3h-ime/report.md`（建议 2、3）。恢复时的第一步：夹具一条、桥评估一条，各立小单。
- **B15** 门禁第二轮补英文档（**12-13 凌晨批（四）已定：补**；裁决 `work/governance/rulings-20261213-gov234/lead-rulings.md` §13）：在「默认语言 + 内存盘」那轮之后加一轮「英文档 + 内存盘」，并且改成一个目标一步（一个目标失败不让后面的目标停跑），多约七分钟；补丁已写好并在副本上验过，**08:47 已应用**（`add_english_round.sh`：改前 `b6b43797…70bb` 126 行 → 改后 `d09708c7…ed2f` 133 行；应用之前核没有门禁在跑，改前原件已留构建机、改前改后摘要已记）。背景（12-13 查明并订正）：第二轮只跑默认语言，英文档只在第一轮跑一遍，第一轮在第一个失败处停下之后后面的套件在英文档里一次都没跑过；脚本步骤名与注释已由验收负责人改准（判据与命令未动）。依据：`work/gui-refresh/accept/gate-scripts/NOTES-2026-12-13-round2-name.md`、`work/gui-refresh/accept/gate-scripts/NOTES-20261213-english-round.md`。恢复时的第一步：下一次门禁实跑时核英文轮 23 步各出结果行、`RESULT fail=` 计数与第一轮英文档的结论一致（照 `NOTES-20261213-english-round.md`「还没验证的」一节）。**12-13 上午更新：下一轮门禁即是英文轮的首次实跑**——按最新安排，仓内手册那一行、门禁脚本冻结件（`work/gui-refresh/accept/_stage/gov1-docgate/`）与台架夹具修复合成一轮入库，那一轮走全量门禁（内含测试件的改动）。
- **B16** 小单甲转出的待办：标签审计加环境变量测试钩子，把「深度不超过行数时按层分窗、超过时不越界、不污染父层」钉进自测（约 10 行加 2 例；将来若产品把被包装的函数改成跨函数嵌套绘制，那一单必须带上它）；中文档走查两个既有红因——文件窗口名称框 4 行真截断（两档分辨率都超）、重叠白名单条目缺语言维度（英文字符串在中文档永不命中）。依据：`work/gui-refresh/accept/small-a2/rulings.md` 第四节。恢复时的第一步：各立单（与 B3 的桌面侧条目同源，处置时合并）。
- **B17** 治理第 1 步第二批（改工具与注释、要构建验证，单独出施工单）：生成器进仓并带 `--check`（OCC 侧语言表生成器、记忆组件三件、测试清单生成器）；`AIPD-M2-DESIGN` 从未入库，8 处引用它的注释改掉（其中 2 处是用户可见文本，逐处定改法）；`tools/audit_capabilities.py` 读错用例路径、读不到静默返回空串，改对并加显式报错；资产包说明、校验清单与两张母图进仓；树检查扩展与清单工具进仓。依据：`work/governance/gov01-draft/lead-rulings.md` 分批节。恢复时的第一批入库件（`accept/_stage/t3l-gov01a/`）入库后即出施工单。
- **B18** 审计日志 `work/governance/temp-audit.md` 不得入库、归档前要遮蔽——第 492 行（rptsize2 批的纪律核一行）带内部地址形状（遮蔽规则字样里的点分地址）；该文件只追加不改。依据：日账凌晨批（三）与 `work/governance/temp-audit.md` 第 492 行。恢复时的第一步：GOV-03/GOV-04 进仓清单里把本文件标为「不入库」，归档前逐行遮蔽地址形状。
- **B19** 构建机上的保留物，收口清理（A2）时处理：`/tmp` 下两个盘点脚本（`l1disk-inv-20261213.sh`、`l1disk-keyc-20261213.sh`，l1disk 盘点自建）；`~/aik-gui/tmp/rootgrant/`（rootgrant 的 grant.sh 留底）与 `~/aik-gui/logs/rootgrant-20261213-before-rm.log`（含文件名，不拉回）；`~/aik-gui/freeze-build/x11dev/`（X11 开发库私有解包，重打镜像要用）；`~/aik-gui/tmp/filesui-diag/`（t3k 诊断的循环与探针脚本、三组 tsv、菜单帧，保留时限由验收负责人定）。依据：`accept/_verify/lead-l1disk/report.md`、`accept/rootgrant/NOTES.md`、`accept/x11dev/report.md`、`accept/_verify/lead-gate-t3k-filesui/report.md`。恢复时的第一步：A2 收口时逐项列入删除或保留清单。
- **B20** 构建机清理（12-13 凌晨批（四）立的工程化开场一步，派单消息给读）：先留证后删除（删前 `ls -la` 加摘要落到证据目录），根分区要凑够 15 GB（**两个磁盘口径并存、各是各步的门槛，数字都不改**：重打镜像开工 ≥15 GB——台架口径「不达台架 15G、删 A+B ≈18.6G 达标」，`accept/_verify/lead-l1disk-2/`；第 2 步的施工单开工线是另一条——§19 第 7 条原文「可用不少于 12 GB 才开工」。第 2 步的私有克隆与对拍要在这上面跑；可删对象见 `accept/_verify/lead-l1disk/report.md` 的清单与 A2）。依据：派单说明（`work/gui-refresh/design/release/workorder-docs-0015.md` 派发消息）、`lead-rulings.md` §19 第 7 条（磁盘预算：第 2 步开工线）、`accept/_verify/lead-l1disk-2/`（台架口径 15G）。恢复时的第一步：照 lead-l1disk 清单逐项核对在途与可删，留证后删。
- **B21** 主克隆文件夹改名（提交与推送都完成之后；用户 12-13 凌晨明确要做「改呀，肯定改呀。」；裁决 `lead-rulings.md` §0：改名不算搬动）：先提交到冻结点并推内部远端 → 再提交小单甲、治理第一批、清单新版并推 → 然后改名（`mv` 加 `git worktree repair`）→ 用下一笔真实提交验证工具链在改名之后仍然可用；改名之前的路径依赖是预检清单那 7 条（`work/governance/gov05-rename/`，已逐条看过：要动的只有链接工作树的指针一处）。**已完成（12-13 08:59:19，验收负责人亲做）：`mv` 加 `git worktree repair` 做完、指针已修；验证读数——两边头不变（主克隆 `3a8dea13…`、共享树 `96087420…`）、共享树 0 行、主克隆状态 8 行与改名前逐行相同、`git fsck` 通过（出处 `lead-rulings.md` §23；留底读数 `work/governance/gov05-rename/bak/`）；改名后首笔真实提交的工具链核对待记（真提交时的验证归下一笔真实提交）。**改名之后挂着三件：① 仓内手册那一行入库（`accept/commits-gov05/DIRNAME`，随下一轮文档入库）；② 两份清单改名后重出（登记台账按新路径重出、盘点快照重出新快照并更新任务书 §3 的指向）；③ 门禁脚本英文轮的首次实跑在下一次门禁，看 23 步是否各自出结果行（见 B15）。依据：`lead-rulings.md` §0、§13、§23。恢复时的第一步：改名本身已做完，无需再动；上面三件后续照各自出处派单。**12-13 上午更新（docs-0016b 登记）**：挂着三件的状态——① 仓内手册那一行仍未入库，与门禁脚本冻结件 `work/gui-refresh/accept/_stage/gov1-docgate/`（三件；提交说明草稿 `work/gui-refresh/accept/_verify/lead-gov-landing/DOCGATE.message.txt`，未入库）、台架夹具修复合成**一轮入库**，那一轮走**全量门禁**（内含测试件的改动）；gov03-00 已交付并经独立评审通过（必须修 0、应该修 1、记一笔 6；裁决五条与入库口径见 `lead-rulings.md` §24）。② 两份清单已重出——快照 29,165 行（2026-12-13 09:41 时点、33.37 GB）、台账 711 行（摘要相同 640、不同 66、不在 5）、改名核对 2,186 行全同、对账 LOST 0；新件在 `work/governance/gov05-rename/inventory/`，**搬位等第 3 步导入单（gov03-01）交回之后**，搬位时一并改治理任务书 §3 第 45 行。另挂两件：ISO 手册 `runbook.md` 照重打执行中的七条订正改对（已另派一路出修订稿，交付 `work/gui-refresh/accept/_verify/iso-runbook-fix/`）；镜像剩余步骤 S19、S20、S16 证据拉回、S11 清内存盘、S17 清台架目录、S21 证据集五项（归 A8）。依据：`work/gui-refresh/accept/_verify/lead-iso-runbook/EXECUTION-20261213.md`、`work/governance/gov03-w1-ship/NOTES.md`、`accept/_verify/gov03-00-review/review.md`、`lead-rulings.md` §24、`work/governance/gov05-rename/inventory/report.md`。
- **B22** Windows 侧共享树的工作副本里有 12 个带回车换行的文件（索引里是 LF、Git 视为未改动；索引里带回车符的文件是 0；不影响提交与门禁，但 Windows 侧工作副本不能直接当字节来源）：工程化里找一步按属性重新检出，并把 Windows 侧的行尾配置定下来（现共享树的仓库级 `core.autocrlf` 为 true、全局未设）。依据：`lead-rulings.md` §8 第 1 条。恢复时的第一步：治理动共享树的那一步里重新检出并定配置，逐个核行尾。
- **B23** 工作区的文档同步脚本写死了缺省远端（账号加地址形状）：该脚本不导入；脚本本身在第 6 步处置时把缺省值去掉，改成必须显式给——已定由同步通道单去掉。依据：`lead-rulings.md` §11「工作区的文档同步脚本」条。恢复时的第一步：同步通道施工单里带上这一条，改完核脚本里无缺省远端。
- **B24** 出厂树的域名解析配置链到构建机本机解析存根（`build-editions.sh` 既有行为，出厂树盘点里「带有构建环境的搜索域」就是它带来的）：这一轮不改，进出厂面清理的待办。依据：`accept/_verify/lead-iso-runbook/LEAD-REVIEW.md`「执行时仍然要现场定的」。恢复时的第一步：出厂面清理那一步立单处置，重打镜像时先照现状记录。

## 第四节 路径依赖清单（治理会动到的验收工具与证据）

表一 · Windows 侧（治理后去向按任务书 §4.7 与 §4.1/§4.6；标【§5.3】的是任务书 §5.3 点名、搬动前要先查路径依赖的）：

| 现在在哪 | 治理后应在哪 | 定位锚 |
| --- | --- | --- |
| `work/wt-gui-refresh`（链接工作树；`.git` 是指向主对象库的绝对路径）| 源码仓克隆与工作树集中一处（§4.7 的 `AIKernel/`）；GOV-05 更名主仓目录后 `.git` 指针里的绝对路径随新目录名一起改（§5.3 第 2 步）【§5.3】| 分支 `gui-refresh-2026-12`；集成头提交号（待填）；`.git` 文件指向的对象库 |
| `work/gui-refresh/accept/bin/` 的包装脚本（`l1`、`l1scp`、`l1ssh`、`cand`、`candscp`）| Windows 侧 `engineering/`；搬动前查脚本内写死的地址与路径【§5.3 第 1 步点名「包装脚本」】| 脚本名 |
| `work/gui-refresh/vmctl.py`、`work/gui-refresh/vmwin.py` | Windows 侧 `engineering/`；`vmwin.VMX` 缺省指向基线机，涉及电源与快照的脚本必须显式指定机器并拒绝基线机【§5.3 第 1 步点名】| 文件名 |
| `work/gui-refresh/accept/mk/` 的提交与打包工具（`commit_batch.py`、`mk_stage.py`、`mk_combine.py`、`mk_commit_set.py`、`verify_delivery.py` 等）| Windows 侧 `engineering/` | 文件名 + 脚本头注释 |
| `work/gui-refresh/accept/l1_rm.sh`、`accept/wait_gate.sh`（清理与等门禁脚本；工单写作在 `mk/` 下，实际在 `accept/` 根——照实际登记）| Windows 侧 `engineering/` | 文件名 |
| `work/gui-refresh/accept/_stage/`（冻结副本 `t3f-*`、`t3g.tar` 等）| Windows 侧 `engineering/`（验收记录；GOV-06 清单逐项定）| 副本目录名 + `changes.md5` / `SHA256SUMS` |
| `work/gui-refresh/accept/_verify/`（评审报告）| Windows 侧 `engineering/` | 目录名 + `review.md` |
| 各交付目录（`sec4b`、`chat-input`、`p-font`、`occ-sanitizer`、`world-check`、`x1r2`、`small-a`、`small-a2`、`small-b`、`writeback`、`occclean`、`rptsize`、`tipnotice` 等）| Windows 侧 `engineering/` | 目录名 + `rulings.md` |
| `work/gui-refresh/accept/` 的 `cand-*`（`cand-0f0b487`、`cand04` 等上机记录）| 记录类 `engineering/`、截图与日志类 `evidence/`（§4.7 的方向；GOV-06 清单逐项定）| 目录名 + `ROUND.md` / `S02-THEME.md` |
| `work/gui-refresh/accept/logs/` | Windows 侧 `evidence/`（§4.7：截图、日志、录像，按步骤与日期）| 日志文件名（带日期前缀）|
| `work/gui-refresh/accept/l1-clean2/`、`occ-asan-step/`、`occ-sanitizer/` 等 | Windows 侧 `engineering/` | 目录名 |
| `work/gui-refresh/design/`（工单、设计稿、`remaining-0012.md`）| 源码仓的 `docs/`（§4.1：过程文档与产品源码同一个仓；§4.6 分类）| 工单与设计稿的文件名 |
| `work/governance/temp-audit.md` | 源码仓的 `docs/`（ledger 类）| 文件名 |
| `docs/plans/` 与 `docs/ledger/` | 源码仓的 `docs/`（§4.6 分类稿的 `plans/`、`ledger/`，同名）| 文档名与头部版本行 |
| `work/gui-refresh/accept/bin/cand_known_hosts` | 不搬动本体：敏感件，不进任何清单、归档包与同步范围（任务书 §5.2）| 文件名 |
| `work/gui-refresh/accept/secrets-0012/` | 不搬动本体：敏感件，不进任何清单、归档包与同步范围（任务书 §5.2）| 目录名 |
| `work/gui-refresh/accept/_verify/lead-inventory/`、`lead-iso/`、`lead-runbook/` | Windows 侧 `engineering/`（验收负责人的三份只读盘点；GOV-06 清单逐项定）| 目录名 + `report.md` / `runbook.md` |
| `work/gui-refresh/accept/_verify/lead-audit-restore/` | Windows 侧 `engineering/`（审计日志被覆盖事故的恢复件与留证；见 B12）| 目录名 + `restore.py` |

表二 · 构建机侧（治理后去向按任务书 §4.7 的 L1 目标形态）：

| 现在在哪 | 治理后应在哪 | 定位锚 |
| --- | --- | --- |
| `~/accept/*.sh`（`acc4_gate.sh`、`category_each.sh`、`occ_each.sh` 等验收与门禁脚本）| L1 `~/aik/engineering/`；搬动前查脚本内写死的路径【§5.3 第 1 步】| 脚本名；`acc4_gate.sh` 摘要见 `work/gui-refresh/accept/logs/2026-12-12-t3g-gate-scripts.txt` |
| `~/aik-gui/wt/`（各路工作树）| L1 `~/aik/src/`；冻结后按止损规则③清掉、恢复时按提交号重建 | 树名 `wt-*` 与各自 HEAD 提交号（待填：定稿时列各树 HEAD）|
| `~/aik-gui/build/` | L1 `~/aik/build/`（§4.7；可重建）| 目录名 |
| `~/aik-gui/tmp/`（各路私有临时目录，约 2.0 GB）| 不搬：A2 清掉（可重建）| `work/gui-refresh/accept/logs/2026-12-12-lead-clean-tmp-inventory.txt` |
| `~/aik-gui/logs/` | L1 `~/aik/evidence/`（每份门禁日志拉回 Windows 的规矩不变）| 日志文件名 |
| `~/aik-gui/stage/`、`out/` | L1 `~/aik/artifacts/`（GOV-06 清单定）| 目录名 |
| `~/k10-evidence/`（清理留证）| L1 `~/aik/evidence/` | `eng13-inventory-2026-12-12/` |
| 源码仓对象库与内部远端（`gui-refresh-accept`）| L1 `~/aik/src/` | 分支名与各提交号 |

## 第五节 恢复手册（治理完成后怎么接着跑）

1. 读治理留下的新旧路径对照，按锚把本文每条路径重定位，更新路径列；
2. 验证通道：包装脚本、虚拟机控制脚本、门禁脚本在新位置跑通（任务书 §5.3 第 3 步的清单）；
3. 确认冻结提交与基线标签在新布局的仓里仍可达（提交号不变）；
4. 按 B 类清单逐条派单，照旧走 交回 → 核字节 → 独立评审 → 合并门禁 → 入库。

## 第六节 机器与构建机现状（冻结时刻）

- **候选机 `AIKernel-gui-candidate-01`**：关机；装着 `0f0b487` 加手工放好的出厂字体（同 `work/gui-refresh/accept/cand-0f0b487/lead/ROUND.md`）；vmx 是记录的原件（sha256 `a1f273f8…`，出处 `work/gui-refresh/accept/cand-0f0b487/lead/S02-THEME.md` 第 3 行）；12-12 19:45–20:18 那轮开机无装删、外观恢复原状后关机。冻结后重打 ISO 时重装到冻结版本（四件事④，见 A6）。
- **基线机 `AIKernel-gui-baseline-01`**（快照 `clean-baseline-1209`）：绝不碰。
- **构建机**：树与可用空间——待填（定稿时由验收负责人给读数）。已知的最近读数：根分区可用 15 GB → 16 GB（12-12 20:51 清理第三部分后，同期五路施工在建树，出处日账晚间批（二））；`tmp/` 私有临时目录约 2.0 GB（21:08 盘点，只盘点未删）。定稿时填：这一波六路的树、构建目录、tmp 目录清单与 `df -h` 读数。
- **构建机 12-12 23:1x（用户搬电脑、六路停止时）的现场**（验收负责人核对）：共享的集成头工作树 `work/wt-gui-refresh` 零改动，集成头 `d0ea763`；没有门禁在跑；根分区可用 14G；工作树 14 棵——`wt-occclean`、`wt-occcleanr`、`wt-rptsize`、`wt-smalla`、`wt-smalla2`、`wt-smallar`、`wt-smallb`、`wt-smallbr`、`wt-t3g`、`wt-tipnotice`、`wt-tipnoticer`、`wt-writeback`、`wt-writebackr`、`wt-x1r2w`；还留着六路启动的未结束的构建与测试进程（只在各自的私有树里。登记时以为随虚拟机关机而终止——12-13 凌晨更正：虚拟机是挂起不是关机，进程没有终止，处置见下一条）。
- **构建机 12-13 00:12–00:20 的状态**（验收负责人只读复核）：用户已开机（原话「我已经开好了」）——实为**挂起后恢复**，运行时长 13 小时 35 分，不是重启；第一次 SSH 连接超时是开机初期的瞬时现象，重试即通，构建机可达；内部远端返回集成头 `d0ea763`，与本地一致，共享树零改动；根分区可用 14G、工作树 14 棵（与停止时相同）；门禁进程 0（一次数到 1 是瞬时误计，复核为 0；最新的门禁日志仍是 12-12 20:03 的第三轮 g）；四个门禁脚本的 sha256 与 `work/gui-refresh/accept/logs/2026-12-12-t3g-gate-scripts.txt` 一致；参考树 `wt-t3g` 的头是 `6445e38`（准备脚本的做法：树停在父提交上、铺入交付文件，无异常）。挂起留下的进程处置：窗口单的 `test_file_browser` 空转死循环（处理器时间 20 分 38 秒满负荷一个核、读写量 16 KB、日志自 22:50 起无写入；构建日志另有一个 `-Werror` 下的 `printf` 参数类型错误），验收负责人核对命令行后终止了它和它的父进程（这同时解释了窗口单三个多小时没有交回）；小单甲返工的 `make -C tests desktop` 留着跑完；其余四路的进程已不在。六路 00:2x 带上下文续跑（同一批子智能体，不是重派）。候选机本来就关机，不动。见 [12-13 台账](../../ledger/daily/2026/2026-12-13.md)。
- **第一轮合并门禁 T3h（12-13 01:32:15–01:58:08 构建机时钟，父提交 `d0ea763`）**：`RESULT fail=1`——27 步里 26 步过，没过的是桌面中文档门第一轮的输入法文本框联调（`test-ime-fields`，预览程序退出）；同一轮 round 2（内存文件系统上的临时目录）与消毒剂段 rc=0；**不入库**，诊断单 `work/gui-refresh/design/release/workorder-gate-t3h-ime.md`；日志本地遮蔽副本 `work/gui-refresh/accept/logs/2026-12-13-t3h-gate.log`（sha256 `f791c92b4092b5d17c10bdcc36bcf338168b3196e3bfce6c4fee1d7874e7d25d`，915,992 字节，11,327 行）。照 `work/gui-refresh/accept/logs/2026-12-13-t3h-gate-note.md`。
- **构建机 12-13 01:3x 前后的磁盘读数（验收负责人）**：根分区可用 12G；`~/aik-gui` 下 18 棵工作树约 4.7G、私有临时目录 3.2G。
