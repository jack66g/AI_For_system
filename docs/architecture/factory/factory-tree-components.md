# 出厂树成分盘点（FACTORY TREE COMPONENTS）

> **任务**：ENG-05「出厂树入树」的前置勘探——权威树成分分析（发行版包 / 一方件 / 第三方件 / 残留各多少）。
> **对象**：17.12 候选出厂树（树内快照自述 `version=0.1.0-alpha.17.12-w82-20261125`）。
> **工具**：`build/factory_tree_inventory.py`（只读；`--root`、`--repo` 必填；带 `--selftest`）。
> **口径**：2026-11-25 实测。本文数字全部由该工具对出厂树跑出；逐路径明细、原始日志与核对脚本在 `<证据目录>`。
> **上位文件**：树宪章 `docs/architecture/engineering/tree-charter.md` 1.5「每个字节都有出处」；一方件清单模型 `build/FACTORY-PROVENANCE.md`；
> 第三方锁定清单 `build/THIRD-PARTY-LOCKS.md`。
>
> **路径注记（2026-11-30）**：本文对象是 17.12 候选树；文中 `w6i-tools/*` 是已归档历史脚本的引用，现役入口见 `packaging/`。

## 0. 结论

1. 普通用户可见范围内，5,689 个普通文件（375,792,089 字节）、858 个链接、8 个特殊节点**全部有归属，未知为 0**。
2. 上一棒记录的 5,723 / 1,407 在普通用户身份下复现不出来，本棒是 5,689 / 1,374。差出的 34 个文件共
   75,376,706 字节，【推断】都在 10 个仅 root 可列的目录里（依据见 §1.3），归属待主会话以 root 跑一遍同一工具补上。
3. 出厂树不是配方的产物，而是一棵累积树：它从一台开机运行过的虚机盘导出（§3），之后每一版都在它上面就地重装。
   树里因此留着开机状态（systemd 定时器戳、cron 备份、ollama 首次启动的身份密钥）。
4. 第三方件按字节占近一半（47.86%）。14 个组件没有一个有构建配方：4 个有树内的取用步骤（都是拷贝），
   6 个只有旧脚本里的一行注释，4 个什么都没有。它们的字节自 ENG-07 首批起由 `build/third_party.lock.json` 锁定。
5. 一方件里清单外的比清单内的多：出厂清单 28 件，清单外一方件 132 件（含 `desktopd` 与 3 个模型文件）。

## 1. 范围与方法

### 1.1 归因次序

工具对每个节点按下面的次序取第一个命中项（次序本身是口径的一部分）：

| 次序 | 条件 | 归入 |
|---|---|---|
| a | 路径在 `/var/lib/dpkg/` 下 | 2 / dpkg 数据库 |
| b | 命中规则表（`RULES`，每条带类别、生成者、配方 `文件:行号`、证据备注） | 规则的类别 |
| c | 路径在 `packaging/factory/factory_manifest.py` 的清单里 | 4 / manifest |
| d | 路径在仓内被 `factory/` 跟踪 | 4 / repo-overlay（逐件标 SAME 或 DRIFT） |
| e | 路径被 dpkg 的 `.list` 或 `.conffiles` 登记 | 2 / dpkg-registered（逐件标 PRISTINE 或 MODIFIED） |
| f | 内容与仓内某个被跟踪 blob 相同 | 4 / repo-content |
| g | 内容与某个包登记的文件相同（md5） | 2 / dpkg-content-copy |
| h | 都不是 | 7 / unknown |

d 排在 e 之前是有意的：发行版的 conffile 被项目改写后在 `factory/` 下跟踪，它是项目的副本，不是原样的包文件
（标 `DPKG-CONFFILE`）。这样的件有 3 个：`/etc/nftables.conf`、`/etc/systemd/journald.conf`、
`/etc/systemd/timesyncd.conf`。

内容比对的证据下限是 16 字节。更小的文件只有在「同目录的邻居已被内容证实、仓内同目录下有同名同字节的文件」
时才算仓内内容（标 `TINY-NEIGHBOUR`），否则留在第 7 类。

### 1.2 七个类别

> B6（2026-12-01）已把冻结内核升到 6.18.66（15 ko + 13 元数据，无 io sample）。
> 本节 §2 的 #82/29 件/8,701,611B 为 B6 前清点口径；§5.1 已按新树更新，完整重盘
> 待 ENG-05/07。

| 类 | 名称 | 含义 |
|---|---|---|
| 1 | 冻结内核 #82 的件（B6 前） | `/usr/lib/modules/` 下的模块树（`/boot` 为空，没有固件目录） |
| 2 | 发行版基座 | dpkg 登记的包文件、dpkg 数据库、维护脚本生成的件 |
| 3 | 预编译第三方件 | ollama、ICU 等运行库、Python 运行时、busybox、fbterm、字体、rime 数据等 |
| 4 | 出厂一方件 | 清单内 28 件与清单外的项目自有件 |
| 5 | 构建过程生成件 | 运行时状态、缓存、备份、设备节点 |
| 6 | 疑似残留 | 不该出厂的；每条规则都写明证据 |
| 7 | 仍未知 | 证据不足 |

「未归因」不能直接算残留。归入第 6 类的 5 个文件各有一条规则写明证据（§5.6）；归不进去的留第 7 类。

### 1.3 可见性与对账

本棒以普通用户读树。`find` 与工具两种数法一致：普通文件 5,689、链接 858、特殊节点 8（都是字符设备）、
目录 919（含根）。其中 **10 个目录仅 root 可列**，另有 16 个普通文件看得见但读不了内容（合计 17,105 字节）。

