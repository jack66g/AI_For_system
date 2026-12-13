# 席位点击携带 Ctrl / Shift 修饰键 —— 调研与设计

基线：`wt-gui-refresh` @ `c0789ba`（工作区有他人未提交改动，本文全部引用以 `git show c0789ba:<路径>` 提交态为准，行号为该提交态行号）。
日期：2026-12-09。性质：只读调研 + 设计，不改代码、不提交。
更正（2026-12-11）：§4 场景表里「Ctrl+Shift 同时按」一行，原写「ctrl 分支优先」，与 §5.4 第 2 条的「范围选」不一致；落定为**范围加选**，该行已改，由 W5 施工时落到代码（文档评审 R09 第 6 条）。

---

## 0. 结论（先行）

**推荐方案 A：显示代理（`aik-seat-display`，root）在转发指针事件时附带修饰键快照，协议加一个最小握手，新旧双向兼容。**

一句话：代理以 root 打开键盘 evdev 节点（`EVIOCGKEY` 只取"当前哪些键被按住"的位图），在**每个含按钮按下（或滚轮）的批次发出前**，把 Ctrl/Shift(/Alt) 位作为一个独立的小包发给桌面；桌面在 `BTN_LEFT` 按下时锁存这两位，填进**已经存在**的 `fb_seat.click_ctrl / click_shift`（`fb_seat.h:44`），沿预览已经走通的 `canvas_ui_click_modifiers → files_ui_click(select_row)` 路径生效。预览路径完全不动。

- 竞态：快照在代理处理按下事件的同一循环里同步取，与终端鼠标报告语义对齐（按下瞬间状态）；拖拽中修饰键变化不影响点击判定（点击用按下时刻的锁存值，和预览一致）。
- 安全：`EVIOCGKEY` 是状态位图，不是按键流；跨 socket 只传 Shift/Ctrl/Alt 3 位，桌面**不获得任何新 fd**、不获得键盘设备访问。方案 B（桌面自己读键盘节点）因需要给席位用户授予键盘读权限（= 键盘记录面），违背 broker 架构"输入设备归 root 代理"的原则，**否决**为主方案。
- 兼容：桌面先发 4 字节握手包声明能力；老代理本来就忽略未知命令包，老桌面不发握手、新代理就一颗修饰键都不发。四个方向（新旧 × 新旧）全部退化为现状"keys only"，不会崩、不会出鬼点击。
- 性能：只在按下按钮 / 滚轮时做一次 `EVIOCGKEY` ioctl（微秒级，人手点击频率），移动零开销。

需要拍板的点见第 9 节（共 4 个：修饰键位编码、是否给滚轮也盖章、`MSC` 注入替代方案是否彻底放弃、真机验收清单确认）。

---

## 1. 现状调研

### 1.1 席位链路与进程身份

- 登录链：`aik-console`（root，tty1–3）→ 认证后 `seat_native_try()`（`user/console/session/aik-console:652` 附近）以 root 运行 `aik-seat-display "$TTY" "$t_user"`；代理失败（rc=3）时降级：直接以 `setpriv` 降到用户跑 `desktop-seat`（**direct 模式**，用户自己开 fb + 指针设备）。
- 代理（root）`main()`（`aik-seat-display.c:617`）校验 tty 前台 + KD_TEXT，打开 `/dev/fb0`、`open_pointer()`、`memfd_create("aik-seat-pixels")`、`socketpair(SOCK_SEQPACKET)`，fork 后 `launch()`（`:220`）用 `setpriv --reuid` 降到用户 exec `/usr/local/libexec/aikernel/desktop-seat`，继承 fd 7=像素 memfd、fd 8=控制 socket（`seat_display_protocol.h:9-11` 的 `AIK_DISPLAY_PIXELS_FD/CONTROL_FD`），并设 `AIK_SEAT_DISPLAY=broker`。
- `desktop-seat`（factory 脚本）看到 `broker` 就把 `mouse=broker` 传给 `aik-desktop-graphics`；否则 `--pointer-device` 找指针节点直连（direct 模式）。
- 打包：`aik-seat-display` 是独立 ELF（`packaging/factory/factory_manifest.py:209-213`，installer=refresh）；桌面图形二进制在 `/usr/local/libexec/aikernel/desktop/` 组件目录，组件事务（`.installing/.removing` + 共享锁，`user/shared/include/desktop/component_lease.h`）保证**单组件**原子，**跨组件**（代理 vs 桌面）存在短暂的混合版本窗口 → 协议改动必须双向兼容。

### 1.2 代理的指针转发 `relay()`（`aik-seat-display.c:516`）

