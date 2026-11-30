# 可复现构建对账（BUILD REPRODUCIBILITY）

> **任务**：OPS-04——用证据决定可复现构建的口径。本棒只做实验与取证，没有改任何入库 Makefile 或编译标志。
> **对象**：顶层 `make world` 的用户态产物，源码为提交 `adecab3`（用户态源码与基点 `6175dbb` 相同）。
> **工具**：`build/build_repro_compare.py`（只读对拍；带 `--selftest`）。
> **口径**：2026-11-26 实测，同一台打版机。原始日志、产物副本与逐节证据在 `<实验目录>`。
> **相关**：一方件清单与它的「构建路径敏感」限制见 `build/FACTORY-PROVENANCE.md` §2、§7；入库 ELF 的处理见
> `build/THIRD-PARTY-LOCKS.md` §6 的 DEC-03 方案。
>
> **B2 口径（2026-11-30）**：本文件的测量数据全部产生于 `aikernel-shell`/`ai` 退役之前，
> 按退役前的 17 项产物（16 项 `WORLD_ARTIFACTS` 加条件件 `aik-ime`）记录，保留原样不重算。
> B2 起 `make world` 只出 14 项（加条件件共 15 项），gold 静态件由 4 个降为 3 个
> （`aik-sandbox`、`aik-compat`、`aik-gcm`）；下文涉及 `aikernel-shell`/`ai` 的数字均为退役前口径。

## 0. 结论

1. **同一路径重编是逐字节可复现的**：同一检出里多次 `make clean && make world`，17 项产物全部相同。
2. **换路径只差两类字节**：两个路径各编一遍，17 项里 3 项相同，其余 14 项装载内容完全相同，
   只有调试节和 build-id 不同；装载内容不同的为 0。
3. **差异的来源只有一个**：编译器把编译目录的绝对路径记进了调试信息（`DW_AT_comp_dir`）。它带来三处变化：
   `.debug_line_str` 里的目录串、因串长变化而位移的字符串表偏移、以及对全部输出取哈希的 build-id。
   `__FILE__`、`DW_AT_name`、`DW_AT_producer`、`.comment` 都没有携带路径。
4. **最小标志集是一个标志**：`-ffile-prefix-map=<检出根>=.`，C 与 C++ 都加，17 项逐字节相同，build-id 也相同。
   归一化环境变量、固定随机种子、`-fno-ident` 都不需要；build-id 不必去掉。
5. **链接后再 strip 不能消除差异**：strip 之后两个路径的产物仍然只差 build-id。
6. 推荐「同工具链逐字节」现在就定为用户态的放行口径（§7）。整 ISO 与跨主机未验证。

## 1. 实验设置

| 项 | 取值 |
|---|---|
| 源 | 提交 `adecab3`，从工作树克隆出两个独立检出；本工树相对基点新增的只有 `build/` 与 `docs/` 下的文档和工具，不参与构建 |
| 两个路径 | 同一父目录下，一个 28 个字符的目录名，一个 1 个字符。每个编译目录串因此相差 27 字节 |
| 工具链 | gcc 11.4.0（Ubuntu 11.4.0-1ubuntu1~22.04.3），binutils 2.38，gold 1.16 |
| 产物 | `WORLD_ARTIFACTS` 的 16 项（`Makefile:35-51`）加条件件 `user/input-method/aikime/aik-ime`，共 17 项：15 个 ELF、1 个 Python 脚本、1 个符号链接 |
| 链接器 | 现状 3 个静态可执行件走 gold（`user/ai-runtime/Makefile:34`）：`aik-sandbox`、`aik-compat`、`aik-gcm`；其余 11 个走默认的 bfd。本实验测量时为 4 个（含 B2 已退役的 `aikernel-shell`），下表数据为退役前口径 |
| 注入方式 | 用 `CC`、`CXX` 的包装脚本把候选标志追加在各 Makefile 自带标志**之后**；不改任何 Makefile。对照证明包装本身不改变产物 |
| 构建方式 | 每次都 `make clean && make world`，单次 63 到 80 秒；两个检出并行时各约 74 秒。mbedTLS 那一步的并发用一个只输出 4 的 `nproc` 垫片压到 4 |

共 34 次构建，其中 31 次的产物留了副本；各组的结论都由对拍工具对这些副本重算得出。

