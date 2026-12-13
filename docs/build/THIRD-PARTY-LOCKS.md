# 第三方件锁定清单（THIRD-PARTY LOCKS）

> **任务**：ENG-07 首批——出厂树里每个预编译第三方二进制与数据树都要有锁定清单（来源、版本、哈希、许可）。
> **清单**：`build/third_party.lock.json`（机器读，唯一真值）。
> **校验器**：`build/third_party_lock.py`（`--check` 零写入，漂移即非零退出）。
> **口径**：2026-11-25 实测。对象是 17.12 候选出厂树。逐件的核对脚本与原始输出在 `<证据目录>`。
> **相关**：成分盘点 [factory-tree-components.md](factory-tree-components.md)（同目录，docs/build/）；一方件清单 [FACTORY-PROVENANCE.md](FACTORY-PROVENANCE.md)（同目录）；
> DEC-03 的方案在本文 §6，本棒只写方案，没有移走、改名或删除任何入库二进制。

## 0. 结论

1. 出厂树里第三方来源的 1,203 个文件（179,854,477 字节）与 135 个链接全部进了清单，共 24 个组件。
   （2026-12-12 返工：席位界面字体入库新增组件 noto-sans-cjk-sc；本行的文件/字节/链接三个总数仍是上一次盘点的快照，统一刷新由校验器重算。）
   清单的 1,338 条与盘点工具独立数出的第 3 类节点完全重合。
2. 对出厂树跑 `--check`：CLEAN，退出码 0。再生成一遍，与入库的清单逐字节相同。
3. 仓内随车的只有 28 个文件加 11 个链接（`factory/` 下），与出厂树副本逐字节一致；其余 1,175 个文件在仓内没有对应物。
4. 首轮未定版的 Ollama 已核准为 0.34.4。rime 数据版本继续待核。
5. 20 个有文件的组件里，7 个随件带了完整的许可文本，9 个在出厂树里没有任何许可文本，另 4 个只有一句通告、
   一份依赖的许可或一行来源说明（§4）。（2026-12-12 返工：两个 Noto 字体组件已随件带许可全文，本行计数为基线盘点快照。）

## 1. 怎么用

```bash
# 校验出厂树（零写入）。CLEAN 退出 0；任一漂移退出 1；用法或清单本身有问题退出 2
python3 build/third_party_lock.py --check --root <出厂树> --repo <仓根>

# 只查清单自身：字段齐不齐、排序稳不稳、哈希格式对不对
python3 build/third_party_lock.py --validate

# 组件更新后重算哈希两节。显式指定输出文件，不得落在出厂树内
python3 build/third_party_lock.py --write-lock build/third_party.lock.json --root <出厂树> --repo <仓根>

# 自检：在临时目录里证明每一种漂移都抓得到
python3 build/third_party_lock.py --selftest
```

清单里每个组件的 `sha256` 与 `links` 两节由工具从出厂树算出，其余字段手工维护。`--write-lock` 在旧的锁定路径
读不到时拒绝再生成，除非加 `--allow-shrink`——清单不会因为树坏了而悄悄变短。

## 2. 清单的字段

| 字段 | 含义 |
|---|---|
| `name` | 组件名，清单按它排序 |
| `status` | `tracked-in-repo`（仓内也跟踪了一份）/ `copied-by-recipe`（有配方从别处拷入）/ `unmanaged`（既无配方也未被跟踪）/ `ingredient`（静态链接或 vendored 的成分，在树里没有自己的文件） |
| `upstream` | 上游项目 |
| `distribution` | 这份字节具体从哪来（哪个发行版的哪个包，或哪个目录） |
| `version`、`version_evidence` | 版本，以及它是从哪读出来的；取不到就写「未知」并说明缺什么 |
| `license`、`license_evidence` | 许可，以及声明在哪 |
| `recipe` | 树内配方 `文件:行号`，没有写「无」 |
| `factory_paths` | 出厂树里的精确路径，或以斜杠结尾的目录前缀（目录下的一切都必须在清单里） |
| `factory_link_rules` | 一类链接的选法：某目录下目标为某值的链接（busybox 的 109 个 applet 链接） |
| `repo_paths`、`repo_map` | 仓内随车副本；校验器同时看工作区文件与 HEAD 提交里的 blob |
| `sha256`、`links` | 工具生成：逐文件哈希、逐链接的目标 |
| `version_probe`、`artifact` | 仅 `ingredient`：读仓内头文件核版本；静态库按环境变量定位后核哈希 |