- poll 集 = 控制 socket + 最多 16 个指针 fd（`MAX_POINTERS`）；35 ms 超时轮询里顺带 `waitpid` 看桌面退出。
- 前台切换（`is_graphical_seat` 变化）时：把每个指针设备各读 16 轮**丢弃**积压事件，置 `dropped=1`，下一批发送前先补一个合成 `EV_SYN/SYN_DROPPED`（桌面收到后重置按键状态）。
- 指针读批次：一次 `read` 最多 31 个 `struct input_event`，经 `pointer_event()`（`:119`）**白名单过滤**——`EV_SYN`(SYN_REPORT/SYN_DROPPED)、`EV_REL`(REL_X/REL_Y/REL_WHEEL)、`EV_ABS`(ABS_X/ABS_Y)、`EV_KEY`(**仅 BTN_LEFT/BTN_RIGHT**)；ABS 归一化到 0–65535（`normalize_abs`，`:130`）；批量 `send(fd, output, used*sizeof(input_event))` 一包发出。**键盘事件今天根本不进这个流**。
- 发送失败 → `dropped = send(...) < 0`，即下批再补 SYN_DROPPED。
- 控制 socket 桌面→代理方向：1 字节 `AIK_DISPLAY_PRESENT` 或 16 字节 `AIK_DISPLAY_PRESENT_RECT`（`recv(fd, &msg, sizeof(msg)=16, MSG_DONTWAIT|MSG_TRUNC)`，按 `n==1` / `n==16 && cmd∈{1,2}` 分派；**未知 cmd/未知大小的包被静默忽略**——这是现成的向前兼容点）。
- 代理→桌面方向：只有开头一包 `struct aik_display_layout`（fork 前就 `send` 出队，`:605` 附近）和之后的裸 `input_event` 数组包。**没有任何版本协商**。

### 1.3 协议帧格式（`user/desktop/native/seat_display_protocol.h`）

```c
struct aik_display_present_rect { uint8_t cmd; uint8_t pad[3]; uint32_t x,y,w,h; };  /* 16 B */
struct aik_display_layout { struct fb_fix_screeninfo fixed; struct fb_var_screeninfo mode; };
```
`SOCK_SEQPACKET` 保证每 `send()` 一包；桌面用 `read()` 读，天然按包边界。注意桌面侧 `fb_seat_mouse` 对指针包有硬校验：`n<=0 || n % sizeof(input_event)` → `SEAT_ERROR`（`fb_seat.c:812-820`），**任何非事件数组的新包形状不经协商发给旧桌面都是致命的**（x86_64 上 `sizeof(input_event)=24`，i386 上 16）。

### 1.4 桌面侧：broker 接入与鼠标状态机

- `open_broker()`（`fb_seat.c:207`）：dup fd 7/8、校验 memfd、`recv` layout（**长度必须恰好等于 `sizeof(layout)`**，所以 hello 包不能变大——`MSG_TRUNC` 对超长包的返回值语义不可依赖，设计必须不依赖它）。broker 模式下桌面进程**全程不持有任何设备节点 fd**。
- `fb_seat_mouse()`（`fb_seat.c:809`）：逐事件状态机；`BTN_LEFT` 按下置 `pressed/down`，抬起置 `click`；批次结尾 `SYN_REPORT` 时产出 `SEAT_CLICK / SEAT_DRAG / SEAT_CONTEXT / SEAT_POINTER` 和 `seat_mouse_report`（只有 `down/up/moved/wheel/reset`，**没有修饰键位**）。
- `seat_update()`（`shell.c:2426`）`SEAT_CLICK` 分支：`canvas_ui_click_modifiers(&v->canvases, x, y, p->click_ctrl, p->click_shift)`（`shell.c:2555`）。
- `fb_seat.h:43-45` 已经预埋了通路和注释："the preview reads them off the terminal's report. The seat's devices do not tell them, so there they stay 0"——**席位路径上这两个字段从来没人写，恒 0**。
- `canvas_ui_click_modifiers()`（`canvas_ui.c:3637`）：普通热点点击忽略修饰键；只有 Files 窗口把它传下去：`files_ui_click(view, host, x, y, ctrl, shift)` → `select_row()`（`files_ui.c:629`）：ctrl → `file_browser_select_toggle`，shift → `file_browser_select_to`（范围），否则单选；带修饰键的点击不算双击第一击（`files_ui.c:1886`）。
- 键盘路径：桌面从 tty 读键（`shell.c:1988-1995` 只清 `ICANON|ECHO|IEXTEN`，**ISIG 仍开着**——另一路智能体正在改这一点，与本设计无冲突：修饰键快照走 evdev，与 tty 模式无关）。单击 Ctrl/Shift 不产生字节；组合键靠代理装键位表（`combo_keys`，`aik-seat-display.c:260`，提交 `40bb44d`）把 Shift+方向键 / Ctrl+Enter 变成 `\x1b[1;2D` / `\x1b[13;5u`，桌面用 `aik_input_parse_sequence()`（`workspace.c:590`）按**离散序列**识别。即：**桌面从 tty 拿不到"Ctrl 此刻是否按着"的持续状态**，这正是席位点击带不上修饰键的根因。