## 2. 事实一：同路径可复现

| 对照（同一路径） | 结果 |
|---|---|
| 不用包装 与 用包装但不加标志 | 17/17 逐字节相同 |
| 第一遍 与 最后一遍（两个检出各一组） | 17/17 逐字节相同 |
| 只包装 `CC` 与 同时包装 `CC`、`CXX` | 17/17 逐字节相同 |
| 基线 与 只归一化环境变量（`SOURCE_DATE_EPOCH=0`、`LC_ALL=C`、`TZ=UTC`） | 17/17 逐字节相同 |

两个与路径无关的件，其哈希与上一棒证据里的记录逐字符相同：`aik-sandbox` 为 `7c7825b6…`，`aikctl` 为 `852ccb19…`。
这说明两棒的源码与工具链状态一致。

## 3. 事实二：两个路径差在哪些字节

17 项里 3 项逐字节相同（符号链接 `ai`、`aik-sandbox`、`aikctl`），14 项只有非装载节不同。
`aik-sandbox` 的配方不带 `-g`，所以它不受路径影响。15 个 ELF 两侧共 569 对节，514 对完全相同，55 对不同：

| 节 | 不同的件数 | 差异 |
|---|---:|---|
| `.note.gnu.build-id` | 14 | 每件恰好 20 字节，就是那个 SHA-1 摘要 |
| `.debug_line_str` | 14 | 两侧长度差 = 27 × 编译目录个数；带检出路径的字符串只出现在这个节 |
| `.debug_line` | 14 | 长度相同，几十到两千多个字节不同 |
| `.debug_info` | 13 | 长度相同，几个到八十几个字节不同（`aik-gcm` 的这一节两侧相同） |

逐件数字（路径 A 对路径 B）：

| 件 | 编译目录数 | `.debug_line_str` 长度 A / B | `.debug_info` 不同字节 | `.debug_line` 不同字节 |
|---|---:|---|---:|---:|
| `aikernel-shell` | 1 | 5,427 / 5,400 | 86 | 2,577 |
| `occ` | 2 | 3,186 / 3,132 | 60 | 1,561 |
| `aistreamd` | 1 | 1,701 / 1,674 | 22 | 628 |
| `aik-pqdump` | 1 | 586 / 559 | 8 | 100 |
| `aipd` | 1 | 1,121 / 1,094 | 24 | 349 |
| `aik-compat` | 1 | 921 / 894 | 3 | 155 |
| `aik-gcm` | 1 | 541 / 514 | 0 | 37 |
| `smehttp`、`aikd`（各） | 6 | 1,934 / 1,772 | 78 | 724 |
| `aik-tls-gateway` | 2 | 1,111 / 1,057 | 6 | 190 |
| `autocondensed` | 2 | 1,072 / 1,018 | 11 | 305 |
| `autocondense-mcp` | 2 | 940 / 886 | 11 | 146 |
| `autocondense-hook` | 2 | 959 / 905 | 7 | 173 |
| `aik-ime` | 1 | 690 / 663 | 2 | 50 |

静态库的目标文件也带 `-g`，它们的调试信息会链进最终的可执行件，所以编译目录数不止一个：
`occ` 有它自己和 `store` 两个，`smehttp` 一族有 6 个。给 `aik-ime` 算上只有一个，是因为它是单步编译链接。

属性级的证据（`readelf --debug-dump=info`，以 `occ` 为例，54 个编译单元）：

| 候选原因 | 实测 | 结论 |
|---|---|---|
| `DW_AT_comp_dir` | 54 个编译单元全部带着检出路径；两侧各有 2 个不同的值 | **是差异来源** |
| `DW_AT_name` | 22,554 处全是相对路径，绝对路径 0 处 | 不是 |
| `DW_AT_producer` | 两侧完全相同 | 不是 |
| `__FILE__` 一类的绝对路径 | 15 对 ELF 两侧的全部装载节里，带检出路径的字符串为 0 | 不是 |
| `.comment` | 16 个文件全部两侧相同 | 不是 |
| ELF 头与程序头（抽了 3 件） | 只有「节头表起始偏移」一行不同，被 `.debug_line_str` 的长度差顶过去 | 连带变化 |
| 字符串表偏移 | 把检出路径替换成占位符后，`occ` 的转储还剩 55 行不同，全是 `DW_AT_name` 与 `DW_AT_comp_dir` 行里的偏移值；把偏移也遮掉后是 0 行 | **连带变化** |