`--check` 报这些：`MISMATCH`、`MISSING`、`UNREADABLE`、`LINK-MISMATCH`、`LINK-MISSING`、`EXTRA`、`EXTRA-LINK`、
`REPO-WORKTREE`、`REPO-BLOB`、`REPO-EXTRA`、`LOCK-ERROR`、`INGREDIENT-VERSION`、`INGREDIENT-MISMATCH`。

## 3. 组件总表

件数与链接数是校验器实测。字节取自成分盘点。（2026-12-12 返工新增的两行 Noto 为手工计入——随件文件的大小之和；统一刷新由校验器实测。）

| 组件 | 状态 | 件 | 链接 | 字节 | 版本 | 版本证据取自 |
|---|---|---:|---:|---:|---|---|
| ollama | copied-by-recipe | 36 | 11 | 59,878,690 | 0.34.4 | 官方 Linux amd64 发布包与权威树逐项一致 |
| ICU（aik-ime 运行库） | tracked-in-repo | 3 | 3 | 34,867,608 | 70.1（包 70.1-2） | 文件名；与构建机同名包记录的 md5 一致 |
| Python 运行时 | copied-by-recipe | 1,104 | 3 | 26,207,278 | 3.10.12（包 3.10.12-1~22.04.18） | 二进制内的串；578 个非字节码文件与构建机包记录的 md5 全部一致 |
| rime 数据 | tracked-in-repo | 18 | 0 | 20,165,260 | **未知** | 只有 `SOURCE-NOTES.txt` 记了组装日期 |
| Noto Sans Mono CJK SC | copied-by-recipe | 2 | 0 | 16,398,936 | 2.004 | 固定的上游 Git blob 与正式双版归档一致（2026-12-12 返工：随件补 `LICENSE` 5,152 字节） |
| Noto Sans CJK SC（席位面） | tracked-in-repo | 2 | 0 | 19,489,936 | 2.004 | face 2 名表；与等宽条目同一上游投放（Sans2.004，提交 523d033d…） |
| qemu-user-static | copied-by-recipe | 2 | 0 | 10,020,416 | 6.2.0（包 1:6.2+dfsg-2ubuntu6.31） | Ubuntu Jammy Updates 签名索引和精确包档 |
| 文泉驿微米黑 | copied-by-recipe | 6 | 1 | 5,237,421 | 0.2.0-beta-3.1 | Ubuntu Jammy Universe 签名索引和精确包档 |
| leveldb（aik-ime 运行库） | tracked-in-repo | 1 | 1 | 302,000 | 1.23（包 1.23-3build1） | 同 ICU |
| busybox | tracked-in-repo | 1 | 109 | 2,193,272 | 1.30.1（包 busybox-static 1:1.30.1-7ubuntu3.1） | Ubuntu Jammy Updates 签名包档 |
| smartmontools | copied-by-recipe | 2 | 0 | 1,073,738 | 7.2（包 7.2-1ubuntu0.1） | Ubuntu Jammy Updates 签名索引和精确包档 |
| boost regex（aik-ime 运行库） | tracked-in-repo | 1 | 0 | 989,872 | 1.74.0（包 1.74.0-14ubuntu3） | 同 ICU |
| libfreetype6 | copied-by-recipe | 4 | 1 | 844,497 | 2.11.1（包 …ubuntu0.3） | 树内 changelog |
| libpng16-16 | copied-by-recipe | 8 | 1 | 329,601 | 1.6.37（包 …ubuntu0.6） | 树内 changelog |
| libfontconfig1 | copied-by-recipe | 3 | 1 | 301,150 | 2.13.1（包 …ubuntu5） | 树内 changelog；库本体与构建机包记录一致 |
| libx86-1 | copied-by-recipe | 3 | 0 | 261,205 | 1.1（包 1.1+ds1-12） | 树内 changelog |
| yaml-cpp（aik-ime 运行库） | tracked-in-repo | 1 | 1 | 248,728 | 0.7.0（包 …8build1） | 同 ICU |
| opencc（aik-ime 运行库） | tracked-in-repo | 1 | 1 | 231,608 | 1.1.3（包 …ubuntu3.1） | 同 ICU |
| fbterm | copied-by-recipe | 6 | 0 | 131,677 | 1.7（包 1.7-5） | 二进制内的串与树内 changelog |
| marisa-trie（aik-ime 运行库） | tracked-in-repo | 1 | 1 | 141,488 | 0.2.6（包 0.2.6-9build1） | 同 ICU |
| snappy（aik-ime 运行库） | tracked-in-repo | 1 | 1 | 35,184 | 1.1.8（包 …build3） | 同 ICU |
| **合计** | | **1,203** | **135** | **179,854,477** | | |