### 1.5 预览里的 Ctrl/Shift+点击（对照物）

预览（无 `--fb`）的终端鼠标报告是 SGR-1006：`ESC [ < button ; x ; y M/m`，button 低 2 位是键、bit2=Shift、bit3=Meta、bit4=Ctrl、bit5=motion、bit6=wheel（`shell.c:2378` 注释）。`preview_pointer()`（`shell.c:2351`）在**左键按下**时锁存：`p->click_ctrl = (button & 16) != 0; p->click_shift = (button & 4) != 0;`（`shell.c:2394-2395`），保持到下一次左键按下。席位方案 A 的语义必须与这个锁存点严格对齐。

### 1.6 键盘 evdev 访问：可行性结论

- **代理（root）能 open 键盘节点**：`open_pointer()`（`:58`）本来就为探测能力**瞬态打开过每一个** `/dev/input/event0..255`（有 BTN_LEFT 才保留），根上无新增面。键盘节点（`EV_KEY` + `KEY_LEFTCTRL/KEY_RIGHTCTRL` 位）以 `O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK` 持久打开没有障碍。
- **`EVIOCGKEY` 可行**：`ioctl(fd, EVIOCGKEY((KEY_MAX+7)/8), bits)` 返回该设备当前按键位图（96 字节，含 KEY_LEFTCTRL/KEY_RIGHTCTRL/KEY_LEFTSHIFT/KEY_RIGHTSHIFT 位）。注意不是 `EVIOCGKEY(0)`——长度参数必须是字节数。它读的是 input core 的实时状态，**不消费**该客户端的事件队列。
- **不会与 tty 抢事件**：evdev 和 VT 键盘处理（`drivers/tty/vt/keyboard.c`）是挂在同一 input 设备上的**两个独立 input handler**，事件扇出复制分发；代不理解 evdev 队列不影响 tty 收键。副作用只有一个：不读队列时 64 包客户端缓冲会溢出并在**我们自己的**队列里标 SYN_DROPPED——对只做 `EVIOCGKEY` 的用法无害。
- **桌面（登录用户）不该有键盘访问**：broker 模式桌面只有 memfd+socket；direct 模式它要直连指针节点（说明出厂镜像给用户开了指针节点），但键盘读=键盘记录。席位用户名下跑着 AI 执行器（occ executor）等程序，授予键盘节点读权限等于给 AI 会话开口子。这正是 broker 存在的理由（`db842c4` 的动机：foreground display **and pointer access** 由代理持有）。

### 1.7 测试现状

- `tests/console/test_aik_seat_display.c`（928 行）：**只测键位表装/卸**（combo_keys），方式是 `#define main seat_display_main` + `#define ioctl fake_ioctl` 把产品源直接包含进来，对假控制台跑；`relay()` 指针转发路径**没有测试**。Makefile：`user/console/session/Makefile` `test` 目标（先过 `-Werror` 编译产品，再以 `-Wno-unused-function` 编测试）。
- 预览回归已有修饰键覆盖：`tests/desktop/native/test_files_ui.py:39`（`CTRL, SHIFT = 16, 4`）、`:422-426`（Ctrl+click 多选、Shift+click 范围选），走 `frame_input.py` 的 `Desktop.report(LEFT|modifier, x, y)`。席位方案落地后这些**必须原样通过**（预览路径零改动）。
- `tests/desktop/native/test_files_ui.c`（C 单测）也直接调 `files_ui_click(..., ctrl, shift)`。**没有针对 `fb_seat_mouse` 的 C 测试**——需要新增。

---

## 2. 方案对比