## 4. 剥离与 build-id

对基线产物在临时副本上做四种处理，再比较两个路径（抽了 `aikernel-shell`、`occ`、`aik-gcm` 三件，结论一致）：

| 处理 | 结果 | 还差什么 |
|---|---|---|
| 不处理 | 不同 | 调试三节加 build-id |
| 只删 build-id 备注 | 不同 | 调试三节 |
| `strip` | 不同 | 大小相同，**只剩 build-id 一个节** |
| `objcopy --strip-debug` | 不同 | 同上 |
| `strip` 再删 build-id 备注 | 相同 | — |

build-id 是链接器对输出算的哈希，调试节也算在内。所以带着 `-g` 链接出来的件，即使事后剥离，
build-id 里仍然留着编译目录的痕迹。要让 build-id 确定，得让调试信息本身确定，或者在链接时就不生成它。

体积（同一路径 A）：

| 件 | 现状（带 `-g`） | `-g0` | 链接时 `-s` |
|---|---:|---:|---:|
| `aikernel-shell` | 7,693,072 | 3,556,840 | 3,280,704 |
| `occ` | 4,720,392 | 2,544,584 | 2,346,480 |
| `aistreamd` | 864,672 | 231,000 | 211,264 |
| `aipd` | 347,224 | 97,872 | 88,280 |
| `aik-sandbox` | 1,116,264 | 1,116,264 | 1,024,776 |
| `aik-ime` | 2,984,752 | 2,941,472 | 2,252,408 |

## 5. 实验：候选标志

每组都是两个路径各编一遍，再对拍。「改没改装载内容」一栏是加了标志的构建与同一路径的基线比。

| 覆盖 | 逐字节相同 | 装载内容相同 | 装载内容不同 | 改没改装载内容 |
|---|---:|---:|---:|---|
| 无（基线） | 3 | 14 | 0 | — |
| 只归一化环境变量 | 3 | 14 | 0 | 没改，与基线逐字节相同 |
| `-ffile-prefix-map=<根>=.` | **17** | 0 | 0 | 没改，只动了调试节与 build-id |
| `-fdebug-prefix-map=<根>=.` | **17** | 0 | 0 | 没改 |
| `-ffile-prefix-map` 加 `-frandom-seed` | **17** | 0 | 0 | 没改 |
| `-ffile-prefix-map` 加环境变量 | **17** | 0 | 0 | 没改 |
| `-ffile-prefix-map` 加 `--build-id=none` | **17** | 0 | 0 | **改了** |
| `-g0` | **17** | 0 | 0 | 没改 |
| 链接时 `-s` | **17** | 0 | 0 | 没改 |
| `-fno-ident` | 3 | 14 | 0 | 没改，但调试节多了一处差异 |
| `--build-id=none` | 3 | 14 | 0 | **改了** |
| 只包装 `CC` 时的 `-ffile-prefix-map` | 16 | 1 | 0 | `aik-ime` 没被覆盖 |

逐项解读：

- **环境变量与随机种子都不需要**。只归一化环境变量的构建与基线逐字节相同；映射之上再加它们也没有增量。
- **`-fdebug-prefix-map` 与 `-ffile-prefix-map` 的产物逐字节相同**。后者是前者再加 `__FILE__` 的映射；
  现在的源码里没有绝对路径的 `__FILE__`，所以两者一致。这个版本的 GCC 不把映射标志记进 `DW_AT_producer`，
  路径不会从那里漏出去。加上映射之后 `DW_AT_comp_dir` 变成 `./user/ai-runtime/occ` 这样的相对形式。
- **build-id 不必去掉**。调试信息一致之后它自然一致，映射之后两个路径的 build-id 相同。
- **`--build-id=none` 反而改变了装载内容**（这是它相对基线的变化，两个路径之间它仍然收敛）：
  抽查的动态件是 `.dynamic` 与 `.dynsym`，抽查的静态件是 `.data`、`.got`、`.eh_frame` 等多个节。
  【推断】原因是少了一个节之后节索引与段长度跟着变。