| 仅 root 可列的目录 | 权限 / 属主 | 预计内容所属 |
|---|---|---|
| `/root` | 0700 root | 一方配置（`（已退役入宿主档案）:72-74`、`:120-141`、`:334-375`，`packaging/factory/refresh.py:190-212`）与 `factory/root/.fbtermrc`，4 与 7 |
| `/etc/ssl/private` | 0700 root | 证书包的私有目录，2 |
| `/var/cache/ldconfig` | 0700 root | ldconfig 辅助缓存，2 |
| `/lost+found` | 0700 root | 文件系统自建，5 |
| `/var/cache/apt/archives/partial` | 0700 systemd-network | apt 状态，5 |
| `/var/cache/private`、`/var/lib/private` | 0700 root | systemd 运行时私有目录，5 |
| `/var/lib/aikdesktop` | 0700 aikdesk | desktopd 的状态目录（`build/w76b_install_desktop.py:172-175`）；**含该 Web 桌面独立的 `chats/` 与 `$HOME/.aikernel/model.toml`，与 root 的 `/root/.aikernel/model.toml` 不是同一份**，5 |
| `/var/lib/apt/lists/partial` | 0700 systemd-network | apt 状态，5 |
| `/var/log/aik-console` | 0750 root | aik-console 日志目录（`packaging/factory/refresh.py:157`），5 |

与上一棒记录的对账（上一棒的表在 `<上一棒证据目录>/component-inventory.tsv`）：

| 口径 | 上一棒记录 | 本棒（普通用户） | 差 |
|---|---:|---:|---:|
| 普通文件 | 5,723 | 5,689 | 34 |
| 普通文件逻辑字节 | 451,168,795 | 375,792,089 | 75,376,706 |
| 链接 | 858 | 858 | 0 |
| 特殊节点 | 8 | 8 | 0 |
| 未归因普通文件 | 1,407 | 1,374 | 33 |
| 未归因字节 | 181,281,118 | 105,904,566 | 75,376,552 |
| `factory/` 覆盖路径的文件 | 43 | 42 | 1 |

判定差异来源的证据：

- 上一棒的 `inventory.py` **原样重跑**，得到的正是本棒的数字（5,689 / 1,374）。按它的分类口径重切，
  每一类的字节数都与它的重跑结果相同；本棒的工具与 `find` 的节点计数也一致。
- 出厂树在上一棒盘点之后没有变过：11-25 19:20 之后没有任何目录 mtime 变化、没有任何节点 ctime 变化、
  没有任何普通文件 mtime 变化（三项计数都是 0）。
- 那 10 个目录的 mtime 与 ctime 都早于上一棒的盘点时刻，也就是当时它们同样只有 root 能读。
- 差值的分布与这 10 个目录吻合：未归因节点里 `/var/lib` 少 26 个、`/var/cache` 少 1 个、其余 6 个在
  十五名开外的目录；覆盖路径少的 1 件是 `factory/root/.fbtermrc`（154 字节，在 `/root` 下）。

【推断】上一棒的数字是带 root 视角读出来的，与「上一棒用普通用户读到 5,723」的说法不符。
本棒没有 sudo，无法直接证实这一点。主会话以 root 跑同一工具即可定案（§7）。

上一棒脚本的另一个副作用：它 import 清单模块时没有关掉字节码落盘，对着哪个检出跑，就在哪个检出的
`build/__pycache__/` 里留下 `.pyc`。本棒的脚本关掉了这一点，自检里有对应的断言。

## 2. 汇总

### 2.1 全树（普通用户可见范围）

| 类 | 名称 | 普通文件 | 字节 | 占字节 | 链接 | 特殊节点 | 仅 root 可列目录 |
|---|---|---:|---:|---:|---:|---:|---:|
| 1 | 冻结内核 #82（B6 前） | 29 | 8,701,611 | 2.32% | 0 | 0 | 0 |
| 2 | 发行版基座 | 4,247 | 145,097,304 | 38.61% | 711 | 0 | 2 |
| 3 | 预编译第三方件 | 1,203 | 179,854,477 | 47.86% | 135 | 0 | 0 |
| 4 | 出厂一方件 | 160 | 36,082,428 | 9.60% | 12 | 0 | 0 |
| 5 | 构建过程生成件 | 45 | 6,053,869 | 1.61% | 0 | 8 | 7 |
| 6 | 疑似残留 | 5 | 2,400 | 0.00% | 0 | 0 | 0 |
| 7 | 仍未知 | 0 | 0 | 0.00% | 0 | 0 | 1 |
| 合计 | | 5,689 | 375,792,089 | 100% | 858 | 8 | 10 |

四类各多少（判据要求的口径）：

| 四类 | 普通文件 | 字节 | 占字节 | 链接 | 其中 |
|---|---:|---:|---:|---:|---|
| 发行版包 | 4,247 | 145,097,304 | 38.61% | 711 | dpkg 登记 3,405 件 / 129,705,061；dpkg 数据库 774 件 / 3,446,215；维护脚本生成 68 件 / 11,946,028 |
| 一方件 | 160 | 36,082,428 | 9.60% | 12 | 清单内 28 件 / 16,117,686；清单外 132 件 / 19,964,742 |
| 第三方件 | 1,203 | 179,854,477 | 47.86% | 135 | 14 个组件，见 §5.3 |
| 残留 | 5 | 2,400 | 0.00% | 0 | 见 §5.6 |

另有两项不计入四类：冻结内核模块树 29 件 / 8,701,611 字节（B6 前口径；B6 后见 §5.1）（它是项目自己的内核产物，但单独成类）；
构建过程生成件 45 件 / 6,053,869 字节加 8 个设备节点（是过程状态，不是成分）。

### 2.2 原未归因的节点按七类落位

上一棒口径下的「未归因」集合，在本棒可见范围内是 1,374 个普通文件、485 个链接、8 个特殊节点，全部落位：