| 维度 | A：代理附带修饰键快照（推荐） | B：桌面自己 `EVIOCGKEY` | C：代理把修饰键按下/抬起作为事件转发 |
|---|---|---|---|
| 正确性 | 按下瞬间快照，语义=终端报告；桌面单点锁存 | 同左（若权限解决） | 桌面要维护键盘状态机，且与 tty 键路径（combo keymap 序列、ISIG、Ctrl+C 字节）形成**双源**，两个通道到达顺序不定，对账复杂易错 |
| 竞态 | 快照与按下事件同循环同步取；键盘/指针跨设备同毫秒抖动与终端同样存在 | 同左 | 键盘 fd 与指针 fd 分开 poll，同批内顺序不定，反而**引入**新竞态 |
| 安全 | root 只读位图，跨 socket 只传 3 位；桌面零新 fd | **需要给席位用户开键盘节点读权限 = 键盘记录面**；AI 执行器同用户运行，不可接受 | 桌面仍零新 fd，但键盘事件进了桌面流，未来任何"桌面想看键盘"的需求都被诱使绕 tty |
| 协议/兼容 | 需最小握手；四个混合版本方向全部优雅退化（见 §4.4） | 协议不动，但需要出厂镜像 udev/权限改动（另一个升级面） | 需握手 + 桌面新增键盘状态机；`fb_seat` 假设单设备流，多键盘去重/粘包都要处理 |
| 性能 | 每次按下一/两次 ioctl；移动零开销 | 同左（但桌面每点击自己 ioctl） | 每个键盘事件都过流；移动时可能夹杂键盘包 |
| 改动面 | 协议头 + 代理 ~120 行 + 桌面 ~30 行 | 出厂权限 + 桌面 ~40 行（broker/direct 两路都要做） | 代理 + 桌面各 ~100 行，外加状态对账逻辑 |
| 与预览一致性 | 锁存语义可做到逐字对齐 | 同左 | 桌面语义改变（多了一种事件源），预览对齐成本高 |

**结论：A 为主方案；B 仅作记录（若未来产品层面接受席位用户入 input 组才可重议，且届时 broker 模式也不应使用它）；C 否决。**

A 还有一个变体值得一提（不推荐）：
- **A'：把修饰键伪装成注入的 `input_event`**（如 `EV_MSC` 自定义码，或合成 `EV_KEY/KEY_LEFTCTRL`）。优点是桌面不需要解包分派。缺点：`EV_MSC/MSC_SCAN` 与真实设备（无线 combo 接收器的指针节点上可能出现真实 MSC 事件）有歧义；合成 `EV_KEY` 会让桌面把"伪 Ctrl"当成键盘状态，污染未来任何键盘状态特性。**不采用**，坚持显式协议包。

---

## 3. 方案 A 详细设计

### 3.1 协议改动（`user/desktop/native/seat_display_protocol.h`）

```c
enum {
    AIK_DISPLAY_PRESENT = 1,
    AIK_DISPLAY_PRESENT_RECT = 2,
    AIK_DISPLAY_SEAT_CAPS = 3,     /* 桌面 → 代理：能力声明（新增） */
    AIK_DISPLAY_ABS_MAX = 65535,
    AIK_MOD_SHIFT = 1,             /* xterm 风格位：1=Shift 2=Alt 4=Ctrl，
                                      与键位表序列参数一致（\x1b[1;2D→2、\x1b[13;5u→5=1|4） */
    AIK_MOD_ALT = 2,
    AIK_MOD_CTRL = 4,
    AIK_MODS_MAGIC = 0x4d4b4941,   /* 'AIKM' */
};

/* 桌面 → 代理，open_broker 成功后立即发一次；老代理本就忽略未知包。 */
struct aik_display_seat_caps {
    uint8_t cmd;          /* AIK_DISPLAY_SEAT_CAPS */
    uint8_t version;      /* 1 */
    uint8_t wants;        /* bit0：指针报告附带修饰键 */
    uint8_t pad;
};

/* 代理 → 桌面，仅在握手后出现；单独一包，先于含按下/滚轮的事件批次。 */
struct aik_display_pointer_modifiers {
    uint32_t magic;       /* AIK_MODS_MAGIC */
    uint32_t modifiers;   /* AIK_MOD_* 位，未知位必须被桌面屏蔽掉 */
    uint32_t serial;      /* 每次盖章递增，诊断用 */
};                        /* 12 字节：12 % 24 != 0 且 12 % 16 != 0，
                             与 input_event 数组包在 32/64 位上都不会撞形 */
```

要点：
- hello（layout 包）**不变**，`open_broker` 的等长校验不受影响（不依赖 `MSG_TRUNC` 对超长包的返回语义）。
- 握手方向是**桌面先说话**：老代理收到 4 字节未知包，走 `relay()` 控制收包链的"既非 1 字节 PRESENT、也非 16 字节 PRESENT(_RECT)"分支被静默丢弃（`aik-seat-display.c:639-663` 的 else-if 链）——这是已验证存在的向前兼容行为。
- 修饰键包只发**新桌面**（握手过），旧桌面永远收不到新形状的包。

### 3.2 代理改动（`user/console/session/aik-seat-display.c`）

