# 计划目录

> 状态：在用导航（「一件新工作放哪份」判别规则只留在本页）
> 适用：判断一件新工作归哪份计划、找各计划的入口
> 权威来源：任务编号、状态与拍板以[主任务书](../tasks/integrated-system/task-book.md)与[治理任务书](../tasks/governance/task-book.md)为准，本页不记进度
> 最后复核：2026-12-13
> 接续文档：各计划目录的 README

2026-12-09 起，现行施工计划分三份。三份共用一本[主任务书](../tasks/integrated-system/task-book.md)，任务编号、状态和拍板只在那里登记，计划里不重复进度。

| 计划 | 入口 | 管辖范围 |
| --- | --- | --- |
| 控制台专项 | [console](console/README.md) | 文字席位、认证、终端行为、故障回退、无 GUI 的日常管理；斜杠指令在文字端的呈现、状态行、VGA/fbterm/串口三条路径的稳定性和交互、文字端的中文输入 |
| 桌面化专项 | [gui](gui/README.md) | 原生系统栏、通知、键盘、设置、文件、壁纸、超级画布和专业 AI 桌面，含逐步截图验收；高分辨率缩放和流畅度对拍 |
| 控制台与桌面联动 | [联动计划](integrated-system/console-desktop-joint-plan-2026-12-09.md) | 两端共用、必须一起改的部分：OCC 核心里的权限、模式、思考强度、附件和指令，共享配置，镜像里带的数据，出包，会话续接，中文输入服务，组合键 |
| 工程治理 | [治理任务书](../tasks/governance/task-book.md) | 不改功能、只改组织方式：源码文件树、测试归位、打包入口与两版 ISO、内核偏离树与对齐台账、文档管理与合并清理、Windows 与 L1 的布局和同步、仓库更名 |

**一件新工作该放进哪一份。** 只影响文字端的操作和显示，放控制台专项。只影响桌面的操作和显示，放桌面化专项。要动 OCC 核心、共享配置、镜像内容或出包的，放联动计划。拿不准时看改完以后另一端要不要跟着重编、重打或重验：要，就是联动。不改功能、只改文件放在哪、怎么打包、文档怎么管的，放工程治理。

工程治理 2026-12-10 立项，任务编号 GOV-00 至 GOV-12，状态、开工时点与优先级只在[治理任务书](../tasks/governance/task-book.md)里登记。

整机层的内容不放这三份，仍留在 [integrated-system](integrated-system/README.md)：安装、启动、内核、系统服务、出片、升级回滚和真机验收。联动计划的文件也放在这个目录，因为它改的是两端共同的底座和出包。

[主任务书](../tasks/integrated-system/task-book.md)维护任务编号、进度、依赖和拍板。整机层的现行施工计划为[装机 → 启动 → 首启 → 救援完整流程施工计划](integrated-system/install-boot-flow-plan-2026-12-02.md)（已收口）与[17.15.0 后续存量与文档收口计划](integrated-system/backlog-2026-12-02.md)（存量总账）。[双端工程文件树整改](../misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md)（已随 ENG-03 归档）与[文档整理](integrated-system/documentation-maintenance-plan.md)归整机计划。[AIKernel 附属开发与长期设计计划](integrated-system/companion-development-plan-2026-12-03.md)管工程化、内核和插件的长期设计，不在三份之内；其中整理文件树（§2.2）、跟进上游（§3.1）、一个源码入口构建两版 ISO（§3.2）已剥离到工程治理任务书，该计划原文不动，文档整理计划未完成的部分（D5、D6）也并入那里。每项完成或发现偏差，按日期进入[台账](../ledger/README.md)。
