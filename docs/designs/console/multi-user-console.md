# P2-MULTIUSER-DESIGN —— 多用户面设计与验收（2026-11-25）

> 移位与拆分说明（2026-12-13，R04-6 / 合并对照表 multi-user-console 行）：本稿自工作区 `docs/architecture/console/` 移入 `docs/designs/console/`。**现行机制部分（原 §15 两阶段控制台与席位状态，CON-11）已摘进仓内 [console-entry.md](../../architecture/console/console-entry.md)**，本稿不再携带；其余各节（§0–§14 设计与两轮回写、§16–§18 候选整盘与串口/配额策略）归历史设计。工作区原件保留原位，登记待工作区清理。
>
> 历史设计（原文声明保留）：本文记录多用户面设计，非现状。现行入口与席位行为以仓内 `console-entry.md`、`console-stability.md` 与 `factory/root/README.md` 的「控制台入口」节为准；任务状态以任务书 CON-02/03/11 为准。

## §0 目标与非目标

**目标**：第二个用户起的真实多用户——console 可选用户登录、occ 以该用户
身份跑（uid/HOME/档位全真）、每用户数据与审计隔离、身份/策略/会话三面
结构化可读（G-012/025/007）、SENSE 脱敏随多用户解冻（D-3）。

**非目标**：LDAP/域集成；图形登录器；per-user 系统服务实例（aipd/
aistreamd 维持系统级单实例）；unprivileged 沙箱（一期=诚实拒绝，二期
另案）；配额实施（G-007 只做结构化读，quota 二进制缺失=unavailable）。

## §1 正典对齐（三条硬约束）

1. **§1.1.1 权限哲学**：档位决定「要不要问」而非「能不能做」。正典
   原文「普通用户（如 **admin**）=受限环境…**root** 用户=最高权限」
   ——**正典视角 admin 本就是普通用户**。现状实现 admin≡root 全权=
   待修偏离；本设计把出厂 admin 归位为 **sudo 组普通用户（CONFIRMED
   档）**，体验变化≈零（越界写仍是弹框确认后放行——只是确认语义从
   「root 特权」变为「wheel 档」，见 §5）。
2. **J-7 拍板（A 对齐）**：特权档越界写→W2 确认→放行；受限档硬拒。
3. **D-3 捆绑**（SENSE-REDACT-DESIGN §7.5）：多用户立项轮同步
   SENSE_REDACT=soft 出厂默认+/proc/ai 文件权限 uid 隔离+aikd parquet
   存量治理三件——验收一部分，不独立排期。

## §2 身份模型（核心决定）

**console-gate 条目 ≡ OS 用户，一一对应，同一动作创建。**
`aikctl user add alice` = ①useradd 建号（uid≥1000，家目录 /home/<账号名>，示例名 alice）
②console-gate 追加一行 ③HOME 骨架（.occ/.aikernel 目录+模型配置链接）
④（可选 --wheel）入 sudo 组。**两套凭据合一**（触点地图指出的「OS
登录链与 gate 不互通」就此消灭——gate 密码=该用户唯一密码，OS 侧
passwd 同步写，ssh 侧仍密钥制不动）。

- 文件格式（`/etc/aikernel/console-gate`）：**每用户一行
  `name:$6$hash:unix_ts`**（现单行 admin=合法退化）；读写向后兼容
  （老文件首行=admin）。
- root 条目：不出厂（root 密锁+密钥制运维通道不变）；管理员可手播
  root 行=console 直登 root 的显式通道（W2 面按 PRIVILEGED）。

## §3 登录链（改动最小化）

**getty/autologin 不动**（开机仍 autologin root→.profile→aik-console），
身份切换发生在 **aik-console 内**：

```
gate（多用户：用户名框可编辑〔默认记忆上次〕+密码框）
  └─ 验证 console-gate 对应行
      └─ 目标用户≠root：exec setpriv --reuid=UID --regid=GID
            --init-groups --inh-caps=-all occ   （降权后 exec）
      └─ 目标=root：现路径不变
```

