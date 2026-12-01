# AIKernel K 轨补丁系列（K10.3 生成物）

- 基线：`linux-6.18.66-vanilla`（alpha-11 出厂基线，**非 vanilla**；
  vanilla 上游系列=登记尾账，tarball 到位后 --base 换指再生）
- 源：kernel/overlays/（170 文件；与基线同内容 2 不入系）
- 再生：`python3 kernel/framework/scripts/k10_patch_series.py`
- integrity：overlay↔构建树逐字节一致（--check-only 门禁位）

- **0000-init**：2 补丁
- **0001-kernel-core**：45 补丁
- **0002-mm**：24 补丁
- **0003-crypto**：1 补丁
- **0004-security**：4 补丁
- **0005-block**：8 补丁
- **0006-fs**：20 补丁
- **0007-net**：21 补丁
- **0008-virt**：1 补丁
- **0009-drivers**：12 补丁
- **0010-include**：8 补丁
- **0011-arch**：11 补丁
- **0099-misc**：11 补丁
