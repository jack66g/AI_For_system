# docs/designs/ — 设计稿与调研（按专题分目录）

设计稿与调研稿按专题一目录存放（`designs/<专题>/`），目录内再按主题分子目录。
设计稿头部的「已实装至哪个提交」与「与实现的差异」两栏是[文档规范](../standards/documentation-standard.md)
的固定要求；施工单（`workorder-*.md`）与设计稿同专题存放。设计稿不记施工状态与
进度：任务编号、状态与拍板查[主任务书](../tasks/integrated-system/task-book.md)。

| 子目录 | 内容 |
| --- | --- |
| [desktop/](desktop/) | 桌面专题（件数最多）：全局操作台与可视化桌面总稿，另有按主题分的子目录——文件工具（`files-tools/`）、文件窗口（`files-window/`）、多语言（`i18n/`）、发布（`release/`）、可移动介质（`removable-media/`）、席位修饰键（`seat-modifier-click/`） |
| [console/](console/) | 控制台专题：[多用户控制台](console/multi-user-console.md)（历史设计稿）与一份文字终端 PTY 回归诊断工单 |
| [ai-runtime/](ai-runtime/) | act 租约写面设计（设计稿，未实现） |
| [deployment/](deployment/) | 部署流程调研 |
| [telemetry/](telemetry/) | 决策指标设计 |

已替代或冻结的旧稿进[归档](../archive/README.md)。
相关规范：[文档规范](../standards/documentation-standard.md) · [项目文档入口](../README.md)