- aik-console（sh，v8→v9）：新增 gate 用户解析+setpriv 降权分支+
  日志路径按目标用户（/var/log/aik-console/USER.log，root 例外
  保持 /root/aik-console.log 兼容观察面）。
- setpriv/runuser 实测在役（142：/usr/bin/setpriv、/usr/sbin/runuser）
  ——选 setpriv（--inh-caps=-all 收紧继承能力集）。
- VGA `tty1`–`tty3` 的登录门由 `aik-console` 接管（通过后进 OCC TUI）；`tty2`
  另保留普通 `getty` 灾备路径，可用 admin 密码登录进 bash。SSH `/dev/pts/*`
  不接管，登录后是 bash 运维通道（sshd 仅密钥、`prohibit-password`）。
- **向导不变**：首启只建 admin（现 GATE_MODE_SETUP 复用，写 admin 行
  +useradd admin --wheel 归位 §1 正典）。第二用户走 aikctl/occ 工具。

## §4 gate 多条目 UI（tui_gate.c 改造）

- 表单两框：用户（可输入，预填上次成功用户〔/var/lib/aikernel/
  console-gate.last 0600〕）+密码。无条目文件=向导（现 SETUP 复用）。
- 逐用户失败计数：**计数写进该用户行尾字段**（`name:hash:ts:fails`，
  第四段可缺省=0）——冷却语义现款保留（3 错 10s），按用户独立。
- 常数时间比较/盐/写防覆写（:495-510）逻辑逐用户复用。
- `/su` 重定义（occ.c:3772-3803 现验 admin 哈希→PRIVILEGED）：
  **改为「提权到 root」=验 console-gate 的 root 行**；root 行不存在
  （出厂缺省）=人话「本机未开 root 门」（诚实拒绝）。admin 不再有
  隐式 PRIVILEGED——档位回归 policy 面。

## §5 档位映射（policy.conf 驱动，引擎已就绪）

`ai_policy_mode_for_uid`（uid0=PRIVILEGED/sudo 组=CONFIRMED/其余
RESTRICTED）**不动**。变化只在用户供给：

| 用户 | uid | 组 | 档 | 越界写体验 |
|---|---|---|---|---|
| admin（出厂） | 1000 | sudo | CONFIRMED | W2 弹框→y 放行（与现状体验等价） |
| alice（普通） | 1001 | users | RESTRICTED | 硬拒+人话指路（/su 或找管理员） |
| root（ssh/console 手播行） | 0 | - | PRIVILEGED | W2 弹框→放行 |

policy.conf 增加 per-user 覆盖段（`[user:alice] mode=confirmed`）——
G-012 结构化面的写侧入口（§9）。

## §6 每用户数据面（HOME 天然隔离+两处共享层修补）