1. **开键盘**：新增
   ```c
   struct keyboard_device { int fd; };
   static size_t open_keyboards(struct pointer_device *pointers, size_t pointer_count,
                                struct keyboard_device *keys, size_t capacity);
   ```
   扫 `/dev/input/event0..255`：`EVIOCGBIT(EV_KEY)` 含 `KEY_LEFTCTRL || KEY_RIGHTCTRL` 者为键盘；若该节点同时已被 `open_pointer` 保留（无线 combo 接收器），**复用其 fd、不重复 open**（`open_pointer` 需顺手返回"该指针节点带 Ctrl 位"标记，如在 `struct pointer_device` 加 `int has_ctrl_keys;`）。键盘专属节点单独入列。任一 open/探测失败只是少一个键盘，**不致命**（与指针不同：无指针仍 rc=3）。
   在 `main()` 里 fork 之前调用（与 `open_pointer` 并排），结果传给 `relay()`。
2. **快照**：
   ```c
   static unsigned seat_modifiers_snapshot(const struct keyboard_device *keys, size_t count);
   ```
   对每个 fd：`unsigned char bits[(KEY_MAX+7)/8]; ioctl(fd, EVIOCGKEY(sizeof(bits)), bits)`，OR 出 `AIK_MOD_CTRL`（左/右 Ctrl）、`AIK_MOD_SHIFT`、`AIK_MOD_ALT`；ioctl 失败（设备拔出）→ close、从数组摘除（调用方维护计数）。0 个键盘 → 返回 0（= 现状行为）。
3. **握手解析**：`relay()` 控制 socket 收包循环里，在 `if (!active) continue;` **之前**加分支：
   `n == sizeof(struct aik_display_seat_caps) && cmd == AIK_DISPLAY_SEAT_CAPS && version >= 1 && (wants & 1)` → 置局部 `int stamp_mods = 1;`（初值 0）。其余未知包照旧忽略。
4. **盖章发送**：指针批次的过滤循环里记两个标志：批内出现 `BTN_LEFT/BTN_RIGHT` value==1（按下）→ `press_seen`；出现 `REL_WHEEL` → `wheel_seen`。发送前：
   ```c
   if (stamp_mods && (press_seen || wheel_seen)) {
       struct aik_display_pointer_modifiers mods = {
           .magic = AIK_MODS_MAGIC,
           .modifiers = seat_modifiers_snapshot(keys, key_count),
           .serial = ++mods_serial,
       };
       if (send(fd, &mods, sizeof(mods), MSG_DONTWAIT | MSG_NOSIGNAL) < 0)
           dropped = 1;   /* 桌面下一包先收 SYN_DROPPED 重置，再等的下一次按下会重新盖章 */
   }
   send(fd, output, used * sizeof(output[0]), ...);  /* 原有批次 */
   ```
   **纯移动批次不盖章**（性能与噪声控制）。`mods=0` 也要发——否则上一次的 Ctrl 位会粘到下一次无修饰点击上。
5. 快照时点：在批次组装完、send 之前同步取——按下事件与快照在同一轮循环，窗口毫秒级，与终端报告同量级。

### 3.3 桌面改动（`user/desktop/native/fb_seat.h` / `fb_seat.c`）

1. `struct fb_seat` 增一个字段：`unsigned kb_mods;`（最近一次盖章的修饰键位；`click_ctrl/click_shift` 已存在，复用）。
2. `open_broker()`（`fb_seat.c:207`）成功后发握手：
   ```c
   struct aik_display_seat_caps caps = { .cmd = AIK_DISPLAY_SEAT_CAPS, .version = 1, .wants = 1 };
   (void)send(s->mouse_fd, &caps, sizeof(caps), MSG_DONTWAIT | MSG_NOSIGNAL);
   ```
   老代理丢掉它，无副作用。direct 模式（非 broker）不发——本特性只覆盖 broker 席位。
3. `fb_seat_mouse()`（`fb_seat.c:809`）读包处（`n>0` 校验之后、`n % sizeof(input_event)` 校验**之前**）分派：
   ```c
   if ((size_t)n == sizeof(struct aik_display_pointer_modifiers)) {
       const struct aik_display_pointer_modifiers *m = (const void *)s->mouse_events;
       if (m->magic == AIK_MODS_MAGIC) {
           s->kb_mods = m->modifiers & (AIK_MOD_SHIFT | AIK_MOD_ALT | AIK_MOD_CTRL);
           return SEAT_IDLE;   /* 事件批次紧随其后，下一轮 poll 即到 */
       }
   }
   ```
