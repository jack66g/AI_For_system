# 工单 V · 镜像内容逐文件对账的工具（只加新文件）

> 状态：2026-12-11 写；**15:25 派。基线 `560a2c1`**（多语言合并 `97c3efc` + 测试清单更正 `560a2c1`）；构建机上备好的工作树 `wt-v`（就是这个提交，干净）。构建机根分区只剩 13G：构建中间物放树外自己的目录，用完即删。15:25 派出的那一路 15:33 停（没动文件）；**16:10 在 GLM-5.3-Flash 上重派**（子智能体类型 `worker-flash`）。来源：治理底账 S3 的报告第 8 节与第 9 节第 7 条，裁决在 `work/governance/inventories/packaging/rulings.md`（工作区治理目录，不进 git；「镜像内容逐文件对账没有工具」一条）。
> 用途：第 0 关要用它采基线（治理任务书 §5.1 第 3 项「镜像内容」：两版 ISO 各装一台干净虚拟机，对系统目录下每个文件取路径与 sha256；之后重采对账，摘要不同的每个文件都要能归因）。

## 1. 现状（都已核过，行号是 `a47ef79` 的）

- `tests/packaging/compare_rootfs.py`：两版互比。`extract_iso()` 用 `xorriso -osirrox` 从 ISO 里取 `rootfs-factory.tar`；`scan()` 对 tar 逐成员记类型、权限、属主、链接、大小、sha256（`FIELDS` 七列）；只出差异与样本，不出全量表，对象是 ISO 里的 tar，不是装好的机器。
- `build/factory_tree_inventory.py`：对一棵目录树出逐路径 TSV 并归类（内核冻结件、发行版基座、第三方、一方、构建生成、疑似残留、未知七类），输出不带时钟与机器路径。
- `tests/packaging/edition_acceptance.py` 第 61 行起的 `user_state_hashes()`：只对用户状态目录取摘要的小函数。
- 已装机器上没有采集脚本。装好的机器不等于 tar：安装器另外写内核、交换文件、令牌、fstab、GRUB，首启再生成机器 ID 与 SSH 主机密钥（`docs/plans/integrated-system/install-boot-flow-plan-2026-12-02.md` 有安装流程；安装器源码在 `packaging/initramfs/`）。

## 2. 要做的四件

### 2.1 `tests/packaging/image_manifest.py`（一个入口，三个子命令）

- `from-iso <iso> --out <tsv>`：经 `compare_rootfs.extract_iso` 取 tar、经 `compare_rootfs.scan` 出**全量**表（复用那两个函数，不另写一份口径）。列：路径与 `FIELDS` 七列，按路径排序。输出不带时钟、不带机器路径：同一片 ISO 两次运行逐字节相同。
- `collect --root <dir> --out <tsv>`：对一棵目录树出同一口径的表（暂存根、或挂起来的已装机器的盘）。只读。
- `compare <a.tsv> <b.tsv> [--expect <rules.tsv>]`：分四类报出——只在一边有、类型或权限或属主变了、内容变了（sha256）、链接目标变了。**没有对上规则的差异一律判失败**（与 `compare_rootfs.py` 同样的关闭即失败）。规则表（`rules.tsv`）每条：匹配（精确路径或前缀）、差异类别、原因（树内构建、锁定制品、发行版包、装机生成、首启生成）、依据（文件与行）。输出一份人读的报告与一份 TSV。规则表随工具入库为 `tests/packaging/image_manifest_rules.tsv`，`--expect` 不给时就读它。

### 2.2 `tests/packaging/image_collect.sh`（已装机器上的采集，只用 busybox 自带的命令）

- 用法是把脚本内容经 ssh 管道送过去执行（`ssh root@机器 sh -s -- < image_collect.sh > image.tsv`），**不往镜像里加任何文件**（镜像字节不变）。
- 按挂载表排除伪文件系统（proc、sys、dev、run 等），只走根文件系统；排除清单与「装机和首启会改写的路径」清单**写在脚本开头，逐条带依据**（读安装器源码 `packaging/initramfs/aik-install-exec.sh` 与首启相关脚本，把安装时写的、首启时生成的路径列全，各注文件与行号）。
- 令牌与密钥类的文件（如机器令牌、登录门状态、SSH 主机密钥、用户的 `.ssh`）：**只记路径与大小，不读内容、不算摘要**（sha256 一列写 `-`）。名单在脚本开头，按类别写，不许读任何真实密钥。
- 输出列与 2.1 的表完全相同，按路径排序；同一台机器两次采集逐字节相同（时钟不进输出）。
- 测试形态：脚本接受 `--root <目录>` 参数，可以对一棵普通目录树采集（自测用）。

### 2.3 `tests/packaging/test_image_manifest.py`（测试）

至少盖住：从合成的 tar 出表；对合成目录树采集；比较器对四类差异各报一条；没有规则的差异判失败；两次运行逐字节相同；密钥类路径不出摘要；采集脚本在给定 `--root` 下与 `collect --root` 的结果一致（同一棵树两条路，表相同）。全部用临时目录里的小样本，不依赖任何 ISO 或机器。

### 2.4 登记（只动这三处）

- `tests/Makefile` 的 `packaging` 目标加一行跑 2.3。
- `tests/catalog.tsv`：新文件都在 `tests/packaging/` 之下，已被这个文件夹的行盖住（基线里是 17 件）——只把那一行的 `tracked_items` 改对，不加行（计数规则见 `tests/README.md` 的清单一节）。
- `tests/README.md` 的入口表与打包一节写明三个子命令与采集脚本怎么用（一行一条）。

## 3. 验收（验收负责人做）

1. 交付的每个文件与构建机工作树逐字节相同；`make -C tests packaging` rc=0。
2. 在真实的两版 ISO 上各出一份全量表；在候选机上用采集脚本采一份，与对应 ISO 的表比较：差异逐条对上「装机与首启会改写」的规则，对不上的为 0。
3. 同一片 ISO、同一台机器各跑两遍，输出逐字节相同。

## 4. 交付

放在证据包 v@9131145ac467（工作区证据目录 `work/gui-refresh/accept/`，不进 git）：`tree/`（新增与改动的整文件，按仓库相对路径，LF）、`changes.md5`、`report.md`（口径怎么定的、排除清单与改写清单各自的依据、测试数字、没做到的）、`rules.tsv`（随工具交付的初始规则表）、`logs/`、`NOTES.md`（进度，中断后可续跑）。

## 5. 约束（逐字遵守）

- **只加新文件**（外加 2.4 的三处登记）：不改产品代码、不改打包脚本（`packaging/`、`build/` 下已有的文件一个都不动）、不改镜像内容。
- 不用 sudo、不以 root 身份操作；不连接任何虚拟机；构建机只经 `l1` / `l1scp` 包装脚本、只动自己的工作树与 `/tmp` 下自己的私有短目录（构建中间物放树外）。构建机上若找得到现成的两版 ISO（只读地用），拿它跑一次 `from-iso` 当真实样本；找不到不算你的，由验收负责人另跑。
- 不提交、不推送；不动共享树；不动 `tests/catalog.tsv` 里别人的行。
- 密钥零落聊天/日志/git；个人凭据、用户资产、内网材料不写进任何文档；不读取、不打印任何真实密钥或令牌的内容。
- 不在 `/run` 上留只存在于内存盘的工作；测试日志拉回 Windows。
- 交完回 30 行以内的摘要：改了哪些文件、三个子命令怎么用、测试数字、没做到的。