| 类 | 普通文件 | 字节 | 链接 | 特殊节点 |
|---|---:|---:|---:|---:|
| 1 冻结内核 #82（B6 前） | 29 | 8,701,611 | 0 | 0 |
| 2 发行版基座（维护脚本生成） | 68 | 11,946,028 | 360 | 0 |
| 3 预编译第三方件 | 1,139 | 60,800,767 | 113 | 0 |
| 4 出厂一方件 | 88 | 18,399,891 | 12 | 0 |
| 5 构建过程生成件 | 45 | 6,053,869 | 0 | 8 |
| 6 疑似残留 | 5 | 2,400 | 0 | 0 |
| 7 仍未知 | 0 | 0 | 0 | 0 |
| 合计 | 1,374 | 105,904,566 | 485 | 8 |

另有 33 个未归因普通文件（75,376,552 字节）在仅 root 可列的目录里，类别未知。

## 3. 时间线：这棵树是怎么来的

来自节点时间戳与配方的只读证据（时间按打版机本地时间）：

- 2026-09-28 18:13 至 18:14：debootstrap 建基座。根下的别名链接、账号库、PAM 配置的时间戳都落在这一两分钟里。
- 09-28 至 10-02：**镜像被开机运行过**。只有运行中的 systemd 与 cron 才会写的文件都在树里：
  定时器戳（`stamp-e2scrub_all`、`stamp-fstrim` 为 09-28，`stamp-motd-news` 为 09-30，`stamp-apt-daily` 为 10-01）、
  消息目录数据库（10-02）、cron 写的 `/var/backups/*`（10-01）。
- 树的来历有配方为证：旧世代的 `w6i-tools/export-rootfs.sh:17-24` 是把挂载起来的虚机 raw 盘 `rsync` 成暂存树，
  `:30-46` 是随后的「出厂化处理」（删 SSH 主机密钥、清空 machine-id 与随机种子、清 `/var/log`、`/tmp`、`/run`）。
  树里「没有主机密钥、日志为空、machine-id 为空、却留着开机状态」的组合与此吻合。
  `w6i-tools/build-iso.sh:10-17` 把这棵树定为唯一权威树。
- 此后各波次往树里增量添件，例如 G 波带入模块树（`w6i-tools/build-iso.sh:80-85`），`auto-fbterm.sh`
  被改名退役（`（已退役入宿主档案）:164-169`）。各件的进厂日期本棒没有逐一取证。
- 之后每一版都用当版的刷新脚本在树上就地重装。现役的是 `packaging/factory/refresh.py`，
  它的卫生前置门（`:108-116`）只断言几处残留不在，不做清理；打 ISO 脚本同样只断言不清理。

这次历史盘点时，完整出厂树依赖累积树与各世代的刷新脚本。旧配方描述早期形态，例如用 apt 装
python3，而盘点时的树里 python3 不在 dpkg 库里。`/etc/apt/sources.list`、`/etc/environment`、
`aiuser` 账号的生成步骤也未从旧配方查到。2026-12-03 的发行版空树回放见 §5.2，完整出厂树的
配方与逐路径对账见 §8 的缺口。

## 4. 完整性指标

工具在归因之外逐件核了几项，都是实测：

| 指标 | 结果 |
|---|---|
| dpkg 登记的普通文件 3,405 件 | 与包记录的 md5 一致（PRISTINE）3,299；没有 md5 记录 106，全部是 conffile；被改写（MODIFIED）**0** |
| `factory/` 跟踪的 97 个路径 | 可见 93：同字节 36（含 3 个覆盖到 conffile 的件）、漂移 8、清单收走 10、按规则归第三方的 39；树里缺失 4 |
| 漂移的 8 件 | `etc/aikernel/sme-seed.jsonl`、`etc/aikernel/tools.json`、`etc/motd`、`usr/local/share/aikernel/` 下 5 件（合计 1,534,621 字节）。与任务书「已漂移 8 个」一致 |
| 树里缺失的 4 件 | `factory/README.md`（仓内文档，本就不装）、`factory/etc/aikernel/models.allow`、`factory/etc/apt/apt.conf.d/20auto-upgrades`、`factory/root/.fbtermrc`（在 `/root` 下，是否在位未知） |
| dpkg 登记路径 6,476 个 | 树内缺失 1,984：man 页 1,961（`packaging/factory/refresh.py:396-397` 明确断言 man 页已删）、libstdc++ 的 Python 辅助文件等 22、`/var/log/apt` 1 |
| 悬垂链接 | 79。指向已删除文件的 73：coreutils 各语言 `LC_TIME` 的 43、`/etc/alternatives/` 下的 26、`/usr/share/doc/openssl/changelog.gz`、`/etc/localtime`、`/etc/modules-load.d/modules.conf`、`sitecustomize.py` 各 1。指向 procfs 或 `/run` 的 6（未运行的树里属正常） |
| 规则与 dpkg 登记件重叠 | 0 |
| SSH 主机密钥 | 树内没有（`/etc/ssh` 只有配置文件）。`w6i-tools/export-rootfs.sh:36` 导出时会删 |

## 5. 逐类明细

每一类回答两个问题：**树内有没有能重建它的配方**（给 `文件:行号`），还是**只能靠锁定制品**。

### 5.1 第 1 类：冻结内核 6.18.66（B6 后）

- 内容：`/usr/lib/modules/6.18.66/` 下 15 个 `.ko`（11 个 netfilter、`x86_pkg_temp_thermal`、`softdog` 等）
  加 13 个索引与清单文件。`/boot` 是空目录，没有 `/usr/lib/firmware`。
- 证据：15 个 `.ko` 的 vermagic 都是 `6.18.66 SMP preempt mod_unload`；树内快照记着内核
  `6.18.66` 与 `softdog.ko` 的 md5。`.ko` 没有 srcversion，仅凭树内证据无法证明它们与 6.18.66 的 bzImage 同树。