另有三个 `ingredient`，在树里没有自己的文件：

| 成分 | 版本 | 许可 | 证据 | 用在 |
|---|---|---|---|---|
| librime | 1.11.2 | BSD-3-Clause | 构建机上那份检出的 LICENSE（一次性核对） | 静态链进 `/usr/local/bin/aik-ime`；静态库不在本仓，路径取环境变量 `AIK_IME_RIME_LIB` |
| mbedTLS | 3.6.2 | Apache-2.0 OR GPL-2.0-or-later | `third_party/mbedtls/LICENSE`；`--check` 每次核 `build_info.h` 里的版本串 | occ、aik-tls-gateway、desktopd |
| sqlite3 | 3.37.2 | Public-Domain | `third_party/sqlite3/`（同目录已有 `PROVENANCE.md` 与 `SHA256SUMS`）；`--check` 每次核头文件版本 | occ |

「用在」一栏是按二进制里的标记串判断的，属于启发式，没有读链接映射。

### 3.1 仓内随车副本与出厂树副本是否一致

| 组件 | 仓内跟踪的 | 与出厂树副本 |
|---|---|---|
| aik-ime 的 7 个运行库 | 9 个文件加 8 个 SONAME 链接（`factory/usr/local/lib/aik-ime/`） | 逐字节一致 |
| busybox | 二进制加 crond、crontab、fdisk 三个链接（`factory/usr/local/bin/`） | 仓内锚与签名包档一致，109 个链接可按第三方锁回放 |
| rime 数据 | 18 个文件（`factory/usr/share/rime-data/`） | 逐字节一致 |
| 其他 11 个组件 | 无 | 无从比较 |

这三组的字节合计 59,174,960，占第三方字节的 32.90%。

### 3.2 来源证据是从哪取的

- **树内的 changelog 与 copyright**：fbterm、文泉驿、libfreetype6、libpng16-16、libfontconfig1、libx86-1。
- **二进制里的版本串**：busybox、fbterm、Python 解释器、两个 qemu、smartctl。
- **字体的名表**：Noto。
- **文件名加构建机包记录的 md5**：aik-ime 的 7 个运行库。树内没有它们的 changelog，版本号里的包修订只能靠这一次核对。
- **仓内文档与 git 历史**：rime 数据的来源说明（`SOURCE-NOTES.txt`）；busybox 首次入库的提交、aik-ime 运行库与 rime 数据首次入库的提交。
- **`var/lib/dpkg/status` 用不上**：这 20 个组件没有一个登记在出厂树的 dpkg 库里。

「与构建机包记录一致」是一次性的交叉核对：把树内文件的 md5 与构建机上已装包的 `.md5sums` 比对。它定的是上游身份，
校验器不依赖它；以后 `--check` 只认清单里的 SHA-256。