4. `BTN_LEFT` 按下分支（`fb_seat.c:880` 的 `ev->value == 1 && !s->pressed`）内加锁存，逐字对齐预览（`shell.c:2394-2395`）：
   ```c
   s->click_ctrl  = (s->kb_mods & AIK_MOD_CTRL) != 0;
   s->click_shift = (s->kb_mods & AIK_MOD_SHIFT) != 0;
   ```
   右键按下不碰它们（同预览）。滚轮盖章今天只是进了 `kb_mods`，`canvas_ui_wheel` 不消费修饰键，行为不变（留给未来 Ctrl+滚轮）。
5. `shell.c` 仅需更新 `:2552` 附近那条"the seat does not tell them yet"的注释。**注意：`shell.c`、`files_ui.c` 正被另一路智能体改动，落地时只动这一行注释并与其协调，避免共享树冲突。**

### 3.4 竞态语义逐条

| 场景 | 行为 | 依据 |
|---|---|---|
| 按下 Ctrl 的瞬间点击 | 代理处理按下事件时同步 `EVIOCGKEY`；若 Ctrl-down 尚未写进 core 状态则取不到——与终端鼠标报告同毫秒级窗口，接受 | §1.5 对照 |
| 松开 Ctrl 后再点击 | 新按下重新快照，位=0；且每次按下都无条件盖章（含 0），上一次的位不会粘住 | §3.2-4 |
| Ctrl+Shift 同时按 | 位图 OR，两位同置；**范围加选**：从锚点到被点那一行的一段并入当前选择（既不替换成这一段，也不只切换单项）。2026-12-11 定，与 §5.4 第 2 条一致；现在的实现是 ctrl 分支优先、只切换单项（基线 `c0789ba` 的 `files_ui.c:629`），由 W5 改 | `files_ui.c:629`；文档评审 R09 第 6 条 |
| 按住 Ctrl 滚轮 | 滚轮批次盖章，`kb_mods` 更新但无人消费——行为不变，留作未来 | §3.3-4 |
| 拖拽中修饰键变化 | 点击判定用**按下时刻**锁存值；中途变化不影响 SEAT_CLICK/SEAT_DRAG（与预览逐字一致） | §1.5 |
| 键盘热插拔 | ioctl 失败 → 摘除该 fd；最坏一次点击修饰键缺失；全无键盘 → 恒 0（=现状） | §3.2-2 |
| VT 切走/切回、SYN_DROPPED | 桌面 reset 的 `pressed/click/mouse_report` 不含 `kb_mods`（绝对状态，保留无妨）；代理侧前台切换丢弃积压指针事件的逻辑不变 | `fb_seat.c:827`、`fb_seat_signal()` |
| 修饰键包发送失败（队列满） | 置 `dropped=1`：桌面先收 SYN_DROPPED 重置，下一次按下重新盖章——不会把旧位错配给新点击 | §3.2-4 |
| 桌面退出/重登录 | 代理每会话一份，握手状态随之重置 | §1.1 |

### 3.5 兼容矩阵

| 代理 \ 桌面 | 旧桌面 | 新桌面 |
|---|---|---|
| **旧代理** | 现状 | 桌面发握手被忽略；桌面收不到修饰键包，`kb_mods` 恒 0 → 点击不带修饰键（= 现状 "keys only"） |
| **新代理** | 老桌面不发握手 → `stamp_mods=0`，一个新包都不发 → 逐字节现状 | 全功能 |

出厂 refresh 一次换整套镜像；混合态只出现在分步升级/组件事务窗口，且全部退化为现状行为，无崩溃、无鬼输入。回退 = 回滚镜像，同样的矩阵保证回退安全。

### 3.6 安全评估

- `EVIOCGKEY` 只给"当前哪些键被按住"的**位图快照**，不产生按键事件流，读不到键入内容；代理只把 Shift/Alt/Ctrl 3 位跨 socket 传出（掩码在桌面侧再屏蔽一次）。
- 桌面进程**不新增任何 fd、不触碰任何设备节点**；`open_broker` 的 memfd/socket 校验不变。
- 代理 root 原则不变：它本来就为能力探测打开过全部 `/dev/input/event*`；持久打开键盘节点不扩大任何人的权限面。
- 未知包双向静默忽略（代理侧既有 else-if 链；桌面侧握手后才有新包），不存在"新包被旧端解释成 input_event"的路径——12 字节包大小在 32/64 位 `input_event`（16/24 字节）下都不满足 `n % sizeof == 0`，且只发给握过手的新桌面。

### 3.7 性能

- 每个含按下/滚轮的批次 1 次 `EVIOCGKEY`（每键盘一次 ioctl，微秒级）；纯移动批次零额外工作（1000 Hz 鼠标的移动流不受影响）。
- 代理 poll 集不加入键盘 fd（不读事件队列），`relay()` 的 35 ms 轮询结构与 wakeup 行为不变。
- 桌面侧每包多一次 12 字节比较，可忽略。