- 配方：**只有 `softdog.ko` 有**（`packaging/factory/refresh.py:241-278`，源在仓外的内核树）。其余 14 个 `.ko`
  既没有配方也没有哈希锁定。仓内 `.config` 覆盖 netfilter 等模块，但 `xt_mark.ko` 与
  `.config:1323`（`CONFIG_NETFILTER_XT_TARGET_MARK` not set）矛盾。
- 结论：只能靠锁定制品，而现有锁定只覆盖 `softdog.ko` 一件的 md5（`packaging/iso/build.sh:110`）。重建内核属 ENG-09。

### 5.2 第 2 类：发行版基座

dpkg 状态库里有 154 个包，154 份 `.list`，154 份 `.md5sums`（4,891 条）。三部分：

**(a) dpkg 登记的包文件**（3,405 件 / 129,705,061 字节 / 351 链接）。来源证据是路径登记加 md5 记录，全部原样。

2026-12-03，ENG-05 从权威出厂树只读导出[发行版底座包清单](../../../build/distro-base.lock.tsv)。
`LC_ALL=C dpkg-query --admindir <出厂树>/var/lib/dpkg` 查询包状态、名称、架构和版本，
筛选 `installed`，按 `package`、`architecture`、`version` 三列依次排序。TSV 含 154 项，
架构为 `all` 和 `amd64`。独立解析同一棵树的 `var/lib/dpkg/status`，逐项结果一致。

```sh
: "${factory_seed:?set factory_seed to the path of the factory tree}"
export LC_ALL=C
{
    printf 'package\tarchitecture\tversion\n'
    dpkg-query --admindir="$factory_seed/var/lib/dpkg" \
        --showformat='${db:Status-Status}\t${Package}\t${Architecture}\t${Version}\n' -W |
        awk -F '\t' '$1 == "installed" && NF == 4 {printf "%s\t%s\t%s\n", $2, $3, $4}' |
        sort
} > distro-base.lock.tsv
```

同日按 Ubuntu 官方签名索引补齐[包体锁](../../../build/distro-base.artifacts.tsv)。
从 `archive.ubuntu.com` 的 `jammy/main` 取得 140 个包，从 `snapshot.ubuntu.com`
的 `jammy-updates` 快照 `20260915T120000Z` 和 `20261103T160000Z` 各取得 7 个包。
合计 154 个精确版本的 `.deb`，包体共 42,611,692 字节。
核对顺序为 Ubuntu `InRelease` 签名、`Packages.xz` 的 SHA-256、索引中对应
`.deb` 的大小与 SHA-256，再读取 `.deb` 控制字段核对包名、架构和版本。

