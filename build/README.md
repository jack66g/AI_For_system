# build/ 目录说明（现役）

> 本目录只放发布版本、发布说明、锁定清单、出厂对账文档和现役工程工具。
> 构建与打版的正式步骤在仓库根 [BUILD.md](../BUILD.md)；刷新、initramfs 和 ISO
> 的执行配方在 `packaging/`。本文说明 `build/` 各文件的用途、典型命令和边界。

## 1. 版本与发布说明

| 文件 | 作用 | 读取方 |
|---|---|---|
| `VERSION` | 发布版本唯一读取点；当前为 `0.1.0-alpha.17.15.0` | 顶层 `Makefile` 的 `VERSION_FILE`；`packaging/iso/build.sh`、`packaging/iso/build-editions.sh` |
| `RELEASE-NOTES.txt` | 当前版本的一句话发布说明 | `README.md`、`BUILD.md` 与发布记录引用 |

发布版本的唯一读取点是 `VERSION`；镜像 motd、GRUB 显示串与清单版本仍需按
`BUILD.md` §6 一并核对（版本字符串尚未完全收口到单点）。

## 2. 锁定清单与出厂对账

### 2.1 第三方件

- `third_party.lock.json`：第三方件的唯一真值，登记每个组件的来源、版本、SHA-256、
  许可、出厂树路径和仓内随车副本。
- `docs/design/build/THIRD-PARTY-LOCKS.md`：清单字段、组件总表、已知缺口和 DEC-03 出库方案。
- `third_party_lock.py`：校验与重生成工具。

```bash
# 校验出厂树与仓内副本（零写入；漂移退出 1，用法/清单问题退出 2）
python3 build/third_party_lock.py --check --root <出厂树> --repo <仓根>

# 只查清单自身（字段、排序、哈希格式）
python3 build/third_party_lock.py --validate

# 组件字节更新后重算哈希；输出不得落在出厂树内
python3 build/third_party_lock.py --write-lock build/third_party.lock.json \
    --root <出厂树> --repo <仓根>

# 在临时目录证明每一种漂移都能抓到
python3 build/third_party_lock.py --selftest
```

`--check` 是零写入模式。`--write-lock` 只写命令行指定的文件；锁定路径缺失或不可读时
拒绝重生成，除非显式 `--allow-shrink`。

### 2.2 一方件出厂清单

- `docs/design/build/FACTORY-PROVENANCE.md`：一方件清单模型、比较口径、刷新/复现步骤和
  `NO_RECIPE` 欠账。
- 清单模块在 `packaging/factory/factory_manifest.py`；`packaging/factory/refresh.py`
  与 `packaging/iso/build.sh` 只读它，不再各自维护文件列表。
- 当前清单 29 条：27 条由刷新脚本从仓装，2 条 `NO_RECIPE`（见 `docs/design/build/FACTORY-PROVENANCE.md` §6）。

```bash
# 只读核对：出厂树 vs 仓内件（默认 <出厂树> = $AIK_FACTORY_ROOT 或 $AIK_BUILD_HOME/w7i-rootfs；AIK_BUILD_HOME 默认 $HOME，旧布局兼容）
python3 packaging/factory/factory_manifest.py --audit --root <出厂树> --repo <仓根>

# 刷新（打版机 root；先按清单 recipe 构建完仓内件）
sudo python3 packaging/factory/refresh.py

# 受管目录内是否出现清单外的一方件
python3 packaging/factory/factory_manifest.py --check-installed --root <出厂树> --repo <仓根>
```

## 3. 现役工程工具

