# packaging/ — 出厂刷新、initramfs 装机器与双版 ISO 构建

本目录是「从仓内源码到出厂镜像」的配方层：`factory/` 负责出厂树刷新与逐件清单
（发布版本读取 `build/VERSION`），`iso/` 用同一源码提交构建纯控制台与桌面双版
ISO，`initramfs/` 是装机盘的装机器脚本族，`desktop/` 是桌面组件的装配配方。
逐目录职责的真值见[工程文件树手册 §2](../../docs/standards/source-tree-handbook.md)；
打版入口、出厂前置条件与 ISO 步骤见 [BUILD.md](../BUILD.md) 的出厂资产与 ISO 一节。

| 子目录 | 内容 |
| --- | --- |
| `factory/` | 出厂树刷新与清单：`refresh.py`（按清单安装出厂资产）、`factory_manifest.py`（从仓内定源、逐件核对）、`release_history.py`，以及各 `stage_*.py` 单资产暂存（内核模块、IME 资产、Noto 字体、ollama、运行时、清单） |
| `iso/` | 双版 ISO 构建：`build-editions.sh`（隔离目录刷新出厂树、同源出两版）、`build.sh`、`grub.cfg` 与装机面校验脚本（`verify_kernel_inputs.sh`、`check_model_free.py`、`lock_root_password.py`） |
| `initramfs/` | 装机盘 initramfs：`aik-install-*` 装机器脚本族（探测、规划、执行、救援、TUI）、`build.sh` 与 `init` |
| `desktop/` | 桌面组件装配配方：X11 运行时暂存（`stage_x11_runtime.py`）与语音组件（`voice/`） |

相关规范：[出厂树成分盘点](../../docs/build/factory-tree-components.md) · [工程文件树手册](../../docs/standards/source-tree-handbook.md) · [BUILD.md](../BUILD.md)