## 4. 已知缺口

| 缺口 | 涉及的组件 | 缺什么证据 |
|---|---|---|
| 版本未知 | rime 数据 | 各上游仓的提交号没有记录 |
| 许可未知 | rime 数据 | `SOURCE-NOTES.txt` 只说 essay.txt 是 LGPL；yaml 与预编字典没有任何许可声明，要到各上游仓核实 |
| 许可未证实 | ollama | 树内没有 ollama 本体的许可文本，只有 11 份依赖的许可与声明 |
| 没有许可文本 | aik-ime 的 7 个运行库、qemu | 包的 copyright 没有随件出厂。（2026-12-12 返工闭合：两个 Noto 字体组件已随件带许可全文——`/usr/share/doc/fonts-noto-cjk/LICENSE` 与 `/usr/local/share/aikernel/fonts/LICENSE`，见锁内 noto-sans-cjk-sc 与 noto-sans-mono-cjk-sc 条目。） |
| 只有一句通告 | busybox、smartmontools | 二进制里有许可通告，没有完整文本 |
| 旧一个安全修订 | libfreetype6（0.3 对 0.4）、libpng16-16（0.6 对 0.7） | 相对构建机上的同名包。此前没有任何机制能发现这种落后，现在锁定至少能钉住它 |
| 没有 dpkg 登记 | 20 个组件全部 | 它们不在任何包清单里，apt 与 dpkg 都看不见，升级与漏洞扫描都覆盖不到 |