- occ 数据全套 $HOME 派生（触点地图 §1）——uid 正确即隔离，免改。
- **模型配置共享层（新）**：查找链改为 `/etc/aikernel/models.d/*.toml`
  （系统注册表，root 管理，只读）→`~/.aikernel/model.toml`（用户覆盖
  /**key 存这**，0600）合并；OCC_MODEL_TOML 语义保留（显式指路最高）。
  出厂把现 /root/.aikernel/model.toml 的注册表部分迁 models.d/，
  /root 家留 key（正典红线：key 用户域，不迁移不共享）。
- 沙箱 deny 表扩 `/home`（sandbox.c:236 现只 /root）；/var/ai/work
  回退目录 per-user 子目录化（/var/ai/work/USER）。
- /run/aik-occ-exit 单文件→按用户分（/run/aik-occ-exit.USER；
  aik-console v9 同步读对）——修掉触点地图指出的多控制台触点。

## §7 沙箱与 sudo 策略（一期边界，诚实记录）

- sudo 组用户：沙箱走现 sudo -n 前缀路径（不变）。
- **非 sudo 组用户：bash 工具=诚实人话拒绝**（「需管理员入 sudo 组」
  ——现 :350 语义保留）；只读工具+AI 对话不受影响。
- unprivileged 沙箱（无 namespace 降级面）=二期另案（非目标重申）。
- sudoers 出厂不动（%sudo ALL 规则沿用）；G-012 只做**结构化读**
  +policy.conf 结构化写（§9）。

## §8 审计与会话

- 审计行已带 uid=/user=（ai_policy_policy.c:482-483）——免改；新增
  **聚合读**：`aikctl audit tail [--user X] [--all]`（--all=root 专，
  遍历各用户家下 /home/<账号>/.aikernel/audit.log）；B-051（同 UID 可改自己 audit）
  挂账不动。
- G-025 session.list：`aikctl session list` 读 utmp/wtmp（busybox
  last 源）→ JSON（user/tty/host/idle）。
- occ 会话隔离=per-HOME 天然；跨用户读会话=路径权限拒（红队用例）。

## §9 G-012/007 结构化工具面（aikctl 子命令族）

```
aikctl user  list|add|del|passwd        # §2 供给面（add/del=W2 级）
aikctl policy get [user|sudoers]        # 结构化读；sudoers 只读
aikctl policy set user X mode=...       # 写侧=确认+回滚（G-012 D4 面）
aikctl session list                     # G-025
aikctl quota get [user|group]           # G-007：quota 缺=unavailable 诚实
aikctl audit tail [...]                 # §8
```

occ 工具面：`user_add/del`、`policy_get/set` 包 aikctl（tools.json
W2 白名单已有 useradd 系动词——结构化包装替代裸命令建议落位）。

## §10 D-3 解冻三件（Phase C）

①出厂 `SENSE_REDACT=soft`（内核参数/环境，温和默认——uid/model_path/
家目录脱敏）；②/proc/ai* 文件权限按 uid 隔离（aikd 侧 chmod 策略）；
③aikd parquet 存量治理（H 级字段回填脱敏或隔离存储）。验收=多用户
红队：alice 侧 /sense 无 bob 身份残留。

## §11 分期与测试

**Phase A（核心闭环，一棒到两棒）**：console-gate 多行格式+gate 双框
UI+逐用户失败计数；aik-console v9（用户解析+setpriv 降权+per-user
日志/exit-marker）；aikctl user add/del/list/passwd；models.d 共享层
+查找链；deny 表+/var/ai/work per-user+/run marker per-user；出厂
admin 归位（向导+useradd --wheel）；/su 重定义。
**Phase B**：G-012 policy/sudoers 结构化+G-025 session+G-007 quota
读+aikctl audit 聚合。
**Phase C**：D-3 三件+红队面收口+出厂向导可选第二用户引导。

**测试计划**（修复必带测试）：gate 多用户 pty 套（两用户各自登录/
错误计数独立/冷却独立/老单行文件兼容）；useradd 往返（号/gate 行/
HOME 骨架/删除清净）；档位映射断言（admin=CONFIRMED/alice=
RESTRICTED/root=PRIVILEGED）；per-HOME 隔离（alice 会话读不到 bob
会话=拒）；降权链 euid 断言（occ 内 getuid 报真实用户）；models.d
合并优先级；/su 新语义；142 真机演练（双用户 console+ssh 并发+审计
各行归属）；红队（跨用户数据/audit/sense 残留）。门禁全绿口径=
occ/occ_tui 全套+run_all+红队+电池 B1-B8（多用户版断言）。

## §12 开放点（不阻塞 Phase A）

- /su 与 sudo -i 的关系（root 行手播 vs sudo 路径二选一 or 并存）。
- 会话标题打码纪律在多用户审计聚合面的延展。
- aik-console 降权后 fbterm 通道（fbterm 以 root 起？降权 occ 在
  fbterm 内的权限面——施工时勘探 fb 分支，serial/ssh 分支无此问）。
- 141/142 换装多用户版的时点（P-2 落地后随 12-05 或下轮出厂）。

## §13 完工记录（2026-11-22 全项闭环）

- **Phase A**（8c28e69，DEV-LOG（六十三））：A/B/C 三棒全并+142 真机
  验收（身份真化+红队跨用户读双拒）。
- **Phase B**（08de581，DEV-LOG（六十四））：D/E 双棒全并+142 活体
  闭环（p2probe：set→C 读取器真变档→回滚还原）。
- **Phase C**（435ad37+646fb31，DEV-LOG（六十五）（六十六））：D-3①
  SENSE_REDACT 出厂**双面**翻 soft（产生侧 aistreamd.conf+暴露侧
  model.toml 模板 [api]）；②/proc/ai uid 隔离=K 轨内核面 #82 冻结
  登记；③aikd parquet 存量治理=移交 P-1 域。红队收口=142 三面全过
  （alice 侧 /sense 明文零命中+哈希形+401；at-rest parquet off/soft
  同型对照；142 双面 soft 留态）。
- §10 验收句「alice 侧 /sense 无 bob 身份残留」**达成**；§12 开放点
  未决事项不阻塞（随 P-60 出厂/后续棒）。遗留全转 P-60（17.11 出厂
  候选：console 交互登录真机章+/var/ai 权限面+aikctl 同步 tools/ai
  副本）。

## §14 出厂集成回写（2026-11-23，17.11 台架章咬出——对本册的修正）

> §13 的「全项闭环」判早了：142 验收全是 headless（setpriv 直跑
> occ），**console 多用户登录路径在落地时是坏的**。17.11 出厂章
> （DEV-LOG（六十七））逐条咬出并修正本册未定义的交界：

1. **gate 文件权限（本册空白，§2 只定了格式）**：gate 0600 root 时
   setpriv 后的非 root occ **读不到**→读失败等同「无文件」→误入
   SETUP 向导（屏上让普通用户「设置 admin 密码」，吞后续键入）。
   17.11 修=系统组 `aik-gate`（gid 942）+gate 文件 **0640
   root:aik-gate**+`aikctl user add` 自动入组（--wheel 者
   sudo,aik-gate；组缺席只并 sudo 不炸）。**代价（已登记待裁）**：
   组内用户可离线读他人 `$6$` 哈希——硬化候选=root 侧 gate/token
   化或 setgid 代理。**根因未改**：代码仍把 EACCES 当 ENOENT；旧机
   无 aik-gate 组时回落 0600，非 root 登录仍会误入 SETUP。
2. **失败计数（§5 未覆盖）**：非 root 对 gate 文件只读，写不进
   计数。17.11 修=进程内计数，有效计数=文件与内存取大（非 root=
   per-boot 锁定；root=跨重启持久优先）。非 root 跨重启计数不持久
   已登记。
3. **fresh 用户的模型链（§6 三层链）**：新用户家层无 model.toml，
   系统层 models.d 出厂为空→全链空=load -1 硬拒（test_models_chain
   钉死契约）→occ 开框即退。17.11 修=`/etc/aikernel/models.d/
   cloud.toml` 出厂落位（系统层共享 cloud 槽；用户 key 放家层覆盖）。
   本册 §2「HOME 骨架含模型配置链接」未实现，改由系统层承担。
4. **回退工作区（C 棒部署前提）**：per-user 目录须 root 预建。
   17.11 修=aik-console v10：setpriv 前 root 建
   `/var/ai/work/<name>`（0700 属 uid:gid，幂等）——**登录时预建**
   （未登录用户无目录，诚实缺席）。
5. **双 console 并发归位**（§8 admin 归位未考虑 tty1+ttyS0 同时
   触发）：双 useradd 互踩→孤儿家目录。17.11 修=aikctl user add/
   del/passwd 经 flock 串行。
6. **出厂无 sudo/doas 二进制**（§1/§5 的「sudo 组」只是 [wheel]
   档位判定依据，非提权通道）：admin 提权实际走 /su root 门。
   是否随车 sudo=待裁（正典 G 面）。
7. **aik-reset 模板零 [models.*] 段**（非本册范围但同章咬出）：
   槽位解析先于 gate，零槽=开框前 rc=1 死循环。17.11 修=模板补
   cloud 骨架。

**仍未实证（如实）**：普通用户（非 wheel，如 alice）的 console
登录、用户名切换路径（双框 Tab/改名）、修复后的 bench 终版脚本
——均只有代码面与既有套件通过，无端到端跑数；五修均未新增回归
测试。→ P-60 余项（142 真机章）。
## §16 候选整盘首启回写（2026-11-25）

- 17.12 候选 `51f02ea` 用独立 QEMU 空盘实际安装。未预种 gate，真实首启向导写出
  唯一 admin 条目，权限为 `0640 root:aik-gate`。阶段 G 写出 admin 的认证结果后，
  阶段 S 在同次启动归位 OS admin 并启动 UID 1001 的 VGA 会话。二次开机重复登录仍为
  UID 1001，管理员章 11/11。
- 原 17.11.1 首启台架要求 root TUI 和 admin 后置归位。按现有证据，17.12 首启旧判据
  未签。root 电池 28/28、存量机 13/13。证据目录
  打版机证据目录 `k10-evidence/ops03-1712-1125-p3whON/` 的 `bench-stock`、
  `bench-v13/console-lifecycle.txt` 和三个分章日志可交叉核对。
- 142 的 CON-11 验收是候选散件，经 W-7 回滚后再次核实 17.11.1 两件哈希。17.12 的
  整盘双席位、普通用户中文输入和退出在 17.12 行按 OPS-03 保留；17.13 系列见 ENG-03，真机的现行状态记录留在工作区验收卷（`work/142/con11-142-acceptance.md`，工作区文件，不随仓分发）。

## §17 出厂串口登录策略（CON-02 e）

保留 `ttyS0` 的出厂 `agetty --autologin root`，用于拉起两阶段控制台。root 的登录
profile 在该席位立即以 `exec` 进入 `aik-console`。控制台负责首启凭据设置及后续
口令验证。认证成功后，正式会话按认证用户的系统 UID 启动。串口设备及虚拟机的
串口控制权须由部署管理员保管，尤其是首次设密前。

- 服务起动前检查 `/root/.profile`、`aik-console` 与 `occ` 就绪。profile 启动控制台失败时退出。
- 凭据读取失败时显示错误并保持锁定。空盘首启只有在凭据缺失时才走初始化。错误口令或未取得有效认证结果均不能进入会话。
- 登录门返回后，控制台根据认证结果切换用户。普通账号缺少系统 UID 时回登录门。§15.3 所述已认证 admin 的旧盘归位例外、§15.4 所述旧 OCC 单阶段兼容均按原范围登记。
- 用户执行 `/exit` 后结束当前会话，再次使用串口需要登录。操作记录用 `tty=/dev/ttyS0`、`seat=serial` 及 UID 对账。

## §18 磁盘配额默认策略（CON-02 f）

现阶段控制台和桌面出厂均保持磁盘配额默认关闭。`ca13742` 的候选内核配置具备
配额能力，但安装器将根分区创建为普通 ext4，并写入 `defaults` 挂载配置。出厂归档
没有 `quota`、`setquota`、`repquota` 等工具。控制台装机盘的 `/etc/fstab` 和 ext4
实际特性均已核对。`aikctl quota get` 保留探测接口，工具或配额挂载缺席时返回
`unavailable`，该入口的 16 条回归全部通过。磁盘可用空间现阶段仍按整卷管理。

有按用户硬限制的部署需求时，再为隔离测试盘单列启用方案。放行前要分别验新装和存量盘，
包括数据块与 inode 的限制、达限后的提示、修改限额、重启保持和备份恢复。