- **`-fno-ident` 既无效又不中性**。`.comment` 里仍有 GCC 的标识串。【推断】它来自启动文件等其他目标件。
  而这个标志本身被记进了 `DW_AT_producer`，所以调试节多了一处差异。
- **`-g0` 与链接时 `-s` 也只是单个标志**，同样收敛，但它们改变的是产物本身（不再有调试信息），属于产品决定。
- **必须覆盖 C++**。`aik-ime` 用 `CXX` 编译，只包装 `CC` 时它原样不动。

## 6. 最小标志集与落地方式

**最小标志集：`-ffile-prefix-map=<检出根>=.`，同时加进 C 与 C++ 的编译标志。**

它不改运行时装载内容，保留调试信息，保留 build-id。落地有四种方式，本棒都没有动：

| 方式 | 改动 | 验证情况 |
|---|---|---|
| 顶层 `Makefile` 命令行 | `make world CC='cc -ffile-prefix-map=<根>=.' CXX='c++ -ffile-prefix-map=<根>=.'` | **已验证**：不用包装脚本，直接这样跑，17/17 相同，且与用包装脚本得到的产物逐件相同。子 make（含 mbedTLS 那一步）都能继承 |
| 顶层 `Makefile` 里导出 | 加两行 `export CC := cc -ffile-prefix-map=$(CURDIR)=.` 与同样的 `CXX`。各子 Makefile 用的是 `CC ?=`，导出的值会胜出 | **未验证**。机制与上一行相近，但导出这种写法没有实跑 |
| 逐个 Makefile 加标志 | 14 个带 `-g` 的 Makefile 各加一个标志，根路径用一个公共变量 | **未验证** |
| 不加标志，固定路径 | 永远在同一个绝对路径下构建 | 同路径可复现已验证；代价是两个检出不能同时构建 |

无论哪种方式，有三点要注意：

1. 要覆盖全部 14 个带 `-g` 的 Makefile，包括只出静态库的那几个，因为库的目标文件的调试信息会链进最终件。
2. 映射的根必须是检出根，不能是各子目录：两个检出要映射到同一个值。
3. 直接 `make -C user/ai-runtime/occ` 这类绕开顶层的构建不会带上标志，它的产物与 `make world` 的产物不会逐字节相同。
   出厂件只能从 `make world` 取，这一点 ENG-06 已经是现状。
4. **采用它是一次性的哈希变更。** 加了映射之后，14 件带调试信息的产物的字节都会变：16 个文件里与同路径基线
   逐字节相同的只有 2 个（本来就不带调试信息的 `aik-sandbox` 与脚本 `aikctl`）。入库的三个同源锚、出厂树里的
   在役件都要随下一版刷新一次；在刷新之前，出厂清单的审计会对这些件报漂移。
5. `make world` 会改写入库的同源锚。实验的克隆检出里每跑完一次，`git status` 都显示 3 个被跟踪文件被改动。
   【推断】这三个就是 `user/ai-runtime/occ/occ`、`user/services/event-stream/aistreamd`、`user/services/aipd/aipd`：它们既被跟踪，
   又在 `WORLD_ARTIFACTS` 里。在检出里直接跑 `make world` 之后不要顺手把它们提交进去。

## 7. 放行口径的备选方案

| 方案 | 含义 | 代价 | 局限 |
|---|---|---|---|
| **A. 同工具链逐字节** | 同一台机器、同一工具链下，两个路径各编一遍，产物逐字节相同 | 一个标志；门是 `build_repro_compare.py --criterion identical`，多编一次（约 70 秒）；采用时 14 件产物的哈希一次性全变，要随下一版刷新（§6 第 4 点） | 换了编译器或 binutils 的版本就不再逐字节相同 |
| B. 仅内容一致 | 只要求装载内容相同，允许调试节与 build-id 不同 | 构建零改动；门是 `--criterion alloc` | 凡是以哈希为准的账（出厂清单的 md5、锁定清单、「先编后比」）都不能拿重编件去比，只能比同一个文件；重编件的 build-id 不可预期 |
| C. 整 ISO | 两个路径各打一次 ISO，逐字节相同 | 未验证。前提是出厂树本身能按配方重建（ENG-05 尚未成立）；tar 与 ISO 的时间戳、目录顺序、卷标识都要固定 | 本棒没有尝试 |