Python 运行时已补 [离线回放配方](../../BUILD.md#出厂一方件与共享运行时回放)。2026-12-04 实测
三个 Jammy 包档的 578 个非缓存文件和重新生成的 526 个字节码均与锁一致，3 条链接也一致。
正式 v5 双版安装树同样逐项通过对账。底层 fbterm 和四个依赖库从五份经签名索引验证的精确包档回放，
与锁内 24 个文件和 3 条链接一致。qemu-user-static 的两件也由经签名索引验证的包档回放，
与权威树及正式 v5 双版文件的 SHA-256 和权限一致。smartmontools 的程序与数据库同样通过包档、权威树和双版归档核对。
文泉驿微米黑的六文件及一链接也从签名包档逐项回放，并与正式 v5 双版对账。
BusyBox 同样使用签名包档和第三方锁重现程序及 109 条链接。
这六个运行时使用同一[离线入口](../../BUILD.md#出厂一方件与共享运行时回放)。
2026-12-05 在新建基座上合装这些运行时、Noto、Ollama 以及[输入法库和字典](../../BUILD.md#输入法库和字典装配)。
锁内 1203 个文件、135 条链接与两套正式 v5 归档的字节、链接目标、权限和所有权逐项一致。
预编 Rime 数据与源码依赖的上游出处仍按本节缺口登记。

任务书 ENG-07 一行写的「26 个入库 ELF」与现状不符：树宪章与门禁白名单都是 14 个，本棒实测被跟踪的 ELF 也是 14 个
（3 个一方件的同源锚，加 `factory/` 下 11 个）。【推断】26 是 ENG-01 清出 12 个测试 ELF 之前的数。

## 5. 维护

1. **换了某个组件的字节**（升级 busybox、换字库）：改 `version` 等字段，跑 `--write-lock`，提交清单。
   旧路径读不到时它会拒绝，确认是有意删除再加 `--allow-shrink`。
2. **新增一个第三方件**：先在清单里加一条（路径、来源、版本、许可、证据），再跑 `--write-lock`。
   没有来源与许可证据的，字段里如实写「未知」。
3. **挂门**：建议把 `--check` 接进 `make check` 与打 ISO 脚本的前置检查。这要改 `Makefile` 与 `packaging/iso/build.sh`（双版为 `build-editions.sh`），
   不在本棒的文件集内，没有动（§7）。
4. 校验器对入库清单的依赖只有 `git`（读 HEAD 里的 blob），普通用户即可运行，不需要 root。

## 6. DEC-03 方案：入库 ELF 出库到制品目录（只写方案，未动手）

DEC-03 的拍板是「新增二进制不进树、改制品库；不重写历史」。下面是现状、方案、迁移步骤与风险，交主会话与用户定。

### 6.1 现状：入库的 14 个 ELF 与它们的消费者

| 类别 | 件 | 现在为什么在库里 |
|---|---|---|
| 一方件的同源锚 | `user/ai-runtime/occ/occ`、`user/services/event-stream/aistreamd`、`user/services/aipd/aipd` | 树宪章 1.2 的例外：出厂在役件必须等于库内件 |
| 一方件，兼作出厂件 | `factory/usr/local/bin/aik-ime` | 刷新脚本从它装进出厂树 |
| 第三方件 | `factory/usr/local/bin/busybox`、`factory/usr/local/lib/aik-ime/` 下 9 个 `.so` | 刷新脚本整目录拷进出厂树 |

| 消费者 | 位置 | 现在怎么用 |
|---|---|---|
| `make clean` | `Makefile:201-219` | 给三个子目录的 clean 传空变量，才不把锚删掉 |
| `make world` | `Makefile:81-123` | 重建一方件；产物落在锚的同一路径上 |
| 出厂清单 | `packaging/factory/factory_manifest.py` 的 `ENTRIES` | `occ`、`aistreamd`、`aipd`、`aik-ime` 的 `src` 就是入库的锚 |
| 刷新脚本 | `packaging/factory/refresh.py` | 按清单从仓装；rime 数据与 aik-ime 运行库整目录拷 |
| 打 ISO 脚本 | `packaging/iso/build.sh`（单版）/ `packaging/iso/build-editions.sh`（双版） | 先跑清单审计，再断言一批必备件在位 |
| 树宪章门 | `tools/check_tree.sh` 的 `ELF_ALLOW`（14 项）与 `MUST_TRACK` 哨兵 | 被跟踪的 ELF 只许在这 14 项内 |
| 树宪章 | `docs/standards/tree-charter.md` 1.2 | 写着同源锚例外 |
| 本清单 | `build/third_party.lock.json` | 9 个 `tracked-in-repo` 组件的 `repo_paths` 与 `repo_map` |

### 6.2 方案

**(1) 制品目录放哪。** 仓外、按内容寻址：`<制品根>/sha256/<哈希前两位>/<完整哈希>/<文件名>`。
制品根由一个环境变量给出，默认值在 `Makefile` 里定义一次，手法与 `AIK_IME_RIME_LIB` 相同。它不进 git，也不进出厂树。

- 不选 git LFS：二进制仍进仓历史，与 DEC-03 相悖。
- 不选构建机上的固定目录按文件名存放：同名不同版本会互相覆盖，也无从校验。

**(2) 两类东西分开处理。**

- 第三方输入件（busybox、9 个 `.so`，连同 rime 数据）：从制品目录**取**。哈希以 `third_party.lock.json` 为准。
- 一方件的锚（occ、aistreamd、aipd、aik-ime）：出库后库里不再存二进制，改存哈希。
  「即所编」从「字节相等」变成「先编后比」。

**(3) 各消费者怎么改。** 都是方案，没有动。

| 消费者 | 改法 |
|---|---|
| `make clean` | 锚不在树里，不再需要传空变量的特例 |
| `make world` | 开头加一步校验制品目录；缺输入件即停 |
| `packaging/factory/factory_manifest.py` | 第三方件的 `src` 改成按哈希引用；一方件加一个锚哈希字段供「先编后比」 |
| `packaging/factory/refresh.py` | 「仓内件不存在即停」扩成「制品目录缺件或哈希不符即停」；整目录拷改为按锁定清单取件 |
| `packaging/iso/build-editions.sh` | 必备件断言之前加 `third_party_lock.py --check` |
| `tools/check_tree.sh` | `ELF_ALLOW` 分两步减到 0；`MUST_TRACK` 哨兵里的入库二进制改成必须被忽略；最终门是「被跟踪的 ELF 为 0」 |
| `docs/standards/tree-charter.md` | 删 1.2 的同源锚例外；1.5 的出处在「锁定清单」之外加上「制品库」 |
| `build/third_party.lock.json` | 9 个 `tracked-in-repo` 组件的仓内路径改成制品引用；校验器的仓内检查换成制品目录检查 |

### 6.3 迁移步骤

每步一个提交，每步之后 `check_tree` 与 `run_all` 全绿；打 ISO 的验证由主会话串行执行。

0. 先把 `third_party_lock.py --check` 挂进 `make check`，让「现在是对的」这件事有门守着。
1. 建制品根，按锁定清单导入 `factory/` 下的 11 个 ELF；导入时逐件校验 SHA-256。
2. 刷新脚本与打 ISO 脚本改成从制品根取件。真跑一次刷新加 `--audit`，确认装进出厂树的字节与现在相同。
3. `git rm` 那 11 个 ELF 与它们的 SONAME 链接；`ELF_ALLOW` 减 11；哨兵同步。历史不重写。
4. 三个锚：`make world` 重建，与记录的锚哈希比对，一致后 `git rm`；`ELF_ALLOW` 减 3；`make clean` 去掉特例。
5. `aik-ime` 同上，但它依赖的 librime 静态库也是仓外件，建议一并纳入制品目录或 vendored。
6. 树宪章与文档同步。

### 6.4 风险

| 风险 | 说明 | 对策 |
|---|---|---|
| 仓库不会变小 | DEC-03 不重写历史，二进制仍在历史里，克隆者仍能取出来 | 接受；或另行决定是否清理历史（不在 DEC-03 范围） |
| 「先编后比」会假红 | 锚比对受构建路径影响：同一份源码换路径重编，只有 build-id 与调试段不同（OPS-04 已实测） | 第 4 步之前先定 OPS-04 的口径；比对按 code-identical 做 |
| 制品目录是新的单点 | 丢了或坏了就无法打版 | 哈希清单在仓内；建目录时校验；纳入备份 |
| 没有制品目录的检出 | `make world` 的 aik-ime 本来就会明示 SKIP；刷新会因缺件停下 | 这是想要的行为：不静默 |
| busybox 的 applet 链接 | 出库后的安装仍需保留精确的链接清单 | 离线配方已回放 109 条链接并通过双版归档核对 |
| 门禁要同步改 | `ELF_ALLOW`、`MUST_TRACK`、债务基线不同步改，门会红 | 与 `git rm` 同一提交里改 |
| librime 仍是仓外件 | aik-ime 的可复现性仍挂在构建机的一份检出上 | 第 5 步里一并处理 |

### 6.5 待定事项

1. 制品根放在哪、环境变量叫什么。
2. 只出库第三方件，还是连一方件的锚一起出库。
3. librime 是否纳入制品目录。
4. OPS-04 的口径要先于第 4 步定下来。

## 7. 本棒没有动的

- 没有移走、改名或删除任何入库二进制。
- 没有改 `Makefile`、当时的旧打版脚本、`packaging/factory/factory_manifest.py`、`tools/check_tree.sh`、`docs/standards/tree-charter.md`
  （旧脚本已归档；本节为历史记录）。
  §5 第 3 点与 §6 里涉及它们的改法都只是方案。
- 没有补任何缺失的许可文本，也没有去核 rime 数据与 ollama 的版本。

## 8. 复跑

```bash
python3 build/third_party_lock.py --selftest
python3 build/third_party_lock.py --validate
python3 build/third_party_lock.py --check --root <出厂树> --repo <仓根>
# 再生成一遍到出厂树之外，与入库清单比对，应逐字节相同
python3 build/third_party_lock.py --write-lock <证据目录>/lock-roundtrip.json --root <出厂树> --repo <仓根>
cmp build/third_party.lock.json <证据目录>/lock-roundtrip.json
```
