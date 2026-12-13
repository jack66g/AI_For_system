# 语言档与中文输入法契约（现行版）

> 2026-12-13 由工作区设计册改写为现行契约后迁入源码仓（R04-3、合并对照表输入契约行）。原册（含拍板过程、真机编号与证据路径）保留在工作区 `docs/architecture/input/` 原位，登记待工作区清理；设计、验收过程与拍板原文不随本契约进仓。本文只写现行行为；状态标法按 R07-8。

## 1. 语档（LANG 档）

语档只有两档：`zh`（缺省）与 `en`。生效范围四件：occ 系统提示词按档出（en 版单独维护，非机翻）、TUI 界面文案、工具报错文案（`ERROR: …` 系列）、系统提示词内的回答语言指令。

优先级（事实钉：`user/ai-runtime/occ/occ_core/occ_lang.c` 头注）：

1. 进程启动时的 `OCC_LANG` 环境变量（值合法才生效；只在进程启动时读一次）；
2. 用户文件 `~/.aikernel/lang.conf`（`UI_LANG_USER_CONF` 可覆盖路径）；
3. 系统文件 `/etc/aikernel/lang.conf`（`UI_LANG_CONF` 可覆盖路径；管理员经 `aikctl lang set zh|en` 写入）；
4. 缺省 `zh`。

三入口共用同一优先级：文字控制台（occ TUI，`/lang` 命令改用户档）、HTTP API（`aikernel-api` 以服务账号 env/配置决定无头会话语档）、桌面（`occ --desktop-chat` 子进程沿席位用户的用户档）。`/lang` 只改本用户 `~/.aikernel/lang.conf` 的 UI 缺省，供新连接读取。

## 2. 文案表与查词接口

- 文案表化，不引第三方 i18n 库：共享核心表在 `user/ai-runtime/occ/occ_core/occ_lang_tab.h`（键→双语文案），由生成器产出（生成器入仓归 ENG-04(h)）；`occ_tui` 不再自带双语表。
- 界面与报错文案经 `L_()` 宏查表：zh 档指针恒等（请求字节零漂移），en 档整块查表；工具定义面（`SCHEMA_*`/`TOOLS[]` description）在 openai/anthropic 序列化处包 `L_()`。
- 显式查词接口：`occ_lang_parse`（语档解析）与 `occ_lang_lookup`（键→当前档文案），文字与桌面两个客户端各自以中、英档取词（`9c72dcf`，重编 `bd4064e`）。
- 多语言检查器约束：`user/shared/files/` 下的文案必须在两张表里都查得到英文（引擎搬家裁决 R07-5(b)，随引擎翻译源表收口）。

## 3. aik-ime 与 fbterm 握手（文字控制台输入链）

- 出厂 fbterm 以 IME client 协议挂输入模块：`factory/root/.fbtermrc` 写 `input-method=aik-ime`（17.9 起）。
- 运行件是入库预编译件：`factory/usr/local/bin/aik-ime`（含配套库于 `/usr/local/lib/aik-ime`，经 `/etc/ld.so.conf.d/aik-ime.conf` 接入；源码 `user/input-method/aikime/`，构建配方在 `user/input-method/`）。rime 引擎以官方 prebuilt 数据随出厂打包：`/usr/share/rime-data/`。
- 握手与键流：`Connect.raw=0`——键流为内核 K_UNICODE 翻译后的字节，client 自行解 CSI 为 X keysym；rime 不消费的键原样 PutText 透传（IM 常开时终端可用不受影响）。
- 懒创建：fbterm 启动不 fork IM；首次 Ctrl+Space 才构造 ImProxy（终验事实）。fbterm 侧 2 秒 Connect 闸：先握手后后台初始化。
- 候选窗：贴底 3 行窗（状态行 + preedit + 候选行，候选黄字高亮），走 fbterm IME 绘制接口。
- 切换：Ctrl+Space 开关 IM；开态下 ASCII 进、汉字出，提交文本按普通输入上屏。

## 4. 桌面帮助进程通道（图形客户端输入）

- 同一 `aik-ime` 二进制带可选图形帮助进程模式（DSK-05/09，`446f024`）：图形客户端经独立的本地记录通道接收预编辑、候选、分页与提交文字；fbterm 握手与绘制协议不经此路、原入口照旧。
- 桌面词典用独立的每用户目录，权限 0700，初始化独立于画面绘制，单次按键等待有上限；帮助进程失联后草稿保留，直接输入仍可编辑和发送。
- 共享数据来自现有 Rime 方案目录；用户私有词典不入出厂包。

## 5. 状态与边界（R07-8）

| 项 | 状态 |
|---|---|
| 语档两档与优先级链 | 已实装（`occ_lang.c`、`aikctl lang`） |
| `L_()` 与查词接口、共享核心表 | 已实装（`9c72dcf`/`bd4064e`） |
| aik-ime 与 fbterm 握手（文字链） | 已实装（17.9 起出厂） |
| 桌面帮助进程通道 | 已实装（`446f024`；正式席位与安装卸载验收仍按 DSK-05/09 走） |
| 运行件为入库预编译件 | 已实装（`factory/usr/local/bin/aik-ime`；出厂面以静态链接口径出件） |

- 已知基建限制（历史结论，如实保留）：uinput 整串注入在部分虚拟化环境丢前段键，逐键注入模式无此问题；自动化验收以逐键注入为等效覆盖。
- fbcat 16bpp 统计数字不可靠；视觉与像素取证为准。
- 候选排序与生僻字属数据层（权重与词库），随官方 prebuilt 数据更新。