L1 在私有挂载、网络与 PID 命名空间中，从本地 `file:` 仓库通过 `debootstrap`
离线回放。空树安装并配置的 154 项与包身份锁逐项一致，`dpkg --audit` 无输出。
使用方法见 [BUILD.md 的离线重建小节](../../../BUILD.md#发行版基座离线重建eng-05)。

按 `.md5sums` 列出的 4,891 个路径逐文件比对 SHA-256，3,299 个与出厂树一致，
1,592 个在出厂树缺席。其中 man 页 1,582 个，其余为 apport 5 个、GCC 4 个、
GDB 1 个。另核对 109 个 conffile，104 个一致、5 个有差异。该对账覆盖发行版
包登记文件与 conffile，完整出厂树的差异归因见 §8 的待办。

权威树复核确认 `usr/share/man`、`usr/share/apport`、`usr/share/gcc` 和
`usr/share/gdb` 均整棵缺席。`--factory-profile` 将这四棵目录从重建输出树移除。
`man` 有刷新和 ISO 打包的 C-P2c 双门，另外三棵按本次对账结果重放缺席状态。
该 profile 应用仓内 `factory/etc/nftables.conf`、`factory/etc/systemd/journald.conf`
和 `factory/etc/systemd/timesyncd.conf`，并按历史设置补上
`RuntimeWatchdogSec=15s` 与 `RebootWatchdogSec=10min`。纯基座重建保持默认。

可选 `--resolver-conf` 从外部文件 `[Resolve]` 段只读 `DNS` 和 `FallbackDNS`，
地址只进入输出树。省略该参数则沿用发行版默认值。配置与操作见
[BUILD.md](../../../BUILD.md#可选出厂基座-profile)。

**(b) dpkg 数据库**（774 件 / 3,446,215 字节）。随 (a) 产生。

**(c) 维护脚本生成的件**（68 件 / 11,946,028 字节 / 360 链接）。逐个生成者都在树内的维护脚本里找到了出处：

| 子类 | 件 | 字节 | 链接 | 生成者与树内证据 |
|---|---:|---:|---:|---|
| systemd-hwdb | 1 | 11,124,860 | 0 | `udev.postinst:44` 调 `systemd-hwdb update` |
| update-ca-certificates | 2 | 200,982 | 254 | `ca-certificates.postinst:142`、`:64` 调 `sbin/update-ca-certificates` |
| debconf | 3 | 586,077 | 0 | debconf 数据库，包配置时写 |
| pam-auth-update | 11 | 7,244 | 0 | `/etc/pam.d/common-*`（`sbin/pam-auth-update:3`）与 `/var/lib/pam/*`（`:41`） |
| account-db | 15 | 7,186 | 0 | `/etc/passwd`、`group`、`shadow` 及其备份；`login.postinst:14`、`libpam-modules.postinst:8` |
| postinst-skeleton | 4 | 4,195 | 0 | `/etc/nsswitch.conf`（`libc-bin.postinst:43`）、`/etc/networks` 与 `/etc/profile`（`base-files.postinst:53`、`:52`）、`/etc/adduser.conf`（`adduser.postinst:5`）。4 件都与包内骨架同字节 |
| postinst-template | 2 | 1,122 | 0 | `/etc/hosts.allow`、`hosts.deny`：`libwrap0.postinst:3` 起用内嵌文本写出 |
| ucf | 3 | 3,469 | 0 | `sbin/ucf:169` |
| ldconfig | 1 | 8,861 | 0 | `/etc/ld.so.cache`：`libc-bin.postinst:53`；每次刷新由 `packaging/factory/refresh.py:233` 重生成 |
| deb-systemd-helper | 22 | 738 | 0 | `usr/bin/deb-systemd-helper:94` |
| apt-sources | 1 | 303 | 0 | `/etc/apt/sources.list`：基座搭建步骤写的，指向一个公网镜像站 |
| install-info | 1 | 771 | 0 | `/usr/share/info/dir`：`base-files.postinst:94` |
| useradd-skel | 1 | 220 | 0 | `/home/aiuser/.bash_logout`：与 `/etc/skel` 同字节 |
| update-shells | 1 | 0 | 0 | `/var/lib/shells.state`：`sbin/update-shells:8` |
| update-alternatives | 0 | 0 | 62 | `/etc/alternatives/` 下的链接与指向它的链接 |
| systemd-enabled、systemd-alias | 0 | 0 | 21 | `/etc/systemd/system/` 下发行版单元的启用与别名链接。2026-11-25 盘点曾将 `systemd-resolved` 的目标单元判作未安装，现时复核见表下 |
| update-rc.d | 0 | 0 | 12 | `/etc/rc[0-6S].d/` |
| fd-links、merged-usr-link、base-link、dpkg-config | 0 | 0 | 11 | `/dev/fd` 等、`/lib32`、`/libx32`、`/etc/localtime`、`/etc/mtab`、`/usr/local/man`、`/var/spool/mail`、`/etc/dpkg/` |

- 2026-12-03 复核权威树，`usr/lib/systemd/systemd-resolved`、
  `usr/lib/systemd/system/systemd-resolved.service` 和 `etc/systemd/system/multi-user.target.wants/`
  下的同名服务链接均存在。dpkg 将程序与单元登记在 `systemd` 包下。此次只核对文件与
  链接，服务运行状态未验证。
- 2026-12-03 首轮只读抽查重建样本和权威树。两边均存在的 16 个普通文件中，hwdb、CA
  bundle、PAM common、postinst 骨架等 15 个文件的 SHA-256 一致，`ld.so.cache` 有差异。
  CA 链接 254/254 一致，alternatives 链接 44/44 一致。一轮重建中的 4 个
  `multi-user.target.wants` 链接都与权威树一致，权威树另有 11 个链接。抽查范围未读取
  构建机器生成的账户或凭据数据。
- 配方：**没有逐件配方，也不需要**。它们是 `（已退役入宿主档案）:38`（debootstrap）与 `:54-56`（apt 安装）
  触发的维护脚本的副产物，从零建基座时会自动重新出现。
- 账号库里混着项目加的账号：`aiuser`（uid 1000）、`ollama`（999，`（已退役入宿主档案）:325`）、
  `aikdesk`（998，`build/w76b_install_desktop.py:76-98`）、组 `aik-gate`（gid 942，`packaging/factory/refresh.py:165-171`）。
  `aiuser` 的创建步骤不在仓内，去留仍待用户一句话（ENG-01）。
- 16 个读不了内容的文件里有 10 个属于这一类（`shadow` 系 4 件、`opasswd`、`.pwd.lock`、debconf 的 passwords.dat、
  dpkg 的 3 个锁文件）。**root 密码是否锁定无法核实**。

### 5.3 第 3 类：预编译第三方件（14 个组件）

| 组件 | 件 | 字节 | 链接 | 版本与证据 | 来源 | 树内取用步骤 | 随附许可文本 |
|---|---:|---:|---:|---|---|---|---|
| ollama | 36 | 59,878,690 | 11 | 0.34.4 | 官方 Linux amd64 发布包与权威树逐件一致 | [运行件装配](../../../BUILD.md#ollama-运行件装配) | 有 11 份依赖的许可和声明 |
| aik-ime 运行库 | 9 | 36,816,488 | 8 | ICU 70、boost regex 1.74、leveldb、marisa、opencc、snappy、yaml-cpp | 构建宿主的系统库 | `build/p55_factory_stage.sh:38-43` | 未见 |
| Python 运行时 | 1,104 | 26,207,278 | 3 | 二进制串 `3.10.12`、`[GCC 11.4.0]` | Ubuntu 22.04 的 python3.10 包，**不在 dpkg 库** | 无。仓内只有性能台架的注入命令 `AIKernel/test/perf/k9_perf.py:51-53`，注释写明「不动 factory 装机面」 | 有：`/usr/lib/python3.10/LICENSE.txt` 随标准库出厂 |
| rime 数据 | 18 | 20,165,260 | 0 | luna-pinyin、essay 与预编译字典 | 仓外目录 | `build/p55_factory_stage.sh:46-48` | 只有来源说明 `SOURCE-NOTES.txt` |
| Noto Sans Mono CJK SC | 1 | 16,393,784 | 0 | 2.004，上游文件与权威树及正式双版一致 | Noto Sans CJK 固定标签 Sans2.004 | [离线装配](../../../BUILD.md#默认等宽中文字体装配) | 许可证全文已从上游取证 |
| qemu-user-static | 2 | 10,020,416 | 0 | 6.2.0（包 1:6.2+dfsg-2ubuntu6.31），正式 v5 双版和权威树均与签名包档内容一致 | Ubuntu Jammy Updates 签名索引 | [离线装配](../../../BUILD.md#出厂一方件与共享运行时回放) | 未见 |
| 文泉驿微米黑 | 6 | 5,237,421 | 1 | 0.2.0-beta-3.1，权威树及正式 v5 双版与包档一致 | Ubuntu Jammy Universe 签名索引 | [离线装配](../../../BUILD.md#出厂一方件与共享运行时回放) | 有 |
| busybox | 1 | 2,193,272 | 109 | BusyBox 1.30.1（包 1:1.30.1-7ubuntu3.1），二进制与正式双版、权威树和仓内锚一致 | Ubuntu Jammy Updates 签名索引 | [离线装配](../../../BUILD.md#出厂一方件与共享运行时回放) | 未见 |
| smartmontools | 2 | 1,073,738 | 0 | 7.2（包 7.2-1ubuntu0.1），程序和硬盘数据库与正式 v5 双版、权威树一致 | Ubuntu Jammy Updates 签名索引 | [离线装配](../../../BUILD.md#出厂一方件与共享运行时回放) | 未见 |
| libfreetype6 | 4 | 844,497 | 1 | changelog `2.11.1+dfsg-1ubuntu0.3` | 同文泉驿 | 同文泉驿 | 有 |
| libpng16-16 | 8 | 329,601 | 1 | changelog `1.6.37-3ubuntu0.6` | 同上 | 同上 | 有 |
| libfontconfig1 | 3 | 301,150 | 1 | changelog `2.13.1-4.2ubuntu5` | 同上 | 同上 | 有 |
| libx86-1 | 3 | 261,205 | 0 | changelog `1.1+ds1-12` | 同上 | 同上 | 有 |
| fbterm | 6 | 131,677 | 0 | 二进制串 `FbTerm version 1.7`，changelog `fbterm 1.7-5` | 同上 | 同上 | 有 |

- 配方：**没有一个是构建配方**。4 个组件有树内的取用步骤，都是从别处拷贝（`build/w17e_factory_refresh.py:70-79`、
  `build/p55_factory_stage.sh:38-48`、`（已退役入宿主档案）:303`）；6 个只有旧脚本里的一行注释
  （`w6i-tools/build-iso.sh:47-49`）；Python 运行时、Noto 字体、busybox、smartmontools 4 个什么都没有。
- 锁定：14 个组件由 `build/third_party.lock.json` 锁定，共 1,203 个文件与 135 个链接；对出厂树
  `build/third_party_lock.py --check` 的结果是 CLEAN（`build/THIRD-PARTY-LOCKS.md`）。
  其中 fbterm、文泉驿、Python 运行时、qemu、fbterm 的 4 个依赖库、smartmontools 都不在 dpkg 库里，
  树内无从校验它们是不是发行版的原件。本棒做过一次性的交叉核对
  （与构建宿主已装包的 md5 记录比对，结果在 `<证据目录>`）：Python 运行时 578 个非 `.pyc` 文件全部命中，
  qemu 两件命中，aik-ime 的 9 个运行库全部命中，
  `libfreetype` 与 `libpng` 的库本体**没有**命中宿主的当前版本，树里是各旧一个安全修订的版本。
- Python 运行时供 `aikctl` 和两个桌面组件工具使用，控制台与桌面均随附。1,104 件里 526 件是字节码缓存，
  其余是解释器、46 个扩展模块和标准库。12-04 已按[签名包档配方](../../../BUILD.md#出厂一方件与共享运行时回放)
  重现 1,104 件和 3 条链接，并与正式 v5 两版逐件对账。它的出厂文件仍无 dpkg 登记。
- `/usr/local/bin/aik-ime` 是一方件（清单内），但静态链接了 librime 1.11.2；清单内其余 ELF 也静态链接了
  vendored 的 mbedTLS。这些是「一方件里的第三方成分」，在锁定清单里单独登记。

### 5.4 第 4 类：出厂一方件（160 件，36,082,428 字节，12 链接）

| 子类 | 件 | 字节 | 来源证据 | 配方 |
|---|---:|---:|---|---|
| manifest（清单内） | 28 | 16,117,686 | `packaging/factory/factory_manifest.py` | 清单模块，26 件从仓装、2 件 NO_RECIPE |
| repo-content：桌面包 | 67 | 17,657,526 | 与仓内 `desktop/` 下同路径文件逐字节相同 | `build/w76b_install_desktop.py:163`（copytree） |
| repo-content：`t9d_factory_gate.sh` | 1 | 4,927 | 与 `user/ai-runtime/occ/tests/t9d_factory_gate.sh` 逐字节相同 | 无在树安装器；不在清单内 |
| repo-overlay（`factory/` 覆盖） | 44 | 1,564,851 | 36 件与仓内 blob 同字节、8 件漂移 | 各刷新步骤的 `install_file`；无逐件声明 |
| desktopd | 1 | 695,120 | 清单外 | `user/desktop/web-demo/Makefile:59-60`，`build/w76b_install_desktop.py:163`；不在 `make world` 的 17 件里 |
| refresh-metadata | 3 | 22,576 | `FACTORY-MANIFEST.txt`、`ISO-SNAPSHOT-W82.txt`、`ISO-SNAPSHOT-K17.txt` | `packaging/factory/refresh.py:469-505` |
| sme-config | 1 | 12,059 | `/opt/sme/data/sme.config.json`，内容读不了 | `（已退役入宿主档案）:219-223`（源在仓外） |
| base-recipe-output | 5 | 348 | `/etc/hostname`、`hosts`、`fstab`、两个 autologin drop-in | `（已退役入宿主档案）:88`、`:89-93`、`:96`、`:101-110`；`fstab` 比配方多一行 swap |
| model-blob | 3 | 1,816 | `/etc/ai/*.bin`，`AIKWMDL1` 容器格式 | 无。内核默认模型目录是 `/etc/ai/`（`AIKernel/core/ai_startup.c:45`），生成器不在仓内 |
| config-no-source | 3 | 222 | `/etc/environment`（带 `AIKERNEL_*` 两行）、`/etc/sysctl.d/99-aikernel.conf`、`/etc/modules-load.d/aik-softdog.conf` | 无 |
| user-config、user-dotfile | 3 | 930 | `/home/aiuser/.aikernel/provider.toml`（无凭据，只有供应方元数据）、`.profile`、`.bashrc` | 模板见 `（已退役入宿主档案）:360-374`；`.profile`、`.bashrc` 与发行版骨架不同，源不在仓内 |
| doc-no-source | 1 | 4,367 | `/usr/local/share/doc/aik-tls-gateway/README.md` | 无。unit 文件指向它，内容与仓内任何文件都不同 |
| systemd-enabled | 0 | 0 | 12 个一方单元的启用链接 | 桌面的见 `build/w76b_install_desktop.py:177-184`，其余不在仓内 |

- 配方：**清单内 28 件与桌面包有**。清单外 132 件分三档：10 件能指到 `文件:行号`（`desktopd`、3 件刷新元数据、
  SME 配置、5 件基座配方输出）；112 件以仓内 blob 为源（68 件按内容相同、44 件按 `factory/` 跟踪路径）；
  其余 10 件没有源（3 个模型文件、3 个配置、aiuser 的 3 个文件、1 份 README），另有 12 个启用链接。
- 桌面包里的图标是第三方素材：`static/icons/apps/` 下 44 个文件与构建宿主 `yaru-theme-icon` 等主题包的文件
  逐字节相同（580,465 字节）；4 张壁纸（7,072,912 字节）与 7 个生成图标（9,877,819 字节）的出处没有查到。
  它们按「仓内跟踪」归一方件，署名与许可是另一回事，记在 §6。

### 5.5 第 5 类：构建过程生成件（45 件，6,053,869 字节，8 个设备节点）

| 子类 | 件 | 字节 | 内容 | 配方 |
|---|---:|---:|---|---|
| apt-state | 11 | 5,117,264 | 两个二进制缓存（4,203,503）、5 个下载的索引、`extended_states`、锁文件 | 无；`apt-get update` 的副产物 |
| tool-backup | 17 | 589,534 | debconf 数据库的 `-old` 两件、ucf 状态文件的轮转副本 15 件 | 无；工具自动备份 |
| dpkg-apt-backup | 7 | 196,976 | `/var/backups/` 下的 `dpkg.status.0` 等 | 无；镜像运行期间每日任务所写。旧脚本 `w6i-tools/build-iso.sh:121-123` 会清 `/var/log`、`/tmp`、`/run`，不清这里 |
| systemd-runtime | 6 | 148,279 | 消息目录数据库、5 个定时器戳 | 无；开机所留 |
| ollama-runtime | 1 | 1,816 | 推荐模型缓存 | 无；ollama 首次启动所写 |
| machine-identity | 3 | 0 | `machine-id` 两件与 `random-seed`，都是空文件 | 清空的步骤在旧脚本里：`w6i-tools/build-iso.sh:119-120`、`w6i-tools/export-rootfs.sh:39-42` |
| device-node | 0 | 0 | `/dev/` 下 8 个静态设备节点 | debootstrap |
| 各类仅 root 可列的目录 | 0 | 0 | 7 个，见 §1.3 | 见 §1.3 |

- 配方：都不需要重建，**应当在打 ISO 前清掉**，而不是当成分。清空的 machine-id 是有意为之，属例外。

### 5.6 第 6 类：疑似残留（5 件，2,400 字节）

| 路径 | 字节 | 证据 |
|---|---:|---|
| `/etc/profile.d/auto-fbterm.sh.superseded17` | 776 | 配方自己把它改名退役（`（已退役入宿主档案）:164-169`）；同目录下没有在用的 `auto-fbterm.sh` |
| `/etc/resolv.conf` | 930 | 2026-11-25 盘点记录。文件声明由 systemd-resolved 管理，名字服务器为 `127.0.0.53`，还带有构建环境的搜索域。曾按构建期从宿主拷入归类（历史配方 `:46`，预设最终内容见 `:84`）。现时服务文件与链接见 §5.2 |
| `/home/aiuser/.aikernel/history` | 226 | 演示账号的命令历史，构建期试用所留。ENG-01 已按同一标准清掉 `root/.aikernel/history` |
| `/var/lib/ollama/.ollama/id_ed25519` | 387 | ollama 首次启动生成的身份密钥，属主 `ollama`，0600。二进制里有同名的生成串。盘点时位于权威树。正式 v5 双版均无此归档成员。内容未读 |
| `/var/lib/ollama/.ollama/id_ed25519.pub` | 81 | 同一把密钥的公钥半边 |

这 5 件的清理都需要 root，本棒没有动。「疑似」的含义是：证据指向不该出厂，去留由主会话定。

2026-12-04 对正式 v5 控制台和桌面制品逐一验证 SHA-256，再对安装归档仅核对成员类型、权限和大小。
两版均未列出 `root/.ssh/authorized_keys` 或 Ollama 身份密钥对。权威树仍有这三项，双版打包脚本
已有相应的排除和归档检查。两版均包含退役的 fbterm 脚本、构建环境的解析器配置、演示账号的 OCC
历史和 26 份 APT 未完成索引。出厂裁剪需核对 APT 空目录的权限，解析器配置需用装机后 DNS 验证确认。
证据位于 `~/k10-evidence/e1-1204/eng05-release-residue/`。

### 5.7 第 7 类：仍未知

可见范围内是 0。未知集中在看不到的地方：

| 未知项 | 缺什么证据 |
|---|---|
| 10 个仅 root 可列目录里的全部节点；其中未归因的 33 个普通文件共 75,376,552 字节 | 以 root 跑一遍 `build/factory_tree_inventory.py` |
| `/root` 下有哪些一方配置、`authorized_keys` 是否随 ISO 出厂（`（已退役入宿主档案）:72-74` 会写入构建公钥） | 同上 |
| 16 个读不了内容的文件是什么（其中 SME 配置 1 件归一方件，其余 15 件按路径与配方归类） | 同上 |
| `/etc/ai/*.bin` 由谁生成、现在还用不用 | 内核侧确认 |
| `xt_mark.ko` 与仓内 `.config` 哪个对 | 内核 6.18.66 的实配（B6 后；ENG-09） |
| 4 张壁纸与 7 个生成图标的出处 | 桌面包的来源记录 |

## 6. 未决项（按需要谁来动排序）

**主会话以 root 就能做的**：

1. 以 root 跑一遍盘点，补上 §1.3 的 34 个文件与 §5.7 的未知项。
2. 核实 `/root/.ssh/authorized_keys` 是否随 ISO 出厂，以及 `/etc/shadow` 里 root 是否锁定。
3. 5 件疑似残留的去留。

**需要改任务书点名的文件集之外的文件，本棒没有动**：

4. 8 件覆盖漂移以哪边为准：`tools.json` 一族 5 件（含 `tool_catalog.txt`）、`sme-seed.jsonl` 2 件、
   `/etc/motd` 1 件（版本串，属正常刷新）。归 ENG-04 的单源化。
5. `factory/etc/aikernel/models.allow`（`（已退役入宿主档案）:179` 会安装）与
   `factory/etc/apt/apt.conf.d/20auto-upgrades` 被跟踪却不在树里：有意退役还是漏装。
6. 15 个 `.ko` 没有哈希锁定；`xt_mark.ko` 与 `.config` 矛盾。

**建议立项或并入现有任务**：

7. 一方件收进清单：`desktopd`、`t9d_factory_gate.sh`、3 个模型文件、3 个无源配置、aiuser 的 3 个文件、
   `aik-tls-gateway` 的 README，共 12 件。并入 ENG-14。
8. `desktopd` 纳入 `make world` 并从仓装。并入 ENG-06 / ENG-14。
9. 出厂 `desktopd` 二进制里内嵌了一个实验网段的地址。并入 ENG-08。
10. 第三方件的许可文本：9 个组件在出厂树里没有（aik-ime 的 7 个运行库、qemu、Noto 字体），另 4 个只有一句通告、
    一份依赖的许可或一行来源说明（busybox、smartmontools、ollama、rime 数据）。并入 ENG-07。
11. `libfreetype` 与 `libpng` 比构建宿主各旧一个安全修订；此前没有任何机制能发现这种落后。并入 ENG-07。
12. 桌面包图标的署名与许可（44 个来自 Ubuntu Yaru 等主题包）。并入 ENG-07 或桌面线。
13. 73 个悬垂链接，以及指向未安装单元的启用链接。低优先。
14. `aiuser` 账号去留（ENG-01 待用户）。
15. rime 数据的版本与上游许可待核，缺什么证据记在 `build/THIRD-PARTY-LOCKS.md` §4。
    并入 ENG-07。

## 7. 复跑

```bash
# 自检（临时目录里建夹具，不碰任何真实树）
python3 build/factory_tree_inventory.py --selftest

# 普通用户视角（本文全部数字的来源）；两遍输出应逐字节相同
python3 build/factory_tree_inventory.py --root <出厂树> --repo <仓根> --tsv <证据目录>/inventory.tsv --out <证据目录>/inventory.txt

# 补上仅 root 可列的目录（主会话执行；脚本零写入）
sudo python3 build/factory_tree_inventory.py --root <出厂树> --repo <仓根> --tsv <证据目录>/inventory-root.tsv --out <证据目录>/inventory-root.txt
```

输出不含时钟与机器路径，时间戳按 UTC 渲染；`--tsv` 与 `--out` 不允许落在出厂树或仓内。
TSV 每行一个节点，列定义与标记含义见脚本头部注释。

## 8. 对 DEC-02 的输入（不是决定）

盘点给出的事实决定了「配方入树」三件事各自的工作量：

- **发行版基座重建缺口**：原权威树的 APT 已完成缓存顶层有 0 个 `.deb`。现已按签名索引锁定
  包来源与包体 SHA-256，并完成纯版空树安装状态、包登记文件及 conffile 的核对。
  `--factory-profile` 重放已确认的目录缺席和配置差异，其实物验收以本轮 profile 对账为准。
  项目覆盖层、debconf 答复、维护脚本生成物仍需核对。历史盘点中的 68 件维护脚本产物
  纳入重建后的对账范围，完整出厂树与双版制品另行验收。
- **服务启用链接**：从权威树只读登记 `multi-user.target.wants` 的 15 条原始链接，含
  `remote-fs.target`。干净的出厂基座 profile 已有 4 条，装入七个项目 unit 文件后按
  [独立配方](../../../BUILD.md#出厂服务启用链接回放)补齐其余 11 条，链接文本 15/15 一致。
  `dbus.service` 无 `[Install]`，`nftables.service`、`systemd-timesyncd.service` 的包默认
  安装目标为 `sysinit.target`。权威树另有它们的 multi-user 链接，旧记录证实其中部分存在，
  原始创建动作待考。独立离线 QEMU 证明三者可启动，项目服务的运行要等完整覆盖层。
- **一方件构建产出**：清单内 28 件已机制化；清单外 132 件是缺口，其中 112 件以仓内 blob 为源，
  真正没有源的是 10 件（§5.4）。
- **第三方件锁定清单**：14 个组件，见 `build/THIRD-PARTY-LOCKS.md`；DEC-03 的迁移方案也在那里（§6）。

2026-12-05 的合装根已通过第三方锁内 1203 个文件及 135 条链接对账。
逐项对比正式 v5 归档得到控制台 178 个、桌面 1192 个普通文件或链接路径尚未装入。
这些原始差集包括服务配置、维护状态、历史残留和桌面专属资产，后续逐项归因。
[合装日账](../../ledger/daily/2026/2026-12-05.md#plan-2-e-1--eng-05-输入法资产与第三方运行件合装)

重建后的对账可以直接用本工具：对重建树与权威树各跑一遍，比两份 TSV 的 `path`、`type`、`sha256` 三列。
构建过程生成件与疑似残留应当在重建里不出现，而不是被复现。