---

## 4. 文件清单与改动点（精确到函数）

| 文件 | 改动 |
|---|---|
| `user/desktop/native/seat_display_protocol.h` | 新增 `AIK_DISPLAY_SEAT_CAPS`、`AIK_MOD_SHIFT/ALT/CTRL`、`AIK_MODS_MAGIC`；`struct aik_display_seat_caps`、`struct aik_display_pointer_modifiers`（§3.1） |
| `user/console/session/aik-seat-display.c` | `struct pointer_device` 加 `has_ctrl_keys`；新增 `struct keyboard_device`、`open_keyboards()`、`seat_modifiers_snapshot()`；`open_pointer()` 探测时记录 Ctrl 位；`main()` fork 前开键盘并把键盘数组传入 `relay()`；`relay()` 加 `stamp_mods` 握手分支（`!active` 判定**之前**）与盖章发送（send 失败置 `dropped`） |
| `user/desktop/native/fb_seat.h` | `struct fb_seat` 加 `unsigned kb_mods;`；更新 `click_ctrl/click_shift` 的注释 |
| `user/desktop/native/fb_seat.c` | `open_broker()` 发握手；`fb_seat_mouse()` 读包处加 12 字节包分派；`BTN_LEFT` 按下分支锁存 `click_ctrl/click_shift` |
| `user/desktop/native/shell.c` | 仅 `:2552` 附近注释更新（与并行改动协调） |
| `tests/console/test_aik_seat_display.c` | 扩展（§5.1） |
| `tests/desktop/native/test_broker_modifiers.c` | 新增（§5.2） |
| `user/desktop/native/Makefile` | 新测试目标（仿 `FILES_UI_TEST` 的规则） |
| `docs/architecture/desktop/component-contract.md` | 席位代理一节补两句协议握手说明（可选） |

---

## 5. 测试方案

### 5.1 代理侧（`tests/console/test_aik_seat_display.c` 扩展）

沿用"直接包含产品源 + 改名 main/ioctl"的既有手法；`relay()` 整体仍不测（poll/waitpid 循环太重），把**新逻辑收敛成可直调的纯函数**：
- `seat_modifiers_snapshot` 经可注入的访问层（仿 `keymap_io` 模式，定义 `kb_io { int (*get_key_state)(void *ctx, unsigned char *bits, size_t size); }`）测：
  - 左 Ctrl、右 Ctrl、左/右 Shift、组合、全无 → 位正确；
  - 第 N 次 ioctl 失败 → 该键盘被摘除、其余照常、不崩溃；
  - 0 个键盘 → 0。
- `open_keyboards` 对假目录不可行（扫 `/dev/input`），把"节点是否算键盘"抽成 `keyboard_candidate(ev_bits, key_bits)` 纯函数测：纯键盘、combo 接收器（指针+键盘）、无 Ctrl 位的设备。
- 握手解析：抽 `seat_caps_request(const void *msg, ssize_t n)` → 0/1：正确 4 字节包、老形状 1/16 字节包、未知 cmd、坏版本、wants=0 → 各自结果正确（保证老包不被误判、新包不漏判）。
- 盖章判定：抽 `batch_needs_mods(output, used)`（含按下/滚轮 → 1，纯移动 → 0），含边界：BTN_RIGHT 按下、REL_WHEEL、SYN_DROPPED 首事件。
- 回归：现有键位表用例全部保持。

### 5.2 桌面侧（新增 `tests/desktop/native/test_broker_modifiers.c`）

`socketpair(SOCK_SEQPACKET)` 当 `mouse_fd`，直接驱动 `fb_seat_mouse`（无需真实 fb/tty：`fb_seat` 结构可以手工构造——若字段耦合太深，则把"读包+分派"抽成 `seat_mouse_packet(struct fb_seat*, const void*, ssize_t)` 便于测）：
- 盖章包（Ctrl）→ `BTN_LEFT` 按下/抬起 → `click_ctrl==1, click_shift==0`；
- Shift、Ctrl+Shift、无修饰（mods=0 盖章）→ 各自正确，验证 mods=0 清掉上一次的位；
- 无盖章包的旧式流 → 恒 0（老代理兼容）；
- 盖章包后紧跟 SYN_DROPPED → pressed/click 重置、`kb_mods` 保留；
- 非法 magic / 未知位（`modifiers` 带 bit7）→ 被忽略/被屏蔽；
- 12 字节包不会被 `n % sizeof(input_event)` 误判成 SEAT_ERROR（含 64 位，构建机即 64 位；32 位断言写成 `sizeof(input_event)==16 || ==24` 的静态检查）。
- Makefile 接入 console/desktop gate：`make -C user/console/session test`、桌面 native 测试目标，随 `make test` 聚合。