| 工具 | 用途 | 典型用法 | 写入 |
|---|---|---|---|
| `factory_tree_inventory.py` | 只读盘点出厂树，把每个节点归入七个类别 | `python3 build/factory_tree_inventory.py --root <出厂树> --repo <仓根> --tsv <证据目录>/inventory.tsv --out <证据目录>/inventory.txt`；改脚本先跑 `--selftest` | 只写 `--tsv`/`--out`，且不得落在出厂树或仓内 |
| `build_repro_compare.py` | 两个构建树逐件对拍，区分逐字节相同、仅非装载节不同、装载内容不同 | `python3 build/build_repro_compare.py --a <检出A> --b <检出B> --extra user/input-method/aikime/aik-ime --criterion alloc` | 无 |
| `third_party_lock.py` | 第三方锁定清单的校验、重生成与自检 | 见 §2.1 | 仅 `--write-lock` 指定文件 |
| `desktop_component_pkg.py` | 生成确定性的 W-7 桌面组件包（原生或 X11） | `python3 build/desktop_component_pkg.py <包.tar.gz> --build-dir <构建目录>`；X11 加 `--x11` | 仅输出包 |
| `gen_catalog_snapshot.py` | 把下载的 models.dev 目录裁成 OCC 模型快照（`occ-catalog-snapshot/2`） | `python3 -I build/gen_catalog_snapshot.py <api.json> --fetched-utc <UTC>`；核漂移加 `--check`，改脚本先跑 `--selftest` | 仅 `--output` 指定的快照（默认仓内 `user/ai-runtime/occ/models.dev.snapshot.json`，经临时件原子替换） |
| `sbom_check.sh` | 供给链三件：overlay↔树、退役清单 SKIP、双构建确定性 | `bash build/sbom_check.sh <仓根>` | 构建 `aik-compat`/`aik-gcm` 的忽略产物 |
| `p55_factory_stage.sh` | 手工重放 P-55 factory 面装配（aik-ime、运行库、rime 数据、fbtermrc） | `REPO=<检出> POC=<p55-poc> bash build/p55_factory_stage.sh`（缺省 `$AIK_BUILD_HOME/aikernel-repo-alpha11` 与 `$AIK_BUILD_HOME/p55-poc`） | 写 `factory/` 下被跟踪资产 |

补充说明：

- `factory_tree_inventory.py` 的 `--root`、`--repo` 必填；`--tsv`、`--out` 不得落在
  出厂树或仓内。仅 root 可列的目录在 TSV 里是 `D` 行，不会静默漏掉。对未变的树跑两遍，
  输出应逐字节相同。
- `build_repro_compare.py` 的默认件清单来自顶层 `Makefile` 的 `WORLD_ARTIFACTS`；
  `--extra` 用来补条件件 `aik-ime`。`--criterion identical` 是逐字节口径，
  `alloc` 允许装载节相同而 build-id/调试节不同。退出码 0/1/2，分别表示通过、
  不满足判据、用法或输入错误。
- `desktop_component_pkg.py` 读取
  `factory/usr/local/libexec/aikernel/desktop-component` 的组件规格；默认
  `--occ user/ai-runtime/occ/occ`、`--ime user/input-method/aikime/aik-ime`。
  双版 ISO 的调用顺序见 `BUILD.md`“现役双版本 ISO”。
- `gen_catalog_snapshot.py` 只解析下载的目录文件（输入是数据，不执行）；脚本
  放 `build/`，跑的时候不要在下载文件所在目录里跑，用 `python3 -I` 并把路径
  当参数传。同一输入与参数得到逐字节相同的输出（厂商/模型按 id 排序、键序
  固定、取时时间用 `--fetched-utc` 传入）；`--check` 是零写入的漂移门。换新
  快照后：重生成 → 核对 `_meta.original_sha256` → 同步顶层 `MANIFEST.sha256`
  里快照那一行。快照格式 `/1`/`/2` 与各键的来源见
  `user/ai-runtime/occ/occ_llm/occ_catalog.h` 头注。
- `sbom_check.sh` 的 ② 在 `SOURCE-MANIFEST.json` 缺失时打印退役声明并 SKIP；
  `VERSION`、`RELEASE-NOTES` 与顶层 `MANIFEST.sha256` 是权威口径。③ 会真实构建
  `aik-compat`、`aik-gcm`，产物是被忽略的构建件。
- `p55_factory_stage.sh` 是操作员脚本，不在 `make world` 链里；它写入
  `factory/` 下被跟踪的资产，运行后先看 `git status` 再决定是否提交。
  路径缺省随 `AIK_BUILD_HOME`（默认 `$HOME`，旧布局兼容；L1 新根 `~/aikernel-build`
  可设 `AIK_BUILD_HOME="$HOME/aikernel-build"`，`REPO`、`POC` 仍可显式覆盖）。

## 4. 与 BUILD.md / packaging/ 的分工

构建职责与双版 ISO 步骤以 [BUILD.md](../BUILD.md) §5 为单一正本；本节只保留发布顺序。

发布顺序仍是：`make world` → `packaging/factory/refresh.py` →
`packaging/iso/build.sh`（单版）或 `packaging/iso/build-editions.sh`（双版）。
版本与前置条件以 `BUILD.md` §5 和脚本自身为准。

## 5. 历史

W78 时代的三级流水线（overlay 应用、内核 `bzImage`、rootfs/ISO 打包）和旧打版机
脚本已移入宿主档案 `repo-retired-2026-11-30`，不再作为操作指引。现行入口只有
`BUILD.md` 与 `packaging/`。