**推荐**：用户态现在就采用 A。它只需要一个标志，本实验已经证明有效，而且不改运行时内容。
B 留作跨工具链时的退路：那时逐字节相同做不到，至少要求装载内容相同。
C 等 ENG-05 把出厂树变成可重建之后再做，做之前先量清楚 ISO 里有多少时间戳。

**build-id 的发布规则**（待定，本棒只给事实）：

1. 保留默认的 build-id。在方案 A 下它是确定的，可以当作产物身份的一部分记进清单。
2. 出厂件要不要带调试信息是独立的产品决定。现状是两套并存：`occ`、`aik-ime`、`aistreamd`、`aipd`
   带着调试信息出厂（共 8,916,872 字节），`aik-compat`、`aik-gcm`、`aikd`、`aik-tls-gateway`、
   `autocondensed` 是剥离后出厂。若要改，应当在链接时用 `-s`，而不是链接后再 strip：前者得到的 build-id 是确定的，后者不是。
   【推断】按本实验的体积，这四件改为链接时 `-s` 能省约 4.0 MB。
3. 不建议用 `--build-id=none`，它改变了装载内容，又没有带来别的好处。

## 8. 仍未验证

| 项 | 缺什么 |
|---|---|
| 跨主机、跨工具链 | 只在一台机器、一个工具链上做过。换版本后 `.comment` 与 `DW_AT_producer` 必然不同，逐字节相同不会再成立，最多是装载内容相同 |
| 整 ISO | 没有尝试，见 §7 的 C |
| 内核（bzImage 与模块） | 不在 `make world` 里。属 ENG-09，是否逐字节重建见 DEC-04 |
| 静态库 | 对象清单里没有各个 `.a`，它们没有对拍 |
| 顶层 `Makefile` 里导出的写法、逐个 Makefile 加标志的写法 | 只验证了命令行的方式 |
| 检出之外的绝对路径 | `aik-ime` 引用的 librime 头文件在检出之外，以绝对路径传入。同一台机器上两个检出一致；换一台机器、头文件换了位置，它会成为新的差异来源 |
| `make world` 之外直接进子目录构建的产物 | 没有对拍 |

## 9. 对拍工具

```bash
# 两个检出各编一遍之后
python3 build/build_repro_compare.py --a <检出A> --b <检出B> --extra user/input-method/aikime/aik-ime

# 只要求装载内容相同
python3 build/build_repro_compare.py --a <检出A> --b <检出B> --extra user/input-method/aikime/aik-ime --criterion alloc

# 比较的是产物的副本时，用 --origin-a、--origin-b 指明它们是在哪里编出来的
python3 build/build_repro_compare.py --a <副本A> --b <副本B> --paths <清单> --origin-a <检出A> --origin-b <检出B> --verbose

python3 build/build_repro_compare.py --selftest
```

产物清单默认取自 `--repo` 的 `Makefile` 里的 `WORLD_ARTIFACTS`，清单只有一处。
B2 后它是 14 项；第 15 项 `aik-ime` 是条件件，由 `world` 配方另行核对（`Makefile:116-118`），要用 `--extra` 加上。

每项产物给出一个判定：`IDENTICAL`（逐字节相同）、`ALLOC-IDENTICAL`（只有非装载节不同）、
`ALLOC-DIFFERS`（装载内容不同）、`LINK-DIFFERS`、`MISSING`、`NON-ELF-DIFFERS`。
对后两种装载判定，它列出不同的节、这些节里带检出路径的字符串数，以及装载节里有没有这种字符串。
退出码：口径满足为 0，不满足为 1，用法或输入有错为 2。它不写任何文件。

## 10. 复跑

```bash
# 两个路径不同长度的独立检出，各跑 make clean && make world，保存产物
python3 build/build_repro_compare.py --a <副本A> --b <副本B> --paths <清单> --origin-a <检出A> --origin-b <检出B>
# 期望：不加标志时 IDENTICAL=3 ALLOC-IDENTICAL=14
#       两个检出都加 -ffile-prefix-map=<各自检出根>=. 时 IDENTICAL=17

readelf --debug-dump=info <产物> | grep -m3 -E 'DW_AT_(comp_dir|name|producer)'
readelf -p .debug_line_str <产物> | grep <检出根>
# 期望：不加标志时能搜到带检出根的编译目录串；加了映射之后是 ./user/ai-runtime/... 这样的相对形式
```
