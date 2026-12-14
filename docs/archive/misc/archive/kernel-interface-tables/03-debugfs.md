# 03 debugfs 接口

> **文档类别：** /sys/kernel/debug/ 全部调试接口｜**生成方式：** 全源码 debugfs_create_* 调用扫描｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> 条目总数：3073。

### 0_0_0

- **路径：** /sys/kernel/debug/<子系统>/0_0_0
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 0_0_0（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/sysinfo.c:521
- **相关内核符号：** debugfs_create_u8

### 32khz_clock

- **路径：** /sys/kernel/debug/<子系统>/32khz_clock
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 32khz_clock（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:996
- **相关内核符号：** debugfs_create_bool

### 6lowpan

- **路径：** /sys/kernel/debug/<子系统>/6lowpan
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 6lowpan（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:272
- **相关内核符号：** debugfs_create_dir

### 6lowpan_control

- **路径：** /sys/kernel/debug/<子系统>/6lowpan_control
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 6lowpan_control（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/6lowpan.c:1296
- **相关内核符号：** debugfs_create_file

### 6lowpan_enable

- **路径：** /sys/kernel/debug/<子系统>/6lowpan_enable
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 6lowpan_enable（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/6lowpan.c:1292
- **相关内核符号：** debugfs_create_file_unsafe

### CQs

- **路径：** /sys/kernel/debug/<子系统>/CQs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 CQs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:272
- **相关内核符号：** debugfs_create_dir

### EQs

- **路径：** /sys/kernel/debug/<子系统>/EQs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 EQs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:121
- **相关内核符号：** debugfs_create_dir

### EQs

- **路径：** /sys/kernel/debug/<子系统>/EQs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 EQs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:1660
- **相关内核符号：** debugfs_create_dir

### ITR_CNT

- **路径：** /sys/kernel/debug/<子系统>/ITR_CNT
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ITR_CNT（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/wil6210/debugfs.c:568
- **相关内核符号：** debugfs_create_dir

### InjErrLBA

- **路径：** /sys/kernel/debug/<子系统>/InjErrLBA
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 InjErrLBA（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6142
- **相关内核符号：** debugfs_create_file_aux_num

### InjErrNPortID

- **路径：** /sys/kernel/debug/<子系统>/InjErrNPortID
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 InjErrNPortID（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6148
- **相关内核符号：** debugfs_create_file_aux_num

### InjErrWWPN

- **路径：** /sys/kernel/debug/<子系统>/InjErrWWPN
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 InjErrWWPN（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6153
- **相关内核符号：** debugfs_create_file_aux_num

### PSEUDO_ISR

- **路径：** /sys/kernel/debug/<子系统>/PSEUDO_ISR
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 PSEUDO_ISR（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/wil6210/debugfs.c:518
- **相关内核符号：** debugfs_create_dir

### QPs

- **路径：** /sys/kernel/debug/<子系统>/QPs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 QPs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/bnxt_re/debugfs.c:360
- **相关内核符号：** debugfs_create_dir

### QPs

- **路径：** /sys/kernel/debug/<子系统>/QPs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 QPs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:109
- **相关内核符号：** debugfs_create_dir

### RQs

- **路径：** /sys/kernel/debug/<子系统>/RQs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 RQs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/huawei/hinic/hinic_debugfs.c:283
- **相关内核符号：** debugfs_create_dir

### RX

- **路径：** /sys/kernel/debug/<子系统>/RX
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 RX（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/wil6210/debugfs.c:571
- **相关内核符号：** debugfs_create_dir

### SQs

- **路径：** /sys/kernel/debug/<子系统>/SQs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 SQs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/huawei/hinic/hinic_debugfs.c:273
- **相关内核符号：** debugfs_create_dir

### TX

- **路径：** /sys/kernel/debug/<子系统>/TX
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 TX（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/wil6210/debugfs.c:570
- **相关内核符号：** debugfs_create_dir

### aca_ce_dump

- **路径：** /sys/kernel/debug/<子系统>/aca_ce_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aca_ce_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_aca.c:983
- **相关内核符号：** debugfs_create_file

### aca_debug_mode

- **路径：** /sys/kernel/debug/<子系统>/aca_debug_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aca_debug_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_aca.c:981
- **相关内核符号：** debugfs_create_file

### aca_ue_dump

- **路径：** /sys/kernel/debug/<子系统>/aca_ue_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aca_ue_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_aca.c:982
- **相关内核符号：** debugfs_create_file

### accel

- **路径：** /sys/kernel/debug/<子系统>/accel
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 accel（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:302
- **相关内核符号：** debugfs_create_dir

### access

- **路径：** /sys/kernel/debug/<子系统>/access
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 access（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/opal-xscom.c:183
- **相关内核符号：** debugfs_create_file

### access

- **路径：** /sys/kernel/debug/<子系统>/access
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 access（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:615
- **相关内核符号：** debugfs_create_file

### accessory_chip

- **路径：** /sys/kernel/debug/<子系统>/accessory_chip
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 accessory_chip（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:727
- **相关内核符号：** debugfs_create_u32

### accum_work

- **路径：** /sys/kernel/debug/<子系统>/accum_work
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 accum_work（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:128
- **相关内核符号：** debugfs_create_x32

### acf

- **路径：** /sys/kernel/debug/<子系统>/acf
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 acf（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/radio/radio-si476x.c:1341
- **相关内核符号：** debugfs_create_file

### ack_to

- **路径：** /sys/kernel/debug/<子系统>/ack_to
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ack_to（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1452
- **相关内核符号：** debugfs_create_file

### acpi

- **路径：** /sys/kernel/debug/<子系统>/acpi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 acpi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/debugfs.c:18
- **相关内核符号：** debugfs_create_dir

### acpidbg

- **路径：** /sys/kernel/debug/<子系统>/acpidbg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 acpidbg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/acpi_dbg.c:754
- **相关内核符号：** debugfs_create_file

### act_tcam

- **路径：** /sys/kernel/debug/<子系统>/act_tcam
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 act_tcam（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:242
- **相关内核符号：** debugfs_create_file

### action_threshold

- **路径：** /sys/kernel/debug/<子系统>/action_threshold
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 action_threshold（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/cec.c:504
- **相关内核符号：** debugfs_create_file

### actions

- **路径：** /sys/kernel/debug/<子系统>/actions
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 actions（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/notifier-error-inject.c:63
- **相关内核符号：** debugfs_create_dir

### activation

- **路径：** /sys/kernel/debug/<子系统>/activation
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 activation（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/watchdog/mei_wdt.c:550
- **相关内核符号：** debugfs_create_file

### active

- **路径：** /sys/kernel/debug/<子系统>/active
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 active（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/mei/debugfs.c:188
- **相关内核符号：** debugfs_create_file

### active

- **路径：** /sys/kernel/debug/<子系统>/active
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 active（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:180
- **相关内核符号：** debugfs_create_file

### active_ltr

- **路径：** /sys/kernel/debug/<子系统>/active_ltr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 active_ltr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mfd/intel-lpss.c:157
- **相关内核符号：** debugfs_create_x32

### active_ltr

- **路径：** /sys/kernel/debug/<子系统>/active_ltr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 active_ltr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/sdhci-pci-core.c:874
- **相关内核符号：** debugfs_create_x32

### active_ltr

- **路径：** /sys/kernel/debug/<子系统>/active_ltr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 active_ltr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ufs/host/ufshcd-pci.c:297
- **相关内核符号：** debugfs_create_x32

### active_time

- **路径：** /sys/kernel/debug/<子系统>/active_time
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 active_time（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3914
- **相关内核符号：** debugfs_create_file

### add_dialog

- **路径：** /sys/kernel/debug/<子系统>/add_dialog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 add_dialog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1791
- **相关内核符号：** debugfs_create_file

### addba

- **路径：** /sys/kernel/debug/<子系统>/addba
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 addba（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:765
- **相关内核符号：** debugfs_create_file

### addba

- **路径：** /sys/kernel/debug/<子系统>/addba
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 addba（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:871
- **相关内核符号：** debugfs_create_file

### addba_resp

- **路径：** /sys/kernel/debug/<子系统>/addba_resp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 addba_resp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:766
- **相关内核符号：** debugfs_create_file

### addba_resp

- **路径：** /sys/kernel/debug/<子系统>/addba_resp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 addba_resp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:872
- **相关内核符号：** debugfs_create_file

### addr

- **路径：** /sys/kernel/debug/<子系统>/addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/igen6_edac.c:1168
- **相关内核符号：** debugfs_create_file

### addr

- **路径：** /sys/kernel/debug/<子系统>/addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/skx_common.c:864
- **相关内核符号：** debugfs_create_file

### addr

- **路径：** /sys/kernel/debug/<子系统>/addr
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 addr（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1931
- **相关内核符号：** debugfs_create_x64

### address

- **路径：** /sys/kernel/debug/<子系统>/address
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 address（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/amd_node.c:307
- **相关内核符号：** debugfs_create_file

### address

- **路径：** /sys/kernel/debug/<子系统>/address
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 address（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/versal_edac.c:932
- **相关内核符号：** debugfs_create_x64

### adjustment_count

- **路径：** /sys/kernel/debug/<子系统>/adjustment_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 adjustment_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/hiperdispatch.c:404
- **相关内核符号：** debugfs_create_file

### adv_channel_map

- **路径：** /sys/kernel/debug/<子系统>/adv_channel_map
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 adv_channel_map（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1238
- **相关内核符号：** debugfs_create_file

### adv_max_interval

- **路径：** /sys/kernel/debug/<子系统>/adv_max_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 adv_max_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1242
- **相关内核符号：** debugfs_create_file

### adv_min_interval

- **路径：** /sys/kernel/debug/<子系统>/adv_min_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 adv_min_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1240
- **相关内核符号：** debugfs_create_file

### aes_bytes

- **路径：** /sys/kernel/debug/<子系统>/aes_bytes
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aes_bytes（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:46
- **相关内核符号：** debugfs_create_u64

### aes_ops

- **路径：** /sys/kernel/debug/<子系统>/aes_ops
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aes_ops（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:40
- **相关内核符号：** debugfs_create_u32

### agc

- **路径：** /sys/kernel/debug/<子系统>/agc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 agc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/radio/radio-si476x.c:1347
- **相关内核符号：** debugfs_create_file

### aggr_mode

- **路径：** /sys/kernel/debug/<子系统>/aggr_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aggr_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:764
- **相关内核符号：** debugfs_create_file

### aggr_mode

- **路径：** /sys/kernel/debug/<子系统>/aggr_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aggr_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:870
- **相关内核符号：** debugfs_create_file

### aging_timer_period

- **路径：** /sys/kernel/debug/<子系统>/aging_timer_period
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aging_timer_period（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/ipc4-mtrace.c:393
- **相关内核符号：** debugfs_create_u32

### ai

- **路径：** /sys/kernel/debug/<子系统>/ai
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ai（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:552
- **相关内核符号：** debugfs_create_file

### alg_qos

- **路径：** /sys/kernel/debug/<子系统>/alg_qos
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 alg_qos（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/qm.c:4032
- **相关内核符号：** debugfs_create_file

### alg_qos

- **路径：** /sys/kernel/debug/<子系统>/alg_qos
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 alg_qos（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/qm.c:4035
- **相关内核符号：** debugfs_create_file

### all_errors

- **路径：** /sys/kernel/debug/<子系统>/all_errors
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 all_errors（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:835
- **相关内核符号：** debugfs_create_u32

### alloc

- **路径：** /sys/kernel/debug/<子系统>/alloc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 alloc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:170
- **相关内核符号：** debugfs_create_file

### alloc_traces

- **路径：** /sys/kernel/debug/<子系统>/alloc_traces
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 alloc_traces（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/slub.c:10112
- **相关内核符号：** debugfs_create_file_aux_num

### allow_edp_hotplug_detection

- **路径：** /sys/kernel/debug/<子系统>/allow_edp_hotplug_detection
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 allow_edp_hotplug_detection（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3554
- **相关内核符号：** debugfs_create_file

### allow_fixed_address

- **路径：** /sys/kernel/debug/<子系统>/allow_fixed_address
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 allow_fixed_address（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/mei/debugfs.c:192
- **相关内核符号：** debugfs_create_file

### allpixelson

- **路径：** /sys/kernel/debug/<子系统>/allpixelson
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 allpixelson（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/panel/panel-sitronix-st7703.c:833
- **相关内核符号：** debugfs_create_file

### altr_trigger

- **路径：** /sys/kernel/debug/<子系统>/altr_trigger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 altr_trigger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/altera_edac.c:201
- **相关内核符号：** debugfs_create_file

### altr_trigger

- **路径：** /sys/kernel/debug/<子系统>/altr_trigger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 altr_trigger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/altera_edac.c:681
- **相关内核符号：** debugfs_create_file

### amd

- **路径：** /sys/kernel/debug/<子系统>/amd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/amd/debugfs.c:366
- **相关内核符号：** debugfs_create_dir

### amd_hfi

- **路径：** /sys/kernel/debug/<子系统>/amd_hfi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amd_hfi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/hfi/hfi.c:508
- **相关内核符号：** debugfs_create_dir

### amd_pmc

- **路径：** /sys/kernel/debug/<子系统>/amd_pmc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amd_pmc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmc/pmc.c:398
- **相关内核符号：** debugfs_create_dir

### amd_pmc_idlemask

- **路径：** /sys/kernel/debug/<子系统>/amd_pmc_idlemask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amd_pmc_idlemask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmc/pmc.c:403
- **相关内核符号：** debugfs_create_file

### amd_pmf

- **路径：** /sys/kernel/debug/<子系统>/amd_pmf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amd_pmf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmf/core.c:110
- **相关内核符号：** debugfs_create_dir

### amd_smn

- **路径：** /sys/kernel/debug/<子系统>/amd_smn
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amd_smn（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/amd_node.c:304
- **相关内核符号：** debugfs_create_dir

### amdgpu_benchmark

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_benchmark
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_benchmark（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2118
- **相关内核符号：** debugfs_create_file

### amdgpu_current_backlight_pwm

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_current_backlight_pwm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_current_backlight_pwm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3548
- **相关内核符号：** debugfs_create_file

### amdgpu_current_bpc

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_current_bpc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_current_bpc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3783
- **相关内核符号：** debugfs_create_file

### amdgpu_current_colorspace

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_current_colorspace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_current_colorspace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3785
- **相关内核符号：** debugfs_create_file

### amdgpu_discovery

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_discovery
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_discovery（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2128
- **相关内核符号：** debugfs_create_blob

### amdgpu_dm_capabilities

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_capabilities
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_capabilities（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4239
- **相关内核符号：** debugfs_create_file

### amdgpu_dm_dcc_en

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dcc_en
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dcc_en（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4272
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_disable_hpd

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_disable_hpd
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_disable_hpd（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4275
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_dmcub_trace_event_en

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dmcub_trace_event_en
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dmcub_trace_event_en（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4266
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_dmub_fw_state

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dmub_fw_state
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dmub_fw_state（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4257
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_dmub_trace_mask

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dmub_trace_mask
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dmub_trace_mask（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4263
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_dmub_tracebuffer

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dmub_tracebuffer
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dmub_tracebuffer（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4254
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_dp_ignore_cable_id

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dp_ignore_cable_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dp_ignore_cable_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4245
- **相关内核符号：** debugfs_create_file

### amdgpu_dm_dp_set_mst_en_for_sst

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dp_set_mst_en_for_sst
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dp_set_mst_en_for_sst（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4243
- **相关内核符号：** debugfs_create_file

### amdgpu_dm_dtn_log

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_dtn_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_dtn_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4241
- **相关内核符号：** debugfs_create_file

### amdgpu_dm_force_timing_sync

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_force_timing_sync
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_force_timing_sync（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4260
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_ips_status

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_ips_status
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_ips_status（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4279
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_skip_detection_link_training

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_skip_detection_link_training
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_skip_detection_link_training（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4251
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_trigger_hpd_mst

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_trigger_hpd_mst
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_trigger_hpd_mst（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4269
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_dm_visual_confirm

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_dm_visual_confirm
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_dm_visual_confirm（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4248
- **相关内核符号：** debugfs_create_file_unsafe

### amdgpu_evict_gtt

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_evict_gtt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_evict_gtt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2112
- **相关内核符号：** debugfs_create_file

### amdgpu_evict_vram

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_evict_vram
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_evict_vram（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2110
- **相关内核符号：** debugfs_create_file

### amdgpu_fence_info

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_fence_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_fence_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_fence.c:1084
- **相关内核符号：** debugfs_create_file

### amdgpu_firmware_info

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_firmware_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_firmware_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_kms.c:1939
- **相关内核符号：** debugfs_create_file

### amdgpu_force_sclk

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_force_sclk
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_force_sclk（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2048
- **相关内核符号：** debugfs_create_file

### amdgpu_fw_attestation

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_fw_attestation
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_fw_attestation（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_fw_attestation.c:140
- **相关内核符号：** debugfs_create_file

### amdgpu_gem_info

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_gem_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_gem_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_gem.c:1335
- **相关内核符号：** debugfs_create_file

### amdgpu_gpu_recover

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_gpu_recover
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_gpu_recover（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_fence.c:1090
- **相关内核符号：** debugfs_create_file

### amdgpu_iomem

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_iomem
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_iomem（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ttm.c:2745
- **相关内核符号：** debugfs_create_file

### amdgpu_mes_event_log

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_mes_event_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_mes_event_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_mes.c:768
- **相关内核符号：** debugfs_create_file

### amdgpu_mst_topology

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_mst_topology
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_mst_topology（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:4237
- **相关内核符号：** debugfs_create_file

### amdgpu_pm_info

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_pm_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_pm_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/pm/amdgpu_pm.c:5035
- **相关内核符号：** debugfs_create_file

### amdgpu_pm_prv_buffer

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_pm_prv_buffer
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_pm_prv_buffer（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/pm/amdgpu_pm.c:5039
- **相关内核符号：** debugfs_create_file_size

### amdgpu_preempt_ib

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_preempt_ib
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_preempt_ib（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2041
- **相关内核符号：** debugfs_create_file

### amdgpu_sa_info

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_sa_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_sa_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ib.c:498
- **相关内核符号：** debugfs_create_file

### amdgpu_smu_debug

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_smu_debug
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_smu_debug（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2038
- **相关内核符号：** debugfs_create_x32

### amdgpu_smu_stb_dump

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_smu_stb_dump
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_smu_stb_dump（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/pm/swsmu/amdgpu_smu.c:4091
- **相关内核符号：** debugfs_create_file_size

### amdgpu_target_backlight_pwm

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_target_backlight_pwm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_target_backlight_pwm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3550
- **相关内核符号：** debugfs_create_file

### amdgpu_test_ib

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_test_ib
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_test_ib（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2114
- **相关内核符号：** debugfs_create_file

### amdgpu_vbios

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_vbios
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_vbios（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2123
- **相关内核符号：** debugfs_create_blob

### amdgpu_vm_info

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_vm_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_vm_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2116
- **相关内核符号：** debugfs_create_file

### amdgpu_vram

- **路径：** /sys/kernel/debug/<子系统>/amdgpu_vram
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amdgpu_vram（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ttm.c:2743
- **相关内核符号：** debugfs_create_file_size

### ampdu_stat

- **路径：** /sys/kernel/debug/<子系统>/ampdu_stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ampdu_stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7603/debugfs.c:104
- **相关内核符号：** debugfs_create_file

### ampdu_stat

- **路径：** /sys/kernel/debug/<子系统>/ampdu_stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ampdu_stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:564
- **相关内核符号：** debugfs_create_file

### ampdu_stat

- **路径：** /sys/kernel/debug/<子系统>/ampdu_stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ampdu_stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt76x02_debugfs.c:146
- **相关内核符号：** debugfs_create_file

### ampdu_stat

- **路径：** /sys/kernel/debug/<子系统>/ampdu_stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ampdu_stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt7601u/debugfs.c:136
- **相关内核符号：** debugfs_create_file

### amphion_vpu

- **路径：** /sys/kernel/debug/<子系统>/amphion_vpu
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amphion_vpu（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/amphion/vpu_drv.c:140
- **相关内核符号：** debugfs_create_dir

### amsdu

- **路径：** /sys/kernel/debug/<子系统>/amsdu
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 amsdu（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_wed_debugfs.c:629
- **相关内核符号：** debugfs_create_file_unsafe

### an_cdr_track_early

- **路径：** /sys/kernel/debug/<子系统>/an_cdr_track_early
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 an_cdr_track_early（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:383
- **相关内核符号：** debugfs_create_bool

### an_cdr_workaround

- **路径：** /sys/kernel/debug/<子系统>/an_cdr_workaround
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 an_cdr_workaround（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:379
- **相关内核符号：** debugfs_create_bool

### ani

- **路径：** /sys/kernel/debug/<子系统>/ani
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ani（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:994
- **相关内核符号：** debugfs_create_file

### ani

- **路径：** /sys/kernel/debug/<子系统>/ani
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ani（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1414
- **相关内核符号：** debugfs_create_file

### ani_enable

- **路径：** /sys/kernel/debug/<子系统>/ani_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ani_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2584
- **相关内核符号：** debugfs_create_file

### antenna

- **路径：** /sys/kernel/debug/<子系统>/antenna
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 antenna（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:990
- **相关内核符号：** debugfs_create_file

### antenna_diversity

- **路径：** /sys/kernel/debug/<子系统>/antenna_diversity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 antenna_diversity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1438
- **相关内核符号：** debugfs_create_file

### aoe

- **路径：** /sys/kernel/debug/<子系统>/aoe
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aoe（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/aoe/aoeblk.c:450
- **相关内核符号：** debugfs_create_dir

### aosp_capable

- **路径：** /sys/kernel/debug/<子系统>/aosp_capable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aosp_capable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_vhci.c:398
- **相关内核符号：** debugfs_create_file

### apb_log

- **路径：** /sys/kernel/debug/<子系统>/apb_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 apb_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/greybus/es2.c:1149
- **相关内核符号：** debugfs_create_file

### apb_log_enable

- **路径：** /sys/kernel/debug/<子系统>/apb_log_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 apb_log_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/greybus/es2.c:1405
- **相关内核符号：** debugfs_create_file

### apei

- **路径：** /sys/kernel/debug/<子系统>/apei
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 apei（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/apei-base.c:757
- **相关内核符号：** debugfs_create_dir

### applespi

- **路径：** /sys/kernel/debug/<子系统>/applespi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 applespi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/input/keyboard/applespi.c:1783
- **相关内核符号：** debugfs_create_dir

### aql_threshold

- **路径：** /sys/kernel/debug/<子系统>/aql_threshold
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aql_threshold（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs.c:699
- **相关内核符号：** debugfs_create_u32

### arg

- **路径：** /sys/kernel/debug/<子系统>/arg
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 arg（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/huawei-wmi.c:687
- **相关内核符号：** debugfs_create_x64

### array

- **路径：** /sys/kernel/debug/<子系统>/array
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 array（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/cec.c:520
- **相关内核符号：** debugfs_create_file

### artpec6_crypto

- **路径：** /sys/kernel/debug/<子系统>/artpec6_crypto
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 artpec6_crypto（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/axis/artpec6_crypto.c:2818
- **相关内核符号：** debugfs_create_dir

### asids

- **路径：** /sys/kernel/debug/<子系统>/asids
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 asids（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/sh/mm/asids-debugfs.c:55
- **相关内核符号：** debugfs_create_file

### asoc

- **路径：** /sys/kernel/debug/<子系统>/asoc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 asoc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-core.c:217
- **相关内核符号：** debugfs_create_dir

### asus_atk0110

- **路径：** /sys/kernel/debug/<子系统>/asus_atk0110
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 asus_atk0110（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/asus_atk0110.c:795
- **相关内核符号：** debugfs_create_dir

### async

- **路径：** /sys/kernel/debug/<子系统>/async
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 async（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/fotg210/fotg210-hcd.c:846
- **相关内核符号：** debugfs_create_file

### async

- **路径：** /sys/kernel/debug/<子系统>/async
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 async（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ehci-dbg.c:1032
- **相关内核符号：** debugfs_create_file

### async

- **路径：** /sys/kernel/debug/<子系统>/async
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 async（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ohci-dbg.c:770
- **相关内核符号：** debugfs_create_file

### ath10k

- **路径：** /sys/kernel/debug/<子系统>/ath10k
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath10k（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2527
- **相关内核符号：** debugfs_create_dir

### ath11k

- **路径：** /sys/kernel/debug/<子系统>/ath11k
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath11k（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:888
- **相关内核符号：** debugfs_create_dir

### ath11k

- **路径：** /sys/kernel/debug/<子系统>/ath11k
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath11k（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1486
- **相关内核符号：** debugfs_create_symlink

### ath12k

- **路径：** /sys/kernel/debug/<子系统>/ath12k
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath12k（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1228
- **相关内核符号：** debugfs_create_dir

### ath12k

- **路径：** /sys/kernel/debug/<子系统>/ath12k
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath12k（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1481
- **相关内核符号：** debugfs_create_symlink

### ath5k

- **路径：** /sys/kernel/debug/<子系统>/ath5k
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath5k（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:984
- **相关内核符号：** debugfs_create_dir

### ath6kl

- **路径：** /sys/kernel/debug/<子系统>/ath6kl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath6kl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1794
- **相关内核符号：** debugfs_create_dir

### ath9k

- **路径：** /sys/kernel/debug/<子系统>/ath9k
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ath9k（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1382
- **相关内核符号：** debugfs_create_dir

### atomic_svm_timeslice_ms

- **路径：** /sys/kernel/debug/<子系统>/atomic_svm_timeslice_ms
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 atomic_svm_timeslice_ms（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_debugfs.c:444
- **相关内核符号：** debugfs_create_file

### atomic_threshold_us

- **路径：** /sys/kernel/debug/<子系统>/atomic_threshold_us
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 atomic_threshold_us（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2992
- **相关内核符号：** debugfs_create_u32

### audio

- **路径：** /sys/kernel/debug/<子系统>/audio
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 audio（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:675
- **相关内核符号：** debugfs_create_file

### audio

- **路径：** /sys/kernel/debug/<子系统>/audio
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 audio（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-dv-timings.c:1251
- **相关内核符号：** debugfs_create_file

### audmux

- **路径：** /sys/kernel/debug/<子系统>/audmux
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 audmux（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/fsl/imx-audmux.c:140
- **相关内核符号：** debugfs_create_dir

### aura_ctx

- **路径：** /sys/kernel/debug/<子系统>/aura_ctx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 aura_ctx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2783
- **相关内核符号：** debugfs_create_file

### auth_payload_timeout

- **路径：** /sys/kernel/debug/<子系统>/auth_payload_timeout
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 auth_payload_timeout（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1250
- **相关内核符号：** debugfs_create_file

### auto_accept_delay

- **路径：** /sys/kernel/debug/<子系统>/auto_accept_delay
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 auto_accept_delay（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:656
- **相关内核符号：** debugfs_create_file

### auto_reboot

- **路径：** /sys/kernel/debug/<子系统>/auto_reboot
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 auto_reboot（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2056
- **相关内核符号：** debugfs_create_bool

### autocomp

- **路径：** /sys/kernel/debug/<子系统>/autocomp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 autocomp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/smartreflex.c:893
- **相关内核符号：** debugfs_create_file

### available

- **路径：** /sys/kernel/debug/<子系统>/available
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 available（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:155
- **相关内核符号：** debugfs_create_bool

### available_error_type

- **路径：** /sys/kernel/debug/<子系统>/available_error_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 available_error_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1075
- **相关内核符号：** debugfs_create_file

### available_rates

- **路径：** /sys/kernel/debug/<子系统>/available_rates
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 available_rates（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra124-emc.c:1270
- **相关内核符号：** debugfs_create_file

### available_rates

- **路径：** /sys/kernel/debug/<子系统>/available_rates
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 available_rates（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra186-emc.c:210
- **相关内核符号：** debugfs_create_file

### available_rates

- **路径：** /sys/kernel/debug/<子系统>/available_rates
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 available_rates（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra20-emc.c:935
- **相关内核符号：** debugfs_create_file

### available_rates

- **路径：** /sys/kernel/debug/<子系统>/available_rates
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 available_rates（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra210-emc-core.c:1751
- **相关内核符号：** debugfs_create_file

### available_rates

- **路径：** /sys/kernel/debug/<子系统>/available_rates
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 available_rates（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra30-emc.c:1453
- **相关内核符号：** debugfs_create_file

### average

- **路径：** /sys/kernel/debug/<子系统>/average
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 average（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:243
- **相关内核符号：** debugfs_create_file

### avg_bw

- **路径：** /sys/kernel/debug/<子系统>/avg_bw
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 avg_bw（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:163
- **相关内核符号：** debugfs_create_u32

### avg_bw

- **路径：** /sys/kernel/debug/<子系统>/avg_bw
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 avg_bw（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:74
- **相关内核符号：** debugfs_create_u32

### avg_current

- **路径：** /sys/kernel/debug/<子系统>/avg_current
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 avg_current（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/ucsi/debugfs.c:121
- **相关内核符号：** debugfs_create_file

### avi

- **路径：** /sys/kernel/debug/<子系统>/avi
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 avi（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-dv-timings.c:1248
- **相关内核符号：** debugfs_create_file

### avs

- **路径：** /sys/kernel/debug/<子系统>/avs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 avs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:417
- **相关内核符号：** debugfs_create_dir

### axi

- **路径：** /sys/kernel/debug/<子系统>/axi
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 axi（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3974
- **相关内核符号：** debugfs_create_file

### b_device

- **路径：** /sys/kernel/debug/<子系统>/b_device
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 b_device（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/renesas_usb3.c:2655
- **相关内核符号：** debugfs_create_file

### bad_page_cnt_threshold

- **路径：** /sys/kernel/debug/<子系统>/bad_page_cnt_threshold
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bad_page_cnt_threshold（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2036
- **相关内核符号：** debugfs_create_u32

### bandwidth

- **路径：** /sys/kernel/debug/<子系统>/bandwidth
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bandwidth（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ehci-dbg.c:1034
- **相关内核符号：** debugfs_create_file

### barAcc

- **路径：** /sys/kernel/debug/<子系统>/barAcc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 barAcc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6347
- **相关内核符号：** debugfs_create_file

### barrier_nospec

- **路径：** /sys/kernel/debug/<子系统>/barrier_nospec
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 barrier_nospec（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:109
- **相关内核符号：** debugfs_create_file_unsafe

### base_eeprom

- **路径：** /sys/kernel/debug/<子系统>/base_eeprom
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 base_eeprom（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-debug.c:86
- **相关内核符号：** debugfs_create_file

### base_pa

- **路径：** /sys/kernel/debug/<子系统>/base_pa
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 base_pa（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:146
- **相关内核符号：** debugfs_create_x64

### base_pa

- **路径：** /sys/kernel/debug/<子系统>/base_pa
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 base_pa（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:169
- **相关内核符号：** debugfs_create_x64

### base_pfn

- **路径：** /sys/kernel/debug/<子系统>/base_pfn
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 base_pfn（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:183
- **相关内核符号：** debugfs_create_file

### base_pfn

- **路径：** /sys/kernel/debug/<子系统>/base_pfn
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 base_pfn（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:196
- **相关内核符号：** debugfs_create_symlink

### base_slice_ns

- **路径：** /sys/kernel/debug/<子系统>/base_slice_ns
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 base_slice_ns（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:504
- **相关内核符号：** debugfs_create_u32

### base_units

- **路径：** /sys/kernel/debug/<子系统>/base_units
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 base_units（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1370
- **相关内核符号：** debugfs_create_u32

### bcache

- **路径：** /sys/kernel/debug/<子系统>/bcache
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bcache（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/md/bcache/debug.c:261
- **相关内核符号：** debugfs_create_dir

### bcm2835_thermal

- **路径：** /sys/kernel/debug/<子系统>/bcm2835_thermal
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bcm2835_thermal（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/broadcom/bcm2835_thermal.c:125
- **相关内核符号：** debugfs_create_dir

### bdi

- **路径：** /sys/kernel/debug/<子系统>/bdi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bdi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/backing-dev.c:59
- **相关内核符号：** debugfs_create_dir

### bdi

- **路径：** /sys/kernel/debug/<子系统>/bdi
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bdi（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:426
- **相关内核符号：** debugfs_create_symlink

### beacon

- **路径：** /sys/kernel/debug/<子系统>/beacon
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 beacon（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:988
- **相关内核符号：** debugfs_create_file

### beacon_stats

- **路径：** /sys/kernel/debug/<子系统>/beacon_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 beacon_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:943
- **相关内核符号：** debugfs_create_file

### beacon_stats

- **路径：** /sys/kernel/debug/<子系统>/beacon_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 beacon_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1460
- **相关内核符号：** debugfs_create_file

### ber_cnt

- **路径：** /sys/kernel/debug/<子系统>/ber_cnt
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ber_cnt（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-npcm7xx.c:2484
- **相关内核符号：** debugfs_create_u64

### ber_level_contour

- **路径：** /sys/kernel/debug/<子系统>/ber_level_contour
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ber_level_contour（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1724
- **相关内核符号：** debugfs_create_file

### bfa

- **路径：** /sys/kernel/debug/<子系统>/bfa
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bfa（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/bfa/bfad_debugfs.c:452
- **相关内核符号：** debugfs_create_dir

### bgscan_interval

- **路径：** /sys/kernel/debug/<子系统>/bgscan_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bgscan_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1852
- **相关内核符号：** debugfs_create_file

### bias_level

- **路径：** /sys/kernel/debug/<子系统>/bias_level
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bias_level（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-dapm.c:2523
- **相关内核符号：** debugfs_create_file

### binary_len

- **路径：** /sys/kernel/debug/<子系统>/binary_len
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 binary_len（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/health.c:209
- **相关内核符号：** debugfs_create_u32

### bind

- **路径：** /sys/kernel/debug/<子系统>/bind
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bind（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/airoha/airoha_ppe_debugfs.c:183
- **相关内核符号：** debugfs_create_file

### bind

- **路径：** /sys/kernel/debug/<子系统>/bind
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bind（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_ppe_debugfs.c:192
- **相关内核符号：** debugfs_create_file

### binder

- **路径：** /sys/kernel/debug/<子系统>/binder
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 binder（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/android/binder.c:7124
- **相关内核符号：** debugfs_create_dir

### bist

- **路径：** /sys/kernel/debug/<子系统>/bist
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bist（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4825
- **相关内核符号：** debugfs_create_dir

### bit

- **路径：** /sys/kernel/debug/<子系统>/bit
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bit（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/npcm_edac.c:298
- **相关内核符号：** debugfs_create_x8

### bitmap

- **路径：** /sys/kernel/debug/<子系统>/bitmap
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bitmap（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:197
- **相关内核符号：** debugfs_create_symlink

### bitmap

- **路径：** /sys/kernel/debug/<子系统>/bitmap
- **类型：** debugfs（u32_array）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bitmap（debugfs_create_u32_array）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:189
- **相关内核符号：** debugfs_create_u32_array

### bitstream

- **路径：** /sys/kernel/debug/<子系统>/bitstream
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bitstream（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/test-drivers/visl/visl-debugfs.c:32
- **相关内核符号：** debugfs_create_dir

### blackbox_erase

- **路径：** /sys/kernel/debug/<子系统>/blackbox_erase
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blackbox_erase（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:385
- **相关内核符号：** debugfs_create_file

### blackbox_read

- **路径：** /sys/kernel/debug/<子系统>/blackbox_read
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blackbox_read（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:394
- **相关内核符号：** debugfs_create_file

### blackbox_read_offset

- **路径：** /sys/kernel/debug/<子系统>/blackbox_read_offset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blackbox_read_offset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:388
- **相关内核符号：** debugfs_create_file

### blackbox_set_offset

- **路径：** /sys/kernel/debug/<子系统>/blackbox_set_offset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blackbox_set_offset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:391
- **相关内核符号：** debugfs_create_file

### blacklist

- **路径：** /sys/kernel/debug/<子系统>/blacklist
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blacklist（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kprobes.c:3011
- **相关内核符号：** debugfs_create_file

### blacklist

- **路径：** /sys/kernel/debug/<子系统>/blacklist
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blacklist（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:330
- **相关内核符号：** debugfs_create_file

### block

- **路径：** /sys/kernel/debug/<子系统>/block
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 block（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** block/blk-core.c:1286
- **相关内核符号：** debugfs_create_dir

### block_address_translation

- **路径：** /sys/kernel/debug/<子系统>/block_address_translation
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 block_address_translation（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/ptdump/bats.c:95
- **相关内核符号：** debugfs_create_file

### block_state

- **路径：** /sys/kernel/debug/<子系统>/block_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 block_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/zram/zram_drv.c:1204
- **相关内核符号：** debugfs_create_file

### blockcheck

- **路径：** /sys/kernel/debug/<子系统>/blockcheck
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blockcheck（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/blockcheck.c:245
- **相关内核符号：** debugfs_create_dir

### blocked_keys

- **路径：** /sys/kernel/debug/<子系统>/blocked_keys
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blocked_keys（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:332
- **相关内核符号：** debugfs_create_file

### blocks_checked

- **路径：** /sys/kernel/debug/<子系统>/blocks_checked
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blocks_checked（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/blockcheck.c:248
- **相关内核符号：** debugfs_create_file

### blocksize_bits

- **路径：** /sys/kernel/debug/<子系统>/blocksize_bits
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 blocksize_bits（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/nbd.c:1842
- **相关内核符号：** debugfs_create_u32

### bluetooth

- **路径：** /sys/kernel/debug/<子系统>/bluetooth
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bluetooth（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/af_bluetooth.c:942
- **相关内核符号：** debugfs_create_dir

### bna

- **路径：** /sys/kernel/debug/<子系统>/bna
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bna（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/brocade/bna/bnad_debugfs.c:501
- **相关内核符号：** debugfs_create_dir

### bnxt_en

- **路径：** /sys/kernel/debug/<子系统>/bnxt_en
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bnxt_en（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/broadcom/bnxt/bnxt_debugfs.c:101
- **相关内核符号：** debugfs_create_dir

### bnxt_re

- **路径：** /sys/kernel/debug/<子系统>/bnxt_re
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bnxt_re（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/bnxt_re/debugfs.c:390
- **相关内核符号：** debugfs_create_dir

### board_type

- **路径：** /sys/kernel/debug/<子系统>/board_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 board_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/sg2042-mcu.c:300
- **相关内核符号：** debugfs_create_file

### bonding

- **路径：** /sys/kernel/debug/<子系统>/bonding
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bonding（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/bonding/bond_debugfs.c:81
- **相关内核符号：** debugfs_create_dir

### boot_cluster

- **路径：** /sys/kernel/debug/<子系统>/boot_cluster
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 boot_cluster（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:631
- **相关内核符号：** debugfs_create_u32

### boot_core

- **路径：** /sys/kernel/debug/<子系统>/boot_core
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 boot_core（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:633
- **相关内核符号：** debugfs_create_u32

### boot_params

- **路径：** /sys/kernel/debug/<子系统>/boot_params
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 boot_params（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/kdebugfs.c:170
- **相关内核符号：** debugfs_create_dir

### boot_voltage

- **路径：** /sys/kernel/debug/<子系统>/boot_voltage
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 boot_voltage（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:349
- **相关内核符号：** debugfs_create_file

### booted

- **路径：** /sys/kernel/debug/<子系统>/booted
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 booted（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/cirrus/cs_dsp.c:547
- **相关内核符号：** debugfs_create_bool

### bootloader_version

- **路径：** /sys/kernel/debug/<子系统>/bootloader_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bootloader_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/corsair-cpro.c:584
- **相关内核符号：** debugfs_create_file

### bootlog

- **路径：** /sys/kernel/debug/<子系统>/bootlog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bootlog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/qaic/qaic_debugfs.c:108
- **相关内核符号：** debugfs_create_file

### bootrom

- **路径：** /sys/kernel/debug/<子系统>/bootrom
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bootrom（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/ralink/bootrom.c:25
- **相关内核符号：** debugfs_create_file

### bp_stats

- **路径：** /sys/kernel/debug/<子系统>/bp_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bp_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/freescale/dpaa2/dpaa2-eth-debugfs.c:189
- **相关内核符号：** debugfs_create_file

### bpf_bind_accept

- **路径：** /sys/kernel/debug/<子系统>/bpf_bind_accept
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_bind_accept（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:605
- **相关内核符号：** debugfs_create_bool

### bpf_bind_verifier_accept

- **路径：** /sys/kernel/debug/<子系统>/bpf_bind_verifier_accept
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_bind_verifier_accept（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:610
- **相关内核符号：** debugfs_create_bool

### bpf_bind_verifier_delay

- **路径：** /sys/kernel/debug/<子系统>/bpf_bind_verifier_delay
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_bind_verifier_delay（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:607
- **相关内核符号：** debugfs_create_u32

### bpf_bound_progs

- **路径：** /sys/kernel/debug/<子系统>/bpf_bound_progs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_bound_progs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:594
- **相关内核符号：** debugfs_create_dir

### bpf_map_accept

- **路径：** /sys/kernel/debug/<子系统>/bpf_map_accept
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_map_accept（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:648
- **相关内核符号：** debugfs_create_bool

### bpf_offloaded_id

- **路径：** /sys/kernel/debug/<子系统>/bpf_offloaded_id
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_offloaded_id（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:632
- **相关内核符号：** debugfs_create_u32

### bpf_tc_accept

- **路径：** /sys/kernel/debug/<子系统>/bpf_tc_accept
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_tc_accept（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:636
- **相关内核符号：** debugfs_create_bool

### bpf_tc_non_bound_accept

- **路径：** /sys/kernel/debug/<子系统>/bpf_tc_non_bound_accept
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_tc_non_bound_accept（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:638
- **相关内核符号：** debugfs_create_bool

### bpf_xdpdrv_accept

- **路径：** /sys/kernel/debug/<子系统>/bpf_xdpdrv_accept
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_xdpdrv_accept（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:641
- **相关内核符号：** debugfs_create_bool

### bpf_xdpoffload_accept

- **路径：** /sys/kernel/debug/<子系统>/bpf_xdpoffload_accept
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpf_xdpoffload_accept（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:644
- **相关内核符号：** debugfs_create_bool

### bpmp

- **路径：** /sys/kernel/debug/<子系统>/bpmp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bpmp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/tegra/bpmp-debugfs.c:783
- **相关内核符号：** debugfs_create_dir

### break_health

- **路径：** /sys/kernel/debug/<子系统>/break_health
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 break_health（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/health.c:206
- **相关内核符号：** debugfs_create_file

### bridge

- **路径：** /sys/kernel/debug/<子系统>/bridge
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bridge（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/esw/bridge_debugfs.c:82
- **相关内核符号：** debugfs_create_dir

### bridges

- **路径：** /sys/kernel/debug/<子系统>/bridges
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bridges（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_bridge.c:1495
- **相关内核符号：** debugfs_create_file

### bridges

- **路径：** /sys/kernel/debug/<子系统>/bridges
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bridges（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_bridge.c:1502
- **相关内核符号：** debugfs_create_file

### bt_ant_diversity

- **路径：** /sys/kernel/debug/<子系统>/bt_ant_diversity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bt_ant_diversity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1441
- **相关内核符号：** debugfs_create_file

### btcoex

- **路径：** /sys/kernel/debug/<子系统>/btcoex
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 btcoex（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2610
- **相关内核符号：** debugfs_create_file

### btcoex

- **路径：** /sys/kernel/debug/<子系统>/btcoex
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 btcoex（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1443
- **相关内核符号：** debugfs_create_file

### btt

- **路径：** /sys/kernel/debug/<子系统>/btt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 btt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:1705
- **相关内核符号：** debugfs_create_dir

### buf_size

- **路径：** /sys/kernel/debug/<子系统>/buf_size
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 buf_size（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpio-sloppy-logic-analyzer.c:292
- **相关内核符号：** debugfs_create_file_unsafe

### buffer_objects

- **路径：** /sys/kernel/debug/<子系统>/buffer_objects
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 buffer_objects（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/ttm/ttm_device.c:117
- **相关内核符号：** debugfs_create_atomic_t

### bufinfo

- **路径：** /sys/kernel/debug/<子系统>/bufinfo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bufinfo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma-buf/dma-buf.c:1693
- **相关内核符号：** debugfs_create_file

### bypass_count

- **路径：** /sys/kernel/debug/<子系统>/bypass_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bypass_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:5558
- **相关内核符号：** debugfs_create_u32

### bypass_vcmdq

- **路径：** /sys/kernel/debug/<子系统>/bypass_vcmdq
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bypass_vcmdq（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/arm/arm-smmu-v3/tegra241-cmdqv.c:1026
- **相关内核符号：** debugfs_create_bool

### bytes

- **路径：** /sys/kernel/debug/<子系统>/bytes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 bytes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/mlx5/net/debug.c:91
- **相关内核符号：** debugfs_create_file

### c2

- **路径：** /sys/kernel/debug/<子系统>/c2
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 c2（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:646
- **相关内核符号：** debugfs_create_dir

### c8sectpfe

- **路径：** /sys/kernel/debug/<子系统>/c8sectpfe
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 c8sectpfe（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/st/sti/c8sectpfe/c8sectpfe-debugfs.c:236
- **相关内核符号：** debugfs_create_dir

### ca8210

- **路径：** /sys/kernel/debug/<子系统>/ca8210
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ca8210（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ieee802154/ca8210.c:2949
- **相关内核符号：** debugfs_create_symlink

### cache_bypass

- **路径：** /sys/kernel/debug/<子系统>/cache_bypass
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cache_bypass（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:624
- **相关内核符号：** debugfs_create_file

### cache_dirty

- **路径：** /sys/kernel/debug/<子系统>/cache_dirty
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cache_dirty（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:622
- **相关内核符号：** debugfs_create_bool

### cache_only

- **路径：** /sys/kernel/debug/<子系统>/cache_only
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cache_only（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:620
- **相关内核符号：** debugfs_create_file

### caif_serial

- **路径：** /sys/kernel/debug/<子系统>/caif_serial
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 caif_serial（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/caif/caif_serial.c:427
- **相关内核符号：** debugfs_create_dir

### cal_data

- **路径：** /sys/kernel/debug/<子系统>/cal_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cal_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2577
- **相关内核符号：** debugfs_create_file

### calibration_table_dump

- **路径：** /sys/kernel/debug/<子系统>/calibration_table_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 calibration_table_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/adc/ad9467.c:1169
- **相关内核符号：** debugfs_create_file

### call

- **路径：** /sys/kernel/debug/<子系统>/call
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 call（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/huawei-wmi.c:689
- **相关内核符号：** debugfs_create_file

### call

- **路径：** /sys/kernel/debug/<子系统>/call
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 call（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1395
- **相关内核符号：** debugfs_create_file

### callback_history

- **路径：** /sys/kernel/debug/<子系统>/callback_history
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 callback_history（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:631
- **相关内核符号：** debugfs_create_file

### callthunks

- **路径：** /sys/kernel/debug/<子系统>/callthunks
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 callthunks（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/callthunks.c:372
- **相关内核符号：** debugfs_create_dir

### can_hibernate

- **路径：** /sys/kernel/debug/<子系统>/can_hibernate
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 can_hibernate（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/codecs/cs35l56.c:959
- **相关内核符号：** debugfs_create_bool

### cap_flags

- **路径：** /sys/kernel/debug/<子系统>/cap_flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cap_flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:660
- **相关内核符号：** debugfs_create_file

### cap_regs

- **路径：** /sys/kernel/debug/<子系统>/cap_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cap_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/hpre/hpre_main.c:1157
- **相关内核符号：** debugfs_create_file

### cap_regs

- **路径：** /sys/kernel/debug/<子系统>/cap_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cap_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/sec2/sec_main.c:975
- **相关内核符号：** debugfs_create_file

### cap_regs

- **路径：** /sys/kernel/debug/<子系统>/cap_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cap_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/zip/zip_main.c:962
- **相关内核符号：** debugfs_create_file

### capabilities

- **路径：** /sys/kernel/debug/<子系统>/capabilities
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 capabilities（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/spi-nor/debugfs.c:250
- **相关内核符号：** debugfs_create_file

### capabilities

- **路径：** /sys/kernel/debug/<子系统>/capabilities
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 capabilities（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mfd/intel-lpss.c:156
- **相关内核符号：** debugfs_create_x32

### capability

- **路径：** /sys/kernel/debug/<子系统>/capability
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 capability（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/pmbus_core.c:3712
- **相关内核符号：** debugfs_create_file

### capability

- **路径：** /sys/kernel/debug/<子系统>/capability
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 capability（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/amd/debugfs.c:377
- **相关内核符号：** debugfs_create_file

### caps

- **路径：** /sys/kernel/debug/<子系统>/caps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 caps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:355
- **相关内核符号：** debugfs_create_file

### caps

- **路径：** /sys/kernel/debug/<子系统>/caps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 caps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1727
- **相关内核符号：** debugfs_create_file

### caps

- **路径：** /sys/kernel/debug/<子系统>/caps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 caps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:448
- **相关内核符号：** debugfs_create_file

### caps

- **路径：** /sys/kernel/debug/<子系统>/caps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 caps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:469
- **相关内核符号：** debugfs_create_file

### caps2

- **路径：** /sys/kernel/debug/<子系统>/caps2
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 caps2（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:356
- **相关内核符号：** debugfs_create_file

### capture

- **路径：** /sys/kernel/debug/<子系统>/capture
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 capture（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/renesas/rcar/debugfs.c:90
- **相关内核符号：** debugfs_create_file

### capture

- **路径：** /sys/kernel/debug/<子系统>/capture
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 capture（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpio-sloppy-logic-analyzer.c:293
- **相关内核符号：** debugfs_create_file_unsafe

### carveout_memories

- **路径：** /sys/kernel/debug/<子系统>/carveout_memories
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 carveout_memories（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/remoteproc_debugfs.c:415
- **相关内核符号：** debugfs_create_file

### category

- **路径：** /sys/kernel/debug/<子系统>/category
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 category（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1409
- **相关内核符号：** debugfs_create_u32

### cc_config

- **路径：** /sys/kernel/debug/<子系统>/cc_config
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cc_config（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/bnxt_re/debugfs.c:361
- **相关内核符号：** debugfs_create_dir

### cc_params

- **路径：** /sys/kernel/debug/<子系统>/cc_params
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cc_params（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/cong.c:458
- **相关内核符号：** debugfs_create_dir

### ccin

- **路径：** /sys/kernel/debug/<子系统>/ccin
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ccin（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/ibm-cffps.c:570
- **相关内核符号：** debugfs_create_file

### ccree

- **路径：** /sys/kernel/debug/<子系统>/ccree
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ccree（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/ccree/cc_debugfs.c:55
- **相关内核符号：** debugfs_create_dir

### cec

- **路径：** /sys/kernel/debug/<子系统>/cec
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cec（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/cec/core/cec-core.c:415
- **相关内核符号：** debugfs_create_dir

### cec

- **路径：** /sys/kernel/debug/<子系统>/cec
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cec（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/cec.c:491
- **相关内核符号：** debugfs_create_dir

### ceph

- **路径：** /sys/kernel/debug/<子系统>/ceph
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ceph（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/ceph/debugfs.c:405
- **相关内核符号：** debugfs_create_dir

### cfg

- **路径：** /sys/kernel/debug/<子系统>/cfg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cfg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/lenovo/ideapad-laptop.c:557
- **相关内核符号：** debugfs_create_file

### cgn_buffer

- **路径：** /sys/kernel/debug/<子系统>/cgn_buffer
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cgn_buffer（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6107
- **相关内核符号：** debugfs_create_file

### ch_stats

- **路径：** /sys/kernel/debug/<子系统>/ch_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ch_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/freescale/dpaa2/dpaa2-eth-debugfs.c:186
- **相关内核符号：** debugfs_create_file

### channels

- **路径：** /sys/kernel/debug/<子系统>/channels
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 channels（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/pxa_dma.c:354
- **相关内核符号：** debugfs_create_dir

### channels

- **路径：** /sys/kernel/debug/<子系统>/channels
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 channels（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1273
- **相关内核符号：** debugfs_create_dir

### channels

- **路径：** /sys/kernel/debug/<子系统>/channels
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 channels（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mhi/host/debugfs.c:388
- **相关内核符号：** debugfs_create_file

### charger

- **路径：** /sys/kernel/debug/<子系统>/charger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 charger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/power/supply/da9030_battery.c:180
- **相关内核符号：** debugfs_create_file

### check_wx_pages

- **路径：** /sys/kernel/debug/<子系统>/check_wx_pages
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 check_wx_pages（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/ptdump.c:207
- **相关内核符号：** debugfs_create_file

### checksums_failed

- **路径：** /sys/kernel/debug/<子系统>/checksums_failed
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 checksums_failed（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/blockcheck.c:251
- **相关内核符号：** debugfs_create_file

### chip_config

- **路径：** /sys/kernel/debug/<子系统>/chip_config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chip_config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:601
- **相关内核符号：** debugfs_create_file

### chip_family

- **路径：** /sys/kernel/debug/<子系统>/chip_family
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chip_family（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:688
- **相关内核符号：** debugfs_create_x32

### chip_id

- **路径：** /sys/kernel/debug/<子系统>/chip_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chip_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2563
- **相关内核符号：** debugfs_create_file

### chip_reset

- **路径：** /sys/kernel/debug/<子系统>/chip_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chip_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7921/debugfs.c:288
- **相关内核符号：** debugfs_create_file

### chip_reset

- **路径：** /sys/kernel/debug/<子系统>/chip_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chip_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7925/debugfs.c:313
- **相关内核符号：** debugfs_create_file

### chk_fastmap

- **路径：** /sys/kernel/debug/<子系统>/chk_fastmap
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chk_fastmap（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:615
- **相关内核符号：** debugfs_create_file

### chk_gen

- **路径：** /sys/kernel/debug/<子系统>/chk_gen
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chk_gen（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:609
- **相关内核符号：** debugfs_create_file

### chk_io

- **路径：** /sys/kernel/debug/<子系统>/chk_io
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chk_io（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:612
- **相关内核符号：** debugfs_create_file

### chunk_order

- **路径：** /sys/kernel/debug/<子系统>/chunk_order
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 chunk_order（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_perf.c:1371
- **相关内核符号：** debugfs_create_u8

### cio

- **路径：** /sys/kernel/debug/<子系统>/cio
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cio（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/cio/cio_debugfs.c:19
- **相关内核符号：** debugfs_create_dir

### class_capabilities

- **路径：** /sys/kernel/debug/<子系统>/class_capabilities
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 class_capabilities（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/hfi/hfi.c:509
- **相关内核符号：** debugfs_create_file

### classes

- **路径：** /sys/kernel/debug/<子系统>/classes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 classes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zsmalloc.c:621
- **相关内核符号：** debugfs_create_file

### classifier

- **路径：** /sys/kernel/debug/<子系统>/classifier
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 classifier（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:644
- **相关内核符号：** debugfs_create_dir

### clear

- **路径：** /sys/kernel/debug/<子系统>/clear
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clear（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:510
- **相关内核符号：** debugfs_create_file

### clear_fault

- **路径：** /sys/kernel/debug/<子系统>/clear_fault
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clear_fault（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:355
- **相关内核符号：** debugfs_create_file

### clear_poison

- **路径：** /sys/kernel/debug/<子系统>/clear_poison
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clear_poison（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/core/region.c:3825
- **相关内核符号：** debugfs_create_file

### clear_poison

- **路径：** /sys/kernel/debug/<子系统>/clear_poison
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clear_poison（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/mem.c:137
- **相关内核符号：** debugfs_create_file

### clear_stats

- **路径：** /sys/kernel/debug/<子系统>/clear_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clear_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/xfs/scrub/stats.c:341
- **相关内核符号：** debugfs_create_file

### clear_warn_once

- **路径：** /sys/kernel/debug/<子系统>/clear_warn_once
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clear_warn_once（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/panic.c:969
- **相关内核符号：** debugfs_create_file_unsafe

### client_options

- **路径：** /sys/kernel/debug/<子系统>/client_options
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 client_options（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/ceph/debugfs.c:448
- **相关内核符号：** debugfs_create_file

### clients

- **路径：** /sys/kernel/debug/<子系统>/clients
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clients（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/staging/vc04_services/interface/vchiq_arm/vchiq_debugfs.c:127
- **相关内核符号：** debugfs_create_dir

### clients

- **路径：** /sys/kernel/debug/<子系统>/clients
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clients（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/tegra-smmu.c:1096
- **相关内核符号：** debugfs_create_file

### clk

- **路径：** /sys/kernel/debug/<子系统>/clk
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3812
- **相关内核符号：** debugfs_create_dir

### clk

- **路径：** /sys/kernel/debug/<子系统>/clk
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/core.c:107
- **相关内核符号：** debugfs_create_file

### clk_accuracy

- **路径：** /sys/kernel/debug/<子系统>/clk_accuracy
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_accuracy（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3716
- **相关内核符号：** debugfs_create_ulong

### clk_ctrl

- **路径：** /sys/kernel/debug/<子系统>/clk_ctrl
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_ctrl（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_hw_sspp.c:681
- **相关内核符号：** debugfs_create_u32

### clk_dump

- **路径：** /sys/kernel/debug/<子系统>/clk_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3816
- **相关内核符号：** debugfs_create_file

### clk_duty_cycle

- **路径：** /sys/kernel/debug/<子系统>/clk_duty_cycle
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_duty_cycle（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3724
- **相关内核符号：** debugfs_create_file

### clk_enable_count

- **路径：** /sys/kernel/debug/<子系统>/clk_enable_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_enable_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3721
- **相关内核符号：** debugfs_create_u32

### clk_flags

- **路径：** /sys/kernel/debug/<子系统>/clk_flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3719
- **相关内核符号：** debugfs_create_file

### clk_gate

- **路径：** /sys/kernel/debug/<子系统>/clk_gate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_gate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1960
- **相关内核符号：** debugfs_create_file

### clk_max_rate

- **路径：** /sys/kernel/debug/<子系统>/clk_max_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_max_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3715
- **相关内核符号：** debugfs_create_file

### clk_min_rate

- **路径：** /sys/kernel/debug/<子系统>/clk_min_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_min_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3714
- **相关内核符号：** debugfs_create_file

### clk_notifier_count

- **路径：** /sys/kernel/debug/<子系统>/clk_notifier_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_notifier_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3723
- **相关内核符号：** debugfs_create_u32

### clk_orphan_dump

- **路径：** /sys/kernel/debug/<子系统>/clk_orphan_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_orphan_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3820
- **相关内核符号：** debugfs_create_file

### clk_orphan_summary

- **路径：** /sys/kernel/debug/<子系统>/clk_orphan_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_orphan_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3818
- **相关内核符号：** debugfs_create_file

### clk_parent

- **路径：** /sys/kernel/debug/<子系统>/clk_parent
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_parent（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3731
- **相关内核符号：** debugfs_create_file

### clk_parent

- **路径：** /sys/kernel/debug/<子系统>/clk_parent
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_parent（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3736
- **相关内核符号：** debugfs_create_file

### clk_phase

- **路径：** /sys/kernel/debug/<子系统>/clk_phase
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_phase（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3717
- **相关内核符号：** debugfs_create_file

### clk_possible_parents

- **路径：** /sys/kernel/debug/<子系统>/clk_possible_parents
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_possible_parents（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3740
- **相关内核符号：** debugfs_create_file

### clk_prepare_count

- **路径：** /sys/kernel/debug/<子系统>/clk_prepare_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_prepare_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3720
- **相关内核符号：** debugfs_create_u32

### clk_prepare_enable

- **路径：** /sys/kernel/debug/<子系统>/clk_prepare_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_prepare_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3727
- **相关内核符号：** debugfs_create_file

### clk_protect_count

- **路径：** /sys/kernel/debug/<子系统>/clk_protect_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_protect_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3722
- **相关内核符号：** debugfs_create_u32

### clk_rate

- **路径：** /sys/kernel/debug/<子系统>/clk_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3712
- **相关内核符号：** debugfs_create_file

### clk_summary

- **路径：** /sys/kernel/debug/<子系统>/clk_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clk_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk.c:3814
- **相关内核符号：** debugfs_create_file

### clks

- **路径：** /sys/kernel/debug/<子系统>/clks
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clks（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/amlogic/meson-clk-measure.c:955
- **相关内核符号：** debugfs_create_dir

### clock

- **路径：** /sys/kernel/debug/<子系统>/clock
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clock（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:358
- **相关内核符号：** debugfs_create_file_unsafe

### clock_latency_ns

- **路径：** /sys/kernel/debug/<子系统>/clock_latency_ns
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 clock_latency_ns（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:160
- **相关内核符号：** debugfs_create_ulong

### closures

- **路径：** /sys/kernel/debug/<子系统>/closures
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 closures（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/closure.c:292
- **相关内核符号：** debugfs_create_file

### cma

- **路径：** /sys/kernel/debug/<子系统>/cma
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cma（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:205
- **相关内核符号：** debugfs_create_dir

### cmd

- **路径：** /sys/kernel/debug/<子系统>/cmd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cmd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/cmd.c:1601
- **相关内核符号：** debugfs_create_dir

### cmd

- **路径：** /sys/kernel/debug/<子系统>/cmd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cmd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1164
- **相关内核符号：** debugfs_create_file

### cmd

- **路径：** /sys/kernel/debug/<子系统>/cmd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cmd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/olpc/olpc-ec.c:335
- **相关内核符号：** debugfs_create_file

### cmdbuf

- **路径：** /sys/kernel/debug/<子系统>/cmdbuf
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cmdbuf（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/amd/debugfs.c:379
- **相关内核符号：** debugfs_create_file

### cnt

- **路径：** /sys/kernel/debug/<子系统>/cnt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cnt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4847
- **相关内核符号：** debugfs_create_file

### coda

- **路径：** /sys/kernel/debug/<子系统>/coda
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 coda（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/chips-media/coda/coda-common.c:3240
- **相关内核符号：** debugfs_create_dir

### code_mode

- **路径：** /sys/kernel/debug/<子系统>/code_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 code_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4830
- **相关内核符号：** debugfs_create_file

### coherent

- **路径：** /sys/kernel/debug/<子系统>/coherent
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 coherent（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/ccree/cc_debugfs.c:81
- **相关内核符号：** debugfs_create_bool

### command

- **路径：** /sys/kernel/debug/<子系统>/command
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 command（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_mipi_dbi.c:1512
- **相关内核符号：** debugfs_create_file

### command

- **路径：** /sys/kernel/debug/<子系统>/command
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 command（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/i40e/i40e_debugfs.c:1721
- **相关内核符号：** debugfs_create_file

### command

- **路径：** /sys/kernel/debug/<子系统>/command
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 command（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:346
- **相关内核符号：** debugfs_create_file

### command

- **路径：** /sys/kernel/debug/<子系统>/command
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 command（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/testing/command.c:196
- **相关内核符号：** debugfs_create_file

### command

- **路径：** /sys/kernel/debug/<子系统>/command
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 command（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/ucsi/debugfs.c:118
- **相关内核符号：** debugfs_create_file

### command

- **路径：** /sys/kernel/debug/<子系统>/command
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 command（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1387
- **相关内核符号：** debugfs_create_u16

### command_type

- **路径：** /sys/kernel/debug/<子系统>/command_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 command_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:347
- **相关内核符号：** debugfs_create_file

### commands

- **路径：** /sys/kernel/debug/<子系统>/commands
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 commands（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:227
- **相关内核符号：** debugfs_create_dir

### commit

- **路径：** /sys/kernel/debug/<子系统>/commit
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 commit（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:166
- **相关内核符号：** debugfs_create_file

### comms

- **路径：** /sys/kernel/debug/<子系统>/comms
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 comms（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/dlm/debug_fs.c:818
- **相关内核符号：** debugfs_create_dir

### complete_frames

- **路径：** /sys/kernel/debug/<子系统>/complete_frames
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 complete_frames（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:224
- **相关内核符号：** debugfs_create_ulong

### completed_events

- **路径：** /sys/kernel/debug/<子系统>/completed_events
- **类型：** debugfs（xul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 completed_events（debugfs_create_xul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/atmel-mci.c:617
- **相关内核符号：** debugfs_create_xul

### completed_events

- **路径：** /sys/kernel/debug/<子系统>/completed_events
- **类型：** debugfs（xul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 completed_events（debugfs_create_xul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/dw_mmc.c:183
- **相关内核符号：** debugfs_create_xul

### components

- **路径：** /sys/kernel/debug/<子系统>/components
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 components（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-core.c:222
- **相关内核符号：** debugfs_create_file

### compression

- **路径：** /sys/kernel/debug/<子系统>/compression
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 compression（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:183
- **相关内核符号：** debugfs_create_file

### config

- **路径：** /sys/kernel/debug/<子系统>/config
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 config（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:155
- **相关内核符号：** debugfs_create_dir

### config

- **路径：** /sys/kernel/debug/<子系统>/config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_heartbeat_dbgfs.c:210
- **相关内核符号：** debugfs_create_file

### config

- **路径：** /sys/kernel/debug/<子系统>/config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_transport_debug.c:206
- **相关内核符号：** debugfs_create_file

### config

- **路径：** /sys/kernel/debug/<子系统>/config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/pds/debugfs.c:261
- **相关内核符号：** debugfs_create_file

### config_blob

- **路径：** /sys/kernel/debug/<子系统>/config_blob
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 config_blob（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:588
- **相关内核符号：** debugfs_create_file

### conn_info_max_age

- **路径：** /sys/kernel/debug/<子系统>/conn_info_max_age
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 conn_info_max_age（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:340
- **相关内核符号：** debugfs_create_file

### conn_info_min_age

- **路径：** /sys/kernel/debug/<子系统>/conn_info_min_age
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 conn_info_min_age（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:338
- **相关内核符号：** debugfs_create_file

### conn_latency

- **路径：** /sys/kernel/debug/<子系统>/conn_latency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 conn_latency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1234
- **相关内核符号：** debugfs_create_file

### conn_max_interval

- **路径：** /sys/kernel/debug/<子系统>/conn_max_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 conn_max_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1232
- **相关内核符号：** debugfs_create_file

### conn_min_interval

- **路径：** /sys/kernel/debug/<子系统>/conn_min_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 conn_min_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1230
- **相关内核符号：** debugfs_create_file

### connections

- **路径：** /sys/kernel/debug/<子系统>/connections
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 connections（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:475
- **相关内核符号：** debugfs_create_dir

### conservative_time_ms

- **路径：** /sys/kernel/debug/<子系统>/conservative_time_ms
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 conservative_time_ms（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/hiperdispatch.c:402
- **相关内核符号：** debugfs_create_file

### console_interval

- **路径：** /sys/kernel/debug/<子系统>/console_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 console_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/broadcom/brcm80211/brcmfmac/pcie.c:2391
- **相关内核符号：** debugfs_create_file

### console_interval

- **路径：** /sys/kernel/debug/<子系统>/console_interval
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 console_interval（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/broadcom/brcm80211/brcmfmac/sdio.c:3230
- **相关内核符号：** debugfs_create_u32

### console_log

- **路径：** /sys/kernel/debug/<子系统>/console_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 console_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/cros_ec_debugfs.c:378
- **相关内核符号：** debugfs_create_file

### constraint_flags

- **路径：** /sys/kernel/debug/<子系统>/constraint_flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 constraint_flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:1874
- **相关内核符号：** debugfs_create_file

### contexts

- **路径：** /sys/kernel/debug/<子系统>/contexts
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 contexts（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:254
- **相关内核符号：** debugfs_create_dir

### control

- **路径：** /sys/kernel/debug/<子系统>/control
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 control（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_tl_debugfs.c:713
- **相关内核符号：** debugfs_create_file

### control

- **路径：** /sys/kernel/debug/<子系统>/control
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 control（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs_crc.c:378
- **相关内核符号：** debugfs_create_file

### control

- **路径：** /sys/kernel/debug/<子系统>/control
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 control（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:581
- **相关内核符号：** debugfs_create_file

### control

- **路径：** /sys/kernel/debug/<子系统>/control
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 control（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/dynamic_debug.c:1395
- **相关内核符号：** debugfs_create_file

### controls

- **路径：** /sys/kernel/debug/<子系统>/controls
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 controls（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/cirrus/cs_dsp.c:556
- **相关内核符号：** debugfs_create_file

### cooling_devices

- **路径：** /sys/kernel/debug/<子系统>/cooling_devices
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cooling_devices（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:184
- **相关内核符号：** debugfs_create_dir

### core

- **路径：** /sys/kernel/debug/<子系统>/core
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 core（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:231
- **相关内核符号：** debugfs_create_file

### core_clk_rate

- **路径：** /sys/kernel/debug/<子系统>/core_clk_rate
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 core_clk_rate（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:474
- **相关内核符号：** debugfs_create_u64

### core_irq

- **路径：** /sys/kernel/debug/<子系统>/core_irq
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 core_irq（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_hw_interrupts.c:676
- **相关内核符号：** debugfs_create_file

### core_perf

- **路径：** /sys/kernel/debug/<子系统>/core_perf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 core_perf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:470
- **相关内核符号：** debugfs_create_dir

### coredump

- **路径：** /sys/kernel/debug/<子系统>/coredump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 coredump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/remoteproc_debugfs.c:417
- **相关内核符号：** debugfs_create_file

### coreindexonchip

- **路径：** /sys/kernel/debug/<子系统>/coreindexonchip
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 coreindexonchip（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:425
- **相关内核符号：** debugfs_create_u32

### coresight_cpu_debug

- **路径：** /sys/kernel/debug/<子系统>/coresight_cpu_debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 coresight_cpu_debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwtracing/coresight/coresight-cpu-debug.c:536
- **相关内核符号：** debugfs_create_dir

### cost

- **路径：** /sys/kernel/debug/<子系统>/cost
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cost（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:97
- **相关内核符号：** debugfs_create_file

### count

- **路径：** /sys/kernel/debug/<子系统>/count
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_pingpong.c:358
- **相关内核符号：** debugfs_create_atomic_t

### count

- **路径：** /sys/kernel/debug/<子系统>/count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm/mach-omap2/pm-debug.c:231
- **相关内核符号：** debugfs_create_file

### count

- **路径：** /sys/kernel/debug/<子系统>/count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:172
- **相关内核符号：** debugfs_create_file

### count

- **路径：** /sys/kernel/debug/<子系统>/count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/shrinker_debug.c:186
- **相关内核符号：** debugfs_create_file

### count

- **路径：** /sys/kernel/debug/<子系统>/count
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_msi_test.c:297
- **相关内核符号：** debugfs_create_file_unsafe

### count_cache_flush

- **路径：** /sys/kernel/debug/<子系统>/count_cache_flush
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_cache_flush（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:769
- **相关内核符号：** debugfs_create_file_unsafe

### count_threshold

- **路径：** /sys/kernel/debug/<子系统>/count_threshold
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_threshold（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/page_owner.c:972
- **相关内核符号：** debugfs_create_file

### count_transfer_dma

- **路径：** /sys/kernel/debug/<子系统>/count_transfer_dma
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_transfer_dma（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-bcm2835.c:187
- **相关内核符号：** debugfs_create_u64

### count_transfer_irq

- **路径：** /sys/kernel/debug/<子系统>/count_transfer_irq
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_transfer_irq（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-bcm2835.c:183
- **相关内核符号：** debugfs_create_u64

### count_transfer_irq

- **路径：** /sys/kernel/debug/<子系统>/count_transfer_irq
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_transfer_irq（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-bcm2835aux.c:121
- **相关内核符号：** debugfs_create_u64

### count_transfer_irq_after_poll

- **路径：** /sys/kernel/debug/<子系统>/count_transfer_irq_after_poll
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_transfer_irq_after_poll（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-bcm2835aux.c:123
- **相关内核符号：** debugfs_create_u64

### count_transfer_irq_after_polling

- **路径：** /sys/kernel/debug/<子系统>/count_transfer_irq_after_polling
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_transfer_irq_after_polling（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-bcm2835.c:185
- **相关内核符号：** debugfs_create_u64

### count_transfer_polling

- **路径：** /sys/kernel/debug/<子系统>/count_transfer_polling
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_transfer_polling（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-bcm2835.c:181
- **相关内核符号：** debugfs_create_u64

### count_transfer_polling

- **路径：** /sys/kernel/debug/<子系统>/count_transfer_polling
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 count_transfer_polling（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-bcm2835aux.c:119
- **相关内核符号：** debugfs_create_u64

### counter_enable

- **路径：** /sys/kernel/debug/<子系统>/counter_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 counter_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/dwc/pcie-designware-debugfs.c:633
- **相关内核符号：** debugfs_create_file

### counter_value

- **路径：** /sys/kernel/debug/<子系统>/counter_value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 counter_value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/dwc/pcie-designware-debugfs.c:631
- **相关内核符号：** debugfs_create_file

### counters

- **路径：** /sys/kernel/debug/<子系统>/counters
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 counters（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2936
- **相关内核符号：** debugfs_create_dir

### counters

- **路径：** /sys/kernel/debug/<子系统>/counters
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 counters（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/silabs/wfx/debug.c:324
- **相关内核符号：** debugfs_create_file

### counters

- **路径：** /sys/kernel/debug/<子系统>/counters
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 counters（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/st/cw1200/debug.c:373
- **相关内核符号：** debugfs_create_file

### counters

- **路径：** /sys/kernel/debug/<子系统>/counters
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 counters（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2436
- **相关内核符号：** debugfs_create_file

### cpa_stats

- **路径：** /sys/kernel/debug/<子系统>/cpa_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpa_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/pat/set_memory.c:208
- **相关内核符号：** debugfs_create_file

### cpqhp

- **路径：** /sys/kernel/debug/<子系统>/cpqhp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpqhp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/hotplug/cpqphp_sysfs.c:188
- **相关内核符号：** debugfs_create_dir

### cpt

- **路径：** /sys/kernel/debug/<子系统>/cpt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3923
- **相关内核符号：** debugfs_create_dir

### cpt1

- **路径：** /sys/kernel/debug/<子系统>/cpt1
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt1（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3928
- **相关内核符号：** debugfs_create_dir

### cpt_ae_sts

- **路径：** /sys/kernel/debug/<子系统>/cpt_ae_sts
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt_ae_sts（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3937
- **相关内核符号：** debugfs_create_file

### cpt_engines_info

- **路径：** /sys/kernel/debug/<子系统>/cpt_engines_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt_engines_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3943
- **相关内核符号：** debugfs_create_file

### cpt_err_info

- **路径：** /sys/kernel/debug/<子系统>/cpt_err_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt_err_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3947
- **相关内核符号：** debugfs_create_file

### cpt_ie_sts

- **路径：** /sys/kernel/debug/<子系统>/cpt_ie_sts
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt_ie_sts（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3941
- **相关内核符号：** debugfs_create_file

### cpt_lfs_info

- **路径：** /sys/kernel/debug/<子系统>/cpt_lfs_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt_lfs_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3945
- **相关内核符号：** debugfs_create_file

### cpt_pc

- **路径：** /sys/kernel/debug/<子系统>/cpt_pc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt_pc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3935
- **相关内核符号：** debugfs_create_file

### cpt_se_sts

- **路径：** /sys/kernel/debug/<子系统>/cpt_se_sts
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpt_se_sts（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3939
- **相关内核符号：** debugfs_create_file

### cpu_clamp

- **路径：** /sys/kernel/debug/<子系统>/cpu_clamp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpu_clamp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel_ips.c:1267
- **相关内核符号：** debugfs_create_file

### cpu_power

- **路径：** /sys/kernel/debug/<子系统>/cpu_power
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpu_power（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel_ips.c:1266
- **相关内核符号：** debugfs_create_file

### cpu_stats

- **路径：** /sys/kernel/debug/<子系统>/cpu_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpu_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/freescale/dpaa2/dpaa2-eth-debugfs.c:180
- **相关内核符号：** debugfs_create_file

### cpu_temp

- **路径：** /sys/kernel/debug/<子系统>/cpu_temp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpu_temp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel_ips.c:1265
- **相关内核符号：** debugfs_create_file

### cpus

- **路径：** /sys/kernel/debug/<子系统>/cpus
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpus（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/cpu/debugfs.c:94
- **相关内核符号：** debugfs_create_dir

### cpus

- **路径：** /sys/kernel/debug/<子系统>/cpus
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cpus（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:133
- **相关内核符号：** debugfs_create_file

### cq

- **路径：** /sys/kernel/debug/<子系统>/cq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:142
- **相关内核符号：** debugfs_create_dir

### cq

- **路径：** /sys/kernel/debug/<子系统>/cq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:167
- **相关内核符号：** debugfs_create_dir

### cq

- **路径：** /sys/kernel/debug/<子系统>/cq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3939
- **相关内核符号：** debugfs_create_dir

### cq_base_pa

- **路径：** /sys/kernel/debug/<子系统>/cq_base_pa
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_base_pa（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:126
- **相关内核符号：** debugfs_create_x64

### cq_base_pa

- **路径：** /sys/kernel/debug/<子系统>/cq_base_pa
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_base_pa（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:132
- **相关内核符号：** debugfs_create_x64

### cq_budget

- **路径：** /sys/kernel/debug/<子系统>/cq_budget
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_budget（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2335
- **相关内核符号：** debugfs_create_u32

### cq_budget

- **路径：** /sys/kernel/debug/<子系统>/cq_budget
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_budget（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2796
- **相关内核符号：** debugfs_create_u32

### cq_ctx

- **路径：** /sys/kernel/debug/<子系统>/cq_ctx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_ctx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2759
- **相关内核符号：** debugfs_create_file

### cq_dump

- **路径：** /sys/kernel/debug/<子系统>/cq_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2339
- **相关内核符号：** debugfs_create_file

### cq_dump

- **路径：** /sys/kernel/debug/<子系统>/cq_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2798
- **相关内核符号：** debugfs_create_file

### cq_head

- **路径：** /sys/kernel/debug/<子系统>/cq_head
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_head（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2331
- **相关内核符号：** debugfs_create_u32

### cq_head

- **路径：** /sys/kernel/debug/<子系统>/cq_head
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_head（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2792
- **相关内核符号：** debugfs_create_u32

### cq_size

- **路径：** /sys/kernel/debug/<子系统>/cq_size
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_size（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:127
- **相关内核符号：** debugfs_create_x32

### cq_size

- **路径：** /sys/kernel/debug/<子系统>/cq_size
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_size（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:133
- **相关内核符号：** debugfs_create_x32

### cq_tail

- **路径：** /sys/kernel/debug/<子系统>/cq_tail
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_tail（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2333
- **相关内核符号：** debugfs_create_u32

### cq_tail

- **路径：** /sys/kernel/debug/<子系统>/cq_tail
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cq_tail（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2794
- **相关内核符号：** debugfs_create_u32

### crash

- **路径：** /sys/kernel/debug/<子系统>/crash
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crash（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/remoteproc_debugfs.c:411
- **相关内核符号：** debugfs_create_file

### crc

- **路径：** /sys/kernel/debug/<子系统>/crc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs_crc.c:376
- **相关内核符号：** debugfs_create_dir

### crc_win_update

- **路径：** /sys/kernel/debug/<子系统>/crc_win_update
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crc_win_update（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3779
- **相关内核符号：** debugfs_create_file_unsafe

### crc_win_x_end

- **路径：** /sys/kernel/debug/<子系统>/crc_win_x_end
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crc_win_x_end（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3775
- **相关内核符号：** debugfs_create_file_unsafe

### crc_win_x_start

- **路径：** /sys/kernel/debug/<子系统>/crc_win_x_start
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crc_win_x_start（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3771
- **相关内核符号：** debugfs_create_file_unsafe

### crc_win_y_end

- **路径：** /sys/kernel/debug/<子系统>/crc_win_y_end
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crc_win_y_end（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3777
- **相关内核符号：** debugfs_create_file_unsafe

### crc_win_y_start

- **路径：** /sys/kernel/debug/<子系统>/crc_win_y_start
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crc_win_y_start（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3773
- **相关内核符号：** debugfs_create_file_unsafe

### create_qos

- **路径：** /sys/kernel/debug/<子系统>/create_qos
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 create_qos（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1846
- **相关内核符号：** debugfs_create_file

### credit_dist_stats

- **路径：** /sys/kernel/debug/<子系统>/credit_dist_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 credit_dist_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1801
- **相关内核符号：** debugfs_create_file

### crw_inject

- **路径：** /sys/kernel/debug/<子系统>/crw_inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crw_inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/cio/cio_inject.c:166
- **相关内核符号：** debugfs_create_file

### crypto

- **路径：** /sys/kernel/debug/<子系统>/crypto
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 crypto（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:701
- **相关内核符号：** debugfs_create_file

### csc_blk

- **路径：** /sys/kernel/debug/<子系统>/csc_blk
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 csc_blk（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_hw_sspp.c:671
- **相关内核符号：** debugfs_create_regset32

### csi2_errors

- **路径：** /sys/kernel/debug/<子系统>/csi2_errors
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 csi2_errors（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/raspberrypi/rp1-cfe/csi2.c:538
- **相关内核符号：** debugfs_create_file

### csi2_regs

- **路径：** /sys/kernel/debug/<子系统>/csi2_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 csi2_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/raspberrypi/rp1-cfe/csi2.c:535
- **相关内核符号：** debugfs_create_file

### ct

- **路径：** /sys/kernel/debug/<子系统>/ct
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ct（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en/tc_ct.c:2199
- **相关内核符号：** debugfs_create_dir

### ctl

- **路径：** /sys/kernel/debug/<子系统>/ctl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ctl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:55
- **相关内核符号：** debugfs_create_dir

### ctlAcc

- **路径：** /sys/kernel/debug/<子系统>/ctlAcc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ctlAcc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6364
- **相关内核符号：** debugfs_create_file

### ctrl

- **路径：** /sys/kernel/debug/<子系统>/ctrl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ctrl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/xen-netback/xenbus.c:187
- **相关内核符号：** debugfs_create_file

### ctrl_param

- **路径：** /sys/kernel/debug/<子系统>/ctrl_param
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ctrl_param（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/asus-wmi.c:4705
- **相关内核符号：** debugfs_create_x32

### ctx_stats

- **路径：** /sys/kernel/debug/<子系统>/ctx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ctx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1176
- **相关内核符号：** debugfs_create_file

### cur

- **路径：** /sys/kernel/debug/<子系统>/cur
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cur（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/mr.c:844
- **相关内核符号：** debugfs_create_ulong

### curpsmode

- **路径：** /sys/kernel/debug/<子系统>/curpsmode
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 curpsmode（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:171
- **相关内核符号：** debugfs_create_u8

### curr1_crit_fault_log

- **路径：** /sys/kernel/debug/<子系统>/curr1_crit_fault_log
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 curr1_crit_fault_log（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/ltc4282.c:1687
- **相关内核符号：** debugfs_create_file_unsafe

### curr_dbg_uid0

- **路径：** /sys/kernel/debug/<子系统>/curr_dbg_uid0
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 curr_dbg_uid0（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:345
- **相关内核符号：** debugfs_create_file

### curr_dbg_uid1

- **路径：** /sys/kernel/debug/<子系统>/curr_dbg_uid1
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 curr_dbg_uid1（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:347
- **相关内核符号：** debugfs_create_file

### curr_dbg_uid2

- **路径：** /sys/kernel/debug/<子系统>/curr_dbg_uid2
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 curr_dbg_uid2（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:349
- **相关内核符号：** debugfs_create_file

### curr_regs

- **路径：** /sys/kernel/debug/<子系统>/curr_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 curr_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:344
- **相关内核符号：** debugfs_create_file

### current_kernel

- **路径：** /sys/kernel/debug/<子系统>/current_kernel
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_kernel（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/debug_pagetables.c:54
- **相关内核符号：** debugfs_create_file

### current_now

- **路径：** /sys/kernel/debug/<子系统>/current_now
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_now（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/greybus/svc.c:807
- **相关内核符号：** debugfs_create_file

### current_power_limits

- **路径：** /sys/kernel/debug/<子系统>/current_power_limits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_power_limits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmf/core.c:112
- **相关内核符号：** debugfs_create_file

### current_ps_duration

- **路径：** /sys/kernel/debug/<子系统>/current_ps_duration
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_ps_duration（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:885
- **相关内核符号：** debugfs_create_file

### current_reading

- **路径：** /sys/kernel/debug/<子系统>/current_reading
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_reading（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1376
- **相关内核符号：** debugfs_create_file

### current_speed

- **路径：** /sys/kernel/debug/<子系统>/current_speed
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_speed（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:3142
- **相关内核符号：** debugfs_create_u32

### current_state

- **路径：** /sys/kernel/debug/<子系统>/current_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1367
- **相关内核符号：** debugfs_create_file

### current_state

- **路径：** /sys/kernel/debug/<子系统>/current_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3908
- **相关内核符号：** debugfs_create_file

### current_user

- **路径：** /sys/kernel/debug/<子系统>/current_user
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 current_user（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/debug_pagetables.c:58
- **相关内核符号：** debugfs_create_file

### cw1200

- **路径：** /sys/kernel/debug/<子系统>/cw1200
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cw1200（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/st/cw1200/debug.c:369
- **相关内核符号：** debugfs_create_dir

### cxl

- **路径：** /sys/kernel/debug/<子系统>/cxl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 cxl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/core/port.c:2482
- **相关内核符号：** debugfs_create_dir

### d0

- **路径：** /sys/kernel/debug/<子系统>/d0
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 d0（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1388
- **相关内核符号：** debugfs_create_u32

### d1

- **路径：** /sys/kernel/debug/<子系统>/d1
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 d1（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1389
- **相关内核符号：** debugfs_create_u32

### d2

- **路径：** /sys/kernel/debug/<子系统>/d2
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 d2（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1390
- **相关内核符号：** debugfs_create_u16

### d3

- **路径：** /sys/kernel/debug/<子系统>/d3
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 d3（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1391
- **相关内核符号：** debugfs_create_u8

### d3_wake_sysassert

- **路径：** /sys/kernel/debug/<子系统>/d3_wake_sysassert
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 d3_wake_sysassert（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2162
- **相关内核符号：** debugfs_create_bool

### daemon_active

- **路径：** /sys/kernel/debug/<子系统>/daemon_active
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 daemon_active（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/debugfs.c:53
- **相关内核符号：** debugfs_create_file

### dais

- **路径：** /sys/kernel/debug/<子系统>/dais
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dais（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-core.c:219
- **相关内核符号：** debugfs_create_file

### danger

- **路径：** /sys/kernel/debug/<子系统>/danger
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 danger（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_kms.c:182
- **相关内核符号：** debugfs_create_dir

### danger_status

- **路径：** /sys/kernel/debug/<子系统>/danger_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 danger_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_kms.c:184
- **相关内核符号：** debugfs_create_file

### dapm

- **路径：** /sys/kernel/debug/<子系统>/dapm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dapm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-dapm.c:2521
- **相关内核符号：** debugfs_create_dir

### dapm_pop_time

- **路径：** /sys/kernel/debug/<子系统>/dapm_pop_time
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dapm_pop_time（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-core.c:203
- **相关内核符号：** debugfs_create_u32

### dasd

- **路径：** /sys/kernel/debug/<子系统>/dasd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dasd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/block/dasd.c:1096
- **相关内核符号：** debugfs_create_dir

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/kdebugfs.c:173
- **相关内核符号：** debugfs_create_blob

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1392
- **相关内核符号：** debugfs_create_blob

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/debug.c:1324
- **相关内核符号：** debugfs_create_dir

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/debugfs.c:2319
- **相关内核符号：** debugfs_create_dir

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/kdebugfs.c:86
- **相关内核符号：** debugfs_create_file

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs_crc.c:380
- **相关内核符号：** debugfs_create_file

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/libie/fwlog.c:896
- **相关内核符号：** debugfs_create_file

### data

- **路径：** /sys/kernel/debug/<子系统>/data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** samples/qmi/qmi_sample_client.c:486
- **相关内核符号：** debugfs_create_file

### data32

- **路径：** /sys/kernel/debug/<子系统>/data32
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data32（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1936
- **相关内核符号：** debugfs_create_file

### data64

- **路径：** /sys/kernel/debug/<子系统>/data64
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data64（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1942
- **相关内核符号：** debugfs_create_file

### data_dma

- **路径：** /sys/kernel/debug/<子系统>/data_dma
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data_dma（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1990
- **相关内核符号：** debugfs_create_blob

### data_loss

- **路径：** /sys/kernel/debug/<子系统>/data_loss
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data_loss（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:201
- **相关内核符号：** debugfs_create_ulong

### data_source

- **路径：** /sys/kernel/debug/<子系统>/data_source
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data_source（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/dac/ad3552r-hs.c:801
- **相关内核符号：** debugfs_create_file

### data_source_available

- **路径：** /sys/kernel/debug/<子系统>/data_source_available
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 data_source_available（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/dac/ad3552r-hs.c:803
- **相关内核符号：** debugfs_create_file

### dataoff

- **路径：** /sys/kernel/debug/<子系统>/dataoff
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dataoff（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:248
- **相关内核符号：** debugfs_create_x64

### dawr_enable_dangerous

- **路径：** /sys/kernel/debug/<子系统>/dawr_enable_dangerous
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dawr_enable_dangerous（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/dawr.c:103
- **相关内核符号：** debugfs_create_file_unsafe

### db

- **路径：** /sys/kernel/debug/<子系统>/db
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 db（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1498
- **相关内核符号：** debugfs_create_file

### db_err_stats

- **路径：** /sys/kernel/debug/<子系统>/db_err_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 db_err_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:790
- **相关内核符号：** debugfs_create_file

### db_event

- **路径：** /sys/kernel/debug/<子系统>/db_event
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 db_event（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1507
- **相关内核符号：** debugfs_create_file

### db_mask

- **路径：** /sys/kernel/debug/<子系统>/db_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 db_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1504
- **相关内核符号：** debugfs_create_file

### db_valid_mask

- **路径：** /sys/kernel/debug/<子系统>/db_valid_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 db_valid_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1501
- **相关内核符号：** debugfs_create_file

### dbdc

- **路径：** /sys/kernel/debug/<子系统>/dbdc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dbdc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:566
- **相关内核符号：** debugfs_create_file

### dcache

- **路径：** /sys/kernel/debug/<子系统>/dcache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dcache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/sh/mm/cache-debugfs.c:101
- **相关内核符号：** debugfs_create_file

### dct

- **路径：** /sys/kernel/debug/<子系统>/dct
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dct（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:516
- **相关内核符号：** debugfs_create_file

### ddcb_info

- **路径：** /sys/kernel/debug/<子系统>/ddcb_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ddcb_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:331
- **相关内核符号：** debugfs_create_file

### ddcb_software_timeout

- **路径：** /sys/kernel/debug/<子系统>/ddcb_software_timeout
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ddcb_software_timeout（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:334
- **相关内核符号：** debugfs_create_u32

### ddr_stats

- **路径：** /sys/kernel/debug/<子系统>/ddr_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ddr_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/qcom_stats.c:239
- **相关内核符号：** debugfs_create_file

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/tegra/bpmp-debugfs.c:787
- **相关内核符号：** debugfs_create_dir

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_kms.c:304
- **相关内核符号：** debugfs_create_dir

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/debug.c:1326
- **相关内核符号：** debugfs_create_dir

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/debugfs.c:2321
- **相关内核符号：** debugfs_create_dir

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/arm/malidp_drv.c:557
- **相关内核符号：** debugfs_create_file

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/pci/zoran/zoran_card.c:1404
- **相关内核符号：** debugfs_create_file

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:986
- **相关内核符号：** debugfs_create_file

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1386
- **相关内核符号：** debugfs_create_file

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:510
- **相关内核符号：** debugfs_create_file

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/marvell/libertas/debugfs.c:927
- **相关内核符号：** debugfs_create_file

### debug

- **路径：** /sys/kernel/debug/<子系统>/debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:527
- **相关内核符号：** debugfs_create_file

### debug_enable

- **路径：** /sys/kernel/debug/<子系统>/debug_enable
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug_enable（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/nxp/imx-mipi-csis.c:985
- **相关内核符号：** debugfs_create_bool

### debug_enabled

- **路径：** /sys/kernel/debug/<子系统>/debug_enabled
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug_enabled（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm64/kernel/debug-monitors.c:64
- **相关内核符号：** debugfs_create_bool

### debug_info

- **路径：** /sys/kernel/debug/<子系统>/debug_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/qcom/cpr.c:1586
- **相关内核符号：** debugfs_create_file

### debug_objects

- **路径：** /sys/kernel/debug/<子系统>/debug_objects
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug_objects（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/debugobjects.c:1247
- **相关内核符号：** debugfs_create_dir

### debug_window

- **路径：** /sys/kernel/debug/<子系统>/debug_window
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 debug_window（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:426
- **相关内核符号：** debugfs_create_file

### dec_hits

- **路径：** /sys/kernel/debug/<子系统>/dec_hits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dec_hits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:487
- **相关内核符号：** debugfs_create_file

### decay_interval

- **路径：** /sys/kernel/debug/<子系统>/decay_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 decay_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/cec.c:497
- **相关内核符号：** debugfs_create_file

### decompress_fail

- **路径：** /sys/kernel/debug/<子系统>/decompress_fail
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 decompress_fail（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1761
- **相关内核符号：** debugfs_create_u64

### default

- **路径：** /sys/kernel/debug/<子系统>/default
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 default（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/irq/irqdomain.c:2117
- **相关内核符号：** debugfs_create_file

### default_multicast_key

- **路径：** /sys/kernel/debug/<子系统>/default_multicast_key
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 default_multicast_key（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_key.c:400
- **相关内核符号：** debugfs_create_symlink

### default_rd_ot_limit

- **路径：** /sys/kernel/debug/<子系统>/default_rd_ot_limit
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 default_rd_ot_limit（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_vbif.c:316
- **相关内核符号：** debugfs_create_u32

### default_rxq

- **路径：** /sys/kernel/debug/<子系统>/default_rxq
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 default_rxq（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:605
- **相关内核符号：** debugfs_create_file

### default_unicast_key

- **路径：** /sys/kernel/debug/<子系统>/default_unicast_key
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 default_unicast_key（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_key.c:388
- **相关内核符号：** debugfs_create_symlink

### default_wr_ot_limit

- **路径：** /sys/kernel/debug/<子系统>/default_wr_ot_limit
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 default_wr_ot_limit（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_vbif.c:319
- **相关内核符号：** debugfs_create_u32

### del_dialog

- **路径：** /sys/kernel/debug/<子系统>/del_dialog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 del_dialog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1794
- **相关内核符号：** debugfs_create_file

### delay_drop

- **路径：** /sys/kernel/debug/<子系统>/delay_drop
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 delay_drop（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/main.c:4711
- **相关内核符号：** debugfs_create_dir

### delay_ns

- **路径：** /sys/kernel/debug/<子系统>/delay_ns
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 delay_ns（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpio-sloppy-logic-analyzer.c:290
- **相关内核符号：** debugfs_create_ulong

### delay_ns_acquisition

- **路径：** /sys/kernel/debug/<子系统>/delay_ns_acquisition
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 delay_ns_acquisition（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpio-sloppy-logic-analyzer.c:291
- **相关内核符号：** debugfs_create_ulong

### delba

- **路径：** /sys/kernel/debug/<子系统>/delba
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 delba（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:767
- **相关内核符号：** debugfs_create_file

### delba

- **路径：** /sys/kernel/debug/<子系统>/delba
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 delba（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:873
- **相关内核符号：** debugfs_create_file

### delete_qos

- **路径：** /sys/kernel/debug/<子系统>/delete_qos
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 delete_qos（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1849
- **相关内核符号：** debugfs_create_file

### dell_laptop

- **路径：** /sys/kernel/debug/<子系统>/dell_laptop
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dell_laptop（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/dell/dell-laptop.c:2487
- **相关内核符号：** debugfs_create_dir

### denominator

- **路径：** /sys/kernel/debug/<子系统>/denominator
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 denominator（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk-fractional-divider.c:254
- **相关内核符号：** debugfs_create_file

### desc_blob

- **路径：** /sys/kernel/debug/<子系统>/desc_blob
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 desc_blob（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:155
- **相关内核符号：** debugfs_create_blob

### desc_blob

- **路径：** /sys/kernel/debug/<子系统>/desc_blob
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 desc_blob（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:181
- **相关内核符号：** debugfs_create_blob

### desc_size

- **路径：** /sys/kernel/debug/<子系统>/desc_size
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 desc_size（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:136
- **相关内核符号：** debugfs_create_u32

### desc_size

- **路径：** /sys/kernel/debug/<子系统>/desc_size
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 desc_size（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:148
- **相关内核符号：** debugfs_create_u32

### desc_size

- **路径：** /sys/kernel/debug/<子系统>/desc_size
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 desc_size（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:141
- **相关内核符号：** debugfs_create_u32

### desc_size

- **路径：** /sys/kernel/debug/<子系统>/desc_size
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 desc_size（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:171
- **相关内核符号：** debugfs_create_u32

### description

- **路径：** /sys/kernel/debug/<子系统>/description
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 description（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1350
- **相关内核符号：** debugfs_create_file

### description

- **路径：** /sys/kernel/debug/<子系统>/description
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 description（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1397
- **相关内核符号：** debugfs_create_file

### descriptors

- **路径：** /sys/kernel/debug/<子系统>/descriptors
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 descriptors（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/pxa_dma.c:333
- **相关内核符号：** debugfs_create_file

### descriptors_status

- **路径：** /sys/kernel/debug/<子系统>/descriptors_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 descriptors_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:6526
- **相关内核符号：** debugfs_create_file

### destroy

- **路径：** /sys/kernel/debug/<子系统>/destroy
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 destroy（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wwan/wwan_hwsim.c:220
- **相关内核符号：** debugfs_create_file

### destroy

- **路径：** /sys/kernel/debug/<子系统>/destroy
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 destroy（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wwan/wwan_hwsim.c:300
- **相关内核符号：** debugfs_create_file

### detailed_erase_block_info

- **路径：** /sys/kernel/debug/<子系统>/detailed_erase_block_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 detailed_erase_block_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:646
- **相关内核符号：** debugfs_create_file

### detected_panel

- **路径：** /sys/kernel/debug/<子系统>/detected_panel
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 detected_panel（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/panel/panel-edp.c:677
- **相关内核符号：** debugfs_create_file

### dev

- **路径：** /sys/kernel/debug/<子系统>/dev
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:434
- **相关内核符号：** debugfs_create_symlink

### dev_cfg

- **路径：** /sys/kernel/debug/<子系统>/dev_cfg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_cfg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_cfg.c:85
- **相关内核符号：** debugfs_create_file

### dev_class

- **路径：** /sys/kernel/debug/<子系统>/dev_class
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_class（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:635
- **相关内核符号：** debugfs_create_file

### dev_flags

- **路径：** /sys/kernel/debug/<子系统>/dev_flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:658
- **相关内核符号：** debugfs_create_file

### dev_id

- **路径：** /sys/kernel/debug/<子系统>/dev_id
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_id（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/asus-wmi.c:4702
- **相关内核符号：** debugfs_create_x32

### dev_loss_tmo

- **路径：** /sys/kernel/debug/<子系统>/dev_loss_tmo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_loss_tmo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:122
- **相关内核符号：** debugfs_create_file

### dev_power_state

- **路径：** /sys/kernel/debug/<子系统>/dev_power_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_power_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/platform/atom/punit_atom_debug.c:114
- **相关内核符号：** debugfs_create_file

### dev_state

- **路径：** /sys/kernel/debug/<子系统>/dev_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/pmc_atom.c:342
- **相关内核符号：** debugfs_create_file

### dev_state

- **路径：** /sys/kernel/debug/<子系统>/dev_state
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_state（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1169
- **相关内核符号：** debugfs_create_u32

### dev_timeout

- **路径：** /sys/kernel/debug/<子系统>/dev_timeout
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dev_timeout（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1170
- **相关内核符号：** debugfs_create_u32

### devcreate

- **路径：** /sys/kernel/debug/<子系统>/devcreate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devcreate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wwan/wwan_hwsim.c:522
- **相关内核符号：** debugfs_create_file

### devfreq

- **路径：** /sys/kernel/debug/<子系统>/devfreq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devfreq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/devfreq/devfreq.c:2036
- **相关内核符号：** debugfs_create_dir

### devfreq

- **路径：** /sys/kernel/debug/<子系统>/devfreq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devfreq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:384
- **相关内核符号：** debugfs_create_dir

### devfreq_summary

- **路径：** /sys/kernel/debug/<子系统>/devfreq_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devfreq_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/devfreq/devfreq.c:2037
- **相关内核符号：** debugfs_create_file

### device

- **路径：** /sys/kernel/debug/<子系统>/device
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1954
- **相关内核符号：** debugfs_create_file

### device

- **路径：** /sys/kernel/debug/<子系统>/device
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/cavium/nitrox/nitrox_debugfs.c:68
- **相关内核符号：** debugfs_create_file

### device

- **路径：** /sys/kernel/debug/<子系统>/device
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/chipidea/debug.c:295
- **相关内核符号：** debugfs_create_file

### device

- **路径：** /sys/kernel/debug/<子系统>/device
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:376
- **相关内核符号：** debugfs_create_symlink

### device_component

- **路径：** /sys/kernel/debug/<子系统>/device_component
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_component（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/component.c:113
- **相关内核符号：** debugfs_create_dir

### device_data

- **路径：** /sys/kernel/debug/<子系统>/device_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_tl_debugfs.c:712
- **相关内核符号：** debugfs_create_file

### device_dp_stats

- **路径：** /sys/kernel/debug/<子系统>/device_dp_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_dp_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1213
- **相关内核符号：** debugfs_create_file

### device_features

- **路径：** /sys/kernel/debug/<子系统>/device_features
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_features（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/virtio/virtio_debug.c:81
- **相关内核符号：** debugfs_create_file

### device_id

- **路径：** /sys/kernel/debug/<子系统>/device_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:325
- **相关内核符号：** debugfs_create_file

### device_list

- **路径：** /sys/kernel/debug/<子系统>/device_list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:328
- **相关内核符号：** debugfs_create_file

### device_release_watchdog_timeout

- **路径：** /sys/kernel/debug/<子系统>/device_release_watchdog_timeout
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_release_watchdog_timeout（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:2023
- **相关内核符号：** debugfs_create_u32

### device_wake

- **路径：** /sys/kernel/debug/<子系统>/device_wake
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 device_wake（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mhi/host/debugfs.c:394
- **相关内核符号：** debugfs_create_file

### devices

- **路径：** /sys/kernel/debug/<子系统>/devices
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/xhci-debugfs.c:787
- **相关内核符号：** debugfs_create_dir

### devices

- **路径：** /sys/kernel/debug/<子系统>/devices
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mhi/host/debugfs.c:390
- **相关内核符号：** debugfs_create_file

### devices

- **路径：** /sys/kernel/debug/<子系统>/devices
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mvebu-mbus.c:1000
- **相关内核符号：** debugfs_create_file

### devices

- **路径：** /sys/kernel/debug/<子系统>/devices
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/host1x/bus.c:583
- **相关内核符号：** debugfs_create_file

### devices

- **路径：** /sys/kernel/debug/<子系统>/devices
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3918
- **相关内核符号：** debugfs_create_file

### devices

- **路径：** /sys/kernel/debug/<子系统>/devices
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/core/usb.c:1197
- **相关内核符号：** debugfs_create_file

### devices

- **路径：** /sys/kernel/debug/<子系统>/devices
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/acer-wmi.c:2755
- **相关内核符号：** debugfs_create_u32

### devices_deferred

- **路径：** /sys/kernel/debug/<子系统>/devices_deferred
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devices_deferred（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/dd.c:350
- **相关内核符号：** debugfs_create_file

### devid

- **路径：** /sys/kernel/debug/<子系统>/devid
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devid（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/amd/debugfs.c:383
- **相关内核符号：** debugfs_create_file

### devname

- **路径：** /sys/kernel/debug/<子系统>/devname
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devname（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/core/skb_fault_injection.c:101
- **相关内核符号：** debugfs_create_file

### devspec

- **路径：** /sys/kernel/debug/<子系统>/devspec
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devspec（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/opal-xscom.c:182
- **相关内核符号：** debugfs_create_blob

### devstate

- **路径：** /sys/kernel/debug/<子系统>/devstate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devstate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/mei/debugfs.c:190
- **相关内核符号：** debugfs_create_file

### devtbl

- **路径：** /sys/kernel/debug/<子系统>/devtbl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 devtbl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/amd/debugfs.c:385
- **相关内核符号：** debugfs_create_file

### dfs_block_radar_events

- **路径：** /sys/kernel/debug/<子系统>/dfs_block_radar_events
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_block_radar_events（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2591
- **相关内核符号：** debugfs_create_bool

### dfs_block_radar_events

- **路径：** /sys/kernel/debug/<子系统>/dfs_block_radar_events
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_block_radar_events（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1509
- **相关内核符号：** debugfs_create_bool

### dfs_hw_pattern

- **路径：** /sys/kernel/debug/<子系统>/dfs_hw_pattern
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_hw_pattern（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:577
- **相关内核符号：** debugfs_create_u32

### dfs_hw_pattern

- **路径：** /sys/kernel/debug/<子系统>/dfs_hw_pattern
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_hw_pattern（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1263
- **相关内核符号：** debugfs_create_u32

### dfs_hw_pattern

- **路径：** /sys/kernel/debug/<子系统>/dfs_hw_pattern
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_hw_pattern（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:881
- **相关内核符号：** debugfs_create_u32

### dfs_simulate_radar

- **路径：** /sys/kernel/debug/<子系统>/dfs_simulate_radar
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_simulate_radar（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2588
- **相关内核符号：** debugfs_create_file

### dfs_simulate_radar

- **路径：** /sys/kernel/debug/<子系统>/dfs_simulate_radar
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_simulate_radar（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1506
- **相关内核符号：** debugfs_create_file

### dfs_simulate_radar

- **路径：** /sys/kernel/debug/<子系统>/dfs_simulate_radar
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_simulate_radar（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1486
- **相关内核符号：** debugfs_create_file

### dfs_simulate_radar

- **路径：** /sys/kernel/debug/<子系统>/dfs_simulate_radar
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_simulate_radar（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/dfs_debug.c:143
- **相关内核符号：** debugfs_create_file

### dfs_simulate_radar

- **路径：** /sys/kernel/debug/<子系统>/dfs_simulate_radar
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_simulate_radar（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/virtual/mac80211_hwsim.c:5830
- **相关内核符号：** debugfs_create_file

### dfs_stats

- **路径：** /sys/kernel/debug/<子系统>/dfs_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2595
- **相关内核符号：** debugfs_create_file

### dfs_stats

- **路径：** /sys/kernel/debug/<子系统>/dfs_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/dfs_debug.c:141
- **相关内核符号：** debugfs_create_file

### dfs_stats

- **路径：** /sys/kernel/debug/<子系统>/dfs_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dfs_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt76x02_debugfs.c:147
- **相关内核符号：** debugfs_create_file

### diag_stat

- **路径：** /sys/kernel/debug/<子系统>/diag_stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 diag_stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/diag/diag.c:132
- **相关内核符号：** debugfs_create_file

### die_c6_us_show

- **路径：** /sys/kernel/debug/<子系统>/die_c6_us_show
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 die_c6_us_show（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1427
- **相关内核符号：** debugfs_create_file

### diff_regs

- **路径：** /sys/kernel/debug/<子系统>/diff_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 diff_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1159
- **相关内核符号：** debugfs_create_file

### diff_regs

- **路径：** /sys/kernel/debug/<子系统>/diff_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 diff_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/hpre/hpre_main.c:1154
- **相关内核符号：** debugfs_create_file

### diff_regs

- **路径：** /sys/kernel/debug/<子系统>/diff_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 diff_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/sec2/sec_main.c:965
- **相关内核符号：** debugfs_create_file

### diff_regs

- **路径：** /sys/kernel/debug/<子系统>/diff_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 diff_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/zip/zip_main.c:959
- **相关内核符号：** debugfs_create_file

### dim

- **路径：** /sys/kernel/debug/<子系统>/dim
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dim（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/broadcom/bnxt/bnxt_debugfs.c:80
- **相关内核符号：** debugfs_create_dir

### dim_coal_hw

- **路径：** /sys/kernel/debug/<子系统>/dim_coal_hw
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dim_coal_hw（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:190
- **相关内核符号：** debugfs_create_u32

### direct_reg_access

- **路径：** /sys/kernel/debug/<子系统>/direct_reg_access
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 direct_reg_access（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/industrialio-backend.c:231
- **相关内核符号：** debugfs_create_file

### direct_reg_access

- **路径：** /sys/kernel/debug/<子系统>/direct_reg_access
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 direct_reg_access（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/industrialio-core.c:483
- **相关内核符号：** debugfs_create_file

### direction

- **路径：** /sys/kernel/debug/<子系统>/direction
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 direction（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:252
- **相关内核符号：** debugfs_create_u8

### disable_danger

- **路径：** /sys/kernel/debug/<子系统>/disable_danger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disable_danger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_kms.c:188
- **相关内核符号：** debugfs_create_file

### disable_err_irq

- **路径：** /sys/kernel/debug/<子系统>/disable_err_irq
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disable_err_irq（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:378
- **相关内核符号：** debugfs_create_bool

### disable_ifindex

- **路径：** /sys/kernel/debug/<子系统>/disable_ifindex
- **类型：** debugfs（file_aux）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disable_ifindex（debugfs_create_file_aux）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/hwstats.c:432
- **相关内核符号：** debugfs_create_file_aux

### disable_late_binding

- **路径：** /sys/kernel/debug/<子系统>/disable_late_binding
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disable_late_binding（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_debugfs.c:447
- **相关内核符号：** debugfs_create_file

### disable_ras_err_cnt_harvest

- **路径：** /sys/kernel/debug/<子系统>/disable_ras_err_cnt_harvest
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disable_ras_err_cnt_harvest（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2062
- **相关内核符号：** debugfs_create_bool

### disabled

- **路径：** /sys/kernel/debug/<子系统>/disabled
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disabled（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:833
- **相关内核符号：** debugfs_create_bool

### disallow_edp_enter_psr

- **路径：** /sys/kernel/debug/<子系统>/disallow_edp_enter_psr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disallow_edp_enter_psr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3556
- **相关内核符号：** debugfs_create_file

### disconnect_timeout

- **路径：** /sys/kernel/debug/<子系统>/disconnect_timeout
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 disconnect_timeout（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1843
- **相关内核符号：** debugfs_create_file

### discov_interleaved_timeout

- **路径：** /sys/kernel/debug/<子系统>/discov_interleaved_timeout
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 discov_interleaved_timeout（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1244
- **相关内核符号：** debugfs_create_u16

### discovery_trace

- **路径：** /sys/kernel/debug/<子系统>/discovery_trace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 discovery_trace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6302
- **相关内核符号：** debugfs_create_file

### dispc

- **路径：** /sys/kernel/debug/<子系统>/dispc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dispc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/dispc.c:3960
- **相关内核符号：** debugfs_create_file

### dispc_irq

- **路径：** /sys/kernel/debug/<子系统>/dispc_irq
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dispc_irq（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/dispc-compat.c:412
- **相关内核符号：** debugfs_create_file

### div_clkdiv

- **路径：** /sys/kernel/debug/<子系统>/div_clkdiv
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 div_clkdiv（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/baikal-t1/ccu-div.c:483
- **相关内核符号：** debugfs_create_file_unsafe

### div_clkdiv

- **路径：** /sys/kernel/debug/<子系统>/div_clkdiv
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 div_clkdiv（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/baikal-t1/ccu-div.c:501
- **相关内核符号：** debugfs_create_file_unsafe

### div_clkdiv

- **路径：** /sys/kernel/debug/<子系统>/div_clkdiv
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 div_clkdiv（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/baikal-t1/ccu-div.c:524
- **相关内核符号：** debugfs_create_file_unsafe

### divisor

- **路径：** /sys/kernel/debug/<子系统>/divisor
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 divisor（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hsi/controllers/omap_ssi_port.c:163
- **相关内核符号：** debugfs_create_file_unsafe

### dlm

- **路径：** /sys/kernel/debug/<子系统>/dlm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dlm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/dlm/debug_fs.c:817
- **相关内核符号：** debugfs_create_dir

### dma_buf

- **路径：** /sys/kernel/debug/<子系统>/dma_buf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dma_buf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma-buf/dma-buf.c:1687
- **相关内核符号：** debugfs_create_dir

### dma_cap

- **路径：** /sys/kernel/debug/<子系统>/dma_cap
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dma_cap（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:6530
- **相关内核符号：** debugfs_create_file

### dma_map_benchmark

- **路径：** /sys/kernel/debug/<子系统>/dma_map_benchmark
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dma_map_benchmark（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/map_benchmark.c:322
- **相关内核符号：** debugfs_create_file

### dma_pools

- **路径：** /sys/kernel/debug/<子系统>/dma_pools
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dma_pools（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/pool.c:40
- **相关内核符号：** debugfs_create_dir

### dma_size

- **路径：** /sys/kernel/debug/<子系统>/dma_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dma_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1984
- **相关内核符号：** debugfs_create_file

### dma_status

- **路径：** /sys/kernel/debug/<子系统>/dma_status
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dma_status（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/atmel_usba_udc.c:212
- **相关内核符号：** debugfs_create_u32

### dma_test

- **路径：** /sys/kernel/debug/<子系统>/dma_test
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dma_test（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/dma_test.c:624
- **相关内核符号：** debugfs_create_dir

### dmaengine

- **路径：** /sys/kernel/debug/<子系统>/dmaengine
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dmaengine（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dmaengine.c:130
- **相关内核符号：** debugfs_create_dir

### dmar_perf_latency

- **路径：** /sys/kernel/debug/<子系统>/dmar_perf_latency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dmar_perf_latency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:765
- **相关内核符号：** debugfs_create_file

### dmar_translation_struct

- **路径：** /sys/kernel/debug/<子系统>/dmar_translation_struct
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dmar_translation_struct（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:757
- **相关内核符号：** debugfs_create_file

### do_warn

- **路径：** /sys/kernel/debug/<子系统>/do_warn
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 do_warn（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/traps.c:2320
- **相关内核符号：** debugfs_create_u32

### docg3_asic_mode

- **路径：** /sys/kernel/debug/<子系统>/docg3_asic_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 docg3_asic_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/devices/docg3.c:1740
- **相关内核符号：** debugfs_create_file

### docg3_device_id

- **路径：** /sys/kernel/debug/<子系统>/docg3_device_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 docg3_device_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/devices/docg3.c:1742
- **相关内核符号：** debugfs_create_file

### docg3_flashcontrol

- **路径：** /sys/kernel/debug/<子系统>/docg3_flashcontrol
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 docg3_flashcontrol（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/devices/docg3.c:1738
- **相关内核符号：** debugfs_create_file

### docg3_protection

- **路径：** /sys/kernel/debug/<子系统>/docg3_protection
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 docg3_protection（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/devices/docg3.c:1744
- **相关内核符号：** debugfs_create_file

### domain_translation_struct

- **路径：** /sys/kernel/debug/<子系统>/domain_translation_struct
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 domain_translation_struct（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:779
- **相关内核符号：** debugfs_create_file

### domain_translation_struct

- **路径：** /sys/kernel/debug/<子系统>/domain_translation_struct
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 domain_translation_struct（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:807
- **相关内核符号：** debugfs_create_file

### domains

- **路径：** /sys/kernel/debug/<子系统>/domains
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 domains（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/irq/irqdomain.c:2115
- **相关内核符号：** debugfs_create_dir

### domains

- **路径：** /sys/kernel/debug/<子系统>/domains
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 domains（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:608
- **相关内核符号：** debugfs_create_dir

### domains

- **路径：** /sys/kernel/debug/<子系统>/domains
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 domains（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/cpu/debugfs.c:92
- **相关内核符号：** debugfs_create_file

### done_color

- **路径：** /sys/kernel/debug/<子系统>/done_color
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 done_color（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:149
- **相关内核符号：** debugfs_create_bool

### done_color

- **路径：** /sys/kernel/debug/<子系统>/done_color
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 done_color（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:172
- **相关内核符号：** debugfs_create_bool

### dont_allow_reload

- **路径：** /sys/kernel/debug/<子系统>/dont_allow_reload
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dont_allow_reload（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:328
- **相关内核符号：** debugfs_create_bool

### dont_retry

- **路径：** /sys/kernel/debug/<子系统>/dont_retry
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dont_retry（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/host/fault_inject.c:49
- **相关内核符号：** debugfs_create_bool

### downdifferential

- **路径：** /sys/kernel/debug/<子系统>/downdifferential
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 downdifferential（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:392
- **相关内核符号：** debugfs_create_u32

### dp_debug

- **路径：** /sys/kernel/debug/<子系统>/dp_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dp_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/dp/dp_debug.c:220
- **相关内核符号：** debugfs_create_file

### dp_test_active

- **路径：** /sys/kernel/debug/<子系统>/dp_test_active
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dp_test_active（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/dp/dp_debug.c:224
- **相关内核符号：** debugfs_create_file

### dp_test_data

- **路径：** /sys/kernel/debug/<子系统>/dp_test_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dp_test_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/dp/dp_debug.c:228
- **相关内核符号：** debugfs_create_file

### dp_test_type

- **路径：** /sys/kernel/debug/<子系统>/dp_test_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dp_test_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/dp/dp_debug.c:232
- **相关内核符号：** debugfs_create_file

### dpi_test_pattern

- **路径：** /sys/kernel/debug/<子系统>/dpi_test_pattern
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dpi_test_pattern（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/mediatek/mtk_dpi.c:978
- **相关内核符号：** debugfs_create_file

### dq

- **路径：** /sys/kernel/debug/<子系统>/dq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3949
- **相关内核符号：** debugfs_create_dir

### dr_mode

- **路径：** /sys/kernel/debug/<子系统>/dr_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dr_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc2/debugfs.c:785
- **相关内核符号：** debugfs_create_file

### drbAcc

- **路径：** /sys/kernel/debug/<子系统>/drbAcc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 drbAcc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6360
- **相关内核符号：** debugfs_create_file

### drbd

- **路径：** /sys/kernel/debug/<子系统>/drbd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 drbd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:880
- **相关内核符号：** debugfs_create_dir

### dri

- **路径：** /sys/kernel/debug/<子系统>/dri
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dri（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:300
- **相关内核符号：** debugfs_create_dir

### driver_buffered_tids

- **路径：** /sys/kernel/debug/<子系统>/driver_buffered_tids
- **类型：** debugfs（xul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 driver_buffered_tids（debugfs_create_xul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_sta.c:1269
- **相关内核符号：** debugfs_create_xul

### driver_dbg_stats

- **路径：** /sys/kernel/debug/<子系统>/driver_dbg_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 driver_dbg_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:815
- **相关内核符号：** debugfs_create_file

### driver_filter

- **路径：** /sys/kernel/debug/<子系统>/driver_filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 driver_filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:840
- **相关内核符号：** debugfs_create_file

### driver_stats

- **路径：** /sys/kernel/debug/<子系统>/driver_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 driver_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1327
- **相关内核符号：** debugfs_create_file

### driver_stats_names

- **路径：** /sys/kernel/debug/<子系统>/driver_stats_names
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 driver_stats_names（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1325
- **相关内核符号：** debugfs_create_file

### drm

- **路径：** /sys/kernel/debug/<子系统>/drm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 drm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-wiimote-debug.c:186
- **相关内核符号：** debugfs_create_file

### drom

- **路径：** /sys/kernel/debug/<子系统>/drom
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 drom（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2418
- **相关内核符号：** debugfs_create_blob

### drop

- **路径：** /sys/kernel/debug/<子系统>/drop
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 drop（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:145
- **相关内核符号：** debugfs_create_u64

### drop_bcn_ap_mode

- **路径：** /sys/kernel/debug/<子系统>/drop_bcn_ap_mode
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 drop_bcn_ap_mode（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2156
- **相关内核符号：** debugfs_create_bool

### dropframe

- **路径：** /sys/kernel/debug/<子系统>/dropframe
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dropframe（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nfc/nfcsim.c:367
- **相关内核符号：** debugfs_create_u8

### dropped

- **路径：** /sys/kernel/debug/<子系统>/dropped
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dropped（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/trace/blktrace.c:569
- **相关内核符号：** debugfs_create_file

### dropped_timestamps

- **路径：** /sys/kernel/debug/<子系统>/dropped_timestamps
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dropped_timestamps（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hte/hte.c:125
- **相关内核符号：** debugfs_create_atomic_t

### drv_tx_stats

- **路径：** /sys/kernel/debug/<子系统>/drv_tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 drv_tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/rs.c:4076
- **相关内核符号：** debugfs_create_file

### dsi1_irqs

- **路径：** /sys/kernel/debug/<子系统>/dsi1_irqs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dsi1_irqs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/dsi.c:5452
- **相关内核符号：** debugfs_create_file

### dsi1_regs

- **路径：** /sys/kernel/debug/<子系统>/dsi1_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dsi1_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/dsi.c:5446
- **相关内核符号：** debugfs_create_file

### dsi2_irqs

- **路径：** /sys/kernel/debug/<子系统>/dsi2_irqs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dsi2_irqs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/dsi.c:5454
- **相关内核符号：** debugfs_create_file

### dsi2_regs

- **路径：** /sys/kernel/debug/<子系统>/dsi2_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dsi2_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/dsi.c:5448
- **相关内核符号：** debugfs_create_file

### dss

- **路径：** /sys/kernel/debug/<子系统>/dss
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dss（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/dss.c:1142
- **相关内核符号：** debugfs_create_file

### dst_node

- **路径：** /sys/kernel/debug/<子系统>/dst_node
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dst_node（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:161
- **相关内核符号：** debugfs_create_str

### dtl

- **路径：** /sys/kernel/debug/<子系统>/dtl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dtl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/dtl.c:350
- **相关内核符号：** debugfs_create_dir

### dtl_buf_entries

- **路径：** /sys/kernel/debug/<子系统>/dtl_buf_entries
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dtl_buf_entries（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/dtl.c:353
- **相关内核符号：** debugfs_create_u32

### dtl_event_mask

- **路径：** /sys/kernel/debug/<子系统>/dtl_event_mask
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dtl_event_mask（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/dtl.c:352
- **相关内核符号：** debugfs_create_x8

### dump

- **路径：** /sys/kernel/debug/<子系统>/dump
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4899
- **相关内核符号：** debugfs_create_dir

### dump

- **路径：** /sys/kernel/debug/<子系统>/dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:690
- **相关内核符号：** debugfs_create_file

### dump

- **路径：** /sys/kernel/debug/<子系统>/dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:841
- **相关内核符号：** debugfs_create_file

### dumpHBASlim

- **路径：** /sys/kernel/debug/<子系统>/dumpHBASlim
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dumpHBASlim（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6129
- **相关内核符号：** debugfs_create_file

### dumpHostSlim

- **路径：** /sys/kernel/debug/<子系统>/dumpHostSlim
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dumpHostSlim（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6136
- **相关内核符号：** debugfs_create_file

### dump_dbr_debug

- **路径：** /sys/kernel/debug/<子系统>/dump_dbr_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_dbr_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1227
- **相关内核符号：** debugfs_create_file

### dump_diag_regs

- **路径：** /sys/kernel/debug/<子系统>/dump_diag_regs
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_diag_regs（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/pci-ioda.c:2068
- **相关内核符号：** debugfs_create_file_unsafe

### dump_ioda_pe_state

- **路径：** /sys/kernel/debug/<子系统>/dump_ioda_pe_state
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_ioda_pe_state（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/pci-ioda.c:2070
- **相关内核符号：** debugfs_create_file_unsafe

### dump_mode

- **路径：** /sys/kernel/debug/<子系统>/dump_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4617
- **相关内核符号：** debugfs_create_file

### dump_msk

- **路径：** /sys/kernel/debug/<子系统>/dump_msk
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_msk（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4613
- **相关内核符号：** debugfs_create_file

### dump_razwi_events

- **路径：** /sys/kernel/debug/<子系统>/dump_razwi_events
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_razwi_events（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1978
- **相关内核符号：** debugfs_create_file

### dump_regs

- **路径：** /sys/kernel/debug/<子系统>/dump_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/nxp/dw100/dw100.c:1519
- **相关内核符号：** debugfs_create_file

### dump_regs

- **路径：** /sys/kernel/debug/<子系统>/dump_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/nxp/imx-mipi-csis.c:987
- **相关内核符号：** debugfs_create_file

### dump_security_violations

- **路径：** /sys/kernel/debug/<子系统>/dump_security_violations
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_security_violations（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1972
- **相关内核符号：** debugfs_create_file

### dump_tid_stats

- **路径：** /sys/kernel/debug/<子系统>/dump_tid_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dump_tid_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:770
- **相关内核符号：** debugfs_create_file

### dut_mode

- **路径：** /sys/kernel/debug/<子系统>/dut_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dut_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1389
- **相关内核符号：** debugfs_create_file

### dvfs_mode

- **路径：** /sys/kernel/debug/<子系统>/dvfs_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dvfs_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:492
- **相关内核符号：** debugfs_create_file

### dwell_time

- **路径：** /sys/kernel/debug/<子系统>/dwell_time
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dwell_time（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1751
- **相关内核符号：** debugfs_create_file

### dynamic

- **路径：** /sys/kernel/debug/<子系统>/dynamic
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dynamic（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:156
- **相关内核符号：** debugfs_create_bool

### dynamic_debug

- **路径：** /sys/kernel/debug/<子系统>/dynamic_debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dynamic_debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/dynamic_debug.c:1394
- **相关内核符号：** debugfs_create_dir

### dynamic_sensitivity

- **路径：** /sys/kernel/debug/<子系统>/dynamic_sensitivity
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 dynamic_sensitivity（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7603/debugfs.c:116
- **相关内核符号：** debugfs_create_bool

### ec

- **路径：** /sys/kernel/debug/<子系统>/ec
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ec（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/ec_sys.c:117
- **相关内核符号：** debugfs_create_dir

### ecc_recoveries

- **路径：** /sys/kernel/debug/<子系统>/ecc_recoveries
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ecc_recoveries（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/blockcheck.c:254
- **相关内核符号：** debugfs_create_file

### edac

- **路径：** /sys/kernel/debug/<子系统>/edac
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 edac（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/debugfs.c:50
- **相关内核符号：** debugfs_create_dir

### edcca

- **路径：** /sys/kernel/debug/<子系统>/edcca
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 edcca（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7603/debugfs.c:108
- **相关内核符号：** debugfs_create_file

### edcca

- **路径：** /sys/kernel/debug/<子系统>/edcca
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 edcca（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt76x02_debugfs.c:145
- **相关内核符号：** debugfs_create_file

### edid_override

- **路径：** /sys/kernel/debug/<子系统>/edid_override
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 edid_override（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:800
- **相关内核符号：** debugfs_create_file

### eeh_address_cache

- **路径：** /sys/kernel/debug/<子系统>/eeh_address_cache
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_address_cache（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh_cache.c:285
- **相关内核符号：** debugfs_create_file_unsafe

### eeh_dev_break

- **路径：** /sys/kernel/debug/<子系统>/eeh_dev_break
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_dev_break（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh.c:1913
- **相关内核符号：** debugfs_create_file_unsafe

### eeh_dev_can_recover

- **路径：** /sys/kernel/debug/<子系统>/eeh_dev_can_recover
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_dev_can_recover（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh.c:1919
- **相关内核符号：** debugfs_create_file_unsafe

### eeh_dev_check

- **路径：** /sys/kernel/debug/<子系统>/eeh_dev_check
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_dev_check（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh.c:1910
- **相关内核符号：** debugfs_create_file_unsafe

### eeh_disable_recovery

- **路径：** /sys/kernel/debug/<子系统>/eeh_disable_recovery
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_disable_recovery（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh.c:1907
- **相关内核符号：** debugfs_create_bool

### eeh_enable

- **路径：** /sys/kernel/debug/<子系统>/eeh_enable
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_enable（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh.c:1902
- **相关内核符号：** debugfs_create_file_unsafe

### eeh_force_recover

- **路径：** /sys/kernel/debug/<子系统>/eeh_force_recover
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_force_recover（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh.c:1916
- **相关内核符号：** debugfs_create_file_unsafe

### eeh_max_freezes

- **路径：** /sys/kernel/debug/<子系统>/eeh_max_freezes
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeh_max_freezes（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/eeh.c:1905
- **相关内核符号：** debugfs_create_u32

### eeprom

- **路径：** /sys/kernel/debug/<子系统>/eeprom
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeprom（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/debugfs.c:118
- **相关内核符号：** debugfs_create_blob

### eeprom

- **路径：** /sys/kernel/debug/<子系统>/eeprom
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeprom（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-picolcd_debugfs.c:853
- **相关内核符号：** debugfs_create_file

### eeprom

- **路径：** /sys/kernel/debug/<子系统>/eeprom
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeprom（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-wiimote-debug.c:183
- **相关内核符号：** debugfs_create_file

### eeprom

- **路径：** /sys/kernel/debug/<子系统>/eeprom
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeprom（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:992
- **相关内核符号：** debugfs_create_file

### eeprom_param

- **路径：** /sys/kernel/debug/<子系统>/eeprom_param
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eeprom_param（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt7601u/debugfs.c:137
- **相关内核符号：** debugfs_create_file

### efct

- **路径：** /sys/kernel/debug/<子系统>/efct
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 efct（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/elx/efct/efct_xport.c:44
- **相关内核符号：** debugfs_create_dir

### efi

- **路径：** /sys/kernel/debug/<子系统>/efi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 efi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/efi/efi.c:365
- **相关内核符号：** debugfs_create_dir

### efi

- **路径：** /sys/kernel/debug/<子系统>/efi
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 efi（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/debug_pagetables.c:62
- **相关内核符号：** debugfs_create_file

### efi_page_tables

- **路径：** /sys/kernel/debug/<子系统>/efi_page_tables
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 efi_page_tables（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/riscv/mm/ptdump.c:459
- **相关内核符号：** debugfs_create_file

### efuse

- **路径：** /sys/kernel/debug/<子系统>/efuse
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 efuse（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/realtek/rtl8xxxu/core.c:1921
- **相关内核符号：** debugfs_create_file

### ehci

- **路径：** /sys/kernel/debug/<子系统>/ehci
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ehci（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ehci-hcd.c:1369
- **相关内核符号：** debugfs_create_dir

### eid

- **路径：** /sys/kernel/debug/<子系统>/eid
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eid（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:208
- **相关内核符号：** debugfs_create_u64

### einj

- **路径：** /sys/kernel/debug/<子系统>/einj
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 einj（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1073
- **相关内核符号：** debugfs_create_dir

### einj_inject

- **路径：** /sys/kernel/debug/<子系统>/einj_inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 einj_inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/core/port.c:846
- **相关内核符号：** debugfs_create_file

### einj_types

- **路径：** /sys/kernel/debug/<子系统>/einj_types
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 einj_types（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/core/port.c:2485
- **相关内核符号：** debugfs_create_file

### emc

- **路径：** /sys/kernel/debug/<子系统>/emc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 emc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra124-emc.c:1268
- **相关内核符号：** debugfs_create_dir

### emc

- **路径：** /sys/kernel/debug/<子系统>/emc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 emc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra186-emc.c:209
- **相关内核符号：** debugfs_create_dir

### emc

- **路径：** /sys/kernel/debug/<子系统>/emc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 emc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra20-emc.c:933
- **相关内核符号：** debugfs_create_dir

### emc

- **路径：** /sys/kernel/debug/<子系统>/emc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 emc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra210-emc-core.c:1749
- **相关内核符号：** debugfs_create_dir

### emc

- **路径：** /sys/kernel/debug/<子系统>/emc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 emc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra30-emc.c:1451
- **相关内核符号：** debugfs_create_dir

### emulate_failures

- **路径：** /sys/kernel/debug/<子系统>/emulate_failures
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 emulate_failures（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:650
- **相关内核符号：** debugfs_create_file

### emulated_instructions

- **路径：** /sys/kernel/debug/<子系统>/emulated_instructions
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 emulated_instructions（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/traps.c:2317
- **相关内核符号：** debugfs_create_dir

### enable

- **路径：** /sys/kernel/debug/<子系统>/enable
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:241
- **相关内核符号：** debugfs_create_bool

### enable

- **路径：** /sys/kernel/debug/<子系统>/enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/memtrace.c:319
- **相关内核符号：** debugfs_create_file

### enable

- **路径：** /sys/kernel/debug/<子系统>/enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwtracing/coresight/coresight-cpu-debug.c:537
- **相关内核符号：** debugfs_create_file

### enable

- **路径：** /sys/kernel/debug/<子系统>/enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/libie/fwlog.c:890
- **相关内核符号：** debugfs_create_file

### enable

- **路径：** /sys/kernel/debug/<子系统>/enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:247
- **相关内核符号：** debugfs_create_file

### enable

- **路径：** /sys/kernel/debug/<子系统>/enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4854
- **相关内核符号：** debugfs_create_file

### enable

- **路径：** /sys/kernel/debug/<子系统>/enable
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/tegra/clk-dfll.c:1373
- **相关内核符号：** debugfs_create_file_unsafe

### enable_bw_release

- **路径：** /sys/kernel/debug/<子系统>/enable_bw_release
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_bw_release（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:476
- **相关内核符号：** debugfs_create_u32

### enable_dbr_debug

- **路径：** /sys/kernel/debug/<子系统>/enable_dbr_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_dbr_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1515
- **相关内核符号：** debugfs_create_file

### enable_extd_tx_stats

- **路径：** /sys/kernel/debug/<子系统>/enable_extd_tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_extd_tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2617
- **相关内核符号：** debugfs_create_file

### enable_ifindex

- **路径：** /sys/kernel/debug/<子系统>/enable_ifindex
- **类型：** debugfs（file_aux）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_ifindex（debugfs_create_file_aux）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/hwstats.c:430
- **相关内核符号：** debugfs_create_file_aux

### enable_inject

- **路径：** /sys/kernel/debug/<子系统>/enable_inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/cio/cio_inject.c:163
- **相关内核符号：** debugfs_create_file

### enable_late_halt

- **路径：** /sys/kernel/debug/<子系统>/enable_late_halt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_late_halt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/wkup_m3_ipc.c:207
- **相关内核符号：** debugfs_create_file

### enable_off_mode

- **路径：** /sys/kernel/debug/<子系统>/enable_off_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_off_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm/mach-omap2/pm-debug.c:236
- **相关内核符号：** debugfs_create_file

### enable_scan_iteration_notif

- **路径：** /sys/kernel/debug/<子系统>/enable_scan_iteration_notif
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_scan_iteration_notif（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2154
- **相关内核符号：** debugfs_create_bool

### enable_tp_dim

- **路径：** /sys/kernel/debug/<子系统>/enable_tp_dim
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enable_tp_dim（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/input/keyboard/applespi.c:1785
- **相关内核符号：** debugfs_create_bool

### enabled

- **路径：** /sys/kernel/debug/<子系统>/enabled
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 enabled（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kprobes.c:3009
- **相关内核符号：** debugfs_create_file

### endpoint_stats

- **路径：** /sys/kernel/debug/<子系统>/endpoint_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 endpoint_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1805
- **相关内核符号：** debugfs_create_file

### energy_model

- **路径：** /sys/kernel/debug/<子系统>/energy_model
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 energy_model（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:158
- **相关内核符号：** debugfs_create_dir

### engine

- **路径：** /sys/kernel/debug/<子系统>/engine
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 engine（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:464
- **相关内核符号：** debugfs_create_file

### entries

- **路径：** /sys/kernel/debug/<子系统>/entries
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 entries（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/airoha/airoha_ppe_debugfs.c:181
- **相关内核符号：** debugfs_create_file

### entries

- **路径：** /sys/kernel/debug/<子系统>/entries
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 entries（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_ppe_debugfs.c:191
- **相关内核符号：** debugfs_create_file

### entries

- **路径：** /sys/kernel/debug/<子系统>/entries
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 entries（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/amd/fmpm.c:969
- **相关内核符号：** debugfs_create_file

### entry_flush

- **路径：** /sys/kernel/debug/<子系统>/entry_flush
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 entry_flush（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:860
- **相关内核符号：** debugfs_create_file

### eps

- **路径：** /sys/kernel/debug/<子系统>/eps
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eps（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/mtu3/mtu3_debugfs.c:368
- **相关内核符号：** debugfs_create_dir

### eps

- **路径：** /sys/kernel/debug/<子系统>/eps
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eps（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/cxgb4/device.c:739
- **相关内核符号：** debugfs_create_file_size

### epstate

- **路径：** /sys/kernel/debug/<子系统>/epstate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 epstate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/pxa27x_udc.c:213
- **相关内核符号：** debugfs_create_file

### eq_dump

- **路径：** /sys/kernel/debug/<子系统>/eq_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eq_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:1637
- **相关内核符号：** debugfs_create_file

### eqs

- **路径：** /sys/kernel/debug/<子系统>/eqs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eqs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/sysdev/xive/common.c:1848
- **相关内核符号：** debugfs_create_dir

### err_injct

- **路径：** /sys/kernel/debug/<子系统>/err_injct
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_injct（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/eeh-powernv.c:211
- **相关内核符号：** debugfs_create_file

### err_injct_inboundA

- **路径：** /sys/kernel/debug/<子系统>/err_injct_inboundA
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_injct_inboundA（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/eeh-powernv.c:218
- **相关内核符号：** debugfs_create_file

### err_injct_inboundB

- **路径：** /sys/kernel/debug/<子系统>/err_injct_inboundB
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_injct_inboundB（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/eeh-powernv.c:221
- **相关内核符号：** debugfs_create_file

### err_injct_outbound

- **路径：** /sys/kernel/debug/<子系统>/err_injct_outbound
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_injct_outbound（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/eeh-powernv.c:215
- **相关内核符号：** debugfs_create_file

### err_inject

- **路径：** /sys/kernel/debug/<子系统>/err_inject
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_inject（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:333
- **相关内核符号：** debugfs_create_x64

### err_state

- **路径：** /sys/kernel/debug/<子系统>/err_state
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_state（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:361
- **相关内核符号：** debugfs_create_file_unsafe

### err_stats

- **路径：** /sys/kernel/debug/<子系统>/err_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:363
- **相关内核符号：** debugfs_create_file

### err_verbosity

- **路径：** /sys/kernel/debug/<子系统>/err_verbosity
- **类型：** debugfs（x16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 err_verbosity（debugfs_create_x16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/arm/display/komeda/komeda_dev.c:52
- **相关内核符号：** debugfs_create_x16

### errmaxlimit

- **路径：** /sys/kernel/debug/<子系统>/errmaxlimit
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 errmaxlimit（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/smartreflex.c:897
- **相关内核符号：** debugfs_create_x32

### error

- **路径：** /sys/kernel/debug/<子系统>/error
- **类型：** debugfs（errno）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error（debugfs_create_errno）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/notifier-error-inject.c:75
- **相关内核符号：** debugfs_create_errno

### error

- **路径：** /sys/kernel/debug/<子系统>/error
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/scsi_debug.c:6681
- **相关内核符号：** debugfs_create_file

### error_count

- **路径：** /sys/kernel/debug/<子系统>/error_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:834
- **相关内核符号：** debugfs_create_u32

### error_counter

- **路径：** /sys/kernel/debug/<子系统>/error_counter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error_counter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1749
- **相关内核符号：** debugfs_create_file

### error_inject

- **路径：** /sys/kernel/debug/<子系统>/error_inject
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error_inject（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1079
- **相关内核符号：** debugfs_create_file_unsafe

### error_injection

- **路径：** /sys/kernel/debug/<子系统>/error_injection
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error_injection（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/error-inject.c:219
- **相关内核符号：** debugfs_create_dir

### error_type

- **路径：** /sys/kernel/debug/<子系统>/error_type
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error_type（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1077
- **相关内核符号：** debugfs_create_file_unsafe

### error_type

- **路径：** /sys/kernel/debug/<子系统>/error_type
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 error_type（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/npcm_edac.c:296
- **相关内核符号：** debugfs_create_x8

### errors

- **路径：** /sys/kernel/debug/<子系统>/errors
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 errors（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1261
- **相关内核符号：** debugfs_create_file

### errors

- **路径：** /sys/kernel/debug/<子系统>/errors
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 errors（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:52
- **相关内核符号：** debugfs_create_u32

### errweight

- **路径：** /sys/kernel/debug/<子系统>/errweight
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 errweight（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/smartreflex.c:895
- **相关内核符号：** debugfs_create_x32

### esw

- **路径：** /sys/kernel/debug/<子系统>/esw
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 esw（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/eswitch.c:2013
- **相关内核符号：** debugfs_create_dir

### ethtool

- **路径：** /sys/kernel/debug/<子系统>/ethtool
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ethtool（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:253
- **相关内核符号：** debugfs_create_dir

### event_log

- **路径：** /sys/kernel/debug/<子系统>/event_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 event_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/idxd/debugfs.c:106
- **相关内核符号：** debugfs_create_file

### events

- **路径：** /sys/kernel/debug/<子系统>/events
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 events（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mhi/host/debugfs.c:386
- **相关内核符号：** debugfs_create_file

### events

- **路径：** /sys/kernel/debug/<子系统>/events
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 events（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-debug.c:3811
- **相关内核符号：** debugfs_create_file

### exact_drop_cnt

- **路径：** /sys/kernel/debug/<子系统>/exact_drop_cnt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 exact_drop_cnt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3722
- **相关内核符号：** debugfs_create_file

### exact_entries

- **路径：** /sys/kernel/debug/<子系统>/exact_entries
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 exact_entries（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3716
- **相关内核符号：** debugfs_create_file

### exact_info

- **路径：** /sys/kernel/debug/<子系统>/exact_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 exact_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3719
- **相关内核符号：** debugfs_create_file

### exception

- **路径：** /sys/kernel/debug/<子系统>/exception
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 exception（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/ipc4-telemetry.c:94
- **相关内核符号：** debugfs_create_file

### exception_event_mask

- **路径：** /sys/kernel/debug/<子系统>/exception_event_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 exception_event_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ufs/core/ufs-debugfs.c:229
- **相关内核符号：** debugfs_create_file

### exception_event_rate_limit_ms

- **路径：** /sys/kernel/debug/<子系统>/exception_event_rate_limit_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 exception_event_rate_limit_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ufs/core/ufs-debugfs.c:231
- **相关内核符号：** debugfs_create_u32

### exec_quantum_ms

- **路径：** /sys/kernel/debug/<子系统>/exec_quantum_ms
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 exec_quantum_ms（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:316
- **相关内核符号：** debugfs_create_file_unsafe

### expert_analysis_mode

- **路径：** /sys/kernel/debug/<子系统>/expert_analysis_mode
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 expert_analysis_mode（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/mtdcore.c:2605
- **相关内核符号：** debugfs_create_bool

### extAcc

- **路径：** /sys/kernel/debug/<子系统>/extAcc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 extAcc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6373
- **相关内核符号：** debugfs_create_file

### ext_csd

- **路径：** /sys/kernel/debug/<子系统>/ext_csd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ext_csd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/block.c:3205
- **相关内核符号：** debugfs_create_file

### ext_mac_addr

- **路径：** /sys/kernel/debug/<子系统>/ext_mac_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ext_mac_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:594
- **相关内核符号：** debugfs_create_file

### ext_rx_stats

- **路径：** /sys/kernel/debug/<子系统>/ext_rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ext_rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1495
- **相关内核符号：** debugfs_create_file

### ext_rx_stats

- **路径：** /sys/kernel/debug/<子系统>/ext_rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ext_rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1500
- **相关内核符号：** debugfs_create_file

### ext_tx_stats

- **路径：** /sys/kernel/debug/<子系统>/ext_tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ext_tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1492
- **相关内核符号：** debugfs_create_file

### external_lba_start

- **路径：** /sys/kernel/debug/<子系统>/external_lba_start
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 external_lba_start（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:235
- **相关内核符号：** debugfs_create_x64

### external_lbasize

- **路径：** /sys/kernel/debug/<子系统>/external_lbasize
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 external_lbasize（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:241
- **相关内核符号：** debugfs_create_u32

### external_nlba

- **路径：** /sys/kernel/debug/<子系统>/external_nlba
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 external_nlba（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:240
- **相关内核符号：** debugfs_create_x32

### extfrag

- **路径：** /sys/kernel/debug/<子系统>/extfrag
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 extfrag（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/vmstat.c:2419
- **相关内核符号：** debugfs_create_dir

### extfrag_index

- **路径：** /sys/kernel/debug/<子系统>/extfrag_index
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 extfrag_index（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/vmstat.c:2424
- **相关内核符号：** debugfs_create_file

### eye

- **路径：** /sys/kernel/debug/<子系统>/eye
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 eye（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1756
- **相关内核符号：** debugfs_create_file

### f0000_segment

- **路径：** /sys/kernel/debug/<子系统>/f0000_segment
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 f0000_segment（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1393
- **相关内核符号：** debugfs_create_blob

### f2fs

- **路径：** /sys/kernel/debug/<子系统>/f2fs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 f2fs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/f2fs/debug.c:840
- **相关内核符号：** debugfs_create_dir

### fadump_region

- **路径：** /sys/kernel/debug/<子系统>/fadump_region
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fadump_region（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/fadump.c:1592
- **相关内核符号：** debugfs_create_file

### fail_next_enable

- **路径：** /sys/kernel/debug/<子系统>/fail_next_enable
- **类型：** debugfs（file_aux）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_next_enable（debugfs_create_file_aux）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/hwstats.c:434
- **相关内核符号：** debugfs_create_file_aux

### fail_nexthop_bucket_replace

- **路径：** /sys/kernel/debug/<子系统>/fail_nexthop_bucket_replace
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_nexthop_bucket_replace（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/fib.c:1535
- **相关内核符号：** debugfs_create_bool

### fail_recover

- **路径：** /sys/kernel/debug/<子系统>/fail_recover
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_recover（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/health.c:212
- **相关内核符号：** debugfs_create_bool

### fail_reload

- **路径：** /sys/kernel/debug/<子系统>/fail_reload
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_reload（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:330
- **相关内核符号：** debugfs_create_bool

### fail_res_nexthop_group_replace

- **路径：** /sys/kernel/debug/<子系统>/fail_res_nexthop_group_replace
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_res_nexthop_group_replace（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/fib.c:1531
- **相关内核符号：** debugfs_create_bool

### fail_reset

- **路径：** /sys/kernel/debug/<子系统>/fail_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/scsi_debug.c:1276
- **相关内核符号：** debugfs_create_file

### fail_route_delete

- **路径：** /sys/kernel/debug/<子系统>/fail_route_delete
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_route_delete（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/fib.c:1542
- **相关内核符号：** debugfs_create_bool

### fail_route_offload

- **路径：** /sys/kernel/debug/<子系统>/fail_route_offload
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_route_offload（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/fib.c:1527
- **相关内核符号：** debugfs_create_bool

### fail_trap_drop_counter_get

- **路径：** /sys/kernel/debug/<子系统>/fail_trap_drop_counter_get
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_trap_drop_counter_get（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:352
- **相关内核符号：** debugfs_create_bool

### fail_trap_group_set

- **路径：** /sys/kernel/debug/<子系统>/fail_trap_group_set
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_trap_group_set（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:334
- **相关内核符号：** debugfs_create_bool

### fail_trap_policer_counter_get

- **路径：** /sys/kernel/debug/<子系统>/fail_trap_policer_counter_get
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_trap_policer_counter_get（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:340
- **相关内核符号：** debugfs_create_bool

### fail_trap_policer_set

- **路径：** /sys/kernel/debug/<子系统>/fail_trap_policer_set
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fail_trap_policer_set（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:337
- **相关内核符号：** debugfs_create_bool

### failed

- **路径：** /sys/kernel/debug/<子系统>/failed
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 failed（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:246
- **相关内核符号：** debugfs_create_u64

### failed_mbox_status

- **路径：** /sys/kernel/debug/<子系统>/failed_mbox_status
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 failed_mbox_status（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:247
- **相关内核符号：** debugfs_create_u64

### fair_server

- **路径：** /sys/kernel/debug/<子系统>/fair_server
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fair_server（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:476
- **相关内核符号：** debugfs_create_dir

### fake_inject

- **路径：** /sys/kernel/debug/<子系统>/fake_inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fake_inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/debugfs.c:79
- **相关内核符号：** debugfs_create_file

### fake_inject_count

- **路径：** /sys/kernel/debug/<子系统>/fake_inject_count
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fake_inject_count（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/debugfs.c:76
- **相关内核符号：** debugfs_create_u16

### fake_inject_ue

- **路径：** /sys/kernel/debug/<子系统>/fake_inject_ue
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fake_inject_ue（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/debugfs.c:73
- **相关内核符号：** debugfs_create_bool

### fake_panic

- **路径：** /sys/kernel/debug/<子系统>/fake_panic
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fake_panic（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/cpu/mce/core.c:2912
- **相关内核符号：** debugfs_create_file_unsafe

### fault_addr

- **路径：** /sys/kernel/debug/<子系统>/fault_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fault_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:73
- **相关内核符号：** debugfs_create_file

### fault_around_bytes

- **路径：** /sys/kernel/debug/<子系统>/fault_around_bytes
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fault_around_bytes（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/memory.c:5653
- **相关内核符号：** debugfs_create_file_unsafe

### fault_detail

- **路径：** /sys/kernel/debug/<子系统>/fault_detail
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fault_detail（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:75
- **相关内核符号：** debugfs_create_file

### fault_inject

- **路径：** /sys/kernel/debug/<子系统>/fault_inject
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fault_inject（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:250
- **相关内核符号：** debugfs_create_dir

### fault_stats

- **路径：** /sys/kernel/debug/<子系统>/fault_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fault_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:239
- **相关内核符号：** debugfs_create_file

### fault_status

- **路径：** /sys/kernel/debug/<子系统>/fault_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fault_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:77
- **相关内核符号：** debugfs_create_file

### fc_trace

- **路径：** /sys/kernel/debug/<子系统>/fc_trace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fc_trace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:392
- **相关内核符号：** debugfs_create_file

### fc_trace_clear

- **路径：** /sys/kernel/debug/<子系统>/fc_trace_clear
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fc_trace_clear（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:378
- **相关内核符号：** debugfs_create_file

### fc_trace_enable

- **路径：** /sys/kernel/debug/<子系统>/fc_trace_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fc_trace_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:372
- **相关内核符号：** debugfs_create_file

### fc_trace_rdata

- **路径：** /sys/kernel/debug/<子系统>/fc_trace_rdata
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fc_trace_rdata（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:385
- **相关内核符号：** debugfs_create_file

### fce

- **路径：** /sys/kernel/debug/<子系统>/fce
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fce（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:729
- **相关内核符号：** debugfs_create_file

### fdb

- **路径：** /sys/kernel/debug/<子系统>/fdb
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fdb（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/steering/hws/debug.c:477
- **相关内核符号：** debugfs_create_dir

### fdb

- **路径：** /sys/kernel/debug/<子系统>/fdb
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fdb（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/steering/sws/dr_dbg.c:1172
- **相关内核符号：** debugfs_create_dir

### fdb

- **路径：** /sys/kernel/debug/<子系统>/fdb
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fdb（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/esw/bridge_debugfs.c:67
- **相关内核符号：** debugfs_create_file

### fe_regs

- **路径：** /sys/kernel/debug/<子系统>/fe_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fe_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/raspberrypi/rp1-cfe/pisp-fe.c:548
- **相关内核符号：** debugfs_create_file

### feature_code

- **路径：** /sys/kernel/debug/<子系统>/feature_code
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 feature_code（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:646
- **相关内核符号：** debugfs_create_u32

### features

- **路径：** /sys/kernel/debug/<子系统>/features
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 features（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:498
- **相关内核符号：** debugfs_create_file

### features

- **路径：** /sys/kernel/debug/<子系统>/features
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 features（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:317
- **相关内核符号：** debugfs_create_file

### features

- **路径：** /sys/kernel/debug/<子系统>/features
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 features（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_vbif.c:310
- **相关内核符号：** debugfs_create_u32

### features

- **路径：** /sys/kernel/debug/<子系统>/features
- **类型：** debugfs（xul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 features（debugfs_create_xul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_hw_sspp.c:652
- **相关内核符号：** debugfs_create_xul

### ffe

- **路径：** /sys/kernel/debug/<子系统>/ffe
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ffe（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4867
- **相关内核符号：** debugfs_create_dir

### fib

- **路径：** /sys/kernel/debug/<子系统>/fib
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fib（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/fib.c:1522
- **相关内核符号：** debugfs_create_dir

### fifo

- **路径：** /sys/kernel/debug/<子系统>/fifo
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fifo（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4570
- **相关内核符号：** debugfs_create_dir

### fifo

- **路径：** /sys/kernel/debug/<子系统>/fifo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fifo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc2/debugfs.c:302
- **相关内核符号：** debugfs_create_file

### fifo_data

- **路径：** /sys/kernel/debug/<子系统>/fifo_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fifo_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4633
- **相关内核符号：** debugfs_create_file

### fifo_full_timer_period

- **路径：** /sys/kernel/debug/<子系统>/fifo_full_timer_period
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fifo_full_timer_period（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/ipc4-mtrace.c:395
- **相关内核符号：** debugfs_create_u32

### fifo_size

- **路径：** /sys/kernel/debug/<子系统>/fifo_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fifo_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/qaic/qaic_debugfs.c:116
- **相关内核符号：** debugfs_create_file

### file

- **路径：** /sys/kernel/debug/<子系统>/file
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 file（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:463
- **相关内核符号：** debugfs_create_file

### filter

- **路径：** /sys/kernel/debug/<子系统>/filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/ipc3-dtrace.c:237
- **相关内核符号：** debugfs_create_file

### filter_feature_add

- **路径：** /sys/kernel/debug/<子系统>/filter_feature_add
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 filter_feature_add（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/virtio/virtio_debug.c:87
- **相关内核符号：** debugfs_create_file

### filter_feature_del

- **路径：** /sys/kernel/debug/<子系统>/filter_feature_del
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 filter_feature_del（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/virtio/virtio_debug.c:89
- **相关内核符号：** debugfs_create_file

### filter_features

- **路径：** /sys/kernel/debug/<子系统>/filter_features
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 filter_features（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/virtio/virtio_debug.c:83
- **相关内核符号：** debugfs_create_file

### filter_features_clear

- **路径：** /sys/kernel/debug/<子系统>/filter_features_clear
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 filter_features_clear（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/virtio/virtio_debug.c:85
- **相关内核符号：** debugfs_create_file

### filters

- **路径：** /sys/kernel/debug/<子系统>/filters
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 filters（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:284
- **相关内核符号：** debugfs_create_file

### fimc_is

- **路径：** /sys/kernel/debug/<子系统>/fimc_is
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fimc_is（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/samsung/exynos4-is/fimc-is.c:761
- **相关内核符号：** debugfs_create_dir

### finalize

- **路径：** /sys/kernel/debug/<子系统>/finalize
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 finalize（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:196
- **相关内核符号：** debugfs_create_file

### firmware

- **路径：** /sys/kernel/debug/<子系统>/firmware
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/cavium/nitrox/nitrox_debugfs.c:67
- **相关内核符号：** debugfs_create_file

### firmware_date

- **路径：** /sys/kernel/debug/<子系统>/firmware_date
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_date（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16475.c:292
- **相关内核符号：** debugfs_create_file

### firmware_date

- **路径：** /sys/kernel/debug/<子系统>/firmware_date
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_date（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16550.c:407
- **相关内核符号：** debugfs_create_file

### firmware_date

- **路径：** /sys/kernel/debug/<子系统>/firmware_date
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_date（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16480.c:315
- **相关内核符号：** debugfs_create_file_unsafe

### firmware_file

- **路径：** /sys/kernel/debug/<子系统>/firmware_file
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_file（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:354
- **相关内核符号：** debugfs_create_str

### firmware_info

- **路径：** /sys/kernel/debug/<子系统>/firmware_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:356
- **相关内核符号：** debugfs_create_file

### firmware_revision

- **路径：** /sys/kernel/debug/<子系统>/firmware_revision
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_revision（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16475.c:290
- **相关内核符号：** debugfs_create_file

### firmware_revision

- **路径：** /sys/kernel/debug/<子系统>/firmware_revision
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_revision（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16550.c:405
- **相关内核符号：** debugfs_create_file

### firmware_revision

- **路径：** /sys/kernel/debug/<子系统>/firmware_revision
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_revision（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16480.c:313
- **相关内核符号：** debugfs_create_file_unsafe

### firmware_version

- **路径：** /sys/kernel/debug/<子系统>/firmware_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/aquacomputer_d5next.c:1535
- **相关内核符号：** debugfs_create_file

### firmware_version

- **路径：** /sys/kernel/debug/<子系统>/firmware_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/corsair-cpro.c:579
- **相关内核符号：** debugfs_create_file

### firmware_version

- **路径：** /sys/kernel/debug/<子系统>/firmware_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/gigabyte_waterforce.c:309
- **相关内核符号：** debugfs_create_file

### firmware_version

- **路径：** /sys/kernel/debug/<子系统>/firmware_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/nzxt-kraken3.c:870
- **相关内核符号：** debugfs_create_file

### firmware_version

- **路径：** /sys/kernel/debug/<子系统>/firmware_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/sg2042-mcu.c:294
- **相关内核符号：** debugfs_create_file

### firmware_version

- **路径：** /sys/kernel/debug/<子系统>/firmware_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 firmware_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/bno055/bno055.c:1325
- **相关内核符号：** debugfs_create_file

### fix_core_ab_vote

- **路径：** /sys/kernel/debug/<子系统>/fix_core_ab_vote
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fix_core_ab_vote（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:494
- **相关内核符号：** debugfs_create_u32

### fix_core_clk_rate

- **路径：** /sys/kernel/debug/<子系统>/fix_core_clk_rate
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fix_core_clk_rate（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:490
- **相关内核符号：** debugfs_create_u64

### fix_core_ib_vote

- **路径：** /sys/kernel/debug/<子系统>/fix_core_ib_vote
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fix_core_ib_vote（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:492
- **相关内核符号：** debugfs_create_u32

### fixed_code

- **路径：** /sys/kernel/debug/<子系统>/fixed_code
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fixed_code（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4834
- **相关内核符号：** debugfs_create_file

### fixed_code_1

- **路径：** /sys/kernel/debug/<子系统>/fixed_code_1
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fixed_code_1（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4839
- **相关内核符号：** debugfs_create_file

### fixed_rate

- **路径：** /sys/kernel/debug/<子系统>/fixed_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fixed_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1417
- **相关内核符号：** debugfs_create_file

### fixed_rate

- **路径：** /sys/kernel/debug/<子系统>/fixed_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fixed_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:1036
- **相关内核符号：** debugfs_create_file

### fixed_rate_idx

- **路径：** /sys/kernel/debug/<子系统>/fixed_rate_idx
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fixed_rate_idx（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/rc80211_minstrel_ht.c:1969
- **相关内核符号：** debugfs_create_u32

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/mtip32xx/mtip32xx.c:2278
- **相关内核符号：** debugfs_create_file

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/nbd.c:1843
- **相关内核符号：** debugfs_create_file

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lag/debugfs.c:174
- **相关内核符号：** debugfs_create_file

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/dlm/debug_fs.c:748
- **相关内核符号：** debugfs_create_file

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:136
- **相关内核符号：** debugfs_create_file

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:578
- **相关内核符号：** debugfs_create_file

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1104
- **相关内核符号：** debugfs_create_x32

### flags

- **路径：** /sys/kernel/debug/<子系统>/flags
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flags（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:252
- **相关内核符号：** debugfs_create_x32

### flash

- **路径：** /sys/kernel/debug/<子系统>/flash
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-picolcd_debugfs.c:863
- **相关内核符号：** debugfs_create_file

### flash

- **路径：** /sys/kernel/debug/<子系统>/flash
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/chelsio/cxgb4/cxgb4_debugfs.c:3885
- **相关内核符号：** debugfs_create_file_size

### flash_count

- **路径：** /sys/kernel/debug/<子系统>/flash_count
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash_count（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/gyro/adis16136.c:152
- **相关内核符号：** debugfs_create_file_unsafe

### flash_count

- **路径：** /sys/kernel/debug/<子系统>/flash_count
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash_count（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16400.c:288
- **相关内核符号：** debugfs_create_file_unsafe

### flash_count

- **路径：** /sys/kernel/debug/<子系统>/flash_count
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash_count（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16460.c:138
- **相关内核符号：** debugfs_create_file_unsafe

### flash_count

- **路径：** /sys/kernel/debug/<子系统>/flash_count
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash_count（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16475.c:288
- **相关内核符号：** debugfs_create_file_unsafe

### flash_count

- **路径：** /sys/kernel/debug/<子系统>/flash_count
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash_count（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16480.c:321
- **相关内核符号：** debugfs_create_file_unsafe

### flash_count

- **路径：** /sys/kernel/debug/<子系统>/flash_count
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash_count（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16550.c:409
- **相关内核符号：** debugfs_create_file_unsafe

### flash_key

- **路径：** /sys/kernel/debug/<子系统>/flash_key
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flash_key（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:397
- **相关内核符号：** debugfs_create_file

### flip_threshold

- **路径：** /sys/kernel/debug/<子系统>/flip_threshold
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flip_threshold（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/nouveau/dispnv50/crc.c:722
- **相关内核符号：** debugfs_create_file

### flow_table

- **路径：** /sys/kernel/debug/<子系统>/flow_table
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flow_table（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:654
- **相关内核符号：** debugfs_create_dir

### flowid

- **路径：** /sys/kernel/debug/<子系统>/flowid
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flowid（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:512
- **相关内核符号：** debugfs_create_file

### flowid

- **路径：** /sys/kernel/debug/<子系统>/flowid
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flowid（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:529
- **相关内核符号：** debugfs_create_file

### flows

- **路径：** /sys/kernel/debug/<子系统>/flows
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flows（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/usnic/usnic_debugfs.c:116
- **相关内核符号：** debugfs_create_dir

### flows

- **路径：** /sys/kernel/debug/<子系统>/flows
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 flows（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:512
- **相关内核符号：** debugfs_create_dir

### fmpm

- **路径：** /sys/kernel/debug/<子系统>/fmpm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fmpm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/amd/fmpm.c:965
- **相关内核符号：** debugfs_create_dir

### fnic

- **路径：** /sys/kernel/debug/<子系统>/fnic
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fnic（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:44
- **相关内核符号：** debugfs_create_dir

### force

- **路径：** /sys/kernel/debug/<子系统>/force
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:796
- **相关内核符号：** debugfs_create_file

### force_bredr_smp

- **路径：** /sys/kernel/debug/<子系统>/force_bredr_smp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_bredr_smp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:648
- **相关内核符号：** debugfs_create_file

### force_devcoredump

- **路径：** /sys/kernel/debug/<子系统>/force_devcoredump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_devcoredump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_vhci.c:401
- **相关内核符号：** debugfs_create_file

### force_ecc_error

- **路径：** /sys/kernel/debug/<子系统>/force_ecc_error
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_ecc_error（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/npcm_edac.c:299
- **相关内核符号：** debugfs_create_file

### force_no_mitm

- **路径：** /sys/kernel/debug/<子系统>/force_no_mitm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_no_mitm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1252
- **相关内核符号：** debugfs_create_file

### force_poll_sync

- **路径：** /sys/kernel/debug/<子系统>/force_poll_sync
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_poll_sync（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btusb.c:4397
- **相关内核符号：** debugfs_create_file

### force_recovery

- **路径：** /sys/kernel/debug/<子系统>/force_recovery
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_recovery（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:489
- **相关内核符号：** debugfs_create_file

### force_reset

- **路径：** /sys/kernel/debug/<子系统>/force_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_debugfs.c:423
- **相关内核符号：** debugfs_create_file

### force_reset_sync

- **路径：** /sys/kernel/debug/<子系统>/force_reset_sync
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_reset_sync（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_debugfs.c:424
- **相关内核符号：** debugfs_create_file

### force_roam

- **路径：** /sys/kernel/debug/<子系统>/force_roam
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_roam（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1834
- **相关内核符号：** debugfs_create_file

### force_static_address

- **路径：** /sys/kernel/debug/<子系统>/force_static_address
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_static_address（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1214
- **相关内核符号：** debugfs_create_file

### force_suspend

- **路径：** /sys/kernel/debug/<子系统>/force_suspend
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_suspend（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_vhci.c:387
- **相关内核符号：** debugfs_create_file

### force_timeout_channel

- **路径：** /sys/kernel/debug/<子系统>/force_timeout_channel
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_timeout_channel（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/host1x/debug.c:190
- **相关内核符号：** debugfs_create_u32

### force_timeout_pid

- **路径：** /sys/kernel/debug/<子系统>/force_timeout_pid
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_timeout_pid（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/host1x/debug.c:186
- **相关内核符号：** debugfs_create_u32

### force_timeout_val

- **路径：** /sys/kernel/debug/<子系统>/force_timeout_val
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_timeout_val（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/host1x/debug.c:188
- **相关内核符号：** debugfs_create_u32

### force_wakeup

- **路径：** /sys/kernel/debug/<子系统>/force_wakeup
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_wakeup（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_vhci.c:390
- **相关内核符号：** debugfs_create_file

### force_write_field

- **路径：** /sys/kernel/debug/<子系统>/force_write_field
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 force_write_field（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:636
- **相关内核符号：** debugfs_create_bool

### forcewake_all

- **路径：** /sys/kernel/debug/<子系统>/forcewake_all
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 forcewake_all（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_debugfs.c:438
- **相关内核符号：** debugfs_create_file

### fotg210

- **路径：** /sys/kernel/debug/<子系统>/fotg210
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fotg210（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/fotg210/fotg210-hcd.c:5640
- **相关内核符号：** debugfs_create_dir

### foundry_id

- **路径：** /sys/kernel/debug/<子系统>/foundry_id
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 foundry_id（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:707
- **相关内核符号：** debugfs_create_u32

### fps_show

- **路径：** /sys/kernel/debug/<子系统>/fps_show
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fps_show（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/sti/sti_drv.c:103
- **相关内核符号：** debugfs_create_file

### fpuemustats

- **路径：** /sys/kernel/debug/<子系统>/fpuemustats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fpuemustats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/math-emu/me-debugfs.c:194
- **相关内核符号：** debugfs_create_dir

### fpuemustats_clear

- **路径：** /sys/kernel/debug/<子系统>/fpuemustats_clear
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fpuemustats_clear（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/math-emu/me-debugfs.c:197
- **相关内核符号：** debugfs_create_file

### fq_stats

- **路径：** /sys/kernel/debug/<子系统>/fq_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fq_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/dpseci-debugfs.c:53
- **相关内核符号：** debugfs_create_file

### fq_stats

- **路径：** /sys/kernel/debug/<子系统>/fq_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fq_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/freescale/dpaa2/dpaa2-eth-debugfs.c:183
- **相关内核符号：** debugfs_create_file

### frameerrors

- **路径：** /sys/kernel/debug/<子系统>/frameerrors
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 frameerrors（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:993
- **相关内核符号：** debugfs_create_file

### free

- **路径：** /sys/kernel/debug/<子系统>/free
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 free（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:171
- **相关内核符号：** debugfs_create_file

### free_traces

- **路径：** /sys/kernel/debug/<子系统>/free_traces
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 free_traces（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/slub.c:10115
- **相关内核符号：** debugfs_create_file_aux_num

### frequency

- **路径：** /sys/kernel/debug/<子系统>/frequency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 frequency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:340
- **相关内核符号：** debugfs_create_file

### frequency

- **路径：** /sys/kernel/debug/<子系统>/frequency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 frequency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:93
- **相关内核符号：** debugfs_create_file

### fs

- **路径：** /sys/kernel/debug/<子系统>/fs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_fs.c:1458
- **相关内核符号：** debugfs_create_dir

### fs_state

- **路径：** /sys/kernel/debug/<子系统>/fs_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fs_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/super.c:1074
- **相关内核符号：** debugfs_create_file

### ftm_unprotected

- **路径：** /sys/kernel/debug/<子系统>/ftm_unprotected
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ftm_unprotected（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs-vif.c:825
- **相关内核符号：** debugfs_create_bool

### func_table

- **路径：** /sys/kernel/debug/<子系统>/func_table
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 func_table（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/huawei/hinic/hinic_debugfs.c:294
- **相关内核符号：** debugfs_create_dir

### fw_checksums

- **路径：** /sys/kernel/debug/<子系统>/fw_checksums
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_checksums（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2622
- **相关内核符号：** debugfs_create_file

### fw_counters

- **路径：** /sys/kernel/debug/<子系统>/fw_counters
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_counters（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_fw_counters.c:246
- **相关内核符号：** debugfs_create_file

### fw_dbglog

- **路径：** /sys/kernel/debug/<子系统>/fw_dbglog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_dbglog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2572
- **相关内核符号：** debugfs_create_file

### fw_dbglog_config

- **路径：** /sys/kernel/debug/<子系统>/fw_dbglog_config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_dbglog_config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1501
- **相关内核符号：** debugfs_create_file

### fw_debug

- **路径：** /sys/kernel/debug/<子系统>/fw_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:567
- **相关内核符号：** debugfs_create_file

### fw_debug

- **路径：** /sys/kernel/debug/<子系统>/fw_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7921/debugfs.c:284
- **相关内核符号：** debugfs_create_file

### fw_debug

- **路径：** /sys/kernel/debug/<子系统>/fw_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7925/debugfs.c:309
- **相关内核符号：** debugfs_create_file

### fw_debug_bin

- **路径：** /sys/kernel/debug/<子系统>/fw_debug_bin
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug_bin（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1249
- **相关内核符号：** debugfs_create_file

### fw_debug_bin

- **路径：** /sys/kernel/debug/<子系统>/fw_debug_bin
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug_bin（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:871
- **相关内核符号：** debugfs_create_file

### fw_debug_wa

- **路径：** /sys/kernel/debug/<子系统>/fw_debug_wa
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug_wa（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1248
- **相关内核符号：** debugfs_create_file

### fw_debug_wa

- **路径：** /sys/kernel/debug/<子系统>/fw_debug_wa
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug_wa（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:870
- **相关内核符号：** debugfs_create_file

### fw_debug_wm

- **路径：** /sys/kernel/debug/<子系统>/fw_debug_wm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug_wm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1247
- **相关内核符号：** debugfs_create_file

### fw_debug_wm

- **路径：** /sys/kernel/debug/<子系统>/fw_debug_wm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_debug_wm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:869
- **相关内核符号：** debugfs_create_file

### fw_dyndbg

- **路径：** /sys/kernel/debug/<子系统>/fw_dyndbg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_dyndbg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:495
- **相关内核符号：** debugfs_create_file

### fw_id

- **路径：** /sys/kernel/debug/<子系统>/fw_id
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_id（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/cirrus/cs_dsp.c:549
- **相关内核符号：** debugfs_create_x32

### fw_level

- **路径：** /sys/kernel/debug/<子系统>/fw_level
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_level（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/qcom/venus/dbgfs.c:18
- **相关内核符号：** debugfs_create_x32

### fw_lib_path

- **路径：** /sys/kernel/debug/<子系统>/fw_lib_path
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_lib_path（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:335
- **相关内核符号：** debugfs_create_str

### fw_lib_path

- **路径：** /sys/kernel/debug/<子系统>/fw_lib_path
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_lib_path（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:345
- **相关内核符号：** debugfs_create_str

### fw_load_status

- **路径：** /sys/kernel/debug/<子系统>/fw_load_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_load_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pt5161l.c:573
- **相关内核符号：** debugfs_create_file

### fw_log

- **路径：** /sys/kernel/debug/<子系统>/fw_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:497
- **相关内核符号：** debugfs_create_file

### fw_log

- **路径：** /sys/kernel/debug/<子系统>/fw_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/samsung/exynos4-is/fimc-is.c:763
- **相关内核符号：** debugfs_create_file

### fw_log

- **路径：** /sys/kernel/debug/<子系统>/fw_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:252
- **相关内核符号：** debugfs_create_file

### fw_name

- **路径：** /sys/kernel/debug/<子系统>/fw_name
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_name（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:351
- **相关内核符号：** debugfs_create_str

### fw_pages_alloc_failed

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_alloc_failed
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_alloc_failed（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:292
- **相关内核符号：** debugfs_create_u32

### fw_pages_ec_vfs

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_ec_vfs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_ec_vfs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:289
- **相关内核符号：** debugfs_create_u32

### fw_pages_give_dropped

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_give_dropped
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_give_dropped（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:293
- **相关内核符号：** debugfs_create_u32

### fw_pages_host_pf

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_host_pf
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_host_pf（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:291
- **相关内核符号：** debugfs_create_u32

### fw_pages_reclaim_discard

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_reclaim_discard
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_reclaim_discard（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:294
- **相关内核符号：** debugfs_create_u32

### fw_pages_sfs

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_sfs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_sfs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:290
- **相关内核符号：** debugfs_create_u32

### fw_pages_total

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_total
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_total（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:287
- **相关内核符号：** debugfs_create_u32

### fw_pages_vfs

- **路径：** /sys/kernel/debug/<子系统>/fw_pages_vfs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_pages_vfs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:288
- **相关内核符号：** debugfs_create_u32

### fw_patched

- **路径：** /sys/kernel/debug/<子系统>/fw_patched
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_patched（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/codecs/cs35l56.c:960
- **相关内核符号：** debugfs_create_bool

### fw_path

- **路径：** /sys/kernel/debug/<子系统>/fw_path
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_path（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:326
- **相关内核符号：** debugfs_create_str

### fw_profile

- **路径：** /sys/kernel/debug/<子系统>/fw_profile
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_profile（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:324
- **相关内核符号：** debugfs_create_dir

### fw_profiling_freq_drive

- **路径：** /sys/kernel/debug/<子系统>/fw_profiling_freq_drive
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_profiling_freq_drive（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:514
- **相关内核符号：** debugfs_create_file

### fw_regs

- **路径：** /sys/kernel/debug/<子系统>/fw_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:425
- **相关内核符号：** debugfs_create_file

### fw_reset_stats

- **路径：** /sys/kernel/debug/<子系统>/fw_reset_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_reset_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2545
- **相关内核符号：** debugfs_create_file

### fw_resource_count

- **路径：** /sys/kernel/debug/<子系统>/fw_resource_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_resource_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:720
- **相关内核符号：** debugfs_create_file

### fw_stats

- **路径：** /sys/kernel/debug/<子系统>/fw_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:931
- **相关内核符号：** debugfs_create_dir

### fw_stats

- **路径：** /sys/kernel/debug/<子系统>/fw_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1452
- **相关内核符号：** debugfs_create_dir

### fw_stats

- **路径：** /sys/kernel/debug/<子系统>/fw_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ti/wl12xx/debugfs.c:117
- **相关内核符号：** debugfs_create_dir

### fw_stats

- **路径：** /sys/kernel/debug/<子系统>/fw_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ti/wl18xx/debugfs.c:408
- **相关内核符号：** debugfs_create_dir

### fw_stats

- **路径：** /sys/kernel/debug/<子系统>/fw_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2542
- **相关内核符号：** debugfs_create_file

### fw_trace_destination_mask

- **路径：** /sys/kernel/debug/<子系统>/fw_trace_destination_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_trace_destination_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:499
- **相关内核符号：** debugfs_create_file

### fw_trace_hw_comp_mask

- **路径：** /sys/kernel/debug/<子系统>/fw_trace_hw_comp_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_trace_hw_comp_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:501
- **相关内核符号：** debugfs_create_file

### fw_trace_level

- **路径：** /sys/kernel/debug/<子系统>/fw_trace_level
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_trace_level（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:503
- **相关内核符号：** debugfs_create_file

### fw_update_flash_chunk_time_ms

- **路径：** /sys/kernel/debug/<子系统>/fw_update_flash_chunk_time_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_update_flash_chunk_time_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:317
- **相关内核符号：** debugfs_create_u32

### fw_update_overwrite_mask

- **路径：** /sys/kernel/debug/<子系统>/fw_update_overwrite_mask
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_update_overwrite_mask（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:315
- **相关内核符号：** debugfs_create_u32

### fw_update_status

- **路径：** /sys/kernel/debug/<子系统>/fw_update_status
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_update_status（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:313
- **相关内核符号：** debugfs_create_bool

### fw_util_wa

- **路径：** /sys/kernel/debug/<子系统>/fw_util_wa
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_util_wa（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1252
- **相关内核符号：** debugfs_create_file

### fw_util_wa

- **路径：** /sys/kernel/debug/<子系统>/fw_util_wa
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_util_wa（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:873
- **相关内核符号：** debugfs_create_file

### fw_util_wm

- **路径：** /sys/kernel/debug/<子系统>/fw_util_wm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_util_wm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1250
- **相关内核符号：** debugfs_create_file

### fw_ver

- **路径：** /sys/kernel/debug/<子系统>/fw_ver
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_ver（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pt5161l.c:570
- **相关内核符号：** debugfs_create_file

### fw_version

- **路径：** /sys/kernel/debug/<子系统>/fw_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/acbel-fsg032.c:48
- **相关内核符号：** debugfs_create_file

### fw_version

- **路径：** /sys/kernel/debug/<子系统>/fw_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/ibm-cffps.c:573
- **相关内核符号：** debugfs_create_file

### fw_version

- **路径：** /sys/kernel/debug/<子系统>/fw_version
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fw_version（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/cirrus/cs_dsp.c:550
- **相关内核符号：** debugfs_create_x32

### fwdata

- **路径：** /sys/kernel/debug/<子系统>/fwdata
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fwdata（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3121
- **相关内核符号：** debugfs_create_file

### fwlog

- **路径：** /sys/kernel/debug/<子系统>/fwlog
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fwlog（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/libie/fwlog.c:869
- **相关内核符号：** debugfs_create_dir

### fwlog

- **路径：** /sys/kernel/debug/<子系统>/fwlog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fwlog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1808
- **相关内核符号：** debugfs_create_file

### fwlog_block

- **路径：** /sys/kernel/debug/<子系统>/fwlog_block
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fwlog_block（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1810
- **相关内核符号：** debugfs_create_file

### fwlog_data

- **路径：** /sys/kernel/debug/<子系统>/fwlog_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fwlog_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:612
- **相关内核符号：** debugfs_create_file

### fwlog_data

- **路径：** /sys/kernel/debug/<子系统>/fwlog_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fwlog_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:393
- **相关内核符号：** debugfs_create_file

### fwlog_mask

- **路径：** /sys/kernel/debug/<子系统>/fwlog_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 fwlog_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1813
- **相关内核符号：** debugfs_create_file

### gb_loopback

- **路径：** /sys/kernel/debug/<子系统>/gb_loopback
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gb_loopback（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/staging/greybus/loopback.c:1149
- **相关内核符号：** debugfs_create_dir

### gcov

- **路径：** /sys/kernel/debug/<子系统>/gcov
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gcov（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/gcov/fs.c:871
- **相关内核符号：** debugfs_create_dir

### gdd

- **路径：** /sys/kernel/debug/<子系统>/gdd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gdd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hsi/controllers/omap_ssi_core.c:122
- **相关内核符号：** debugfs_create_dir

### get

- **路径：** /sys/kernel/debug/<子系统>/get
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 get（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:162
- **相关内核符号：** debugfs_create_file

### get_err

- **路径：** /sys/kernel/debug/<子系统>/get_err
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 get_err（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:255
- **相关内核符号：** debugfs_create_u32

### gfs2

- **路径：** /sys/kernel/debug/<子系统>/gfs2
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gfs2（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/gfs2/glock.c:2906
- **相关内核符号：** debugfs_create_dir

### ggrp

- **路径：** /sys/kernel/debug/<子系统>/ggrp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ggrp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/asus_atk0110.c:799
- **相关内核符号：** debugfs_create_file

### gitm

- **路径：** /sys/kernel/debug/<子系统>/gitm
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gitm（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/asus_atk0110.c:798
- **相关内核符号：** debugfs_create_file_unsafe

### global

- **路径：** /sys/kernel/debug/<子系统>/global
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 global（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/block/dasd.c:1100
- **相关内核符号：** debugfs_create_dir

### global

- **路径：** /sys/kernel/debug/<子系统>/global
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 global（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3924
- **相关内核符号：** debugfs_create_file

### global_stats

- **路径：** /sys/kernel/debug/<子系统>/global_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 global_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/iaa/iaa_crypto_stats.c:256
- **相关内核符号：** debugfs_create_file

### glockfd

- **路径：** /sys/kernel/debug/<子系统>/glockfd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 glockfd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/gfs2/glock.c:2888
- **相关内核符号：** debugfs_create_file

### glocks

- **路径：** /sys/kernel/debug/<子系统>/glocks
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 glocks（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/gfs2/glock.c:2885
- **相关内核符号：** debugfs_create_file

### glstats

- **路径：** /sys/kernel/debug/<子系统>/glstats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 glstats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/gfs2/glock.c:2891
- **相关内核符号：** debugfs_create_file

### go

- **路径：** /sys/kernel/debug/<子系统>/go
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 go（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:350
- **相关内核符号：** debugfs_create_file

### gpe

- **路径：** /sys/kernel/debug/<子系统>/gpe
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gpe（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/ec_sys.c:122
- **相关内核符号：** debugfs_create_x32

### gpio

- **路径：** /sys/kernel/debug/<子系统>/gpio
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gpio（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpiolib.c:5388
- **相关内核符号：** debugfs_create_file

### gpio_ctl

- **路径：** /sys/kernel/debug/<子系统>/gpio_ctl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gpio_ctl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/dell/alienware-wmi-wmax.c:1519
- **相关内核符号：** debugfs_create_dir

### gpio_mask

- **路径：** /sys/kernel/debug/<子系统>/gpio_mask
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gpio_mask（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1434
- **相关内核符号：** debugfs_create_u32

### gpio_val

- **路径：** /sys/kernel/debug/<子系统>/gpio_val
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gpio_val（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1436
- **相关内核符号：** debugfs_create_u32

### gpiogap

- **路径：** /sys/kernel/debug/<子系统>/gpiogap
- **类型：** debugfs（x16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gpiogap（debugfs_create_x16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:161
- **相关内核符号：** debugfs_create_x16

### gpu

- **路径：** /sys/kernel/debug/<子系统>/gpu
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gpu（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:372
- **相关内核符号：** debugfs_create_file

### greedy_time_ms

- **路径：** /sys/kernel/debug/<子系统>/greedy_time_ms
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 greedy_time_ms（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/hiperdispatch.c:403
- **相关内核符号：** debugfs_create_file

### greybus

- **路径：** /sys/kernel/debug/<子系统>/greybus
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 greybus（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/greybus/debugfs.c:16
- **相关内核符号：** debugfs_create_dir

### group

- **路径：** /sys/kernel/debug/<子系统>/group
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 group（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/virtual/mac80211_hwsim.c:5825
- **相关内核符号：** debugfs_create_file

### group_asym_prefer_cpu

- **路径：** /sys/kernel/debug/<子系统>/group_asym_prefer_cpu
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 group_asym_prefer_cpu（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:583
- **相关内核符号：** debugfs_create_u32

### group_id

- **路径：** /sys/kernel/debug/<子系统>/group_id
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 group_id（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lib/sd.c:456
- **相关内核符号：** debugfs_create_x32

### group_num

- **路径：** /sys/kernel/debug/<子系统>/group_num
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 group_num（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:221
- **相关内核符号：** debugfs_create_u32

### groups_flags

- **路径：** /sys/kernel/debug/<子系统>/groups_flags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 groups_flags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:579
- **相关内核符号：** debugfs_create_file

### gt

- **路径：** /sys/kernel/debug/<子系统>/gt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_debugfs.c:71
- **相关内核符号：** debugfs_create_dir

### guc_state

- **路径：** /sys/kernel/debug/<子系统>/guc_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 guc_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:585
- **相关内核符号：** debugfs_create_file

### guest_mode

- **路径：** /sys/kernel/debug/<子系统>/guest_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 guest_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kvm/debugfs.c:61
- **相关内核符号：** debugfs_create_file

### gup_test

- **路径：** /sys/kernel/debug/<子系统>/gup_test
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gup_test（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/gup_test.c:389
- **相关内核符号：** debugfs_create_file_unsafe

### gvt

- **路径：** /sys/kernel/debug/<子系统>/gvt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 gvt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/gvt/debugfs.c:213
- **相关内核符号：** debugfs_create_dir

### h1_gpio

- **路径：** /sys/kernel/debug/<子系统>/h1_gpio
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 h1_gpio（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/wilco_ec/debugfs.c:255
- **相关内核符号：** debugfs_create_file

### hairpin_num_active

- **路径：** /sys/kernel/debug/<子系统>/hairpin_num_active
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hairpin_num_active（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_tc.c:1089
- **相关内核符号：** debugfs_create_file

### hairpin_table_dump

- **路径：** /sys/kernel/debug/<子系统>/hairpin_table_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hairpin_table_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_tc.c:1091
- **相关内核符号：** debugfs_create_file

### hang_hws

- **路径：** /sys/kernel/debug/<子系统>/hang_hws
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hang_hws（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdkfd/kfd_debugfs.c:114
- **相关内核符号：** debugfs_create_file

### hangcheck_period_ms

- **路径：** /sys/kernel/debug/<子系统>/hangcheck_period_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hangcheck_period_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:375
- **相关内核符号：** debugfs_create_u32

### hardware_error

- **路径：** /sys/kernel/debug/<子系统>/hardware_error
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hardware_error（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:323
- **相关内核符号：** debugfs_create_u8

### hardware_info

- **路径：** /sys/kernel/debug/<子系统>/hardware_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hardware_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:352
- **相关内核符号：** debugfs_create_file

### hardware_platform

- **路径：** /sys/kernel/debug/<子系统>/hardware_platform
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hardware_platform（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:741
- **相关内核符号：** debugfs_create_u32

### hardware_platform_subtype

- **路径：** /sys/kernel/debug/<子系统>/hardware_platform_subtype
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hardware_platform_subtype（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:719
- **相关内核符号：** debugfs_create_u32

### hash_opts

- **路径：** /sys/kernel/debug/<子系统>/hash_opts
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hash_opts（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:461
- **相关内核符号：** debugfs_create_file

### hbqinfo

- **路径：** /sys/kernel/debug/<子系统>/hbqinfo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hbqinfo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6119
- **相关内核符号：** debugfs_create_file

### hci_revision

- **路径：** /sys/kernel/debug/<子系统>/hci_revision
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hci_revision（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:322
- **相关内核符号：** debugfs_create_u16

### hci_version

- **路径：** /sys/kernel/debug/<子系统>/hci_version
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hci_version（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:321
- **相关内核符号：** debugfs_create_u8

### hdmi

- **路径：** /sys/kernel/debug/<子系统>/hdmi
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hdmi（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-dv-timings.c:1257
- **相关内核符号：** debugfs_create_file

### hdmi

- **路径：** /sys/kernel/debug/<子系统>/hdmi
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hdmi（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/hdmi4.c:728
- **相关内核符号：** debugfs_create_file

### hdmi

- **路径：** /sys/kernel/debug/<子系统>/hdmi
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hdmi（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/hdmi5.c:769
- **相关内核符号：** debugfs_create_file

### hdr_drm

- **路径：** /sys/kernel/debug/<子系统>/hdr_drm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hdr_drm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-dv-timings.c:1260
- **相关内核符号：** debugfs_create_file

### hdwqstat

- **路径：** /sys/kernel/debug/<子系统>/hdwqstat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hdwqstat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6317
- **相关内核符号：** debugfs_create_file

### head

- **路径：** /sys/kernel/debug/<子系统>/head
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 head（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:148
- **相关内核符号：** debugfs_create_file

### head

- **路径：** /sys/kernel/debug/<子系统>/head
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 head（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:140
- **相关内核符号：** debugfs_create_u16

### head

- **路径：** /sys/kernel/debug/<子系统>/head
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 head（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:1635
- **相关内核符号：** debugfs_create_u32

### header_data

- **路径：** /sys/kernel/debug/<子系统>/header_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 header_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:555
- **相关内核符号：** debugfs_create_file

### health

- **路径：** /sys/kernel/debug/<子系统>/health
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 health（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/health.c:199
- **相关内核符号：** debugfs_create_dir

### heartbeat

- **路径：** /sys/kernel/debug/<子系统>/heartbeat
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 heartbeat（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_heartbeat_dbgfs.c:203
- **相关内核符号：** debugfs_create_dir

### heartbeat_status

- **路径：** /sys/kernel/debug/<子系统>/heartbeat_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 heartbeat_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pt5161l.c:576
- **相关内核符号：** debugfs_create_file

### hibmcge

- **路径：** /sys/kernel/debug/<子系统>/hibmcge
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hibmcge（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/hisilicon/hibmcge/hbg_debugfs.c:161
- **相关内核符号：** debugfs_create_dir

### hid

- **路径：** /sys/kernel/debug/<子系统>/hid
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hid（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-debug.c:3827
- **相关内核符号：** debugfs_create_dir

### hiperdispatch

- **路径：** /sys/kernel/debug/<子系统>/hiperdispatch
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hiperdispatch（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/hiperdispatch.c:401
- **相关内核符号：** debugfs_create_dir

### hisi_acc

- **路径：** /sys/kernel/debug/<子系统>/hisi_acc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hisi_acc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vfio/pci/hisilicon/hisi_acc_vfio_pci.c:1645
- **相关内核符号：** debugfs_create_dir

### hisi_sas

- **路径：** /sys/kernel/debug/<子系统>/hisi_sas
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hisi_sas（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_main.c:2678
- **相关内核符号：** debugfs_create_dir

### hisi_sec2

- **路径：** /sys/kernel/debug/<子系统>/hisi_sec2
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hisi_sec2（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/sec2/sec_main.c:1526
- **相关内核符号：** debugfs_create_dir

### hisi_zip

- **路径：** /sys/kernel/debug/<子系统>/hisi_zip
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hisi_zip（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/zip/zip_main.c:1630
- **相关内核符号：** debugfs_create_dir

### hits

- **路径：** /sys/kernel/debug/<子系统>/hits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:558
- **相关内核符号：** debugfs_create_file

### hits

- **路径：** /sys/kernel/debug/<子系统>/hits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:602
- **相关内核符号：** debugfs_create_file

### hits

- **路径：** /sys/kernel/debug/<子系统>/hits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:633
- **相关内核符号：** debugfs_create_file

### hns_roce

- **路径：** /sys/kernel/debug/<子系统>/hns_roce
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hns_roce（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hns/hns_roce_debugfs.c:104
- **相关内核符号：** debugfs_create_dir

### host_access_list

- **路径：** /sys/kernel/debug/<子系统>/host_access_list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 host_access_list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/block/dasd.c:1179
- **相关内核符号：** debugfs_create_file

### host_traddr

- **路径：** /sys/kernel/debug/<子系统>/host_traddr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 host_traddr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:179
- **相关内核符号：** debugfs_create_file

### hostnqn

- **路径：** /sys/kernel/debug/<子系统>/hostnqn
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hostnqn（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:173
- **相关内核符号：** debugfs_create_file

### hot_threshold_ms

- **路径：** /sys/kernel/debug/<子系统>/hot_threshold_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hot_threshold_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:524
- **相关内核符号：** debugfs_create_u32

### hpre_dfx

- **路径：** /sys/kernel/debug/<子系统>/hpre_dfx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hpre_dfx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/hpre/hpre_main.c:1146
- **相关内核符号：** debugfs_create_dir

### hpt_order

- **路径：** /sys/kernel/debug/<子系统>/hpt_order
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hpt_order（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/book3s64/hash_utils.c:2437
- **相关内核符号：** debugfs_create_file

### hqds

- **路径：** /sys/kernel/debug/<子系统>/hqds
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hqds（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdkfd/kfd_debugfs.c:110
- **相关内核符号：** debugfs_create_file

### hsa

- **路径：** /sys/kernel/debug/<子系统>/hsa
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hsa（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/char/zcore.c:359
- **相关内核符号：** debugfs_create_file

### hscfgcmd

- **路径：** /sys/kernel/debug/<子系统>/hscfgcmd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hscfgcmd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:167
- **相关内核符号：** debugfs_create_file

### hscmd

- **路径：** /sys/kernel/debug/<子系统>/hscmd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hscmd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:165
- **相关内核符号：** debugfs_create_file

### hsmode

- **路径：** /sys/kernel/debug/<子系统>/hsmode
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hsmode（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:163
- **相关内核符号：** debugfs_create_u8

### hsr

- **路径：** /sys/kernel/debug/<子系统>/hsr
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hsr（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/hsr/hsr_debugfs.c:112
- **相关内核符号：** debugfs_create_dir

### hsstate

- **路径：** /sys/kernel/debug/<子系统>/hsstate
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hsstate（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:175
- **相关内核符号：** debugfs_create_u8

### htab

- **路径：** /sys/kernel/debug/<子系统>/htab
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htab（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kvm/book3s_64_mmu_hv.c:2108
- **相关内核符号：** debugfs_create_file

### hte

- **路径：** /sys/kernel/debug/<子系统>/hte
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hte（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hte/hte.c:99
- **相关内核符号：** debugfs_create_dir

### htmcaps

- **路径：** /sys/kernel/debug/<子系统>/htmcaps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmcaps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:462
- **相关内核符号：** debugfs_create_file

### htmconfigure

- **路径：** /sys/kernel/debug/<子系统>/htmconfigure
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmconfigure（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:434
- **相关内核符号：** debugfs_create_file

### htmdump

- **路径：** /sys/kernel/debug/<子系统>/htmdump
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmdump（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:418
- **相关内核符号：** debugfs_create_dir

### htmflags

- **路径：** /sys/kernel/debug/<子系统>/htmflags
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmflags（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:437
- **相关内核符号：** debugfs_create_file

### htminfo

- **路径：** /sys/kernel/debug/<子系统>/htminfo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htminfo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:461
- **相关内核符号：** debugfs_create_file

### htmsetup

- **路径：** /sys/kernel/debug/<子系统>/htmsetup
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmsetup（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:436
- **相关内核符号：** debugfs_create_file

### htmstart

- **路径：** /sys/kernel/debug/<子系统>/htmstart
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmstart（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:435
- **相关内核符号：** debugfs_create_file

### htmstatus

- **路径：** /sys/kernel/debug/<子系统>/htmstatus
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmstatus（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:460
- **相关内核符号：** debugfs_create_file

### htmtype

- **路径：** /sys/kernel/debug/<子系统>/htmtype
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htmtype（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:427
- **相关内核符号：** debugfs_create_u32

### htt_max_amsdu_ampdu

- **路径：** /sys/kernel/debug/<子系统>/htt_max_amsdu_ampdu
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_max_amsdu_ampdu（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2569
- **相关内核符号：** debugfs_create_file

### htt_peer_stats

- **路径：** /sys/kernel/debug/<子系统>/htt_peer_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_peer_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:864
- **相关内核符号：** debugfs_create_file

### htt_peer_stats_reset

- **路径：** /sys/kernel/debug/<子系统>/htt_peer_stats_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_peer_stats_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:877
- **相关内核符号：** debugfs_create_file

### htt_stats

- **路径：** /sys/kernel/debug/<子系统>/htt_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_htt_stats.c:4901
- **相关内核符号：** debugfs_create_file

### htt_stats

- **路径：** /sys/kernel/debug/<子系统>/htt_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs_htt_stats.c:6176
- **相关内核符号：** debugfs_create_file

### htt_stats_mask

- **路径：** /sys/kernel/debug/<子系统>/htt_stats_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_stats_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2566
- **相关内核符号：** debugfs_create_file

### htt_stats_reset

- **路径：** /sys/kernel/debug/<子系统>/htt_stats_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_stats_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_htt_stats.c:4903
- **相关内核符号：** debugfs_create_file

### htt_stats_reset

- **路径：** /sys/kernel/debug/<子系统>/htt_stats_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_stats_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs_htt_stats.c:6178
- **相关内核符号：** debugfs_create_file

### htt_stats_type

- **路径：** /sys/kernel/debug/<子系统>/htt_stats_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_stats_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_htt_stats.c:4899
- **相关内核符号：** debugfs_create_file

### htt_stats_type

- **路径：** /sys/kernel/debug/<子系统>/htt_stats_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 htt_stats_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs_htt_stats.c:6174
- **相关内核符号：** debugfs_create_file

### hvs_load_tracker

- **路径：** /sys/kernel/debug/<子系统>/hvs_load_tracker
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hvs_load_tracker（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/vc4/vc4_hvs.c:1170
- **相关内核符号：** debugfs_create_bool

### hvwc

- **路径：** /sys/kernel/debug/<子系统>/hvwc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hvwc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/vas-debug.c:136
- **相关内核符号：** debugfs_create_file

### hw_params

- **路径：** /sys/kernel/debug/<子系统>/hw_params
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hw_params（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc2/debugfs.c:784
- **相关内核符号：** debugfs_create_file

### hwpoison

- **路径：** /sys/kernel/debug/<子系统>/hwpoison
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hwpoison（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/hwpoison-inject.c:164
- **相关内核符号：** debugfs_create_dir

### hws_priority_bands

- **路径：** /sys/kernel/debug/<子系统>/hws_priority_bands
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hws_priority_bands（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:505
- **相关内核符号：** debugfs_create_file

### hwsim

- **路径：** /sys/kernel/debug/<子系统>/hwsim
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hwsim（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/virtual/mac80211_hwsim.c:5823
- **相关内核符号：** debugfs_create_dir

### hwstats

- **路径：** /sys/kernel/debug/<子系统>/hwstats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hwstats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/hwstats.c:418
- **相关内核符号：** debugfs_create_dir

### hyperv

- **路径：** /sys/kernel/debug/<子系统>/hyperv
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 hyperv（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hv/hv_debugfs.c:172
- **相关内核符号：** debugfs_create_dir

### i2c

- **路径：** /sys/kernel/debug/<子系统>/i2c
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i2c（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/i2c-core-base.c:2127
- **相关内核符号：** debugfs_create_dir

### i2c_addr

- **路径：** /sys/kernel/debug/<子系统>/i2c_addr
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i2c_addr（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1873
- **相关内核符号：** debugfs_create_u8

### i2c_bus

- **路径：** /sys/kernel/debug/<子系统>/i2c_bus
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i2c_bus（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1868
- **相关内核符号：** debugfs_create_u8

### i2c_data

- **路径：** /sys/kernel/debug/<子系统>/i2c_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i2c_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1888
- **相关内核符号：** debugfs_create_file

### i2c_len

- **路径：** /sys/kernel/debug/<子系统>/i2c_len
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i2c_len（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1883
- **相关内核符号：** debugfs_create_u8

### i2c_reg

- **路径：** /sys/kernel/debug/<子系统>/i2c_reg
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i2c_reg（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1878
- **相关内核符号：** debugfs_create_u8

### i5100_edac

- **路径：** /sys/kernel/debug/<子系统>/i5100_edac
- **类型：** debugfs（dir_at）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i5100_edac（debugfs_create_dir_at）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:1206
- **相关内核符号：** debugfs_create_dir_at

### i915_cdclk_info

- **路径：** /sys/kernel/debug/<子系统>/i915_cdclk_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_cdclk_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_cdclk.c:3633
- **相关内核符号：** debugfs_create_file

### i915_cur_wm_latency

- **路径：** /sys/kernel/debug/<子系统>/i915_cur_wm_latency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_cur_wm_latency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_wm.c:400
- **相关内核符号：** debugfs_create_file

### i915_current_bpc

- **路径：** /sys/kernel/debug/<子系统>/i915_current_bpc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_current_bpc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1382
- **相关内核符号：** debugfs_create_file

### i915_dmc_info

- **路径：** /sys/kernel/debug/<子系统>/i915_dmc_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dmc_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dmc.c:1662
- **相关内核符号：** debugfs_create_file

### i915_dp_force_lane_count

- **路径：** /sys/kernel/debug/<子系统>/i915_dp_force_lane_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dp_force_lane_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dp_link_training.c:2079
- **相关内核符号：** debugfs_create_file

### i915_dp_force_link_rate

- **路径：** /sys/kernel/debug/<子系统>/i915_dp_force_link_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dp_force_link_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dp_link_training.c:2076
- **相关内核符号：** debugfs_create_file

### i915_dp_force_link_retrain

- **路径：** /sys/kernel/debug/<子系统>/i915_dp_force_link_retrain
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dp_force_link_retrain（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dp_link_training.c:2091
- **相关内核符号：** debugfs_create_file

### i915_dp_force_link_training_failure

- **路径：** /sys/kernel/debug/<子系统>/i915_dp_force_link_training_failure
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dp_force_link_training_failure（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dp_link_training.c:2088
- **相关内核符号：** debugfs_create_file

### i915_dp_link_retrain_disabled

- **路径：** /sys/kernel/debug/<子系统>/i915_dp_link_retrain_disabled
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dp_link_retrain_disabled（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dp_link_training.c:2094
- **相关内核符号：** debugfs_create_file

### i915_dp_max_lane_count

- **路径：** /sys/kernel/debug/<子系统>/i915_dp_max_lane_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dp_max_lane_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dp_link_training.c:2085
- **相关内核符号：** debugfs_create_file

### i915_dp_max_link_rate

- **路径：** /sys/kernel/debug/<子系统>/i915_dp_max_link_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dp_max_link_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_dp_link_training.c:2082
- **相关内核符号：** debugfs_create_file

### i915_drrs_ctl

- **路径：** /sys/kernel/debug/<子系统>/i915_drrs_ctl
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_drrs_ctl（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_drrs.c:398
- **相关内核符号：** debugfs_create_file_unsafe

### i915_drrs_status

- **路径：** /sys/kernel/debug/<子系统>/i915_drrs_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_drrs_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_drrs.c:395
- **相关内核符号：** debugfs_create_file

### i915_drrs_type

- **路径：** /sys/kernel/debug/<子系统>/i915_drrs_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_drrs_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_drrs.c:419
- **相关内核符号：** debugfs_create_file

### i915_dsc_bpc

- **路径：** /sys/kernel/debug/<子系统>/i915_dsc_bpc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dsc_bpc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1338
- **相关内核符号：** debugfs_create_file

### i915_dsc_fec_support

- **路径：** /sys/kernel/debug/<子系统>/i915_dsc_fec_support
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dsc_fec_support（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1335
- **相关内核符号：** debugfs_create_file

### i915_dsc_fractional_bpp

- **路径：** /sys/kernel/debug/<子系统>/i915_dsc_fractional_bpp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dsc_fractional_bpp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1344
- **相关内核符号：** debugfs_create_file

### i915_dsc_output_format

- **路径：** /sys/kernel/debug/<子系统>/i915_dsc_output_format
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_dsc_output_format（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1341
- **相关内核符号：** debugfs_create_file

### i915_edp_lobf_debug

- **路径：** /sys/kernel/debug/<子系统>/i915_edp_lobf_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_edp_lobf_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_alpm.c:562
- **相关内核符号：** debugfs_create_file

### i915_edp_lobf_info

- **路径：** /sys/kernel/debug/<子系统>/i915_edp_lobf_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_edp_lobf_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_alpm.c:565
- **相关内核符号：** debugfs_create_file

### i915_edp_psr_debug

- **路径：** /sys/kernel/debug/<子系统>/i915_edp_psr_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_edp_psr_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_psr.c:4288
- **相关内核符号：** debugfs_create_file

### i915_edp_psr_status

- **路径：** /sys/kernel/debug/<子系统>/i915_edp_psr_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_edp_psr_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_psr.c:4291
- **相关内核符号：** debugfs_create_file

### i915_error_state

- **路径：** /sys/kernel/debug/<子系统>/i915_error_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_error_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/i915_gpu_error.c:2552
- **相关内核符号：** debugfs_create_file

### i915_fbc_false_color

- **路径：** /sys/kernel/debug/<子系统>/i915_fbc_false_color
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_fbc_false_color（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_fbc.c:2224
- **相关内核符号：** debugfs_create_file_unsafe

### i915_fbc_status

- **路径：** /sys/kernel/debug/<子系统>/i915_fbc_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_fbc_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_fbc.c:2220
- **相关内核符号：** debugfs_create_file

### i915_fifo_underrun_reset

- **路径：** /sys/kernel/debug/<子系统>/i915_fifo_underrun_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_fifo_underrun_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:825
- **相关内核符号：** debugfs_create_file

### i915_force_hdcp14

- **路径：** /sys/kernel/debug/<子系统>/i915_force_hdcp14
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_force_hdcp14（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_hdcp.c:2887
- **相关内核符号：** debugfs_create_file

### i915_forcewake_user

- **路径：** /sys/kernel/debug/<子系统>/i915_forcewake_user
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_forcewake_user（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/i915_debugfs.c:731
- **相关内核符号：** debugfs_create_file

### i915_gpu_info

- **路径：** /sys/kernel/debug/<子系统>/i915_gpu_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_gpu_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/i915_gpu_error.c:2554
- **相关内核符号：** debugfs_create_file

### i915_hdcp_sink_capability

- **路径：** /sys/kernel/debug/<子系统>/i915_hdcp_sink_capability
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_hdcp_sink_capability（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_hdcp.c:2885
- **相关内核符号：** debugfs_create_file

### i915_hpd_short_storm_ctl

- **路径：** /sys/kernel/debug/<子系统>/i915_hpd_short_storm_ctl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_hpd_short_storm_ctl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_hotplug.c:1339
- **相关内核符号：** debugfs_create_file

### i915_hpd_storm_ctl

- **路径：** /sys/kernel/debug/<子系统>/i915_hpd_storm_ctl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_hpd_storm_ctl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_hotplug.c:1337
- **相关内核符号：** debugfs_create_file

### i915_ignore_long_hpd

- **路径：** /sys/kernel/debug/<子系统>/i915_ignore_long_hpd
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_ignore_long_hpd（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_hotplug.c:1341
- **相关内核符号：** debugfs_create_bool

### i915_ipc_status

- **路径：** /sys/kernel/debug/<子系统>/i915_ipc_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_ipc_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/skl_watermark.c:4043
- **相关内核符号：** debugfs_create_file

### i915_ips_false_color

- **路径：** /sys/kernel/debug/<子系统>/i915_ips_false_color
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_ips_false_color（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/hsw_ips.c:374
- **相关内核符号：** debugfs_create_file

### i915_ips_status

- **路径：** /sys/kernel/debug/<子系统>/i915_ips_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_ips_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/hsw_ips.c:377
- **相关内核符号：** debugfs_create_file

### i915_joiner_force_enable

- **路径：** /sys/kernel/debug/<子系统>/i915_joiner_force_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_joiner_force_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1351
- **相关内核符号：** debugfs_create_file

### i915_lpsp_capability

- **路径：** /sys/kernel/debug/<子系统>/i915_lpsp_capability
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_lpsp_capability（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1360
- **相关内核符号：** debugfs_create_file

### i915_opregion

- **路径：** /sys/kernel/debug/<子系统>/i915_opregion
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_opregion（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_opregion.c:1304
- **相关内核符号：** debugfs_create_file

### i915_panel_timings

- **路径：** /sys/kernel/debug/<子系统>/i915_panel_timings
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_panel_timings（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_pps.c:1836
- **相关内核符号：** debugfs_create_file

### i915_params

- **路径：** /sys/kernel/debug/<子系统>/i915_params
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_params（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/i915_debugfs_params.c:255
- **相关内核符号：** debugfs_create_dir

### i915_pipe

- **路径：** /sys/kernel/debug/<子系统>/i915_pipe
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_pipe（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:1384
- **相关内核符号：** debugfs_create_file

### i915_pri_wm_latency

- **路径：** /sys/kernel/debug/<子系统>/i915_pri_wm_latency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_pri_wm_latency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_wm.c:394
- **相关内核符号：** debugfs_create_file

### i915_psr_sink_status

- **路径：** /sys/kernel/debug/<子系统>/i915_psr_sink_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_psr_sink_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_psr.c:4380
- **相关内核符号：** debugfs_create_file

### i915_psr_status

- **路径：** /sys/kernel/debug/<子系统>/i915_psr_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_psr_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_psr.c:4384
- **相关内核符号：** debugfs_create_file

### i915_sagv_status

- **路径：** /sys/kernel/debug/<子系统>/i915_sagv_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_sagv_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/skl_watermark.c:4047
- **相关内核符号：** debugfs_create_file

### i915_spr_wm_latency

- **路径：** /sys/kernel/debug/<子系统>/i915_spr_wm_latency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_spr_wm_latency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_wm.c:397
- **相关内核符号：** debugfs_create_file

### i915_update_info

- **路径：** /sys/kernel/debug/<子系统>/i915_update_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_update_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_display_debugfs.c:520
- **相关内核符号：** debugfs_create_file

### i915_vbt

- **路径：** /sys/kernel/debug/<子系统>/i915_vbt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 i915_vbt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_bios.c:3778
- **相关内核符号：** debugfs_create_file

### iDiag

- **路径：** /sys/kernel/debug/<子系统>/iDiag
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iDiag（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6336
- **相关内核符号：** debugfs_create_dir

### iaa_crypto

- **路径：** /sys/kernel/debug/<子系统>/iaa_crypto
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iaa_crypto（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/iaa/iaa_crypto_stats.c:254
- **相关内核符号：** debugfs_create_dir

### ib_bytes_decrypted

- **路径：** /sys/kernel/debug/<子系统>/ib_bytes_decrypted
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ib_bytes_decrypted（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:67
- **相关内核符号：** debugfs_create_file

### ib_bytes_validated

- **路径：** /sys/kernel/debug/<子系统>/ib_bytes_validated
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ib_bytes_validated（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:69
- **相关内核符号：** debugfs_create_file

### ib_rq_decrypted

- **路径：** /sys/kernel/debug/<子系统>/ib_rq_decrypted
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ib_rq_decrypted（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:61
- **相关内核符号：** debugfs_create_file

### ibs

- **路径：** /sys/kernel/debug/<子系统>/ibs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ibs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:667
- **相关内核符号：** debugfs_create_dir

### ibs_recv_sleeps

- **路径：** /sys/kernel/debug/<子系统>/ibs_recv_sleeps
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ibs_recv_sleeps（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:679
- **相关内核符号：** debugfs_create_u64

### ibs_recv_wake_acks

- **路径：** /sys/kernel/debug/<子系统>/ibs_recv_wake_acks
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ibs_recv_wake_acks（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:683
- **相关内核符号：** debugfs_create_u64

### ibs_recv_wakes

- **路径：** /sys/kernel/debug/<子系统>/ibs_recv_wakes
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ibs_recv_wakes（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:681
- **相关内核符号：** debugfs_create_u64

### ibs_sent_sleeps

- **路径：** /sys/kernel/debug/<子系统>/ibs_sent_sleeps
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ibs_sent_sleeps（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:673
- **相关内核符号：** debugfs_create_u64

### ibs_sent_wake_acks

- **路径：** /sys/kernel/debug/<子系统>/ibs_sent_wake_acks
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ibs_sent_wake_acks（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:677
- **相关内核符号：** debugfs_create_u64

### ibs_sent_wakes

- **路径：** /sys/kernel/debug/<子系统>/ibs_sent_wakes
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ibs_sent_wakes（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:675
- **相关内核符号：** debugfs_create_u64

### icache

- **路径：** /sys/kernel/debug/<子系统>/icache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 icache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/sh/mm/cache-debugfs.c:103
- **相关内核符号：** debugfs_create_file

### id

- **路径：** /sys/kernel/debug/<子系统>/id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:493
- **相关内核符号：** debugfs_create_file

### id

- **路径：** /sys/kernel/debug/<子系统>/id
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 id（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:242
- **相关内核符号：** debugfs_create_u32

### id

- **路径：** /sys/kernel/debug/<子系统>/id
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 id（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/asus_atk0110.c:797
- **相关内核符号：** debugfs_create_x32

### ideapad

- **路径：** /sys/kernel/debug/<子系统>/ideapad
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ideapad（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/lenovo/ideapad-laptop.c:554
- **相关内核符号：** debugfs_create_dir

### identity

- **路径：** /sys/kernel/debug/<子系统>/identity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 identity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:76
- **相关内核符号：** debugfs_create_file

### identity

- **路径：** /sys/kernel/debug/<子系统>/identity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 identity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:59
- **相关内核符号：** debugfs_create_file

### identity

- **路径：** /sys/kernel/debug/<子系统>/identity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 identity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/pds/debugfs.c:197
- **相关内核符号：** debugfs_create_file

### identity

- **路径：** /sys/kernel/debug/<子系统>/identity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 identity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1200
- **相关内核符号：** debugfs_create_file

### identity_resolving_keys

- **路径：** /sys/kernel/debug/<子系统>/identity_resolving_keys
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 identity_resolving_keys（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1226
- **相关内核符号：** debugfs_create_file

### idle_clamp

- **路径：** /sys/kernel/debug/<子系统>/idle_clamp
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 idle_clamp（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:386
- **相关内核符号：** debugfs_create_bool

### idle_ltr

- **路径：** /sys/kernel/debug/<子系统>/idle_ltr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 idle_ltr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mfd/intel-lpss.c:158
- **相关内核符号：** debugfs_create_x32

### idle_ltr

- **路径：** /sys/kernel/debug/<子系统>/idle_ltr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 idle_ltr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/sdhci-pci-core.c:875
- **相关内核符号：** debugfs_create_x32

### idle_ltr

- **路径：** /sys/kernel/debug/<子系统>/idle_ltr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 idle_ltr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ufs/host/ufshcd-pci.c:298
- **相关内核符号：** debugfs_create_x32

### idle_states

- **路径：** /sys/kernel/debug/<子系统>/idle_states
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 idle_states（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3912
- **相关内核符号：** debugfs_create_file

### idle_timeout

- **路径：** /sys/kernel/debug/<子系统>/idle_timeout
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 idle_timeout（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:661
- **相关内核符号：** debugfs_create_file

### idregs

- **路径：** /sys/kernel/debug/<子系统>/idregs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 idregs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm64/kvm/sys_regs.c:5079
- **相关内核符号：** debugfs_create_file

### ie6xx_wdt

- **路径：** /sys/kernel/debug/<子系统>/ie6xx_wdt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ie6xx_wdt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/watchdog/ie6xx_wdt.c:205
- **相关内核符号：** debugfs_create_file

### ieee80211

- **路径：** /sys/kernel/debug/<子系统>/ieee80211
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ieee80211（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/wireless/core.c:1866
- **相关内核符号：** debugfs_create_dir

### ieee802154

- **路径：** /sys/kernel/debug/<子系统>/ieee802154
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ieee802154（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:238
- **相关内核符号：** debugfs_create_dir

### igen6_test

- **路径：** /sys/kernel/debug/<子系统>/igen6_test
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 igen6_test（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/igen6_edac.c:1164
- **相关内核符号：** debugfs_create_dir

### ignore_extcca

- **路径：** /sys/kernel/debug/<子系统>/ignore_extcca
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ignore_extcca（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1422
- **相关内核符号：** debugfs_create_bool

### iio

- **路径：** /sys/kernel/debug/<子系统>/iio
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iio（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/industrialio-core.c:363
- **相关内核符号：** debugfs_create_dir

### ilr_setting

- **路径：** /sys/kernel/debug/<子系统>/ilr_setting
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ilr_setting（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3552
- **相关内核符号：** debugfs_create_file

### imax

- **路径：** /sys/kernel/debug/<子系统>/imax
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 imax（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:361
- **相关内核符号：** debugfs_create_file

### imc

- **路径：** /sys/kernel/debug/<子系统>/imc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 imc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/opal-imc.c:58
- **相关内核符号：** debugfs_create_dir

### img_stabilization_size_error

- **路径：** /sys/kernel/debug/<子系统>/img_stabilization_size_error
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 img_stabilization_size_error（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:205
- **相关内核符号：** debugfs_create_ulong

### implicit_txbf

- **路径：** /sys/kernel/debug/<子系统>/implicit_txbf
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 implicit_txbf（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1254
- **相关内核符号：** debugfs_create_file

### implicit_txbf

- **路径：** /sys/kernel/debug/<子系统>/implicit_txbf
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 implicit_txbf（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:875
- **相关内核符号：** debugfs_create_file

### imr_state

- **路径：** /sys/kernel/debug/<子系统>/imr_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 imr_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/platform/intel-quark/imr.c:238
- **相关内核符号：** debugfs_create_file

### in

- **路径：** /sys/kernel/debug/<子系统>/in
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:118
- **相关内核符号：** debugfs_create_dir

### in

- **路径：** /sys/kernel/debug/<子系统>/in
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/cmd.c:1603
- **相关内核符号：** debugfs_create_file

### in0_fet_bad_fault_log

- **路径：** /sys/kernel/debug/<子系统>/in0_fet_bad_fault_log
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in0_fet_bad_fault_log（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/ltc4282.c:1681
- **相关内核符号：** debugfs_create_file_unsafe

### in0_fet_short_fault_log

- **路径：** /sys/kernel/debug/<子系统>/in0_fet_short_fault_log
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in0_fet_short_fault_log（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/ltc4282.c:1679
- **相关内核符号：** debugfs_create_file_unsafe

### in1_crit_fault_log

- **路径：** /sys/kernel/debug/<子系统>/in1_crit_fault_log
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in1_crit_fault_log（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/ltc4282.c:1683
- **相关内核符号：** debugfs_create_file_unsafe

### in1_lcrit_fault_log

- **路径：** /sys/kernel/debug/<子系统>/in1_lcrit_fault_log
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in1_lcrit_fault_log（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/ltc4282.c:1685
- **相关内核符号：** debugfs_create_file_unsafe

### in_flight_summary

- **路径：** /sys/kernel/debug/<子系统>/in_flight_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in_flight_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:478
- **相关内核符号：** debugfs_create_file

### in_ifindex

- **路径：** /sys/kernel/debug/<子系统>/in_ifindex
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in_ifindex（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:229
- **相关内核符号：** debugfs_create_u32

### in_voltage_test_mode_available

- **路径：** /sys/kernel/debug/<子系统>/in_voltage_test_mode_available
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 in_voltage_test_mode_available（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/adc/ad9467.c:1181
- **相关内核符号：** debugfs_create_file

### incomplete_address_phase

- **路径：** /sys/kernel/debug/<子系统>/incomplete_address_phase
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 incomplete_address_phase（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-gpio.c:261
- **相关内核符号：** debugfs_create_file_unsafe

### incomplete_write_byte

- **路径：** /sys/kernel/debug/<子系统>/incomplete_write_byte
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 incomplete_write_byte（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-gpio.c:263
- **相关内核符号：** debugfs_create_file_unsafe

### index

- **路径：** /sys/kernel/debug/<子系统>/index
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 index（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/printk/index.c:186
- **相关内核符号：** debugfs_create_dir

### index

- **路径：** /sys/kernel/debug/<子系统>/index
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 index（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:134
- **相关内核符号：** debugfs_create_u32

### index

- **路径：** /sys/kernel/debug/<子系统>/index
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 index（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:159
- **相关内核符号：** debugfs_create_u32

### index

- **路径：** /sys/kernel/debug/<子系统>/index
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 index（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:139
- **相关内核符号：** debugfs_create_u32

### index

- **路径：** /sys/kernel/debug/<子系统>/index
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 index（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:186
- **相关内核符号：** debugfs_create_u32

### inefficient

- **路径：** /sys/kernel/debug/<子系统>/inefficient
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inefficient（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:101
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/vas-debug.c:135
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/ccp/ccp-debugfs.c:299
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/amd/ptdma/ptdma-debugfs.c:113
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/pxp/intel_pxp_debugfs.c:86
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/bnxt_re/debugfs.c:349
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:332
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/qualcomm/qca_debug.c:125
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/vertexcom/mse102x.c:125
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/hw/amd/ntb_hw_amd.c:954
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/hw/intel/ntb_hw_gen1.c:785
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_perf.c:1361
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/watchdog/bcm_kona_wdt.c:147
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/sunrpc/debugfs.c:251
- **相关内核符号：** debugfs_create_file

### info

- **路径：** /sys/kernel/debug/<子系统>/info
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma-buf/sync_debug.c:117
- **相关内核符号：** debugfs_create_file_unsafe

### info2off

- **路径：** /sys/kernel/debug/<子系统>/info2off
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info2off（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:251
- **相关内核符号：** debugfs_create_x64

### info_fmt

- **路径：** /sys/kernel/debug/<子系统>/info_fmt
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 info_fmt（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:620
- **相关内核符号：** debugfs_create_x32

### infoframes

- **路径：** /sys/kernel/debug/<子系统>/infoframes
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 infoframes（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:777
- **相关内核符号：** debugfs_create_dir

### infoframes

- **路径：** /sys/kernel/debug/<子系统>/infoframes
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 infoframes（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-dv-timings.c:1244
- **相关内核符号：** debugfs_create_dir

### infooff

- **路径：** /sys/kernel/debug/<子系统>/infooff
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 infooff（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:247
- **相关内核符号：** debugfs_create_x64

### inform_size_error

- **路径：** /sys/kernel/debug/<子系统>/inform_size_error
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inform_size_error（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:208
- **相关内核符号：** debugfs_create_ulong

### ingress_policer_ctx

- **路径：** /sys/kernel/debug/<子系统>/ingress_policer_ctx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ingress_policer_ctx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2771
- **相关内核符号：** debugfs_create_file

### ingress_policer_rsrc

- **路径：** /sys/kernel/debug/<子系统>/ingress_policer_rsrc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ingress_policer_rsrc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2773
- **相关内核符号：** debugfs_create_file

### init_done

- **路径：** /sys/kernel/debug/<子系统>/init_done
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 init_done（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/codecs/cs35l56.c:958
- **相关内核符号：** debugfs_create_bool

### init_pkru

- **路径：** /sys/kernel/debug/<子系统>/init_pkru
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 init_pkru（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/pkeys.c:180
- **相关内核符号：** debugfs_create_file

### init_temp

- **路径：** /sys/kernel/debug/<子系统>/init_temp
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 init_temp（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/testing/zone.c:177
- **相关内核符号：** debugfs_create_file_unsafe

### inject

- **路径：** /sys/kernel/debug/<子系统>/inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/fail_function.c:327
- **相关内核符号：** debugfs_create_file

### inject_addr

- **路径：** /sys/kernel/debug/<子系统>/inject_addr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_addr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/armada_xp_edac.c:553
- **相关内核符号：** debugfs_create_x32

### inject_ce

- **路径：** /sys/kernel/debug/<子系统>/inject_ce
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_ce（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/versal_edac.c:921
- **相关内核符号：** debugfs_create_file

### inject_ce_bitpos

- **路径：** /sys/kernel/debug/<子系统>/inject_ce_bitpos
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_ce_bitpos（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/zynqmp_edac.c:361
- **相关内核符号：** debugfs_create_file

### inject_channel

- **路径：** /sys/kernel/debug/<子系统>/inject_channel
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_channel（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:956
- **相关内核符号：** debugfs_create_x8

### inject_ctl

- **路径：** /sys/kernel/debug/<子系统>/inject_ctl
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_ctl（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/armada_xp_edac.c:559
- **相关内核符号：** debugfs_create_x8

### inject_ctrl

- **路径：** /sys/kernel/debug/<子系统>/inject_ctrl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_ctrl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/xgene_edac.c:171
- **相关内核符号：** debugfs_create_file

### inject_deviceptr1

- **路径：** /sys/kernel/debug/<子系统>/inject_deviceptr1
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_deviceptr1（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:960
- **相关内核符号：** debugfs_create_x8

### inject_deviceptr2

- **路径：** /sys/kernel/debug/<子系统>/inject_deviceptr2
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_deviceptr2（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:962
- **相关内核符号：** debugfs_create_x8

### inject_eccmask1

- **路径：** /sys/kernel/debug/<子系统>/inject_eccmask1
- **类型：** debugfs（x16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_eccmask1（debugfs_create_x16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:964
- **相关内核符号：** debugfs_create_x16

### inject_eccmask2

- **路径：** /sys/kernel/debug/<子系统>/inject_eccmask2
- **类型：** debugfs（x16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_eccmask2（debugfs_create_x16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:966
- **相关内核符号：** debugfs_create_x16

### inject_enable

- **路径：** /sys/kernel/debug/<子系统>/inject_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:968
- **相关内核符号：** debugfs_create_file

### inject_error

- **路径：** /sys/kernel/debug/<子系统>/inject_error
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_error（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_heartbeat_dbgfs.c:216
- **相关内核符号：** debugfs_create_file

### inject_error

- **路径：** /sys/kernel/debug/<子系统>/inject_error
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_error（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:145
- **相关内核符号：** debugfs_create_u32

### inject_fault

- **路径：** /sys/kernel/debug/<子系统>/inject_fault
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_fault（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/xilinx_tmr_inject.c:79
- **相关内核符号：** debugfs_create_file

### inject_fault_count

- **路径：** /sys/kernel/debug/<子系统>/inject_fault_count
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_fault_count（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/zynqmp_edac.c:357
- **相关内核符号：** debugfs_create_x32

### inject_hlinesel

- **路径：** /sys/kernel/debug/<子系统>/inject_hlinesel
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_hlinesel（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/i5100_edac.c:958
- **相关内核符号：** debugfs_create_x8

### inject_mask

- **路径：** /sys/kernel/debug/<子系统>/inject_mask
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_mask（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/armada_xp_edac.c:556
- **相关内核符号：** debugfs_create_x32

### inject_panic

- **路径：** /sys/kernel/debug/<子系统>/inject_panic
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_panic（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-gpio.c:266
- **相关内核符号：** debugfs_create_file_unsafe

### inject_poison

- **路径：** /sys/kernel/debug/<子系统>/inject_poison
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_poison（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/core/region.c:3823
- **相关内核符号：** debugfs_create_file

### inject_poison

- **路径：** /sys/kernel/debug/<子系统>/inject_poison
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_poison（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/mem.c:134
- **相关内核符号：** debugfs_create_file

### inject_ue

- **路径：** /sys/kernel/debug/<子系统>/inject_ue
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_ue（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/versal_edac.c:927
- **相关内核符号：** debugfs_create_file

### inject_ue_bitpos

- **路径：** /sys/kernel/debug/<子系统>/inject_ue_bitpos
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inject_ue_bitpos（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/zynqmp_edac.c:359
- **相关内核符号：** debugfs_create_file

### injectable

- **路径：** /sys/kernel/debug/<子系统>/injectable
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 injectable（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/fail_function.c:325
- **相关内核符号：** debugfs_create_symlink

### input

- **路径：** /sys/kernel/debug/<子系统>/input
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 input（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/moxtet.c:562
- **相关内核符号：** debugfs_create_file_unsafe

### input_history

- **路径：** /sys/kernel/debug/<子系统>/input_history
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 input_history（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/ibm-cffps.c:566
- **相关内核符号：** debugfs_create_file

### input_status

- **路径：** /sys/kernel/debug/<子系统>/input_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 input_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:226
- **相关内核符号：** debugfs_create_file

### inquiry_cache

- **路径：** /sys/kernel/debug/<子系统>/inquiry_cache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 inquiry_cache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:631
- **相关内核符号：** debugfs_create_file

### instance_name

- **路径：** /sys/kernel/debug/<子系统>/instance_name
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 instance_name（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2989
- **相关内核符号：** debugfs_create_str

### instructions

- **路径：** /sys/kernel/debug/<子系统>/instructions
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 instructions（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/math-emu/me-debugfs.c:224
- **相关内核符号：** debugfs_create_dir

### intc_irq_xlate

- **路径：** /sys/kernel/debug/<子系统>/intc_irq_xlate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intc_irq_xlate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/sh/intc/virq-debugfs.c:49
- **相关内核符号：** debugfs_create_file

### intel

- **路径：** /sys/kernel/debug/<子系统>/intel
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intel（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:753
- **相关内核符号：** debugfs_create_dir

### intel_force_link_bpp

- **路径：** /sys/kernel/debug/<子系统>/intel_force_link_bpp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intel_force_link_bpp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/display/intel_link_bw.c:494
- **相关内核符号：** debugfs_create_file

### intel_lpss

- **路径：** /sys/kernel/debug/<子系统>/intel_lpss
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intel_lpss（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mfd/intel-lpss.c:541
- **相关内核符号：** debugfs_create_dir

### intel_pmc_mux

- **路径：** /sys/kernel/debug/<子系统>/intel_pmc_mux
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intel_pmc_mux（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/mux/intel_pmc_mux.c:836
- **相关内核符号：** debugfs_create_dir

### intel_powerclamp

- **路径：** /sys/kernel/debug/<子系统>/intel_powerclamp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intel_powerclamp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/intel_powerclamp.c:756
- **相关内核符号：** debugfs_create_dir

### intel_th

- **路径：** /sys/kernel/debug/<子系统>/intel_th
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intel_th（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwtracing/intel_th/debug.c:19
- **相关内核符号：** debugfs_create_dir

### interconnect

- **路径：** /sys/kernel/debug/<子系统>/interconnect
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 interconnect（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/core.c:1241
- **相关内核符号：** debugfs_create_dir

### interconnect_graph

- **路径：** /sys/kernel/debug/<子系统>/interconnect_graph
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 interconnect_graph（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/core.c:1244
- **相关内核符号：** debugfs_create_file

### interconnect_summary

- **路径：** /sys/kernel/debug/<子系统>/interconnect_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 interconnect_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/core.c:1242
- **相关内核符号：** debugfs_create_file

### internal_gain

- **路径：** /sys/kernel/debug/<子系统>/internal_gain
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 internal_gain（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:346
- **相关内核符号：** debugfs_create_file

### internal_lbasize

- **路径：** /sys/kernel/debug/<子系统>/internal_lbasize
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 internal_lbasize（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:238
- **相关内核符号：** debugfs_create_u32

### internal_nlba

- **路径：** /sys/kernel/debug/<子系统>/internal_nlba
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 internal_nlba（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:237
- **相关内核符号：** debugfs_create_x32

### interrupts

- **路径：** /sys/kernel/debug/<子系统>/interrupts
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 interrupts（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/sysdev/xive/common.c:1846
- **相关内核符号：** debugfs_create_file

### interval

- **路径：** /sys/kernel/debug/<子系统>/interval
- **类型：** debugfs（ul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 interval（debugfs_create_ul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/fault-inject.c:245
- **相关内核符号：** debugfs_create_ul

### intr

- **路径：** /sys/kernel/debug/<子系统>/intr
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intr（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:155
- **相关内核符号：** debugfs_create_dir

### intr

- **路径：** /sys/kernel/debug/<子系统>/intr
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intr（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:184
- **相关内核符号：** debugfs_create_dir

### intr_ctrl

- **路径：** /sys/kernel/debug/<子系统>/intr_ctrl
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intr_ctrl（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:171
- **相关内核符号：** debugfs_create_regset32

### intr_ctrl

- **路径：** /sys/kernel/debug/<子系统>/intr_ctrl
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 intr_ctrl（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:201
- **相关内核符号：** debugfs_create_regset32

### invalidation_queue

- **路径：** /sys/kernel/debug/<子系统>/invalidation_queue
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 invalidation_queue（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:759
- **相关内核符号：** debugfs_create_file

### io

- **路径：** /sys/kernel/debug/<子系统>/io
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/ec_sys.c:128
- **相关内核符号：** debugfs_create_file

### io_cache_read

- **路径：** /sys/kernel/debug/<子系统>/io_cache_read
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io_cache_read（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/nfsd/debugfs.c:135
- **相关内核符号：** debugfs_create_file

### io_cache_write

- **路径：** /sys/kernel/debug/<子系统>/io_cache_write
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io_cache_write（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/nfsd/debugfs.c:138
- **相关内核符号：** debugfs_create_file

### io_oc_response

- **路径：** /sys/kernel/debug/<子系统>/io_oc_response
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io_oc_response（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:367
- **相关内核符号：** debugfs_create_file

### io_tlb_nslabs

- **路径：** /sys/kernel/debug/<子系统>/io_tlb_nslabs
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io_tlb_nslabs（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/swiotlb.c:1738
- **相关内核符号：** debugfs_create_ulong

### io_tlb_transient_nslabs

- **路径：** /sys/kernel/debug/<子系统>/io_tlb_transient_nslabs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io_tlb_transient_nslabs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/swiotlb.c:1744
- **相关内核符号：** debugfs_create_file

### io_tlb_used

- **路径：** /sys/kernel/debug/<子系统>/io_tlb_used
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io_tlb_used（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/swiotlb.c:1739
- **相关内核符号：** debugfs_create_file

### io_tlb_used_hiwater

- **路径：** /sys/kernel/debug/<子系统>/io_tlb_used_hiwater
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 io_tlb_used_hiwater（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/swiotlb.c:1741
- **相关内核符号：** debugfs_create_file

### ioctl_test

- **路径：** /sys/kernel/debug/<子系统>/ioctl_test
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ioctl_test（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/drivers/pcmtest.c:720
- **相关内核符号：** debugfs_create_u8

### ioktime

- **路径：** /sys/kernel/debug/<子系统>/ioktime
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ioktime（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6314
- **相关内核符号：** debugfs_create_file

### iom_status

- **路径：** /sys/kernel/debug/<子系统>/iom_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iom_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/mux/intel_pmc_mux.c:726
- **相关内核符号：** debugfs_create_file

### iommu

- **路径：** /sys/kernel/debug/<子系统>/iommu
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iommu（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/iommu-debugfs.c:34
- **相关内核符号：** debugfs_create_dir

### iommu_regset

- **路径：** /sys/kernel/debug/<子系统>/iommu_regset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iommu_regset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:755
- **相关内核符号：** debugfs_create_file

### ios

- **路径：** /sys/kernel/debug/<子系统>/ios
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ios（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:354
- **相关内核符号：** debugfs_create_file

### iosf_sb

- **路径：** /sys/kernel/debug/<子系统>/iosf_sb
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iosf_sb（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/platform/intel/iosf_mbi.c:475
- **相关内核符号：** debugfs_create_dir

### ioss_info

- **路径：** /sys/kernel/debug/<子系统>/ioss_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ioss_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/telemetry/debugfs.c:935
- **相关内核符号：** debugfs_create_file

### ioss_trace_verbosity

- **路径：** /sys/kernel/debug/<子系统>/ioss_trace_verbosity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ioss_trace_verbosity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/telemetry/debugfs.c:943
- **相关内核符号：** debugfs_create_file

### iost

- **路径：** /sys/kernel/debug/<子系统>/iost
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iost（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3958
- **相关内核符号：** debugfs_create_file

### iost_cache

- **路径：** /sys/kernel/debug/<子系统>/iost_cache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iost_cache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3962
- **相关内核符号：** debugfs_create_file

### ip_dst

- **路径：** /sys/kernel/debug/<子系统>/ip_dst
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ip_dst（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:246
- **相关内核符号：** debugfs_create_file

### ip_src

- **路径：** /sys/kernel/debug/<子系统>/ip_src
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ip_src（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:244
- **相关内核符号：** debugfs_create_file

### ipa_range

- **路径：** /sys/kernel/debug/<子系统>/ipa_range
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipa_range（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm64/kvm/ptdump.c:264
- **相关内核符号：** debugfs_create_file

### ipc_msg_inject

- **路径：** /sys/kernel/debug/<子系统>/ipc_msg_inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipc_msg_inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/sof-client-ipc-msg-injector.c:293
- **相关内核符号：** debugfs_create_file

### ipc_type

- **路径：** /sys/kernel/debug/<子系统>/ipc_type
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipc_type（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:355
- **相关内核符号：** debugfs_create_u32

### ipis

- **路径：** /sys/kernel/debug/<子系统>/ipis
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipis（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/sysdev/xive/common.c:1844
- **相关内核符号：** debugfs_create_file

### ipo_dst

- **路径：** /sys/kernel/debug/<子系统>/ipo_dst
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipo_dst（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:250
- **相关内核符号：** debugfs_create_file

### ipo_src

- **路径：** /sys/kernel/debug/<子系统>/ipo_src
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipo_src（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:248
- **相关内核符号：** debugfs_create_file

### ipoib

- **路径：** /sys/kernel/debug/<子系统>/ipoib
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipoib（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/ulp/ipoib/ipoib_fs.c:245
- **相关内核符号：** debugfs_create_dir

### ips

- **路径：** /sys/kernel/debug/<子系统>/ips
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ips（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel_ips.c:1263
- **相关内核符号：** debugfs_create_dir

### ipsec

- **路径：** /sys/kernel/debug/<子系统>/ipsec
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ipsec（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ipsec.c:282
- **相关内核符号：** debugfs_create_file

### ir_translation_struct

- **路径：** /sys/kernel/debug/<子系统>/ir_translation_struct
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ir_translation_struct（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/intel/debugfs.c:762
- **相关内核符号：** debugfs_create_file

### iram

- **路径：** /sys/kernel/debug/<子系统>/iram
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iram（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/chips-media/coda/coda-common.c:3268
- **相关内核符号：** debugfs_create_blob

### irq

- **路径：** /sys/kernel/debug/<子系统>/irq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 irq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/irq/debugfs.c:243
- **相关内核符号：** debugfs_create_dir

### irq_delay

- **路径：** /sys/kernel/debug/<子系统>/irq_delay
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 irq_delay（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:210
- **相关内核符号：** debugfs_create_ulong

### irq_stat

- **路径：** /sys/kernel/debug/<子系统>/irq_stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 irq_stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/fhci-dbg.c:89
- **相关内核符号：** debugfs_create_file

### irqs

- **路径：** /sys/kernel/debug/<子系统>/irqs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 irqs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/irq/debugfs.c:247
- **相关内核符号：** debugfs_create_dir

### irqtbl

- **路径：** /sys/kernel/debug/<子系统>/irqtbl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 irqtbl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/amd/debugfs.c:387
- **相关内核符号：** debugfs_create_file

### is_atomic

- **路径：** /sys/kernel/debug/<子系统>/is_atomic
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 is_atomic（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2997
- **相关内核符号：** debugfs_create_bool

### iso

- **路径：** /sys/kernel/debug/<子系统>/iso
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iso（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/iso.c:2627
- **相关内核符号：** debugfs_create_file

### isp

- **路径：** /sys/kernel/debug/<子系统>/isp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 isp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:233
- **相关内核符号：** debugfs_create_file

### isp1362

- **路径：** /sys/kernel/debug/<子系统>/isp1362
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 isp1362（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/isp1362-hcd.c:2167
- **相关内核符号：** debugfs_create_file

### it_indirect_levels

- **路径：** /sys/kernel/debug/<子系统>/it_indirect_levels
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 it_indirect_levels（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/iommu.c:66
- **相关内核符号：** debugfs_create_ulong

### it_level_size

- **路径：** /sys/kernel/debug/<子系统>/it_level_size
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 it_level_size（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/iommu.c:67
- **相关内核符号：** debugfs_create_ulong

### it_page_shift

- **路径：** /sys/kernel/debug/<子系统>/it_page_shift
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 it_page_shift（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/iommu.c:63
- **相关内核符号：** debugfs_create_ulong

### it_reserved_end

- **路径：** /sys/kernel/debug/<子系统>/it_reserved_end
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 it_reserved_end（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/iommu.c:65
- **相关内核符号：** debugfs_create_ulong

### it_reserved_start

- **路径：** /sys/kernel/debug/<子系统>/it_reserved_start
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 it_reserved_start（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/iommu.c:64
- **相关内核符号：** debugfs_create_ulong

### it_size

- **路径：** /sys/kernel/debug/<子系统>/it_size
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 it_size（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/iommu.c:62
- **相关内核符号：** debugfs_create_ulong

### itct

- **路径：** /sys/kernel/debug/<子系统>/itct
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 itct（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3966
- **相关内核符号：** debugfs_create_file

### itct_cache

- **路径：** /sys/kernel/debug/<子系统>/itct_cache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 itct_cache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3970
- **相关内核符号：** debugfs_create_file

### itlb

- **路径：** /sys/kernel/debug/<子系统>/itlb
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 itlb（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/sh/mm/tlb-debugfs.c:152
- **相关内核符号：** debugfs_create_file

### iudma

- **路径：** /sys/kernel/debug/<子系统>/iudma
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iudma（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/bcm63xx_udc.c:2245
- **相关内核符号：** debugfs_create_file

### iwlmld

- **路径：** /sys/kernel/debug/<子系统>/iwlmld
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iwlmld（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mld/debugfs.c:944
- **相关内核符号：** debugfs_create_dir

### iwlmld

- **路径：** /sys/kernel/debug/<子系统>/iwlmld
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iwlmld（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mld/debugfs.c:1005
- **相关内核符号：** debugfs_create_dir

### iwlmvm

- **路径：** /sys/kernel/debug/<子系统>/iwlmvm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iwlmvm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs-vif.c:804
- **相关内核符号：** debugfs_create_dir

### iwlmvm

- **路径：** /sys/kernel/debug/<子系统>/iwlmvm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iwlmvm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs-vif.c:902
- **相关内核符号：** debugfs_create_dir

### iwlwifi

- **路径：** /sys/kernel/debug/<子系统>/iwlwifi
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iwlwifi（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/debugfs.c:2381
- **相关内核符号：** debugfs_create_symlink

### iwlwifi

- **路径：** /sys/kernel/debug/<子系统>/iwlwifi
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iwlwifi（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mld/debugfs.c:564
- **相关内核符号：** debugfs_create_symlink

### iwlwifi

- **路径：** /sys/kernel/debug/<子系统>/iwlwifi
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 iwlwifi（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2197
- **相关内核符号：** debugfs_create_symlink

### jackin_inject

- **路径：** /sys/kernel/debug/<子系统>/jackin_inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 jackin_inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/core/jack.c:371
- **相关内核符号：** debugfs_create_file

### jent_raw_hires

- **路径：** /sys/kernel/debug/<子系统>/jent_raw_hires
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 jent_raw_hires（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** crypto/jitterentropy-testing.c:285
- **相关内核符号：** debugfs_create_file_unsafe

### jobtimer

- **路径：** /sys/kernel/debug/<子系统>/jobtimer
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 jobtimer（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:365
- **相关内核符号：** debugfs_create_file

### kato

- **路径：** /sys/kernel/debug/<子系统>/kato
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kato（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:175
- **相关内核符号：** debugfs_create_file

### kcov

- **路径：** /sys/kernel/debug/<子系统>/kcov
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kcov（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kcov.c:1123
- **相关内核符号：** debugfs_create_file_unsafe

### kcsan

- **路径：** /sys/kernel/debug/<子系统>/kcsan
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kcsan（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kcsan/debugfs.c:268
- **相关内核符号：** debugfs_create_file

### kctl_id

- **路径：** /sys/kernel/debug/<子系统>/kctl_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kctl_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/core/jack.c:374
- **相关内核符号：** debugfs_create_file

### keepalive

- **路径：** /sys/kernel/debug/<子系统>/keepalive
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 keepalive（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1840
- **相关内核符号：** debugfs_create_file

### kek

- **路径：** /sys/kernel/debug/<子系统>/kek
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kek（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:86
- **相关内核符号：** debugfs_create_blob

### kernel

- **路径：** /sys/kernel/debug/<子系统>/kernel
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kernel（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/debug_pagetables.c:53
- **相关内核符号：** debugfs_create_file

### kernel_hash_pagetable

- **路径：** /sys/kernel/debug/<子系统>/kernel_hash_pagetable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kernel_hash_pagetable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/ptdump/hashpagetable.c:544
- **相关内核符号：** debugfs_create_file

### kernel_ipc_msg_inject

- **路径：** /sys/kernel/debug/<子系统>/kernel_ipc_msg_inject
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kernel_ipc_msg_inject（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/sof-client-ipc-kernel-injector.c:113
- **相关内核符号：** debugfs_create_file

### kernel_page_tables

- **路径：** /sys/kernel/debug/<子系统>/kernel_page_tables
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kernel_page_tables（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/ptdump/ptdump.c:420
- **相关内核符号：** debugfs_create_file

### kernel_page_tables

- **路径：** /sys/kernel/debug/<子系统>/kernel_page_tables
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kernel_page_tables（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/riscv/mm/ptdump.c:455
- **相关内核符号：** debugfs_create_file

### kernel_page_tables

- **路径：** /sys/kernel/debug/<子系统>/kernel_page_tables
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kernel_page_tables（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/mm/dump_pagetables.c:357
- **相关内核符号：** debugfs_create_file

### keys

- **路径：** /sys/kernel/debug/<子系统>/keys
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 keys（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs.c:677
- **相关内核符号：** debugfs_create_dir

### kfd

- **路径：** /sys/kernel/debug/<子系统>/kfd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kfd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdkfd/kfd_debugfs.c:104
- **相关内核符号：** debugfs_create_dir

### kfence

- **路径：** /sys/kernel/debug/<子系统>/kfence
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kfence（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/kfence/core.c:801
- **相关内核符号：** debugfs_create_dir

### kho

- **路径：** /sys/kernel/debug/<子系统>/kho
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kho（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:212
- **相关内核符号：** debugfs_create_dir

### kill_timeout

- **路径：** /sys/kernel/debug/<子系统>/kill_timeout
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kill_timeout（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:336
- **相关内核符号：** debugfs_create_u32

### kmemleak

- **路径：** /sys/kernel/debug/<子系统>/kmemleak
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kmemleak（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/kmemleak.c:2324
- **相关内核符号：** debugfs_create_file

### kms

- **路径：** /sys/kernel/debug/<子系统>/kms
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kms（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:221
- **相关内核符号：** debugfs_create_file

### knav_dma

- **路径：** /sys/kernel/debug/<子系统>/knav_dma
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 knav_dma（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/knav_dma.c:750
- **相关内核符号：** debugfs_create_file

### komeda

- **路径：** /sys/kernel/debug/<子系统>/komeda
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 komeda（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/arm/display/komeda/komeda_dev.c:49
- **相关内核符号：** debugfs_create_dir

### kprobes

- **路径：** /sys/kernel/debug/<子系统>/kprobes
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kprobes（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kprobes.c:3005
- **相关内核符号：** debugfs_create_dir

### kvm

- **路径：** /sys/kernel/debug/<子系统>/kvm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 kvm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** virt/kvm/kvm_main.c:6361
- **相关内核符号：** debugfs_create_dir

### l1_inject_ctrl

- **路径：** /sys/kernel/debug/<子系统>/l1_inject_ctrl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 l1_inject_ctrl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/xgene_edac.c:876
- **相关内核符号：** debugfs_create_file

### l2_inject_ctrl

- **路径：** /sys/kernel/debug/<子系统>/l2_inject_ctrl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 l2_inject_ctrl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/xgene_edac.c:878
- **相关内核符号：** debugfs_create_file

### l2cache

- **路径：** /sys/kernel/debug/<子系统>/l2cache
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 l2cache（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/mm/sc-debugfs.c:56
- **相关内核符号：** debugfs_create_dir

### l2cap

- **路径：** /sys/kernel/debug/<子系统>/l2cap
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 l2cap（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/l2cap_core.c:7910
- **相关内核符号：** debugfs_create_file

### l2tp

- **路径：** /sys/kernel/debug/<子系统>/l2tp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 l2tp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/l2tp/l2tp_debugfs.c:327
- **相关内核符号：** debugfs_create_dir

### l3

- **路径：** /sys/kernel/debug/<子系统>/l3
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 l3（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/hwstats.c:424
- **相关内核符号：** debugfs_create_dir

### l3_inject_ctrl

- **路径：** /sys/kernel/debug/<子系统>/l3_inject_ctrl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 l3_inject_ctrl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/xgene_edac.c:1180
- **相关内核符号：** debugfs_create_file

### lag

- **路径：** /sys/kernel/debug/<子系统>/lag
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lag（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lag/debugfs.c:168
- **相关内核符号：** debugfs_create_dir

### lan966x

- **路径：** /sys/kernel/debug/<子系统>/lan966x
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lan966x（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microchip/lan966x/lan966x_main.c:1188
- **相关内核符号：** debugfs_create_dir

### lane_select

- **路径：** /sys/kernel/debug/<子系统>/lane_select
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lane_select（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/dwc/pcie-designware-debugfs.c:628
- **相关内核符号：** debugfs_create_file

### lanes

- **路径：** /sys/kernel/debug/<子系统>/lanes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lanes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1728
- **相关内核符号：** debugfs_create_file

### lanes

- **路径：** /sys/kernel/debug/<子系统>/lanes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lanes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/dma_test.c:626
- **相关内核符号：** debugfs_create_file

### lapic_timer_advance_ns

- **路径：** /sys/kernel/debug/<子系统>/lapic_timer_advance_ns
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lapic_timer_advance_ns（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kvm/debugfs.c:67
- **相关内核符号：** debugfs_create_file

### last_error

- **路径：** /sys/kernel/debug/<子系统>/last_error
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_error（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:54
- **相关内核符号：** debugfs_create_u32

### last_error_pid

- **路径：** /sys/kernel/debug/<子系统>/last_error_pid
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_error_pid（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:56
- **相关内核符号：** debugfs_create_u32

### last_failed_errno

- **路径：** /sys/kernel/debug/<子系统>/last_failed_errno
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_failed_errno（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:249
- **相关内核符号：** debugfs_create_u32

### last_failed_mbox_status

- **路径：** /sys/kernel/debug/<子系统>/last_failed_mbox_status
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_failed_mbox_status（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:251
- **相关内核符号：** debugfs_create_u8

### last_failed_syndrome

- **路径：** /sys/kernel/debug/<子系统>/last_failed_syndrome
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_failed_syndrome（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:253
- **相关内核符号：** debugfs_create_x32

### last_netdetect_scans

- **路径：** /sys/kernel/debug/<子系统>/last_netdetect_scans
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_netdetect_scans（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2164
- **相关内核符号：** debugfs_create_u32

### last_resume_result

- **路径：** /sys/kernel/debug/<子系统>/last_resume_result
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_resume_result（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/cros_ec_debugfs.c:506
- **相关内核符号：** debugfs_create_x32

### last_rx_msg

- **路径：** /sys/kernel/debug/<子系统>/last_rx_msg
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_rx_msg（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/caif/caif_serial.c:101
- **相关内核符号：** debugfs_create_blob

### last_tx_msg

- **路径：** /sys/kernel/debug/<子系统>/last_tx_msg
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 last_tx_msg（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/caif/caif_serial.c:98
- **相关内核符号：** debugfs_create_blob

### latency

- **路径：** /sys/kernel/debug/<子系统>/latency
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 latency（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:465
- **相关内核符号：** debugfs_create_file

### latency_max

- **路径：** /sys/kernel/debug/<子系统>/latency_max
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 latency_max（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:244
- **相关内核符号：** debugfs_create_u64

### latency_warn_ms

- **路径：** /sys/kernel/debug/<子系统>/latency_warn_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 latency_warn_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:506
- **相关内核符号：** debugfs_create_u32

### latency_warn_once

- **路径：** /sys/kernel/debug/<子系统>/latency_warn_once
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 latency_warn_once（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:507
- **相关内核符号：** debugfs_create_u32

### latest_dump

- **路径：** /sys/kernel/debug/<子系统>/latest_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 latest_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4901
- **相关内核符号：** debugfs_create_file

### lbs_wireless

- **路径：** /sys/kernel/debug/<子系统>/lbs_wireless
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lbs_wireless（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/marvell/libertas/debugfs.c:695
- **相关内核符号：** debugfs_create_dir

### led0

- **路径：** /sys/kernel/debug/<子系统>/led0
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 led0（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1894
- **相关内核符号：** debugfs_create_file

### led1

- **路径：** /sys/kernel/debug/<子系统>/led1
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 led1（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1900
- **相关内核符号：** debugfs_create_file

### led2

- **路径：** /sys/kernel/debug/<子系统>/led2
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 led2（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1906
- **相关内核符号：** debugfs_create_file

### led_pin

- **路径：** /sys/kernel/debug/<子系统>/led_pin
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 led_pin（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/debugfs.c:113
- **相关内核符号：** debugfs_create_u8

### level

- **路径：** /sys/kernel/debug/<子系统>/level
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 level（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:159
- **相关内核符号：** debugfs_create_u32

### level

- **路径：** /sys/kernel/debug/<子系统>/level
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 level（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:580
- **相关内核符号：** debugfs_create_u32

### limit

- **路径：** /sys/kernel/debug/<子系统>/limit
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 limit（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/mr.c:843
- **相关内核符号：** debugfs_create_file

### link

- **路径：** /sys/kernel/debug/<子系统>/link
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1495
- **相关内核符号：** debugfs_create_file

### link

- **路径：** /sys/kernel/debug/<子系统>/link
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1557
- **相关内核符号：** debugfs_create_file

### link_down_count

- **路径：** /sys/kernel/debug/<子系统>/link_down_count
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_down_count（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:214
- **相关内核符号：** debugfs_create_u16

### link_event

- **路径：** /sys/kernel/debug/<子系统>/link_event
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_event（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1561
- **相关内核符号：** debugfs_create_file

### link_keys

- **路径：** /sys/kernel/debug/<子系统>/link_keys
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_keys（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:633
- **相关内核符号：** debugfs_create_file

### link_rate

- **路径：** /sys/kernel/debug/<子系统>/link_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4826
- **相关内核符号：** debugfs_create_file

### link_speed

- **路径：** /sys/kernel/debug/<子系统>/link_speed
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_speed（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:212
- **相关内核符号：** debugfs_create_u32

### link_stack_flush

- **路径：** /sys/kernel/debug/<子系统>/link_stack_flush
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_stack_flush（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:772
- **相关内核符号：** debugfs_create_file_unsafe

### link_state

- **路径：** /sys/kernel/debug/<子系统>/link_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc3/debugfs.c:1030
- **相关内核符号：** debugfs_create_file

### link_stats

- **路径：** /sys/kernel/debug/<子系统>/link_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1020
- **相关内核符号：** debugfs_create_file

### link_status

- **路径：** /sys/kernel/debug/<子系统>/link_status
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 link_status（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:210
- **相关内核符号：** debugfs_create_u16

### list

- **路径：** /sys/kernel/debug/<子系统>/list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kprobes.c:3007
- **相关内核符号：** debugfs_create_file

### list

- **路径：** /sys/kernel/debug/<子系统>/list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/error-inject.c:221
- **相关内核符号：** debugfs_create_file

### listen_interval

- **路径：** /sys/kernel/debug/<子系统>/listen_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 listen_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1855
- **相关内核符号：** debugfs_create_file

### lmtst_map_table

- **路径：** /sys/kernel/debug/<子系统>/lmtst_map_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lmtst_map_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3967
- **相关内核符号：** debugfs_create_file

### loaded

- **路径：** /sys/kernel/debug/<子系统>/loaded
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 loaded（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:245
- **相关内核符号：** debugfs_create_bool

### local_addrs

- **路径：** /sys/kernel/debug/<子系统>/local_addrs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 local_addrs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/net/qeth_core_main.c:1653
- **相关内核符号：** debugfs_create_file

### location

- **路径：** /sys/kernel/debug/<子系统>/location
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 location（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/npcm_edac.c:297
- **相关内核符号：** debugfs_create_x8

### lock

- **路径：** /sys/kernel/debug/<子系统>/lock
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lock（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/tegra/clk-dfll.c:1375
- **相关内核符号：** debugfs_create_file_unsafe

### locking_filter

- **路径：** /sys/kernel/debug/<子系统>/locking_filter
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 locking_filter（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/dlmglue.c:3310
- **相关内核符号：** debugfs_create_u32

### locking_state

- **路径：** /sys/kernel/debug/<子系统>/locking_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 locking_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/dlmglue.c:3307
- **相关内核符号：** debugfs_create_file

### lockstat

- **路径：** /sys/kernel/debug/<子系统>/lockstat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lockstat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6124
- **相关内核符号：** debugfs_create_file

### log

- **路径：** /sys/kernel/debug/<子系统>/log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/tcpm/fusb302.c:219
- **相关内核符号：** debugfs_create_file

### log

- **路径：** /sys/kernel/debug/<子系统>/log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/tcpm/tcpm.c:873
- **相关内核符号：** debugfs_create_file

### log_index_0

- **路径：** /sys/kernel/debug/<子系统>/log_index_0
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 log_index_0（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:253
- **相关内核符号：** debugfs_create_u32

### log_index_1

- **路径：** /sys/kernel/debug/<子系统>/log_index_1
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 log_index_1（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:254
- **相关内核符号：** debugfs_create_u32

### log_size

- **路径：** /sys/kernel/debug/<子系统>/log_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 log_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/libie/fwlog.c:893
- **相关内核符号：** debugfs_create_file

### logoff

- **路径：** /sys/kernel/debug/<子系统>/logoff
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 logoff（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:250
- **相关内核符号：** debugfs_create_x64

### logs_priorities_mask

- **路径：** /sys/kernel/debug/<子系统>/logs_priorities_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 logs_priorities_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/ipc4-mtrace.c:397
- **相关内核符号：** debugfs_create_file

### long_term_keys

- **路径：** /sys/kernel/debug/<子系统>/long_term_keys
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 long_term_keys（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1228
- **相关内核符号：** debugfs_create_file

### lookup_id

- **路径：** /sys/kernel/debug/<子系统>/lookup_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lookup_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:549
- **相关内核符号：** debugfs_create_file

### loongarch

- **路径：** /sys/kernel/debug/<子系统>/loongarch
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 loongarch（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/loongarch/kernel/kdebugfs.c:152
- **相关内核符号：** debugfs_create_dir

### loopback_mode

- **路径：** /sys/kernel/debug/<子系统>/loopback_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 loopback_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4850
- **相关内核符号：** debugfs_create_file

### lose_arbitration

- **路径：** /sys/kernel/debug/<子系统>/lose_arbitration
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lose_arbitration（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-gpio.c:268
- **相关内核符号：** debugfs_create_file_unsafe

### low_core_ab

- **路径：** /sys/kernel/debug/<子系统>/low_core_ab
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 low_core_ab（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:478
- **相关内核符号：** debugfs_create_u32

### lpc

- **路径：** /sys/kernel/debug/<子系统>/lpc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lpc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/opal-lpc.c:374
- **相关内核符号：** debugfs_create_dir

### lpfc

- **路径：** /sys/kernel/debug/<子系统>/lpfc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lpfc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6076
- **相关内核符号：** debugfs_create_dir

### lpm_latch_mode

- **路径：** /sys/kernel/debug/<子系统>/lpm_latch_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lpm_latch_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1410
- **相关内核符号：** debugfs_create_file

### lrssi_roam_threshold

- **路径：** /sys/kernel/debug/<子系统>/lrssi_roam_threshold
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lrssi_roam_threshold（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1822
- **相关内核符号：** debugfs_create_file

### lru_gen

- **路径：** /sys/kernel/debug/<子系统>/lru_gen
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lru_gen（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/vmscan.c:5820
- **相关内核符号：** debugfs_create_file_aux_num

### lru_gen_full

- **路径：** /sys/kernel/debug/<子系统>/lru_gen_full
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lru_gen_full（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/vmscan.c:5822
- **相关内核符号：** debugfs_create_file_aux_num

### lsp_dump

- **路径：** /sys/kernel/debug/<子系统>/lsp_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 lsp_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc3/debugfs.c:1020
- **相关内核符号：** debugfs_create_file

### ltr_ignore

- **路径：** /sys/kernel/debug/<子系统>/ltr_ignore
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ltr_ignore（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1366
- **相关内核符号：** debugfs_create_file

### ltr_restore

- **路径：** /sys/kernel/debug/<子系统>/ltr_restore
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ltr_restore（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1369
- **相关内核符号：** debugfs_create_file

### ltr_show

- **路径：** /sys/kernel/debug/<子系统>/ltr_show
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ltr_show（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1371
- **相关内核符号：** debugfs_create_file

### ltssm_status

- **路径：** /sys/kernel/debug/<子系统>/ltssm_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ltssm_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/dwc/pcie-designware-debugfs.c:646
- **相关内核符号：** debugfs_create_file

### mac_addr

- **路径：** /sys/kernel/debug/<子系统>/mac_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mac_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:238
- **相关内核符号：** debugfs_create_file

### mac_filter

- **路径：** /sys/kernel/debug/<子系统>/mac_filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mac_filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/freescale/enetc/enetc4_debugfs.c:83
- **相关内核符号：** debugfs_create_file

### mac_filter

- **路径：** /sys/kernel/debug/<子系统>/mac_filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mac_filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:675
- **相关内核符号：** debugfs_create_file

### mac_filter

- **路径：** /sys/kernel/debug/<子系统>/mac_filter
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mac_filter（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3118
- **相关内核符号：** debugfs_create_file_aux_num

### mana

- **路径：** /sys/kernel/debug/<子系统>/mana
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mana（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/gdma_main.c:2202
- **相关内核符号：** debugfs_create_dir

### manufacturer

- **路径：** /sys/kernel/debug/<子系统>/manufacturer
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 manufacturer（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:319
- **相关内核符号：** debugfs_create_u16

### mapoff

- **路径：** /sys/kernel/debug/<子系统>/mapoff
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mapoff（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:249
- **相关内核符号：** debugfs_create_x64

### mapping

- **路径：** /sys/kernel/debug/<子系统>/mapping
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mapping（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lag/debugfs.c:175
- **相关内核符号：** debugfs_create_file

### margin

- **路径：** /sys/kernel/debug/<子系统>/margin
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 margin（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1737
- **相关内核符号：** debugfs_create_file

### margining

- **路径：** /sys/kernel/debug/<子系统>/margining
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 margining（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1714
- **相关内核符号：** debugfs_create_dir

### mask

- **路径：** /sys/kernel/debug/<子系统>/mask
- **类型：** debugfs（u32_array）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mask（debugfs_create_u32_array）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ptp/ptp_chardev.c:160
- **相关内核符号：** debugfs_create_u32_array

### mask_bits

- **路径：** /sys/kernel/debug/<子系统>/mask_bits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mask_bits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/core/jack.c:377
- **相关内核符号：** debugfs_create_file

### max_core_ab

- **路径：** /sys/kernel/debug/<子系统>/max_core_ab
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_core_ab（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:480
- **相关内核符号：** debugfs_create_u32

### max_core_clk_rate

- **路径：** /sys/kernel/debug/<子系统>/max_core_clk_rate
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_core_clk_rate（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:472
- **相关内核符号：** debugfs_create_u64

### max_key_size

- **路径：** /sys/kernel/debug/<子系统>/max_key_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_key_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1248
- **相关内核符号：** debugfs_create_file

### max_macs

- **路径：** /sys/kernel/debug/<子系统>/max_macs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_macs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:319
- **相关内核符号：** debugfs_create_u32

### max_msg_size

- **路径：** /sys/kernel/debug/<子系统>/max_msg_size
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_msg_size（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:3002
- **相关内核符号：** debugfs_create_u32

### max_power_out

- **路径：** /sys/kernel/debug/<子系统>/max_power_out
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_power_out（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/ibm-cffps.c:567
- **相关内核符号：** debugfs_create_file

### max_rate

- **路径：** /sys/kernel/debug/<子系统>/max_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra124-emc.c:1274
- **相关内核符号：** debugfs_create_file

### max_rate

- **路径：** /sys/kernel/debug/<子系统>/max_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra186-emc.c:214
- **相关内核符号：** debugfs_create_file

### max_rate

- **路径：** /sys/kernel/debug/<子系统>/max_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra20-emc.c:939
- **相关内核符号：** debugfs_create_file

### max_rate

- **路径：** /sys/kernel/debug/<子系统>/max_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra210-emc-core.c:1755
- **相关内核符号：** debugfs_create_file

### max_rate

- **路径：** /sys/kernel/debug/<子系统>/max_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra30-emc.c:1457
- **相关内核符号：** debugfs_create_file

### max_rx_timeout_ms

- **路径：** /sys/kernel/debug/<子系统>/max_rx_timeout_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_rx_timeout_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2999
- **相关内核符号：** debugfs_create_u32

### max_sleep

- **路径：** /sys/kernel/debug/<子系统>/max_sleep
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_sleep（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mld/debugfs.c:550
- **相关内核符号：** debugfs_create_u32

### max_uV

- **路径：** /sys/kernel/debug/<子系统>/max_uV
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_uV（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:1872
- **相关内核符号：** debugfs_create_u32

### max_vfs

- **路径：** /sys/kernel/debug/<子系统>/max_vfs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 max_vfs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:344
- **相关内核符号：** debugfs_create_file

### maxchunk

- **路径：** /sys/kernel/debug/<子系统>/maxchunk
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 maxchunk（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:176
- **相关内核符号：** debugfs_create_file

### mbox

- **路径：** /sys/kernel/debug/<子系统>/mbox
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mbox（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/core/mbox.c:1556
- **相关内核符号：** debugfs_create_dir

### mbxAcc

- **路径：** /sys/kernel/debug/<子系统>/mbxAcc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mbxAcc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6368
- **相关内核符号：** debugfs_create_file

### mc

- **路径：** /sys/kernel/debug/<子系统>/mc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/mc.c:928
- **相关内核符号：** debugfs_create_dir

### mca_ce_dump

- **路径：** /sys/kernel/debug/<子系统>/mca_ce_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mca_ce_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_mca.c:627
- **相关内核符号：** debugfs_create_file

### mca_debug_mode

- **路径：** /sys/kernel/debug/<子系统>/mca_debug_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mca_debug_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_mca.c:625
- **相关内核符号：** debugfs_create_file

### mca_ue_dump

- **路径：** /sys/kernel/debug/<子系统>/mca_ue_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mca_ue_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_mca.c:626
- **相关内核符号：** debugfs_create_file

### mcam_info

- **路径：** /sys/kernel/debug/<子系统>/mcam_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mcam_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3705
- **相关内核符号：** debugfs_create_file

### mcam_rules

- **路径：** /sys/kernel/debug/<子系统>/mcam_rules
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mcam_rules（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3707
- **相关内核符号：** debugfs_create_file

### mcast

- **路径：** /sys/kernel/debug/<子系统>/mcast
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mcast（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/mlx5/net/debug.c:123
- **相关内核符号：** debugfs_create_dir

### mce

- **路径：** /sys/kernel/debug/<子系统>/mce
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mce（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/cpu/mce/core.c:2877
- **相关内核符号：** debugfs_create_dir

### mch_power

- **路径：** /sys/kernel/debug/<子系统>/mch_power
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mch_power（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel_ips.c:1269
- **相关内核符号：** debugfs_create_file

### mch_temp

- **路径：** /sys/kernel/debug/<子系统>/mch_temp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mch_temp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel_ips.c:1268
- **相关内核符号：** debugfs_create_file

### mcr

- **路径：** /sys/kernel/debug/<子系统>/mcr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mcr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/platform/intel/iosf_mbi.c:484
- **相关内核符号：** debugfs_create_file

### mcrx

- **路径：** /sys/kernel/debug/<子系统>/mcrx
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mcrx（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/platform/intel/iosf_mbi.c:481
- **相关内核符号：** debugfs_create_x32

### mcs

- **路径：** /sys/kernel/debug/<子系统>/mcs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mcs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:501
- **相关内核符号：** debugfs_create_dir

### mcu_type

- **路径：** /sys/kernel/debug/<子系统>/mcu_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mcu_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/sg2042-mcu.c:298
- **相关内核符号：** debugfs_create_file

### mdr

- **路径：** /sys/kernel/debug/<子系统>/mdr
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mdr（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/platform/intel/iosf_mbi.c:478
- **相关内核符号：** debugfs_create_x32

### mds_sessions

- **路径：** /sys/kernel/debug/<子系统>/mds_sessions
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mds_sessions（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:436
- **相关内核符号：** debugfs_create_file

### mdsc

- **路径：** /sys/kernel/debug/<子系统>/mdsc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mdsc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:442
- **相关内核符号：** debugfs_create_file

### mdsmap

- **路径：** /sys/kernel/debug/<子系统>/mdsmap
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mdsmap（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:430
- **相关内核符号：** debugfs_create_file

### measure_summary

- **路径：** /sys/kernel/debug/<子系统>/measure_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 measure_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/amlogic/meson-clk-measure.c:957
- **相关内核符号：** debugfs_create_file

### meclients

- **路径：** /sys/kernel/debug/<子系统>/meclients
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 meclients（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/mei/debugfs.c:186
- **相关内核符号：** debugfs_create_file

### megaraid_sas

- **路径：** /sys/kernel/debug/<子系统>/megaraid_sas
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 megaraid_sas（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/megaraid/megaraid_sas_debugfs.c:104
- **相关内核符号：** debugfs_create_dir

### mem

- **路径：** /sys/kernel/debug/<子系统>/mem
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mem（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2183
- **相关内核符号：** debugfs_create_file

### mem_dump

- **路径：** /sys/kernel/debug/<子系统>/mem_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mem_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/vsec_tpmi.c:553
- **相关内核符号：** debugfs_create_file

### mem_limit

- **路径：** /sys/kernel/debug/<子系统>/mem_limit
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mem_limit（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdkfd/kfd_debugfs.c:116
- **相关内核符号：** debugfs_create_file

### mem_value

- **路径：** /sys/kernel/debug/<子系统>/mem_value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mem_value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2560
- **相关内核符号：** debugfs_create_file

### mem_write

- **路径：** /sys/kernel/debug/<子系统>/mem_write
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mem_write（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/vsec_tpmi.c:554
- **相关内核符号：** debugfs_create_file

### members

- **路径：** /sys/kernel/debug/<子系统>/members
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 members（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lag/debugfs.c:176
- **相关内核符号：** debugfs_create_file

### memblock

- **路径：** /sys/kernel/debug/<子系统>/memblock
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 memblock（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/memblock.c:2748
- **相关内核符号：** debugfs_create_dir

### memory

- **路径：** /sys/kernel/debug/<子系统>/memory
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 memory（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/memblock.c:2750
- **相关内核符号：** debugfs_create_file

### memory_info

- **路径：** /sys/kernel/debug/<子系统>/memory_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 memory_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:303
- **相关内核符号：** debugfs_create_file

### memory_scrub

- **路径：** /sys/kernel/debug/<子系统>/memory_scrub
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 memory_scrub（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1925
- **相关内核符号：** debugfs_create_file

### memory_scrub_val

- **路径：** /sys/kernel/debug/<子系统>/memory_scrub_val
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 memory_scrub_val（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1920
- **相关内核符号：** debugfs_create_x64

### memtrace

- **路径：** /sys/kernel/debug/<子系统>/memtrace
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 memtrace（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/memtrace.c:316
- **相关内核符号：** debugfs_create_dir

### mesh_config

- **路径：** /sys/kernel/debug/<子系统>/mesh_config
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mesh_config（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_netdev.c:897
- **相关内核符号：** debugfs_create_dir

### mesh_stats

- **路径：** /sys/kernel/debug/<子系统>/mesh_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mesh_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_netdev.c:882
- **相关内核符号：** debugfs_create_dir

### message

- **路径：** /sys/kernel/debug/<子系统>/message
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1246
- **相关内核符号：** debugfs_create_file

### message

- **路径：** /sys/kernel/debug/<子系统>/message
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mailbox/mailbox-test.c:275
- **相关内核符号：** debugfs_create_file

### message

- **路径：** /sys/kernel/debug/<子系统>/message
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1282
- **相关内核符号：** debugfs_create_file_aux_num

### message_async

- **路径：** /sys/kernel/debug/<子系统>/message_async
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message_async（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1249
- **相关内核符号：** debugfs_create_file

### message_async

- **路径：** /sys/kernel/debug/<子系统>/message_async
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message_async（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1286
- **相关内核符号：** debugfs_create_file_aux_num

### message_poll

- **路径：** /sys/kernel/debug/<子系统>/message_poll
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message_poll（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1252
- **相关内核符号：** debugfs_create_file

### message_poll

- **路径：** /sys/kernel/debug/<子系统>/message_poll
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message_poll（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1290
- **相关内核符号：** debugfs_create_file_aux_num

### message_poll_async

- **路径：** /sys/kernel/debug/<子系统>/message_poll_async
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message_poll_async（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1255
- **相关内核符号：** debugfs_create_file

### message_poll_async

- **路径：** /sys/kernel/debug/<子系统>/message_poll_async
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 message_poll_async（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1294
- **相关内核符号：** debugfs_create_file_aux_num

### meta_data

- **路径：** /sys/kernel/debug/<子系统>/meta_data
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 meta_data（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpio-sloppy-logic-analyzer.c:289
- **相关内核符号：** debugfs_create_blob

### method_id

- **路径：** /sys/kernel/debug/<子系统>/method_id
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 method_id（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/asus-wmi.c:4699
- **相关内核符号：** debugfs_create_x32

### metrics

- **路径：** /sys/kernel/debug/<子系统>/metrics
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 metrics（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:460
- **相关内核符号：** debugfs_create_dir

### mf

- **路径：** /sys/kernel/debug/<子系统>/mf
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mf（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dw-edma/dw-edma-v0-debugfs.c:287
- **相关内核符号：** debugfs_create_u32

### mf

- **路径：** /sys/kernel/debug/<子系统>/mf
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mf（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dw-edma/dw-hdma-v0-debugfs.c:165
- **相关内核符号：** debugfs_create_u32

### mfr_id

- **路径：** /sys/kernel/debug/<子系统>/mfr_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mfr_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/dps920ab.c:123
- **相关内核符号：** debugfs_create_file

### mfr_id

- **路径：** /sys/kernel/debug/<子系统>/mfr_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mfr_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:373
- **相关内核符号：** debugfs_create_file

### mfr_location

- **路径：** /sys/kernel/debug/<子系统>/mfr_location
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mfr_location（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:382
- **相关内核符号：** debugfs_create_file

### mfr_model

- **路径：** /sys/kernel/debug/<子系统>/mfr_model
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mfr_model（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/dps920ab.c:129
- **相关内核符号：** debugfs_create_file

### mfr_model

- **路径：** /sys/kernel/debug/<子系统>/mfr_model
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mfr_model（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:376
- **相关内核符号：** debugfs_create_file

### mfr_revision

- **路径：** /sys/kernel/debug/<子系统>/mfr_revision
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mfr_revision（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:379
- **相关内核符号：** debugfs_create_file

### mi_mp

- **路径：** /sys/kernel/debug/<子系统>/mi_mp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mi_mp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:242
- **相关内核符号：** debugfs_create_file

### microblaze

- **路径：** /sys/kernel/debug/<子系统>/microblaze
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 microblaze（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/microblaze/kernel/setup.c:188
- **相关内核符号：** debugfs_create_dir

### migration

- **路径：** /sys/kernel/debug/<子系统>/migration
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 migration（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vfio/debugfs.c:88
- **相关内核符号：** debugfs_create_dir

### migration_cost_ns

- **路径：** /sys/kernel/debug/<子系统>/migration_cost_ns
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 migration_cost_ns（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:510
- **相关内核符号：** debugfs_create_u32

### min_core_ib

- **路径：** /sys/kernel/debug/<子系统>/min_core_ib
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_core_ib（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:482
- **相关内核符号：** debugfs_create_u32

### min_dram_ib

- **路径：** /sys/kernel/debug/<子系统>/min_dram_ib
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_dram_ib（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:486
- **相关内核符号：** debugfs_create_u32

### min_encrypt_key_size

- **路径：** /sys/kernel/debug/<子系统>/min_encrypt_key_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_encrypt_key_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:654
- **相关内核符号：** debugfs_create_file

### min_free_entries

- **路径：** /sys/kernel/debug/<子系统>/min_free_entries
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_free_entries（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:838
- **相关内核符号：** debugfs_create_u32

### min_key_size

- **路径：** /sys/kernel/debug/<子系统>/min_key_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_key_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1246
- **相关内核符号：** debugfs_create_file

### min_llcc_ib

- **路径：** /sys/kernel/debug/<子系统>/min_llcc_ib
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_llcc_ib（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:484
- **相关内核符号：** debugfs_create_u32

### min_rate

- **路径：** /sys/kernel/debug/<子系统>/min_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra124-emc.c:1272
- **相关内核符号：** debugfs_create_file

### min_rate

- **路径：** /sys/kernel/debug/<子系统>/min_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra186-emc.c:212
- **相关内核符号：** debugfs_create_file

### min_rate

- **路径：** /sys/kernel/debug/<子系统>/min_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra20-emc.c:937
- **相关内核符号：** debugfs_create_file

### min_rate

- **路径：** /sys/kernel/debug/<子系统>/min_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra210-emc-core.c:1753
- **相关内核符号：** debugfs_create_file

### min_rate

- **路径：** /sys/kernel/debug/<子系统>/min_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra30-emc.c:1455
- **相关内核符号：** debugfs_create_file

### min_uV

- **路径：** /sys/kernel/debug/<子系统>/min_uV
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 min_uV（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:1870
- **相关内核符号：** debugfs_create_u32

### minors

- **路径：** /sys/kernel/debug/<子系统>/minors
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 minors（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:889
- **相关内核符号：** debugfs_create_dir

### mipi_error

- **路径：** /sys/kernel/debug/<子系统>/mipi_error
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mipi_error（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:212
- **相关内核符号：** debugfs_create_ulong

### mips

- **路径：** /sys/kernel/debug/<子系统>/mips
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mips（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/setup.c:806
- **相关内核符号：** debugfs_create_dir

### misc

- **路径：** /sys/kernel/debug/<子系统>/misc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 misc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:991
- **相关内核符号：** debugfs_create_file

### miss

- **路径：** /sys/kernel/debug/<子系统>/miss
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 miss（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/mr.c:845
- **相关内核符号：** debugfs_create_u32

### mitigations

- **路径：** /sys/kernel/debug/<子系统>/mitigations
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mitigations（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:887
- **相关内核符号：** debugfs_create_file

### mlx5

- **路径：** /sys/kernel/debug/<子系统>/mlx5
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mlx5（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:93
- **相关内核符号：** debugfs_create_dir

### mmio

- **路径：** /sys/kernel/debug/<子系统>/mmio
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mmio（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/amd/debugfs.c:375
- **相关内核符号：** debugfs_create_file

### mmio_diff

- **路径：** /sys/kernel/debug/<子系统>/mmio_diff
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mmio_diff（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/gvt/debugfs.c:182
- **相关内核符号：** debugfs_create_file

### mmu

- **路径：** /sys/kernel/debug/<子系统>/mmu
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mmu（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/xen/p2m.c:924
- **相关内核符号：** debugfs_create_dir

### mmu_rmaps_stat

- **路径：** /sys/kernel/debug/<子系统>/mmu_rmaps_stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mmu_rmaps_stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kvm/debugfs.c:194
- **相关内核符号：** debugfs_create_file

### modal_eeprom

- **路径：** /sys/kernel/debug/<子系统>/modal_eeprom
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 modal_eeprom（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-debug.c:51
- **相关内核符号：** debugfs_create_file

### mode

- **路径：** /sys/kernel/debug/<子系统>/mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/input/touchscreen/edt-ft5x06.c:824
- **相关内核符号：** debugfs_create_file

### mode

- **路径：** /sys/kernel/debug/<子系统>/mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1729
- **相关内核符号：** debugfs_create_file

### mode

- **路径：** /sys/kernel/debug/<子系统>/mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc3/debugfs.c:1023
- **相关内核符号：** debugfs_create_file

### mode

- **路径：** /sys/kernel/debug/<子系统>/mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/mtu3/mtu3_debugfs.c:501
- **相关内核符号：** debugfs_create_file

### modules

- **路径：** /sys/kernel/debug/<子系统>/modules
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 modules（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/libie/fwlog.c:873
- **相关内核符号：** debugfs_create_dir

### modules

- **路径：** /sys/kernel/debug/<子系统>/modules
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 modules（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/module/main.c:3922
- **相关内核符号：** debugfs_create_dir

### monc

- **路径：** /sys/kernel/debug/<子系统>/monc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 monc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/ceph/debugfs.c:424
- **相关内核符号：** debugfs_create_file

### monitor_dump

- **路径：** /sys/kernel/debug/<子系统>/monitor_dump
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 monitor_dump（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:2001
- **相关内核符号：** debugfs_create_blob

### monitor_dump_trig

- **路径：** /sys/kernel/debug/<子系统>/monitor_dump_trig
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 monitor_dump_trig（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1995
- **相关内核符号：** debugfs_create_file

### monmap

- **路径：** /sys/kernel/debug/<子系统>/monmap
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 monmap（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/ceph/debugfs.c:436
- **相关内核符号：** debugfs_create_file

### moxtet

- **路径：** /sys/kernel/debug/<子系统>/moxtet
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 moxtet（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/moxtet.c:557
- **相关内核符号：** debugfs_create_dir

### mp_frame_drop

- **路径：** /sys/kernel/debug/<子系统>/mp_frame_drop
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mp_frame_drop（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:220
- **相关内核符号：** debugfs_create_ulong

### mp_stop_timeout

- **路径：** /sys/kernel/debug/<子系统>/mp_stop_timeout
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mp_stop_timeout（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:216
- **相关内核符号：** debugfs_create_ulong

### mphy_core_lanes_power_gating_status

- **路径：** /sys/kernel/debug/<子系统>/mphy_core_lanes_power_gating_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mphy_core_lanes_power_gating_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1384
- **相关内核符号：** debugfs_create_file

### mpt3sas

- **路径：** /sys/kernel/debug/<子系统>/mpt3sas
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mpt3sas（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/mpt3sas/mpt3sas_debugfs.c:101
- **相关内核符号：** debugfs_create_dir

### mqd_info

- **路径：** /sys/kernel/debug/<子系统>/mqd_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mqd_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_userq.c:619
- **相关内核符号：** debugfs_create_file

### mqds

- **路径：** /sys/kernel/debug/<子系统>/mqds
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mqds（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdkfd/kfd_debugfs.c:108
- **相关内核符号：** debugfs_create_file

### mr4

- **路径：** /sys/kernel/debug/<子系统>/mr4
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mr4（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/emif.c:148
- **相关内核符号：** debugfs_create_file

### mr_cache

- **路径：** /sys/kernel/debug/<子系统>/mr_cache
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mr_cache（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/mr.c:856
- **相关内核符号：** debugfs_create_dir

### mrsz

- **路径：** /sys/kernel/debug/<子系统>/mrsz
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mrsz（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:235
- **相关内核符号：** debugfs_create_file

### msft_opcode

- **路径：** /sys/kernel/debug/<子系统>/msft_opcode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 msft_opcode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_vhci.c:394
- **相关内核符号：** debugfs_create_file

### msg

- **路径：** /sys/kernel/debug/<子系统>/msg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 msg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/trace/blktrace.c:570
- **相关内核符号：** debugfs_create_file

### msg_event

- **路径：** /sys/kernel/debug/<子系统>/msg_event
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 msg_event（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1544
- **相关内核符号：** debugfs_create_file

### msg_inbits

- **路径：** /sys/kernel/debug/<子系统>/msg_inbits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 msg_inbits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1535
- **相关内核符号：** debugfs_create_file

### msg_mask

- **路径：** /sys/kernel/debug/<子系统>/msg_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 msg_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1541
- **相关内核符号：** debugfs_create_file

### msg_outbits

- **路径：** /sys/kernel/debug/<子系统>/msg_outbits
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 msg_outbits（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1538
- **相关内核符号：** debugfs_create_file

### msg_sts

- **路径：** /sys/kernel/debug/<子系统>/msg_sts
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 msg_sts（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1532
- **相关内核符号：** debugfs_create_file

### mstop

- **路径：** /sys/kernel/debug/<子系统>/mstop
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mstop（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/renesas/rzg2l-cpg.c:1942
- **相关内核符号：** debugfs_create_file

### mt76

- **路径：** /sys/kernel/debug/<子系统>/mt76
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mt76（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/debugfs.c:111
- **相关内核符号：** debugfs_create_dir

### mt7601u

- **路径：** /sys/kernel/debug/<子系统>/mt7601u
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mt7601u（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt7601u/debugfs.c:129
- **相关内核符号：** debugfs_create_dir

### mtd

- **路径：** /sys/kernel/debug/<子系统>/mtd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/mtdcore.c:2604
- **相关内核符号：** debugfs_create_dir

### mtdswap_stats

- **路径：** /sys/kernel/debug/<子系统>/mtdswap_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtdswap_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/mtdswap.c:1265
- **相关内核符号：** debugfs_create_file

### mtk_v4l2_dbg_level

- **路径：** /sys/kernel/debug/<子系统>/mtk_v4l2_dbg_level
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtk_v4l2_dbg_level（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/mediatek/vcodec/common/mtk_vcodec_dbgfs.c:190
- **相关内核符号：** debugfs_create_x32

### mtk_v4l2_dbg_level

- **路径：** /sys/kernel/debug/<子系统>/mtk_v4l2_dbg_level
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtk_v4l2_dbg_level（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/mediatek/vcodec/common/mtk_vcodec_dbgfs.c:209
- **相关内核符号：** debugfs_create_x32

### mtk_vcodec_dbg

- **路径：** /sys/kernel/debug/<子系统>/mtk_vcodec_dbg
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtk_vcodec_dbg（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/mediatek/vcodec/common/mtk_vcodec_dbgfs.c:191
- **相关内核符号：** debugfs_create_x32

### mtk_vcodec_dbg

- **路径：** /sys/kernel/debug/<子系统>/mtk_vcodec_dbg
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtk_vcodec_dbg（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/mediatek/vcodec/common/mtk_vcodec_dbgfs.c:210
- **相关内核符号：** debugfs_create_x32

### mtk_vpu

- **路径：** /sys/kernel/debug/<子系统>/mtk_vpu
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtk_vpu（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/mediatek/vpu/mtk_vpu.c:880
- **相关内核符号：** debugfs_create_file

### mtrace

- **路径：** /sys/kernel/debug/<子系统>/mtrace
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mtrace（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/ipc4-mtrace.c:388
- **相关内核符号：** debugfs_create_dir

### multigrain_timestamps

- **路径：** /sys/kernel/debug/<子系统>/multigrain_timestamps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 multigrain_timestamps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/inode.c:163
- **相关内核符号：** debugfs_create_file

### multixripools

- **路径：** /sys/kernel/debug/<子系统>/multixripools
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 multixripools（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6102
- **相关内核符号：** debugfs_create_file

### muru_debug

- **路径：** /sys/kernel/debug/<子系统>/muru_debug
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 muru_debug（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1237
- **相关内核符号：** debugfs_create_file

### muru_stats

- **路径：** /sys/kernel/debug/<子系统>/muru_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 muru_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1238
- **相关内核符号：** debugfs_create_file

### mwifiex

- **路径：** /sys/kernel/debug/<子系统>/mwifiex
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 mwifiex（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/marvell/mwifiex/debugfs.c:996
- **相关内核符号：** debugfs_create_dir

### n

- **路径：** /sys/kernel/debug/<子系统>/n
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 n（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:245
- **相关内核符号：** debugfs_create_u64

### n_perout_loopback

- **路径：** /sys/kernel/debug/<子系统>/n_perout_loopback
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 n_perout_loopback（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ptp/ptp_clock.c:456
- **相关内核符号：** debugfs_create_file

### nack_cnt

- **路径：** /sys/kernel/debug/<子系统>/nack_cnt
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nack_cnt（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-npcm7xx.c:2485
- **相关内核符号：** debugfs_create_u64

### name

- **路径：** /sys/kernel/debug/<子系统>/name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:598
- **相关内核符号：** debugfs_create_file

### name

- **路径：** /sys/kernel/debug/<子系统>/name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1346
- **相关内核符号：** debugfs_create_file

### name

- **路径：** /sys/kernel/debug/<子系统>/name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1393
- **相关内核符号：** debugfs_create_file

### name

- **路径：** /sys/kernel/debug/<子系统>/name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/industrialio-backend.c:235
- **相关内核符号：** debugfs_create_file

### name

- **路径：** /sys/kernel/debug/<子系统>/name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:70
- **相关内核符号：** debugfs_create_file

### name

- **路径：** /sys/kernel/debug/<子系统>/name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/remoteproc_debugfs.c:407
- **相关内核符号：** debugfs_create_file

### name

- **路径：** /sys/kernel/debug/<子系统>/name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:765
- **相关内核符号：** debugfs_create_file

### nandsim_wear_report

- **路径：** /sys/kernel/debug/<子系统>/nandsim_wear_report
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nandsim_wear_report（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/nand/raw/nandsim.c:515
- **相关内核符号：** debugfs_create_file

### napi_threaded

- **路径：** /sys/kernel/debug/<子系统>/napi_threaded
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 napi_threaded（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/debugfs.c:116
- **相关内核符号：** debugfs_create_file_unsafe

### naqp

- **路径：** /sys/kernel/debug/<子系统>/naqp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 naqp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:736
- **相关内核符号：** debugfs_create_file

### nbd

- **路径：** /sys/kernel/debug/<子系统>/nbd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nbd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/nbd.c:1857
- **相关内核符号：** debugfs_create_dir

### ncluster_array_offset

- **路径：** /sys/kernel/debug/<子系统>/ncluster_array_offset
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ncluster_array_offset（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:666
- **相关内核符号：** debugfs_create_u32

### ndc_cache

- **路径：** /sys/kernel/debug/<子系统>/ndc_cache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ndc_cache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2787
- **相关内核符号：** debugfs_create_file

### ndc_hits_miss

- **路径：** /sys/kernel/debug/<子系统>/ndc_hits_miss
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ndc_hits_miss（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2789
- **相关内核符号：** debugfs_create_file

### ndc_rx_cache

- **路径：** /sys/kernel/debug/<子系统>/ndc_rx_cache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ndc_rx_cache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2763
- **相关内核符号：** debugfs_create_file

### ndc_rx_hits_miss

- **路径：** /sys/kernel/debug/<子系统>/ndc_rx_hits_miss
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ndc_rx_hits_miss（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2767
- **相关内核符号：** debugfs_create_file

### ndc_tx_cache

- **路径：** /sys/kernel/debug/<子系统>/ndc_tx_cache
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ndc_tx_cache（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2761
- **相关内核符号：** debugfs_create_file

### ndc_tx_hits_miss

- **路径：** /sys/kernel/debug/<子系统>/ndc_tx_hits_miss
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ndc_tx_hits_miss（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2765
- **相关内核符号：** debugfs_create_file

### netc_blk_ctrl

- **路径：** /sys/kernel/debug/<子系统>/netc_blk_ctrl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 netc_blk_ctrl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/freescale/enetc/netc_blk_ctrl.c:303
- **相关内核符号：** debugfs_create_dir

### netdev

- **路径：** /sys/kernel/debug/<子系统>/netdev
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 netdev（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:282
- **相关内核符号：** debugfs_create_file

### netdev_ops

- **路径：** /sys/kernel/debug/<子系统>/netdev_ops
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 netdev_ops（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/i40e/i40e_debugfs.c:1724
- **相关内核符号：** debugfs_create_file

### netdev_ops

- **路径：** /sys/kernel/debug/<子系统>/netdev_ops
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 netdev_ops（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/ixgbe/ixgbe_debugfs.c:199
- **相关内核符号：** debugfs_create_file

### nexthop_bucket_activity

- **路径：** /sys/kernel/debug/<子系统>/nexthop_bucket_activity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nexthop_bucket_activity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/fib.c:1538
- **相关内核符号：** debugfs_create_file

### nextoff

- **路径：** /sys/kernel/debug/<子系统>/nextoff
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nextoff（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:246
- **相关内核符号：** debugfs_create_x64

### nf_cal_period

- **路径：** /sys/kernel/debug/<子系统>/nf_cal_period
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nf_cal_period（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2580
- **相关内核符号：** debugfs_create_file

### nf_override

- **路径：** /sys/kernel/debug/<子系统>/nf_override
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nf_override（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1457
- **相关内核符号：** debugfs_create_file

### nfcsim

- **路径：** /sys/kernel/debug/<子系统>/nfcsim
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nfcsim（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nfc/nfcsim.c:338
- **相关内核符号：** debugfs_create_dir

### nfp_net

- **路径：** /sys/kernel/debug/<子系统>/nfp_net
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nfp_net（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/netronome/nfp/nfp_net_debugfs.c:179
- **相关内核符号：** debugfs_create_dir

### nfree

- **路径：** /sys/kernel/debug/<子系统>/nfree
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nfree（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:243
- **相关内核符号：** debugfs_create_u32

### nfsd

- **路径：** /sys/kernel/debug/<子系统>/nfsd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nfsd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/nfsd/debugfs.c:130
- **相关内核符号：** debugfs_create_dir

### nic

- **路径：** /sys/kernel/debug/<子系统>/nic
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nic（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_main.c:5868
- **相关内核符号：** debugfs_create_dir

### nic

- **路径：** /sys/kernel/debug/<子系统>/nic
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nic（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_rep.c:940
- **相关内核符号：** debugfs_create_dir

### nintrs

- **路径：** /sys/kernel/debug/<子系统>/nintrs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nintrs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:67
- **相关内核符号：** debugfs_create_u32

### nix

- **路径：** /sys/kernel/debug/<子系统>/nix
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nix（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2743
- **相关内核符号：** debugfs_create_dir

### nix1

- **路径：** /sys/kernel/debug/<子系统>/nix1
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nix1（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2746
- **相关内核符号：** debugfs_create_dir

### nlifs

- **路径：** /sys/kernel/debug/<子系统>/nlifs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nlifs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:65
- **相关内核符号：** debugfs_create_u32

### nmi_longest_ns

- **路径：** /sys/kernel/debug/<子系统>/nmi_longest_ns
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nmi_longest_ns（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/nmi.c:110
- **相关内核符号：** debugfs_create_u64

### nmodem_supported

- **路径：** /sys/kernel/debug/<子系统>/nmodem_supported
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nmodem_supported（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:654
- **相关内核符号：** debugfs_create_u32

### nodalchipindex

- **路径：** /sys/kernel/debug/<子系统>/nodalchipindex
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nodalchipindex（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:423
- **相关内核符号：** debugfs_create_u32

### node

- **路径：** /sys/kernel/debug/<子系统>/node
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 node（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/amd_node.c:306
- **相关内核符号：** debugfs_create_file

### node_aggr

- **路径：** /sys/kernel/debug/<子系统>/node_aggr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 node_aggr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug_sta.c:252
- **相关内核符号：** debugfs_create_file

### node_recv

- **路径：** /sys/kernel/debug/<子系统>/node_recv
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 node_recv（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug_sta.c:253
- **相关内核符号：** debugfs_create_file

### node_table

- **路径：** /sys/kernel/debug/<子系统>/node_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 node_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/hsr/hsr_debugfs.c:86
- **相关内核符号：** debugfs_create_file

### nodeindex

- **路径：** /sys/kernel/debug/<子系统>/nodeindex
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nodeindex（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:421
- **相关内核符号：** debugfs_create_u32

### nodelist

- **路径：** /sys/kernel/debug/<子系统>/nodelist
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nodelist（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6305
- **相关内核符号：** debugfs_create_file

### notification

- **路径：** /sys/kernel/debug/<子系统>/notification
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 notification（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1258
- **相关内核符号：** debugfs_create_file

### notifyblock

- **路径：** /sys/kernel/debug/<子系统>/notifyblock
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 notifyblock（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:206
- **相关内核符号：** debugfs_create_dir

### notrigger

- **路径：** /sys/kernel/debug/<子系统>/notrigger
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 notrigger（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1114
- **相关内核符号：** debugfs_create_x32

### nouveau

- **路径：** /sys/kernel/debug/<子系统>/nouveau
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nouveau（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/nouveau/nouveau_debugfs.c:320
- **相关内核符号：** debugfs_create_dir

### npa

- **路径：** /sys/kernel/debug/<子系统>/npa
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 npa（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2779
- **相关内核符号：** debugfs_create_dir

### npc

- **路径：** /sys/kernel/debug/<子系统>/npc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 npc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3703
- **相关内核符号：** debugfs_create_dir

### nproduct_id

- **路径：** /sys/kernel/debug/<子系统>/nproduct_id
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nproduct_id（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:676
- **相关内核符号：** debugfs_create_u32

### nr_messages

- **路径：** /sys/kernel/debug/<子系统>/nr_messages
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nr_messages（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/libie/fwlog.c:885
- **相关内核符号：** debugfs_create_file

### nr_migrate

- **路径：** /sys/kernel/debug/<子系统>/nr_migrate
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nr_migrate（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:511
- **相关内核符号：** debugfs_create_u32

### nr_tlb_entries

- **路径：** /sys/kernel/debug/<子系统>/nr_tlb_entries
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nr_tlb_entries（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/omap-iommu-debug.c:252
- **相关内核符号：** debugfs_create_u32

### nr_total_entries

- **路径：** /sys/kernel/debug/<子系统>/nr_total_entries
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nr_total_entries（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:839
- **相关内核符号：** debugfs_create_u32

### nrxqs_per_lif

- **路径：** /sys/kernel/debug/<子系统>/nrxqs_per_lif
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nrxqs_per_lif（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:71
- **相关内核符号：** debugfs_create_u32

### nsubset_parts_array_offset

- **路径：** /sys/kernel/debug/<子系统>/nsubset_parts_array_offset
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nsubset_parts_array_offset（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:670
- **相关内核符号：** debugfs_create_u32

### ntxqs_per_lif

- **路径：** /sys/kernel/debug/<子系统>/ntxqs_per_lif
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ntxqs_per_lif（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:69
- **相关内核符号：** debugfs_create_u32

### num_bytes

- **路径：** /sys/kernel/debug/<子系统>/num_bytes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_bytes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:349
- **相关内核符号：** debugfs_create_file

### num_clusters

- **路径：** /sys/kernel/debug/<子系统>/num_clusters
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_clusters（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:664
- **相关内核符号：** debugfs_create_u32

### num_descs

- **路径：** /sys/kernel/debug/<子系统>/num_descs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_descs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:135
- **相关内核符号：** debugfs_create_u32

### num_descs

- **路径：** /sys/kernel/debug/<子系统>/num_descs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_descs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:147
- **相关内核符号：** debugfs_create_u32

### num_descs

- **路径：** /sys/kernel/debug/<子系统>/num_descs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_descs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:140
- **相关内核符号：** debugfs_create_u32

### num_descs

- **路径：** /sys/kernel/debug/<子系统>/num_descs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_descs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:170
- **相关内核符号：** debugfs_create_u32

### num_errors

- **路径：** /sys/kernel/debug/<子系统>/num_errors
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_errors（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:836
- **相关内核符号：** debugfs_create_u32

### num_free_entries

- **路径：** /sys/kernel/debug/<子系统>/num_free_entries
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_free_entries（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/debug.c:837
- **相关内核符号：** debugfs_create_u32

### num_func_clusters

- **路径：** /sys/kernel/debug/<子系统>/num_func_clusters
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_func_clusters（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:629
- **相关内核符号：** debugfs_create_u32

### num_mcast_sta

- **路径：** /sys/kernel/debug/<子系统>/num_mcast_sta
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_mcast_sta（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_netdev.c:863
- **相关内核符号：** debugfs_create_file

### num_rqs

- **路径：** /sys/kernel/debug/<子系统>/num_rqs
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_rqs（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/main.c:4716
- **相关内核符号：** debugfs_create_atomic_t

### num_subset_parts

- **路径：** /sys/kernel/debug/<子系统>/num_subset_parts
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_subset_parts（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:668
- **相关内核符号：** debugfs_create_u32

### num_timeout_events

- **路径：** /sys/kernel/debug/<子系统>/num_timeout_events
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_timeout_events（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/main.c:4714
- **相关内核符号：** debugfs_create_atomic_t

### num_tracked_mmio

- **路径：** /sys/kernel/debug/<子系统>/num_tracked_mmio
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_tracked_mmio（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/gvt/debugfs.c:215
- **相关内核符号：** debugfs_create_ulong

### num_x

- **路径：** /sys/kernel/debug/<子系统>/num_x
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_x（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/input/touchscreen/edt-ft5x06.c:821
- **相关内核符号：** debugfs_create_u16

### num_y

- **路径：** /sys/kernel/debug/<子系统>/num_y
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 num_y（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/input/touchscreen/edt-ft5x06.c:822
- **相关内核符号：** debugfs_create_u16

### numa_balancing

- **路径：** /sys/kernel/debug/<子系统>/numa_balancing
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 numa_balancing（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:518
- **相关内核符号：** debugfs_create_dir

### numerator

- **路径：** /sys/kernel/debug/<子系统>/numerator
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 numerator（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/clk-fractional-divider.c:253
- **相关内核符号：** debugfs_create_file

### nv_crc

- **路径：** /sys/kernel/debug/<子系统>/nv_crc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nv_crc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/nouveau/dispnv50/crc.c:721
- **相关内核符号：** debugfs_create_dir

### nvalue

- **路径：** /sys/kernel/debug/<子系统>/nvalue
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvalue（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/smartreflex.c:900
- **相关内核符号：** debugfs_create_dir

### nvm_calib

- **路径：** /sys/kernel/debug/<子系统>/nvm_calib
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvm_calib（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2174
- **相关内核符号：** debugfs_create_blob

### nvm_hw

- **路径：** /sys/kernel/debug/<子系统>/nvm_hw
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvm_hw（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2170
- **相关内核符号：** debugfs_create_blob

### nvm_phy_sku

- **路径：** /sys/kernel/debug/<子系统>/nvm_phy_sku
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvm_phy_sku（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2178
- **相关内核符号：** debugfs_create_blob

### nvm_prod

- **路径：** /sys/kernel/debug/<子系统>/nvm_prod
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvm_prod（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2176
- **相关内核符号：** debugfs_create_blob

### nvm_reg

- **路径：** /sys/kernel/debug/<子系统>/nvm_reg
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvm_reg（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2180
- **相关内核符号：** debugfs_create_blob

### nvm_sw

- **路径：** /sys/kernel/debug/<子系统>/nvm_sw
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvm_sw（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2172
- **相关内核符号：** debugfs_create_blob

### nvmeio_trc

- **路径：** /sys/kernel/debug/<子系统>/nvmeio_trc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvmeio_trc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6219
- **相关内核符号：** debugfs_create_file

### nvmestat

- **路径：** /sys/kernel/debug/<子系统>/nvmestat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvmestat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6308
- **相关内核符号：** debugfs_create_file

### nvmet

- **路径：** /sys/kernel/debug/<子系统>/nvmet
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 nvmet（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:217
- **相关内核符号：** debugfs_create_dir

### ob_bytes_encrypted

- **路径：** /sys/kernel/debug/<子系统>/ob_bytes_encrypted
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ob_bytes_encrypted（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:63
- **相关内核符号：** debugfs_create_file

### ob_bytes_protected

- **路径：** /sys/kernel/debug/<子系统>/ob_bytes_protected
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ob_bytes_protected（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:65
- **相关内核符号：** debugfs_create_file

### ob_rq_encrypted

- **路径：** /sys/kernel/debug/<子系统>/ob_rq_encrypted
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ob_rq_encrypted（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:59
- **相关内核符号：** debugfs_create_file

### objects

- **路径：** /sys/kernel/debug/<子系统>/objects
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 objects（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/kfence/core.c:803
- **相关内核符号：** debugfs_create_file

### oc_protection_mode

- **路径：** /sys/kernel/debug/<子系统>/oc_protection_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 oc_protection_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:355
- **相关内核符号：** debugfs_create_file

### ocfs2

- **路径：** /sys/kernel/debug/<子系统>/ocfs2
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ocfs2（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ocfs2/super.c:1515
- **相关内核符号：** debugfs_create_dir

### ocm

- **路径：** /sys/kernel/debug/<子系统>/ocm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ocm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/zynqmp_edac.c:353
- **相关内核符号：** debugfs_create_dir

### ocpmode

- **路径：** /sys/kernel/debug/<子系统>/ocpmode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ocpmode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/corsair-psu.c:762
- **相关内核符号：** debugfs_create_file

### ocrdma

- **路径：** /sys/kernel/debug/<子系统>/ocrdma
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ocrdma（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:832
- **相关内核符号：** debugfs_create_dir

### oct_ilm

- **路径：** /sys/kernel/debug/<子系统>/oct_ilm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 oct_ilm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/cavium-octeon/oct_ilm.c:58
- **相关内核符号：** debugfs_create_dir

### oem

- **路径：** /sys/kernel/debug/<子系统>/oem
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 oem（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:769
- **相关内核符号：** debugfs_create_file

### oem_error

- **路径：** /sys/kernel/debug/<子系统>/oem_error
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 oem_error（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1130
- **相关内核符号：** debugfs_create_blob

### oem_variant

- **路径：** /sys/kernel/debug/<子系统>/oem_variant
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 oem_variant（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:639
- **相关内核符号：** debugfs_create_u32

### of_name

- **路径：** /sys/kernel/debug/<子系统>/of_name
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 of_name（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:164
- **相关内核符号：** debugfs_create_str

### offloaded

- **路径：** /sys/kernel/debug/<子系统>/offloaded
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 offloaded（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en/tc_ct.c:2200
- **相关内核符号：** debugfs_create_atomic_t

### ohci

- **路径：** /sys/kernel/debug/<子系统>/ohci
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ohci（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ohci-hcd.c:1287
- **相关内核符号：** debugfs_create_dir

### oldest_requests

- **路径：** /sys/kernel/debug/<子系统>/oldest_requests
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 oldest_requests（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:636
- **相关内核符号：** debugfs_create_file

### omap_iommu

- **路径：** /sys/kernel/debug/<子系统>/omap_iommu
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 omap_iommu（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/omap-iommu-debug.c:268
- **相关内核符号：** debugfs_create_dir

### omap_pm

- **路径：** /sys/kernel/debug/<子系统>/omap_pm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 omap_pm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm/mach-omap1/pm.c:496
- **相关内核符号：** debugfs_create_file

### omapdss

- **路径：** /sys/kernel/debug/<子系统>/omapdss
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 omapdss（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/omapdrm/dss/dss.c:890
- **相关内核符号：** debugfs_create_dir

### omapdss

- **路径：** /sys/kernel/debug/<子系统>/omapdss
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 omapdss（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/core.c:105
- **相关内核符号：** debugfs_create_dir

### on_off_config

- **路径：** /sys/kernel/debug/<子系统>/on_off_config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 on_off_config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/ibm-cffps.c:576
- **相关内核符号：** debugfs_create_file

### on_off_config

- **路径：** /sys/kernel/debug/<子系统>/on_off_config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 on_off_config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:367
- **相关内核符号：** debugfs_create_file

### ooblayout_ecc

- **路径：** /sys/kernel/debug/<子系统>/ooblayout_ecc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ooblayout_ecc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/mtdcore.c:439
- **相关内核符号：** debugfs_create_file

### ooblayout_free

- **路径：** /sys/kernel/debug/<子系统>/ooblayout_free
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ooblayout_free（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/mtdcore.c:443
- **相关内核符号：** debugfs_create_file

### opcode_mode

- **路径：** /sys/kernel/debug/<子系统>/opcode_mode
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 opcode_mode（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:244
- **相关内核符号：** debugfs_create_bool

### opcode_stats

- **路径：** /sys/kernel/debug/<子系统>/opcode_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 opcode_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1172
- **相关内核符号：** debugfs_create_file

### opcodes

- **路径：** /sys/kernel/debug/<子系统>/opcodes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 opcodes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:246
- **相关内核符号：** debugfs_create_file

### open_count

- **路径：** /sys/kernel/debug/<子系统>/open_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 open_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:5556
- **相关内核符号：** debugfs_create_u32

### operation

- **路径：** /sys/kernel/debug/<子系统>/operation
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 operation（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:364
- **相关内核符号：** debugfs_create_file

### operation

- **路径：** /sys/kernel/debug/<子系统>/operation
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 operation（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:352
- **相关内核符号：** debugfs_create_file

### operational_status

- **路径：** /sys/kernel/debug/<子系统>/operational_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 operational_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1361
- **相关内核符号：** debugfs_create_file

### opp

- **路径：** /sys/kernel/debug/<子系统>/opp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 opp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:277
- **相关内核符号：** debugfs_create_dir

### ops

- **路径：** /sys/kernel/debug/<子系统>/ops
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ops（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/loongson/lsdc_crtc.c:693
- **相关内核符号：** debugfs_create_file

### optional_voltage_offset

- **路径：** /sys/kernel/debug/<子系统>/optional_voltage_offset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 optional_voltage_offset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1743
- **相关内核符号：** debugfs_create_file

### orangefs

- **路径：** /sys/kernel/debug/<子系统>/orangefs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 orangefs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/orangefs/orangefs-debugfs.c:225
- **相关内核符号：** debugfs_create_dir

### order_per_bit

- **路径：** /sys/kernel/debug/<子系统>/order_per_bit
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 order_per_bit（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:173
- **相关内核符号：** debugfs_create_file

### osdc

- **路径：** /sys/kernel/debug/<子系统>/osdc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 osdc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/ceph/debugfs.c:430
- **相关内核符号：** debugfs_create_file

### osdmap

- **路径：** /sys/kernel/debug/<子系统>/osdmap
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 osdmap（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/ceph/debugfs.c:442
- **相关内核符号：** debugfs_create_file

### otg

- **路径：** /sys/kernel/debug/<子系统>/otg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 otg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/chipidea/debug.c:301
- **相关内核符号：** debugfs_create_file

### other_sensor_type

- **路径：** /sys/kernel/debug/<子系统>/other_sensor_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 other_sensor_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1357
- **相关内核符号：** debugfs_create_file

### otp

- **路径：** /sys/kernel/debug/<子系统>/otp
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 otp（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/debugfs.c:120
- **相关内核符号：** debugfs_create_blob

### out

- **路径：** /sys/kernel/debug/<子系统>/out
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 out（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:178
- **相关内核符号：** debugfs_create_dir

### out

- **路径：** /sys/kernel/debug/<子系统>/out
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 out（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/cmd.c:1604
- **相关内核符号：** debugfs_create_file

### out_ifindex

- **路径：** /sys/kernel/debug/<子系统>/out_ifindex
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 out_ifindex（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:233
- **相关内核符号：** debugfs_create_u32

### out_len

- **路径：** /sys/kernel/debug/<子系统>/out_len
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 out_len（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/cmd.c:1605
- **相关内核符号：** debugfs_create_file

### out_tc

- **路径：** /sys/kernel/debug/<子系统>/out_tc
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 out_tc（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:237
- **相关内核符号：** debugfs_create_u16

### out_tc_occ_max

- **路径：** /sys/kernel/debug/<子系统>/out_tc_occ_max
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 out_tc_occ_max（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:240
- **相关内核符号：** debugfs_create_u64

### out_voltage_ramp_rate

- **路径：** /sys/kernel/debug/<子系统>/out_voltage_ramp_rate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 out_voltage_ramp_rate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:352
- **相关内核符号：** debugfs_create_file

### outform_size_err

- **路径：** /sys/kernel/debug/<子系统>/outform_size_err
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 outform_size_err（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:203
- **相关内核符号：** debugfs_create_ulong

### output

- **路径：** /sys/kernel/debug/<子系统>/output
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 output（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/moxtet.c:567
- **相关内核符号：** debugfs_create_file_unsafe

### output_bpc

- **路径：** /sys/kernel/debug/<子系统>/output_bpc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 output_bpc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:808
- **相关内核符号：** debugfs_create_file

### p2m

- **路径：** /sys/kernel/debug/<子系统>/p2m
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 p2m（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/xen/p2m.c:926
- **相关内核符号：** debugfs_create_file

### package_cstate_show

- **路径：** /sys/kernel/debug/<子系统>/package_cstate_show
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 package_cstate_show（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1376
- **相关内核符号：** debugfs_create_file

### packets

- **路径：** /sys/kernel/debug/<子系统>/packets
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 packets（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/mlx5/net/debug.c:89
- **相关内核符号：** debugfs_create_file

### packets_to_receive

- **路径：** /sys/kernel/debug/<子系统>/packets_to_receive
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 packets_to_receive（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/dma_test.c:628
- **相关内核符号：** debugfs_create_file

### packets_to_send

- **路径：** /sys/kernel/debug/<子系统>/packets_to_send
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 packets_to_send（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/dma_test.c:630
- **相关内核符号：** debugfs_create_file

### page_owner

- **路径：** /sys/kernel/debug/<子系统>/page_owner
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 page_owner（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/page_owner.c:967
- **相关内核符号：** debugfs_create_file

### page_owner_stacks

- **路径：** /sys/kernel/debug/<子系统>/page_owner_stacks
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 page_owner_stacks（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/page_owner.c:969
- **相关内核符号：** debugfs_create_dir

### page_pool

- **路径：** /sys/kernel/debug/<子系统>/page_pool
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 page_pool（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/ttm/ttm_pool.c:1327
- **相关内核符号：** debugfs_create_file

### page_pool_shrink

- **路径：** /sys/kernel/debug/<子系统>/page_pool_shrink
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 page_pool_shrink（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/ttm/ttm_pool.c:1329
- **相关内核符号：** debugfs_create_file

### page_tables

- **路径：** /sys/kernel/debug/<子系统>/page_tables
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 page_tables（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/debug_pagetables.c:51
- **相关内核符号：** debugfs_create_dir

### pages

- **路径：** /sys/kernel/debug/<子系统>/pages
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pages（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:284
- **相关内核符号：** debugfs_create_dir

### pagetable

- **路径：** /sys/kernel/debug/<子系统>/pagetable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pagetable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/omap-iommu-debug.c:255
- **相关内核符号：** debugfs_create_file

### panel

- **路径：** /sys/kernel/debug/<子系统>/panel
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 panel（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/bridge/panel.c:203
- **相关内核符号：** debugfs_create_dir

### panicinfo

- **路径：** /sys/kernel/debug/<子系统>/panicinfo
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 panicinfo（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/cros_ec_debugfs.c:450
- **相关内核符号：** debugfs_create_blob

### paprd

- **路径：** /sys/kernel/debug/<子系统>/paprd
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 paprd（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1416
- **相关内核符号：** debugfs_create_bool

### param1

- **路径：** /sys/kernel/debug/<子系统>/param1
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 param1（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1106
- **相关内核符号：** debugfs_create_x64

### param2

- **路径：** /sys/kernel/debug/<子系统>/param2
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 param2（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1108
- **相关内核符号：** debugfs_create_x64

### param3

- **路径：** /sys/kernel/debug/<子系统>/param3
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 param3（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1110
- **相关内核符号：** debugfs_create_x64

### param4

- **路径：** /sys/kernel/debug/<子系统>/param4
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 param4（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1112
- **相关内核符号：** debugfs_create_x64

### parameter

- **路径：** /sys/kernel/debug/<子系统>/parameter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 parameter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/extcon/extcon-rtk-type-c.c:849
- **相关内核符号：** debugfs_create_file

### parameter

- **路径：** /sys/kernel/debug/<子系统>/parameter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 parameter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/phy/realtek/phy-rtk-usb2.c:857
- **相关内核符号：** debugfs_create_file

### parameter

- **路径：** /sys/kernel/debug/<子系统>/parameter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 parameter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/phy/realtek/phy-rtk-usb3.c:420
- **相关内核符号：** debugfs_create_file

### params

- **路径：** /sys/kernel/debug/<子系统>/params
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 params（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/spi-nor/debugfs.c:249
- **相关内核符号：** debugfs_create_file

### params

- **路径：** /sys/kernel/debug/<子系统>/params
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 params（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc2/debugfs.c:783
- **相关内核符号：** debugfs_create_file

### parser

- **路径：** /sys/kernel/debug/<子系统>/parser
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 parser（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:572
- **相关内核符号：** debugfs_create_dir

### parser_entries

- **路径：** /sys/kernel/debug/<子系统>/parser_entries
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 parser_entries（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:672
- **相关内核符号：** debugfs_create_file

### pat_memtype_list

- **路径：** /sys/kernel/debug/<子系统>/pat_memtype_list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pat_memtype_list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/pat/memtype.c:1041
- **相关内核符号：** debugfs_create_file

### path

- **路径：** /sys/kernel/debug/<子系统>/path
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 path（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2433
- **相关内核符号：** debugfs_create_file

### pattern_len

- **路径：** /sys/kernel/debug/<子系统>/pattern_len
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pattern_len（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:580
- **相关内核符号：** debugfs_create_u8

### pause

- **路径：** /sys/kernel/debug/<子系统>/pause
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pause（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:258
- **相关内核符号：** debugfs_create_dir

### pause_dialog

- **路径：** /sys/kernel/debug/<子系统>/pause_dialog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pause_dialog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1797
- **相关内核符号：** debugfs_create_file

### pb

- **路径：** /sys/kernel/debug/<子系统>/pb
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pb（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmf/tee-if.c:402
- **相关内核符号：** debugfs_create_dir

### pc_test

- **路径：** /sys/kernel/debug/<子系统>/pc_test
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pc_test（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/drivers/pcmtest.c:719
- **相关内核符号：** debugfs_create_u8

### pcb_version

- **路径：** /sys/kernel/debug/<子系统>/pcb_version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pcb_version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/sg2042-mcu.c:296
- **相关内核符号：** debugfs_create_file

### pch_ip_power_gating_status

- **路径：** /sys/kernel/debug/<子系统>/pch_ip_power_gating_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pch_ip_power_gating_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1363
- **相关内核符号：** debugfs_create_file

### pci

- **路径：** /sys/kernel/debug/<子系统>/pci
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pci（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/pci/pci_debug.c:213
- **相关内核符号：** debugfs_create_dir

### pciCfg

- **路径：** /sys/kernel/debug/<子系统>/pciCfg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pciCfg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6342
- **相关内核符号：** debugfs_create_file

### pcie

- **路径：** /sys/kernel/debug/<子系统>/pcie
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pcie（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/pci-tegra.c:2556
- **相关内核符号：** debugfs_create_dir

### pcie_stats

- **路径：** /sys/kernel/debug/<子系统>/pcie_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pcie_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:236
- **相关内核符号：** debugfs_create_file

### pcmtest

- **路径：** /sys/kernel/debug/<子系统>/pcmtest
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pcmtest（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/drivers/pcmtest.c:716
- **相关内核符号：** debugfs_create_dir

### pcode

- **路径：** /sys/kernel/debug/<子系统>/pcode
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pcode（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:648
- **相关内核符号：** debugfs_create_u32

### pdev_stats

- **路径：** /sys/kernel/debug/<子系统>/pdev_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pdev_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:939
- **相关内核符号：** debugfs_create_file

### pdev_stats

- **路径：** /sys/kernel/debug/<子系统>/pdev_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pdev_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1462
- **相关内核符号：** debugfs_create_file

### pdinfo

- **路径：** /sys/kernel/debug/<子系统>/pdinfo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pdinfo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/cros_ec_debugfs.c:499
- **相关内核符号：** debugfs_create_file

### peak_bw

- **路径：** /sys/kernel/debug/<子系统>/peak_bw
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peak_bw（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:164
- **相关内核符号：** debugfs_create_u32

### peak_bw

- **路径：** /sys/kernel/debug/<子系统>/peak_bw
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peak_bw（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:72
- **相关内核符号：** debugfs_create_u32

### peak_current

- **路径：** /sys/kernel/debug/<子系统>/peak_current
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peak_current（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/ucsi/debugfs.c:120
- **相关内核符号：** debugfs_create_file

### peer

- **路径：** /sys/kernel/debug/<子系统>/peer
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:628
- **相关内核符号：** debugfs_create_dir

### peer_db

- **路径：** /sys/kernel/debug/<子系统>/peer_db
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer_db（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1510
- **相关内核符号：** debugfs_create_file

### peer_db_mask

- **路径：** /sys/kernel/debug/<子系统>/peer_db_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer_db_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1513
- **相关内核符号：** debugfs_create_file

### peer_debug_trigger

- **路径：** /sys/kernel/debug/<子系统>/peer_debug_trigger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer_debug_trigger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:768
- **相关内核符号：** debugfs_create_file

### peer_pktlog

- **路径：** /sys/kernel/debug/<子系统>/peer_pktlog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer_pktlog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:867
- **相关内核符号：** debugfs_create_file

### peer_ps_state

- **路径：** /sys/kernel/debug/<子系统>/peer_ps_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer_ps_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:777
- **相关内核符号：** debugfs_create_file

### peer_ps_state

- **路径：** /sys/kernel/debug/<子系统>/peer_ps_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer_ps_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:880
- **相关内核符号：** debugfs_create_file

### peer_stats

- **路径：** /sys/kernel/debug/<子系统>/peer_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 peer_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2614
- **相关内核符号：** debugfs_create_file

### pending_async_subdevices

- **路径：** /sys/kernel/debug/<子系统>/pending_async_subdevices
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pending_async_subdevices（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-async.c:974
- **相关内核符号：** debugfs_create_file

### pending_events

- **路径：** /sys/kernel/debug/<子系统>/pending_events
- **类型：** debugfs（xul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pending_events（debugfs_create_xul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/atmel-mci.c:615
- **相关内核符号：** debugfs_create_xul

### pending_events

- **路径：** /sys/kernel/debug/<子系统>/pending_events
- **类型：** debugfs（xul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pending_events（debugfs_create_xul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/dw_mmc.c:181
- **相关内核符号：** debugfs_create_xul

### percpu_stats

- **路径：** /sys/kernel/debug/<子系统>/percpu_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 percpu_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/percpu-stats.c:228
- **相关内核符号：** debugfs_create_file

### perf

- **路径：** /sys/kernel/debug/<子系统>/perf
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 perf（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_perf.c:216
- **相关内核符号：** debugfs_create_file

### perf_mode

- **路径：** /sys/kernel/debug/<子系统>/perf_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 perf_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_core_perf.c:488
- **相关内核符号：** debugfs_create_file

### perf_state

- **路径：** /sys/kernel/debug/<子系统>/perf_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 perf_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3921
- **相关内核符号：** debugfs_create_file

### performance

- **路径：** /sys/kernel/debug/<子系统>/performance
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 performance（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:99
- **相关内核符号：** debugfs_create_file

### period

- **路径：** /sys/kernel/debug/<子系统>/period
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 period（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:488
- **相关内核符号：** debugfs_create_file

### periodic

- **路径：** /sys/kernel/debug/<子系统>/periodic
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 periodic（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/fotg210/fotg210-hcd.c:847
- **相关内核符号：** debugfs_create_file

### periodic

- **路径：** /sys/kernel/debug/<子系统>/periodic
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 periodic（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ehci-dbg.c:1036
- **相关内核符号：** debugfs_create_file

### periodic

- **路径：** /sys/kernel/debug/<子系统>/periodic
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 periodic（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ohci-dbg.c:771
- **相关内核符号：** debugfs_create_file

### perout_loopback

- **路径：** /sys/kernel/debug/<子系统>/perout_loopback
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 perout_loopback（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ptp/ptp_clock.c:458
- **相关内核符号：** debugfs_create_file

### pf

- **路径：** /sys/kernel/debug/<子系统>/pf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:548
- **相关内核符号：** debugfs_create_dir

### pf

- **路径：** /sys/kernel/debug/<子系统>/pf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_sriov_pf.c:184
- **相关内核符号：** debugfs_create_dir

### pfn

- **路径：** /sys/kernel/debug/<子系统>/pfn
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pfn（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/cec.c:514
- **相关内核符号：** debugfs_create_file

### pfs_dump

- **路径：** /sys/kernel/debug/<子系统>/pfs_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pfs_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/vsec_tpmi.c:543
- **相关内核符号：** debugfs_create_file

### phc_stats

- **路径：** /sys/kernel/debug/<子系统>/phc_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 phc_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amazon/ena/ena_debugfs.c:48
- **相关内核符号：** debugfs_create_file

### phy

- **路径：** /sys/kernel/debug/<子系统>/phy
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 phy（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/phy/phy-core.c:1279
- **相关内核符号：** debugfs_create_dir

### phy

- **路径：** /sys/kernel/debug/<子系统>/phy
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 phy（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/phy/realtek/phy-rtk-usb2.c:717
- **相关内核符号：** debugfs_create_dir

### phy

- **路径：** /sys/kernel/debug/<子系统>/phy
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 phy（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/phy/realtek/phy-rtk-usb3.c:351
- **相关内核符号：** debugfs_create_dir

### phy_down_cnt

- **路径：** /sys/kernel/debug/<子系统>/phy_down_cnt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 phy_down_cnt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4806
- **相关内核符号：** debugfs_create_dir

### phy_err

- **路径：** /sys/kernel/debug/<子系统>/phy_err
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 phy_err（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-debug.c:260
- **相关内核符号：** debugfs_create_file

### phy_id

- **路径：** /sys/kernel/debug/<子系统>/phy_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 phy_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4844
- **相关内核符号：** debugfs_create_file

### physmem

- **路径：** /sys/kernel/debug/<子系统>/physmem
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 physmem（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/memblock.c:2755
- **相关内核符号：** debugfs_create_file

### pid

- **路径：** /sys/kernel/debug/<子系统>/pid
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pid（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** virt/kvm/kvm_main.c:4169
- **相关内核符号：** debugfs_create_file

### pid

- **路径：** /sys/kernel/debug/<子系统>/pid
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pid（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:137
- **相关内核符号：** debugfs_create_u32

### pid

- **路径：** /sys/kernel/debug/<子系统>/pid
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pid（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:142
- **相关内核符号：** debugfs_create_u32

### pinctrl

- **路径：** /sys/kernel/debug/<子系统>/pinctrl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pinctrl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pinctrl/core.c:2028
- **相关内核符号：** debugfs_create_dir

### ping

- **路径：** /sys/kernel/debug/<子系统>/ping
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ping（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** samples/qmi/qmi_sample_client.c:493
- **相关内核符号：** debugfs_create_file

### pingroups

- **路径：** /sys/kernel/debug/<子系统>/pingroups
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pingroups（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pinctrl/core.c:2011
- **相关内核符号：** debugfs_create_file

### pins

- **路径：** /sys/kernel/debug/<子系统>/pins
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pins（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pinctrl/core.c:2009
- **相关内核符号：** debugfs_create_file

### pios

- **路径：** /sys/kernel/debug/<子系统>/pios
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pios（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1180
- **相关内核符号：** debugfs_create_file

### pkg_temp_thermal

- **路径：** /sys/kernel/debug/<子系统>/pkg_temp_thermal
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pkg_temp_thermal（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/x86_pkg_temp_thermal.c:83
- **相关内核符号：** debugfs_create_dir

### pkg_thres_interrupt

- **路径：** /sys/kernel/debug/<子系统>/pkg_thres_interrupt
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pkg_thres_interrupt（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/x86_pkg_temp_thermal.c:85
- **相关内核符号：** debugfs_create_u32

### pkg_thres_work

- **路径：** /sys/kernel/debug/<子系统>/pkg_thres_work
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pkg_thres_work（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/x86_pkg_temp_thermal.c:87
- **相关内核符号：** debugfs_create_u32

### pktlog_filter

- **路径：** /sys/kernel/debug/<子系统>/pktlog_filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pktlog_filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2599
- **相关内核符号：** debugfs_create_file

### pktlog_filter

- **路径：** /sys/kernel/debug/<子系统>/pktlog_filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pktlog_filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1498
- **相关内核符号：** debugfs_create_file

### platform_events

- **路径：** /sys/kernel/debug/<子系统>/platform_events
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 platform_events（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1387
- **相关内核符号：** debugfs_create_dir

### platform_temperature_control

- **路径：** /sys/kernel/debug/<子系统>/platform_temperature_control
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 platform_temperature_control（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/int340x_thermal/platform_temperature_control.c:266
- **相关内核符号：** debugfs_create_dir

### platform_version

- **路径：** /sys/kernel/debug/<子系统>/platform_version
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 platform_version（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:734
- **相关内核符号：** debugfs_create_u32

### playback

- **路径：** /sys/kernel/debug/<子系统>/playback
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 playback（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/renesas/rcar/debugfs.c:89
- **相关内核符号：** debugfs_create_file

### pll_status

- **路径：** /sys/kernel/debug/<子系统>/pll_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pll_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1380
- **相关内核符号：** debugfs_create_file

### plr

- **路径：** /sys/kernel/debug/<子系统>/plr
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 plr（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/plr_tpmi.c:291
- **相关内核符号：** debugfs_create_dir

### pm

- **路径：** /sys/kernel/debug/<子系统>/pm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/xilinx/zynqmp-debug.c:387
- **相关内核符号：** debugfs_create_file

### pm_debug

- **路径：** /sys/kernel/debug/<子系统>/pm_debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pm_debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm/mach-omap1/pm.c:495
- **相关内核符号：** debugfs_create_dir

### pm_debug

- **路径：** /sys/kernel/debug/<子系统>/pm_debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pm_debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm/mach-omap2/pm-debug.c:229
- **相关内核符号：** debugfs_create_dir

### pm_genpd

- **路径：** /sys/kernel/debug/<子系统>/pm_genpd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pm_genpd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3929
- **相关内核符号：** debugfs_create_dir

### pm_genpd_summary

- **路径：** /sys/kernel/debug/<子系统>/pm_genpd_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pm_genpd_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3931
- **相关内核符号：** debugfs_create_file

### pm_status

- **路径：** /sys/kernel/debug/<子系统>/pm_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pm_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_pm_dbgfs.c:34
- **相关内核符号：** debugfs_create_file

### pmap

- **路径：** /sys/kernel/debug/<子系统>/pmap
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pmap（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:561
- **相关内核符号：** debugfs_create_file

### pmb

- **路径：** /sys/kernel/debug/<子系统>/pmb
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pmb（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/sh/mm/pmb.c:853
- **相关内核符号：** debugfs_create_file

### pmbus

- **路径：** /sys/kernel/debug/<子系统>/pmbus
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pmbus（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/pmbus_core.c:3900
- **相关内核符号：** debugfs_create_dir

### pmbus_revision

- **路径：** /sys/kernel/debug/<子系统>/pmbus_revision
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pmbus_revision（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/pmbus_core.c:3720
- **相关内核符号：** debugfs_create_file

### pmbus_revision

- **路径：** /sys/kernel/debug/<子系统>/pmbus_revision
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pmbus_revision（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:370
- **相关内核符号：** debugfs_create_file

### pmc_atom

- **路径：** /sys/kernel/debug/<子系统>/pmc_atom
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pmc_atom（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/pmc_atom.c:338
- **相关内核符号：** debugfs_create_dir

### pmc_core

- **路径：** /sys/kernel/debug/<子系统>/pmc_core
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pmc_core（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1356
- **相关内核符号：** debugfs_create_dir

### pnd2_debug_addr

- **路径：** /sys/kernel/debug/<子系统>/pnd2_debug_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pnd2_debug_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/pnd2_edac.c:1450
- **相关内核符号：** debugfs_create_file

### pnd2_debug_results

- **路径：** /sys/kernel/debug/<子系统>/pnd2_debug_results
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pnd2_debug_results（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/pnd2_edac.c:1452
- **相关内核符号：** debugfs_create_blob

### pnd2_test

- **路径：** /sys/kernel/debug/<子系统>/pnd2_test
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pnd2_test（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/edac/pnd2_edac.c:1449
- **相关内核符号：** debugfs_create_dir

### pool_ctx

- **路径：** /sys/kernel/debug/<子系统>/pool_ctx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pool_ctx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2785
- **相关内核符号：** debugfs_create_file

### pool_limit_hit

- **路径：** /sys/kernel/debug/<子系统>/pool_limit_hit
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pool_limit_hit（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1749
- **相关内核符号：** debugfs_create_u64

### pool_size

- **路径：** /sys/kernel/debug/<子系统>/pool_size
- **类型：** debugfs（size_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pool_size（debugfs_create_size_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_accel/ktls_tx.c:905
- **相关内核符号：** debugfs_create_size_t

### pool_size_dma

- **路径：** /sys/kernel/debug/<子系统>/pool_size_dma
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pool_size_dma（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/pool.c:41
- **相关内核符号：** debugfs_create_ulong

### pool_size_dma32

- **路径：** /sys/kernel/debug/<子系统>/pool_size_dma32
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pool_size_dma32（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/pool.c:42
- **相关内核符号：** debugfs_create_ulong

### pool_size_kernel

- **路径：** /sys/kernel/debug/<子系统>/pool_size_kernel
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pool_size_kernel（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/dma/pool.c:43
- **相关内核符号：** debugfs_create_ulong

### pool_total_size

- **路径：** /sys/kernel/debug/<子系统>/pool_total_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pool_total_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1765
- **相关内核符号：** debugfs_create_file

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3929
- **相关内核符号：** debugfs_create_dir

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4857
- **相关内核符号：** debugfs_create_dir

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:524
- **相关内核符号：** debugfs_create_file

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:541
- **相关内核符号：** debugfs_create_file

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_msi_test.c:279
- **相关内核符号：** debugfs_create_file

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1492
- **相关内核符号：** debugfs_create_file

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_tool.c:1553
- **相关内核符号：** debugfs_create_file

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:171
- **相关内核符号：** debugfs_create_file

### port

- **路径：** /sys/kernel/debug/<子系统>/port
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_msi_test.c:294
- **相关内核符号：** debugfs_create_file_unsafe

### port_bandwidth

- **路径：** /sys/kernel/debug/<子系统>/port_bandwidth
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port_bandwidth（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/xhci-debugfs.c:732
- **相关内核符号：** debugfs_create_dir

### port_sel_mode

- **路径：** /sys/kernel/debug/<子系统>/port_sel_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port_sel_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lag/debugfs.c:172
- **相关内核符号：** debugfs_create_file

### port_status

- **路径：** /sys/kernel/debug/<子系统>/port_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/tps23861.c:545
- **相关内核符号：** debugfs_create_file

### port_test

- **路径：** /sys/kernel/debug/<子系统>/port_test
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 port_test（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/chipidea/debug.c:296
- **相关内核符号：** debugfs_create_file

### portcreate

- **路径：** /sys/kernel/debug/<子系统>/portcreate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 portcreate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wwan/wwan_hwsim.c:303
- **相关内核符号：** debugfs_create_file

### ports

- **路径：** /sys/kernel/debug/<子系统>/ports
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ports（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:308
- **相关内核符号：** debugfs_create_dir

### ports

- **路径：** /sys/kernel/debug/<子系统>/ports
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ports（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/xhci-debugfs.c:623
- **相关内核符号：** debugfs_create_dir

### ports

- **路径：** /sys/kernel/debug/<子系统>/ports
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ports（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/pci-tegra.c:2558
- **相关内核符号：** debugfs_create_file

### portsc

- **路径：** /sys/kernel/debug/<子系统>/portsc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 portsc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/xhci-debugfs.c:630
- **相关内核符号：** debugfs_create_file

### possible_severity

- **路径：** /sys/kernel/debug/<子系统>/possible_severity
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 possible_severity（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1412
- **相关内核符号：** debugfs_create_u32

### possible_states

- **路径：** /sys/kernel/debug/<子系统>/possible_states
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 possible_states（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1364
- **相关内核符号：** debugfs_create_file

### possible_status

- **路径：** /sys/kernel/debug/<子系统>/possible_status
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 possible_status（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1415
- **相关内核符号：** debugfs_create_u32

### power

- **路径：** /sys/kernel/debug/<子系统>/power
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 power（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/energy_model.c:95
- **相关内核符号：** debugfs_create_file

### power1_bad_fault_log

- **路径：** /sys/kernel/debug/<子系统>/power1_bad_fault_log
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 power1_bad_fault_log（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/ltc4282.c:1677
- **相关内核符号：** debugfs_create_file_unsafe

### power_cycles

- **路径：** /sys/kernel/debug/<子系统>/power_cycles
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 power_cycles（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/aquacomputer_d5next.c:1538
- **相关内核符号：** debugfs_create_file

### power_good_delay

- **路径：** /sys/kernel/debug/<子系统>/power_good_delay
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 power_good_delay（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:343
- **相关内核符号：** debugfs_create_file

### power_now

- **路径：** /sys/kernel/debug/<子系统>/power_now
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 power_now（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/greybus/svc.c:809
- **相关内核符号：** debugfs_create_file

### power_params

- **路径：** /sys/kernel/debug/<子系统>/power_params
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 power_params（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1858
- **相关内核符号：** debugfs_create_file

### powerclamp_calib

- **路径：** /sys/kernel/debug/<子系统>/powerclamp_calib
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 powerclamp_calib（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/intel_powerclamp.c:758
- **相关内核符号：** debugfs_create_file

### powergate

- **路径：** /sys/kernel/debug/<子系统>/powergate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 powergate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/tegra/pmc.c:3019
- **相关内核符号：** debugfs_create_file

### powerpc

- **路径：** /sys/kernel/debug/<子系统>/powerpc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 powerpc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/kdebugfs.c:11
- **相关内核符号：** debugfs_create_dir

### pp_hold

- **路径：** /sys/kernel/debug/<子系统>/pp_hold
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pp_hold（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/netdev.c:1150
- **相关内核符号：** debugfs_create_file

### ppe

- **路径：** /sys/kernel/debug/<子系统>/ppe
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ppe（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/airoha/airoha_ppe_debugfs.c:180
- **相关内核符号：** debugfs_create_dir

### ppe

- **路径：** /sys/kernel/debug/<子系统>/ppe
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ppe（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/qualcomm/ppe/ppe_debugfs.c:825
- **相关内核符号：** debugfs_create_dir

### prb

- **路径：** /sys/kernel/debug/<子系统>/prb
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prb（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/freescale/enetc/netc_blk_ctrl.c:309
- **相关内核符号：** debugfs_create_file

### preempt

- **路径：** /sys/kernel/debug/<子系统>/preempt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 preempt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:501
- **相关内核符号：** debugfs_create_file

### preempt_timeout_us

- **路径：** /sys/kernel/debug/<子系统>/preempt_timeout_us
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 preempt_timeout_us（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:318
- **相关内核符号：** debugfs_create_file_unsafe

### prefetch

- **路径：** /sys/kernel/debug/<子系统>/prefetch
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prefetch（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/mm/sc-debugfs.c:57
- **相关内核符号：** debugfs_create_file

### prefix

- **路径：** /sys/kernel/debug/<子系统>/prefix
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prefix（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:186
- **相关内核符号：** debugfs_create_file

### prefix_len

- **路径：** /sys/kernel/debug/<子系统>/prefix_len
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prefix_len（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:189
- **相关内核符号：** debugfs_create_file

### prev_dbg_uid0

- **路径：** /sys/kernel/debug/<子系统>/prev_dbg_uid0
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prev_dbg_uid0（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:352
- **相关内核符号：** debugfs_create_file

### prev_dbg_uid1

- **路径：** /sys/kernel/debug/<子系统>/prev_dbg_uid1
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prev_dbg_uid1（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:354
- **相关内核符号：** debugfs_create_file

### prev_dbg_uid2

- **路径：** /sys/kernel/debug/<子系统>/prev_dbg_uid2
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prev_dbg_uid2（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:356
- **相关内核符号：** debugfs_create_file

### prev_regs

- **路径：** /sys/kernel/debug/<子系统>/prev_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 prev_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:351
- **相关内核符号：** debugfs_create_file

### primary

- **路径：** /sys/kernel/debug/<子系统>/primary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 primary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lib/sd.c:457
- **相关内核符号：** debugfs_create_file

### printk

- **路径：** /sys/kernel/debug/<子系统>/printk
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 printk（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/printk/index.c:184
- **相关内核符号：** debugfs_create_dir

### probability

- **路径：** /sys/kernel/debug/<子系统>/probability
- **类型：** debugfs（ul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 probability（debugfs_create_ul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/fault-inject.c:244
- **相关内核符号：** debugfs_create_ul

### probe

- **路径：** /sys/kernel/debug/<子系统>/probe
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 probe（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/mtu3/mtu3_debugfs.c:332
- **相关内核符号：** debugfs_create_dir

### probe_points

- **路径：** /sys/kernel/debug/<子系统>/probe_points
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 probe_points（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:433
- **相关内核符号：** debugfs_create_file

### probe_points

- **路径：** /sys/kernel/debug/<子系统>/probe_points
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 probe_points（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/sof-client-probes.c:487
- **相关内核符号：** debugfs_create_file

### probe_points_available

- **路径：** /sys/kernel/debug/<子系统>/probe_points_available
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 probe_points_available（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/sof-client-probes.c:496
- **相关内核符号：** debugfs_create_file

### probe_points_disconnect

- **路径：** /sys/kernel/debug/<子系统>/probe_points_disconnect
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 probe_points_disconnect（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:434
- **相关内核符号：** debugfs_create_file

### probe_points_remove

- **路径：** /sys/kernel/debug/<子系统>/probe_points_remove
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 probe_points_remove（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/sof-client-probes.c:491
- **相关内核符号：** debugfs_create_file

### proc

- **路径：** /sys/kernel/debug/<子系统>/proc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 proc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/android/binder.c:7133
- **相关内核符号：** debugfs_create_dir

### proc

- **路径：** /sys/kernel/debug/<子系统>/proc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 proc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdkfd/kfd_debugfs.c:105
- **相关内核符号：** debugfs_create_dir

### proc_info

- **路径：** /sys/kernel/debug/<子系统>/proc_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 proc_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:368
- **相关内核符号：** debugfs_create_file

### product

- **路径：** /sys/kernel/debug/<子系统>/product
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 product（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/corsair-psu.c:761
- **相关内核符号：** debugfs_create_file

### product_id

- **路径：** /sys/kernel/debug/<子系统>/product_id
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 product_id（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/gyro/adis16136.c:150
- **相关内核符号：** debugfs_create_file_unsafe

### product_id

- **路径：** /sys/kernel/debug/<子系统>/product_id
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 product_id（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16400.c:286
- **相关内核符号：** debugfs_create_file_unsafe

### product_id

- **路径：** /sys/kernel/debug/<子系统>/product_id
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 product_id（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16460.c:136
- **相关内核符号：** debugfs_create_file_unsafe

### product_id

- **路径：** /sys/kernel/debug/<子系统>/product_id
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 product_id（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16475.c:286
- **相关内核符号：** debugfs_create_file_unsafe

### product_id

- **路径：** /sys/kernel/debug/<子系统>/product_id
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 product_id（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16480.c:319
- **相关内核符号：** debugfs_create_file_unsafe

### product_id

- **路径：** /sys/kernel/debug/<子系统>/product_id
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 product_id（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16550.c:403
- **相关内核符号：** debugfs_create_file_unsafe

### ps

- **路径：** /sys/kernel/debug/<子系统>/ps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/virtual/mac80211_hwsim.c:5824
- **相关内核符号：** debugfs_create_file

### ps_disabled

- **路径：** /sys/kernel/debug/<子系统>/ps_disabled
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ps_disabled（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2168
- **相关内核符号：** debugfs_create_u8

### ps_state_enable

- **路径：** /sys/kernel/debug/<子系统>/ps_state_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ps_state_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2640
- **相关内核符号：** debugfs_create_file

### ps_state_enable

- **路径：** /sys/kernel/debug/<子系统>/ps_state_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ps_state_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1518
- **相关内核符号：** debugfs_create_file

### ps_timekeeper_enable

- **路径：** /sys/kernel/debug/<子系统>/ps_timekeeper_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ps_timekeeper_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1523
- **相关内核符号：** debugfs_create_file

### psample

- **路径：** /sys/kernel/debug/<子系统>/psample
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psample（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:210
- **相关内核符号：** debugfs_create_dir

### psci

- **路径：** /sys/kernel/debug/<子系统>/psci
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psci（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/psci/psci.c:484
- **相关内核符号：** debugfs_create_file

### pscmd

- **路径：** /sys/kernel/debug/<子系统>/pscmd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pscmd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:159
- **相关内核符号：** debugfs_create_file

### pseudo_lock_measure

- **路径：** /sys/kernel/debug/<子系统>/pseudo_lock_measure
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pseudo_lock_measure（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/resctrl/pseudo_lock.c:866
- **相关内核符号：** debugfs_create_file

### psmi_capture_addr

- **路径：** /sys/kernel/debug/<子系统>/psmi_capture_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psmi_capture_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_psmi.c:270
- **相关内核符号：** debugfs_create_file

### psmi_capture_region_mask

- **路径：** /sys/kernel/debug/<子系统>/psmi_capture_region_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psmi_capture_region_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_psmi.c:274
- **相关内核符号：** debugfs_create_file

### psmi_capture_size

- **路径：** /sys/kernel/debug/<子系统>/psmi_capture_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psmi_capture_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_psmi.c:278
- **相关内核符号：** debugfs_create_file

### psmode

- **路径：** /sys/kernel/debug/<子系统>/psmode
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psmode（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:157
- **相关内核符号：** debugfs_create_u8

### pson_residency_usec

- **路径：** /sys/kernel/debug/<子系统>/pson_residency_usec
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pson_residency_usec（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1422
- **相关内核符号：** debugfs_create_file

### psp_rereg

- **路径：** /sys/kernel/debug/<子系统>/psp_rereg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psp_rereg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psp.c:223
- **相关内核符号：** debugfs_create_file

### psp_spirom_dump

- **路径：** /sys/kernel/debug/<子系统>/psp_spirom_dump
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psp_spirom_dump（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_psp.c:4444
- **相关内核符号：** debugfs_create_file_size

### psr_capability

- **路径：** /sys/kernel/debug/<子系统>/psr_capability
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psr_capability（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3544
- **相关内核符号：** debugfs_create_file_unsafe

### psr_residency

- **路径：** /sys/kernel/debug/<子系统>/psr_residency
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psr_residency（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3546
- **相关内核符号：** debugfs_create_file_unsafe

### psr_state

- **路径：** /sys/kernel/debug/<子系统>/psr_state
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psr_state（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3545
- **相关内核符号：** debugfs_create_file_unsafe

### pss_info

- **路径：** /sys/kernel/debug/<子系统>/pss_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pss_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/telemetry/debugfs.c:933
- **相关内核符号：** debugfs_create_file

### pss_state

- **路径：** /sys/kernel/debug/<子系统>/pss_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pss_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/pmc_atom.c:344
- **相关内核符号：** debugfs_create_file

### pss_trace_verbosity

- **路径：** /sys/kernel/debug/<子系统>/pss_trace_verbosity
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pss_trace_verbosity（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/telemetry/debugfs.c:941
- **相关内核符号：** debugfs_create_file

### psstate

- **路径：** /sys/kernel/debug/<子系统>/psstate
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 psstate（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:173
- **相关内核符号：** debugfs_create_u8

### pstore

- **路径：** /sys/kernel/debug/<子系统>/pstore
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pstore（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/pstore/ftrace.c:137
- **相关内核符号：** debugfs_create_dir

### pulse_period

- **路径：** /sys/kernel/debug/<子系统>/pulse_period
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pulse_period（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:582
- **相关内核符号：** debugfs_create_u32

### pulse_power

- **路径：** /sys/kernel/debug/<子系统>/pulse_power
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pulse_power（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:586
- **相关内核符号：** debugfs_create_u16

### pulse_width

- **路径：** /sys/kernel/debug/<子系统>/pulse_width
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pulse_width（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:584
- **相关内核符号：** debugfs_create_u16

### punit_atom

- **路径：** /sys/kernel/debug/<子系统>/punit_atom
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 punit_atom（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/platform/atom/punit_atom_debug.c:112
- **相关内核符号：** debugfs_create_dir

### pwm

- **路径：** /sys/kernel/debug/<子系统>/pwm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pwm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pwm/core.c:2738
- **相关内核符号：** debugfs_create_file

### pwrmon

- **路径：** /sys/kernel/debug/<子系统>/pwrmon
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pwrmon（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/greybus/svc.c:768
- **相关内核符号：** debugfs_create_dir

### pwrseq

- **路径：** /sys/kernel/debug/<子系统>/pwrseq
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pwrseq（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/power/sequencing/core.c:1092
- **相关内核符号：** debugfs_create_file

### pwrsrc

- **路径：** /sys/kernel/debug/<子系统>/pwrsrc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pwrsrc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/bytcrc_pwrsrc.c:228
- **相关内核符号：** debugfs_create_file

### pxp

- **路径：** /sys/kernel/debug/<子系统>/pxp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pxp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/pxp/intel_pxp_debugfs.c:82
- **相关内核符号：** debugfs_create_dir

### pxp

- **路径：** /sys/kernel/debug/<子系统>/pxp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 pxp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_pxp_debugfs.c:122
- **相关内核符号：** debugfs_create_dir

### q

- **路径：** /sys/kernel/debug/<子系统>/q
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 q（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/amd/ptdma/ptdma-debugfs.c:137
- **相关内核符号：** debugfs_create_dir

### q

- **路径：** /sys/kernel/debug/<子系统>/q
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 q（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:130
- **相关内核符号：** debugfs_create_dir

### q

- **路径：** /sys/kernel/debug/<子系统>/q
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 q（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:137
- **相关内核符号：** debugfs_create_dir

### q_base_pa

- **路径：** /sys/kernel/debug/<子系统>/q_base_pa
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 q_base_pa（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:124
- **相关内核符号：** debugfs_create_x64

### q_base_pa

- **路径：** /sys/kernel/debug/<子系统>/q_base_pa
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 q_base_pa（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:130
- **相关内核符号：** debugfs_create_x64

### q_size

- **路径：** /sys/kernel/debug/<子系统>/q_size
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 q_size（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:125
- **相关内核符号：** debugfs_create_x32

### q_size

- **路径：** /sys/kernel/debug/<子系统>/q_size
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 q_size（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:131
- **相关内核符号：** debugfs_create_x32

### qcom_aoss

- **路径：** /sys/kernel/debug/<子系统>/qcom_aoss
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qcom_aoss（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/qcom_aoss.c:564
- **相关内核符号：** debugfs_create_dir

### qcom_cpr

- **路径：** /sys/kernel/debug/<子系统>/qcom_cpr
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qcom_cpr（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/qcom/cpr.c:1584
- **相关内核符号：** debugfs_create_dir

### qcom_rpm_master_stats

- **路径：** /sys/kernel/debug/<子系统>/qcom_rpm_master_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qcom_rpm_master_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/rpm_master_stats.c:85
- **相关内核符号：** debugfs_create_dir

### qcom_socinfo

- **路径：** /sys/kernel/debug/<子系统>/qcom_socinfo
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qcom_socinfo（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:616
- **相关内核符号：** debugfs_create_dir

### qcom_stats

- **路径：** /sys/kernel/debug/<子系统>/qcom_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qcom_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/qcom_stats.c:342
- **相关内核符号：** debugfs_create_dir

### qdio

- **路径：** /sys/kernel/debug/<子系统>/qdio
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qdio（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/cio/qdio_debug.c:318
- **相关内核符号：** debugfs_create_dir

### qeth

- **路径：** /sys/kernel/debug/<子系统>/qeth
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qeth（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/net/qeth_core_main.c:7108
- **相关内核符号：** debugfs_create_dir

### qheads

- **路径：** /sys/kernel/debug/<子系统>/qheads
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qheads（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/chipidea/debug.c:297
- **相关内核符号：** debugfs_create_file

### qi_congested

- **路径：** /sys/kernel/debug/<子系统>/qi_congested
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qi_congested（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:40
- **相关内核符号：** debugfs_create_file

### qid

- **路径：** /sys/kernel/debug/<子系统>/qid
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qid（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:143
- **相关内核符号：** debugfs_create_u32

### qm

- **路径：** /sys/kernel/debug/<子系统>/qm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1145
- **相关内核符号：** debugfs_create_dir

### qm_state

- **路径：** /sys/kernel/debug/<子系统>/qm_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qm_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1150
- **相关内核符号：** debugfs_create_file

### qmi_sample

- **路径：** /sys/kernel/debug/<子系统>/qmi_sample
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qmi_sample（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** samples/qmi/qmi_sample_client.c:581
- **相关内核符号：** debugfs_create_dir

### qmss

- **路径：** /sys/kernel/debug/<子系统>/qmss
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qmss（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/knav_qmss_queue.c:1871
- **相关内核符号：** debugfs_create_file

### qp_stats

- **路径：** /sys/kernel/debug/<子系统>/qp_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qp_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1177
- **相关内核符号：** debugfs_create_file

### qps

- **路径：** /sys/kernel/debug/<子系统>/qps
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qps（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/cxgb4/device.c:730
- **相关内核符号：** debugfs_create_file_size

### qsize

- **路径：** /sys/kernel/debug/<子系统>/qsize
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qsize（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2781
- **相关内核符号：** debugfs_create_file

### qsize

- **路径：** /sys/kernel/debug/<子系统>/qsize
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qsize（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2769
- **相关内核符号：** debugfs_create_file_aux_num

### qspl_head_spins

- **路径：** /sys/kernel/debug/<子系统>/qspl_head_spins
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_head_spins（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:982
- **相关内核符号：** debugfs_create_file

### qspl_pv_prod_head

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_prod_head
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_prod_head（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:993
- **相关内核符号：** debugfs_create_file

### qspl_pv_sleepy_lock

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_sleepy_lock
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_sleepy_lock（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:987
- **相关内核符号：** debugfs_create_file

### qspl_pv_sleepy_lock_factor

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_sleepy_lock_factor
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_sleepy_lock_factor（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:990
- **相关内核符号：** debugfs_create_file

### qspl_pv_sleepy_lock_interval_ns

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_sleepy_lock_interval_ns
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_sleepy_lock_interval_ns（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:989
- **相关内核符号：** debugfs_create_file

### qspl_pv_sleepy_lock_sticky

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_sleepy_lock_sticky
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_sleepy_lock_sticky（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:988
- **相关内核符号：** debugfs_create_file

### qspl_pv_spin_on_preempted_owner

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_spin_on_preempted_owner
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_spin_on_preempted_owner（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:986
- **相关内核符号：** debugfs_create_file

### qspl_pv_yield_allow_steal

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_yield_allow_steal
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_yield_allow_steal（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:985
- **相关内核符号：** debugfs_create_file

### qspl_pv_yield_owner

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_yield_owner
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_yield_owner（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:984
- **相关内核符号：** debugfs_create_file

### qspl_pv_yield_prev

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_yield_prev
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_yield_prev（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:991
- **相关内核符号：** debugfs_create_file

### qspl_pv_yield_sleepy_owner

- **路径：** /sys/kernel/debug/<子系统>/qspl_pv_yield_sleepy_owner
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_pv_yield_sleepy_owner（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:992
- **相关内核符号：** debugfs_create_file

### qspl_remote_steal_spins

- **路径：** /sys/kernel/debug/<子系统>/qspl_remote_steal_spins
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_remote_steal_spins（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:981
- **相关内核符号：** debugfs_create_file

### qspl_steal_spins

- **路径：** /sys/kernel/debug/<子系统>/qspl_steal_spins
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qspl_steal_spins（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/lib/qspinlock.c:980
- **相关内核符号：** debugfs_create_file

### qtype

- **路径：** /sys/kernel/debug/<子系统>/qtype
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 qtype（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:144
- **相关内核符号：** debugfs_create_u32

### queAcc

- **路径：** /sys/kernel/debug/<子系统>/queAcc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queAcc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6356
- **相关内核符号：** debugfs_create_file

### queInfo

- **路径：** /sys/kernel/debug/<子系统>/queInfo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queInfo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6352
- **相关内核符号：** debugfs_create_file

### queries_failed

- **路径：** /sys/kernel/debug/<子系统>/queries_failed
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queries_failed（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_heartbeat_dbgfs.c:208
- **相关内核符号：** debugfs_create_file

### queries_sent

- **路径：** /sys/kernel/debug/<子系统>/queries_sent
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queries_sent（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_heartbeat_dbgfs.c:206
- **相关内核符号：** debugfs_create_file

### queue

- **路径：** /sys/kernel/debug/<子系统>/queue
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/netronome/nfp/nfp_net_debugfs.c:145
- **相关内核符号：** debugfs_create_dir

### queue

- **路径：** /sys/kernel/debug/<子系统>/queue
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:688
- **相关内核符号：** debugfs_create_dir

### queue

- **路径：** /sys/kernel/debug/<子系统>/queue
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:995
- **相关内核符号：** debugfs_create_file

### queue

- **路径：** /sys/kernel/debug/<子系统>/queue
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:508
- **相关内核符号：** debugfs_create_file

### queue

- **路径：** /sys/kernel/debug/<子系统>/queue
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:696
- **相关内核符号：** debugfs_create_file

### queue

- **路径：** /sys/kernel/debug/<子系统>/queue
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/atmel_usba_udc.c:210
- **相关内核符号：** debugfs_create_file

### queue_reset

- **路径：** /sys/kernel/debug/<子系统>/queue_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/netdev.c:1152
- **相关内核符号：** debugfs_create_file

### queue_working_time

- **路径：** /sys/kernel/debug/<子系统>/queue_working_time
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queue_working_time（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:366
- **相关内核符号：** debugfs_create_file

### queued

- **路径：** /sys/kernel/debug/<子系统>/queued
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queued（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/qaic/qaic_debugfs.c:117
- **相关内核符号：** debugfs_create_file

### queues

- **路径：** /sys/kernel/debug/<子系统>/queues
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 queues（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/pxa27x_udc.c:212
- **相关内核符号：** debugfs_create_file

### quiet_period

- **路径：** /sys/kernel/debug/<子系统>/quiet_period
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 quiet_period（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2603
- **相关内核符号：** debugfs_create_file

### quirk_simultaneous_discovery

- **路径：** /sys/kernel/debug/<子系统>/quirk_simultaneous_discovery
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 quirk_simultaneous_discovery（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1258
- **相关内核符号：** debugfs_create_file

### quirk_strict_duplicate_filter

- **路径：** /sys/kernel/debug/<子系统>/quirk_strict_duplicate_filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 quirk_strict_duplicate_filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1255
- **相关内核符号：** debugfs_create_file

### quirks

- **路径：** /sys/kernel/debug/<子系统>/quirks
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 quirks（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:392
- **相关内核符号：** debugfs_create_x32

### r100_cp_csq_fifo

- **路径：** /sys/kernel/debug/<子系统>/r100_cp_csq_fifo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r100_cp_csq_fifo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/r100.c:3097
- **相关内核符号：** debugfs_create_file

### r100_cp_ring_info

- **路径：** /sys/kernel/debug/<子系统>/r100_cp_ring_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r100_cp_ring_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/r100.c:3095
- **相关内核符号：** debugfs_create_file

### r100_mc_info

- **路径：** /sys/kernel/debug/<子系统>/r100_mc_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r100_mc_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/r100.c:3107
- **相关内核符号：** debugfs_create_file

### r100_rbbm_info

- **路径：** /sys/kernel/debug/<子系统>/r100_rbbm_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r100_rbbm_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/r100.c:3085
- **相关内核符号：** debugfs_create_file

### r2_emul_stats

- **路径：** /sys/kernel/debug/<子系统>/r2_emul_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r2_emul_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/mips-r2-to-r6-emul.c:2354
- **相关内核符号：** debugfs_create_file

### r2_emul_stats_clear

- **路径：** /sys/kernel/debug/<子系统>/r2_emul_stats_clear
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r2_emul_stats_clear（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/mips-r2-to-r6-emul.c:2356
- **相关内核符号：** debugfs_create_file

### r420_pipes_info

- **路径：** /sys/kernel/debug/<子系统>/r420_pipes_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r420_pipes_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/r420.c:498
- **相关内核符号：** debugfs_create_file

### r600_mc_info

- **路径：** /sys/kernel/debug/<子系统>/r600_mc_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 r600_mc_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/r600.c:4363
- **相关内核符号：** debugfs_create_file

### radar_trigger

- **路径：** /sys/kernel/debug/<子系统>/radar_trigger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radar_trigger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:588
- **相关内核符号：** debugfs_create_file

### radar_trigger

- **路径：** /sys/kernel/debug/<子系统>/radar_trigger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radar_trigger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1265
- **相关内核符号：** debugfs_create_file

### radar_trigger

- **路径：** /sys/kernel/debug/<子系统>/radar_trigger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radar_trigger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:882
- **相关内核符号：** debugfs_create_file

### radeon_fence_info

- **路径：** /sys/kernel/debug/<子系统>/radeon_fence_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radeon_fence_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_fence.c:953
- **相关内核符号：** debugfs_create_file

### radeon_gem_info

- **路径：** /sys/kernel/debug/<子系统>/radeon_gem_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radeon_gem_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_gem.c:906
- **相关内核符号：** debugfs_create_file

### radeon_gpu_reset

- **路径：** /sys/kernel/debug/<子系统>/radeon_gpu_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radeon_gpu_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_fence.c:951
- **相关内核符号：** debugfs_create_file

### radeon_gtt

- **路径：** /sys/kernel/debug/<子系统>/radeon_gtt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radeon_gtt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_ttm.c:897
- **相关内核符号：** debugfs_create_file

### radeon_pm_info

- **路径：** /sys/kernel/debug/<子系统>/radeon_pm_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radeon_pm_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_pm.c:1959
- **相关内核符号：** debugfs_create_file

### radeon_sa_info

- **路径：** /sys/kernel/debug/<子系统>/radeon_sa_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radeon_sa_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_ib.c:314
- **相关内核符号：** debugfs_create_file

### radeon_vram

- **路径：** /sys/kernel/debug/<子系统>/radeon_vram
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radeon_vram（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_ttm.c:895
- **相关内核符号：** debugfs_create_file

### radix

- **路径：** /sys/kernel/debug/<子系统>/radix
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 radix（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kvm/book3s_64_mmu_radix.c:1449
- **相关内核符号：** debugfs_create_file

### ramdisk_pages

- **路径：** /sys/kernel/debug/<子系统>/ramdisk_pages
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ramdisk_pages（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/brd.c:413
- **相关内核符号：** debugfs_create_dir

### random_address

- **路径：** /sys/kernel/debug/<子系统>/random_address
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 random_address（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1204
- **相关内核符号：** debugfs_create_file

### range

- **路径：** /sys/kernel/debug/<子系统>/range
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 range（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:601
- **相关内核符号：** debugfs_create_file

### ranges

- **路径：** /sys/kernel/debug/<子系统>/ranges
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ranges（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:178
- **相关内核符号：** debugfs_create_dir

### rap_test

- **路径：** /sys/kernel/debug/<子系统>/rap_test
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rap_test（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_rap.c:124
- **相关内核符号：** debugfs_create_file

### ras

- **路径：** /sys/kernel/debug/<子系统>/ras
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ras/debugfs.c:64
- **相关内核符号：** debugfs_create_dir

### ras

- **路径：** /sys/kernel/debug/<子系统>/ras
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3978
- **相关内核符号：** debugfs_create_file

### ras_ctrl

- **路径：** /sys/kernel/debug/<子系统>/ras_ctrl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_ctrl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2032
- **相关内核符号：** debugfs_create_file

### ras_eeprom_reset

- **路径：** /sys/kernel/debug/<子系统>/ras_eeprom_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_eeprom_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2034
- **相关内核符号：** debugfs_create_file

### ras_eeprom_size

- **路径：** /sys/kernel/debug/<子系统>/ras_eeprom_size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_eeprom_size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2041
- **相关内核符号：** debugfs_create_file

### ras_eeprom_table

- **路径：** /sys/kernel/debug/<子系统>/ras_eeprom_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_eeprom_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2043
- **相关内核符号：** debugfs_create_file

### ras_enabled

- **路径：** /sys/kernel/debug/<子系统>/ras_enabled
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_enabled（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2040
- **相关内核符号：** debugfs_create_x32

### ras_hw_enabled

- **路径：** /sys/kernel/debug/<子系统>/ras_hw_enabled
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_hw_enabled（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2039
- **相关内核符号：** debugfs_create_x32

### ras_log

- **路径：** /sys/kernel/debug/<子系统>/ras_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6115
- **相关内核符号：** debugfs_create_file

### ras_num_recs

- **路径：** /sys/kernel/debug/<子系统>/ras_num_recs
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ras_num_recs（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ras.c:2038
- **相关内核符号：** debugfs_create_u32

### rasdes_debug

- **路径：** /sys/kernel/debug/<子系统>/rasdes_debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rasdes_debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/dwc/pcie-designware-debugfs.c:590
- **相关内核符号：** debugfs_create_dir

### rasdes_err_inj

- **路径：** /sys/kernel/debug/<子系统>/rasdes_err_inj
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rasdes_err_inj（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/dwc/pcie-designware-debugfs.c:591
- **相关内核符号：** debugfs_create_dir

### rasdes_event_counter

- **路径：** /sys/kernel/debug/<子系统>/rasdes_event_counter
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rasdes_event_counter（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pci/controller/dwc/pcie-designware-debugfs.c:592
- **相关内核符号：** debugfs_create_dir

### rate

- **路径：** /sys/kernel/debug/<子系统>/rate
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/tegra/clk-dfll.c:1376
- **相关内核符号：** debugfs_create_file_unsafe

### rate

- **路径：** /sys/kernel/debug/<子系统>/rate
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:218
- **相关内核符号：** debugfs_create_u32

### rate_hz

- **路径：** /sys/kernel/debug/<子系统>/rate_hz
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_hz（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:87
- **相关内核符号：** debugfs_create_ulong

### rate_nodes

- **路径：** /sys/kernel/debug/<子系统>/rate_nodes
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_nodes（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:347
- **相关内核符号：** debugfs_create_dir

### rate_parent

- **路径：** /sys/kernel/debug/<子系统>/rate_parent
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_parent（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:426
- **相关内核符号：** debugfs_create_file

### rate_parent

- **路径：** /sys/kernel/debug/<子系统>/rate_parent
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_parent（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:1303
- **相关内核符号：** debugfs_create_file

### rate_scale_data

- **路径：** /sys/kernel/debug/<子系统>/rate_scale_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_scale_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/4965-rs.c:2751
- **相关内核符号：** debugfs_create_file

### rate_scale_data

- **路径：** /sys/kernel/debug/<子系统>/rate_scale_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_scale_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/rs.c:3248
- **相关内核符号：** debugfs_create_file

### rate_scale_table

- **路径：** /sys/kernel/debug/<子系统>/rate_scale_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_scale_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/4965-rs.c:2747
- **相关内核符号：** debugfs_create_file

### rate_scale_table

- **路径：** /sys/kernel/debug/<子系统>/rate_scale_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_scale_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/rs.c:3244
- **相关内核符号：** debugfs_create_file

### rate_scale_table

- **路径：** /sys/kernel/debug/<子系统>/rate_scale_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_scale_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/rs.c:4072
- **相关内核符号：** debugfs_create_file

### rate_stats_table

- **路径：** /sys/kernel/debug/<子系统>/rate_stats_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_stats_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/3945-rs.c:847
- **相关内核符号：** debugfs_create_file

### rate_stats_table

- **路径：** /sys/kernel/debug/<子系统>/rate_stats_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_stats_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/4965-rs.c:2749
- **相关内核符号：** debugfs_create_file

### rate_stats_table

- **路径：** /sys/kernel/debug/<子系统>/rate_stats_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_stats_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/rs.c:3246
- **相关内核符号：** debugfs_create_file

### rate_stats_table

- **路径：** /sys/kernel/debug/<子系统>/rate_stats_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_stats_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/rs.c:4074
- **相关内核符号：** debugfs_create_file

### rate_units

- **路径：** /sys/kernel/debug/<子系统>/rate_units
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rate_units（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1380
- **相关内核符号：** debugfs_create_u32

### raw

- **路径：** /sys/kernel/debug/<子系统>/raw
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 raw（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1241
- **相关内核符号：** debugfs_create_dir

### raw

- **路径：** /sys/kernel/debug/<子系统>/raw
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 raw（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/wilco_ec/debugfs.c:254
- **相关内核符号：** debugfs_create_file

### raw_allow_all

- **路径：** /sys/kernel/debug/<子系统>/raw_allow_all
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 raw_allow_all（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cxl/core/mbox.c:1557
- **相关内核符号：** debugfs_create_bool

### raw_data

- **路径：** /sys/kernel/debug/<子系统>/raw_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 raw_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/input/touchscreen/edt-ft5x06.c:826
- **相关内核符号：** debugfs_create_file

### raw_device_family

- **路径：** /sys/kernel/debug/<子系统>/raw_device_family
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 raw_device_family（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:690
- **相关内核符号：** debugfs_create_x32

### raw_device_number

- **路径：** /sys/kernel/debug/<子系统>/raw_device_number
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 raw_device_number（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:693
- **相关内核符号：** debugfs_create_x32

### raw_version

- **路径：** /sys/kernel/debug/<子系统>/raw_version
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 raw_version（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:748
- **相关内核符号：** debugfs_create_u32

### rawmsg

- **路径：** /sys/kernel/debug/<子系统>/rawmsg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rawmsg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/dlm/debug_fs.c:752
- **相关内核符号：** debugfs_create_file

### rbtree

- **路径：** /sys/kernel/debug/<子系统>/rbtree
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rbtree（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regcache-rbtree.c:180
- **相关内核符号：** debugfs_create_file

### rc_stats

- **路径：** /sys/kernel/debug/<子系统>/rc_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rc_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/rc80211_minstrel_ht_debugfs.c:330
- **相关内核符号：** debugfs_create_file

### rc_stats_csv

- **路径：** /sys/kernel/debug/<子系统>/rc_stats_csv
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rc_stats_csv（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/rc80211_minstrel_ht_debugfs.c:332
- **相关内核符号：** debugfs_create_file

### rcds

- **路径：** /sys/kernel/debug/<子系统>/rcds
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rcds（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1179
- **相关内核符号：** debugfs_create_file

### rd_ch_cnt

- **路径：** /sys/kernel/debug/<子系统>/rd_ch_cnt
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rd_ch_cnt（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dw-edma/dw-edma-v0-debugfs.c:289
- **相关内核符号：** debugfs_create_u16

### rd_ch_cnt

- **路径：** /sys/kernel/debug/<子系统>/rd_ch_cnt
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rd_ch_cnt（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dw-edma/dw-hdma-v0-debugfs.c:167
- **相关内核符号：** debugfs_create_u16

### rdesc

- **路径：** /sys/kernel/debug/<子系统>/rdesc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rdesc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-debug.c:3809
- **相关内核符号：** debugfs_create_file

### rds_blckcnt

- **路径：** /sys/kernel/debug/<子系统>/rds_blckcnt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rds_blckcnt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/radio/radio-si476x.c:1344
- **相关内核符号：** debugfs_create_file

### readAppInjErr

- **路径：** /sys/kernel/debug/<子系统>/readAppInjErr
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 readAppInjErr（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6176
- **相关内核符号：** debugfs_create_file_aux_num

### readGuardInjErr

- **路径：** /sys/kernel/debug/<子系统>/readGuardInjErr
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 readGuardInjErr（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6171
- **相关内核符号：** debugfs_create_file_aux_num

### readRefInjErr

- **路径：** /sys/kernel/debug/<子系统>/readRefInjErr
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 readRefInjErr（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6180
- **相关内核符号：** debugfs_create_file_aux_num

### read_buffer

- **路径：** /sys/kernel/debug/<子系统>/read_buffer
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 read_buffer（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:352
- **相关内核符号：** debugfs_create_file

### ready

- **路径：** /sys/kernel/debug/<子系统>/ready
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ready（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_msi_test.c:301
- **相关内核符号：** debugfs_create_file_unsafe

### rec_fail_cnt

- **路径：** /sys/kernel/debug/<子系统>/rec_fail_cnt
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rec_fail_cnt（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-npcm7xx.c:2487
- **相关内核符号：** debugfs_create_u64

### rec_succ_cnt

- **路径：** /sys/kernel/debug/<子系统>/rec_succ_cnt
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rec_succ_cnt（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-npcm7xx.c:2486
- **相关内核符号：** debugfs_create_u64

### record_ftrace

- **路径：** /sys/kernel/debug/<子系统>/record_ftrace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 record_ftrace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/pstore/ftrace.c:141
- **相关内核符号：** debugfs_create_file

### recovery

- **路径：** /sys/kernel/debug/<子系统>/recovery
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 recovery（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/remoteproc_debugfs.c:409
- **相关内核符号：** debugfs_create_file

### recv

- **路径：** /sys/kernel/debug/<子系统>/recv
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 recv（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-debug.c:184
- **相关内核符号：** debugfs_create_file

### reduced_tpc

- **路径：** /sys/kernel/debug/<子系统>/reduced_tpc
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reduced_tpc（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/rs.c:4080
- **相关内核符号：** debugfs_create_u8

### ref_tracker

- **路径：** /sys/kernel/debug/<子系统>/ref_tracker
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ref_tracker（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/ref_tracker.c:530
- **相关内核符号：** debugfs_create_dir

### reg_addr

- **路径：** /sys/kernel/debug/<子系统>/reg_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reg_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2554
- **相关内核符号：** debugfs_create_file

### reg_addr

- **路径：** /sys/kernel/debug/<子系统>/reg_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reg_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1816
- **相关内核符号：** debugfs_create_file

### reg_contents

- **路径：** /sys/kernel/debug/<子系统>/reg_contents
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reg_contents（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/tegra/soctherm.c:1463
- **相关内核符号：** debugfs_create_file

### reg_dump

- **路径：** /sys/kernel/debug/<子系统>/reg_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reg_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1819
- **相关内核符号：** debugfs_create_file

### reg_ops

- **路径：** /sys/kernel/debug/<子系统>/reg_ops
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reg_ops（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/intel/ixgbe/ixgbe_debugfs.c:197
- **相关内核符号：** debugfs_create_file

### reg_value

- **路径：** /sys/kernel/debug/<子系统>/reg_value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reg_value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2557
- **相关内核符号：** debugfs_create_file

### reg_write

- **路径：** /sys/kernel/debug/<子系统>/reg_write
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reg_write（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1825
- **相关内核符号：** debugfs_create_file

### regcache_dump

- **路径：** /sys/kernel/debug/<子系统>/regcache_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regcache_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/emif.c:146
- **相关内核符号：** debugfs_create_file

### regdump

- **路径：** /sys/kernel/debug/<子系统>/regdump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regdump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mhi/host/debugfs.c:392
- **相关内核符号：** debugfs_create_file

### regdump

- **路径：** /sys/kernel/debug/<子系统>/regdump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regdump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1425
- **相关内核符号：** debugfs_create_file

### regdump

- **路径：** /sys/kernel/debug/<子系统>/regdump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regdump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/musb/musb_debugfs.c:331
- **相关内核符号：** debugfs_create_file

### regdump

- **路径：** /sys/kernel/debug/<子系统>/regdump
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regdump（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/bcm/clk-bcm2835.c:414
- **相关内核符号：** debugfs_create_regset32

### regdump

- **路径：** /sys/kernel/debug/<子系统>/regdump
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regdump（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc2/debugfs.c:801
- **相关内核符号：** debugfs_create_regset32

### regdump

- **路径：** /sys/kernel/debug/<子系统>/regdump
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regdump（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc3/debugfs.c:1019
- **相关内核符号：** debugfs_create_regset32

### regdump

- **路径：** /sys/kernel/debug/<子系统>/regdump
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regdump（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/musb/musb_dsps.c:421
- **相关内核符号：** debugfs_create_regset32

### regidx

- **路径：** /sys/kernel/debug/<子系统>/regidx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regidx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1418
- **相关内核符号：** debugfs_create_file

### regidx

- **路径：** /sys/kernel/debug/<子系统>/regidx
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regidx（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_wed_debugfs.c:622
- **相关内核符号：** debugfs_create_u32

### regidx

- **路径：** /sys/kernel/debug/<子系统>/regidx
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regidx（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/debugfs.c:114
- **相关内核符号：** debugfs_create_u32

### regidx

- **路径：** /sys/kernel/debug/<子系统>/regidx
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regidx（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt7601u/debugfs.c:134
- **相关内核符号：** debugfs_create_u32

### register

- **路径：** /sys/kernel/debug/<子系统>/register
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 register（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:665
- **相关内核符号：** debugfs_create_dir

### register

- **路径：** /sys/kernel/debug/<子系统>/register
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 register（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/arm/display/komeda/komeda_dev.c:50
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/marvell/libertas/debugfs.c:732
- **相关内核符号：** debugfs_create_dir

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:613
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/mtip32xx/mtip32xx.c:2279
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/starfive/clk-starfive-jh7110-pll.c:431
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/tegra/clk-dfll.c:1377
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:987
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:343
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/chipidea/debug.c:303
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/fotg210/fotg210-hcd.c:849
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ehci-dbg.c:1038
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/ohci-dbg.c:773
- **相关内核符号：** debugfs_create_file

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/davinci/pll.c:953
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/starfive/clk-starfive-jh71x0.c:220
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/pci/mgb4/mgb4_vin.c:889
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/pci/mgb4/mgb4_vout.c:719
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/st/sti/c8sectpfe/c8sectpfe-debugfs.c:237
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-dw-core.c:72
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/spi/spi-hisi-kunpeng.c:174
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/mediatek/lvts_thermal.c:256
- **相关内核符号：** debugfs_create_regset32

### registers

- **路径：** /sys/kernel/debug/<子系统>/registers
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 registers（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/watchdog/dw_wdt.c:533
- **相关内核符号：** debugfs_create_regset32

### regmap

- **路径：** /sys/kernel/debug/<子系统>/regmap
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regmap（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/regmap/regmap-debugfs.c:684
- **相关内核符号：** debugfs_create_dir

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:229
- **相关内核符号：** debugfs_create_dir

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/mtu3/mtu3_debugfs.c:381
- **相关内核符号：** debugfs_create_dir

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1162
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/hpre/hpre_main.c:1057
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/hpre/hpre_main.c:1091
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/sec2/sec_main.c:963
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/zip/zip_main.c:914
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hsi/controllers/omap_ssi_core.c:119
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hsi/controllers/omap_ssi_core.c:123
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hsi/controllers/omap_ssi_port.c:161
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/omap-iommu-debug.c:253
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/raspberrypi/rp1-cfe/cfe.c:2372
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mfd/aat2870-core.c:323
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/atmel-mci.c:612
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/dw_mmc.c:178
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/omap_hsmmc.c:1675
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/pru_rproc.c:485
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/staging/axis-fifo/axis-fifo.c:574
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2415
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2431
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/common/ulpi.c:304
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/fhci-dbg.c:87
- **相关内核符号：** debugfs_create_file

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/atmel_usba_udc.c:235
- **相关内核符号：** debugfs_create_file_size

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/ccree/cc_debugfs.c:80
- **相关内核符号：** debugfs_create_regset32

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/hisi_dma.c:907
- **相关内核符号：** debugfs_create_regset32

### regs

- **路径：** /sys/kernel/debug/<子系统>/regs
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regs（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/hisi_dma.c:938
- **相关内核符号：** debugfs_create_regset32

### regset

- **路径：** /sys/kernel/debug/<子系统>/regset
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regset（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/broadcom/bcm2835_thermal.c:135
- **相关内核符号：** debugfs_create_regset32

### regulator

- **路径：** /sys/kernel/debug/<子系统>/regulator
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regulator（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:6479
- **相关内核符号：** debugfs_create_dir

### regulator_summary

- **路径：** /sys/kernel/debug/<子系统>/regulator_summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regulator_summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:6487
- **相关内核符号：** debugfs_create_file

### regval

- **路径：** /sys/kernel/debug/<子系统>/regval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1420
- **相关内核符号：** debugfs_create_file

### regval

- **路径：** /sys/kernel/debug/<子系统>/regval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt7601u/debugfs.c:135
- **相关内核符号：** debugfs_create_file

### regval

- **路径：** /sys/kernel/debug/<子系统>/regval
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regval（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_wed_debugfs.c:623
- **相关内核符号：** debugfs_create_file_unsafe

### regval

- **路径：** /sys/kernel/debug/<子系统>/regval
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 regval（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/debugfs.c:115
- **相关内核符号：** debugfs_create_file_unsafe

### reipl

- **路径：** /sys/kernel/debug/<子系统>/reipl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reipl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/char/zcore.c:357
- **相关内核符号：** debugfs_create_file

### reject_alloc_fail

- **路径：** /sys/kernel/debug/<子系统>/reject_alloc_fail
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reject_alloc_fail（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1753
- **相关内核符号：** debugfs_create_u64

### reject_compress_fail

- **路径：** /sys/kernel/debug/<子系统>/reject_compress_fail
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reject_compress_fail（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1757
- **相关内核符号：** debugfs_create_u64

### reject_compress_poor

- **路径：** /sys/kernel/debug/<子系统>/reject_compress_poor
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reject_compress_poor（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1759
- **相关内核符号：** debugfs_create_u64

### reject_kmemcache_fail

- **路径：** /sys/kernel/debug/<子系统>/reject_kmemcache_fail
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reject_kmemcache_fail（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1755
- **相关内核符号：** debugfs_create_u64

### reject_reclaim_fail

- **路径：** /sys/kernel/debug/<子系统>/reject_reclaim_fail
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reject_reclaim_fail（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1751
- **相关内核符号：** debugfs_create_u64

### remote_oob

- **路径：** /sys/kernel/debug/<子系统>/remote_oob
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 remote_oob（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:335
- **相关内核符号：** debugfs_create_file

### replay_capability

- **路径：** /sys/kernel/debug/<子系统>/replay_capability
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 replay_capability（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3539
- **相关内核符号：** debugfs_create_file

### replay_residency

- **路径：** /sys/kernel/debug/<子系统>/replay_residency
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 replay_residency（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3542
- **相关内核符号：** debugfs_create_file_unsafe

### replay_state

- **路径：** /sys/kernel/debug/<子系统>/replay_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 replay_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/display/amdgpu_dm/amdgpu_dm_debugfs.c:3541
- **相关内核符号：** debugfs_create_file

### report_stats_rx

- **路径：** /sys/kernel/debug/<子系统>/report_stats_rx
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 report_stats_rx（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:259
- **相关内核符号：** debugfs_create_bool

### report_stats_tx

- **路径：** /sys/kernel/debug/<子系统>/report_stats_tx
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 report_stats_tx（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:261
- **相关内核符号：** debugfs_create_bool

### req

- **路径：** /sys/kernel/debug/<子系统>/req
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 req（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/atmel-mci.c:613
- **相关内核符号：** debugfs_create_file

### req

- **路径：** /sys/kernel/debug/<子系统>/req
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 req（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/dw_mmc.c:179
- **相关内核符号：** debugfs_create_file

### req_ownership

- **路径：** /sys/kernel/debug/<子系统>/req_ownership
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 req_ownership（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mei/main.c:1932
- **相关内核符号：** debugfs_create_file

### requesters

- **路径：** /sys/kernel/debug/<子系统>/requesters
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 requesters（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/pxa_dma.c:334
- **相关内核符号：** debugfs_create_file

### requests

- **路径：** /sys/kernel/debug/<子系统>/requests
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 requests（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/chipidea/debug.c:298
- **相关内核符号：** debugfs_create_file

### resctrl

- **路径：** /sys/kernel/debug/<子系统>/resctrl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resctrl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/resctrl/rdtgroup.c:4446
- **相关内核符号：** debugfs_create_dir

### reserved

- **路径：** /sys/kernel/debug/<子系统>/reserved
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reserved（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/memblock.c:2752
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/cavium-octeon/oct_ilm.c:60
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2942
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/raw_mode.c:1243
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hid/hid-picolcd_debugfs.c:848
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:241
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:158
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath5k/debug.c:989
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1404
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/broadcom/brcm80211/brcmfmac/core.c:1276
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/gcov/fs.c:876
- **相关内核符号：** debugfs_create_file

### reset

- **路径：** /sys/kernel/debug/<子系统>/reset
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/adreno/a5xx_debugfs.c:157
- **相关内核符号：** debugfs_create_file_unsafe

### reset_engine

- **路径：** /sys/kernel/debug/<子系统>/reset_engine
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_engine（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:508
- **相关内核符号：** debugfs_create_file

### reset_engine

- **路径：** /sys/kernel/debug/<子系统>/reset_engine
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_engine（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:170
- **相关内核符号：** debugfs_create_file_unsafe

### reset_htt_stats

- **路径：** /sys/kernel/debug/<子系统>/reset_htt_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_htt_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2643
- **相关内核符号：** debugfs_create_file

### reset_ps_duration

- **路径：** /sys/kernel/debug/<子系统>/reset_ps_duration
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_ps_duration（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1527
- **相关内核符号：** debugfs_create_file

### reset_rx_stats

- **路径：** /sys/kernel/debug/<子系统>/reset_rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs_sta.c:334
- **相关内核符号：** debugfs_create_file

### reset_stats

- **路径：** /sys/kernel/debug/<子系统>/reset_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:820
- **相关内核符号：** debugfs_create_file

### reset_stats

- **路径：** /sys/kernel/debug/<子系统>/reset_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:693
- **相关内核符号：** debugfs_create_file

### reset_stats

- **路径：** /sys/kernel/debug/<子系统>/reset_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/snic/snic_debugfs.c:354
- **相关内核符号：** debugfs_create_file

### reset_test

- **路径：** /sys/kernel/debug/<子系统>/reset_test
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_test（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:592
- **相关内核符号：** debugfs_create_file

### reset_test

- **路径：** /sys/kernel/debug/<子系统>/reset_test
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 reset_test（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7603/debugfs.c:109
- **相关内核符号：** debugfs_create_u32

### resetsrc

- **路径：** /sys/kernel/debug/<子系统>/resetsrc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resetsrc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/bytcrc_pwrsrc.c:229
- **相关内核符号：** debugfs_create_file

### resolv_list

- **路径：** /sys/kernel/debug/<子系统>/resolv_list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resolv_list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1224
- **相关内核符号：** debugfs_create_file

### resolv_list_size

- **路径：** /sys/kernel/debug/<子系统>/resolv_list_size
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resolv_list_size（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1222
- **相关内核符号：** debugfs_create_u8

### resource

- **路径：** /sys/kernel/debug/<子系统>/resource
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resource（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cdx/cdx.c:602
- **相关内核符号：** debugfs_create_file

### resource_stats

- **路径：** /sys/kernel/debug/<子系统>/resource_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resource_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:770
- **相关内核符号：** debugfs_create_file

### resource_table

- **路径：** /sys/kernel/debug/<子系统>/resource_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resource_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/remoteproc_debugfs.c:413
- **相关内核符号：** debugfs_create_file

### resources

- **路径：** /sys/kernel/debug/<子系统>/resources
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resources（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:886
- **相关内核符号：** debugfs_create_dir

### response

- **路径：** /sys/kernel/debug/<子系统>/response
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 response（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/ucsi/debugfs.c:119
- **相关内核符号：** debugfs_create_file

### restart_hw

- **路径：** /sys/kernel/debug/<子系统>/restart_hw
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 restart_hw（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ralink/rt2x00/rt2x00debug.c:662
- **相关内核符号：** debugfs_create_file

### results

- **路径：** /sys/kernel/debug/<子系统>/results
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 results（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1731
- **相关内核符号：** debugfs_create_file

### resume_dialog

- **路径：** /sys/kernel/debug/<子系统>/resume_dialog
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resume_dialog（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1800
- **相关内核符号：** debugfs_create_file

### resume_engine

- **路径：** /sys/kernel/debug/<子系统>/resume_engine
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 resume_engine（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/ivpu/ivpu_debugfs.c:510
- **相关内核符号：** debugfs_create_file

### retval

- **路径：** /sys/kernel/debug/<子系统>/retval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 retval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/fail_function.c:161
- **相关内核符号：** debugfs_create_file

### rf

- **路径：** /sys/kernel/debug/<子系统>/rf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/debug.c:1325
- **相关内核符号：** debugfs_create_dir

### rf

- **路径：** /sys/kernel/debug/<子系统>/rf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/debugfs.c:2320
- **相关内核符号：** debugfs_create_dir

### rf_regidx

- **路径：** /sys/kernel/debug/<子系统>/rf_regidx
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rf_regidx（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:597
- **相关内核符号：** debugfs_create_u32

### rf_regval

- **路径：** /sys/kernel/debug/<子系统>/rf_regval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rf_regval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1260
- **相关内核符号：** debugfs_create_file

### rf_regval

- **路径：** /sys/kernel/debug/<子系统>/rf_regval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rf_regval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:879
- **相关内核符号：** debugfs_create_file

### rf_regval

- **路径：** /sys/kernel/debug/<子系统>/rf_regval
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rf_regval（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:598
- **相关内核符号：** debugfs_create_file_unsafe

### rf_wfidx

- **路径：** /sys/kernel/debug/<子系统>/rf_wfidx
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rf_wfidx（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:596
- **相关内核符号：** debugfs_create_u32

### rfcomm

- **路径：** /sys/kernel/debug/<子系统>/rfcomm
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rfcomm（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/rfcomm/sock.c:1086
- **相关内核符号：** debugfs_create_file

### rfcomm_dlc

- **路径：** /sys/kernel/debug/<子系统>/rfcomm_dlc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rfcomm_dlc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/rfcomm/core.c:2270
- **相关内核符号：** debugfs_create_file

### rfi_flush

- **路径：** /sys/kernel/debug/<子系统>/rfi_flush
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rfi_flush（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:859
- **相关内核符号：** debugfs_create_file

### rfkill

- **路径：** /sys/kernel/debug/<子系统>/rfkill
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rfkill（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/dell/dell-laptop.c:2488
- **相关内核符号：** debugfs_create_file

### ring

- **路径：** /sys/kernel/debug/<子系统>/ring
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ring（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:264
- **相关内核符号：** debugfs_create_dir

### rk3288_crypto

- **路径：** /sys/kernel/debug/<子系统>/rk3288_crypto
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rk3288_crypto（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/rockchip/rk3288_crypto.c:242
- **相关内核符号：** debugfs_create_dir

### rlb_hash_table

- **路径：** /sys/kernel/debug/<子系统>/rlb_hash_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rlb_hash_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/bonding/bond_debugfs.c:61
- **相关内核符号：** debugfs_create_file

### rls

- **路径：** /sys/kernel/debug/<子系统>/rls
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rls（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdkfd/kfd_debugfs.c:112
- **相关内核符号：** debugfs_create_file

### roam_mode

- **路径：** /sys/kernel/debug/<子系统>/roam_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 roam_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1837
- **相关内核符号：** debugfs_create_file

### roam_table

- **路径：** /sys/kernel/debug/<子系统>/roam_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 roam_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1831
- **相关内核符号：** debugfs_create_file

### rpa_timeout

- **路径：** /sys/kernel/debug/<子系统>/rpa_timeout
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rpa_timeout（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1202
- **相关内核符号：** debugfs_create_file

### rpc_clnt

- **路径：** /sys/kernel/debug/<子系统>/rpc_clnt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rpc_clnt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/sunrpc/debugfs.c:304
- **相关内核符号：** debugfs_create_dir

### rpc_xprt

- **路径：** /sys/kernel/debug/<子系统>/rpc_xprt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rpc_xprt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/sunrpc/debugfs.c:306
- **相关内核符号：** debugfs_create_dir

### rports

- **路径：** /sys/kernel/debug/<子系统>/rports
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rports（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:744
- **相关内核符号：** debugfs_create_dir

### rq_ctx

- **路径：** /sys/kernel/debug/<子系统>/rq_ctx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rq_ctx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2757
- **相关内核符号：** debugfs_create_file

### rq_dequeued

- **路径：** /sys/kernel/debug/<子系统>/rq_dequeued
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rq_dequeued（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:57
- **相关内核符号：** debugfs_create_file

### rq_head

- **路径：** /sys/kernel/debug/<子系统>/rq_head
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rq_head（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2789
- **相关内核符号：** debugfs_create_u32

### rq_nbuf

- **路径：** /sys/kernel/debug/<子系统>/rq_nbuf
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rq_nbuf（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2791
- **相关内核符号：** debugfs_create_u32

### rq_tail

- **路径：** /sys/kernel/debug/<子系统>/rq_tail
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rq_tail（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2790
- **相关内核符号：** debugfs_create_u32

### rqos

- **路径：** /sys/kernel/debug/<子系统>/rqos
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rqos（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** block/blk-mq-debugfs.c:767
- **相关内核符号：** debugfs_create_dir

### rro

- **路径：** /sys/kernel/debug/<子系统>/rro
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rro（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_wed_debugfs.c:633
- **相关内核符号：** debugfs_create_file_unsafe

### rs400_gart_info

- **路径：** /sys/kernel/debug/<子系统>/rs400_gart_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rs400_gart_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/rs400.c:398
- **相关内核符号：** debugfs_create_file

### rsq

- **路径：** /sys/kernel/debug/<子系统>/rsq
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rsq（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/radio/radio-si476x.c:1350
- **相关内核符号：** debugfs_create_file

### rsq_primary

- **路径：** /sys/kernel/debug/<子系统>/rsq_primary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rsq_primary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/radio/radio-si476x.c:1353
- **相关内核符号：** debugfs_create_file

### rsrc_alloc

- **路径：** /sys/kernel/debug/<子系统>/rsrc_alloc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rsrc_alloc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3963
- **相关内核符号：** debugfs_create_file

### rss_enable

- **路径：** /sys/kernel/debug/<子系统>/rss_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rss_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:608
- **相关内核符号：** debugfs_create_file

### rssd

- **路径：** /sys/kernel/debug/<子系统>/rssd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rssd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/mtip32xx/mtip32xx.c:4031
- **相关内核符号：** debugfs_create_dir

### rtl8xxxu

- **路径：** /sys/kernel/debug/<子系统>/rtl8xxxu
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rtl8xxxu（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/realtek/rtl8xxxu/core.c:1920
- **相关内核符号：** debugfs_create_dir

### rtlwifi

- **路径：** /sys/kernel/debug/<子系统>/rtlwifi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rtlwifi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/realtek/rtlwifi/debug.c:506
- **相关内核符号：** debugfs_create_dir

### rtqm

- **路径：** /sys/kernel/debug/<子系统>/rtqm
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rtqm（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_wed_debugfs.c:631
- **相关内核符号：** debugfs_create_file_unsafe

### rtw88

- **路径：** /sys/kernel/debug/<子系统>/rtw88
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rtw88（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/realtek/rtw88/debug.c:1341
- **相关内核符号：** debugfs_create_dir

### rtw89

- **路径：** /sys/kernel/debug/<子系统>/rtw89
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rtw89（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/realtek/rtw89/debug.c:4538
- **相关内核符号：** debugfs_create_dir

### run

- **路径：** /sys/kernel/debug/<子系统>/run
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 run（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/cmd.c:1607
- **相关内核符号：** debugfs_create_file

### run

- **路径：** /sys/kernel/debug/<子系统>/run
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 run（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_perf.c:1364
- **相关内核符号：** debugfs_create_file

### run

- **路径：** /sys/kernel/debug/<子系统>/run
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 run（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1730
- **相关内核符号：** debugfs_create_file

### running

- **路径：** /sys/kernel/debug/<子系统>/running
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 running（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/cirrus/cs_dsp.c:548
- **相关内核符号：** debugfs_create_bool

### runtime

- **路径：** /sys/kernel/debug/<子系统>/runtime
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 runtime（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:487
- **相关内核符号：** debugfs_create_file

### rv370_pcie_gart_info

- **路径：** /sys/kernel/debug/<子系统>/rv370_pcie_gart_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rv370_pcie_gart_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/r300.c:622
- **相关内核符号：** debugfs_create_file

### rv515_ga_info

- **路径：** /sys/kernel/debug/<子系统>/rv515_ga_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rv515_ga_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/rv515.c:262
- **相关内核符号：** debugfs_create_file

### rv515_pipes_info

- **路径：** /sys/kernel/debug/<子系统>/rv515_pipes_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rv515_pipes_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/rv515.c:260
- **相关内核符号：** debugfs_create_file

### rvu_fwdata

- **路径：** /sys/kernel/debug/<子系统>/rvu_fwdata
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rvu_fwdata（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3970
- **相关内核符号：** debugfs_create_file

### rvu_pf_cgx_map

- **路径：** /sys/kernel/debug/<子系统>/rvu_pf_cgx_map
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rvu_pf_cgx_map（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3977
- **相关内核符号：** debugfs_create_file

### rvu_pf_rpm_map

- **路径：** /sys/kernel/debug/<子系统>/rvu_pf_rpm_map
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rvu_pf_rpm_map（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3980
- **相关内核符号：** debugfs_create_file

### rx

- **路径：** /sys/kernel/debug/<子系统>/rx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/netronome/nfp/nfp_net_debugfs.c:147
- **相关内核符号：** debugfs_create_dir

### rx

- **路径：** /sys/kernel/debug/<子系统>/rx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/mlx5/net/debug.c:146
- **相关内核符号：** debugfs_create_dir

### rx_chainmask

- **路径：** /sys/kernel/debug/<子系统>/rx_chainmask
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_chainmask（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1410
- **相关内核符号：** debugfs_create_u8

### rx_dbg_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_dbg_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_dbg_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:810
- **相关内核符号：** debugfs_create_file

### rx_dropped

- **路径：** /sys/kernel/debug/<子系统>/rx_dropped
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_dropped（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en/tc_ct.c:2202
- **相关内核符号：** debugfs_create_atomic_t

### rx_ibs_state

- **路径：** /sys/kernel/debug/<子系统>/rx_ibs_state
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_ibs_state（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:672
- **相关内核符号：** debugfs_create_u8

### rx_jumbo_max_pending

- **路径：** /sys/kernel/debug/<子系统>/rx_jumbo_max_pending
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_jumbo_max_pending（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:267
- **相关内核符号：** debugfs_create_u32

### rx_max_msg

- **路径：** /sys/kernel/debug/<子系统>/rx_max_msg
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_max_msg（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:3008
- **相关内核符号：** debugfs_create_u32

### rx_max_pending

- **路径：** /sys/kernel/debug/<子系统>/rx_max_pending
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_max_pending（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:265
- **相关内核符号：** debugfs_create_u32

### rx_mini_max_pending

- **路径：** /sys/kernel/debug/<子系统>/rx_mini_max_pending
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_mini_max_pending（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:269
- **相关内核符号：** debugfs_create_u32

### rx_miss_act_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_miss_act_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_miss_act_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3710
- **相关内核符号：** debugfs_create_file

### rx_monitor

- **路径：** /sys/kernel/debug/<子系统>/rx_monitor
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_monitor（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6111
- **相关内核符号：** debugfs_create_file

### rx_qp_err_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_qp_err_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_qp_err_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:800
- **相关内核符号：** debugfs_create_file

### rx_rssi

- **路径：** /sys/kernel/debug/<子系统>/rx_rssi
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_rssi（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/virtual/mac80211_hwsim.c:5827
- **相关内核符号：** debugfs_create_file

### rx_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:510
- **相关内核符号：** debugfs_create_dir

### rx_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:775
- **相关内核符号：** debugfs_create_file

### rx_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:861
- **相关内核符号：** debugfs_create_file

### rx_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs_sta.c:332
- **相关内核符号：** debugfs_create_file

### rx_stats

- **路径：** /sys/kernel/debug/<子系统>/rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/silabs/wfx/debug.c:325
- **相关内核符号：** debugfs_create_file

### rx_streaming

- **路径：** /sys/kernel/debug/<子系统>/rx_streaming
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_streaming（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ti/wlcore/debugfs.c:1292
- **相关内核符号：** debugfs_create_dir

### rx_ts_ptp

- **路径：** /sys/kernel/debug/<子系统>/rx_ts_ptp
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_ts_ptp（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mld/debugfs.c:554
- **相关内核符号：** debugfs_create_bool

### rx_ts_ptp

- **路径：** /sys/kernel/debug/<子系统>/rx_ts_ptp
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_ts_ptp（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/debugfs.c:2186
- **相关内核符号：** debugfs_create_bool

### rx_vote

- **路径：** /sys/kernel/debug/<子系统>/rx_vote
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_vote（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:688
- **相关内核符号：** debugfs_create_bool

### rx_votes_off

- **路径：** /sys/kernel/debug/<子系统>/rx_votes_off
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_votes_off（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:690
- **相关内核符号：** debugfs_create_u64

### rx_votes_on

- **路径：** /sys/kernel/debug/<子系统>/rx_votes_on
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rx_votes_on（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:689
- **相关内核符号：** debugfs_create_u64

### rxinfo

- **路径：** /sys/kernel/debug/<子系统>/rxinfo
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rxinfo（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_wed_debugfs.c:626
- **相关内核符号：** debugfs_create_file_unsafe

### rxq_dump

- **路径：** /sys/kernel/debug/<子系统>/rxq_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 rxq_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2797
- **相关内核符号：** debugfs_create_file

### s0ix_blocker

- **路径：** /sys/kernel/debug/<子系统>/s0ix_blocker
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 s0ix_blocker（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1374
- **相关内核符号：** debugfs_create_file

### s0ix_residency_usec

- **路径：** /sys/kernel/debug/<子系统>/s0ix_residency_usec
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 s0ix_residency_usec（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/telemetry/debugfs.c:939
- **相关内核符号：** debugfs_create_file

### s0ix_stats

- **路径：** /sys/kernel/debug/<子系统>/s0ix_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 s0ix_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmc/pmc.c:401
- **相关内核符号：** debugfs_create_file

### s390

- **路径：** /sys/kernel/debug/<子系统>/s390
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 s390（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/kdebugfs.c:11
- **相关内核符号：** debugfs_create_dir

### s390_hypfs

- **路径：** /sys/kernel/debug/<子系统>/s390_hypfs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 s390_hypfs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/hypfs/hypfs_dbfs.c:103
- **相关内核符号：** debugfs_create_dir

### sa

- **路径：** /sys/kernel/debug/<子系统>/sa
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sa（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:521
- **相关内核符号：** debugfs_create_file

### sa

- **路径：** /sys/kernel/debug/<子系统>/sa
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sa（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:538
- **相关内核符号：** debugfs_create_file

### saa7164

- **路径：** /sys/kernel/debug/<子系统>/saa7164
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 saa7164（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/pci/saa7164/saa7164-core.c:1176
- **相关内核符号：** debugfs_create_file

### safe_status

- **路径：** /sys/kernel/debug/<子系统>/safe_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 safe_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_kms.c:186
- **相关内核符号：** debugfs_create_file

### sample_data

- **路径：** /sys/kernel/debug/<子系统>/sample_data
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sample_data（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpio-sloppy-logic-analyzer.c:148
- **相关内核符号：** debugfs_create_blob

### sample_period_ms

- **路径：** /sys/kernel/debug/<子系统>/sample_period_ms
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sample_period_ms（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:172
- **相关内核符号：** debugfs_create_file_unsafe

### sb_regs

- **路径：** /sys/kernel/debug/<子系统>/sb_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sb_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2439
- **相关内核符号：** debugfs_create_file

### sb_regs

- **路径：** /sys/kernel/debug/<子系统>/sb_regs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sb_regs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2528
- **相关内核符号：** debugfs_create_file

### sbstats

- **路径：** /sys/kernel/debug/<子系统>/sbstats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sbstats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/gfs2/glock.c:2894
- **相关内核符号：** debugfs_create_file

### sc

- **路径：** /sys/kernel/debug/<子系统>/sc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:518
- **相关内核符号：** debugfs_create_file

### sc

- **路径：** /sys/kernel/debug/<子系统>/sc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:535
- **相关内核符号：** debugfs_create_file

### sc_only_mode

- **路径：** /sys/kernel/debug/<子系统>/sc_only_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sc_only_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:348
- **相关内核符号：** debugfs_create_file

### scaler_blk

- **路径：** /sys/kernel/debug/<子系统>/scaler_blk
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scaler_blk（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_hw_sspp.c:663
- **相关内核符号：** debugfs_create_regset32

### scan

- **路径：** /sys/kernel/debug/<子系统>/scan
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scan（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/shrinker_debug.c:189
- **相关内核符号：** debugfs_create_file

### scan_delay_ms

- **路径：** /sys/kernel/debug/<子系统>/scan_delay_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scan_delay_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:520
- **相关内核符号：** debugfs_create_u32

### scan_nonprivbb

- **路径：** /sys/kernel/debug/<子系统>/scan_nonprivbb
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scan_nonprivbb（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/gvt/debugfs.c:184
- **相关内核符号：** debugfs_create_file_unsafe

### scan_period_max_ms

- **路径：** /sys/kernel/debug/<子系统>/scan_period_max_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scan_period_max_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:522
- **相关内核符号：** debugfs_create_u32

### scan_period_min_ms

- **路径：** /sys/kernel/debug/<子系统>/scan_period_min_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scan_period_min_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:521
- **相关内核符号：** debugfs_create_u32

### scan_size_mb

- **路径：** /sys/kernel/debug/<子系统>/scan_size_mb
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scan_size_mb（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:523
- **相关内核符号：** debugfs_create_u32

### sched

- **路径：** /sys/kernel/debug/<子系统>/sched
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sched（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** block/blk-mq-debugfs.c:720
- **相关内核符号：** debugfs_create_dir

### sched

- **路径：** /sys/kernel/debug/<子系统>/sched
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sched（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** block/blk-mq-debugfs.c:792
- **相关内核符号：** debugfs_create_dir

### sched

- **路径：** /sys/kernel/debug/<子系统>/sched
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sched（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:496
- **相关内核符号：** debugfs_create_dir

### sched_core_priority

- **路径：** /sys/kernel/debug/<子系统>/sched_core_priority
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sched_core_priority（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/itmt.c:118
- **相关内核符号：** debugfs_create_file

### sched_if_idle

- **路径：** /sys/kernel/debug/<子系统>/sched_if_idle
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sched_if_idle（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:171
- **相关内核符号：** debugfs_create_file_unsafe

### sched_itmt_enabled

- **路径：** /sys/kernel/debug/<子系统>/sched_itmt_enabled
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sched_itmt_enabled（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/itmt.c:108
- **相关内核符号：** debugfs_create_file_unsafe

### sched_priority

- **路径：** /sys/kernel/debug/<子系统>/sched_priority
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sched_priority（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:320
- **相关内核符号：** debugfs_create_file_unsafe

### scl

- **路径：** /sys/kernel/debug/<子系统>/scl
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scl（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-gpio.c:271
- **相关内核符号：** debugfs_create_file_unsafe

### scmi

- **路径：** /sys/kernel/debug/<子系统>/scmi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scmi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:3392
- **相关内核符号：** debugfs_create_dir

### sco

- **路径：** /sys/kernel/debug/<子系统>/sco
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sco（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/sco.c:1618
- **相关内核符号：** debugfs_create_file

### scom

- **路径：** /sys/kernel/debug/<子系统>/scom
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scom（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/opal-xscom.c:197
- **相关内核符号：** debugfs_create_dir

### scratch_len

- **路径：** /sys/kernel/debug/<子系统>/scratch_len
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scratch_len（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:191
- **相关内核符号：** debugfs_create_file

### scratch_phys

- **路径：** /sys/kernel/debug/<子系统>/scratch_phys
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scratch_phys（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:186
- **相关内核符号：** debugfs_create_file

### scs

- **路径：** /sys/kernel/debug/<子系统>/scs
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scs（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7615/debugfs.c:565
- **相关内核符号：** debugfs_create_file

### scsi_debug

- **路径：** /sys/kernel/debug/<子系统>/scsi_debug
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scsi_debug（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/scsi_debug.c:8649
- **相关内核符号：** debugfs_create_dir

### scsistat

- **路径：** /sys/kernel/debug/<子系统>/scsistat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 scsistat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6311
- **相关内核符号：** debugfs_create_file

### sda

- **路径：** /sys/kernel/debug/<子系统>/sda
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sda（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-gpio.c:272
- **相关内核符号：** debugfs_create_file_unsafe

### sdes

- **路径：** /sys/kernel/debug/<子系统>/sdes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sdes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1178
- **相关内核符号：** debugfs_create_file

### sdiag

- **路径：** /sys/kernel/debug/<子系统>/sdiag
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sdiag（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/samsung-laptop.c:1397
- **相关内核符号：** debugfs_create_blob

### sdma_cpu_list

- **路径：** /sys/kernel/debug/<子系统>/sdma_cpu_list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sdma_cpu_list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1181
- **相关内核符号：** debugfs_create_file

### sdram

- **路径：** /sys/kernel/debug/<子系统>/sdram
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sdram（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mvebu-mbus.c:997
- **相关内核符号：** debugfs_create_file

### sec_dfx

- **路径：** /sys/kernel/debug/<子系统>/sec_dfx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sec_dfx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/sec2/sec_main.c:951
- **相关内核符号：** debugfs_create_dir

### securedisplay_test

- **路径：** /sys/kernel/debug/<子系统>/securedisplay_test
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 securedisplay_test（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_securedisplay.c:184
- **相关内核符号：** debugfs_create_file

### security_features

- **路径：** /sys/kernel/debug/<子系统>/security_features
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 security_features（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:118
- **相关内核符号：** debugfs_create_x64

### secy

- **路径：** /sys/kernel/debug/<子系统>/secy
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 secy（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:515
- **相关内核符号：** debugfs_create_file

### secy

- **路径：** /sys/kernel/debug/<子系统>/secy
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 secy（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:532
- **相关内核符号：** debugfs_create_file

### segment_registers

- **路径：** /sys/kernel/debug/<子系统>/segment_registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 segment_registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/ptdump/segment_regs.c:48
- **相关内核符号：** debugfs_create_file

### segments

- **路径：** /sys/kernel/debug/<子系统>/segments
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 segments（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/segment.c:88
- **相关内核符号：** debugfs_create_file

### selected_port

- **路径：** /sys/kernel/debug/<子系统>/selected_port
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 selected_port（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/apple-gmux.c:743
- **相关内核符号：** debugfs_create_u8

### selected_port_data

- **路径：** /sys/kernel/debug/<子系统>/selected_port_data
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 selected_port_data（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/apple-gmux.c:745
- **相关内核符号：** debugfs_create_file

### selftest_ecdh

- **路径：** /sys/kernel/debug/<子系统>/selftest_ecdh
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 selftest_ecdh（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/selftest.c:251
- **相关内核符号：** debugfs_create_file

### selftest_helpers

- **路径：** /sys/kernel/debug/<子系统>/selftest_helpers
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 selftest_helpers（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/test_fpu_glue.c:44
- **相关内核符号：** debugfs_create_dir

### selftest_smp

- **路径：** /sys/kernel/debug/<子系统>/selftest_smp
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 selftest_smp（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/smp.c:3815
- **相关内核符号：** debugfs_create_file

### send_hif_msg

- **路径：** /sys/kernel/debug/<子系统>/send_hif_msg
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 send_hif_msg（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/silabs/wfx/debug.c:328
- **相关内核符号：** debugfs_create_file

### send_pds

- **路径：** /sys/kernel/debug/<子系统>/send_pds
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 send_pds（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/silabs/wfx/debug.c:327
- **相关内核符号：** debugfs_create_file

### send_queue_count

- **路径：** /sys/kernel/debug/<子系统>/send_queue_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 send_queue_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/dlm/debug_fs.c:749
- **相关内核符号：** debugfs_create_file

### send_start_message

- **路径：** /sys/kernel/debug/<子系统>/send_start_message
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 send_start_message（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mei/main.c:1930
- **相关内核符号：** debugfs_create_file

### sensitivity_limit

- **路径：** /sys/kernel/debug/<子系统>/sensitivity_limit
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sensitivity_limit（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7603/debugfs.c:114
- **相关内核符号：** debugfs_create_u8

### sensor

- **路径：** /sys/kernel/debug/<子系统>/sensor
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sensor（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1338
- **相关内核符号：** debugfs_create_dir

### sensor_type

- **路径：** /sys/kernel/debug/<子系统>/sensor_type
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sensor_type（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1354
- **相关内核符号：** debugfs_create_u32

### sensors

- **路径：** /sys/kernel/debug/<子系统>/sensors
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sensors（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/qcom/tsens.c:869
- **相关内核符号：** debugfs_create_file

### ser_state

- **路径：** /sys/kernel/debug/<子系统>/ser_state
- **类型：** debugfs（xul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ser_state（debugfs_create_xul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/caif/caif_serial.c:104
- **相关内核符号：** debugfs_create_xul

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/aquacomputer_d5next.c:1532
- **相关内核符号：** debugfs_create_file

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/htu31.c:309
- **相关内核符号：** debugfs_create_file

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/gyro/adis16136.c:148
- **相关内核符号：** debugfs_create_file_unsafe

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16400.c:283
- **相关内核符号：** debugfs_create_file_unsafe

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16460.c:134
- **相关内核符号：** debugfs_create_file_unsafe

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16475.c:284
- **相关内核符号：** debugfs_create_file_unsafe

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16480.c:317
- **相关内核符号：** debugfs_create_file_unsafe

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iio/imu/adis16550.c:401
- **相关内核符号：** debugfs_create_file_unsafe

### serial_number

- **路径：** /sys/kernel/debug/<子系统>/serial_number
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 serial_number（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/sht3x.c:860
- **相关内核符号：** debugfs_create_u32

### server_type

- **路径：** /sys/kernel/debug/<子系统>/server_type
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 server_type（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:2028
- **相关内核符号：** debugfs_create_u16

### sessions

- **路径：** /sys/kernel/debug/<子系统>/sessions
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sessions（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/elx/efct/efct_xport.c:50
- **相关内核符号：** debugfs_create_dir

### set_err

- **路径：** /sys/kernel/debug/<子系统>/set_err
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 set_err（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:256
- **相关内核符号：** debugfs_create_u32

### set_power_state

- **路径：** /sys/kernel/debug/<子系统>/set_power_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 set_power_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1948
- **相关内核符号：** debugfs_create_file

### setup_data

- **路径：** /sys/kernel/debug/<子系统>/setup_data
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 setup_data（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/kdebugfs.c:100
- **相关内核符号：** debugfs_create_dir

### sfb_state

- **路径：** /sys/kernel/debug/<子系统>/sfb_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sfb_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/loongarch/kernel/kdebugfs.c:155
- **相关内核符号：** debugfs_create_file

### sg_base_pa

- **路径：** /sys/kernel/debug/<子系统>/sg_base_pa
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sg_base_pa（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:134
- **相关内核符号：** debugfs_create_x64

### sg_desc_blob

- **路径：** /sys/kernel/debug/<子系统>/sg_desc_blob
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sg_desc_blob（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:163
- **相关内核符号：** debugfs_create_blob

### sg_size

- **路径：** /sys/kernel/debug/<子系统>/sg_size
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sg_size（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:135
- **相关内核符号：** debugfs_create_x32

### sh

- **路径：** /sys/kernel/debug/<子系统>/sh
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sh（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/sh/kernel/kdebugfs.c:11
- **相关内核符号：** debugfs_create_dir

### sha256_bytes

- **路径：** /sys/kernel/debug/<子系统>/sha256_bytes
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sha256_bytes（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:48
- **相关内核符号：** debugfs_create_u64

### sha256_ops

- **路径：** /sys/kernel/debug/<子系统>/sha256_ops
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sha256_ops（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:42
- **相关内核符号：** debugfs_create_u32

### sha512_bytes

- **路径：** /sys/kernel/debug/<子系统>/sha512_bytes
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sha512_bytes（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:50
- **相关内核符号：** debugfs_create_u64

### sha512_ops

- **路径：** /sys/kernel/debug/<子系统>/sha512_ops
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sha512_ops（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/nx/nx_debugfs.c:44
- **相关内核符号：** debugfs_create_u32

### short_addr

- **路径：** /sys/kernel/debug/<子系统>/short_addr
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 short_addr（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:240
- **相关内核符号：** debugfs_create_file

### show

- **路径：** /sys/kernel/debug/<子系统>/show
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 show（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/6lowpan/debugfs.c:256
- **相关内核符号：** debugfs_create_file

### show_stacks

- **路径：** /sys/kernel/debug/<子系统>/show_stacks
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 show_stacks（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/page_owner.c:970
- **相关内核符号：** debugfs_create_file

### shrink

- **路径：** /sys/kernel/debug/<子系统>/shrink
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 shrink（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:411
- **相关内核符号：** debugfs_create_file

### shrinker

- **路径：** /sys/kernel/debug/<子系统>/shrinker
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 shrinker（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/shrinker_debug.c:252
- **相关内核符号：** debugfs_create_dir

### shunt_voltage

- **路径：** /sys/kernel/debug/<子系统>/shunt_voltage
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 shunt_voltage（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/isl28022.c:461
- **相关内核符号：** debugfs_create_file

### sifive_ccache_cache

- **路径：** /sys/kernel/debug/<子系统>/sifive_ccache_cache
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sifive_ccache_cache（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cache/sifive_ccache.c:98
- **相关内核符号：** debugfs_create_dir

### sifive_debug_inject_error

- **路径：** /sys/kernel/debug/<子系统>/sifive_debug_inject_error
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sifive_debug_inject_error（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/cache/sifive_ccache.c:100
- **相关内核符号：** debugfs_create_file

### signal

- **路径：** /sys/kernel/debug/<子系统>/signal
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 signal（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mailbox/mailbox-test.c:278
- **相关内核符号：** debugfs_create_file

### signal_sel

- **路径：** /sys/kernel/debug/<子系统>/signal_sel
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 signal_sel（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4609
- **相关内核符号：** debugfs_create_file

### simulate_fw_crash

- **路径：** /sys/kernel/debug/<子系统>/simulate_fw_crash
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 simulate_fw_crash（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2551
- **相关内核符号：** debugfs_create_file

### simulate_fw_crash

- **路径：** /sys/kernel/debug/<子系统>/simulate_fw_crash
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 simulate_fw_crash（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:860
- **相关内核符号：** debugfs_create_file

### simulate_fw_crash

- **路径：** /sys/kernel/debug/<子系统>/simulate_fw_crash
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 simulate_fw_crash（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1210
- **相关内核符号：** debugfs_create_file

### single_step

- **路径：** /sys/kernel/debug/<子系统>/single_step
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 single_step（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/remoteproc/pru_rproc.c:487
- **相关内核符号：** debugfs_create_file

### size

- **路径：** /sys/kernel/debug/<子系统>/size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/mr.c:842
- **相关内核符号：** debugfs_create_file

### size

- **路径：** /sys/kernel/debug/<子系统>/size
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 size（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:467
- **相关内核符号：** debugfs_create_file

### size

- **路径：** /sys/kernel/debug/<子系统>/size
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 size（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/memtrace.c:192
- **相关内核符号：** debugfs_create_x64

### size

- **路径：** /sys/kernel/debug/<子系统>/size
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 size（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:234
- **相关内核符号：** debugfs_create_x64

### size_bytes

- **路径：** /sys/kernel/debug/<子系统>/size_bytes
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 size_bytes（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/nbd.c:1840
- **相关内核符号：** debugfs_create_u64

### skb_rx

- **路径：** /sys/kernel/debug/<子系统>/skb_rx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skb_rx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:500
- **相关内核符号：** debugfs_create_file

### skge

- **路径：** /sys/kernel/debug/<子系统>/skge
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skge（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/skge.c:3769
- **相关内核符号：** debugfs_create_dir

### skip_beacons

- **路径：** /sys/kernel/debug/<子系统>/skip_beacons
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_beacons（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/virtual/mac80211_hwsim.c:2205
- **相关内核符号：** debugfs_create_u32

### skip_imr_boot

- **路径：** /sys/kernel/debug/<子系统>/skip_imr_boot
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_imr_boot（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/intel/hda.c:446
- **相关内核符号：** debugfs_create_bool

### skip_imr_boot

- **路径：** /sys/kernel/debug/<子系统>/skip_imr_boot
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_imr_boot（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/intel/lnl.c:94
- **相关内核符号：** debugfs_create_bool

### skip_imr_boot

- **路径：** /sys/kernel/debug/<子系统>/skip_imr_boot
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_imr_boot（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/intel/mtl.c:317
- **相关内核符号：** debugfs_create_bool

### skip_pkts

- **路径：** /sys/kernel/debug/<子系统>/skip_pkts
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_pkts（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:248
- **相关内核符号：** debugfs_create_u64

### skip_recovery

- **路径：** /sys/kernel/debug/<子系统>/skip_recovery
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_recovery（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:368
- **相关内核符号：** debugfs_create_u32

### skip_reset_on_timeout

- **路径：** /sys/kernel/debug/<子系统>/skip_reset_on_timeout
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_reset_on_timeout（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:2006
- **相关内核符号：** debugfs_create_x8

### skip_usec

- **路径：** /sys/kernel/debug/<子系统>/skip_usec
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 skip_usec（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:250
- **相关内核符号：** debugfs_create_u64

### sky2

- **路径：** /sys/kernel/debug/<子系统>/sky2
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sky2（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/sky2.c:4528
- **相关内核符号：** debugfs_create_dir

### sl3516

- **路径：** /sys/kernel/debug/<子系统>/sl3516
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sl3516（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/gemini/sl3516-ce-core.c:484
- **相关内核符号：** debugfs_create_dir

### sl811h

- **路径：** /sys/kernel/debug/<子系统>/sl811h
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sl811h（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/sl811-hcd.c:1501
- **相关内核符号：** debugfs_create_file

### slab

- **路径：** /sys/kernel/debug/<子系统>/slab
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 slab（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/slub.c:10128
- **相关内核符号：** debugfs_create_dir

### sleep_state

- **路径：** /sys/kernel/debug/<子系统>/sleep_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sleep_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/pmc_atom.c:346
- **相关内核符号：** debugfs_create_file

### sleep_time

- **路径：** /sys/kernel/debug/<子系统>/sleep_time
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sleep_time（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/time/timekeeping_debug.c:43
- **相关内核符号：** debugfs_create_file

### slot

- **路径：** /sys/kernel/debug/<子系统>/slot
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 slot（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:506
- **相关内核符号：** debugfs_create_file

### slots_inuse

- **路径：** /sys/kernel/debug/<子系统>/slots_inuse
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 slots_inuse（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:229
- **相关内核符号：** debugfs_create_file

### slow_ring_trace

- **路径：** /sys/kernel/debug/<子系统>/slow_ring_trace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 slow_ring_trace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6202
- **相关内核符号：** debugfs_create_file

### slp_s0_dbg_latch

- **路径：** /sys/kernel/debug/<子系统>/slp_s0_dbg_latch
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 slp_s0_dbg_latch（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1393
- **相关内核符号：** debugfs_create_bool

### slp_s0_debug_status

- **路径：** /sys/kernel/debug/<子系统>/slp_s0_debug_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 slp_s0_debug_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1389
- **相关内核符号：** debugfs_create_file

### slp_s0_residency_usec

- **路径：** /sys/kernel/debug/<子系统>/slp_s0_residency_usec
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 slp_s0_residency_usec（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1359
- **相关内核符号：** debugfs_create_file

### smartreflex

- **路径：** /sys/kernel/debug/<子系统>/smartreflex
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 smartreflex（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/smartreflex.c:889
- **相关内核符号：** debugfs_create_dir

### smbalert_mask

- **路径：** /sys/kernel/debug/<子系统>/smbalert_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 smbalert_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:370
- **相关内核符号：** debugfs_create_file

### smmu

- **路径：** /sys/kernel/debug/<子系统>/smmu
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 smmu（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/tegra-smmu.c:1092
- **相关内核符号：** debugfs_create_dir

### smsdvb

- **路径：** /sys/kernel/debug/<子系统>/smsdvb
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 smsdvb（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/common/siano/smsdvb-debugfs.c:411
- **相关内核符号：** debugfs_create_dir

### smu_fw_info

- **路径：** /sys/kernel/debug/<子系统>/smu_fw_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 smu_fw_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmc/pmc.c:399
- **相关内核符号：** debugfs_create_file

### snic

- **路径：** /sys/kernel/debug/<子系统>/snic
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 snic（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/snic/snic_debugfs.c:21
- **相关内核符号：** debugfs_create_dir

### sniff_max_interval

- **路径：** /sys/kernel/debug/<子系统>/sniff_max_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sniff_max_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:665
- **相关内核符号：** debugfs_create_file

### sniff_min_interval

- **路径：** /sys/kernel/debug/<子系统>/sniff_min_interval
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sniff_min_interval（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:663
- **相关内核符号：** debugfs_create_file

### soc_dp_stats

- **路径：** /sys/kernel/debug/<子系统>/soc_dp_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 soc_dp_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:863
- **相关内核符号：** debugfs_create_file

### soc_states

- **路径：** /sys/kernel/debug/<子系统>/soc_states
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 soc_states（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/telemetry/debugfs.c:937
- **相关内核符号：** debugfs_create_file

### soctherm

- **路径：** /sys/kernel/debug/<子系统>/soctherm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 soctherm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/tegra/soctherm.c:1459
- **相关内核符号：** debugfs_create_dir

### sof

- **路径：** /sys/kernel/debug/<子系统>/sof
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sof（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:321
- **相关内核符号：** debugfs_create_dir

### soft_start_timing

- **路径：** /sys/kernel/debug/<子系统>/soft_start_timing
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 soft_start_timing（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:358
- **相关内核符号：** debugfs_create_file

### softconnect

- **路径：** /sys/kernel/debug/<子系统>/softconnect
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 softconnect（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/musb/musb_debugfs.c:334
- **相关内核符号：** debugfs_create_file

### sound

- **路径：** /sys/kernel/debug/<子系统>/sound
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sound（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/core/sound.c:410
- **相关内核符号：** debugfs_create_dir

### soundwire

- **路径：** /sys/kernel/debug/<子系统>/soundwire
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 soundwire（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:369
- **相关内核符号：** debugfs_create_dir

### source_class

- **路径：** /sys/kernel/debug/<子系统>/source_class
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 source_class（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1405
- **相关内核符号：** debugfs_create_file

### source_namespace

- **路径：** /sys/kernel/debug/<子系统>/source_namespace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 source_namespace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1401
- **相关内核符号：** debugfs_create_file

### sp_frame_drop

- **路径：** /sys/kernel/debug/<子系统>/sp_frame_drop
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sp_frame_drop（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:222
- **相关内核符号：** debugfs_create_ulong

### sp_stop_timeout

- **路径：** /sys/kernel/debug/<子系统>/sp_stop_timeout
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sp_stop_timeout（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:218
- **相关内核符号：** debugfs_create_ulong

### space

- **路径：** /sys/kernel/debug/<子系统>/space
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 space（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/fault-inject.c:247
- **相关内核符号：** debugfs_create_atomic_t

### sparx5

- **路径：** /sys/kernel/debug/<子系统>/sparx5
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sparx5（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microchip/sparx5/sparx5_main.c:881
- **相关内核符号：** debugfs_create_dir

### spd

- **路径：** /sys/kernel/debug/<子系统>/spd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-dv-timings.c:1254
- **相关内核符号：** debugfs_create_file

### spectral_bins

- **路径：** /sys/kernel/debug/<子系统>/spectral_bins
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_bins（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/spectral.c:536
- **相关内核符号：** debugfs_create_file

### spectral_bins

- **路径：** /sys/kernel/debug/<子系统>/spectral_bins
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_bins（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/spectral.c:964
- **相关内核符号：** debugfs_create_file

### spectral_count

- **路径：** /sys/kernel/debug/<子系统>/spectral_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/spectral.c:532
- **相关内核符号：** debugfs_create_file

### spectral_count

- **路径：** /sys/kernel/debug/<子系统>/spectral_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/spectral.c:953
- **相关内核符号：** debugfs_create_file

### spectral_count

- **路径：** /sys/kernel/debug/<子系统>/spectral_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-spectral.c:1072
- **相关内核符号：** debugfs_create_file

### spectral_fft_period

- **路径：** /sys/kernel/debug/<子系统>/spectral_fft_period
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_fft_period（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-spectral.c:1080
- **相关内核符号：** debugfs_create_file

### spectral_period

- **路径：** /sys/kernel/debug/<子系统>/spectral_period
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_period（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-spectral.c:1076
- **相关内核符号：** debugfs_create_file

### spectral_scan_ctl

- **路径：** /sys/kernel/debug/<子系统>/spectral_scan_ctl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_scan_ctl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/spectral.c:528
- **相关内核符号：** debugfs_create_file

### spectral_scan_ctl

- **路径：** /sys/kernel/debug/<子系统>/spectral_scan_ctl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_scan_ctl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/spectral.c:942
- **相关内核符号：** debugfs_create_file

### spectral_scan_ctl

- **路径：** /sys/kernel/debug/<子系统>/spectral_scan_ctl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_scan_ctl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-spectral.c:1064
- **相关内核符号：** debugfs_create_file

### spectral_short_repeat

- **路径：** /sys/kernel/debug/<子系统>/spectral_short_repeat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spectral_short_repeat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/common-spectral.c:1068
- **相关内核符号：** debugfs_create_file

### speed

- **路径：** /sys/kernel/debug/<子系统>/speed
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 speed（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/dma_test.c:627
- **相关内核符号：** debugfs_create_file

### spin_multi

- **路径：** /sys/kernel/debug/<子系统>/spin_multi
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spin_multi（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/spinlock_test.c:123
- **相关内核符号：** debugfs_create_file_unsafe

### spin_single

- **路径：** /sys/kernel/debug/<子系统>/spin_single
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 spin_single（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/spinlock_test.c:121
- **相关内核符号：** debugfs_create_file_unsafe

### split_huge_pages

- **路径：** /sys/kernel/debug/<子系统>/split_huge_pages
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 split_huge_pages（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/huge_memory.c:4655
- **相关内核符号：** debugfs_create_file

### sq_ctx

- **路径：** /sys/kernel/debug/<子系统>/sq_ctx
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sq_ctx（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2755
- **相关内核符号：** debugfs_create_file

### sq_head

- **路径：** /sys/kernel/debug/<子系统>/sq_head
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sq_head（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2325
- **相关内核符号：** debugfs_create_u32

### sq_pend_skb_qlen

- **路径：** /sys/kernel/debug/<子系统>/sq_pend_skb_qlen
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sq_pend_skb_qlen（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2329
- **相关内核符号：** debugfs_create_u32

### sq_tail

- **路径：** /sys/kernel/debug/<子系统>/sq_tail
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sq_tail（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2327
- **相关内核符号：** debugfs_create_u32

### sram

- **路径：** /sys/kernel/debug/<子系统>/sram
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sram（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:543
- **相关内核符号：** debugfs_create_file

### sram

- **路径：** /sys/kernel/debug/<子系统>/sram
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sram（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:867
- **相关内核符号：** debugfs_create_file

### sram

- **路径：** /sys/kernel/debug/<子系统>/sram
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sram（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/sunxi/sunxi_sram.c:397
- **相关内核符号：** debugfs_create_file

### src_blk

- **路径：** /sys/kernel/debug/<子系统>/src_blk
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 src_blk（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_hw_sspp.c:656
- **相关内核符号：** debugfs_create_regset32

### src_node

- **路径：** /sys/kernel/debug/<子系统>/src_node
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 src_node（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:160
- **相关内核符号：** debugfs_create_str

### srsz

- **路径：** /sys/kernel/debug/<子系统>/srsz
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 srsz（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:238
- **相关内核符号：** debugfs_create_file

### ssp_debug_mode

- **路径：** /sys/kernel/debug/<子系统>/ssp_debug_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ssp_debug_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:652
- **相关内核符号：** debugfs_create_file

### sspp

- **路径：** /sys/kernel/debug/<子系统>/sspp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sspp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_kms.c:275
- **相关内核符号：** debugfs_create_dir

### ssqd

- **路径：** /sys/kernel/debug/<子系统>/ssqd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ssqd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/cio/qdio_debug.c:302
- **相关内核符号：** debugfs_create_file

### sst

- **路径：** /sys/kernel/debug/<子系统>/sst
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sst（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hsi/controllers/omap_ssi_port.c:162
- **相关内核符号：** debugfs_create_dir

### sta_tid_stats_mask

- **路径：** /sys/kernel/debug/<子系统>/sta_tid_stats_mask
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sta_tid_stats_mask（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2626
- **相关内核符号：** debugfs_create_file

### stackdepot

- **路径：** /sys/kernel/debug/<子系统>/stackdepot
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stackdepot（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/stackdepot.c:866
- **相关内核符号：** debugfs_create_dir

### stage2_levels

- **路径：** /sys/kernel/debug/<子系统>/stage2_levels
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stage2_levels（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm64/kvm/ptdump.c:266
- **相关内核符号：** debugfs_create_file

### stage2_page_tables

- **路径：** /sys/kernel/debug/<子系统>/stage2_page_tables
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stage2_page_tables（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm64/kvm/ptdump.c:262
- **相关内核符号：** debugfs_create_file

### stags

- **路径：** /sys/kernel/debug/<子系统>/stags
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stags（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/cxgb4/device.c:733
- **相关内核符号：** debugfs_create_file_size

### stall_reenable_time_us

- **路径：** /sys/kernel/debug/<子系统>/stall_reenable_time_us
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stall_reenable_time_us（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:381
- **相关内核符号：** debugfs_create_file

### start

- **路径：** /sys/kernel/debug/<子系统>/start
- **类型：** debugfs（x64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 start（debugfs_create_x64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/memtrace.c:191
- **相关内核符号：** debugfs_create_x64

### start_address

- **路径：** /sys/kernel/debug/<子系统>/start_address
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 start_address（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soundwire/debugfs.c:348
- **相关内核符号：** debugfs_create_file

### stat

- **路径：** /sys/kernel/debug/<子系统>/stat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/wti.c:195
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/pxa_dma.c:332
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/pxa_dma.c:352
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_crtc.c:1747
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lag/debugfs.c:173
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/bpf.c:243
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/phy/sfp.c:1852
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:177
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/staging/vc04_services/interface/vchiq_arm/vchiq_debugfs.c:129
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc2/debugfs.c:300
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/watchdog/mei_wdt.c:548
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/dlm/debug_fs.c:747
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-pcm.c:280
- **相关内核符号：** debugfs_create_file

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/atmel-mci.c:614
- **相关内核符号：** debugfs_create_u32

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/host/dw_mmc.c:180
- **相关内核符号：** debugfs_create_u32

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/atmel_usba_udc.c:215
- **相关内核符号：** debugfs_create_u32

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/soc-pcm.c:293
- **相关内核符号：** debugfs_create_u32

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:24
- **相关内核符号：** debugfs_create_ulong

### state

- **路径：** /sys/kernel/debug/<子系统>/state
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/debugfs.c:391
- **相关内核符号：** debugfs_create_x32

### state_dump

- **路径：** /sys/kernel/debug/<子系统>/state_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 state_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:2011
- **相关内核符号：** debugfs_create_file

### states

- **路径：** /sys/kernel/debug/<子系统>/states
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 states（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mhi/host/debugfs.c:384
- **相关内核符号：** debugfs_create_file

### static_address

- **路径：** /sys/kernel/debug/<子系统>/static_address
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 static_address（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1206
- **相关内核符号：** debugfs_create_file

### station

- **路径：** /sys/kernel/debug/<子系统>/station
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 station（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_key.c:344
- **相关内核符号：** debugfs_create_symlink

### stations

- **路径：** /sys/kernel/debug/<子系统>/stations
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stations（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs_netdev.c:1007
- **相关内核符号：** debugfs_create_dir

### statistics

- **路径：** /sys/kernel/debug/<子系统>/statistics
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 statistics（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:46
- **相关内核符号：** debugfs_create_dir

### statistics

- **路径：** /sys/kernel/debug/<子系统>/statistics
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 statistics（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/snic/snic_debugfs.c:23
- **相关内核符号：** debugfs_create_dir

### statistics

- **路径：** /sys/kernel/debug/<子系统>/statistics
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 statistics（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/mac80211/debugfs.c:702
- **相关内核符号：** debugfs_create_dir

### statistics

- **路径：** /sys/kernel/debug/<子系统>/statistics
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 statistics（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/cavium-octeon/oct_ilm.c:59
- **相关内核符号：** debugfs_create_file

### statistics

- **路径：** /sys/kernel/debug/<子系统>/statistics
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 statistics（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/pci/pci_debug.c:188
- **相关内核符号：** debugfs_create_file

### statistics

- **路径：** /sys/kernel/debug/<子系统>/statistics
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 statistics（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/block/dasd.c:1069
- **相关内核符号：** debugfs_create_file

### statistics

- **路径：** /sys/kernel/debug/<子系统>/statistics
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 statistics（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/cio/qdio_debug.c:300
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/allwinner/sun4i-ss/sun4i-ss-core.c:486
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/allwinner/sun8i-ce/sun8i-ce-core.c:1060
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/allwinner/sun8i-ss/sun8i-ss-core.c:886
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/amlogic/amlogic-gxl-core.c:284
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/bcm/util.c:496
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/cavium/nitrox/nitrox_debugfs.c:69
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/ccp/ccp-debugfs.c:302
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/ccp/ccp-debugfs.c:313
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/gemini/sl3516-ce-core.c:485
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/rockchip/rk3288_crypto.c:243
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/amd/ptdma/ptdma-debugfs.c:116
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/amd/ptdma/ptdma-debugfs.c:132
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/amd/ptdma/ptdma-debugfs.c:139
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/qcom/hidma_dbg.c:158
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/qcom/hidma_dbg.c:163
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_debugfs.c:422
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/common/siano/smsdvb-debugfs.c:368
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/usb/uvc/uvc_debugfs.c:86
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/ntb_transport.c:1245
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:688
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/snic/snic_debugfs.c:350
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/tty/serial/8250/8250_bcm7271.c:947
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/xfs/scrub/stats.c:339
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/module/stats.c:426
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/debugobjects.c:1249
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/stackdepot.c:867
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/backing-dev.c:237
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/kfence/core.c:802
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/fsl/fsl_ssi_dbg.c:133
- **相关内核符号：** debugfs_create_file

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:3116
- **相关内核符号：** debugfs_create_file_aux_num

### stats

- **路径：** /sys/kernel/debug/<子系统>/stats
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/cxgb4/device.c:736
- **相关内核符号：** debugfs_create_file_size

### stats_error

- **路径：** /sys/kernel/debug/<子系统>/stats_error
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats_error（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/rockchip/rkisp1/rkisp1-debug.c:214
- **相关内核符号：** debugfs_create_ulong

### stats_reset

- **路径：** /sys/kernel/debug/<子系统>/stats_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stats_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/iaa/iaa_crypto_stats.c:260
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:170
- **相关内核符号：** debugfs_create_dir

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/debugfs.c:1166
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_heartbeat_dbgfs.c:204
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/extcon/extcon-rtk-type-c.c:852
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/bridge/ti-sn65dsi86.c:1248
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_crtc.c:1744
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_encoder.c:2520
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/host1x/debug.c:177
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/fjes/fjes_debugfs.c:58
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/st/cw1200/debug.c:371
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/plr_tpmi.c:319
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/lenovo/ideapad-laptop.c:558
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/dbx500-prcmu.c:120
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/dma_test.c:632
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:454
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/f2fs/debug.c:842
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/core/jack.c:380
- **相关内核符号：** debugfs_create_file

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/gvt/debugfs.c:186
- **相关内核符号：** debugfs_create_file_unsafe

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mmc/core/block.c:3198
- **相关内核符号：** debugfs_create_file_unsafe

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/cmd.c:1606
- **相关内核符号：** debugfs_create_u8

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mei/main.c:1928
- **相关内核符号：** debugfs_create_ulong

### status

- **路径：** /sys/kernel/debug/<子系统>/status
- **类型：** debugfs（x16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status（debugfs_create_x16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/host/fault_inject.c:48
- **相关内核符号：** debugfs_create_x16

### status_all

- **路径：** /sys/kernel/debug/<子系统>/status_all
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 status_all（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/host1x/debug.c:178
- **相关内核符号：** debugfs_create_file

### stb_read

- **路径：** /sys/kernel/debug/<子系统>/stb_read
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stb_read（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmc/mp1_stb.c:298
- **相关内核符号：** debugfs_create_file

### stb_read

- **路径：** /sys/kernel/debug/<子系统>/stb_read
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stb_read（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmc/mp1_stb.c:301
- **相关内核符号：** debugfs_create_file

### stb_read_previous_boot

- **路径：** /sys/kernel/debug/<子系统>/stb_read_previous_boot
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stb_read_previous_boot（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmc/mp2_stb.c:201
- **相关内核符号：** debugfs_create_file

### steering

- **路径：** /sys/kernel/debug/<子系统>/steering
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 steering（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/steering/hws/debug.c:475
- **相关内核符号：** debugfs_create_dir

### steering

- **路径：** /sys/kernel/debug/<子系统>/steering
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 steering（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/steering/sws/dr_dbg.c:1170
- **相关内核符号：** debugfs_create_dir

### stf_barrier

- **路径：** /sys/kernel/debug/<子系统>/stf_barrier
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stf_barrier（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:430
- **相关内核符号：** debugfs_create_file_unsafe

### stop_on_err

- **路径：** /sys/kernel/debug/<子系统>/stop_on_err
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stop_on_err（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:1966
- **相关内核符号：** debugfs_create_file

### store_default

- **路径：** /sys/kernel/debug/<子系统>/store_default
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 store_default（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:361
- **相关内核符号：** debugfs_create_file

### stored_incompressible_pages

- **路径：** /sys/kernel/debug/<子系统>/stored_incompressible_pages
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stored_incompressible_pages（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1769
- **相关内核符号：** debugfs_create_file

### stored_pages

- **路径：** /sys/kernel/debug/<子系统>/stored_pages
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stored_pages（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1767
- **相关内核符号：** debugfs_create_file

### strace

- **路径：** /sys/kernel/debug/<子系统>/strace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 strace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:423
- **相关内核符号：** debugfs_create_file

### stream_context_array

- **路径：** /sys/kernel/debug/<子系统>/stream_context_array
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stream_context_array（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/xhci-debugfs.c:568
- **相关内核符号：** debugfs_create_file

### stream_id

- **路径：** /sys/kernel/debug/<子系统>/stream_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stream_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/xhci-debugfs.c:565
- **相关内核符号：** debugfs_create_file

### stsi

- **路径：** /sys/kernel/debug/<子系统>/stsi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 stsi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/sysinfo.c:517
- **相关内核符号：** debugfs_create_dir

### sub_domains

- **路径：** /sys/kernel/debug/<子系统>/sub_domains
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sub_domains（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3910
- **相关内核符号：** debugfs_create_file

### sub_fdts

- **路径：** /sys/kernel/debug/<子系统>/sub_fdts
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sub_fdts（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:124
- **相关内核符号：** debugfs_create_dir

### sub_fdts

- **路径：** /sys/kernel/debug/<子系统>/sub_fdts
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sub_fdts（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/kexec_handover_debugfs.c:182
- **相关内核符号：** debugfs_create_dir

### subscribed_events

- **路径：** /sys/kernel/debug/<子系统>/subscribed_events
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 subscribed_events（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/marvell/libertas/debugfs.c:721
- **相关内核符号：** debugfs_create_dir

### substate_live_status_registers

- **路径：** /sys/kernel/debug/<子系统>/substate_live_status_registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 substate_live_status_registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1407
- **相关内核符号：** debugfs_create_file

### substate_requirements

- **路径：** /sys/kernel/debug/<子系统>/substate_requirements
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 substate_requirements（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1416
- **相关内核符号：** debugfs_create_file

### substate_residencies

- **路径：** /sys/kernel/debug/<子系统>/substate_residencies
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 substate_residencies（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1398
- **相关内核符号：** debugfs_create_file

### substate_status_registers

- **路径：** /sys/kernel/debug/<子系统>/substate_status_registers
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 substate_status_registers（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/pmc/core.c:1404
- **相关内核符号：** debugfs_create_file

### summary

- **路径：** /sys/kernel/debug/<子系统>/summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dmaengine.c:133
- **相关内核符号：** debugfs_create_file

### summary

- **路径：** /sys/kernel/debug/<子系统>/summary
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 summary（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ptp/ptp_ocp.c:4365
- **相关内核符号：** debugfs_create_file

### sunrpc

- **路径：** /sys/kernel/debug/<子系统>/sunrpc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sunrpc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/sunrpc/debugfs.c:302
- **相关内核符号：** debugfs_create_dir

### supervision_timeout

- **路径：** /sys/kernel/debug/<子系统>/supervision_timeout
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 supervision_timeout（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1236
- **相关内核符号：** debugfs_create_file

### supply_map

- **路径：** /sys/kernel/debug/<子系统>/supply_map
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 supply_map（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:6484
- **相关内核符号：** debugfs_create_file

### supported

- **路径：** /sys/kernel/debug/<子系统>/supported
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 supported（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwspinlock/sun6i_hwspinlock.c:52
- **相关内核符号：** debugfs_create_file

### suppress_err

- **路径：** /sys/kernel/debug/<子系统>/suppress_err
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 suppress_err（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/fault.c:242
- **相关内核符号：** debugfs_create_bool

### suspend

- **路径：** /sys/kernel/debug/<子系统>/suspend
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 suspend（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:158
- **相关内核符号：** debugfs_create_bool

### suspend

- **路径：** /sys/kernel/debug/<子系统>/suspend
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 suspend（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm/mach-omap2/pm-debug.c:191
- **相关内核符号：** debugfs_create_file

### suspend_stats

- **路径：** /sys/kernel/debug/<子系统>/suspend_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 suspend_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/power/main.c:573
- **相关内核符号：** debugfs_create_file

### suspend_timeout_ms

- **路径：** /sys/kernel/debug/<子系统>/suspend_timeout_ms
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 suspend_timeout_ms（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/cros_ec_debugfs.c:509
- **相关内核符号：** debugfs_create_u16

### svs

- **路径：** /sys/kernel/debug/<子系统>/svs
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 svs（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/mediatek/mtk-svs.c:876
- **相关内核符号：** debugfs_create_dir

### sw_inject_enable

- **路径：** /sys/kernel/debug/<子系统>/sw_inject_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sw_inject_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/core/jack.c:368
- **相关内核符号：** debugfs_create_file

### sw_stat

- **路径：** /sys/kernel/debug/<子系统>/sw_stat
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sw_stat（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hns/hns_roce_debugfs.c:79
- **相关内核符号：** debugfs_create_dir

### sw_sync

- **路径：** /sys/kernel/debug/<子系统>/sw_sync
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sw_sync（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma-buf/sync_debug.c:119
- **相关内核符号：** debugfs_create_file_unsafe

### swgroups

- **路径：** /sys/kernel/debug/<子系统>/swgroups
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 swgroups（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/tegra-smmu.c:1094
- **相关内核符号：** debugfs_create_file

### switch

- **路径：** /sys/kernel/debug/<子系统>/switch
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 switch（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/vga/vga_switcheroo.c:922
- **相关内核符号：** debugfs_create_file

### sync

- **路径：** /sys/kernel/debug/<子系统>/sync
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sync（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma-buf/sync_debug.c:110
- **相关内核符号：** debugfs_create_dir

### sys_recovery

- **路径：** /sys/kernel/debug/<子系统>/sys_recovery
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sys_recovery（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1245
- **相关内核符号：** debugfs_create_file

### sys_recovery

- **路径：** /sys/kernel/debug/<子系统>/sys_recovery
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 sys_recovery（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:867
- **相关内核符号：** debugfs_create_file

### ta_if

- **路径：** /sys/kernel/debug/<子系统>/ta_if
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ta_if（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_psp_ta.c:377
- **相关内核符号：** debugfs_create_dir

### ta_invoke

- **路径：** /sys/kernel/debug/<子系统>/ta_invoke
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ta_invoke（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_psp_ta.c:385
- **相关内核符号：** debugfs_create_file

### ta_load

- **路径：** /sys/kernel/debug/<子系统>/ta_load
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ta_load（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_psp_ta.c:379
- **相关内核符号：** debugfs_create_file

### ta_unload

- **路径：** /sys/kernel/debug/<子系统>/ta_unload
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ta_unload（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_psp_ta.c:382
- **相关内核符号：** debugfs_create_file

### table0

- **路径：** /sys/kernel/debug/<子系统>/table0
- **类型：** debugfs（u32_array）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 table0（debugfs_create_u32_array）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:150
- **相关内核符号：** debugfs_create_u32_array

### table1

- **路径：** /sys/kernel/debug/<子系统>/table1
- **类型：** debugfs（u32_array）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 table1（debugfs_create_u32_array）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:155
- **相关内核符号：** debugfs_create_u32_array

### table_id

- **路径：** /sys/kernel/debug/<子系统>/table_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 table_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/mlx5/net/debug.c:48
- **相关内核符号：** debugfs_create_file

### tag

- **路径：** /sys/kernel/debug/<子系统>/tag
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tag（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:165
- **相关内核符号：** debugfs_create_u32

### tail

- **路径：** /sys/kernel/debug/<子系统>/tail
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tail（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:147
- **相关内核符号：** debugfs_create_file

### tail

- **路径：** /sys/kernel/debug/<子系统>/tail
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tail（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:174
- **相关内核符号：** debugfs_create_file

### tail

- **路径：** /sys/kernel/debug/<子系统>/tail
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tail（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:139
- **相关内核符号：** debugfs_create_u16

### tail

- **路径：** /sys/kernel/debug/<子系统>/tail
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tail（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:150
- **相关内核符号：** debugfs_create_u16

### tail

- **路径：** /sys/kernel/debug/<子系统>/tail
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tail（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:1636
- **相关内核符号：** debugfs_create_u32

### take_snapshot

- **路径：** /sys/kernel/debug/<子系统>/take_snapshot
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 take_snapshot（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:323
- **相关内核符号：** debugfs_create_file

### take_snapshot

- **路径：** /sys/kernel/debug/<子系统>/take_snapshot
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 take_snapshot（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:1550
- **相关内核符号：** debugfs_create_file

### tasks

- **路径：** /sys/kernel/debug/<子系统>/tasks
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tasks（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/nbd.c:1839
- **相关内核符号：** debugfs_create_file

### tasks

- **路径：** /sys/kernel/debug/<子系统>/tasks
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tasks（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/sunrpc/debugfs.c:163
- **相关内核符号：** debugfs_create_file

### tboot_log

- **路径：** /sys/kernel/debug/<子系统>/tboot_log
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tboot_log（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/tboot.c:424
- **相关内核符号：** debugfs_create_file

### tc

- **路径：** /sys/kernel/debug/<子系统>/tc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_tc.c:1087
- **相关内核符号：** debugfs_create_dir

### tce_tcam

- **路径：** /sys/kernel/debug/<子系统>/tce_tcam
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tce_tcam（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/meta/fbnic/fbnic_debugfs.c:240
- **相关内核符号：** debugfs_create_file

### tclk_settle

- **路径：** /sys/kernel/debug/<子系统>/tclk_settle
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tclk_settle（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/nxp/imx-mipi-csis.c:989
- **相关内核符号：** debugfs_create_u32

### tdsk

- **路径：** /sys/kernel/debug/<子系统>/tdsk
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tdsk（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:96
- **相关内核符号：** debugfs_create_blob

### tegra241_cmdqv

- **路径：** /sys/kernel/debug/<子系统>/tegra241_cmdqv
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tegra241_cmdqv（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/arm/arm-smmu-v3/tegra241-cmdqv.c:1025
- **相关内核符号：** debugfs_create_dir

### tegra_cbb_err

- **路径：** /sys/kernel/debug/<子系统>/tegra_cbb_err
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tegra_cbb_err（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/tegra/cbb/tegra-cbb.c:77
- **相关内核符号：** debugfs_create_file

### tegra_dfll_fcpu

- **路径：** /sys/kernel/debug/<子系统>/tegra_dfll_fcpu
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tegra_dfll_fcpu（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/clk/tegra/clk-dfll.c:1370
- **相关内核符号：** debugfs_create_dir

### telemetry

- **路径：** /sys/kernel/debug/<子系统>/telemetry
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 telemetry（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_tl_debugfs.c:710
- **相关内核符号：** debugfs_create_dir

### telemetry

- **路径：** /sys/kernel/debug/<子系统>/telemetry
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 telemetry（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/telemetry/debugfs.c:930
- **相关内核符号：** debugfs_create_dir

### temp

- **路径：** /sys/kernel/debug/<子系统>/temp
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temp（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/testing/zone.c:174
- **相关内核符号：** debugfs_create_file_unsafe

### temp_mode

- **路径：** /sys/kernel/debug/<子系统>/temp_mode
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temp_mode（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt7601u/debugfs.c:132
- **相关内核符号：** debugfs_create_u32

### temperature

- **路径：** /sys/kernel/debug/<子系统>/temperature
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temperature（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/memory/tegra/tegra210-emc-core.c:1757
- **相关内核符号：** debugfs_create_file

### temperature

- **路径：** /sys/kernel/debug/<子系统>/temperature
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temperature（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt76x02_debugfs.c:142
- **相关内核符号：** debugfs_create_u8

### temperature

- **路径：** /sys/kernel/debug/<子系统>/temperature
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temperature（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt7601u/debugfs.c:131
- **相关内核符号：** debugfs_create_u8

### temperature_0

- **路径：** /sys/kernel/debug/<子系统>/temperature_0
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temperature_0（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/int340x_thermal/platform_temperature_control.c:268
- **相关内核符号：** debugfs_create_file

### temperature_1

- **路径：** /sys/kernel/debug/<子系统>/temperature_1
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temperature_1（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/int340x_thermal/platform_temperature_control.c:269
- **相关内核符号：** debugfs_create_file

### temperature_2

- **路径：** /sys/kernel/debug/<子系统>/temperature_2
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 temperature_2（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/intel/int340x_thermal/platform_temperature_control.c:270
- **相关内核符号：** debugfs_create_file

### terminate_state

- **路径：** /sys/kernel/debug/<子系统>/terminate_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 terminate_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/pxp/intel_pxp_debugfs.c:89
- **相关内核符号：** debugfs_create_file

### test

- **路径：** /sys/kernel/debug/<子系统>/test
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 test（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xlnx/zynqmp_dp.c:2245
- **相关内核符号：** debugfs_create_dir

### test

- **路径：** /sys/kernel/debug/<子系统>/test
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 test（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1733
- **相关内核符号：** debugfs_create_file

### test

- **路径：** /sys/kernel/debug/<子系统>/test
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 test（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/dma_test.c:633
- **相关内核符号：** debugfs_create_file

### test1

- **路径：** /sys/kernel/debug/<子系统>/test1
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 test1（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:321
- **相关内核符号：** debugfs_create_bool

### test_client

- **路径：** /sys/kernel/debug/<子系统>/test_client
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 test_client（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/interconnect/debugfs-client.c:158
- **相关内核符号：** debugfs_create_dir

### test_event

- **路径：** /sys/kernel/debug/<子系统>/test_event
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 test_event（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/wilco_ec/debugfs.c:257
- **相关内核符号：** debugfs_create_file

### test_fpu

- **路径：** /sys/kernel/debug/<子系统>/test_fpu
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 test_fpu（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/test_fpu_glue.c:48
- **相关内核符号：** debugfs_create_file_unsafe

### testcase

- **路径：** /sys/kernel/debug/<子系统>/testcase
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 testcase（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/xilinx/xilinx_dpdma.c:458
- **相关内核符号：** debugfs_create_file

### testmode

- **路径：** /sys/kernel/debug/<子系统>/testmode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 testmode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc2/debugfs.c:301
- **相关内核符号：** debugfs_create_file

### testmode

- **路径：** /sys/kernel/debug/<子系统>/testmode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 testmode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/dwc3/debugfs.c:1028
- **相关内核符号：** debugfs_create_file

### testmode

- **路径：** /sys/kernel/debug/<子系统>/testmode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 testmode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/musb/musb_debugfs.c:332
- **相关内核符号：** debugfs_create_file

### tgt_counters

- **路径：** /sys/kernel/debug/<子系统>/tgt_counters
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tgt_counters（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:723
- **相关内核符号：** debugfs_create_file

### tgt_int_stats

- **路径：** /sys/kernel/debug/<子系统>/tgt_int_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tgt_int_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:492
- **相关内核符号：** debugfs_create_file

### tgt_port_database

- **路径：** /sys/kernel/debug/<子系统>/tgt_port_database
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tgt_port_database（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:726
- **相关内核符号：** debugfs_create_file

### tgt_rx_stats

- **路径：** /sys/kernel/debug/<子系统>/tgt_rx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tgt_rx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:496
- **相关内核符号：** debugfs_create_file

### tgt_sess

- **路径：** /sys/kernel/debug/<子系统>/tgt_sess
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tgt_sess（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/qla2xxx/qla_dfs.c:732
- **相关内核符号：** debugfs_create_file

### tgt_stats

- **路径：** /sys/kernel/debug/<子系统>/tgt_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tgt_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1797
- **相关内核符号：** debugfs_create_file

### tgt_tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tgt_tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tgt_tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:494
- **相关内核符号：** debugfs_create_file

### thermal

- **路径：** /sys/kernel/debug/<子系统>/thermal
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 thermal（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:180
- **相关内核符号：** debugfs_create_dir

### thermal_zones

- **路径：** /sys/kernel/debug/<子系统>/thermal_zones
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 thermal_zones（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:188
- **相关内核符号：** debugfs_create_dir

### threads_count

- **路径：** /sys/kernel/debug/<子系统>/threads_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 threads_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_perf.c:1367
- **相关内核符号：** debugfs_create_file

### threshold_

- **路径：** /sys/kernel/debug/<子系统>/threshold_
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 threshold_（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_pf_debugfs.c:325
- **相关内核符号：** debugfs_create_file_unsafe

### ths_settle

- **路径：** /sys/kernel/debug/<子系统>/ths_settle
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ths_settle（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/nxp/imx-mipi-csis.c:991
- **相关内核符号：** debugfs_create_u32

### thunderbolt

- **路径：** /sys/kernel/debug/<子系统>/thunderbolt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 thunderbolt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:2547
- **相关内核符号：** debugfs_create_dir

### tile0

- **路径：** /sys/kernel/debug/<子系统>/tile0
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tile0（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_tile_debugfs.c:54
- **相关内核符号：** debugfs_create_dir

### time

- **路径：** /sys/kernel/debug/<子系统>/time
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 time（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/arm/mach-omap2/pm-debug.c:232
- **相关内核符号：** debugfs_create_file

### time_in_state_ms

- **路径：** /sys/kernel/debug/<子系统>/time_in_state_ms
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 time_in_state_ms（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:507
- **相关内核符号：** debugfs_create_file

### timecard

- **路径：** /sys/kernel/debug/<子系统>/timecard
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timecard（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ptp/ptp_ocp.c:4381
- **相关内核符号：** debugfs_create_dir

### timeout

- **路径：** /sys/kernel/debug/<子系统>/timeout
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timeout（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/mlx5/main.c:4718
- **相关内核符号：** debugfs_create_file

### timeout

- **路径：** /sys/kernel/debug/<子系统>/timeout
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timeout（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/nbd.c:1841
- **相关内核符号：** debugfs_create_u32

### timeout_cnt

- **路径：** /sys/kernel/debug/<子系统>/timeout_cnt
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timeout_cnt（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-npcm7xx.c:2488
- **相关内核符号：** debugfs_create_u64

### timeout_locked

- **路径：** /sys/kernel/debug/<子系统>/timeout_locked
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timeout_locked（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/accel/habanalabs/common/debugfs.c:2017
- **相关内核符号：** debugfs_create_file

### timeout_ms

- **路径：** /sys/kernel/debug/<子系统>/timeout_ms
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timeout_ms（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bus/mhi/host/debugfs.c:396
- **相关内核符号：** debugfs_create_file

### times

- **路径：** /sys/kernel/debug/<子系统>/times
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 times（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/fault-inject.c:246
- **相关内核符号：** debugfs_create_atomic_t

### timestamp

- **路径：** /sys/kernel/debug/<子系统>/timestamp
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timestamp（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:3921
- **相关内核符号：** debugfs_create_u64

### timing

- **路径：** /sys/kernel/debug/<子系统>/timing
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timing（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kvm/timing.c:210
- **相关内核符号：** debugfs_create_file

### timings

- **路径：** /sys/kernel/debug/<子系统>/timings
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 timings（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kvm/book3s_hv.c:2949
- **相关内核符号：** debugfs_create_file

### tirn

- **路径：** /sys/kernel/debug/<子系统>/tirn
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tirn（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/mlx5/net/debug.c:26
- **相关内核符号：** debugfs_create_file

### tkek

- **路径：** /sys/kernel/debug/<子系统>/tkek
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tkek（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/caam/debugfs.c:91
- **相关内核符号：** debugfs_create_blob

### tlb

- **路径：** /sys/kernel/debug/<子系统>/tlb
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tlb（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/iommu/omap-iommu-debug.c:254
- **相关内核符号：** debugfs_create_file

### tlb_local_single_page_flush_ceiling

- **路径：** /sys/kernel/debug/<子系统>/tlb_local_single_page_flush_ceiling
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tlb_local_single_page_flush_ceiling（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/book3s64/radix_tlb.c:1582
- **相关内核符号：** debugfs_create_u32

### tlb_single_page_flush_ceiling

- **路径：** /sys/kernel/debug/<子系统>/tlb_single_page_flush_ceiling
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tlb_single_page_flush_ceiling（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/mm/tlb.c:1831
- **相关内核符号：** debugfs_create_file

### tlb_single_page_flush_ceiling

- **路径：** /sys/kernel/debug/<子系统>/tlb_single_page_flush_ceiling
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tlb_single_page_flush_ceiling（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/book3s64/radix_tlb.c:1580
- **相关内核符号：** debugfs_create_u32

### tlb_skip

- **路径：** /sys/kernel/debug/<子系统>/tlb_skip
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tlb_skip（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/microblaze/kernel/setup.c:195
- **相关内核符号：** debugfs_create_u32

### tlbie_enabled

- **路径：** /sys/kernel/debug/<子系统>/tlbie_enabled
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tlbie_enabled（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/mm/book3s64/pgtable.c:617
- **相关内核符号：** debugfs_create_bool

### tls

- **路径：** /sys/kernel/debug/<子系统>/tls
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tls（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_accel/ktls.c:186
- **相关内核符号：** debugfs_create_dir

### tls_concat

- **路径：** /sys/kernel/debug/<子系统>/tls_concat
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tls_concat（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:182
- **相关内核符号：** debugfs_create_file

### tls_key

- **路径：** /sys/kernel/debug/<子系统>/tls_key
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tls_key（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvme/target/debugfs.c:184
- **相关内核符号：** debugfs_create_file

### tm_topo

- **路径：** /sys/kernel/debug/<子系统>/tm_topo
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tm_topo（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2753
- **相关内核符号：** debugfs_create_file

### tm_tree

- **路径：** /sys/kernel/debug/<子系统>/tm_tree
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tm_tree（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:2751
- **相关内核符号：** debugfs_create_file

### tod_status

- **路径：** /sys/kernel/debug/<子系统>/tod_status
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tod_status（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ptp/ptp_ocp.c:4368
- **相关内核符号：** debugfs_create_file

### topo

- **路径：** /sys/kernel/debug/<子系统>/topo
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 topo（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/cpu/debugfs.c:88
- **相关内核符号：** debugfs_create_dir

### topology

- **路径：** /sys/kernel/debug/<子系统>/topology
- **类型：** debugfs（symlink）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 topology（debugfs_create_symlink）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/sysinfo.c:530
- **相关内核符号：** debugfs_create_symlink

### topology_name

- **路径：** /sys/kernel/debug/<子系统>/topology_name
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 topology_name（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/pcm.c:1052
- **相关内核符号：** debugfs_create_file

### total_gpios

- **路径：** /sys/kernel/debug/<子系统>/total_gpios
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 total_gpios（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/dell/alienware-wmi-wmax.c:1522
- **相关内核符号：** debugfs_create_u32

### total_idle_time

- **路径：** /sys/kernel/debug/<子系统>/total_idle_time
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 total_idle_time（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/pmdomain/core.c:3916
- **相关内核符号：** debugfs_create_file

### total_order

- **路径：** /sys/kernel/debug/<子系统>/total_order
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 total_order（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_perf.c:1373
- **相关内核符号：** debugfs_create_u8

### total_ps_duration

- **路径：** /sys/kernel/debug/<子系统>/total_ps_duration
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 total_ps_duration（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:887
- **相关内核符号：** debugfs_create_file

### total_trans

- **路径：** /sys/kernel/debug/<子系统>/total_trans
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 total_trans（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:513
- **相关内核符号：** debugfs_create_u32

### total_ts

- **路径：** /sys/kernel/debug/<子系统>/total_ts
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 total_ts（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hte/hte.c:114
- **相关内核符号：** debugfs_create_u32

### tp_dim

- **路径：** /sys/kernel/debug/<子系统>/tp_dim
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tp_dim（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/input/keyboard/applespi.c:1788
- **相关内核符号：** debugfs_create_file

### tpc

- **路径：** /sys/kernel/debug/<子系统>/tpc
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tpc（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt76x02_debugfs.c:143
- **相关内核符号：** debugfs_create_bool

### tpc

- **路径：** /sys/kernel/debug/<子系统>/tpc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tpc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1455
- **相关内核符号：** debugfs_create_file

### tpc_stats

- **路径：** /sys/kernel/debug/<子系统>/tpc_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tpc_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2606
- **相关内核符号：** debugfs_create_file

### tpc_stats

- **路径：** /sys/kernel/debug/<子系统>/tpc_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tpc_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1491
- **相关内核符号：** debugfs_create_file

### tpc_stats_final

- **路径：** /sys/kernel/debug/<子系统>/tpc_stats_final
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tpc_stats_final（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2631
- **相关内核符号：** debugfs_create_file

### tpc_stats_type

- **路径：** /sys/kernel/debug/<子系统>/tpc_stats_type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tpc_stats_type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1493
- **相关内核符号：** debugfs_create_file

### tplg_name

- **路径：** /sys/kernel/debug/<子系统>/tplg_name
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tplg_name（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:353
- **相关内核符号：** debugfs_create_str

### tplg_path

- **路径：** /sys/kernel/debug/<子系统>/tplg_path
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tplg_path（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/debug.c:349
- **相关内核符号：** debugfs_create_str

### trace

- **路径：** /sys/kernel/debug/<子系统>/trace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/htmdump.c:429
- **相关内核符号：** debugfs_create_file

### trace

- **路径：** /sys/kernel/debug/<子系统>/trace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:335
- **相关内核符号：** debugfs_create_file

### trace

- **路径：** /sys/kernel/debug/<子系统>/trace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/staging/vc04_services/interface/vchiq_arm/vchiq_debugfs.c:111
- **相关内核符号：** debugfs_create_file

### trace

- **路径：** /sys/kernel/debug/<子系统>/trace
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/sof/ipc3-dtrace.c:416
- **相关内核符号：** debugfs_create_file

### trace

- **路径：** /sys/kernel/debug/<子系统>/trace
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/memtrace.c:190
- **相关内核符号：** debugfs_create_file_unsafe

### trace_aging_period

- **路径：** /sys/kernel/debug/<子系统>/trace_aging_period
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace_aging_period（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:428
- **相关内核符号：** debugfs_create_u32

### trace_cmdbuf

- **路径：** /sys/kernel/debug/<子系统>/trace_cmdbuf
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace_cmdbuf（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/host1x/debug.c:181
- **相关内核符号：** debugfs_create_u32

### trace_control

- **路径：** /sys/kernel/debug/<子系统>/trace_control
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace_control（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:424
- **相关内核符号：** debugfs_create_file

### trace_fifo_full_period

- **路径：** /sys/kernel/debug/<子系统>/trace_fifo_full_period
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace_fifo_full_period（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/soc/intel/avs/debugfs.c:430
- **相关内核符号：** debugfs_create_u32

### trace_rss

- **路径：** /sys/kernel/debug/<子系统>/trace_rss
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trace_rss（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/chelsio/cxgb4/cxgb4_debugfs.c:3889
- **相关内核符号：** debugfs_create_bool

### tracing

- **路径：** /sys/kernel/debug/<子系统>/tracing
- **类型：** debugfs（automount）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tracing（debugfs_create_automount）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/trace/trace.c:10494
- **相关内核符号：** debugfs_create_automount

### tracing_enable

- **路径：** /sys/kernel/debug/<子系统>/tracing_enable
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tracing_enable（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/fnic/fnic_debugfs.c:329
- **相关内核符号：** debugfs_create_file

### trans

- **路径：** /sys/kernel/debug/<子系统>/trans
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trans（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/iwl-drv.c:1947
- **相关内核符号：** debugfs_create_dir

### trans_table

- **路径：** /sys/kernel/debug/<子系统>/trans_table
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trans_table（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/thermal_debugfs.c:504
- **相关内核符号：** debugfs_create_file

### transport

- **路径：** /sys/kernel/debug/<子系统>/transport
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 transport（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/qat/qat_common/adf_transport.c:500
- **相关内核符号：** debugfs_create_dir

### transport

- **路径：** /sys/kernel/debug/<子系统>/transport
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 transport（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2984
- **相关内核符号：** debugfs_create_dir

### trap_flow_action_cookie

- **路径：** /sys/kernel/debug/<子系统>/trap_flow_action_cookie
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trap_flow_action_cookie（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:332
- **相关内核符号：** debugfs_create_file

### trigger

- **路径：** /sys/kernel/debug/<子系统>/trigger
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trigger（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4625
- **相关内核符号：** debugfs_create_file

### trigger

- **路径：** /sys/kernel/debug/<子系统>/trigger
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trigger（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpio/gpio-sloppy-logic-analyzer.c:294
- **相关内核符号：** debugfs_create_file_unsafe

### trigger

- **路径：** /sys/kernel/debug/<子系统>/trigger
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trigger（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_msi_test.c:290
- **相关内核符号：** debugfs_create_file_unsafe

### trigger_dump

- **路径：** /sys/kernel/debug/<子系统>/trigger_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trigger_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4928
- **相关内核符号：** debugfs_create_file

### trigger_mode

- **路径：** /sys/kernel/debug/<子系统>/trigger_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trigger_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4621
- **相关内核符号：** debugfs_create_file

### trigger_msk

- **路径：** /sys/kernel/debug/<子系统>/trigger_msk
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trigger_msk（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4629
- **相关内核符号：** debugfs_create_file

### trunc_size

- **路径：** /sys/kernel/debug/<子系统>/trunc_size
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 trunc_size（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/psample.c:225
- **相关内核符号：** debugfs_create_u32

### ts_coeff_cal5

- **路径：** /sys/kernel/debug/<子系统>/ts_coeff_cal5
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ts_coeff_cal5（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/mr75203.c:235
- **相关内核符号：** debugfs_create_u32

### ts_coeff_g

- **路径：** /sys/kernel/debug/<子系统>/ts_coeff_g
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ts_coeff_g（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/mr75203.c:233
- **相关内核符号：** debugfs_create_u32

### ts_coeff_h

- **路径：** /sys/kernel/debug/<子系统>/ts_coeff_h
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ts_coeff_h（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/mr75203.c:231
- **相关内核符号：** debugfs_create_u32

### ts_coeff_j

- **路径：** /sys/kernel/debug/<子系统>/ts_coeff_j
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ts_coeff_j（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/mr75203.c:237
- **相关内核符号：** debugfs_create_file

### ts_requested

- **路径：** /sys/kernel/debug/<子系统>/ts_requested
- **类型：** debugfs（atomic_t）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ts_requested（debugfs_create_atomic_t）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hte/hte.c:112
- **相关内核符号：** debugfs_create_atomic_t

### tsens

- **路径：** /sys/kernel/debug/<子系统>/tsens
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tsens（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/qcom/tsens.c:864
- **相关内核符号：** debugfs_create_dir

### tso_state

- **路径：** /sys/kernel/debug/<子系统>/tso_state
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tso_state（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/loongarch/kernel/kdebugfs.c:161
- **相关内核符号：** debugfs_create_file

### tst_disable_bgt

- **路径：** /sys/kernel/debug/<子系统>/tst_disable_bgt
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tst_disable_bgt（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:619
- **相关内核符号：** debugfs_create_file

### tst_emulate_bitflips

- **路径：** /sys/kernel/debug/<子系统>/tst_emulate_bitflips
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tst_emulate_bitflips（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:623
- **相关内核符号：** debugfs_create_file

### tst_emulate_io_failures

- **路径：** /sys/kernel/debug/<子系统>/tst_emulate_io_failures
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tst_emulate_io_failures（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:628
- **相关内核符号：** debugfs_create_file

### tst_emulate_power_cut

- **路径：** /sys/kernel/debug/<子系统>/tst_emulate_power_cut
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tst_emulate_power_cut（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:633
- **相关内核符号：** debugfs_create_file

### tst_emulate_power_cut_max

- **路径：** /sys/kernel/debug/<子系统>/tst_emulate_power_cut_max
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tst_emulate_power_cut_max（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:642
- **相关内核符号：** debugfs_create_file

### tst_emulate_power_cut_min

- **路径：** /sys/kernel/debug/<子系统>/tst_emulate_power_cut_min
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tst_emulate_power_cut_min（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:638
- **相关内核符号：** debugfs_create_file

### tt_shrink

- **路径：** /sys/kernel/debug/<子系统>/tt_shrink
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tt_shrink（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/ttm/ttm_tt.c:474
- **相关内核符号：** debugfs_create_file

### ttm

- **路径：** /sys/kernel/debug/<子系统>/ttm
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ttm（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/ttm/ttm_device.c:82
- **相关内核符号：** debugfs_create_dir

### ttm_page_pool

- **路径：** /sys/kernel/debug/<子系统>/ttm_page_pool
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ttm_page_pool（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_ttm.c:2747
- **相关内核符号：** debugfs_create_file

### ttm_page_pool

- **路径：** /sys/kernel/debug/<子系统>/ttm_page_pool
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ttm_page_pool（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/radeon/radeon_ttm.c:899
- **相关内核符号：** debugfs_create_file

### tty_status

- **路径：** /sys/kernel/debug/<子系统>/tty_status
- **类型：** debugfs（x8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tty_status（debugfs_create_x8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/caif/caif_serial.c:107
- **相关内核符号：** debugfs_create_x8

### tunable_scaling

- **路径：** /sys/kernel/debug/<子系统>/tunable_scaling
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tunable_scaling（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:509
- **相关内核符号：** debugfs_create_file

### tunnels

- **路径：** /sys/kernel/debug/<子系统>/tunnels
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tunnels（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/l2tp/l2tp_debugfs.c:329
- **相关内核符号：** debugfs_create_file

### turbo

- **路径：** /sys/kernel/debug/<子系统>/turbo
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 turbo（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:157
- **相关内核符号：** debugfs_create_bool

### twt

- **路径：** /sys/kernel/debug/<子系统>/twt
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 twt（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:1789
- **相关内核符号：** debugfs_create_dir

### tx

- **路径：** /sys/kernel/debug/<子系统>/tx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/en_accel/ktls_tx.c:903
- **相关内核符号：** debugfs_create_dir

### tx

- **路径：** /sys/kernel/debug/<子系统>/tx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/netronome/nfp/nfp_net_debugfs.c:148
- **相关内核符号：** debugfs_create_dir

### tx99

- **路径：** /sys/kernel/debug/<子系统>/tx99
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx99（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/tx99.c:273
- **相关内核符号：** debugfs_create_file

### tx99_power

- **路径：** /sys/kernel/debug/<子系统>/tx99_power
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx99_power（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/tx99.c:276
- **相关内核符号：** debugfs_create_file

### tx_agg_tid_enable

- **路径：** /sys/kernel/debug/<子系统>/tx_agg_tid_enable
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_agg_tid_enable（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlegacy/4965-rs.c:2753
- **相关内核符号：** debugfs_create_u8

### tx_agg_tid_enable

- **路径：** /sys/kernel/debug/<子系统>/tx_agg_tid_enable
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_agg_tid_enable（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/dvm/rs.c:3250
- **相关内核符号：** debugfs_create_u8

### tx_agg_tid_enable

- **路径：** /sys/kernel/debug/<子系统>/tx_agg_tid_enable
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_agg_tid_enable（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/intel/iwlwifi/mvm/rs.c:4078
- **相关内核符号：** debugfs_create_u8

### tx_chainmask

- **路径：** /sys/kernel/debug/<子系统>/tx_chainmask
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_chainmask（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1412
- **相关内核符号：** debugfs_create_u8

### tx_complete_cnt

- **路径：** /sys/kernel/debug/<子系统>/tx_complete_cnt
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_complete_cnt（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/i2c/busses/i2c-npcm7xx.c:2489
- **相关内核符号：** debugfs_create_u64

### tx_dbg_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_dbg_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_dbg_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:805
- **相关内核符号：** debugfs_create_file

### tx_hang_reset

- **路径：** /sys/kernel/debug/<子系统>/tx_hang_reset
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_hang_reset（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt76x02_debugfs.c:155
- **相关内核符号：** debugfs_create_u32

### tx_ibs_state

- **路径：** /sys/kernel/debug/<子系统>/tx_ibs_state
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_ibs_state（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:671
- **相关内核符号：** debugfs_create_u8

### tx_idle_delay

- **路径：** /sys/kernel/debug/<子系统>/tx_idle_delay
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_idle_delay（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:699
- **相关内核符号：** debugfs_create_u32

### tx_max

- **路径：** /sys/kernel/debug/<子系统>/tx_max
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_max（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:424
- **相关内核符号：** debugfs_create_u16

### tx_max

- **路径：** /sys/kernel/debug/<子系统>/tx_max
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_max（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:1302
- **相关内核符号：** debugfs_create_u16

### tx_max_msg

- **路径：** /sys/kernel/debug/<子系统>/tx_max_msg
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_max_msg（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:3005
- **相关内核符号：** debugfs_create_u32

### tx_max_pending

- **路径：** /sys/kernel/debug/<子系统>/tx_max_pending
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_max_pending（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/ethtool.c:271
- **相关内核符号：** debugfs_create_u32

### tx_opcode_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_opcode_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_opcode_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/hfi1/debugfs.c:1174
- **相关内核符号：** debugfs_create_file

### tx_power_loop

- **路径：** /sys/kernel/debug/<子系统>/tx_power_loop
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_power_loop（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/silabs/wfx/debug.c:326
- **相关内核符号：** debugfs_create_file

### tx_qp_err_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_qp_err_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_qp_err_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:795
- **相关内核符号：** debugfs_create_file

### tx_share

- **路径：** /sys/kernel/debug/<子系统>/tx_share
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_share（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:422
- **相关内核符号：** debugfs_create_u16

### tx_share

- **路径：** /sys/kernel/debug/<子系统>/tx_share
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_share（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/dev.c:1301
- **相关内核符号：** debugfs_create_u16

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/octeontx2/af/rvu_debugfs.c:527
- **相关内核符号：** debugfs_create_dir

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:785
- **相关内核符号：** debugfs_create_file

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debugfs_sta.c:775
- **相关内核符号：** debugfs_create_file

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs_sta.c:858
- **相关内核符号：** debugfs_create_file

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1244
- **相关内核符号：** debugfs_create_file

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7921/debugfs.c:283
- **相关内核符号：** debugfs_create_file

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7925/debugfs.c:308
- **相关内核符号：** debugfs_create_file

### tx_stats

- **路径：** /sys/kernel/debug/<子系统>/tx_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7996/debugfs.c:866
- **相关内核符号：** debugfs_create_file

### tx_vote

- **路径：** /sys/kernel/debug/<子系统>/tx_vote
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_vote（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:685
- **相关内核符号：** debugfs_create_bool

### tx_votes_off

- **路径：** /sys/kernel/debug/<子系统>/tx_votes_off
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_votes_off（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:687
- **相关内核符号：** debugfs_create_u64

### tx_votes_on

- **路径：** /sys/kernel/debug/<子系统>/tx_votes_on
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 tx_votes_on（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:686
- **相关内核符号：** debugfs_create_u64

### txdnldready

- **路径：** /sys/kernel/debug/<子系统>/txdnldready
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 txdnldready（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/btmrvl_debugfs.c:177
- **相关内核符号：** debugfs_create_u8

### txinfo

- **路径：** /sys/kernel/debug/<子系统>/txinfo
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 txinfo（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mediatek/mtk_wed_debugfs.c:624
- **相关内核符号：** debugfs_create_file_unsafe

### txpower_sku

- **路径：** /sys/kernel/debug/<子系统>/txpower_sku
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 txpower_sku（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/mediatek/mt76/mt7915/debugfs.c:1256
- **相关内核符号：** debugfs_create_file

### txq_dump

- **路径：** /sys/kernel/debug/<子系统>/txq_dump
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 txq_dump（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microsoft/mana/mana_en.c:2337
- **相关内核符号：** debugfs_create_file

### type

- **路径：** /sys/kernel/debug/<子系统>/type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:490
- **相关内核符号：** debugfs_create_file

### type

- **路径：** /sys/kernel/debug/<子系统>/type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/lag/debugfs.c:171
- **相关内核符号：** debugfs_create_file

### type

- **路径：** /sys/kernel/debug/<子系统>/type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/phy/mediatek/phy-mtk-tphy.c:659
- **相关内核符号：** debugfs_create_file

### type

- **路径：** /sys/kernel/debug/<子系统>/type
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 type（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** sound/core/jack.c:384
- **相关内核符号：** debugfs_create_file

### type

- **路径：** /sys/kernel/debug/<子系统>/type
- **类型：** debugfs（str）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 type（debugfs_create_str）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/firmware/arm_scmi/driver.c:2995
- **相关内核符号：** debugfs_create_str

### type

- **路径：** /sys/kernel/debug/<子系统>/type
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 type（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/kdebugfs.c:85
- **相关内核符号：** debugfs_create_x32

### type_c

- **路径：** /sys/kernel/debug/<子系统>/type_c
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 type_c（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/extcon/extcon-rtk-type-c.c:847
- **相关内核符号：** debugfs_create_dir

### uA_load

- **路径：** /sys/kernel/debug/<子系统>/uA_load
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uA_load（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:1868
- **相关内核符号：** debugfs_create_u32

### u_amp

- **路径：** /sys/kernel/debug/<子系统>/u_amp
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 u_amp（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:121
- **相关内核符号：** debugfs_create_ulong

### u_volt_max

- **路径：** /sys/kernel/debug/<子系统>/u_volt_max
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 u_volt_max（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:118
- **相关内核符号：** debugfs_create_ulong

### u_volt_min

- **路径：** /sys/kernel/debug/<子系统>/u_volt_min
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 u_volt_min（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:115
- **相关内核符号：** debugfs_create_ulong

### u_volt_target

- **路径：** /sys/kernel/debug/<子系统>/u_volt_target
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 u_volt_target（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:112
- **相关内核符号：** debugfs_create_ulong

### u_watt

- **路径：** /sys/kernel/debug/<子系统>/u_watt
- **类型：** debugfs（ulong）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 u_watt（debugfs_create_ulong）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/opp/debugfs.c:124
- **相关内核符号：** debugfs_create_ulong

### uaccess_flush

- **路径：** /sys/kernel/debug/<子系统>/uaccess_flush
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uaccess_flush（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/security.c:861
- **相关内核符号：** debugfs_create_file

### ubi

- **路径：** /sys/kernel/debug/<子系统>/ubi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ubi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/mtd/ubi/debug.c:302
- **相关内核符号：** debugfs_create_dir

### uc

- **路径：** /sys/kernel/debug/<子系统>/uc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/i915/gt/uc/intel_uc_debugfs.c:54
- **相关内核符号：** debugfs_create_dir

### uc

- **路径：** /sys/kernel/debug/<子系统>/uc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_guc_debugfs.c:59
- **相关内核符号：** debugfs_create_dir

### uc

- **路径：** /sys/kernel/debug/<子系统>/uc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_uc_debugfs.c:21
- **相关内核符号：** debugfs_create_dir

### ucast

- **路径：** /sys/kernel/debug/<子系统>/ucast
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ucast（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vdpa/mlx5/net/debug.c:117
- **相关内核符号：** debugfs_create_dir

### ucsi

- **路径：** /sys/kernel/debug/<子系统>/ucsi
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ucsi（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/ucsi/debugfs.c:136
- **相关内核符号：** debugfs_create_dir

### udcstate

- **路径：** /sys/kernel/debug/<子系统>/udcstate
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 udcstate（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/pxa27x_udc.c:211
- **相关内核符号：** debugfs_create_file

### udp_ports

- **路径：** /sys/kernel/debug/<子系统>/udp_ports
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 udp_ports（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:142
- **相关内核符号：** debugfs_create_dir

### udp_ports_ipv4_only

- **路径：** /sys/kernel/debug/<子系统>/udp_ports_ipv4_only
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 udp_ports_ipv4_only（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:204
- **相关内核符号：** debugfs_create_bool

### udp_ports_open_only

- **路径：** /sys/kernel/debug/<子系统>/udp_ports_open_only
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 udp_ports_open_only（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:202
- **相关内核符号：** debugfs_create_bool

### udp_ports_shared

- **路径：** /sys/kernel/debug/<子系统>/udp_ports_shared
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 udp_ports_shared（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:206
- **相关内核符号：** debugfs_create_bool

### udp_ports_static_iana_vxlan

- **路径：** /sys/kernel/debug/<子系统>/udp_ports_static_iana_vxlan
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 udp_ports_static_iana_vxlan（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:208
- **相关内核符号：** debugfs_create_bool

### udp_ports_sync_all

- **路径：** /sys/kernel/debug/<子系统>/udp_ports_sync_all
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 udp_ports_sync_all（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/netdevsim/udp_tunnels.c:200
- **相关内核符号：** debugfs_create_bool

### ufshcd

- **路径：** /sys/kernel/debug/<子系统>/ufshcd
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 ufshcd（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ufs/core/ufs-debugfs.c:26
- **相关内核符号：** debugfs_create_dir

### uhci

- **路径：** /sys/kernel/debug/<子系统>/uhci
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uhci（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/uhci-hcd.c:876
- **相关内核符号：** debugfs_create_dir

### unaligned_action

- **路径：** /sys/kernel/debug/<子系统>/unaligned_action
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 unaligned_action（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/unaligned.c:1609
- **相关内核符号：** debugfs_create_u32

### unaligned_instructions

- **路径：** /sys/kernel/debug/<子系统>/unaligned_instructions
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 unaligned_instructions（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/mips/kernel/unaligned.c:1607
- **相关内核符号：** debugfs_create_u32

### unaligned_instructions_kernel

- **路径：** /sys/kernel/debug/<子系统>/unaligned_instructions_kernel
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 unaligned_instructions_kernel（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/loongarch/kernel/unaligned.c:487
- **相关内核符号：** debugfs_create_u32

### unaligned_instructions_user

- **路径：** /sys/kernel/debug/<子系统>/unaligned_instructions_user
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 unaligned_instructions_user（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/loongarch/kernel/unaligned.c:485
- **相关内核符号：** debugfs_create_u32

### unit_modifier

- **路径：** /sys/kernel/debug/<子系统>/unit_modifier
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 unit_modifier（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/hp-wmi-sensors.c:1373
- **相关内核符号：** debugfs_create_file

### unloaded_tainted

- **路径：** /sys/kernel/debug/<子系统>/unloaded_tainted
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 unloaded_tainted（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/module/tracking.c:122
- **相关内核符号：** debugfs_create_file

### unusable_index

- **路径：** /sys/kernel/debug/<子系统>/unusable_index
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 unusable_index（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/vmstat.c:2421
- **相关内核符号：** debugfs_create_file

### update_config

- **路径：** /sys/kernel/debug/<子系统>/update_config
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 update_config（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:4606
- **相关内核符号：** debugfs_create_file

### update_policy

- **路径：** /sys/kernel/debug/<子系统>/update_policy
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 update_policy（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/amd/pmf/tee-if.c:403
- **相关内核符号：** debugfs_create_file

### upthreshold

- **路径：** /sys/kernel/debug/<子系统>/upthreshold
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 upthreshold（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/msm_debugfs.c:389
- **相关内核符号：** debugfs_create_u32

### uptime

- **路径：** /sys/kernel/debug/<子系统>/uptime
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uptime（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/corsair-psu.c:758
- **相关内核符号：** debugfs_create_file

### uptime

- **路径：** /sys/kernel/debug/<子系统>/uptime
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uptime（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/cros_ec_debugfs.c:503
- **相关内核符号：** debugfs_create_file

### uptime_total

- **路径：** /sys/kernel/debug/<子系统>/uptime_total
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uptime_total（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/corsair-psu.c:759
- **相关内核符号：** debugfs_create_file

### usb

- **路径：** /sys/kernel/debug/<子系统>/usb
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 usb（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/common/common.c:437
- **相关内核符号：** debugfs_create_dir

### usbd

- **路径：** /sys/kernel/debug/<子系统>/usbd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 usbd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/gadget/udc/bcm63xx_udc.c:2244
- **相关内核符号：** debugfs_create_file

### usbmon

- **路径：** /sys/kernel/debug/<子系统>/usbmon
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 usbmon（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/mon/mon_text.c:746
- **相关内核符号：** debugfs_create_dir

### use_backdoor

- **路径：** /sys/kernel/debug/<子系统>/use_backdoor
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 use_backdoor（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/chelsio/cxgb4/cxgb4_debugfs.c:3887
- **相关内核符号：** debugfs_create_bool

### use_count

- **路径：** /sys/kernel/debug/<子系统>/use_count
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 use_count（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/staging/vc04_services/interface/vchiq_arm/vchiq_debugfs.c:109
- **相关内核符号：** debugfs_create_file

### use_count

- **路径：** /sys/kernel/debug/<子系统>/use_count
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 use_count（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/regulator/core.c:5554
- **相关内核符号：** debugfs_create_u32

### use_debug_keys

- **路径：** /sys/kernel/debug/<子系统>/use_debug_keys
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 use_debug_keys（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:344
- **相关内核符号：** debugfs_create_file

### use_dma

- **路径：** /sys/kernel/debug/<子系统>/use_dma
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 use_dma（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/ntb/test/ntb_perf.c:1375
- **相关内核符号：** debugfs_create_bool

### use_global_lock

- **路径：** /sys/kernel/debug/<子系统>/use_global_lock
- **类型：** debugfs（bool）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 use_global_lock（debugfs_create_bool）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/ec_sys.c:123
- **相关内核符号：** debugfs_create_bool

### use_platform_recovery

- **路径：** /sys/kernel/debug/<子系统>/use_platform_recovery
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 use_platform_recovery（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/genwqe/card_debugfs.c:369
- **相关内核符号：** debugfs_create_u32

### used

- **路径：** /sys/kernel/debug/<子系统>/used
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 used（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/cma_debug.c:175
- **相关内核符号：** debugfs_create_file

### utlb

- **路径：** /sys/kernel/debug/<子系统>/utlb
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 utlb（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/sh/mm/tlb-debugfs.c:154
- **相关内核符号：** debugfs_create_file

### uuids

- **路径：** /sys/kernel/debug/<子系统>/uuids
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uuids（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:334
- **相关内核符号：** debugfs_create_file

### uvcvideo

- **路径：** /sys/kernel/debug/<子系统>/uvcvideo
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 uvcvideo（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/usb/uvc/uvc_debugfs.c:98
- **相关内核符号：** debugfs_create_dir

### v4l2

- **路径：** /sys/kernel/debug/<子系统>/v4l2
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 v4l2（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/v4l2-core/v4l2-dev.c:1138
- **相关内核符号：** debugfs_create_dir

### valid

- **路径：** /sys/kernel/debug/<子系统>/valid
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 valid（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:546
- **相关内核符号：** debugfs_create_file

### value

- **路径：** /sys/kernel/debug/<子系统>/value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/amd_node.c:308
- **相关内核符号：** debugfs_create_file

### variant

- **路径：** /sys/kernel/debug/<子系统>/variant
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 variant（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/qcom/socinfo.c:767
- **相关内核符号：** debugfs_create_file

### vas

- **路径：** /sys/kernel/debug/<子系统>/vas
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vas（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/powernv/vas-debug.c:167
- **相关内核符号：** debugfs_create_dir

### vbif

- **路径：** /sys/kernel/debug/<子系统>/vbif
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vbif（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_vbif.c:301
- **相关内核符号：** debugfs_create_dir

### vbus

- **路径：** /sys/kernel/debug/<子系统>/vbus
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vbus（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/mtu3/mtu3_debugfs.c:502
- **相关内核符号：** debugfs_create_file

### vbus_voltage

- **路径：** /sys/kernel/debug/<子系统>/vbus_voltage
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vbus_voltage（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/typec/ucsi/debugfs.c:122
- **相关内核符号：** debugfs_create_file

### vcaps

- **路径：** /sys/kernel/debug/<子系统>/vcaps
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vcaps（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/microchip/vcap/vcap_api_debugfs.c:445
- **相关内核符号：** debugfs_create_dir

### vchiq

- **路径：** /sys/kernel/debug/<子系统>/vchiq
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vchiq（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/staging/vc04_services/interface/vchiq_arm/vchiq_debugfs.c:126
- **相关内核符号：** debugfs_create_dir

### vdec

- **路径：** /sys/kernel/debug/<子系统>/vdec
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vdec（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/mediatek/vcodec/common/mtk_vcodec_dbgfs.c:195
- **相关内核符号：** debugfs_create_file

### vdev_stats

- **路径：** /sys/kernel/debug/<子系统>/vdev_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vdev_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath11k/debugfs.c:941
- **相关内核符号：** debugfs_create_file

### vdev_stats

- **路径：** /sys/kernel/debug/<子系统>/vdev_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vdev_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath12k/debugfs.c:1458
- **相关内核符号：** debugfs_create_file

### vector

- **路径：** /sys/kernel/debug/<子系统>/vector
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vector（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:160
- **相关内核符号：** debugfs_create_u32

### vector

- **路径：** /sys/kernel/debug/<子系统>/vector
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vector（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/pensando/ionic/ionic_debugfs.c:188
- **相关内核符号：** debugfs_create_u32

### venc

- **路径：** /sys/kernel/debug/<子系统>/venc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 venc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/video/fbdev/omap2/omapfb/dss/venc.c:854
- **相关内核符号：** debugfs_create_file

### vendor

- **路径：** /sys/kernel/debug/<子系统>/vendor
- **类型：** debugfs（blob）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vendor（debugfs_create_blob）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1123
- **相关内核符号：** debugfs_create_blob

### vendor

- **路径：** /sys/kernel/debug/<子系统>/vendor
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vendor（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/corsair-psu.c:760
- **相关内核符号：** debugfs_create_file

### vendor_diag

- **路径：** /sys/kernel/debug/<子系统>/vendor_diag
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vendor_diag（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1393
- **相关内核符号：** debugfs_create_file

### vendor_flags

- **路径：** /sys/kernel/debug/<子系统>/vendor_flags
- **类型：** debugfs（x32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vendor_flags（debugfs_create_x32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/acpi/apei/einj-core.c:1125
- **相关内核符号：** debugfs_create_x32

### venus

- **路径：** /sys/kernel/debug/<子系统>/venus
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 venus（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/platform/qcom/venus/dbgfs.c:17
- **相关内核符号：** debugfs_create_dir

### verbose

- **路径：** /sys/kernel/debug/<子系统>/verbose
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 verbose（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** kernel/sched/debug.c:499
- **相关内核符号：** debugfs_create_file_unsafe

### verbose

- **路径：** /sys/kernel/debug/<子系统>/verbose
- **类型：** debugfs（ul）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 verbose（debugfs_create_ul）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/fault-inject.c:248
- **相关内核符号：** debugfs_create_ul

### verbose_ratelimit_burst

- **路径：** /sys/kernel/debug/<子系统>/verbose_ratelimit_burst
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 verbose_ratelimit_burst（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/fault-inject.c:251
- **相关内核符号：** debugfs_create_u32

### verbose_ratelimit_interval_ms

- **路径：** /sys/kernel/debug/<子系统>/verbose_ratelimit_interval_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 verbose_ratelimit_interval_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** lib/fault-inject.c:249
- **相关内核符号：** debugfs_create_u32

### version

- **路径：** /sys/kernel/debug/<子系统>/version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:883
- **相关内核符号：** debugfs_create_file

### version

- **路径：** /sys/kernel/debug/<子系统>/version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thermal/qcom/tsens.c:868
- **相关内核符号：** debugfs_create_file

### version

- **路径：** /sys/kernel/debug/<子系统>/version
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 version（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/dlm/debug_fs.c:751
- **相关内核符号：** debugfs_create_file

### version

- **路径：** /sys/kernel/debug/<子系统>/version
- **类型：** debugfs（regset32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 version（debugfs_create_regset32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/ccree/cc_debugfs.c:100
- **相关内核符号：** debugfs_create_regset32

### version

- **路径：** /sys/kernel/debug/<子系统>/version
- **类型：** debugfs（x16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 version（debugfs_create_x16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/kdebugfs.c:172
- **相关内核符号：** debugfs_create_x16

### version_major

- **路径：** /sys/kernel/debug/<子系统>/version_major
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 version_major（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:244
- **相关内核符号：** debugfs_create_u16

### version_minor

- **路径：** /sys/kernel/debug/<子系统>/version_minor
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 version_minor（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/nvdimm/btt.c:245
- **相关内核符号：** debugfs_create_u16

### vf

- **路径：** /sys/kernel/debug/<子系统>/vf
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vf（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_gt_sriov_vf_debugfs.c:66
- **相关内核符号：** debugfs_create_dir

### vfio

- **路径：** /sys/kernel/debug/<子系统>/vfio
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vfio（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/vfio/debugfs.c:105
- **相关内核符号：** debugfs_create_dir

### vgaswitcheroo

- **路径：** /sys/kernel/debug/<子系统>/vgaswitcheroo
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vgaswitcheroo（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/vga/vga_switcheroo.c:920
- **相关内核符号：** debugfs_create_dir

### vhca_id

- **路径：** /sys/kernel/debug/<子系统>/vhca_id
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vhca_id（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/mellanox/mlx5/core/debugfs.c:629
- **相关内核符号：** debugfs_create_file

### vid_filter

- **路径：** /sys/kernel/debug/<子系统>/vid_filter
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vid_filter（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/marvell/mvpp2/mvpp2_debugfs.c:678
- **相关内核符号：** debugfs_create_file

### viftypes

- **路径：** /sys/kernel/debug/<子系统>/viftypes
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 viftypes（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/pds_core/debugfs.c:100
- **相关内核符号：** debugfs_create_file

### virtio

- **路径：** /sys/kernel/debug/<子系统>/virtio
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 virtio（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/virtio/virtio_debug.c:109
- **相关内核符号：** debugfs_create_dir

### visl

- **路径：** /sys/kernel/debug/<子系统>/visl
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 visl（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/media/test-drivers/visl/visl-debugfs.c:20
- **相关内核符号：** debugfs_create_dir

### vm_pagetable_info

- **路径：** /sys/kernel/debug/<子系统>/vm_pagetable_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vm_pagetable_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/amd/amdgpu/amdgpu_debugfs.c:2185
- **相关内核符号：** debugfs_create_file

### vmmemctl

- **路径：** /sys/kernel/debug/<子系统>/vmmemctl
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vmmemctl（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/vmw_balloon.c:1694
- **相关内核符号：** debugfs_create_file

### vmwgfx_gem_info

- **路径：** /sys/kernel/debug/<子系统>/vmwgfx_gem_info
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vmwgfx_gem_info（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/vmwgfx/vmwgfx_gem.c:347
- **相关内核符号：** debugfs_create_file

### vo_ov_response

- **路径：** /sys/kernel/debug/<子系统>/vo_ov_response
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vo_ov_response（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:364
- **相关内核符号：** debugfs_create_file

### voice_setting

- **路径：** /sys/kernel/debug/<子系统>/voice_setting
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 voice_setting（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:637
- **相关内核符号：** debugfs_create_file

### voltage_now

- **路径：** /sys/kernel/debug/<子系统>/voltage_now
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 voltage_now（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/greybus/svc.c:805
- **相关内核符号：** debugfs_create_file

### voltage_time_offset

- **路径：** /sys/kernel/debug/<子系统>/voltage_time_offset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 voltage_time_offset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/thunderbolt/debugfs.c:1747
- **相关内核符号：** debugfs_create_file

### volumes

- **路径：** /sys/kernel/debug/<子系统>/volumes
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 volumes（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/drbd/drbd_debugfs.c:472
- **相关内核符号：** debugfs_create_dir

### vop2

- **路径：** /sys/kernel/debug/<子系统>/vop2
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vop2（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/rockchip/rockchip_drm_vop2.c:2082
- **相关内核符号：** debugfs_create_dir

### vote_off_ms

- **路径：** /sys/kernel/debug/<子系统>/vote_off_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vote_off_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:694
- **相关内核符号：** debugfs_create_u32

### vote_on_ms

- **路径：** /sys/kernel/debug/<子系统>/vote_on_ms
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vote_on_ms（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:693
- **相关内核符号：** debugfs_create_u32

### votes_off

- **路径：** /sys/kernel/debug/<子系统>/votes_off
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 votes_off（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:692
- **相关内核符号：** debugfs_create_u64

### votes_on

- **路径：** /sys/kernel/debug/<子系统>/votes_on
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 votes_on（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:691
- **相关内核符号：** debugfs_create_u64

### vout_command

- **路径：** /sys/kernel/debug/<子系统>/vout_command
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vout_command（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:376
- **相关内核符号：** debugfs_create_file

### vout_max

- **路径：** /sys/kernel/debug/<子系统>/vout_max
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vout_max（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:379
- **相关内核符号：** debugfs_create_file

### vout_min

- **路径：** /sys/kernel/debug/<子系统>/vout_min
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vout_min（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:337
- **相关内核符号：** debugfs_create_file

### vout_mode

- **路径：** /sys/kernel/debug/<子系统>/vout_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vout_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/max20730.c:373
- **相关内核符号：** debugfs_create_file

### vpa

- **路径：** /sys/kernel/debug/<子系统>/vpa
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vpa（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/platforms/pseries/lpar.c:2020
- **相关内核符号：** debugfs_create_dir

### vrr_range

- **路径：** /sys/kernel/debug/<子系统>/vrr_range
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 vrr_range（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/drm_debugfs.c:804
- **相关内核符号：** debugfs_create_file

### wake_retrans

- **路径：** /sys/kernel/debug/<子系统>/wake_retrans
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wake_retrans（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/bluetooth/hci_qca.c:698
- **相关内核符号：** debugfs_create_u32

### wakesrc

- **路径：** /sys/kernel/debug/<子系统>/wakesrc
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wakesrc（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/x86/intel/bytcrc_pwrsrc.c:230
- **相关内核符号：** debugfs_create_file

### wakeup_sources

- **路径：** /sys/kernel/debug/<子系统>/wakeup_sources
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wakeup_sources（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/base/power/wakeup.c:1175
- **相关内核符号：** debugfs_create_file

### war_stats

- **路径：** /sys/kernel/debug/<子系统>/war_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 war_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath6kl/debug.c:1828
- **相关内核符号：** debugfs_create_file

### warm_hw_reset

- **路径：** /sys/kernel/debug/<子系统>/warm_hw_reset
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 warm_hw_reset（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2636
- **相关内核符号：** debugfs_create_file

### wb_stats

- **路径：** /sys/kernel/debug/<子系统>/wb_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wb_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/backing-dev.c:239
- **相关内核符号：** debugfs_create_file

### wedged_mode

- **路径：** /sys/kernel/debug/<子系统>/wedged_mode
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wedged_mode（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/xe/xe_debugfs.c:441
- **相关内核符号：** debugfs_create_file

### weight

- **路径：** /sys/kernel/debug/<子系统>/weight
- **类型：** debugfs（file_unsafe）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 weight（debugfs_create_file_unsafe）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kernel/iommu.c:61
- **相关内核符号：** debugfs_create_file_unsafe

### wfx

- **路径：** /sys/kernel/debug/<子系统>/wfx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wfx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/silabs/wfx/debug.c:323
- **相关内核符号：** debugfs_create_dir

### white_list

- **路径：** /sys/kernel/debug/<子系统>/white_list
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 white_list（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1220
- **相关内核符号：** debugfs_create_file

### white_list_size

- **路径：** /sys/kernel/debug/<子系统>/white_list_size
- **类型：** debugfs（u8）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 white_list_size（debugfs_create_u8）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** net/bluetooth/hci_debugfs.c:1218
- **相关内核符号：** debugfs_create_u8

### wilco_ec

- **路径：** /sys/kernel/debug/<子系统>/wilco_ec
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wilco_ec（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/platform/chrome/wilco_ec/debugfs.c:253
- **相关内核符号：** debugfs_create_dir

### wkup_m3_ipc

- **路径：** /sys/kernel/debug/<子系统>/wkup_m3_ipc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wkup_m3_ipc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/soc/ti/wkup_m3_ipc.c:202
- **相关内核符号：** debugfs_create_dir

### wmi_services

- **路径：** /sys/kernel/debug/<子系统>/wmi_services
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wmi_services（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath10k/debug.c:2548
- **相关内核符号：** debugfs_create_file

### wow

- **路径：** /sys/kernel/debug/<子系统>/wow
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wow（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/debug.c:1448
- **相关内核符号：** debugfs_create_file

### wq_stats

- **路径：** /sys/kernel/debug/<子系统>/wq_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wq_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/intel/iaa/iaa_crypto_stats.c:258
- **相关内核符号：** debugfs_create_file

### wqe_stats

- **路径：** /sys/kernel/debug/<子系统>/wqe_stats
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wqe_stats（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/ocrdma/ocrdma_stats.c:780
- **相关内核符号：** debugfs_create_file

### wr_ch_cnt

- **路径：** /sys/kernel/debug/<子系统>/wr_ch_cnt
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wr_ch_cnt（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dw-edma/dw-edma-v0-debugfs.c:288
- **相关内核符号：** debugfs_create_u16

### wr_ch_cnt

- **路径：** /sys/kernel/debug/<子系统>/wr_ch_cnt
- **类型：** debugfs（u16）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wr_ch_cnt（debugfs_create_u16）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/dma/dw-edma/dw-hdma-v0-debugfs.c:166
- **相关内核符号：** debugfs_create_u16

### wr_log

- **路径：** /sys/kernel/debug/<子系统>/wr_log
- **类型：** debugfs（file_size）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wr_log（debugfs_create_file_size）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/infiniband/hw/cxgb4/device.c:743
- **相关内核符号：** debugfs_create_file_size

### writeAppInjErr

- **路径：** /sys/kernel/debug/<子系统>/writeAppInjErr
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 writeAppInjErr（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6163
- **相关内核符号：** debugfs_create_file_aux_num

### writeGuardInjErr

- **路径：** /sys/kernel/debug/<子系统>/writeGuardInjErr
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 writeGuardInjErr（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6158
- **相关内核符号：** debugfs_create_file_aux_num

### writeRefInjErr

- **路径：** /sys/kernel/debug/<子系统>/writeRefInjErr
- **类型：** debugfs（file_aux_num）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 writeRefInjErr（debugfs_create_file_aux_num）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/scsi/lpfc/lpfc_debugfs.c:6167
- **相关内核符号：** debugfs_create_file_aux_num

### write_protect

- **路径：** /sys/kernel/debug/<子系统>/write_protect
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 write_protect（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/hwmon/pmbus/q54sj108a2.c:358
- **相关内核符号：** debugfs_create_file

### writeback_congestion_kb

- **路径：** /sys/kernel/debug/<子系统>/writeback_congestion_kb
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 writeback_congestion_kb（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** fs/ceph/debugfs.c:417
- **相关内核符号：** debugfs_create_file

### written_back_pages

- **路径：** /sys/kernel/debug/<子系统>/written_back_pages
- **类型：** debugfs（u64）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 written_back_pages（debugfs_create_u64）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1763
- **相关内核符号：** debugfs_create_u64

### wsm_dumps

- **路径：** /sys/kernel/debug/<子系统>/wsm_dumps
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wsm_dumps（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/st/cw1200/debug.c:375
- **相关内核符号：** debugfs_create_file

### wti

- **路径：** /sys/kernel/debug/<子系统>/wti
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wti（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/s390/kernel/wti.c:194
- **相关内核符号：** debugfs_create_dir

### wwan

- **路径：** /sys/kernel/debug/<子系统>/wwan
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wwan（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wwan/wwan_core.c:1246
- **相关内核符号：** debugfs_create_dir

### wwan_hwsim

- **路径：** /sys/kernel/debug/<子系统>/wwan_hwsim
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 wwan_hwsim（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wwan/wwan_hwsim.c:520
- **相关内核符号：** debugfs_create_dir

### x86

- **路径：** /sys/kernel/debug/<子系统>/x86
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 x86（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/kernel/kdebugfs.c:187
- **相关内核符号：** debugfs_create_dir

### xdp

- **路径：** /sys/kernel/debug/<子系统>/xdp
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xdp（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/netronome/nfp/nfp_net_debugfs.c:149
- **相关内核符号：** debugfs_create_dir

### xen

- **路径：** /sys/kernel/debug/<子系统>/xen
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xen（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/x86/xen/debugfs.c:13
- **相关内核符号：** debugfs_create_dir

### xgmac_register

- **路径：** /sys/kernel/debug/<子系统>/xgmac_register
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xgmac_register（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:345
- **相关内核符号：** debugfs_create_file

### xgmac_register_value

- **路径：** /sys/kernel/debug/<子系统>/xgmac_register_value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xgmac_register_value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:348
- **相关内核符号：** debugfs_create_file

### xhci

- **路径：** /sys/kernel/debug/<子系统>/xhci
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xhci（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/usb/host/xhci-debugfs.c:808
- **相关内核符号：** debugfs_create_dir

### xi2c_register

- **路径：** /sys/kernel/debug/<子系统>/xi2c_register
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xi2c_register（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:370
- **相关内核符号：** debugfs_create_file

### xi2c_register_value

- **路径：** /sys/kernel/debug/<子系统>/xi2c_register_value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xi2c_register_value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:373
- **相关内核符号：** debugfs_create_file

### xics

- **路径：** /sys/kernel/debug/<子系统>/xics
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xics（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kvm/book3s_xics.c:1019
- **相关内核符号：** debugfs_create_file

### xin_halt_timeout

- **路径：** /sys/kernel/debug/<子系统>/xin_halt_timeout
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xin_halt_timeout（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_vbif.c:313
- **相关内核符号：** debugfs_create_u32

### xin_id

- **路径：** /sys/kernel/debug/<子系统>/xin_id
- **类型：** debugfs（u32）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xin_id（debugfs_create_u32）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/gpu/drm/msm/disp/dpu1/dpu_hw_sspp.c:677
- **相关内核符号：** debugfs_create_u32

### xive

- **路径：** /sys/kernel/debug/<子系统>/xive
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xive（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/sysdev/xive/common.c:1840
- **相关内核符号：** debugfs_create_dir

### xive

- **路径：** /sys/kernel/debug/<子系统>/xive
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xive（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kvm/book3s_xive.c:2954
- **相关内核符号：** debugfs_create_file

### xive

- **路径：** /sys/kernel/debug/<子系统>/xive
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xive（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/kvm/book3s_xive_native.c:1261
- **相关内核符号：** debugfs_create_file

### xmit

- **路径：** /sys/kernel/debug/<子系统>/xmit
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xmit（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/wireless/ath/ath9k/htc_drv_debug.c:498
- **相关内核符号：** debugfs_create_file

### xmon

- **路径：** /sys/kernel/debug/<子系统>/xmon
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xmon（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** arch/powerpc/xmon/xmon.c:4046
- **相关内核符号：** debugfs_create_file

### xpcs_mmd

- **路径：** /sys/kernel/debug/<子系统>/xpcs_mmd
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xpcs_mmd（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:351
- **相关内核符号：** debugfs_create_file

### xpcs_register

- **路径：** /sys/kernel/debug/<子系统>/xpcs_register
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xpcs_register（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:354
- **相关内核符号：** debugfs_create_file

### xpcs_register_value

- **路径：** /sys/kernel/debug/<子系统>/xpcs_register_value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xpcs_register_value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:357
- **相关内核符号：** debugfs_create_file

### xprop_register

- **路径：** /sys/kernel/debug/<子系统>/xprop_register
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xprop_register（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:361
- **相关内核符号：** debugfs_create_file

### xprop_register_value

- **路径：** /sys/kernel/debug/<子系统>/xprop_register_value
- **类型：** debugfs（file）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xprop_register_value（debugfs_create_file）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/net/ethernet/amd/xgbe/xgbe-debugfs.c:364
- **相关内核符号：** debugfs_create_file

### xtmr_inject

- **路径：** /sys/kernel/debug/<子系统>/xtmr_inject
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 xtmr_inject（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/misc/xilinx_tmr_inject.c:76
- **相关内核符号：** debugfs_create_dir

### zcore

- **路径：** /sys/kernel/debug/<子系统>/zcore
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 zcore（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/s390/char/zcore.c:356
- **相关内核符号：** debugfs_create_dir

### zip_dfx

- **路径：** /sys/kernel/debug/<子系统>/zip_dfx
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 zip_dfx（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/crypto/hisilicon/zip/zip_main.c:950
- **相关内核符号：** debugfs_create_dir

### zram

- **路径：** /sys/kernel/debug/<子系统>/zram
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 zram（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** drivers/block/zram/zram_drv.c:1124
- **相关内核符号：** debugfs_create_dir

### zsmalloc

- **路径：** /sys/kernel/debug/<子系统>/zsmalloc
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 zsmalloc（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zsmalloc.c:537
- **相关内核符号：** debugfs_create_dir

### zswap

- **路径：** /sys/kernel/debug/<子系统>/zswap
- **类型：** debugfs（dir）
- **范围：** -
- **默认值：** -
- **含义：** 调试文件 zswap（debugfs_create_dir）
- **AI 控制用途：** AI 调试/观测内核内部状态（需挂载 debugfs）
- **相关源码：** mm/zswap.c:1747
- **相关内核符号：** debugfs_create_dir