### 5.3 预览回归

- `tests/desktop/native/test_files_ui.py` 的 `with_modifier`（Ctrl+click `[0,1]`、Shift+click `[4,5,6]`）与 `test_pointer.py` 全量重跑，**必须零改动通过**——预览路径没有任何代码变化。

### 5.4 真机验收（由任务发起人执行）

打开 Files 窗口：
1. Ctrl+点击分散行 → 多选；再 Ctrl+点击 → 取消该项；
2. Shift+点击 → 范围选；Ctrl+Shift+点击 → 自锚点到该行的范围选；
3. 点击（无修饰）→ 单选，且不粘上一次的修饰位；快速双击（无修饰）→ 打开；Ctrl+点击后紧接同位置双击 → 不被当成双击打开；
4. 按住 Ctrl 从选中行拖拽 → 拖拽行为正常，松开判定不受拖拽中松 Ctrl 影响；
5. 按住 Ctrl 滚轮 → 滚动正常（不选不炸）；Ctrl+右键 → 上下文菜单正常；
6. Ctrl+点击进入重命名/新建对话框等（修饰位不得污染后续 UI 状态）；
7. VT 切走切回后重复 1–3；拔掉 USB 键盘后再 Ctrl+点击 → 退化为普通点击、无崩溃、日志无刷屏；
8. 兼容演练：新桌面 + 旧代理（ keys only），旧桌面 + 新代理（逐字节现状）。

---

## 6. 风险与回退

| 风险 | 缓解 |
|---|---|
| 代理把修饰键盖错（键盘探测到非键盘设备、位读反） | 位掩码双向收敛（代理只置已知位、桌面再屏蔽）；§5.1 纯函数用例；真机清单 1–3 |
| 老代理/老桌面收到新包 | 矩阵 §3.5：双向静默忽略；12 字节形状永不满足事件数组校验 |
| `MSG_TRUNC`/`SOCK_SEQPACKET` 边界语义意外 | 设计不依赖 hello 变长；新包只在握手后出现；桌面分派先于 `% sizeof` 校验 |
| 拖拽/切换时的状态粘滞 | 每次按下无条件盖章（含 0）；send 失败 → SYN_DROPPED 重置 |
| 与并行改动（shell.c ISIG、files_ui）冲突 | 本方案对这两文件的触碰只有一行注释；落地前 rebase 协调 |
| 键盘节点策略在个别镜像上收紧（root 也开不了） | 快照失败退化为 0 位 = 现状，不致命、不告警刷屏（首次 open 失败记一行 stderr，与 keymap 的做法一致） |

回退：整特性一个提交，`git revert` 即回现状；混合版本矩阵保证升级与回退途中均无崩溃。

---

## 7. 工作量估计

- 协议头 + 代理 + 桌面代码：约 0.5–1 天（含注释与既有风格对齐）。
- 代理测试扩展 + 桌面新测试：约 1 天。
- 预览回归 + 真机清单：0.5 天（真机由任务发起人执行）。

## 8. 与提交历史的衔接

- `db842c4` 建立了 broker（fd7/8、layout hello、未知包忽略行为）——握手包直接复用这条既有兼容通道。
- `24b8d7d` 建立了事件批量转发 + SYN_DROPPED 丢弃计数——盖章失败复用同一 `dropped` 机制。
- `40bb44d` 的 combo keymap 解决"键盘组合键进 tty"；本设计补上"点击修饰键进 broker"，两者互补且都只在会话生命周期内生效。
- `c0789ba` 预埋的 `click_ctrl/click_shift` 通路是本设计的落点。

## 9. 需要拍板的点

1. **修饰键位编码**：按 xterm 风格 `Shift=1, Alt=2, Ctrl=4`（推荐：与键位表序列参数 `\x1b[1;2D` 的 "2"、`\x1b[13;5u` 的 "5=1|4" 天然对齐），还是复制终端报告位 `Shift=4, Ctrl=16`？倾向前者，需确认。
2. **滚轮是否盖章**：推荐盖（未来 Ctrl+滚轮免改协议），代价是滚轮批次多一个小包；若坚持最小化，可以只盖按下。
3. **是否彻底放弃 A'（MSC/EV_KEY 注入）**：推荐放弃（歧义与状态污染），以显式协议包为准。
4. **真机验收清单**（§5.4）确认后由任务发起人执行；特别是第 8 项兼容演练需要保留一套旧二进制。
