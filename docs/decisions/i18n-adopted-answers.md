# 多语言：Q2／Q4／Q7 追认记录

> 状态：已追认（以实现为准；2026-12-10 多语言一批入库，追认登记 2026-12-13）
> 适用：多语言机制的三个遗留问答题
> 权威来源：设计问答题 open-questions.md 的 Q2、Q4、Q7 原文与实现事实（该件随 GOV-04 设计稿移位单归档至 `docs/archive/design/open-questions.md`，登记时工作区现行本在 `work/gui-refresh/design/i18n/open-questions.md`）；追认裁决见评审裁决 R09-5（2026-12-11）。归档总索引里为每条各留一条决定记录（归索引单落笔）。
> 最后复核：2026-12-13
> 接续文档：桌面可视化方案（docs/designs/desktop/visual-desktop.md，p5c/p5d 英文版面裁决的落点；随架构与契约单移位落位后可从此处链接）

| # | 问题 | 原推荐 | 追认口径（以实现为准） | 出处 |
| --- | --- | --- | --- | --- |
| Q2 | 普通用户能否持久改系统语言 | 不能；持久化仅管理员（`aikctl lang set`，root），普通用户的 `/lang` 与桌面设置为会话内存态 | **以实现为准追认（与推荐有差异）**：普通用户可以持久化**自己的语言视图**——写调用者自己的用户文件 `~/.aikernel/lang.conf`（`ui_lang_set_user`，实现见 `user/shared/include/ui_lang.h:83–88`）；系统文件 `/etc/aikernel/lang.conf` 仍仅 root 经 `aikctl` 写（`ui_lang_set_system`，root 判定在调用方，`ui_lang.h:90–94`）。普通用户持久改的是自己的视图，不改系统文件 | open-questions.md Q2 节；R09-5（`doc-review/R09/rulings.md` 第 21 行）；实现 `user/shared/include/ui_lang.h:83–94`（提交 9608742） |
| Q4 | `OCC_LANG` 环境变量保留为最高优先级覆盖 | 保留原名原语义，优先级 `OCC_LANG` > `/etc/aikernel/lang.conf` > zh | **以实现为准追认（与推荐有差异）**：`OCC_LANG` 保留为最高优先级，但生效链比推荐多一级用户文件——env > 用户文件 > 系统文件 > zh（实现见 `user/shared/include/ui_lang.h:10–16` 优先级注释与 `:68–69` `ui_lang_init`） | open-questions.md Q4 节；R09-5（`doc-review/R09/rulings.md` 第 21 行）；实现 `user/shared/include/ui_lang.h:10–16、68–69`（提交 9608742） |
| Q7 | 布局超出时的处置边界 | 本轮零 rect 改动，窄槽截断、压译文、仍溢出回名单给短变体 | 以实现为准追认：窄槽由版面修正解决（加宽、按空格折行，不靠缩写；p5d 版面修正落地），短变体机制未采用，随其作废 | open-questions.md Q7 节；R09-5（与 p5c/p5d 裁决一致） |

三条均与推荐有差异、以实现为准追认（裁决原文：`open-questions.md` 里与推荐不同的三条（Q2、Q4、Q7）：以实现为准追认——`doc-review/R09/rulings.md` 第 21 行）；登记在案作为决定记录。
