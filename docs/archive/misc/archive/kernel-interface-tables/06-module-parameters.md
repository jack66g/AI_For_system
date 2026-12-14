# 06 模块参数

> **文档类别：** 全部 module_param（含 array/named/cb）｜**生成方式：** 全源码 module_param 遍历｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> 条目总数：6517。

| 名称 | 类型 | 范围/默认值 | 含义 | AI 控制用途 | 相关源码 | 相关内核符号 |
|------|------|-------------|------|-------------|----------|--------------|
| ai_net_payload_sampling | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | AIKernel/net/ai_net.c:114 | ai_net_payload_sampling |
| pmu_pmu_poll_period_us | 模块参数 | mmdc_pmu_poll_period_us, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | arch/arm/mach-imx/mmdc.c:117 | pmu_pmu_poll_period_us |
| panel_type | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/arm/mach-pxa/am200epd.c:390 | panel_type |
| panel_type | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/arm/mach-pxa/am300epd.c:291 | panel_type |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/arm/nwfpe/fpmodule.c:177 | debug |
| major_num | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/m68k/emu/nfblock.c:50 | major_num |
| pcie_disable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/mips/pci/pcie-octeon.c:35 | pcie_disable |
| dynamic_mt_modes | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/kvm/book3s_hv.c:107 | dynamic_mt_modes |
| target_smt_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/kvm/book3s_hv.c:110 | target_smt_mode |
| one_vm_per_core | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/kvm/book3s_hv.c:114 | one_vm_per_core |
| kvm_irq_bypass | 模块参数 | &module_param_ops, &kvm_irq_bypass, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/kvm/book3s_hv.c:123 | kvm_irq_bypass |
| h_ipi_redirect | 模块参数 | &module_param_ops, &h_ipi_redirect, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/kvm/book3s_hv.c:126 | h_ipi_redirect |
| nested | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/kvm/book3s_hv.c:132 | nested |
| delay | 模块参数 | delay, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/platforms/pseries/cmm.c:59 | delay |
| hotplug_delay | 模块参数 | hotplug_delay, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/platforms/pseries/cmm.c:62 | hotplug_delay |
| oom_kb | 模块参数 | oom_kb, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/platforms/pseries/cmm.c:66 | oom_kb |
| min_mem_mb | 模块参数 | min_mem_mb, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/platforms/pseries/cmm.c:69 | min_mem_mb |
| debug | 模块参数 | cmm_debug, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/platforms/pseries/cmm.c:72 | debug |
| simulate | 模块参数 | simulate, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/powerpc/platforms/pseries/cmm.c:75 | simulate |
| mode | 模块参数 | prng_mode, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/crypto/prng.c:41 | mode |
| chunksize | 模块参数 | prng_chunk_size, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/crypto/prng.c:51 | chunksize |
| reseed_limit | 模块参数 | prng_reseed_limit, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/crypto/prng.c:61 | reseed_limit |
| nested | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/kvm/kvm-s390.c:202 | nested |
| hpage | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/kvm/kvm-s390.c:207 | hpage |
| halt_poll_max_steal | 模块参数 | byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/kvm/kvm-s390.c:212 | halt_poll_max_steal |
| use_gisa | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/kvm/kvm-s390.c:217 | use_gisa |
| diag9c_forwarding_hz | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/kvm/kvm-s390.c:222 | diag9c_forwarding_hz |
| async_destroy | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/kvm/kvm-s390.c:230 | async_destroy |
| backtrace | 模块参数 | force_bt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/lib/test_unwind.c:25 | backtrace |
| sender | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/s390/mm/cmm.c:30 | sender |
| dsp | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/um/drivers/hostaudio_kern.c:43 | dsp |
| mixer | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/um/drivers/hostaudio_kern.c:45 | mixer |
| max_delay_us | 模块参数 | virtio_pcidev_max_delay_us, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/um/drivers/virtio_pcidev.c:52 | max_delay_us |
| force | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/crypto/blowfish_glue.c:156 | force |
| force | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/crypto/camellia_glue.c:1377 | force |
| force | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/crypto/des3_ede_glue.c:353 | force |
| force | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/crypto/twofish_glue_3way.c:142 | force |
| update_interval | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/events/amd/uncore.c:92 | update_interval |
| uncore_no_discover | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/events/intel/uncore.c:11 | uncore_no_discover |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2387 | debug |
| power_off | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2389 | power_off |
| bounce_interval | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2391 | bounce_interval |
| allow_ints | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2394 | allow_ints |
| broken_psr | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2396 | broken_psr |
| realmode_power_off | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2398 | realmode_power_off |
| idle_threshold | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2401 | idle_threshold |
| idle_period | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2404 | idle_period |
| smp | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/apm_32.c:2407 | smp |
| allow_writes | 模块参数 | &allow_writes_ops, NULL, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kernel/msr.c:330 | allow_writes |
| lapic_timer_advance | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/lapic.c:69 | lapic_timer_advance |
| vector_hashing | 模块参数 | vector_hashing_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/lapic.c:79 | vector_hashing |
| ignore_msrs | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:154 | ignore_msrs |
| report_ignored_msrs | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:157 | report_ignored_msrs |
| min_timer_period_us | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:161 | min_timer_period_us |
| kvmclock_periodic_sync | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:164 | kvmclock_periodic_sync |
| tsc_tolerance_ppm | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:168 | tsc_tolerance_ppm |
| enable_vmware_backdoor | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:171 | enable_vmware_backdoor |
| force_emulation_prefix | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:180 | force_emulation_prefix |
| pi_inject_timer | 模块参数 | bint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:183 | pi_inject_timer |
| enable_pmu | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:188 | enable_pmu |
| eager_page_split | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:191 | eager_page_split |
| mitigate_smt_rsb | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/x86.c:195 | mitigate_smt_rsb |
| nx_huge_pages | 模块参数 | &nx_huge_pages_ops, &nx_huge_pages, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/mmu/mmu.c:91 | nx_huge_pages |
| nx_huge_pages_recovery_ratio | 模块参数 | &nx_huge_pages_recovery_param_ops, &nx_huge_pages_recovery_ratio, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/mmu/mmu.c:93 | nx_huge_pages_recovery_ratio |
| nx_huge_pages_recovery_period_ms | 模块参数 | &nx_huge_pages_recovery_param_ops, &nx_huge_pages_recovery_period_ms, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/mmu/mmu.c:96 | nx_huge_pages_recovery_period_ms |
| flush_on_reuse | 模块参数 | force_flush_and_sync_on_reuse, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/mmu/mmu.c:101 | flush_on_reuse |
| tdp_mmu | 模块参数 | tdp_mmu_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/mmu/mmu.c:116 | tdp_mmu |
| mmio_caching | 模块参数 | enable_mmio_caching, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/mmu/spte.c:24 | mmio_caching |
| avic | 模块参数 | &avic_ops, &avic, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/avic.c:90 | avic |
| enable_ipiv | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/avic.c:93 | enable_ipiv |
| sev | 模块参数 | sev_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/sev.c:46 | sev |
| sev_es | 模块参数 | sev_es_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/sev.c:50 | sev_es |
| sev_snp | 模块参数 | sev_snp_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/sev.c:54 | sev_snp |
| debug_swap | 模块参数 | sev_es_debug_swap_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/sev.c:58 | debug_swap |
| ciphertext_hiding_asids | 模块参数 | nr_ciphertext_hiding_asids, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/sev.c:62 | ciphertext_hiding_asids |
| pause_filter_thresh | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:115 | pause_filter_thresh |
| pause_filter_count | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:118 | pause_filter_count |
| pause_filter_count_grow | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:122 | pause_filter_count_grow |
| pause_filter_count_shrink | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:126 | pause_filter_count_shrink |
| pause_filter_count_max | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:130 | pause_filter_count_max |
| npt | 模块参数 | npt_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:137 | npt |
| nested | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:141 | nested |
| nrips | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:145 | nrips |
| vls | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:149 | vls |
| vgif | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:153 | vgif |
| lbrv | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:157 | lbrv |
| tsc_scaling | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:160 | tsc_scaling |
| enable_device_posted_irqs | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:162 | enable_device_posted_irqs |
| dump_invalid_vmcb | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:165 | dump_invalid_vmcb |
| intercept_smi | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:169 | intercept_smi |
| vnmi | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/svm/svm.c:172 | vnmi |
| enable_shadow_vmcs | 模块参数 | enable_shadow_vmcs, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/nested.c:25 | enable_shadow_vmcs |
| nested_early_check | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/nested.c:28 | nested_early_check |
| sgx | 模块参数 | enable_sgx, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/sgx.c:15 | sgx |
| tdx | 模块参数 | enable_tdx, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/tdx.c:43 | tdx |
| vpid | 模块参数 | enable_vpid, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:96 | vpid |
| vnmi | 模块参数 | enable_vnmi, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:99 | vnmi |
| flexpriority | 模块参数 | flexpriority_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:102 | flexpriority |
| ept | 模块参数 | enable_ept, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:105 | ept |
| unrestricted_guest | 模块参数 | enable_unrestricted_guest, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:108 | unrestricted_guest |
| eptad | 模块参数 | enable_ept_ad_bits, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:112 | eptad |
| emulate_invalid_guest_state | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:115 | emulate_invalid_guest_state |
| fasteoi | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:118 | fasteoi |
| enable_apicv | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:120 | enable_apicv |
| enable_ipiv | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:121 | enable_ipiv |
| enable_device_posted_irqs | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:123 | enable_device_posted_irqs |
| nested | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:131 | nested |
| pml | 模块参数 | enable_pml, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:134 | pml |
| error_on_inconsistent_vmcs_config | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:137 | error_on_inconsistent_vmcs_config |
| dump_invalid_vmcs | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:140 | dump_invalid_vmcs |
| preemption_timer | 模块参数 | enable_preemption_timer, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:151 | preemption_timer |
| allow_smaller_maxphyaddr | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:155 | allow_smaller_maxphyaddr |
| ple_gap | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:185 | ple_gap |
| ple_window | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:188 | ple_window |
| ple_window_grow | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:192 | ple_window_grow |
| ple_window_shrink | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:196 | ple_window_shrink |
| ple_window_max | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:200 | ple_window_max |
| pt_mode | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:205 | pt_mode |
| vmentry_l1d_flush | 模块参数 | &vmentry_l1d_flush_ops, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:415 | vmentry_l1d_flush |
| enlightened_vmcs | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/kvm/vmx/vmx.c:517 | enlightened_vmcs |
| filter_offset | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/mm/mmio-mod.c:66 | filter_offset |
| nommiotrace | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/mm/mmio-mod.c:67 | nommiotrace |
| trace_pc | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/mm/mmio-mod.c:68 | trace_pc |
| read_far | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/mm/testmmiotrace.c:19 | read_far |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/geode/alix.c:37 | force |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/iris/iris.c:33 | force |
| dump_loglevel | 模块参数 | uv_nmi_loglevel, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:108 | dump_loglevel |
| nmi_count | 模块参数 | uv_nmi_count, local64, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:133 | nmi_count |
| nmi_misses | 模块参数 | uv_nmi_misses, local64, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:136 | nmi_misses |
| ping_count | 模块参数 | uv_nmi_ping_count, local64, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:139 | ping_count |
| ping_misses | 模块参数 | uv_nmi_ping_misses, local64, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:142 | ping_misses |
| initial_delay | 模块参数 | uv_nmi_initial_delay, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:148 | initial_delay |
| slave_delay | 模块参数 | uv_nmi_slave_delay, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:151 | slave_delay |
| loop_delay | 模块参数 | uv_nmi_loop_delay, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:154 | loop_delay |
| trigger_delay | 模块参数 | uv_nmi_trigger_delay, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:157 | trigger_delay |
| wait_count | 模块参数 | uv_nmi_wait_count, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:160 | wait_count |
| retry_count | 模块参数 | uv_nmi_retry_count, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:163 | retry_count |
| pch_intr_enable | 模块参数 | uv_pch_intr_enable, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:167 | pch_intr_enable |
| pch_init_enable | 模块参数 | uv_pch_init_enable, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:170 | pch_init_enable |
| debug | 模块参数 | uv_nmi_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:173 | debug |
| action | 模块参数 | uv_nmi_action, action, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/x86/platform/uv/uv_nmi.c:241 | action |
| simdisk_count | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | arch/xtensa/platforms/iss/simdisk.c:40 | simdisk_count |
| filename | 模块参数 | &simdisk_param_ops_filename, &n_files, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | arch/xtensa/platforms/iss/simdisk.c:66 | filename |
| blkcg_debug_stats | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | block/blk-cgroup.c:2266 | blkcg_debug_stats |
| num_prealloc_bounce_pg | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | block/blk-crypto-fallback.c:26 | num_prealloc_bounce_pg |
| num_keyslots | 模块参数 | blk_crypto_num_keyslots, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | block/blk-crypto-fallback.c:31 | num_keyslots |
| num_prealloc_fallback_crypt_ctxs | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | block/blk-crypto-fallback.c:36 | num_prealloc_fallback_crypt_ctxs |
| num_prealloc_crypt_ctxs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | block/blk-crypto.c:60 | num_prealloc_crypt_ctxs |
| events_dfl_poll_msecs | 模块参数 | &disk_events_dfl_poll_msecs_param_ops, &disk_events_dfl_poll_msecs, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | block/disk-events.c:427 | events_dfl_poll_msecs |
| dbg | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/ansi_cprng.c:468 | dbg |
| cryptd_max_cpu_qlen | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/cryptd.c:31 | cryptd_max_cpu_qlen |
| boot_raw_hires_test | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/jitterentropy-testing.c:244 | boot_raw_hires_test |
| alg | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/tcrypt.c:2858 | alg |
| type | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/tcrypt.c:2859 | type |
| mask | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/tcrypt.c:2860 | mask |
| mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/tcrypt.c:2861 | mode |
| sec | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/tcrypt.c:2862 | sec |
| num_mb | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/tcrypt.c:2865 | num_mb |
| klen | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/tcrypt.c:2867 | klen |
| notests | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/testmgr.c:45 | notests |
| noslowtests | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/testmgr.c:50 | noslowtests |
| fuzz_iterations | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/testmgr.c:54 | fuzz_iterations |
| usage | 模块参数 | pkcs7_usage, uint, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | crypto/asymmetric_keys/pkcs7_key_type.c:21 | usage |
| force_cmdlist | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/amdxdna/aie2_ctx.c:26 | force_cmdlist |
| aie2_max_col | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/amdxdna/aie2_pci.c:31 | aie2_max_col |
| timeout_locked | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/habanalabs/common/habanalabs_drv.c:46 | timeout_locked |
| reset_on_lockup | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/habanalabs/common/habanalabs_drv.c:50 | reset_on_lockup |
| memory_scrub | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/habanalabs/common/habanalabs_drv.c:54 | memory_scrub |
| boot_error_status_mask | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/habanalabs/common/habanalabs_drv.c:58 | boot_error_status_mask |
| dbg_mask | 模块参数 | ivpu_dbg_mask, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_drv.c:41 | dbg_mask |
| pll_min_ratio | 模块参数 | ivpu_pll_min_ratio, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_drv.c:51 | pll_min_ratio |
| pll_max_ratio | 模块参数 | ivpu_pll_max_ratio, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_drv.c:55 | pll_max_ratio |
| sched_mode | 模块参数 | ivpu_sched_mode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_drv.c:59 | sched_mode |
| disable_mmu_cont_pages | 模块参数 | ivpu_disable_mmu_cont_pages, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_drv.c:63 | disable_mmu_cont_pages |
| force_snoop | 模块参数 | ivpu_force_snoop, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_drv.c:67 | force_snoop |
| fw_log_level | 模块参数 | ivpu_fw_log_level, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_fw_log.c:21 | fw_log_level |
| tdr_timeout_ms | 模块参数 | ivpu_tdr_timeout_ms, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_pm.c:33 | tdr_timeout_ms |
| inference_timeout_ms | 模块参数 | ivpu_inference_timeout_ms, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/ivpu/ivpu_pm.c:37 | inference_timeout_ms |
| mhi_timeout_ms | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/qaic/mhi_controller.c:20 | mhi_timeout_ms |
| control_resp_timeout_s | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/qaic/qaic_control.c:39 | control_resp_timeout_s |
| wait_exec_default_timeout_ms | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/qaic/qaic_data.c:57 | wait_exec_default_timeout_ms |
| datapath_poll_interval_us | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/qaic/qaic_data.c:61 | datapath_poll_interval_us |
| datapath_polling | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/qaic/qaic_drv.c:79 | datapath_polling |
| timesync_delay_ms | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accel/qaic/qaic_timesync.c:21 | timesync_delay_ms |
| sound | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/braille/braille_console.c:34 | sound |
| synth | 模块参数 | synth_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:52 | synth |
| quiet | 模块参数 | spk_quiet_boot, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:53 | quiet |
| bell_pos | 模块参数 | spk_vars[BELL_POS_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2470 | bell_pos |
| spell_delay | 模块参数 | spk_vars[SPELL_DELAY_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2471 | spell_delay |
| attrib_bleep | 模块参数 | spk_vars[ATTRIB_BLEEP_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2472 | attrib_bleep |
| bleeps | 模块参数 | spk_vars[BLEEPS_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2473 | bleeps |
| bleep_time | 模块参数 | spk_vars[BLEEP_TIME_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2474 | bleep_time |
| punc_level | 模块参数 | spk_vars[PUNC_LEVEL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2475 | punc_level |
| reading_punc | 模块参数 | spk_vars[READING_PUNC_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2476 | reading_punc |
| cursor_time | 模块参数 | spk_vars[CURSOR_TIME_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2477 | cursor_time |
| say_control | 模块参数 | spk_vars[SAY_CONTROL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2478 | say_control |
| say_word_ctl | 模块参数 | spk_vars[SAY_WORD_CTL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2479 | say_word_ctl |
| no_interrupt | 模块参数 | spk_vars[NO_INTERRUPT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2480 | no_interrupt |
| key_echo | 模块参数 | spk_vars[KEY_ECHO_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2481 | key_echo |
| cur_phonetic | 模块参数 | spk_vars[CUR_PHONETIC_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/main.c:2482 | cur_phonetic |
| start | 模块参数 | synth_acntpc.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntpc.c:316 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntpc.c:317 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntpc.c:318 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntpc.c:319 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntpc.c:320 | tone |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntpc.c:321 | direct |
| ser | 模块参数 | synth_acntsa.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:139 | ser |
| dev | 模块参数 | synth_acntsa.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:140 | dev |
| start | 模块参数 | synth_acntsa.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:141 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:142 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:143 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:144 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:145 | tone |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_acntsa.c:146 | direct |
| ser | 模块参数 | synth_apollo.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:206 | ser |
| dev | 模块参数 | synth_apollo.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:207 | dev |
| start | 模块参数 | synth_apollo.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:208 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:209 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:210 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:211 | vol |
| voice | 模块参数 | vars[VOICE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:212 | voice |
| lang | 模块参数 | vars[LANG_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:213 | lang |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_apollo.c:214 | direct |
| ser | 模块参数 | synth_audptr.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:167 | ser |
| dev | 模块参数 | synth_audptr.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:168 | dev |
| start | 模块参数 | synth_audptr.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:169 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:170 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:171 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:172 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:173 | tone |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:174 | punct |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_audptr.c:175 | direct |
| ser | 模块参数 | synth_bns.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:122 | ser |
| dev | 模块参数 | synth_bns.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:123 | dev |
| start | 模块参数 | synth_bns.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:124 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:125 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:126 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:127 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:128 | tone |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_bns.c:129 | direct |
| ser | 模块参数 | synth_decext.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:234 | ser |
| dev | 模块参数 | synth_decext.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:235 | dev |
| start | 模块参数 | synth_decext.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:236 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:237 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:238 | pitch |
| inflection | 模块参数 | vars[INFLECTION_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:239 | inflection |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:240 | vol |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:241 | punct |
| voice | 模块参数 | vars[VOICE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:242 | voice |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decext.c:243 | direct |
| start | 模块参数 | synth_dec_pc.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:496 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:497 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:498 | pitch |
| inflection | 模块参数 | vars[INFLECTION_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:499 | inflection |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:500 | vol |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:501 | punct |
| voice | 模块参数 | vars[VOICE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:502 | voice |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_decpc.c:503 | direct |
| ser | 模块参数 | synth_dectlk.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:314 | ser |
| dev | 模块参数 | synth_dectlk.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:315 | dev |
| start | 模块参数 | synth_dectlk.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:316 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:317 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:318 | pitch |
| inflection | 模块参数 | vars[INFLECTION_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:319 | inflection |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:320 | vol |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:321 | punct |
| voice | 模块参数 | vars[VOICE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:322 | voice |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dectlk.c:323 | direct |
| start | 模块参数 | synth_dtlk.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:388 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:389 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:390 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:391 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:392 | tone |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:393 | punct |
| voice | 模块参数 | vars[VOICE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:394 | voice |
| frequency | 模块参数 | vars[FREQUENCY_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:395 | frequency |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dtlk.c:396 | direct |
| ser | 模块参数 | synth_dummy.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:142 | ser |
| dev | 模块参数 | synth_dummy.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:143 | dev |
| start | 模块参数 | synth_dummy.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:144 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:145 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:146 | pitch |
| inflection | 模块参数 | vars[INFLECTION_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:147 | inflection |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:148 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:149 | tone |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:150 | punct |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_dummy.c:151 | direct |
| start | 模块参数 | synth_keypc.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_keypc.c:316 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_keypc.c:317 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_keypc.c:318 | pitch |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_keypc.c:319 | direct |
| ser | 模块参数 | synth_ltlk.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:171 | ser |
| dev | 模块参数 | synth_ltlk.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:172 | dev |
| start | 模块参数 | synth_ltlk.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:173 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:174 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:175 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:176 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:177 | tone |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:178 | punct |
| voice | 模块参数 | vars[VOICE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:179 | voice |
| frequency | 模块参数 | vars[FREQUENCY_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:180 | frequency |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_ltlk.c:181 | direct |
| start | 模块参数 | synth_soft.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:462 | start |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:463 | direct |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:464 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:465 | pitch |
| inflection | 模块参数 | vars[INFLECTION_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:466 | inflection |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:467 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:468 | tone |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:469 | punct |
| voice | 模块参数 | vars[VOICE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:470 | voice |
| frequency | 模块参数 | vars[FREQUENCY_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_soft.c:471 | frequency |
| ser | 模块参数 | synth_spkout.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:135 | ser |
| dev | 模块参数 | synth_spkout.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:136 | dev |
| start | 模块参数 | synth_spkout.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:137 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:138 | rate |
| vol | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:139 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:140 | tone |
| punct | 模块参数 | vars[PUNCT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:141 | punct |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_spkout.c:142 | direct |
| ser | 模块参数 | synth_txprt.ser, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:127 | ser |
| dev | 模块参数 | synth_txprt.dev_name, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:128 | dev |
| start | 模块参数 | synth_txprt.startup, short, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:129 | start |
| rate | 模块参数 | vars[RATE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:130 | rate |
| pitch | 模块参数 | vars[PITCH_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:131 | pitch |
| vol | 模块参数 | vars[VOL_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:132 | vol |
| tone | 模块参数 | vars[TONE_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:133 | tone |
| direct | 模块参数 | vars[DIRECT_ID].u.n.default_val, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/accessibility/speakup/speakup_txprt.c:134 | direct |
| brightness_switch_enabled | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/acpi_video.c:42 | brightness_switch_enabled |
| allow_duplicates | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/acpi_video.c:49 | allow_duplicates |
| report_key_events | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/acpi_video.c:54 | report_key_events |
| hw_changes_brightness | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/acpi_video.c:59 | hw_changes_brightness |
| device_id_scheme | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/acpi_video.c:69 | device_id_scheme |
| only_lcd | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/acpi_video.c:72 | only_lcd |
| cache_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/battery.c:56 | cache_time |
| lid_report_interval | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/button.c:186 | lid_report_interval |
| immediate_undock | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/dock.c:24 | immediate_undock |
| ec_delay | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/ec.c:111 | ec_delay |
| ec_max_queries | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/ec.c:115 | ec_max_queries |
| ec_busy_polling | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/ec.c:119 | ec_busy_polling |
| ec_polling_guard | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/ec.c:123 | ec_polling_guard |
| ec_storm_threshold | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/ec.c:134 | ec_storm_threshold |
| ec_freeze_events | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/ec.c:138 | ec_freeze_events |
| ec_no_wakeup | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/ec.c:142 | ec_no_wakeup |
| max_cstate | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/processor_idle.c:43 | max_cstate |
| nocst | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/processor_idle.c:45 | nocst |
| bm_check_disable | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/processor_idle.c:47 | bm_check_disable |
| latency_factor | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/processor_idle.c:50 | latency_factor |
| ignore_ppc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/processor_perflib.c:45 | ignore_ppc |
| ignore_tpc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/processor_throttling.c:33 | ignore_tpc |
| cache_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/sbs.c:42 | cache_time |
| debug_layer | 模块参数 | &param_ops_debug_layer, &acpi_dbg_layer, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/sysfs.c:151 | debug_layer |
| debug_level | 模块参数 | &param_ops_debug_level, &acpi_dbg_level, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/sysfs.c:152 | debug_level |
| trace_method_name | 模块参数 | &param_ops_trace_method, &trace_method_name, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/sysfs.c:214 | trace_method_name |
| trace_debug_layer | 模块参数 | &param_ops_trace_attrib, &acpi_gbl_trace_dbg_layer, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/sysfs.c:215 | trace_debug_layer |
| trace_debug_level | 模块参数 | &param_ops_trace_attrib, &acpi_gbl_trace_dbg_level, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/sysfs.c:216 | trace_debug_level |
| aml_debug_output | 模块参数 | acpi_gbl_enable_aml_debug_object, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/sysfs.c:274 | aml_debug_output |
| act | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/thermal.c:67 | act |
| crt | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/thermal.c:71 | crt |
| tzp | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/thermal.c:75 | tzp |
| off | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/thermal.c:79 | off |
| psv | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/thermal.c:83 | psv |
| power_signal | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/tiny-power-button.c:12 | power_signal |
| param_extension | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/apei/einj-core.c:142 | param_extension |
| disable | 模块参数 | ghes_disable, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/apei/ghes.c:129 | disable |
| edac_force_enable | 模块参数 | ghes_edac_force_enable, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/apei/ghes.c:136 | edac_force_enable |
| force_enable_dimms | 模块参数 | bool, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/nfit/core.c:30 | force_enable_dimms |
| disable_vendor_specific | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/nfit/core.c:34 | disable_vendor_specific |
| override_dsm_mask | 模块参数 | ulong, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/nfit/core.c:39 | override_dsm_mask |
| default_dsm_family | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/nfit/core.c:43 | default_dsm_family |
| no_init_ars | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/nfit/core.c:48 | no_init_ars |
| force_labels | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/nfit/core.c:52 | force_labels |
| sleep_no_lps0 | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/acpi/x86/s2idle.c:28 | sleep_no_lps0 |
| debug_mask | 模块参数 | binder_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/android/binder.c:121 | debug_mask |
| devices | 模块参数 | binder_devices_param, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/android/binder.c:124 | devices |
| debug_mask | 模块参数 | binder_alloc_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/android/binder_alloc.c:42 | debug_mask |
| rust_devices | 模块参数 | rust_binder_devices_param, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/android/binder/rust_binderfs.c:52 | rust_devices |
| marvell_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ahci.c:686 | marvell_enable |
| mobile_lpm_policy | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ahci.c:690 | mobile_lpm_policy |
| mask_port_map | 模块参数 | ahci_mask_port_map, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ahci.c:696 | mask_port_map |
| mask_port_ext | 模块参数 | ahci_mask_port_ext, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ahci.c:707 | mask_port_ext |
| rx_watermark | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ahci_ceva.c:77 | rx_watermark |
| hotplug | 模块参数 | ahci_imx_hotplug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ahci_imx.c:78 | hotplug |
| enable_pmp | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ahci_sunxi.c:26 | enable_pmp |
| all_generic_ide | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ata_generic.c:258 | all_generic_ide |
| prefer_ms_hyperv | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/ata_piix.c:1573 | prefer_ms_hyperv |
| skip_host_reset | 模块参数 | ahci_skip_host_reset, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libahci.c:40 | skip_host_reset |
| ignore_sss | 模块参数 | ahci_ignore_sss, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libahci.c:43 | ignore_sss |
| ahci_em_messages | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libahci.c:201 | ahci_em_messages |
| devslp_idle_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libahci.c:208 | devslp_idle_timeout |
| acpi_gtf_filter | 模块参数 | ata_acpi_gtf_filter, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-acpi.c:25 | acpi_gtf_filter |
| atapi_enabled | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:112 | atapi_enabled |
| atapi_dmadir | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:116 | atapi_dmadir |
| atapi_passthru16 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:120 | atapi_passthru16 |
| fua | 模块参数 | libata_fua, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:124 | fua |
| ignore_hpa | 模块参数 | ata_ignore_hpa, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:128 | ignore_hpa |
| dma | 模块参数 | libata_dma_mask, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:132 | dma |
| ata_probe_timeout | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:136 | ata_probe_timeout |
| noacpi | 模块参数 | libata_noacpi, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:140 | noacpi |
| allow_tpm | 模块参数 | libata_allow_tpm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:144 | allow_tpm |
| atapi_an | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-core.c:148 | atapi_an |
| zpodd_poweroff_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/libata-zpodd.c:12 | zpodd_poweroff_delay |
| atapi_dma | 模块参数 | ali_atapi_dma, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_ali.c:41 | atapi_dma |
| msr | 模块参数 | use_msr, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_cs5536.c:33 | msr |
| enable_dma | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_cypress.c:45 | enable_dma |
| data_swab | 模块参数 | pata_falcon_swap_mask, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_falcon.c:37 | data_swab |
| noraid | 模块参数 | it8212_noraid, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_it821x.c:986 | noraid |
| all | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:65 | all |
| probe_all | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:70 | probe_all |
| probe_mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:75 | probe_mask |
| autospeed | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:79 | autospeed |
| pio_mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:83 | pio_mask |
| iordy_mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:87 | iordy_mask |
| ht6560a | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:91 | ht6560a |
| ht6560b | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:95 | ht6560b |
| opti82c611a | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:99 | opti82c611a |
| opti82c46x | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:104 | opti82c46x |
| qdi | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:113 | qdi |
| winbond | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_legacy.c:121 | winbond |
| enable_dma | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_octeon_cf.c:67 | enable_dma |
| pio_mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_platform.c:27 | pio_mask |
| intr_coalescing_count | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_fsl.c:27 | intr_coalescing_count |
| intr_coalescing_ticks | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_fsl.c:32 | intr_coalescing_ticks |
| msi | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_mv.c:72 | msi |
| irq_coalescing_io_count | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_mv.c:77 | irq_coalescing_io_count |
| irq_coalescing_usecs | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_mv.c:82 | irq_coalescing_usecs |
| adma | 模块参数 | adma_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_nv.c:2471 | adma |
| swncq | 模块参数 | swncq_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_nv.c:2473 | swncq |
| msi | 模块参数 | msi_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_nv.c:2475 | msi |
| slow_down | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_sil.c:247 | slow_down |
| msi | 模块参数 | sata_sil24_msi, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_sil24.c:416 | msi |
| dimm_test | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_sx4.c:82 | dimm_test |
| vt6420_hotplug | 模块参数 | vt6420_hotplug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/sata_via.c:67 | vt6420_hotplug |
| epatc8 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_parport/epat.c:25 | epatc8 |
| probe | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ata/pata_parport/pata_parport.c:19 | probe |
| disable64 | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/he.c:2837 | disable64 |
| nvpibits | 模块参数 | short, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/he.c:2839 | nvpibits |
| nvcibits | 模块参数 | short, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/he.c:2841 | nvcibits |
| rx_skb_reserve | 模块参数 | short, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/he.c:2843 | rx_skb_reserve |
| irq_coalesce | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/he.c:2845 | irq_coalesce |
| sdh | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/he.c:2847 | sdh |
| vpibits | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/idt77252.c:3791 | vpibits |
| debug | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/idt77252.c:3794 | debug |
| IA_TX_BUF | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/iphase.c:87 | IA_TX_BUF |
| IA_TX_BUF_SZ | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/iphase.c:88 | IA_TX_BUF_SZ |
| IA_RX_BUF | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/iphase.c:89 | IA_RX_BUF |
| IA_RX_BUF_SZ | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/iphase.c:90 | IA_RX_BUF_SZ |
| IADebugFlag | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/iphase.c:91 | IADebugFlag |
| mac | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/nicstar.c:173 | mac |
| reset | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/solos-pci.c:155 | reset |
| atmdebug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/solos-pci.c:156 | atmdebug |
| firmware_upgrade | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/solos-pci.c:157 | firmware_upgrade |
| fpga_upgrade | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/solos-pci.c:158 | fpga_upgrade |
| db_firmware_upgrade | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/solos-pci.c:159 | db_firmware_upgrade |
| db_fpga_upgrade | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/atm/solos-pci.c:160 | db_fpga_upgrade |
| cfag12864b_rate | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/cfag12864b.c:36 | cfag12864b_rate |
| ks0108_port | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/ks0108.c:28 | ks0108_port |
| ks0108_delay | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/ks0108.c:32 | ks0108_delay |
| parport | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:410 | parport |
| profile | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:414 | profile |
| keypad_type | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:420 | keypad_type |
| lcd_type | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:425 | lcd_type |
| lcd_height | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:430 | lcd_height |
| lcd_width | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:434 | lcd_width |
| lcd_bwidth | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:438 | lcd_bwidth |
| lcd_hwidth | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:442 | lcd_hwidth |
| lcd_charset | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:446 | lcd_charset |
| lcd_proto | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:450 | lcd_proto |
| lcd_e_pin | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:464 | lcd_e_pin |
| lcd_rs_pin | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:469 | lcd_rs_pin |
| lcd_rw_pin | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:474 | lcd_rw_pin |
| lcd_cl_pin | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:479 | lcd_cl_pin |
| lcd_da_pin | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:484 | lcd_da_pin |
| lcd_bl_pin | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:489 | lcd_bl_pin |
| lcd_enabled | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:496 | lcd_enabled |
| keypad_enabled | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/auxdisplay/panel.c:500 | keypad_enabled |
| log | 模块参数 | log_devres, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/base/devres.c:54 | log |
| fd_def_df0 | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/amiflop.c:234 | fd_def_df0 |
| UseTrackbuffer | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/ataflop.c:359 | UseTrackbuffer |
| UserSteprate | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/ataflop.c:384 | UserSteprate |
| rd_nr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/brd.c:230 | rd_nr |
| rd_size | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/brd.c:234 | rd_size |
| max_part | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/brd.c:238 | max_part |
| floppy | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/floppy.c:5010 | floppy |
| FLOPPY_IRQ | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/floppy.c:5011 | FLOPPY_IRQ |
| FLOPPY_DMA | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/floppy.c:5012 | FLOPPY_DMA |
| max_loop | 模块参数 | &max_loop_param_ops, &max_loop, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/loop.c:1816 | max_loop |
| max_loop | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/loop.c:1819 | max_loop |
| max_part | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/loop.c:1823 | max_part |
| start | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/n64cart.c:35 | start |
| size | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/n64cart.c:39 | size |
| nbds_max | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/nbd.c:2761 | nbds_max |
| max_part | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/nbd.c:2763 | max_part |
| size | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/ps3vram.c:98 | size |
| single_major | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/rbd.c:491 | single_major |
| ublks_max | 模块参数 | &ublk_max_unprivileged_ublks_ops, &unprivileged_ublks_max, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/ublk_drv.c:4013 | ublks_max |
| num_request_queues | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/virtio_blk.c:34 | num_request_queues |
| poll_queues | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/virtio_blk.c:41 | poll_queues |
| queue_depth | 模块参数 | virtblk_queue_depth, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/virtio_blk.c:1236 | queue_depth |
| max_indirect_segments | 模块参数 | xen_blkif_max_segments, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkfront.c:139 | max_indirect_segments |
| max_queues | 模块参数 | xen_blkif_max_queues, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkfront.c:144 | max_queues |
| max_ring_page_order | 模块参数 | xen_blkif_max_ring_order, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkfront.c:152 | max_ring_page_order |
| trusted | 模块参数 | xen_blkif_trusted, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkfront.c:156 | trusted |
| feature_persistent | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkfront.c:1764 | feature_persistent |
| aoe_maxsectors | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/aoe/aoeblk.c:29 | aoe_maxsectors |
| aoe_deadsecs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/aoe/aoecmd.c:29 | aoe_deadsecs |
| aoe_maxout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/aoe/aoecmd.c:33 | aoe_maxout |
| aoe_dyndevs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/aoe/aoedev.c:22 | aoe_dyndevs |
| enable_faults | 模块参数 | drbd_enable_faults, int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:76 | enable_faults |
| fault_rate | 模块参数 | drbd_fault_rate, int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:78 | fault_rate |
| fault_count | 模块参数 | drbd_fault_count, int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:80 | fault_count |
| fault_devs | 模块参数 | drbd_fault_devs, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:82 | fault_devs |
| allow_oos | 模块参数 | drbd_allow_oos, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:89 | allow_oos |
| disable_sendpage | 模块参数 | drbd_disable_sendpage, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:90 | disable_sendpage |
| proc_details | 模块参数 | drbd_proc_details, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:94 | proc_details |
| minor_count | 模块参数 | drbd_minor_count, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/drbd/drbd_main.c:100 | minor_count |
| virt_boundary | 模块参数 | g_virt_boundary, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:81 | virt_boundary |
| no_sched | 模块参数 | g_no_sched, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:85 | no_sched |
| submit_queues | 模块参数 | g_submit_queues, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:89 | submit_queues |
| poll_queues | 模块参数 | g_poll_queues, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:93 | poll_queues |
| home_node | 模块参数 | g_home_node, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:97 | home_node |
| gb | 模块参数 | g_gb, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:161 | gb |
| bs | 模块参数 | g_bs, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:165 | bs |
| max_sectors | 模块参数 | g_max_sectors, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:169 | max_sectors |
| nr_devices | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:173 | nr_devices |
| blocking | 模块参数 | g_blocking, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:177 | blocking |
| shared_tags | 模块参数 | g_shared_tags, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:181 | shared_tags |
| shared_tag_bitmap | 模块参数 | g_shared_tag_bitmap, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:185 | shared_tag_bitmap |
| completion_nsec | 模块参数 | g_completion_nsec, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:205 | completion_nsec |
| hw_queue_depth | 模块参数 | g_hw_queue_depth, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:209 | hw_queue_depth |
| use_per_node_hctx | 模块参数 | g_use_per_node_hctx, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:213 | use_per_node_hctx |
| memory_backed | 模块参数 | g_memory_backed, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:217 | memory_backed |
| discard | 模块参数 | g_discard, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:221 | discard |
| cache_size | 模块参数 | g_cache_size, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:225 | cache_size |
| fua | 模块参数 | g_fua, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:229 | fua |
| mbps | 模块参数 | g_mbps, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:233 | mbps |
| zoned | 模块参数 | g_zoned, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:237 | zoned |
| zone_size | 模块参数 | g_zone_size, ulong, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:241 | zone_size |
| zone_capacity | 模块参数 | g_zone_capacity, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:245 | zone_capacity |
| zone_nr_conv | 模块参数 | g_zone_nr_conv, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:249 | zone_nr_conv |
| zone_max_open | 模块参数 | g_zone_max_open, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:253 | zone_max_open |
| zone_max_active | 模块参数 | g_zone_max_active, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:257 | zone_max_active |
| zone_append_max_sectors | 模块参数 | g_zone_append_max_sectors, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:261 | zone_append_max_sectors |
| zone_full | 模块参数 | g_zone_full, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:266 | zone_full |
| rotational | 模块参数 | g_rotational, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/null_blk/main.c:270 | rotational |
| port_nr | 模块参数 | port_nr, ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/rnbd/rnbd-srv.c:23 | port_nr |
| dev_search_path | 模块参数 | &dev_search_path_ops, &dev_search_path_kparam_str, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/rnbd/rnbd-srv.c:57 | dev_search_path |
| max_buffer_pages | 模块参数 | max_buffer_pages, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/blkback.c:66 | max_buffer_pages |
| max_persistent_grants | 模块参数 | max_pgrants, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/blkback.c:82 | max_persistent_grants |
| persistent_grant_unused_seconds | 模块参数 | pgrant_timeout, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/blkback.c:92 | persistent_grant_unused_seconds |
| max_queues | 模块参数 | xenblk_max_queues, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/blkback.c:103 | max_queues |
| max_ring_page_order | 模块参数 | xen_blkif_max_ring_order, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/blkback.c:113 | max_ring_page_order |
| log_stats | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/blkback.c:131 | log_stats |
| feature_persistent | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/xenbus.c:162 | feature_persistent |
| buffer_squeeze_duration_ms | 模块参数 | buffer_squeeze_duration_ms, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/xen-blkback/xenbus.c:860 | buffer_squeeze_duration_ms |
| num_devices | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/block/zram/zram_drv.c:2923 | num_devices |
| enable_autosuspend | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/btmtksdio.c:1563 | enable_autosuspend |
| disable_scofix | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/btusb.c:4660 | disable_scofix |
| force_scofix | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/btusb.c:4663 | force_scofix |
| enable_autosuspend | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/btusb.c:4666 | enable_autosuspend |
| reset | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/btusb.c:4669 | reset |
| irq_polarity | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/hci_bcm.c:167 | irq_polarity |
| txcrc | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/hci_bcsp.c:783 | txcrc |
| hciextn | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/hci_bcsp.c:786 | hciextn |
| amp | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/bluetooth/hci_vhci.c:717 | amp |
| debug | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cdrom/cdrom.c:290 | debug |
| autoclose | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cdrom/cdrom.c:291 | autoclose |
| autoeject | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cdrom/cdrom.c:292 | autoeject |
| lockdoor | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cdrom/cdrom.c:293 | lockdoor |
| check_media_type | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cdrom/cdrom.c:294 | check_media_type |
| mrw_format_restart | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cdrom/cdrom.c:295 | mrw_format_restart |
| hangcheck_tick | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hangcheck-timer.c:52 | hangcheck_tick |
| hangcheck_margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hangcheck-timer.c:54 | hangcheck_margin |
| hangcheck_reboot | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hangcheck-timer.c:56 | hangcheck_reboot |
| hangcheck_dump_tasks | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hangcheck-timer.c:58 | hangcheck_dump_tasks |
| parport | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/lp.c:882 | parport |
| reset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/lp.c:883 | reset |
| flashdebug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/nwflash.c:624 | flashdebug |
| major | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/pc8736x_gpio.c:33 | major |
| ratelimit_disable | 模块参数 | ratelimit_disable, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/random.c:104 | ratelimit_disable |
| major | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/scx200_gpio.c:34 | major |
| minor | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:55 | minor |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:60 | verbose |
| fnkeyinit | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:64 | fnkeyinit |
| camera | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:69 | camera |
| compat | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:74 | compat |
| mask | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:79 | mask |
| useinput | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:84 | useinput |
| check_ioport | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/sonypi.c:89 | check_ioport |
| fn | 模块参数 | tosh_fn, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/toshiba.c:70 | fn |
| agp_try_unsupported | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/agp/amd64-agp.c:804 | agp_try_unsupported |
| agp_sis_force_delay | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/agp/sis-agp.c:432 | agp_sis_force_delay |
| agp_sis_agp_spec | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/agp/sis-agp.c:434 | agp_sis_agp_spec |
| aperture | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/agp/uninorth-agp.c:722 | aperture |
| current_quality | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hw_random/core.c:50 | current_quality |
| default_quality | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hw_random/core.c:53 | default_quality |
| seed_sel | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hw_random/hisi-rng.c:26 | seed_sel |
| self_test | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hw_random/imx-rngc.c:61 | self_test |
| no_fwh_detect | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hw_random/intel-rng.c:150 | no_fwh_detect |
| autoreq | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hw_random/jh7110-trng.c:112 | autoreq |
| autoage | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/hw_random/jh7110-trng.c:118 | autoage |
| bt_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_bt_sm.c:31 | bt_debug |
| ipmi_major | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_devintf.c:792 | ipmi_major |
| bmcaddr | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ipmb.c:25 | bmcaddr |
| retry_time_ms | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ipmb.c:29 | retry_time_ms |
| max_retries | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ipmb.c:33 | max_retries |
| kcs_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_kcs_sm.c:40 | kcs_debug |
| panic_op | 模块参数 | &panic_op_ops, NULL, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_msghandler.c:109 | panic_op |
| maintenance_mode_timeout_ms | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_msghandler.c:117 | maintenance_mode_timeout_ms |
| default_retry_ms | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_msghandler.c:136 | default_retry_ms |
| default_maintenance_retry_ms | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_msghandler.c:142 | default_maintenance_retry_ms |
| default_max_retries | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_msghandler.c:148 | default_max_retries |
| max_users | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_msghandler.c:154 | max_users |
| max_msgs_per_user | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_msghandler.c:160 | max_msgs_per_user |
| poweroff_powercycle | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_poweroff.c:70 | poweroff_powercycle |
| force_kipmid | 模块参数 | int, &num_force_kipmid, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_intf.c:1301 | force_kipmid |
| unload_when_empty | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_intf.c:1304 | unload_when_empty |
| kipmid_max_busy_us | 模块参数 | uint, &num_max_busy_us, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_intf.c:1307 | kipmid_max_busy_us |
| trypci | 模块参数 | si_trypci, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_pci.c:18 | trypci |
| tryplatform | 模块参数 | si_tryplatform, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_platform.c:37 | tryplatform |
| tryacpi | 模块参数 | si_tryacpi, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_platform.c:41 | tryacpi |
| tryopenfirmware | 模块参数 | si_tryopenfirmware, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_platform.c:46 | tryopenfirmware |
| trydmi | 模块参数 | si_trydmi, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_si_platform.c:51 | trydmi |
| smic_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_smic_sm.c:43 | smic_debug |
| addr | 模块参数 | ushort, &num_addrs, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1180 | addr |
| adapter_name | 模块参数 | charp, &num_adapter_names, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1185 | adapter_name |
| slave_addrs | 模块参数 | int, &num_slave_addrs, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1190 | slave_addrs |
| alerts_broken | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1195 | alerts_broken |
| dbg | 模块参数 | int, &num_dbg, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1205 | dbg |
| dbg_probe | 模块参数 | ssif_dbg_probe, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1209 | dbg_probe |
| tryacpi | 模块参数 | ssif_tryacpi, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1213 | tryacpi |
| trydmi | 模块参数 | ssif_trydmi, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_ssif.c:1217 | trydmi |
| ifnum_to_use | 模块参数 | wdog_ifnum, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:274 | ifnum_to_use |
| timeout | 模块参数 | timeout, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:279 | timeout |
| pretimeout | 模块参数 | timeout, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:282 | pretimeout |
| panic_wdt_timeout | 模块参数 | timeout, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:285 | panic_wdt_timeout |
| action | 模块参数 | &param_ops_str, action_op, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:288 | action |
| preaction | 模块参数 | &param_ops_str, preaction_op, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:292 | preaction |
| preop | 模块参数 | &param_ops_str, preop_op, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:296 | preop |
| start_now | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:300 | start_now |
| nowayout | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/ipmi/ipmi_watchdog.c:304 | nowayout |
| mwave_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/mwave/mwavedd.c:83 | mwave_debug |
| suspend_pcr | 模块参数 | tpm_suspend_pcr, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/tpm/tpm-interface.c:38 | suspend_pcr |
| disable_pcr_integrity | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/tpm/tpm2-cmd.c:21 | disable_pcr_integrity |
| busy_timeout_ms | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/tpm/tpm_crb_ffa.c:19 | busy_timeout_ms |
| interrupts | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/tpm/tpm_tis.c:91 | interrupts |
| itpm | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/tpm/tpm_tis.c:95 | itpm |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/char/tpm/tpm_tis.c:100 | force |
| mcore_booted | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/clk/imx/clk-imx8mm.c:641 | mcore_booted |
| mcore_booted | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/clk/imx/clk-imx8mn.c:635 | mcore_booted |
| mcore_booted | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/clk/imx/clk-imx8mp.c:900 | mcore_booted |
| mcore_booted | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/clk/imx/clk-imx8mq.c:637 | mcore_booted |
| mcore_booted | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/clk/imx/clk-imx93.c:390 | mcore_booted |
| mhz27 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/clocksource/scx200_hrt.c:24 | mhz27 |
| ppm | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/clocksource/scx200_hrt.c:28 | ppm |
| comedi_num_legacy_minors | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/comedi/comedi_fops.c:73 | comedi_num_legacy_minors |
| comedi_default_buf_size_kb | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/comedi/comedi_fops.c:79 | comedi_default_buf_size_kb |
| comedi_default_buf_maxsize_kb | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/comedi/comedi_fops.c:86 | comedi_default_buf_maxsize_kb |
| noauto | 模块参数 | config_mode, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/comedi/drivers/comedi_test.c:68 | noauto |
| amplitude | 模块参数 | set_amplitude, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/comedi/drivers/comedi_test.c:71 | amplitude |
| period | 模块参数 | set_period, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/comedi/drivers/comedi_test.c:74 | period |
| legacy_invert_outputs | 模块参数 | ni_65xx_legacy_invert_outputs, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/comedi/drivers/ni_65xx.c:263 | legacy_invert_outputs |
| acpi_pstate_strict | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/acpi-cpufreq.c:1060 | acpi_pstate_strict |
| fie_disabled | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/cppc_cpufreq.c:38 | fie_disabled |
| fid | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/cpufreq-nforce2.c:54 | fid |
| min_fsb | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/cpufreq-nforce2.c:55 | min_fsb |
| off | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/cpufreq.c:3091 | off |
| max_freq | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/elanfreq.c:218 | max_freq |
| freq_failsafe_off | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/e_powersaver.c:406 | freq_failsafe_off |
| voltage_failsafe_off | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/e_powersaver.c:408 | voltage_failsafe_off |
| ignore_acpi_limit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/e_powersaver.c:411 | ignore_acpi_limit |
| set_max_voltage | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/e_powersaver.c:414 | set_max_voltage |
| pci_busclk | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/gx-suspmod.c:125 | pci_busclk |
| max_duration | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/gx-suspmod.c:134 | max_duration |
| disable_acpi_c3 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/longhaul.c:982 | disable_acpi_c3 |
| scale_voltage | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/longhaul.c:986 | scale_voltage |
| revid_errata | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/longhaul.c:991 | revid_errata |
| enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/longhaul.c:995 | enable |
| nowait | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/loongson2_cpufreq.c:174 | nowait |
| max_multiplier | 模块参数 | param_max_multiplier, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/powernow-k6.c:32 | max_multiplier |
| bus_frequency | 模块参数 | param_busfreq, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/powernow-k6.c:35 | bus_frequency |
| acpi_force | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/powernow-k7.c:685 | acpi_force |
| freq_debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/pxa2xx-cpufreq.c:32 | freq_debug |
| pxa27x_maxfreq | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/pxa2xx-cpufreq.c:41 | pxa27x_maxfreq |
| pxa255_turbo_table | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/pxa2xx-cpufreq.c:90 | pxa255_turbo_table |
| relaxed_check | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/speedstep-lib.c:472 | relaxed_check |
| smi_cmd | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/speedstep-smi.c:377 | smi_cmd |
| smi_sig | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpufreq/speedstep-smi.c:378 | smi_sig |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpuidle/cpuidle-haltpoll.c:22 | force |
| off | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpuidle/cpuidle.c:821 | off |
| guest_halt_poll_ns | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpuidle/governors/haltpoll.c:25 | guest_halt_poll_ns |
| guest_halt_poll_shrink | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpuidle/governors/haltpoll.c:29 | guest_halt_poll_shrink |
| guest_halt_poll_grow | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpuidle/governors/haltpoll.c:33 | guest_halt_poll_grow |
| guest_halt_poll_grow_start | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpuidle/governors/haltpoll.c:37 | guest_halt_poll_grow_start |
| guest_halt_poll_allow_shrink | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cpuidle/governors/haltpoll.c:41 | guest_halt_poll_allow_shrink |
| flow_debug_logging | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/bcm/cipher.c:50 | flow_debug_logging |
| packet_debug_logging | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/bcm/cipher.c:54 | packet_debug_logging |
| debug_logging_sleep | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/bcm/cipher.c:58 | debug_logging_sleep |
| cipher_pri | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/bcm/cipher.c:71 | cipher_pri |
| hash_pri | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/bcm/cipher.c:75 | hash_pri |
| aead_pri | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/bcm/cipher.c:79 | aead_pri |
| num_vfs | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/cavium/cpt/cptpf_main.c:20 | num_vfs |
| qlen | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/cavium/nitrox/nitrox_main.c:48 | qlen |
| aes_disable | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-crypto-main.c:30 | aes_disable |
| sha_disable | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-crypto-main.c:34 | sha_disable |
| des3_disable | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-crypto-main.c:38 | des3_disable |
| rsa_disable | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-crypto-main.c:42 | rsa_disable |
| nqueues | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-dev.c:35 | nqueues |
| max_devs | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-dev.c:41 | max_devs |
| dma_chan_attr | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-dmaengine.c:36 | dma_chan_attr |
| dmaengine | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/ccp-dmaengine.c:40 | dmaengine |
| psp_cmd_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/sev-dev.c:63 | psp_cmd_timeout |
| psp_probe_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/sev-dev.c:67 | psp_probe_timeout |
| init_ex_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/sev-dev.c:71 | init_ex_path |
| psp_init_on_probe | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccp/sev-dev.c:75 | psp_init_on_probe |
| dump_desc | 模块参数 | cc_dump_desc, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccree/cc_driver.c:31 | dump_desc |
| dump_bytes | 模块参数 | cc_dump_bytes, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccree/cc_driver.c:34 | dump_bytes |
| sec_disable | 模块参数 | cc_sec_disable, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/ccree/cc_driver.c:38 | sec_disable |
| uacce_mode | 模块参数 | &hpre_uacce_mode_ops, &uacce_mode, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/hpre/hpre_main.c:426 | uacce_mode |
| pf_q_num | 模块参数 | &hpre_pf_q_num_ops, &pf_q_num, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/hpre/hpre_main.c:443 | pf_q_num |
| vfs_num | 模块参数 | &vfs_num_ops, &vfs_num, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/hpre/hpre_main.c:452 | vfs_num |
| pf_q_num | 模块参数 | &sec_pf_q_num_ops, &pf_q_num, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/sec2/sec_main.c:369 | pf_q_num |
| ctx_q_num | 模块参数 | &sec_ctx_q_num_ops, &ctx_q_num, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/sec2/sec_main.c:397 | ctx_q_num |
| vfs_num | 模块参数 | &vfs_num_ops, &vfs_num, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/sec2/sec_main.c:406 | vfs_num |
| uacce_mode | 模块参数 | &sec_uacce_mode_ops, &uacce_mode, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/sec2/sec_main.c:465 | uacce_mode |
| sgl_sge_nr | 模块参数 | &sgl_sge_nr_ops, &sgl_sge_nr, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/zip/zip_crypto.c:111 | sgl_sge_nr |
| perf_mode | 模块参数 | &zip_com_perf_ops, &perf_mode, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/zip/zip_main.c:400 | perf_mode |
| uacce_mode | 模块参数 | &zip_uacce_mode_ops, &uacce_mode, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/zip/zip_main.c:413 | uacce_mode |
| pf_q_num | 模块参数 | &pf_q_num_ops, &pf_q_num, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/zip/zip_main.c:430 | pf_q_num |
| vfs_num | 模块参数 | &vfs_num_ops, &vfs_num, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/hisilicon/zip/zip_main.c:439 | vfs_num |
| max_rings | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/inside-secure/safexcel.c:28 | max_rings |
| aes_sw_max_len | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/qce/skcipher.c:19 | aes_sw_max_len |
| side_chan | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/crypto/starfive/jh7110-cryp.c:58 | side_chan |
| mbox_ready_timeout | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cxl/pci.c:54 | mbox_ready_timeout |
| media_ready_timeout | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/cxl/core/pci.c:24 | media_ready_timeout |
| disable | 模块参数 | nohmem, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dax/hmem/device.c:9 | disable |
| region_idle | 模块参数 | region_idle, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dax/hmem/hmem.c:9 | region_idle |
| pmu_period | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/devfreq/sun8i-a33-mbus.c:102 | pmu_period |
| init_nr_desc_per_channel | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/at_hdmac.c:507 | init_nr_desc_per_channel |
| init_nr_desc_per_channel | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/at_xdmac.c:368 | init_nr_desc_per_channel |
| nobounce | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:25 | nobounce |
| test_buf_size | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:29 | test_buf_size |
| threads_per_chan | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:37 | threads_per_chan |
| max_channels | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:42 | max_channels |
| iterations | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:47 | iterations |
| dmatest | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:52 | dmatest |
| xor_sources | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:57 | xor_sources |
| pq_sources | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:62 | pq_sources |
| timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:67 | timeout |
| noverify | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:72 | noverify |
| norandom | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:76 | norandom |
| verbose | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:80 | verbose |
| alignment | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:84 | alignment |
| transfer_size | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:88 | transfer_size |
| polled | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:92 | polled |
| run | 模块参数 | &run_ops, &dmatest_run, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:162 | run |
| channel | 模块参数 | &multi_chan_ops, &newchan_kps, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:177 | channel |
| test_list | 模块参数 | &test_list_ops, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:184 | test_list |
| wait | 模块参数 | &wait_ops, &wait, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/dmatest.c:299 | wait |
| init_nr_desc_per_channel | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/pch_dma.c:60 | init_nr_desc_per_channel |
| max_hw_q | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/amd/ae4dma/ae4dma-dev.c:14 | max_hw_q |
| sva | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/idxd/init.c:31 | sva |
| tc_override | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/idxd/init.c:35 | tc_override |
| completion_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/ioat/dma.c:30 | completion_timeout |
| idle_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/ioat/dma.c:34 | idle_timeout |
| ioat_dca_enabled | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/ioat/init.c:127 | ioat_dca_enabled |
| ioat_pending_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/ioat/init.c:130 | ioat_pending_level |
| nr_desc_prm | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/qcom/hidma.c:98 | nr_desc_prm |
| max_write_request | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/qcom/hidma_mgmt.c:43 | max_write_request |
| max_read_request | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/qcom/hidma_mgmt.c:48 | max_read_request |
| max_wr_xactions | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/qcom/hidma_mgmt.c:53 | max_wr_xactions |
| max_rd_xactions | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/qcom/hidma_mgmt.c:58 | max_rd_xactions |
| slave_num | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma/sh/shdma-base.c:46 | slave_num |
| id | 模块参数 | selftests[__idx_##n].enabled, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma-buf/selftest.c:34 | id |
| st_filter | 模块参数 | __st_filter, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma-buf/selftest.c:162 | st_filter |
| list_limit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma-buf/udmabuf.c:20 | list_limit |
| size_limit_mb | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/dma-buf/udmabuf.c:24 | size_limit_mb |
| ecc_enable_override | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/amd64_edac.c:15 | ecc_enable_override |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/amd64_edac.c:4263 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/amd76x_edac.c:374 | edac_op_state |
| force_function_unhide | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/e752x_edac.c:1468 | force_function_unhide |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/e752x_edac.c:1473 | edac_op_state |
| sysbus_parity | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/e752x_edac.c:1476 | sysbus_parity |
| report_non_memory_errors | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/e752x_edac.c:1479 | report_non_memory_errors |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/e7xxx_edac.c:601 | edac_op_state |
| edac_mc_panic_on_ue | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/edac_mc_sysfs.c:77 | edac_mc_panic_on_ue |
| edac_mc_log_ue | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/edac_mc_sysfs.c:79 | edac_mc_log_ue |
| edac_mc_log_ce | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/edac_mc_sysfs.c:82 | edac_mc_log_ce |
| check_pci_errors | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/edac_pci_sysfs.c:738 | check_pci_errors |
| edac_pci_panic_on_pe | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/edac_pci_sysfs.c:741 | edac_pci_panic_on_pe |
| decoding_via_mca | 模块参数 | &decoding_via_mca_param_ops, &decoding_via_mca, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i10nm_base.c:1285 | decoding_via_mca |
| retry_rd_err_log | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i10nm_base.c:1288 | retry_rd_err_log |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i3000_edac.c:564 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i3200_edac.c:545 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i5000_edac.c:1580 | edac_op_state |
| misc_messages | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i5000_edac.c:1582 | misc_messages |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i5400_edac.c:1469 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i7300_edac.c:1214 | edac_op_state |
| use_pci_fixup | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i7core_edac.c:48 | use_pci_fixup |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i7core_edac.c:2398 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i82443bxgx_edac.c:461 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i82860_edac.c:361 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i82875p_edac.c:598 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/i82975x_edac.c:705 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/layerscape_edac.c:76 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/mpc85xx_edac.c:710 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/pasemi_edac.c:301 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/pnd2_edac.c:1579 | edac_op_state |
| disable_hardware_scrub | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/r82600_edac.c:421 | disable_hardware_scrub |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/r82600_edac.c:425 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/sb_edac.c:3682 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/skx_base.c:710 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/x38_edac.c:525 | edac_op_state |
| edac_op_state | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/edac/xgene_edac.c:2040 | edac_op_state |
| enable_dev | 模块参数 | int, &enable_dev_count, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/eisa/eisa-bus.c:448 | enable_dev |
| disable_dev | 模块参数 | int, &disable_dev_count, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/eisa/eisa-bus.c:449 | disable_dev |
| quirks | 模块参数 | param_quirks, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firewire/ohci.c:382 | quirks |
| remote_dma | 模块参数 | param_remote_dma, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firewire/ohci.c:394 | remote_dma |
| exclusive_login | 模块参数 | sbp2_param_exclusive_login, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firewire/sbp2.c:56 | exclusive_login |
| workarounds | 模块参数 | sbp2_param_workarounds, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firewire/sbp2.c:103 | workarounds |
| record_size | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firmware/efi/efi-pstore.c:14 | record_size |
| pstore_disable | 模块参数 | &pstore_disable_ops, &pstore_disable, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firmware/efi/efi-pstore.c:51 | pstore_disable |
| spincount | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firmware/google/gsmi.c:135 | spincount |
| s0ix_logging_enable | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firmware/google/gsmi.c:150 | s0ix_logging_enable |
| download_mode | 模块参数 | &download_mode_param_ops, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/firmware/qcom/qcom_scm.c:2329 | download_mode |
| discard_errors | 模块参数 | int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/fsi/fsi-core.c:1446 | discard_errors |
| bus_div | 模块参数 | aspeed_fsi_divisor, ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/fsi/fsi-master-aspeed.c:93 | bus_div |
| gpiobase | 模块参数 | modparam_gpiobase, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-bt8xx.c:66 | gpiobase |
| mask | 模块参数 | mask, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-cs5535.c:39 | mask |
| gpiobase | 模块参数 | modparam_gpiobase, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-ich.c:98 | gpiobase |
| gpio_mockup_ranges | 模块参数 | int, &gpio_mockup_num_ranges, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-mockup.c:68 | gpio_mockup_ranges |
| gpio_mockup_named_lines | 模块参数 | gpio_mockup_named_lines, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-mockup.c:71 | gpio_mockup_named_lines |
| gpioa_freq | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-viperboard.c:75 | gpioa_freq |
| base | 模块参数 | params.base, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-winbond.c:699 | base |
| gpios | 模块参数 | params.gpios, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-winbond.c:704 | gpios |
| ppgpios | 模块参数 | params.ppgpios, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-winbond.c:713 | ppgpios |
| odgpios | 模块参数 | params.odgpios, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-winbond.c:717 | odgpios |
| pledgpio | 模块参数 | params.pledgpio, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-winbond.c:727 | pledgpio |
| beepgpio | 模块参数 | params.beepgpio, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpio-winbond.c:731 | beepgpio |
| run_edge_events_on_boot | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpiolib-acpi-quirks.c:20 | run_edge_events_on_boot |
| ignore_wake | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpiolib-acpi-quirks.c:25 | ignore_wake |
| ignore_interrupt | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpio/gpiolib-acpi-quirks.c:31 | ignore_interrupt |
| edid_fixup | 模块参数 | edid_fixup, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_edid.c:1797 | edid_fixup |
| fbdev_emulation | 模块参数 | drm_fbdev_emulation, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_fb_helper.c:49 | fbdev_emulation |
| drm_fbdev_overalloc | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_fb_helper.c:54 | drm_fbdev_overalloc |
| panic_qr_version | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_panic.c:621 | panic_qr_version |
| debug | 模块参数 | __drm_debug, ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_print.c:57 | debug |
| debug | 模块参数 | &param_ops_dyndbg_classes, &drm_debug_bitmap, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_print.c:77 | debug |
| poll | 模块参数 | drm_kms_helper_poll, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_probe_helper.c:68 | poll |
| vblankoffdelay | 模块参数 | drm_vblank_offdelay, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_vblank.c:173 | vblankoffdelay |
| timestamp_precision_usec | 模块参数 | drm_timestamp_precision, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/drm_vblank.c:174 | timestamp_precision_usec |
| vramlimit | 模块参数 | amdgpu_vram_limit, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:279 | vramlimit |
| vis_vramlimit | 模块参数 | amdgpu_vis_vram_limit, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:286 | vis_vramlimit |
| gartsize | 模块参数 | amdgpu_gart_size, uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:294 | gartsize |
| gttsize | 模块参数 | amdgpu_gtt_size, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:303 | gttsize |
| moverate | 模块参数 | amdgpu_moverate, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:310 | moverate |
| audio | 模块参数 | amdgpu_audio, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:317 | audio |
| disp_priority | 模块参数 | amdgpu_disp_priority, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:324 | disp_priority |
| hw_i2c | 模块参数 | amdgpu_hw_i2c, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:331 | hw_i2c |
| pcie_gen2 | 模块参数 | amdgpu_pcie_gen2, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:338 | pcie_gen2 |
| msi | 模块参数 | amdgpu_msi, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:345 | msi |
| svm_default_granularity | 模块参数 | amdgpu_svm_default_granularity, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:352 | svm_default_granularity |
| dpm | 模块参数 | amdgpu_dpm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:382 | dpm |
| fw_load_type | 模块参数 | amdgpu_fw_load_type, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:392 | fw_load_type |
| aspm | 模块参数 | amdgpu_aspm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:399 | aspm |
| runpm | 模块参数 | amdgpu_runtime_pm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:409 | runpm |
| bapm | 模块参数 | amdgpu_bapm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:427 | bapm |
| deep_color | 模块参数 | amdgpu_deep_color, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:434 | deep_color |
| vm_size | 模块参数 | amdgpu_vm_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:441 | vm_size |
| vm_fragment_size | 模块参数 | amdgpu_vm_fragment_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:448 | vm_fragment_size |
| vm_block_size | 模块参数 | amdgpu_vm_block_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:455 | vm_block_size |
| vm_fault_stop | 模块参数 | amdgpu_vm_fault_stop, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:462 | vm_fault_stop |
| vm_update_mode | 模块参数 | amdgpu_vm_update_mode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:470 | vm_update_mode |
| dc | 模块参数 | amdgpu_dc, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:484 | dc |
| sched_jobs | 模块参数 | amdgpu_sched_jobs, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:491 | sched_jobs |
| sched_hw_submission | 模块参数 | amdgpu_sched_hw_submission, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:498 | sched_hw_submission |
| ppfeaturemask | 模块参数 | amdgpu_pp_feature_mask, hexint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:506 | ppfeaturemask |
| forcelongtraining | 模块参数 | amdgpu_force_long_training, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:514 | forcelongtraining |
| pcie_gen_cap | 模块参数 | amdgpu_pcie_gen_cap, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:522 | pcie_gen_cap |
| pcie_lane_cap | 模块参数 | amdgpu_pcie_lane_cap, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:530 | pcie_lane_cap |
| cg_mask | 模块参数 | amdgpu_cg_mask, ullong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:538 | cg_mask |
| pg_mask | 模块参数 | amdgpu_pg_mask, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:546 | pg_mask |
| sdma_phase_quantum | 模块参数 | amdgpu_sdma_phase_quantum, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:553 | sdma_phase_quantum |
| disable_cu | 模块参数 | amdgpu_disable_cu, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:560 | disable_cu |
| virtual_display | 模块参数 | amdgpu_virtual_display, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:571 | virtual_display |
| lbpw | 模块参数 | amdgpu_lbpw, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:578 | lbpw |
| compute_multipipe | 模块参数 | amdgpu_compute_multipipe, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:581 | compute_multipipe |
| ras_enable | 模块参数 | amdgpu_ras_enable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:602 | ras_enable |
| ras_mask | 模块参数 | amdgpu_ras_mask, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:610 | ras_mask |
| timeout_fatal_disable | 模块参数 | amdgpu_watchdog_timer.timeout_fatal_disable, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:617 | timeout_fatal_disable |
| timeout_period | 模块参数 | amdgpu_watchdog_timer.period, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:624 | timeout_period |
| si_support | 模块参数 | amdgpu_si_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:642 | si_support |
| cik_support | 模块参数 | amdgpu_cik_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:661 | cik_support |
| smu_memory_pool_size | 模块参数 | amdgpu_smu_memory_pool_size, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:671 | smu_memory_pool_size |
| async_gfx_ring | 模块参数 | amdgpu_async_gfx_ring, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:679 | async_gfx_ring |
| mcbp | 模块参数 | amdgpu_mcbp, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:687 | mcbp |
| discovery | 模块参数 | amdgpu_discovery, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:696 | discovery |
| mes | 模块参数 | amdgpu_mes, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:705 | mes |
| mes_log_enable | 模块参数 | amdgpu_mes_log_enable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:714 | mes_log_enable |
| mes_kiq | 模块参数 | amdgpu_mes_kiq, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:723 | mes_kiq |
| uni_mes | 模块参数 | amdgpu_uni_mes, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:732 | uni_mes |
| noretry | 模块参数 | amdgpu_noretry, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:742 | noretry |
| use_xgmi_p2p | 模块参数 | amdgpu_use_xgmi_p2p, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:758 | use_xgmi_p2p |
| hws_max_conc_proc | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:779 | hws_max_conc_proc |
| cwsr_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:790 | cwsr_enable |
| max_num_of_queues_per_device | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:799 | max_num_of_queues_per_device |
| send_sigterm | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:809 | send_sigterm |
| queue_preemption_timeout_ms | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:836 | queue_preemption_timeout_ms |
| debug_evictions | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:844 | debug_evictions |
| no_system_mem_limit | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:852 | no_system_mem_limit |
| pcie_p2p | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:877 | pcie_p2p |
| dcfeaturemask | 模块参数 | amdgpu_dc_feature_mask, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:887 | dcfeaturemask |
| dcdebugmask | 模块参数 | amdgpu_dc_debug_mask, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:894 | dcdebugmask |
| visualconfirm | 模块参数 | amdgpu_dc_visual_confirm, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:897 | visualconfirm |
| abmlevel | 模块参数 | amdgpu_dm_abm_level, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:914 | abmlevel |
| backlight | 模块参数 | amdgpu_backlight, bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:918 | backlight |
| damageclips | 模块参数 | amdgpu_damage_clips, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:930 | damageclips |
| tmz | 模块参数 | amdgpu_tmz, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:940 | tmz |
| freesync_video | 模块参数 | amdgpu_freesync_vid_mode, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:966 | freesync_video |
| bad_page_threshold | 模块参数 | amdgpu_bad_page_threshold, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:982 | bad_page_threshold |
| num_kcq | 模块参数 | amdgpu_num_kcq, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:985 | num_kcq |
| vcnfw_log | 模块参数 | amdgpu_vcnfw_log, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:992 | vcnfw_log |
| sg_display | 模块参数 | amdgpu_sg_display, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1002 | sg_display |
| umsch_mm | 模块参数 | amdgpu_umsch_mm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1011 | umsch_mm |
| umsch_mm_fwlog | 模块参数 | amdgpu_umsch_mm_fwlog, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1018 | umsch_mm_fwlog |
| smu_pptable_id | 模块参数 | amdgpu_smu_pptable_id, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1027 | smu_pptable_id |
| user_partt_mode | 模块参数 | amdgpu_user_partt_mode, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1041 | user_partt_mode |
| enforce_isolation | 模块参数 | amdgpu_enforce_isolation, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1049 | enforce_isolation |
| modeset | 模块参数 | amdgpu_modeset, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1058 | modeset |
| seamless | 模块参数 | amdgpu_seamless, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1065 | seamless |
| agp | 模块参数 | amdgpu_agp, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1092 | agp |
| wbrf | 模块参数 | amdgpu_wbrf, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1108 | wbrf |
| rebar | 模块参数 | amdgpu_rebar, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1118 | rebar |
| user_queue | 模块参数 | amdgpu_user_queue, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1130 | user_queue |
| hdmi_hpd_debounce_delay_ms | 模块参数 | amdgpu_hdmi_hpd_debounce_delay_ms, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/amd/amdgpu/amdgpu_drv.c:1140 | hdmi_hpd_debounce_delay_ms |
| modeset | 模块参数 | ast_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/ast/ast_drv.c:47 | modeset |
| test | 模块参数 | tc_test_pattern, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/bridge/tc358767.c:356 | test |
| scale | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/clients/drm_log.c:29 | scale |
| drm_dp_cec_unregister_delay | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/display/drm_dp_cec.c:90 | drm_dp_cec_unregister_delay |
| dump_core | 模块参数 | etnaviv_dump_core, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/etnaviv/etnaviv_dump.c:19 | dump_core |
| job_hang_limit | 模块参数 | etnaviv_job_hang_limit, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/etnaviv/etnaviv_sched.c:17 | job_hang_limit |
| hw_job_limit | 模块参数 | etnaviv_hw_jobs_limit, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/etnaviv/etnaviv_sched.c:19 | hw_job_limit |
| fimc_devs | 模块参数 | fimc_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/exynos/exynos_drm_fimc.c:46 | fimc_devs |
| legacyfb_depth | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/fsl-dcu/fsl_dcu_drm_drv.c:36 | legacyfb_depth |
| async_flush | 模块参数 | gud_async_flush, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/gud/gud_pipe.c:33 | async_flush |
| name | 模块参数 | i915_modparams.name, T, perm | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/i915/i915_params.c:45 | name |
| name | 模块参数 | intel_display_modparams.name, T, perm | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/i915/display/intel_display_params.c:15 | name |
| name_ | 模块参数 | pvr_device_param_defaults.name_, type_, \ 			   0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/imagination/pvr_params.c:16 | name_ |
| legacyfb_depth | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/imx/ipuv3/imx-drm-core.c:34 | legacyfb_depth |
| sched_timeout_ms | 模块参数 | lima_sched_timeout_ms, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/lima/lima_drv.c:26 | sched_timeout_ms |
| heap_init_nr_pages | 模块参数 | lima_heap_init_nr_pages, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/lima/lima_drv.c:29 | heap_init_nr_pages |
| max_error_tasks | 模块参数 | lima_max_error_tasks, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/lima/lima_drv.c:32 | max_error_tasks |
| job_hang_limit | 模块参数 | lima_job_hang_limit, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/lima/lima_drv.c:35 | job_hang_limit |
| modeset | 模块参数 | loongson_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/loongson/loongson_module.c:14 | modeset |
| vblank | 模块参数 | loongson_vblank, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/loongson/loongson_module.c:18 | vblank |
| modeset | 模块参数 | mgag200_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/mgag200/mgag200_drv.c:28 | modeset |
| dumpstate | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_drv.c:51 | dumpstate |
| modeset | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_drv.c:55 | modeset |
| separate_gpu_kms | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_drv.c:59 | separate_gpu_kms |
| prefer_mdp5 | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_drv.c:966 | prefer_mdp5 |
| fbdev | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_fbdev.c:22 | fbdev |
| enable_eviction | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_gem_shrinker.c:20 | enable_eviction |
| vm_log_shift | 模块参数 | vm_log_shift, uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_gem_vma.c:22 | vm_log_shift |
| rd_full | 模块参数 | rd_full, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_rd.c:46 | rd_full |
| num_hw_submissions | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/msm_ringbuffer.c:12 | num_hw_submissions |
| hang_debug | 模块参数 | hang_debug, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/adreno/adreno_device.c:13 | hang_debug |
| snapshot_debugbus | 模块参数 | snapshot_debugbus, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/adreno/adreno_device.c:17 | snapshot_debugbus |
| enable_preemption | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/adreno/adreno_device.c:21 | enable_preemption |
| skip_gpu | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/adreno/adreno_device.c:29 | skip_gpu |
| address_space_size | 模块参数 | ullong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/adreno/adreno_gpu.c:26 | address_space_size |
| dpu_use_virtual_planes | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/disp/dpu1/dpu_kms.c:56 | dpu_use_virtual_planes |
| psr_enabled | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/msm/dp/dp_display.c:32 | psr_enabled |
| vram_pushbuf | 模块参数 | nouveau_vram_pushbuf, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_chan.c:41 | vram_pushbuf |
| tv_disable | 模块参数 | nouveau_tv_disable, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_connector.c:363 | tv_disable |
| ignorelid | 模块参数 | nouveau_ignorelid, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_connector.c:367 | ignorelid |
| duallink | 模块参数 | nouveau_duallink, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_connector.c:371 | duallink |
| hdmimhz | 模块参数 | nouveau_hdmimhz, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_connector.c:375 | hdmimhz |
| mst | 模块参数 | nouveau_mst, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_dp.c:36 | mst |
| config | 模块参数 | nouveau_config, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_drm.c:91 | config |
| debug | 模块参数 | nouveau_debug, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_drm.c:95 | debug |
| noaccel | 模块参数 | nouveau_noaccel, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_drm.c:99 | noaccel |
| modeset | 模块参数 | nouveau_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_drm.c:104 | modeset |
| atomic | 模块参数 | nouveau_atomic, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_drm.c:108 | atomic |
| runpm | 模块参数 | nouveau_runtime_pm, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nouveau_drm.c:112 | runpm |
| tv_norm | 模块参数 | nouveau_tv_norm, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/dispnv04/tvnv17.c:44 | tv_norm |
| debug | 模块参数 | ch7006_debug, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/dispnv04/i2c/ch7006_drv.c:528 | debug |
| tv_norm | 模块参数 | ch7006_tv_norm, charp, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/dispnv04/i2c/ch7006_drv.c:532 | tv_norm |
| scale | 模块参数 | ch7006_scale, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/dispnv04/i2c/ch7006_drv.c:538 | scale |
| kms_vram_pushbuf | 模块参数 | nv50_dmac_vram_pushbuf, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/dispnv50/disp.c:229 | kms_vram_pushbuf |
| NVreg_RegistryDwords | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nvkm/subdev/gsp/rm/r535/gsp.c:568 | NVreg_RegistryDwords |
| keep_gsp_logging | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/nouveau/nvkm/subdev/gsp/rm/r535/gsp.c:1236 | keep_gsp_logging |
| ywrap | 模块参数 | ywrap_enabled, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/omapdrm/omap_fbdev.c:25 | ywrap |
| dsi_perf | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/omapdrm/dss/dsi.c:66 | dsi_perf |
| dump_core | 模块参数 | panfrost_dump_core, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/panfrost/panfrost_dump.c:19 | dump_core |
| modeset | 模块参数 | qxl_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/qxl/qxl_drv.c:64 | modeset |
| num_heads | 模块参数 | qxl_num_crtc, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/qxl/qxl_drv.c:67 | num_heads |
| no_wb | 模块参数 | radeon_no_wb, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:152 | no_wb |
| modeset | 模块参数 | radeon_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:155 | modeset |
| dynclks | 模块参数 | radeon_dynclks, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:158 | dynclks |
| r4xx_atom | 模块参数 | radeon_r4xx_atom, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:161 | r4xx_atom |
| vramlimit | 模块参数 | radeon_vram_limit, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:164 | vramlimit |
| agpmode | 模块参数 | radeon_agpmode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:167 | agpmode |
| gartsize | 模块参数 | radeon_gart_size, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:170 | gartsize |
| benchmark | 模块参数 | radeon_benchmarking, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:173 | benchmark |
| test | 模块参数 | radeon_testing, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:176 | test |
| connector_table | 模块参数 | radeon_connector_table, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:179 | connector_table |
| tv | 模块参数 | radeon_tv, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:182 | tv |
| audio | 模块参数 | radeon_audio, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:185 | audio |
| disp_priority | 模块参数 | radeon_disp_priority, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:188 | disp_priority |
| hw_i2c | 模块参数 | radeon_hw_i2c, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:191 | hw_i2c |
| pcie_gen2 | 模块参数 | radeon_pcie_gen2, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:194 | pcie_gen2 |
| msi | 模块参数 | radeon_msi, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:197 | msi |
| lockup_timeout | 模块参数 | radeon_lockup_timeout, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:200 | lockup_timeout |
| fastfb | 模块参数 | radeon_fastfb, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:203 | fastfb |
| dpm | 模块参数 | radeon_dpm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:206 | dpm |
| aspm | 模块参数 | radeon_aspm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:209 | aspm |
| runpm | 模块参数 | radeon_runtime_pm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:212 | runpm |
| hard_reset | 模块参数 | radeon_hard_reset, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:215 | hard_reset |
| vm_size | 模块参数 | radeon_vm_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:218 | vm_size |
| vm_block_size | 模块参数 | radeon_vm_block_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:221 | vm_block_size |
| deep_color | 模块参数 | radeon_deep_color, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:224 | deep_color |
| use_pflipirq | 模块参数 | radeon_use_pflipirq, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:227 | use_pflipirq |
| bapm | 模块参数 | radeon_bapm, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:230 | bapm |
| backlight | 模块参数 | radeon_backlight, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:233 | backlight |
| auxch | 模块参数 | radeon_auxch, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:236 | auxch |
| uvd | 模块参数 | radeon_uvd, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:239 | uvd |
| vce | 模块参数 | radeon_vce, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:242 | vce |
| si_support | 模块参数 | radeon_si_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:246 | si_support |
| cik_support | 模块参数 | radeon_cik_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/radeon/radeon_drv.c:250 | cik_support |
| sched_policy | 模块参数 | drm_sched_policy, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/scheduler/sched_main.c:94 | sched_policy |
| bkgcolor | 模块参数 | bkg_color, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/sti/sti_mixer.c:21 | bkgcolor |
| modeset | 模块参数 | bochs_modeset, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/tiny/bochs.c:63 | modeset |
| defx | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/tiny/bochs.c:66 | defx |
| defy | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/tiny/bochs.c:67 | defy |
| eco_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/tiny/gm12u320.c:32 | eco_mode |
| page_pool_size | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/ttm/ttm_pool.c:119 | page_pool_size |
| pages_limit | 模块参数 | ttm_pages_limit, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/ttm/ttm_tt.c:53 | pages_limit |
| dma32_pages_limit | 模块参数 | ttm_dma32_pages_limit, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/ttm/ttm_tt.c:58 | dma32_pages_limit |
| super_pages | 模块参数 | super_pages, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/v3d/v3d_drv.c:42 | super_pages |
| modeset | 模块参数 | vbox_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vboxvideo/vbox_drv.c:31 | modeset |
| modeset | 模块参数 | virtio_gpu_modeset, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/virtio/virtgpu_drv.c:52 | modeset |
| virglhack | 模块参数 | virtio_gpu_virglrenderer_workaround, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/virtio/virtgpu_object.c:32 | virglhack |
| enable_cursor | 模块参数 | enable_cursor, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vkms/vkms_drv.c:41 | enable_cursor |
| enable_writeback | 模块参数 | enable_writeback, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vkms/vkms_drv.c:45 | enable_writeback |
| enable_overlay | 模块参数 | enable_overlay, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vkms/vkms_drv.c:49 | enable_overlay |
| restrict_iommu | 模块参数 | vmw_restrict_iommu, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vmwgfx/vmwgfx_drv.c:263 | restrict_iommu |
| force_coherent | 模块参数 | vmw_force_coherent, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vmwgfx/vmwgfx_drv.c:265 | force_coherent |
| restrict_dma_mask | 模块参数 | vmw_restrict_dma_mask, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vmwgfx/vmwgfx_drv.c:267 | restrict_dma_mask |
| assume_16bpp | 模块参数 | vmw_assume_16bpp, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/vmwgfx/vmwgfx_drv.c:269 | assume_16bpp |
| svm_notifier_size | 模块参数 | xe_modparam.svm_notifier_size, uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/xe/xe_module.c:47 | svm_notifier_size |
| probe_display | 模块参数 | xe_modparam.probe_display, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/xe/xe_module.c:54 | probe_display |
| vram_bar_size | 模块参数 | xe_modparam.force_vram_bar_size, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/xe/xe_module.c:58 | vram_bar_size |
| guc_log_level | 模块参数 | xe_modparam.guc_log_level, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/xe/xe_module.c:62 | guc_log_level |
| max_vfs | 模块参数 | xe_modparam.max_vfs, uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/xe/xe_module.c:84 | max_vfs |
| aux_timeout_ms | 模块参数 | zynqmp_dp_aux_timeout_ms, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/xlnx/zynqmp_dp.c:41 | aux_timeout_ms |
| power_on_delay_ms | 模块参数 | zynqmp_dp_power_on_delay_ms, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/gpu/drm/xlnx/zynqmp_dp.c:48 | power_on_delay_ms |
| nogreybus | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/greybus/core.c:20 | nogreybus |
| fnmode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-apple.c:58 | fnmode |
| iso_layout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-apple.c:63 | iso_layout |
| swap_opt_cmd | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-apple.c:68 | swap_opt_cmd |
| swap_ctrl_cmd | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-apple.c:74 | swap_ctrl_cmd |
| swap_fn_leftctrl | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-apple.c:80 | swap_fn_leftctrl |
| brightness | 模块参数 | appletb_bl_def_brightness, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-appletb-bl.c:28 | brightness |
| mode | 模块参数 | appletb_tb_def_mode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-appletb-kbd.c:37 | mode |
| fntoggle | 模块参数 | appletb_tb_fn_toggle, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-appletb-kbd.c:44 | fntoggle |
| autodim | 模块参数 | appletb_tb_autodim, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-appletb-kbd.c:48 | autodim |
| dim_timeout | 模块参数 | appletb_tb_dim_timeout, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-appletb-kbd.c:52 | dim_timeout |
| idle_timeout | 模块参数 | appletb_tb_idle_timeout, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-appletb-kbd.c:56 | idle_timeout |
| ignore_special_drivers | 模块参数 | hid_ignore_special_drivers, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-core.c:45 | ignore_special_drivers |
| g6_is_space | 模块参数 | &cougar_g6_is_space_ops, &g6_is_space, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-cougar.c:321 | g6_is_space |
| gpio_push_pull | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-cp2112.c:180 | gpio_push_pull |
| use_fw_quirk | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-elo.c:36 | use_fw_quirk |
| debug | 模块参数 | ft260_debug, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-ft260.c:22 | debug |
| riso_kagaku_switch_green_blue | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-led.c:109 | riso_kagaku_switch_green_blue |
| lg4ff_no_autoswitch | 模块参数 | lg4ff_no_autoswitch, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-lg.c:941 | lg4ff_no_autoswitch |
| disable_tap_to_click | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-logitech-hidpp.c:37 | disable_tap_to_click |
| emulate_3button | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-magicmouse.c:24 | emulate_3button |
| emulate_scroll_wheel | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-magicmouse.c:31 | emulate_scroll_wheel |
| scroll_acceleration | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-magicmouse.c:47 | scroll_acceleration |
| report_undeciphered | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-magicmouse.c:51 | report_undeciphered |
| min_width | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-ntrig.c:24 | min_width |
| min_height | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-ntrig.c:28 | min_height |
| activate_slack | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-ntrig.c:32 | activate_slack |
| deactivate_slack | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-ntrig.c:37 | deactivate_slack |
| activation_width | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-ntrig.c:42 | activation_width |
| activation_height | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-ntrig.c:47 | activation_height |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-prodikeys.c:81 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-prodikeys.c:82 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-prodikeys.c:83 | enable |
| macro_key_remapping | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-razer.c:24 | macro_key_remapping |
| lizard_mode | 模块参数 | &steam_lizard_mode_ops, &lizard_mode, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-steam.c:1848 | lizard_mode |
| dpad_as_analog | 模块参数 | wiimote_dpad_as_analog, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/hid-wiimote-core.c:1878 | dpad_as_analog |
| touch_arbitration | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/wacom_wac.c:30 | touch_arbitration |
| sensor_mask | 模块参数 | sensor_mask_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/amd-sfh-hid/amd_sfh_pcie.c:38 | sensor_mask |
| dma_buf_size_limit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/intel-ish-hid/ishtp-fw-loader.c:1024 | dma_buf_size_limit |
| ishtp_use_dma | 模块参数 | ishtp_use_dma, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/intel-ish-hid/ishtp/bus.c:20 | ishtp_use_dma |
| mousepoll | 模块参数 | hid_mousepoll_interval, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/usbhid/hid-core.c:51 | mousepoll |
| jspoll | 模块参数 | hid_jspoll_interval, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/usbhid/hid-core.c:55 | jspoll |
| kbpoll | 模块参数 | hid_kbpoll_interval, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/usbhid/hid-core.c:59 | kbpoll |
| ignoreled | 模块参数 | ignoreled, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hid/usbhid/hid-core.c:63 | ignoreled |
| max_data_size | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hsi/clients/hsi_char.c:113 | max_data_size |
| pm | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hsi/clients/nokia-modem.c:19 | pm |
| max_version | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hv/connection.c:70 | max_version |
| hot_add | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hv/hv_balloon.c:471 | hot_add |
| pressure_report_delay | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hv/hv_balloon.c:474 | pressure_report_delay |
| timesync_implicit | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hv/hv_util.c:295 | timesync_implicit |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/abituguru.c:163 | force |
| bank1_types | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/abituguru.c:167 | bank1_types |
| fan_sensors | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/abituguru.c:174 | fan_sensors |
| pwms | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/abituguru.c:178 | pwms |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/abituguru.c:184 | verbose |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/abituguru3.c:621 | force |
| verbose | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/abituguru3.c:625 | verbose |
| force_cap_on | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/acpi_power_meter.c:1049 | force_cap_on |
| gpio_input | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/adm1026.c:36 | gpio_input |
| gpio_output | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/adm1026.c:38 | gpio_output |
| gpio_inverted | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/adm1026.c:41 | gpio_inverted |
| gpio_normal | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/adm1026.c:44 | gpio_normal |
| gpio_fan | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/adm1026.c:47 | gpio_fan |
| pwminv | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/amc6821.c:45 | pwminv |
| init | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/amc6821.c:48 | init |
| force_subclients | 模块参数 | short, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/asb100.c:44 | force_subclients |
| mutex_path | 模块参数 | mutex_path_override, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/asus-ec-sensors.c:1403 | mutex_path |
| new_if | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/asus_atk0110.c:25 | new_if |
| tjmax | 模块参数 | force_tjmax, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/coretemp.c:39 | tjmax |
| ignore_dmi | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dell-smm-hwmon.c:126 | ignore_dmi |
| restricted | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dell-smm-hwmon.c:131 | restricted |
| power_status | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dell-smm-hwmon.c:135 | power_status |
| fan_mult | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dell-smm-hwmon.c:140 | fan_mult |
| fan_max | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dell-smm-hwmon.c:144 | fan_max |
| force_start | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dme1737.c:36 | force_start |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dme1737.c:40 | force_id |
| probe_all_addr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/dme1737.c:44 | probe_all_addr |
| polarity | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/ds1621.c:41 | polarity |
| apd | 模块参数 | bint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/emc2103.c:47 | apd |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/f71805f.c:35 | force_id |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/f71882fg.c:106 | force_id |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/fschmd.c:44 | nowayout |
| extra_sensor_type | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/gl520sm.c:24 | extra_sensor_type |
| gpd_fan_board | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/gpd-fan.c:27 | gpd_fan_board |
| force_id | 模块参数 | ushort, &force_id_cnt, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/it87.c:3784 | force_id |
| ignore_resource_conflict | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/it87.c:3787 | ignore_resource_conflict |
| update_vbat | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/it87.c:3790 | update_vbat |
| fix_pwm_polarity | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/it87.c:3793 | fix_pwm_polarity |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/k10temp.c:31 | force |
| disable_block | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/lm93.c:143 | disable_block |
| init | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/lm93.c:148 | init |
| vccp_limit_type | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/lm93.c:152 | vccp_limit_type |
| vid_agtl | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/lm93.c:156 | vid_agtl |
| read_only | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/max1668.c:46 | read_only |
| fan_voltage | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/max6650.c:43 | fan_voltage |
| prescaler | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/max6650.c:44 | prescaler |
| clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/max6650.c:45 | clock |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/nct6683.c:40 | force |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/nct6775-platform.c:42 | force_id |
| fan_debounce | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/nct6775-platform.c:46 | fan_debounce |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/nct7904.c:115 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/nct7904.c:120 | nowayout |
| init | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/pc87360.c:56 | init |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/pc87360.c:65 | force_id |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/pc87427.c:34 | force_id |
| input_mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/pcf8591.c:22 | input_mode |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/sch56xx-common.c:25 | nowayout |
| force_addr | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/sis5595.c:63 | force_addr |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/smsc47b397.c:32 | force_id |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/smsc47m1.c:33 | force_id |
| adm1022_temp3 | 模块参数 | ushort, &adm1022_temp3_num, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/thmc50.c:30 | adm1022_temp3 |
| force_addr | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/via686a.c:44 | force_addr |
| uch_config | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/vt1211.c:28 | uch_config |
| int_mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/vt1211.c:32 | int_mode |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/vt1211.c:36 | force_id |
| force_addr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/vt8231.c:31 | force_addr |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83627ehf.c:65 | force_id |
| force_i2c | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83627hf.c:57 | force_i2c |
| init | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83627hf.c:62 | init |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83627hf.c:66 | force_id |
| force_subclients | 模块参数 | short, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83781d.c:53 | force_subclients |
| reset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83781d.c:58 | reset |
| init | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83781d.c:62 | init |
| force_subclients | 模块参数 | short, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83791d.c:45 | force_subclients |
| reset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83791d.c:50 | reset |
| init | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83791d.c:54 | init |
| force_subclients | 模块参数 | short, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83792d.c:43 | force_subclients |
| init | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83792d.c:48 | init |
| force_subclients | 模块参数 | short, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83793.c:48 | force_subclients |
| reset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83793.c:53 | reset |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83793.c:57 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83793.c:63 | nowayout |
| reset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83795.c:34 | reset |
| reset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/w83l786ng.c:30 | reset |
| delay | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/pmbus/max15301.c:43 | delay |
| wp | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/pmbus/pmbus_core.c:44 | wp |
| delay | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwmon/pmbus/zl6100.c:54 | delay |
| enable | 模块参数 | debug_enable, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/coresight/coresight-cpu-debug.c:112 | enable |
| boot_enable | 模块参数 | boot_enable, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/coresight/coresight-etm3x-core.c:42 | boot_enable |
| boot_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/coresight/coresight-etm4x-core.c:51 | boot_enable |
| pm_save_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/coresight/coresight-etm4x-core.c:59 | pm_save_enable |
| boot_nr_channel | 模块参数 | boot_nr_channel, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/coresight/coresight-stm.c:97 | boot_nr_channel |
| host_mode | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/intel_th/core.c:25 | host_mode |
| nr_dummies | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/stm/dummy_stm.c:42 | nr_dummies |
| fail_mode | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/stm/dummy_stm.c:46 | fail_mode |
| master_min | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/stm/dummy_stm.c:50 | master_min |
| master_max | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/stm/dummy_stm.c:54 | master_max |
| nr_channels | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/stm/dummy_stm.c:58 | nr_channels |
| nr_devs | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/stm/heartbeat.c:21 | nr_devs |
| interval_ms | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/hwtracing/stm/heartbeat.c:22 | interval_ms |
| chip_addr | 模块参数 | ushort, NULL, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/i2c-stub.c:36 | chip_addr |
| functionality | 模块参数 | ulong, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/i2c-stub.c:41 | functionality |
| bank_reg | 模块参数 | byte, NULL, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/i2c-stub.c:47 | bank_reg |
| bank_mask | 模块参数 | byte, NULL, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/i2c-stub.c:51 | bank_mask |
| bank_start | 模块参数 | byte, NULL, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/i2c-stub.c:55 | bank_start |
| bank_end | 模块参数 | byte, NULL, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/i2c-stub.c:59 | bank_end |
| bit_test | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/algos/i2c-algo-bit.c:36 | bit_test |
| i2c_debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/algos/i2c-algo-bit.c:41 | i2c_debug |
| i2c_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/algos/i2c-algo-pca.c:561 | i2c_debug |
| i2c_debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/algos/i2c-algo-pcf.c:422 | i2c_debug |
| frequency | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-diolan-u2c.c:90 | frequency |
| pch_i2c_speed | 模块参数 | int, (S_IRUSR \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-eg20t.c:888 | pch_i2c_speed |
| pch_clk | 模块参数 | int, (S_IRUSR \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-eg20t.c:889 | pch_clk |
| clock | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-elektor.c:318 | clock |
| own | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-elektor.c:319 | own |
| iic_force_poll | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-highlander.c:466 | iic_force_poll |
| iic_force_normal | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-highlander.c:467 | iic_force_normal |
| iic_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-highlander.c:468 | iic_timeout |
| iic_read_delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-highlander.c:469 | iic_read_delay |
| disable_features | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-i801.c:336 | disable_features |
| iic_force_poll | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-ibm_iic.c:53 | iic_force_poll |
| iic_force_fast | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-ibm_iic.c:57 | iic_force_fast |
| backbone_speed | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-isch.c:51 | backbone_speed |
| bus_speed | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-ismt.c:197 | bus_speed |
| bus_frequency | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-kempld.c:67 | bus_frequency |
| i2c_bus | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-kempld.c:72 | i2c_bus |
| i2c_gpio_mux | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-kempld.c:76 | i2c_gpio_mux |
| br_reg | 模块参数 | byte, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-nct6694.c:31 | br_reg |
| parport | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-parport.c:129 | parport |
| type | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-parport.c:137 | type |
| clock | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-pca-isa.c:193 | clock |
| scl_freq | 模块参数 | scl_freq, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-qup.c:157 | scl_freq |
| high_clock | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-sis630.c:94 | high_clock |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-sis630.c:97 | force |
| delay | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-tiny-usb.c:36 | delay |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-viapro.c:83 | force |
| i2c_bus_freq | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/i2c/busses/i2c-viperboard.c:32 | i2c_bus_freq |
| no_acpi | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:1713 | no_acpi |
| use_acpi | 模块参数 | force_use_acpi, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:1717 | use_acpi |
| no_native | 模块参数 | no_native, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:1721 | no_native |
| max_cstate | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:2531 | max_cstate |
| states_off | 模块参数 | disabled_states_mask, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:2538 | states_off |
| preferred_cstates | 模块参数 | preferred_states_mask, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:2549 | preferred_cstates |
| force_irq_on | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:2556 | force_irq_on |
| ibrs_off | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/idle/intel_idle.c:2561 | ibrs_off |
| low_rate_allow | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iio/imu/adis16475.c:163 | low_rate_allow |
| low_rate_allow | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iio/imu/adis16480.c:192 | low_rate_allow |
| netns_mode | 模块参数 | ib_devices_shared_netns, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/core/device.c:129 | netns_mode |
| send_queue_size | 模块参数 | mad_sendq_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/core/mad.c:78 | send_queue_size |
| recv_queue_size | 模块参数 | mad_recvq_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/core/mad.c:80 | recv_queue_size |
| force_mr | 模块参数 | rdma_rw_force_mr, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/core/rw.c:20 | force_mr |
| nocong | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:73 | nocong |
| enable_ecn | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:77 | enable_ecn |
| dack_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:81 | dack_mode |
| c4iw_max_read_depth | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:85 | c4iw_max_read_depth |
| enable_tcp_timestamps | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:90 | enable_tcp_timestamps |
| enable_tcp_sack | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:94 | enable_tcp_sack |
| enable_tcp_window_scaling | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:98 | enable_tcp_window_scaling |
| peer2peer | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:103 | peer2peer |
| p2p_type | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:107 | p2p_type |
| ep_timeout_secs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:112 | ep_timeout_secs |
| mpa_rev | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:117 | mpa_rev |
| markers_enabled | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:123 | markers_enabled |
| crc_enabled | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:127 | crc_enabled |
| rcv_win | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:131 | rcv_win |
| snd_win | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/cm.c:135 | snd_win |
| allow_db_fc_on_t5 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/device.c:49 | allow_db_fc_on_t5 |
| allow_db_coalescing_on_t5 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/device.c:54 | allow_db_coalescing_on_t5 |
| c4iw_wr_log | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/device.c:59 | c4iw_wr_log |
| c4iw_wr_log_size_order | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/device.c:63 | c4iw_wr_log_size_order |
| use_dsgl | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/mem.c:42 | use_dsgl |
| inline_threshold | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/mem.c:51 | inline_threshold |
| fastreg_support | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/provider.c:59 | fastreg_support |
| db_delay_usecs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/qp.c:39 | db_delay_usecs |
| ocqp_support | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/qp.c:43 | ocqp_support |
| db_fc_threshold | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/qp.c:47 | db_fc_threshold |
| db_coalescing_threshold | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/qp.c:53 | db_coalescing_threshold |
| max_fr_immd | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/cxgb4/qp.c:59 | max_fr_immd |
| aspm | 模块参数 | aspm_mode, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/aspm.c:20 | aspm |
| num_vls | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/chip.c:31 | num_vls |
| rcv_intr_timeout | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/chip.c:42 | rcv_intr_timeout |
| rcv_intr_count | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/chip.c:46 | rcv_intr_count |
| link_crc_mask | 模块参数 | ushort, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/chip.c:50 | link_crc_mask |
| loopback | 模块参数 | loopback, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/chip.c:54 | loopback |
| max_mtu | 模块参数 | hfi1_max_mtu, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/driver.c:35 | max_mtu |
| cu | 模块参数 | hfi1_cu, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/driver.c:40 | cu |
| cap_mask | 模块参数 | &cap_ops, &hfi1_cap_mask, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/driver.c:50 | cap_mask |
| num_user_contexts | 模块参数 | num_user_contexts, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/init.c:51 | num_user_contexts |
| krcvqs | 模块参数 | uint, &krcvqsset, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/init.c:57 | krcvqs |
| rcvarr_split | 模块参数 | hfi1_rcvarr_split, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/init.c:64 | rcvarr_split |
| eager_buffer_size | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/init.c:68 | eager_buffer_size |
| rcvhdrcnt | 模块参数 | rcvhdrcnt, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/init.c:72 | rcvhdrcnt |
| hdrq_entsize | 模块参数 | hfi1_hdrq_entsize, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/init.c:76 | hdrq_entsize |
| user_credit_return_threshold | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/init.c:80 | user_credit_return_threshold |
| pcie_caps | 模块参数 | hfi1_pcie_caps, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/pcie.c:404 | pcie_caps |
| pcie_target | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/pcie.c:618 | pcie_target |
| pcie_force | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/pcie.c:622 | pcie_force |
| pcie_retry | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/pcie.c:626 | pcie_retry |
| pcie_pset | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/pcie.c:633 | pcie_pset |
| pcie_ctle | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/pcie.c:637 | pcie_ctle |
| qp_table_size | 模块参数 | hfi1_qp_table_size, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/qp.c:21 | qp_table_size |
| sdma_descq_cnt | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/sdma.c:29 | sdma_descq_cnt |
| sdma_idle_cnt | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/sdma.c:33 | sdma_idle_cnt |
| num_sdma | 模块参数 | mod_num_sdma, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/sdma.c:37 | num_sdma |
| desct_intr | 模块参数 | sdma_desct_intr, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/sdma.c:41 | desct_intr |
| cache_size | 模块参数 | ulong, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/user_pages.c:14 | cache_size |
| sdma_comp_size | 模块参数 | hfi1_sdma_comp_ring_size, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/user_sdma.c:33 | sdma_comp_size |
| lkey_table_size | 模块参数 | hfi1_lkey_table_size, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:30 | lkey_table_size |
| max_pds | 模块参数 | hfi1_max_pds, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:36 | max_pds |
| max_ahs | 模块参数 | hfi1_max_ahs, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:41 | max_ahs |
| max_cqes | 模块参数 | hfi1_max_cqes, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:45 | max_cqes |
| max_cqs | 模块参数 | hfi1_max_cqs, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:50 | max_cqs |
| max_qp_wrs | 模块参数 | hfi1_max_qp_wrs, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:54 | max_qp_wrs |
| max_qps | 模块参数 | hfi1_max_qps, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:58 | max_qps |
| max_sges | 模块参数 | hfi1_max_sges, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:62 | max_sges |
| max_mcast_grps | 模块参数 | hfi1_max_mcast_grps, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:66 | max_mcast_grps |
| max_mcast_qp_attached | 模块参数 | hfi1_max_mcast_qp_attached, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:71 | max_mcast_qp_attached |
| max_srqs | 模块参数 | hfi1_max_srqs, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:77 | max_srqs |
| max_srq_sges | 模块参数 | hfi1_max_srq_sges, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:81 | max_srq_sges |
| max_srq_wrs | 模块参数 | hfi1_max_srq_wrs, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:85 | max_srq_wrs |
| piothreshold | 模块参数 | ushort, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:89 | piothreshold |
| sge_copy_mode | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:93 | sge_copy_mode |
| wss_threshold | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:110 | wss_threshold |
| wss_clean_period | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/hfi1/verbs.c:113 | wss_clean_period |
| sm_guid_assign | 模块参数 | mlx4_ib_sm_guid_assign, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mlx4/main.c:75 | sm_guid_assign |
| catas_reset_disable | 模块参数 | catas_reset_disable, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_catas.c:56 | catas_reset_disable |
| fw_cmd_doorbell | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_cmd.c:188 | fw_cmd_doorbell |
| debug_level | 模块参数 | mthca_debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:56 | debug_level |
| msi_x | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:64 | msi_x |
| tune_pci | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:74 | tune_pci |
| num_qp | 模块参数 | hca_profile.num_qp, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:101 | num_qp |
| rdb_per_qp | 模块参数 | hca_profile.rdb_per_qp, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:104 | rdb_per_qp |
| num_cq | 模块参数 | hca_profile.num_cq, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:107 | num_cq |
| num_mcg | 模块参数 | hca_profile.num_mcg, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:110 | num_mcg |
| num_mpt | 模块参数 | hca_profile.num_mpt, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:113 | num_mpt |
| num_mtt | 模块参数 | hca_profile.num_mtt, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:117 | num_mtt |
| num_udav | 模块参数 | hca_profile.num_udav, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:121 | num_udav |
| fmr_reserved_mtts | 模块参数 | hca_profile.fmr_reserved_mtts, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:124 | fmr_reserved_mtts |
| log_mtts_per_seg | 模块参数 | log_mtts_per_seg, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/mthca/mthca_main.c:129 | log_mtts_per_seg |
| usnic_log_lvl | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/usnic/usnic_ib_main.c:717 | usnic_log_lvl |
| usnic_ib_share_vf | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/hw/usnic/usnic_ib_main.c:718 | usnic_ib_share_vf |
| max_nonsrq_conn_qp | 模块参数 | ipoib_max_conn_qp, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/ipoib/ipoib_cm.c:48 | max_nonsrq_conn_qp |
| cm_data_debug_level | 模块参数 | data_debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/ipoib/ipoib_cm.c:56 | cm_data_debug_level |
| data_debug_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/ipoib/ipoib_ib.c:51 | data_debug_level |
| send_queue_size | 模块参数 | ipoib_sendq_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/ipoib/ipoib_main.c:64 | send_queue_size |
| recv_queue_size | 模块参数 | ipoib_recvq_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/ipoib/ipoib_main.c:66 | recv_queue_size |
| debug_level | 模块参数 | ipoib_debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/ipoib/ipoib_main.c:72 | debug_level |
| mcast_debug_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/ipoib/ipoib_multicast.c:53 | mcast_debug_level |
| debug_level | 模块参数 | iser_debug_level, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/iser/iscsi_iser.c:89 | debug_level |
| max_lun | 模块参数 | &iscsi_iser_size_ops, &iscsi_max_lun, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/iser/iscsi_iser.c:99 | max_lun |
| max_sectors | 模块参数 | &iscsi_iser_size_ops, &iser_max_sectors, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/iser/iscsi_iser.c:103 | max_sectors |
| always_register | 模块参数 | iser_always_reg, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/iser/iscsi_iser.c:108 | always_register |
| pi_enable | 模块参数 | iser_pi_enable, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/iser/iscsi_iser.c:113 | pi_enable |
| debug_level | 模块参数 | isert_debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/isert/ib_isert.c:28 | debug_level |
| sg_tablesize | 模块参数 | &sg_tablesize_ops, &isert_sg_tablesize, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/isert/ib_isert.c:39 | sg_tablesize |
| always_invalidate | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/rtrs/rtrs-srv.c:42 | always_invalidate |
| max_chunk_size | 模块参数 | max_chunk_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/rtrs/rtrs-srv.c:46 | max_chunk_size |
| sess_queue_depth | 模块参数 | sess_queue_depth, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/rtrs/rtrs-srv.c:51 | sess_queue_depth |
| srp_sg_tablesize | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:73 | srp_sg_tablesize |
| cmd_sg_entries | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:76 | cmd_sg_entries |
| indirect_sg_entries | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:80 | indirect_sg_entries |
| allow_ext_sg | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:84 | allow_ext_sg |
| topspin_workarounds | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:88 | topspin_workarounds |
| register_always | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:92 | register_always |
| never_register | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:96 | never_register |
| reconnect_delay | 模块参数 | &srp_tmo_ops, &srp_reconnect_delay, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:102 | reconnect_delay |
| fast_io_fail_tmo | 模块参数 | &srp_tmo_ops, &srp_fast_io_fail_tmo, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:107 | fast_io_fail_tmo |
| dev_loss_tmo | 模块参数 | &srp_tmo_ops, &srp_dev_loss_tmo, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:115 | dev_loss_tmo |
| use_imm_data | 模块参数 | srp_use_imm_data, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:126 | use_imm_data |
| max_imm_data | 模块参数 | srp_max_imm_data, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:131 | max_imm_data |
| ch_count | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srp/ib_srp.c:135 | ch_count |
| srp_max_req_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srpt/ib_srpt.c:75 | srp_max_req_size |
| srpt_srq_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/infiniband/ulp/srpt/ib_srpt.c:80 | srpt_srq_size |
| xres | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mousedev.c:40 | xres |
| yres | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mousedev.c:44 | yres |
| tap_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mousedev.c:48 | tap_time |
| use_ktime | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/gameport/gameport.c:31 | use_ktime |
| switch_config | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/joystick/fsia6b.c:31 | switch_config |
| psx_delay | 模块参数 | gc_psx_delay, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/joystick/gamecon.c:530 | psx_delay |
| port | 模块参数 | walkera0701_pp_no, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/joystick/walkera0701.c:37 | port |
| dpad_to_buttons | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/joystick/xpad.c:111 | dpad_to_buttons |
| triggers_to_buttons | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/joystick/xpad.c:115 | triggers_to_buttons |
| sticks_to_null | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/joystick/xpad.c:119 | sticks_to_null |
| auto_poweroff | 模块参数 | bool, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/joystick/xpad.c:123 | auto_poweroff |
| fnmode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/applespi.c:97 | fnmode |
| fnremap | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/applespi.c:101 | fnremap |
| iso_layout | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/applespi.c:105 | iso_layout |
| set | 模块参数 | atkbd_set, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/atkbd.c:37 | set |
| reset | 模块参数 | atkbd_reset, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/atkbd.c:45 | reset |
| softrepeat | 模块参数 | atkbd_softrepeat, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/atkbd.c:49 | softrepeat |
| softraw | 模块参数 | atkbd_softraw, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/atkbd.c:53 | softraw |
| scroll | 模块参数 | atkbd_scroll, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/atkbd.c:57 | scroll |
| extra | 模块参数 | atkbd_extra, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/atkbd.c:61 | extra |
| terminal | 模块参数 | atkbd_terminal, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/atkbd.c:65 | terminal |
| bell_volume | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/lkkbd.c:72 | bell_volume |
| keyclick_volume | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/lkkbd.c:76 | keyclick_volume |
| ctrlclick_volume | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/lkkbd.c:80 | ctrlclick_volume |
| lk201_compose_is_alt | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/keyboard/lkkbd.c:84 | lk201_compose_is_alt |
| channel_mask | 模块参数 | channel_mask, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/ati_remote2.c:96 | channel_mask |
| mode_mask | 模块参数 | mode_mask, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/ati_remote2.c:105 | mode_mask |
| phone | 模块参数 | charp, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/cm109.c:41 | phone |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/ideapad_slidebar.c:88 | force |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/keyspan_remote.c:19 | debug |
| use_low_level_irq | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/soc_button_array.c:22 | use_low_level_irq |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/wistron_btns.c:39 | force |
| keymap | 模块参数 | keymap_name, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/wistron_btns.c:43 | keymap |
| ptr_size | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/misc/xen-kbdfront.c:50 | ptr_size |
| threshold | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/appletouch.c:246 | threshold |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/appletouch.c:252 | debug |
| mouse_threshold | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/atarimouse.c:55 | mouse_threshold |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/bcm5974.c:163 | debug |
| elantech_smbus | 模块参数 | elantech_smbus, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/elantech.c:1917 | elantech_smbus |
| tpdebug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/hgpk.c:44 | tpdebug |
| recalib_delta | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/hgpk.c:48 | recalib_delta |
| jumpy_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/hgpk.c:54 | jumpy_delay |
| spew_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/hgpk.c:59 | spew_delay |
| recal_guard_time | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/hgpk.c:64 | recal_guard_time |
| post_interrupt_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/hgpk.c:69 | post_interrupt_delay |
| autorecal | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/hgpk.c:74 | autorecal |
| proto | 模块参数 | psmouse_max_proto, proto_abbrev, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/psmouse-base.c:54 | proto |
| resolution | 模块参数 | psmouse_resolution, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/psmouse-base.c:58 | resolution |
| rate | 模块参数 | psmouse_rate, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/psmouse-base.c:62 | rate |
| smartscroll | 模块参数 | psmouse_smartscroll, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/psmouse-base.c:66 | smartscroll |
| a4tech_workaround | 模块参数 | psmouse_a4tech_2wheels, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/psmouse-base.c:70 | a4tech_workaround |
| resetafter | 模块参数 | psmouse_resetafter, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/psmouse-base.c:74 | resetafter |
| resync_time | 模块参数 | psmouse_resync_time, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/psmouse-base.c:78 | resync_time |
| synaptics_intertouch | 模块参数 | synaptics_intertouch, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/synaptics.c:1781 | synaptics_intertouch |
| no_decel | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/synaptics_i2c.c:189 | no_decel |
| reduce_report | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/synaptics_i2c.c:194 | reduce_report |
| no_filter | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/synaptics_i2c.c:199 | no_filter |
| polling_req | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/synaptics_i2c.c:209 | polling_req |
| scan_rate | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/mouse/synaptics_i2c.c:214 | scan_rate |
| debug_flags | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/rmi4/rmi_bus.c:22 | debug_flags |
| no_hpsdc | 模块参数 | hp_sdc_disabled, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/hp_sdc.c:109 | no_hpsdc |
| nokbd | 模块参数 | i8042_nokbd, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:34 | nokbd |
| noaux | 模块参数 | i8042_noaux, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:38 | noaux |
| nomux | 模块参数 | i8042_nomux, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:42 | nomux |
| unlock | 模块参数 | i8042_unlock, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:46 | unlock |
| probe_defer | 模块参数 | i8042_probe_defer, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:50 | probe_defer |
| reset | 模块参数 | i8042_reset, reset_param, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:84 | reset |
| direct | 模块参数 | i8042_direct, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:88 | direct |
| dumbkbd | 模块参数 | i8042_dumbkbd, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:92 | dumbkbd |
| noloop | 模块参数 | i8042_noloop, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:96 | noloop |
| notimeout | 模块参数 | i8042_notimeout, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:100 | notimeout |
| kbdreset | 模块参数 | i8042_kbdreset, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:104 | kbdreset |
| dritek | 模块参数 | i8042_dritek, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:109 | dritek |
| nopnp | 模块参数 | i8042_nopnp, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:115 | nopnp |
| forcenorestore | 模块参数 | i8042_forcenorestore, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:120 | forcenorestore |
| debug | 模块参数 | i8042_debug, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:126 | debug |
| unmask_kbd_data | 模块参数 | i8042_unmask_kbd_data, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/i8042.c:130 | unmask_kbd_data |
| port | 模块参数 | parkbd_pp_no, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/parkbd.c:54 | port |
| mode | 模块参数 | parkbd_mode, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/serio/parkbd.c:58 | mode |
| programmableDelay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/tablet/aiptek.c:1899 | programmableDelay |
| jitterDelay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/tablet/aiptek.c:1901 | jitterDelay |
| kb_pressure_click | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/tablet/kbtab.c:19 | kb_pressure_click |
| gpio3 | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/ad7877.c:196 | gpio3 |
| invert_x | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/htcpen.c:41 | invert_x |
| invert_y | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/htcpen.c:44 | invert_y |
| cont_rate | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/mainstone-wm97xx.c:67 | cont_rate |
| pen_int | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/mainstone-wm97xx.c:77 | pen_int |
| pressure | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/mainstone-wm97xx.c:86 | pressure |
| ac97_touch_slot | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/mainstone-wm97xx.c:95 | ac97_touch_slot |
| sample_tolerance | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/mc13783_ts.c:25 | sample_tolerance |
| brightness | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/sur40.c:171 | brightness |
| contrast | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/sur40.c:175 | contrast |
| gain | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/sur40.c:179 | gain |
| swap_xy | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/usbtouchscreen.c:47 | swap_xy |
| hwcalib_xy | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/usbtouchscreen.c:51 | hwcalib_xy |
| pil | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9705.c:40 | pil |
| pressure | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9705.c:49 | pressure |
| delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9705.c:65 | delay |
| pdd | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9705.c:79 | pdd |
| mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9705.c:96 | mask |
| rpu | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9712.c:39 | rpu |
| pil | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9712.c:53 | pil |
| pressure | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9712.c:62 | pressure |
| delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9712.c:78 | delay |
| five_wire | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9712.c:87 | five_wire |
| mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9712.c:104 | mask |
| coord | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9712.c:114 | coord |
| rpu | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9713.c:39 | rpu |
| pil | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9713.c:53 | pil |
| pressure | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9713.c:62 | pressure |
| delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9713.c:78 | delay |
| five_wire | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9713.c:87 | five_wire |
| mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9713.c:104 | mask |
| coord | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm9713.c:114 | coord |
| abs_x | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm97xx-core.c:71 | abs_x |
| abs_y | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm97xx-core.c:75 | abs_y |
| abs_p | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/input/touchscreen/wm97xx-core.c:79 | abs_p |
| force_stage | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iommu/arm/arm-smmu/arm-smmu.c:57 | force_stage |
| disable_bypass | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iommu/arm/arm-smmu/arm-smmu.c:62 | disable_bypass |
| disable_msipolling | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iommu/arm/arm-smmu-v3/arm-smmu-v3.c:37 | disable_msipolling |
| disable_cmdqv | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iommu/arm/arm-smmu-v3/tegra241-cmdqv.c:113 | disable_cmdqv |
| bypass_vcmdq | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iommu/arm/arm-smmu-v3/tegra241-cmdqv.c:118 | bypass_vcmdq |
| allow_unsafe_interrupts | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/iommu/iommufd/device.c:15 | allow_unsafe_interrupts |
| major | 模块参数 | capi_major, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/capi/capi.c:57 | major |
| ttyminors | 模块参数 | capi_ttyminors, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/capi/capi.c:65 | ttyminors |
| showcapimsgs | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/capi/kcapi.c:38 | showcapimsgs |
| debug | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:227 | debug |
| poll | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:228 | poll |
| clock | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:229 | clock |
| timer | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:230 | timer |
| clockdelay_te | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:231 | clockdelay_te |
| clockdelay_nt | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:232 | clockdelay_nt |
| type | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:233 | type |
| pcm | 模块参数 | int, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:234 | pcm |
| dmask | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:235 | dmask |
| bmask | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:236 | bmask |
| iomode | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:237 | iomode |
| port | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:238 | port |
| hwid | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcmulti.c:239 | hwid |
| debug | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcpci.c:54 | debug |
| poll | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcpci.c:55 | poll |
| debug | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcsusb.c:36 | debug |
| poll | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/hfcsusb.c:37 | poll |
| irqloops | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/mISDNinfineon.c:253 | irqloops |
| irqloops | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/speedfax.c:106 | irqloops |
| led | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/w6692.c:109 | led |
| pots | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/hardware/mISDN/w6692.c:111 | pots |
| debug | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/core.c:19 | debug |
| debug | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/dsp_core.c:171 | debug |
| options | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/dsp_core.c:172 | options |
| poll | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/dsp_core.c:173 | poll |
| dtmfthreshold | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/dsp_core.c:174 | dtmfthreshold |
| type | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:250 | type |
| codec | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:251 | codec |
| ip | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:252 | ip |
| port | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:253 | port |
| remoteport | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:254 | remoteport |
| ondemand | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:255 | ondemand |
| limit | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:256 | limit |
| id | 模块参数 | uint, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:257 | id |
| ulaw | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:258 | ulaw |
| debug | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/isdn/mISDN/l1oip_core.c:259 | debug |
| nodetect | 模块参数 | nodetect, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/leds/leds-clevo-mail.c:24 | nodetect |
| nodetect | 模块参数 | nodetect, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/leds/leds-ss4200.c:70 | nodetect |
| led_off_delay_ms | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/leds/trigger/ledtrig-input-events.c:19 | led_off_delay_ms |
| restore_capslock_events | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/macintosh/adbhid.c:57 | restore_capslock_events |
| limit_adjust | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/macintosh/therm_adt746x.c:63 | limit_adjust |
| fan_speed | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/macintosh/therm_adt746x.c:67 | fan_speed |
| verbose | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/macintosh/therm_adt746x.c:71 | verbose |
| verbose | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/macintosh/ams/ams-core.c:22 | verbose |
| joystick | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/macintosh/ams/ams-input.c:19 | joystick |
| invert | 模块参数 | bool, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/macintosh/ams/ams-input.c:23 | invert |
| tx_poll_period | 模块参数 | tx_poll_period, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mailbox/zynqmp-ipi-mailbox.c:72 | tx_poll_period |
| max_cache_size_bytes | 模块参数 | dm_bufio_cache_size, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2885 | max_cache_size_bytes |
| max_age_seconds | 模块参数 | dm_bufio_max_age, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2888 | max_age_seconds |
| retain_bytes | 模块参数 | dm_bufio_retain_bytes, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2891 | retain_bytes |
| peak_allocated_bytes | 模块参数 | dm_bufio_peak_allocated, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2894 | peak_allocated_bytes |
| allocated_kmem_cache_bytes | 模块参数 | dm_bufio_allocated_kmem_cache, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2897 | allocated_kmem_cache_bytes |
| allocated_kmalloc_bytes | 模块参数 | dm_bufio_allocated_kmalloc, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2900 | allocated_kmalloc_bytes |
| allocated_get_free_pages_bytes | 模块参数 | dm_bufio_allocated_get_free_pages, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2903 | allocated_get_free_pages_bytes |
| allocated_vmalloc_bytes | 模块参数 | dm_bufio_allocated_vmalloc, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2906 | allocated_vmalloc_bytes |
| current_allocated_bytes | 模块参数 | dm_bufio_current_allocated, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-bufio.c:2909 | current_allocated_bytes |
| max_read_size | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-crypt.c:251 | max_read_size |
| max_write_size | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-crypt.c:254 | max_write_size |
| create | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-init.c:324 | create |
| waitfor | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-init.c:327 | waitfor |
| kcopyd_subjob_size_kb | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-kcopyd.c:40 | kcopyd_subjob_size_kb |
| &kcopyd_subjob_size_kb | 模块参数 | DEFAULT_SUB_JOB_SIZE_KB, MAX_SUB_JOB_SIZE_KB | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-kcopyd.c:47 | &kcopyd_subjob_size_kb |
| queue_if_no_path_timeout_secs | 模块参数 | queue_if_no_path_timeout_secs, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-mpath.c:2382 | queue_if_no_path_timeout_secs |
| devices_handle_discard_safely | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-raid.c:4163 | devices_handle_discard_safely |
| &reserved_rq_based_ios | 模块参数 | RESERVED_REQUEST_BASED_IOS, DM_RESERVED_MAX_IOS | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-rq.c:44 | &reserved_rq_based_ios |
| &dm_mq_nr_hw_queues | 模块参数 | 1, 32 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-rq.c:50 | &dm_mq_nr_hw_queues |
| &dm_mq_queue_depth | 模块参数 | DM_MQ_QUEUE_DEPTH, BLK_MQ_MAX_DEPTH | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-rq.c:55 | &dm_mq_queue_depth |
| reserved_rq_based_ios | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-rq.c:595 | reserved_rq_based_ios |
| use_blk_mq | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-rq.c:600 | use_blk_mq |
| dm_mq_nr_hw_queues | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-rq.c:603 | dm_mq_nr_hw_queues |
| dm_mq_queue_depth | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-rq.c:606 | dm_mq_queue_depth |
| snapshot_cow_threshold | 模块参数 | cow_threshold, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-snap.c:171 | snapshot_cow_threshold |
| stats_current_allocated_bytes | 模块参数 | shared_memory_amount, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-stats.c:1264 | stats_current_allocated_bytes |
| no_space_timeout | 模块参数 | no_space_timeout_secs, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-thin.c:4558 | no_space_timeout |
| prefetch_cluster | 模块参数 | dm_verity_prefetch_cluster, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-verity-target.c:50 | prefetch_cluster |
| require_signatures | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-verity-verify-sig.c:18 | require_signatures |
| unsigned int *module_param | 模块参数 | unsigned int def, unsigned int max | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm.c:172 | unsigned int *module_param |
| &reserved_bio_based_ios | 模块参数 | RESERVED_BIO_BASED_IOS, DM_RESERVED_MAX_IOS | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm.c:192 | &reserved_bio_based_ios |
| major | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm.c:3800 | major |
| reserved_bio_based_ios | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm.c:3803 | reserved_bio_based_ios |
| dm_numa_node | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm.c:3806 | dm_numa_node |
| swap_bios | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm.c:3809 | swap_bios |
| start_dirty_degraded | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/md.c:10868 | start_dirty_degraded |
| create_on_open | 模块参数 | bool, S_IRUSR\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/md.c:10870 | create_on_open |
| legacy_async_del_gendisk | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/md.c:10871 | legacy_async_del_gendisk |
| default_layout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/raid0.c:23 | default_layout |
| devices_handle_discard_safely | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/raid5.c:67 | devices_handle_discard_safely |
| bch_cutoff_writeback | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/bcache/super.c:2969 | bch_cutoff_writeback |
| bch_cutoff_writeback_sync | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/bcache/super.c:2972 | bch_cutoff_writeback_sync |
| log_level | 模块参数 | vdo_log_level, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/md/dm-vdo/dm-vdo-target.c:2930 | log_level |
| debug | 模块参数 | cec_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/core/cec-core.c:37 | debug |
| debug_phys_addr | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/core/cec-core.c:41 | debug_phys_addr |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/platform/s5p/s5p_cec.c:33 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/usb/extron-da-hd-4k-plus/extron-da-hd-4k-plus.c:36 | debug |
| vendor_id | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/usb/extron-da-hd-4k-plus/extron-da-hd-4k-plus.c:40 | vendor_id |
| hpd_never_low | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/usb/extron-da-hd-4k-plus/extron-da-hd-4k-plus.c:50 | hpd_never_low |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/usb/pulse8/pulse8-cec.c:50 | debug |
| persistent_config | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/cec/usb/pulse8/pulse8-cec.c:51 | persistent_config |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/common/cx2341x.c:25 | debug |
| debug | 模块参数 | b2c2_flexcop_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/common/b2c2/flexcop.c:34 | debug |
| saa7146_debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/common/saa7146/saa7146_core.c:18 | saa7146_debug |
| default_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/common/siano/smscoreapi.c:424 | default_mode |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/common/videobuf2/videobuf2-core.c:45 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/common/videobuf2/videobuf2-dma-sg.c:26 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/common/videobuf2/videobuf2-v4l2.c:37 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dmxdev.c:25 | debug |
| dvbdev_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvbdev.c:33 | dvbdev_debug |
| cam_debug | 模块参数 | dvb_ca_en50221_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_ca_en50221.c:35 | cam_debug |
| dvb_demux_tscheck | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_demux.c:26 | dvb_demux_tscheck |
| dvb_demux_speedcheck | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_demux.c:31 | dvb_demux_speedcheck |
| dvb_demux_feed_err_pkts | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_demux.c:36 | dvb_demux_feed_err_pkts |
| frontend_debug | 模块参数 | dvb_frontend_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_frontend.c:46 | frontend_debug |
| dvb_shutdown_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_frontend.c:48 | dvb_shutdown_timeout |
| dvb_force_auto_inversion | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_frontend.c:50 | dvb_force_auto_inversion |
| dvb_override_tune_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_frontend.c:52 | dvb_override_tune_delay |
| dvb_powerdown_on_sleep | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_frontend.c:54 | dvb_powerdown_on_sleep |
| dvb_mfe_wait_time | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_frontend.c:56 | dvb_mfe_wait_time |
| vb2_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-core/dvb_vb2.c:21 | vb2_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/atbm8830.c:23 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/au8522_common.c:261 | debug |
| analog_debug | 模块参数 | au8522_analog_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/au8522_decoder.c:34 | analog_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/au8522_dig.c:908 | debug |
| zv_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/au8522_dig.c:911 | zv_mode |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/bcm3510.c:67 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx22700.c:428 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx22702.c:39 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx24110.c:649 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx24113.c:595 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx24116.c:36 | debug |
| toneburst | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx24116.c:121 | toneburst |
| esno_snr | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx24116.c:127 | esno_snr |
| force_band | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx24123.c:24 | force_band |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cx24123.c:29 | debug |
| buffermode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/cxd2099.c:21 | buffermode |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib0070.c:24 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib0090.c:24 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib3000mb.c:40 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib3000mc.c:22 | debug |
| buggy_sfn_workaround | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib3000mc.c:26 | buggy_sfn_workaround |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib7000m.c:21 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib7000p.c:22 | debug |
| buggy_sfn_workaround | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib7000p.c:26 | buggy_sfn_workaround |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib8000.c:31 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dib9000.c:21 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dibx000_common.c:11 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/drxk_hard.c:150 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/ds3000.c:1124 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dvb-pll.c:41 | debug |
| id | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/dvb-pll.c:46 | id |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/gp8psk-fe.c:19 | debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/isl6423.c:21 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/itd1000.c:24 | debug |
| debug | 模块参数 | ix2505v_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/ix2505v.c:307 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/l64781.c:36 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lg2160.c:13 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lgdt3305.c:17 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lgdt3306a.c:21 | debug |
| forced_manual | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lgdt3306a.c:32 | forced_manual |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lgdt330x.c:39 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lgs8gl5.c:436 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lgs8gxx.c:31 | debug |
| fake_signal_str | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lgs8gxx.c:34 | fake_signal_str |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/lnbp22.c:23 | debug |
| debug | 模块参数 | m88rs2000_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/m88rs2000.c:39 | debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/mb86a16.c:20 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/mt312.c:832 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/mt352.c:589 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/nxt200x.c:1212 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/nxt6000.c:617 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/or51132.c:600 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/or51211.c:547 | debug |
| emulated_formats | 模块参数 | rtl2832_sdr_emulated_fmt, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/rtl2832_sdr.c:27 | emulated_formats |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/s5h1409.c:47 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/s5h1411.c:929 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/s5h1420.c:57 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/s5h1432.c:385 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/s921.c:24 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/si21xx.c:942 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/sp887x.c:621 | debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stb0899_drv.c:28 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stb6000.c:237 | debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stb6100.c:20 | verbose |
| debug_legacy_dish_switch | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv0288.c:595 | debug_legacy_dish_switch |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv0288.c:599 | debug |
| debug_legacy_dish_switch | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv0299.c:745 | debug_legacy_dish_switch |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv0299.c:748 | debug |
| debug | 模块参数 | stvdebug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv0367.c:29 | debug |
| i2c_debug | 模块参数 | i2cdebug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv0367.c:32 | i2c_debug |
| debug | 模块参数 | stvdebug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv0900_core.c:24 | debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv090x.c:30 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv6110.c:432 | debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/stv6110x.c:27 | verbose |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/tda10021.c:519 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/tda10048.c:1179 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/tda1004x.c:1374 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/tda10086.c:760 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/tda8083.c:477 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/tda826x.c:169 | debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/ves1820.c:430 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/ves1x93.c:537 | debug |
| gain | 模块参数 | zd1301_demod_gain, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/zd1301_demod.c:11 | gain |
| debug | 模块参数 | zl10036_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/zl10036.c:501 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/zl10039.c:300 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/zl10353.c:658 | debug |
| debug_regs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/dvb-frontends/zl10353.c:661 | debug_regs |
| debug | 模块参数 | avc_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/firewire/firedtv-avc.c:116 | debug |
| fake_ca_system_ids | 模块参数 | int, &num_fake_ca_system_ids, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/firewire/firedtv-avc.c:139 | fake_ca_system_ids |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/adv7170.c:33 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/adv7175.c:32 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/adv7343.c:42 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/adv7393.c:44 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/adv7511-v4l2.c:31 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/adv7604.c:41 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/adv7842.c:37 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/bt819.c:34 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/bt856.c:32 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/bt866.c:33 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/cs5345.c:22 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/cs53l32a.c:26 | debug |
| enable_hdpvr | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/ir-kbd-i2c.c:57 | enable_hdpvr |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/ks0127.c:192 | debug |
| opmode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/msp3400-driver.c:69 | opmode |
| once | 模块参数 | msp_once, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/msp3400-driver.c:72 | once |
| debug | 模块参数 | msp_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/msp3400-driver.c:73 | debug |
| stereo_threshold | 模块参数 | msp_stereo_thresh, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/msp3400-driver.c:74 | stereo_threshold |
| standard | 模块参数 | msp_standard, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/msp3400-driver.c:75 | standard |
| amsound | 模块参数 | msp_amsound, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/msp3400-driver.c:76 | amsound |
| dolby | 模块参数 | msp_dolby, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/msp3400-driver.c:77 | dolby |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/mt9v011.c:22 | debug |
| virtual_channel | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/ov5640.c:342 | virtual_channel |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/ov7670.c:33 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/ov9650.c:34 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/s5k5baf.c:32 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa6588.c:33 | debug |
| xtal | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa6588.c:35 | xtal |
| mmbs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa6588.c:37 | mmbs |
| plvl | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa6588.c:39 | plvl |
| bufblocks | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa6588.c:41 | bufblocks |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa7110.c:33 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa7115.c:48 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa7127.c:52 | debug |
| test_image | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa7127.c:53 | test_image |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa717x.c:35 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/saa7185.c:28 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/sony-btf-mpx.c:20 | debug |
| force_mpx_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/sony-btf-mpx.c:34 | force_mpx_mode |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tc358743.c:40 | debug |
| packet_type | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tc358743.c:44 | packet_type |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tda1997x.c:39 | debug |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tda7432.c:52 | debug |
| loudness | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tda7432.c:54 | loudness |
| maxvol | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tda7432.c:56 | maxvol |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tda9840.c:28 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tea6415c.c:31 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tea6420.c:31 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/ths8200.c:32 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:47 | debug |
| tda9874a_SIF | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:881 | tda9874a_SIF |
| tda9874a_AMSEL | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:882 | tda9874a_AMSEL |
| tda9874a_STD | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:883 | tda9874a_STD |
| tda8425 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1507 | tda8425 |
| tda9840 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1508 | tda9840 |
| tda9850 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1509 | tda9850 |
| tda9855 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1510 | tda9855 |
| tda9873 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1511 | tda9873 |
| tda9874a | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1512 | tda9874a |
| tda9875 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1513 | tda9875 |
| tea6300 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1514 | tea6300 |
| tea6320 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1515 | tea6320 |
| tea6420 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1516 | tea6420 |
| pic16c54 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1517 | pic16c54 |
| ta8874z | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvaudio.c:1518 | ta8874z |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvp514x.c:47 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvp5150.c:53 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/tvp7002.c:56 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/upd64031a.c:33 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/upd64083.c:23 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/vpx3220.c:24 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/wm8739.c:27 | debug |
| debug | 模块参数 | cx25840_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/cx25840/cx25840-core.c:69 | debug |
| firmware | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/cx25840/cx25840-firmware.c:28 | firmware |
| ir_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/cx25840/cx25840-ir.c:19 | ir_debug |
| debug | 模块参数 | s5c73m3_dbg, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/s5c73m3/s5c73m3-core.c:34 | debug |
| boot_from_rom | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/s5c73m3/s5c73m3-core.c:37 | boot_from_rom |
| update_fw | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/i2c/s5c73m3/s5c73m3-core.c:40 | update_fw |
| enable_pid_filtering | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/b2c2/flexcop-pci.c:12 | enable_pid_filtering |
| irq_chk_intv | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/b2c2/flexcop-pci.c:17 | irq_chk_intv |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/b2c2/flexcop-pci.c:36 | debug |
| verbose | 模块参数 | bt878_verbose, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bt878.c:39 | verbose |
| debug | 模块参数 | bt878_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bt878.c:42 | debug |
| btcx_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/btcx-risc.c:26 | btcx_debug |
| triton1 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:99 | triton1 |
| vsfx | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:100 | vsfx |
| latency | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:101 | latency |
| gpiomask | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:102 | gpiomask |
| audioall | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:103 | audioall |
| autoload | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:104 | autoload |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:106 | card |
| pll | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:107 | pll |
| tuner | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:108 | tuner |
| svhs | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:109 | svhs |
| remote | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:110 | remote |
| audiodev | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:111 | audiodev |
| audiomux | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-cards.c:112 | audiomux |
| bttv_verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:98 | bttv_verbose |
| bttv_gpio | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:99 | bttv_gpio |
| bttv_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:100 | bttv_debug |
| irq_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:101 | irq_debug |
| debug_latency | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:102 | debug_latency |
| disable_ir | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:103 | disable_ir |
| fdsr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:105 | fdsr |
| gbuffers | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:106 | gbuffers |
| gbufsize | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:107 | gbufsize |
| reset_crop | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:108 | reset_crop |
| v4l2 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:110 | v4l2 |
| bigendian | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:111 | bigendian |
| irq_iswitch | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:112 | irq_iswitch |
| combfilter | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:113 | combfilter |
| lumafilter | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:114 | lumafilter |
| automute | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:115 | automute |
| chroma_agc | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:116 | chroma_agc |
| agc_crush | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:117 | agc_crush |
| whitecrush_upper | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:118 | whitecrush_upper |
| whitecrush_lower | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:119 | whitecrush_lower |
| vcr_hack | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:120 | vcr_hack |
| uv_ratio | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:121 | uv_ratio |
| full_luma_range | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:122 | full_luma_range |
| coring | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:123 | coring |
| radio | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:125 | radio |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:126 | video_nr |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:127 | radio_nr |
| vbi_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-driver.c:128 | vbi_nr |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-i2c.c:32 | i2c_debug |
| i2c_hw | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-i2c.c:34 | i2c_hw |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-i2c.c:36 | i2c_scan |
| i2c_udelay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-i2c.c:40 | i2c_udelay |
| ir_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-input.c:22 | ir_debug |
| ir_rc5_remote_gap | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-input.c:25 | ir_rc5_remote_gap |
| vbibufs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-vbi.c:40 | vbibufs |
| vbi_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/bttv-vbi.c:41 | vbi_debug |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/dst.c:24 | verbose |
| dst_addons | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/dst.c:28 | dst_addons |
| dst_algo | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/dst.c:32 | dst_algo |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/dst_ca.c:45 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/bt8xx/dvb-bt8xx.c:28 | debug |
| pcm_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cobalt/cobalt-alsa-pcm.c:24 | pcm_debug |
| debug | 模块参数 | cobalt_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cobalt/cobalt-driver.c:39 | debug |
| ignore_err | 模块参数 | cobalt_ignore_err, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cobalt/cobalt-driver.c:43 | ignore_err |
| debug | 模块参数 | cx18_alsa_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-alsa-main.c:36 | debug |
| pcm_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-alsa-pcm.c:28 | pcm_debug |
| tuner | 模块参数 | int, &tuner_c, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:98 | tuner |
| radio | 模块参数 | int, &radio_c, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:99 | radio |
| cardtype | 模块参数 | int, &cardtype_c, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:100 | cardtype |
| debug | 模块参数 | cx18_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:104 | debug |
| mmio_ndelay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:105 | mmio_ndelay |
| retry_mmio | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:106 | retry_mmio |
| cx18_pci_latency | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:107 | cx18_pci_latency |
| cx18_first_minor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:108 | cx18_first_minor |
| enc_ts_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:110 | enc_ts_buffers |
| enc_mpg_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:111 | enc_mpg_buffers |
| enc_idx_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:112 | enc_idx_buffers |
| enc_yuv_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:113 | enc_yuv_buffers |
| enc_vbi_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:114 | enc_vbi_buffers |
| enc_pcm_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:115 | enc_pcm_buffers |
| enc_ts_bufsize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:117 | enc_ts_bufsize |
| enc_mpg_bufsize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:118 | enc_mpg_bufsize |
| enc_idx_bufsize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:119 | enc_idx_bufsize |
| enc_yuv_bufsize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:120 | enc_yuv_bufsize |
| enc_pcm_bufsize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:121 | enc_pcm_bufsize |
| enc_ts_bufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:123 | enc_ts_bufs |
| enc_mpg_bufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:124 | enc_mpg_bufs |
| enc_idx_bufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:125 | enc_idx_bufs |
| enc_yuv_bufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:126 | enc_yuv_bufs |
| enc_vbi_bufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:127 | enc_vbi_bufs |
| enc_pcm_bufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx18/cx18-driver.c:128 | enc_pcm_bufs |
| ci_dbg | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/altera-ci.c:69 | ci_dbg |
| pid_dbg | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/altera-ci.c:73 | pid_dbg |
| ci_dbg | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cimax2.c:51 | ci_dbg |
| ci_irq_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cimax2.c:55 | ci_irq_enable |
| mpegbufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-417.c:33 | mpegbufs |
| mpeglines | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-417.c:36 | mpeglines |
| mpeglinesize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-417.c:39 | mpeglinesize |
| v4l_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-417.c:44 | v4l_debug |
| disable_analog_audio | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-alsa.c:45 | disable_analog_audio |
| audio_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-alsa.c:49 | audio_debug |
| netup_card_rev | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-cards.c:27 | netup_card_rev |
| enable_885_ir | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-cards.c:31 | enable_885_ir |
| dma_reset_workaround | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-core.c:44 | dma_reset_workaround |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-core.c:48 | debug |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-core.c:52 | card |
| alt_tuner | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-dvb.c:81 | alt_tuner |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-i2c.c:18 | i2c_debug |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-i2c.c:22 | i2c_scan |
| vbibufs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-vbi.c:16 | vbibufs |
| vbi_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-vbi.c:20 | vbi_debug |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-video.c:40 | video_nr |
| vbi_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-video.c:41 | vbi_nr |
| video_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-video.c:47 | video_debug |
| irq_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-video.c:51 | irq_debug |
| vid_limit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23885-video.c:55 | vid_limit |
| ir_888_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx23885/cx23888-ir.c:20 | ir_888_debug |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-alsa.c:94 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-alsa.c:97 | index |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-alsa.c:109 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-core.c:23 | debug |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-core.c:27 | card |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-i2c.c:17 | i2c_debug |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-i2c.c:21 | i2c_scan |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-video.c:22 | video_nr |
| video_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-video.c:27 | video_debug |
| irq_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx25821/cx25821-video.c:31 | irq_debug |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-alsa.c:85 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-alsa.c:88 | index |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-alsa.c:102 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-blackbird.c:35 | debug |
| tuner | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-cards.c:23 | tuner |
| radio | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-cards.c:24 | radio |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-cards.c:25 | card |
| latency | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-cards.c:32 | latency |
| disable_ir | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-cards.c:36 | disable_ir |
| core_debug | 模块参数 | cx88_core_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-core.c:39 | core_debug |
| nicam | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-core.c:43 | nicam |
| nocomb | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-core.c:47 | nocomb |
| dsp_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-dsp.c:61 | dsp_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-dvb.c:58 | debug |
| dvb_buf_tscnt | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-dvb.c:62 | dvb_buf_tscnt |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-i2c.c:24 | i2c_debug |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-i2c.c:28 | i2c_scan |
| i2c_udelay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-i2c.c:32 | i2c_udelay |
| ir_samplerate | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-input.c:49 | ir_samplerate |
| ir_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-input.c:53 | ir_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-mpeg.c:32 | debug |
| audio_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-tvaudio.c:42 | audio_debug |
| always_analog | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-tvaudio.c:46 | always_analog |
| radio_deemphasis | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-tvaudio.c:50 | radio_deemphasis |
| vbi_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-vbi.c:12 | vbi_debug |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-video.c:45 | video_nr |
| vbi_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-video.c:46 | vbi_nr |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-video.c:47 | radio_nr |
| video_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-video.c:54 | video_debug |
| irq_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/cx88/cx88-video.c:58 | irq_debug |
| adapter_alloc | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:55 | adapter_alloc |
| ci_bitrate | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:60 | ci_bitrate |
| ts_loop | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:64 | ts_loop |
| xo2_speed | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:68 | xo2_speed |
| alt_dma | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:76 | alt_dma |
| no_init | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:80 | no_init |
| stv0910_single | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:84 | stv0910_single |
| dma_buf_num | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:88 | dma_buf_num |
| dma_buf_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:92 | dma_buf_size |
| dummy_tuner | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-core.c:97 | dummy_tuner |
| msi | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-main.c:41 | msi |
| fmode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-max.c:36 | fmode |
| fmode_sat | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-max.c:40 | fmode_sat |
| old_quattro | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ddbridge/ddbridge-max.c:44 | old_quattro |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/dm1105/dm1105.c:183 | card |
| ir_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/dm1105/dm1105.c:187 | ir_debug |
| debug | 模块参数 | ivtv_alsa_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-alsa-main.c:29 | debug |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-alsa-main.c:35 | index |
| pcm_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-alsa-pcm.c:24 | pcm_debug |
| tuner | 模块参数 | int, &tuner_c, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:131 | tuner |
| radio | 模块参数 | int, &radio_c, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:132 | radio |
| cardtype | 模块参数 | int, &cardtype_c, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:133 | cardtype |
| debug | 模块参数 | ivtv_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:137 | debug |
| fw_debug | 模块参数 | ivtv_fw_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:139 | fw_debug |
| ivtv_pci_latency | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:141 | ivtv_pci_latency |
| ivtv_yuv_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:142 | ivtv_yuv_mode |
| ivtv_yuv_threshold | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:143 | ivtv_yuv_threshold |
| ivtv_first_minor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:144 | ivtv_first_minor |
| enc_mpg_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:146 | enc_mpg_buffers |
| enc_yuv_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:147 | enc_yuv_buffers |
| enc_vbi_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:148 | enc_vbi_buffers |
| enc_pcm_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:149 | enc_pcm_buffers |
| dec_mpg_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:150 | dec_mpg_buffers |
| dec_yuv_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:151 | dec_yuv_buffers |
| dec_vbi_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:152 | dec_vbi_buffers |
| tunertype | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:154 | tunertype |
| newi2c | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:155 | newi2c |
| i2c_clock_period | 模块参数 | int, &i2c_clock_period_c, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtv-driver.c:156 | i2c_clock_period |
| ivtvfb_card_id | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:54 | ivtvfb_card_id |
| debug | 模块参数 | ivtvfb_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:55 | debug |
| force_pat | 模块参数 | ivtvfb_force_pat, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:56 | force_pat |
| osd_laced | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:57 | osd_laced |
| osd_depth | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:58 | osd_depth |
| osd_upper | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:59 | osd_upper |
| osd_left | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:60 | osd_left |
| osd_yres | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:61 | osd_yres |
| osd_xres | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ivtv/ivtvfb.c:62 | osd_xres |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/mantis/hopper_cards.c:34 | verbose |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/mantis/mantis_cards.c:43 | verbose |
| spi_enable | 模块参数 | int, S_IRUSR \| S_IWUSR \| S_IRGRP \| S_IROTH | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/netup_unidvb/netup_unidvb_core.c:32 | spi_enable |
| one_adapter | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ngene/ngene-core.c:28 | one_adapter |
| shutdown_workaround | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ngene/ngene-core.c:32 | shutdown_workaround |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ngene/ngene-core.c:36 | debug |
| ci_tsfix | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ngene/ngene-dvb.c:29 | ci_tsfix |
| nr_tables | 模块参数 | pt1_nr_tables, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/pt1/pt1.c:299 | nr_tables |
| one_adapter | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/pt3/pt3.c:27 | one_adapter |
| num_bufs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/pt3/pt3.c:31 | num_bufs |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-alsa.c:38 | index |
| enable | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-alsa.c:39 | enable |
| irq_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:35 | irq_debug |
| core_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:39 | core_debug |
| gpio_tracking | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:43 | gpio_tracking |
| alsa | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:47 | alsa |
| latency | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:51 | latency |
| saa7134_userptr | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:55 | saa7134_userptr |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:65 | video_nr |
| vbi_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:66 | vbi_nr |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:67 | radio_nr |
| tuner | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:68 | tuner |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-core.c:69 | card |
| antenna_pwr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-dvb.c:60 | antenna_pwr |
| use_frontend | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-dvb.c:64 | use_frontend |
| empress_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-empress.c:27 | empress_nr |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-i2c.c:24 | i2c_debug |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-i2c.c:28 | i2c_scan |
| disable_ir | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-input.c:19 | disable_ir |
| ir_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-input.c:23 | ir_debug |
| pinnacle_remote | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-input.c:27 | pinnacle_remote |
| ts_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-ts.c:22 | ts_debug |
| tsbufs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-ts.c:177 | tsbufs |
| ts_nr_packets | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-ts.c:181 | ts_nr_packets |
| audio_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-tvaudio.c:25 | audio_debug |
| audio_ddep | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-tvaudio.c:29 | audio_ddep |
| audio_clock_override | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-tvaudio.c:33 | audio_clock_override |
| audio_clock_tweak | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-tvaudio.c:36 | audio_clock_tweak |
| vbi_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-vbi.c:21 | vbi_debug |
| vbibufs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-vbi.c:25 | vbibufs |
| video_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-video.c:32 | video_debug |
| gbuffers | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-video.c:34 | gbuffers |
| noninterlaced | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7134/saa7134-video.c:36 | noninterlaced |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7146/hexium_gemini.c:21 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7146/hexium_orion.c:21 | debug |
| freq | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7146/mxb.c:44 | freq |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7146/mxb.c:48 | debug |
| debug | 模块参数 | saa_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:36 | debug |
| fw_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:40 | fw_debug |
| encoder_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:44 | encoder_buffers |
| vbi_buffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:48 | vbi_buffers |
| waitsecs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:52 | waitsecs |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:56 | card |
| print_histogram | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:60 | print_histogram |
| crc_checking | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:64 | crc_checking |
| guard_checking | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:68 | guard_checking |
| enable_msi | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/saa7164/saa7164-core.c:73 | enable_msi |
| video_nr | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/solo6x10/solo6x10-core.c:31 | video_nr |
| full_eeprom | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/solo6x10/solo6x10-core.c:35 | full_eeprom |
| multi_p2m | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/solo6x10/solo6x10-p2m.c:19 | multi_p2m |
| desc_mode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/solo6x10/solo6x10-p2m.c:24 | desc_mode |
| rc5_device | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ttpci/budget-ci.c:74 | rc5_device |
| ir_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ttpci/budget-ci.c:78 | ir_debug |
| debug | 模块参数 | budget_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ttpci/budget-core.c:39 | debug |
| bufsize | 模块参数 | dma_buffer_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ttpci/budget-core.c:40 | bufsize |
| diseqc_method | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/ttpci/budget.c:41 | diseqc_method |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/tw5864/tw5864-core.c:66 | video_nr |
| latency | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/tw68/tw68-core.c:44 | latency |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/tw68/tw68-core.c:48 | video_nr |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/tw68/tw68-core.c:52 | card |
| dma_interval | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/tw686x/tw686x-core.c:54 | dma_interval |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zoran_card.c:39 | card |
| default_input | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zoran_card.c:45 | default_input |
| default_mux | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zoran_card.c:50 | default_mux |
| default_norm | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zoran_card.c:55 | default_norm |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zoran_card.c:60 | video_nr |
| pass_through | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zoran_card.c:66 | pass_through |
| lml33dpath | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zoran_device.c:50 | lml33dpath |
| low_bitrate | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/pci/zoran/zr36060.c:32 | low_bitrate |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/m2m-deinterlace.c:28 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/allegro-dvt/allegro-core.c:114 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/amphion/vpu_drv.c:30 | debug |
| low_latency | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/amphion/vpu_malone.c:30 | low_latency |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/aspeed/aspeed-video.c:2375 | debug |
| coda_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/chips-media/coda/coda-common.c:65 | coda_debug |
| disable_tiling | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/chips-media/coda/coda-common.c:69 | disable_tiling |
| disable_vdoa | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/chips-media/coda/coda-common.c:73 | disable_vdoa |
| enable_bwb | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/chips-media/coda/coda-common.c:77 | enable_bwb |
| vpu_poll_interval | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/chips-media/wave5/wave5-vpu.c:33 | vpu_poll_interval |
| debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/imagination/e5010-jpeg-enc.c:132 | debug |
| alloc_bufs_at_read | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/marvell/mcam-core.c:53 | alloc_bufs_at_read |
| n_dma_bufs | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/marvell/mcam-core.c:58 | n_dma_bufs |
| dma_buf_size | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/marvell/mcam-core.c:63 | dma_buf_size |
| flip | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/marvell/mcam-core.c:72 | flip |
| buffer_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/marvell/mcam-core.c:77 | buffer_mode |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/mediatek/jpeg/mtk_jpeg_core.c:115 | debug |
| mtk_mdp_dbg_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/mediatek/mdp/mtk_mdp_core.c:29 | mtk_mdp_dbg_level |
| debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/nxp/imx-pxp.c:38 | debug |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/nxp/mx2_emmaprp.c:36 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/nxp/imx-jpeg/mxc-jpeg.c:586 | debug |
| hw_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/nxp/imx-jpeg/mxc-jpeg.c:590 | hw_timeout |
| track_csi2_errors | 模块参数 | csi2_track_errors, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/raspberrypi/rp1-cfe/csi2.c:22 | track_csi2_errors |
| debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/renesas/rcar_fdp1.c:35 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/rockchip/rga/rga.c:32 | debug |
| debug_isp | 模块参数 | fimc_isp_debug, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/samsung/exynos4-is/fimc-isp.c:32 | debug_isp |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/samsung/exynos4-is/fimc-lite.c:39 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/samsung/exynos4-is/mipi-csis.c:36 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/samsung/s3c-camif/camif-capture.c:41 | debug |
| debug | 模块参数 | mfc_debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/samsung/s5p-mfc/s5p_mfc.c:39 | debug |
| mem | 模块参数 | mfc_mem_size, charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/samsung/s5p-mfc/s5p_mfc.c:43 | mem |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/synopsys/hdmirx/snps_hdmirx.c:54 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/am437x/am437x-vpfe.c:37 | debug |
| video_nr | 模块参数 | cal_video_nr, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/cal/cal.c:39 | video_nr |
| debug | 模块参数 | cal_debug, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/cal/cal.c:43 | debug |
| mc_api | 模块参数 | cal_mc_api, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/cal/cal.c:53 | mc_api |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/davinci/vpif_capture.c:36 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/davinci/vpif_display.c:40 | debug |
| vid1_static_vrfb_alloc | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/omap/omap_vout.c:72 | vid1_static_vrfb_alloc |
| vid2_static_vrfb_alloc | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/omap/omap_vout.c:76 | vid2_static_vrfb_alloc |
| debug | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/omap/omap_vout.c:80 | debug |
| autoidle | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/ti/omap3isp/isp.c:79 | autoidle |
| debug | 模块参数 | hantro_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/verisilicon/hantro_drv.c:34 | debug |
| hevc_use_compression | 模块参数 | hevc_use_compression, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/verisilicon/hantro_hevc.c:29 | hevc_use_compression |
| flip_image | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/via/via-camera.c:45 | flip_image |
| override_serial | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/platform/via/via-camera.c:50 | override_serial |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/dsbr100.c:62 | radio_nr |
| io | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-aimslab.c:58 | io |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-aimslab.c:60 | radio_nr |
| io | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-aztech.c:48 | io |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-aztech.c:50 | radio_nr |
| io | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-cadet.c:57 | io |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-cadet.c:59 | radio_nr |
| probe | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-gemtek.c:67 | probe |
| hardmute | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-gemtek.c:70 | hardmute |
| io | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-gemtek.c:73 | io |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-gemtek.c:76 | radio_nr |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-ma901.c:67 | radio_nr |
| radio_nr | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-maxiradio.c:59 | radio_nr |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-miropcm20.c:59 | radio_nr |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-mr800.c:111 | radio_nr |
| io | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-rtrack2.c:43 | io |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-rtrack2.c:45 | radio_nr |
| io | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-sf16fmi.c:43 | io |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-sf16fmi.c:45 | radio_nr |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-sf16fmr2.c:28 | radio_nr |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-shark2.c:44 | debug |
| use_xtal | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-tea5764.c:526 | use_xtal |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-tea5764.c:528 | radio_nr |
| radio_nr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-terratec.c:46 | radio_nr |
| io | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-trust.c:46 | io |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-trust.c:48 | radio_nr |
| io | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-typhoon.c:64 | io |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-typhoon.c:66 | radio_nr |
| mutefreq | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-typhoon.c:68 | mutefreq |
| io | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-zoltrix.c:69 | io |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/radio-zoltrix.c:71 | radio_nr |
| space | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-common.c:113 | space |
| de | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-common.c:120 | de |
| tune_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-common.c:125 | tune_timeout |
| seek_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-common.c:130 | seek_timeout |
| radio_nr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-i2c.c:44 | radio_nr |
| rds_buf | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-i2c.c:49 | rds_buf |
| max_rds_errors | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-i2c.c:58 | max_rds_errors |
| radio_nr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-usb.c:56 | radio_nr |
| usb_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-usb.c:61 | usb_timeout |
| rds_buf | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-usb.c:66 | rds_buf |
| max_rds_errors | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si470x/radio-si470x-usb.c:75 | max_rds_errors |
| radio_nr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si4713/radio-platform-si4713.c:28 | radio_nr |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/radio/si4713/si4713.c:27 | debug |
| channel_mask | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ati_remote.c:117 | channel_mask |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ati_remote.c:121 | debug |
| repeat_filter | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ati_remote.c:125 | repeat_filter |
| repeat_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ati_remote.c:129 | repeat_delay |
| mouse | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ati_remote.c:133 | mouse |
| sample_period | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ene_ir.c:1179 | sample_period |
| learning_mode_force | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ene_ir.c:1182 | learning_mode_force |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ene_ir.c:1185 | debug |
| txsim | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ene_ir.c:1188 | txsim |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/fintek-cir.c:660 | debug |
| debug | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/imon.c:463 | debug |
| display_type | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/imon.c:468 | display_type |
| pad_stabilize | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/imon.c:472 | pad_stabilize |
| nomouse | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/imon.c:480 | nomouse |
| pad_thresh | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/imon.c:485 | pad_thresh |
| sample_period | 模块参数 | long, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ite-cir.c:38 | sample_period |
| model_number | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/ite-cir.c:43 | model_number |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/nuvoton-cir.c:1111 | debug |
| length_fuzz | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/redrat3.c:126 | length_fuzz |
| minimum_pause | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/redrat3.c:137 | minimum_pause |
| periods_measure_carrier | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/redrat3.c:148 | periods_measure_carrier |
| type | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/serial_ir.c:812 | type |
| sense | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/serial_ir.c:836 | sense |
| txsense | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/serial_ir.c:840 | txsense |
| softcarrier | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/serial_ir.c:844 | softcarrier |
| invert | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/winbond-cir.c:215 | invert |
| txandrx | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/rc/winbond-cir.c:219 | txandrx |
| debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vim2m.c:38 | debug |
| default_transtime | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vim2m.c:43 | default_transtime |
| multiplanar | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vim2m.c:47 | multiplanar |
| multiplanar | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vicodec/vicodec-core.c:33 | multiplanar |
| debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vicodec/vicodec-core.c:38 | debug |
| drop_tslock_prob_on_low_snr | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:48 | drop_tslock_prob_on_low_snr |
| recover_tslock_prob_on_good_snr | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:53 | recover_tslock_prob_on_good_snr |
| mock_power_up_delay_msec | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:58 | mock_power_up_delay_msec |
| mock_tune_delay_msec | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:62 | mock_tune_delay_msec |
| vidtv_valid_dvb_t_freqs | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:69 | vidtv_valid_dvb_t_freqs |
| vidtv_valid_dvb_c_freqs | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:77 | vidtv_valid_dvb_c_freqs |
| vidtv_valid_dvb_s_freqs | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:84 | vidtv_valid_dvb_s_freqs |
| max_frequency_shift_hz | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:89 | max_frequency_shift_hz |
| si_period_msec | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:99 | si_period_msec |
| pcr_period_msec | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:103 | pcr_period_msec |
| mux_rate_kbytes_sec | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:108 | mux_rate_kbytes_sec |
| pcr_pid | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:112 | pcr_pid |
| mux_buf_sz_pkts | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vidtv/vidtv_bridge.c:116 | mux_buf_sz_pkts |
| allocator | 模块参数 | vimc_allocator, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vimc/vimc-core.c:20 | allocator |
| visl_debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:55 | visl_debug |
| visl_transtime_ms | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:59 | visl_transtime_ms |
| visl_dprintk_frame_start | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:67 | visl_dprintk_frame_start |
| visl_dprintk_nframes | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:72 | visl_dprintk_nframes |
| keep_bitstream_buffers | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:77 | keep_bitstream_buffers |
| bitstream_trace_frame_start | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:82 | bitstream_trace_frame_start |
| bitstream_trace_nframes | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:87 | bitstream_trace_nframes |
| tpg_verbose | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/visl/visl-core.c:92 | tpg_verbose |
| n_devs | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:53 | n_devs |
| vid_cap_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:57 | vid_cap_nr |
| vid_out_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:61 | vid_out_nr |
| vbi_cap_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:65 | vbi_cap_nr |
| vbi_out_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:69 | vbi_out_nr |
| sdr_cap_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:73 | sdr_cap_nr |
| radio_rx_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:77 | radio_rx_nr |
| radio_tx_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:81 | radio_tx_nr |
| meta_cap_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:85 | meta_cap_nr |
| meta_out_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:89 | meta_out_nr |
| touch_cap_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:93 | touch_cap_nr |
| ccs_cap_mode | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:97 | ccs_cap_mode |
| ccs_out_mode | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:103 | ccs_out_mode |
| multiplanar | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:109 | multiplanar |
| node_types | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:119 | node_types |
| num_inputs | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:137 | num_inputs |
| input_types | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:142 | input_types |
| num_outputs | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:149 | num_outputs |
| output_types | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:154 | output_types |
| vivid_debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:160 | vivid_debug |
| no_error_inj | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:164 | no_error_inj |
| allocators | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:168 | allocators |
| cache_hints | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:176 | cache_hints |
| supports_requests | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/test-drivers/vivid/vivid-core.c:184 | supports_requests |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/max2165.c:29 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt2060.c:22 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt2063.c:23 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt20xx.c:16 | debug |
| optimize_vco | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt20xx.c:22 | optimize_vco |
| tv_antenna | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt20xx.c:25 | tv_antenna |
| radio_antenna | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt20xx.c:28 | radio_antenna |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt2131.c:20 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mt2266.c:42 | debug |
| debug | 模块参数 | mxl5007t_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/mxl5007t.c:18 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/r820t.c:45 | debug |
| no_imr_cal | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/r820t.c:49 | no_imr_cal |
| tuner_lock_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/si2157.c:13 | tuner_lock_debug |
| debug | 模块参数 | tda18271_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda18271-fe.c:16 | debug |
| cal | 模块参数 | tda18271_cal_on_startup, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda18271-fe.c:20 | cal |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda827x.c:17 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda8290.c:21 | debug |
| deemphasis_50 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda8290.c:25 | deemphasis_50 |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda9887.c:25 | debug |
| port1 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda9887.c:438 | port1 |
| port2 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda9887.c:439 | port2 |
| qss | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda9887.c:440 | qss |
| adjust | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tda9887.c:441 | adjust |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tea5761.c:16 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tea5767.c:20 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tuner-simple.c:18 | debug |
| offset | 模块参数 | int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tuner-simple.c:25 | offset |
| atv_input | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tuner-simple.c:32 | atv_input |
| dtv_input | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/tuner-simple.c:33 | dtv_input |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/xc2028.c:45 | debug |
| no_poweroff | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/xc2028.c:49 | no_poweroff |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/xc4000.c:28 | debug |
| no_poweroff | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/xc4000.c:32 | no_poweroff |
| audio_std | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/xc4000.c:36 | audio_std |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/xc5000.c:24 | debug |
| no_poweroff | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/tuners/xc5000.c:28 | no_poweroff |
| dual_tuner | 模块参数 | dual_tuner, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/as102/as102_drv.c:24 | dual_tuner |
| fw_upload | 模块参数 | fw_upload, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/as102/as102_drv.c:28 | fw_upload |
| pid_filtering | 模块参数 | pid_filtering, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/as102/as102_drv.c:32 | pid_filtering |
| ts_auto_disable | 模块参数 | ts_auto_disable, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/as102/as102_drv.c:36 | ts_auto_disable |
| elna_enable | 模块参数 | elna_enable, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/as102/as102_drv.c:40 | elna_enable |
| debug | 模块参数 | au0828_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/au0828/au0828-core.c:28 | debug |
| disable_usb_speed_check | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/au0828/au0828-core.c:33 | disable_usb_speed_check |
| preallocate_big_buffers | 模块参数 | preallocate_big_buffers, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/au0828/au0828-dvb.c:23 | preallocate_big_buffers |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/au0828/au0828-i2c.c:20 | i2c_scan |
| disable_ir | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/au0828/au0828-input.c:20 | disable_ir |
| isoc_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/au0828/au0828-video.c:37 | isoc_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/b2c2/flexcop-usb.c:36 | debug |
| mpeglines | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-417.c:64 | mpeglines |
| mpeglinesize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-417.c:68 | mpeglinesize |
| v4l_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-417.c:73 | v4l_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-audio.c:26 | debug |
| tuner | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-cards.c:28 | tuner |
| transfer_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-cards.c:32 | transfer_mode |
| disable_ir | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-cards.c:36 | disable_ir |
| core_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-core.c:25 | core_debug |
| reg_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-core.c:34 | reg_debug |
| alt | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-core.c:38 | alt |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-dvb.c:40 | debug |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-i2c.c:23 | i2c_scan |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-i2c.c:27 | i2c_debug |
| pcb_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-pcb-cfg.c:14 | pcb_debug |
| isoc_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-video.c:45 | isoc_debug |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-video.c:66 | card |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-video.c:67 | video_nr |
| vbi_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-video.c:68 | vbi_nr |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-video.c:69 | radio_nr |
| video_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/cx231xx/cx231xx-video.c:77 | video_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/a800.c:16 | debug |
| debug | 模块参数 | dvb_usb_af9005_remote_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/af9005-remote.c:16 | debug |
| debug | 模块参数 | dvb_usb_af9005_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/af9005.c:15 | debug |
| led | 模块参数 | dvb_usb_af9005_led, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/af9005.c:21 | led |
| dump_eeprom | 模块参数 | dvb_usb_af9005_dump_eeprom, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/af9005.c:26 | dump_eeprom |
| debug | 模块参数 | dvb_usb_az6027_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/az6027.c:20 | debug |
| debug | 模块参数 | dvb_usb_cinergyt2_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/cinergyT2-core.c:22 | debug |
| debug | 模块参数 | dvb_usb_cxusb_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/cxusb.c:51 | debug |
| debug | 模块参数 | dvb_usb_dib0700_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dib0700_core.c:10 | debug |
| nb_packet_buffer_size | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dib0700_core.c:14 | nb_packet_buffer_size |
| force_lna_activation | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dib0700_devices.c:28 | force_lna_activation |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dibusb-common.c:15 | debug |
| debug | 模块参数 | dvb_usb_digitv_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/digitv.c:18 | debug |
| debug | 模块参数 | dvb_usb_dtt200u_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dtt200u.c:15 | debug |
| debug | 模块参数 | dvb_usb_dtv5100_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dtv5100.c:17 | debug |
| debug | 模块参数 | dvb_usb_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dvb-usb-init.c:15 | debug |
| disable_rc_polling | 模块参数 | dvb_usb_disable_rc_polling, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dvb-usb-init.c:19 | disable_rc_polling |
| force_pid_filter_usage | 模块参数 | dvb_usb_force_pid_filter_usage, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dvb-usb-init.c:23 | force_pid_filter_usage |
| debug | 模块参数 | dvb_usb_dw2102_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dw2102.c:77 | debug |
| demod | 模块参数 | demod_probe, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/dw2102.c:83 | demod |
| debug | 模块参数 | dvb_usb_gp8psk_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/gp8psk.c:20 | debug |
| debug | 模块参数 | dvb_usb_m920x_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/m920x.c:24 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/nova-t-usb2.c:12 | debug |
| debug | 模块参数 | dvb_usb_opera1_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/opera1.c:37 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/pctv452e.c:32 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/technisat-usb2.c:39 | debug |
| disable_led_control | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/technisat-usb2.c:47 | disable_led_control |
| debug | 模块参数 | dvb_usb_ttusb2_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/ttusb2.c:39 | debug |
| debug_ci | 模块参数 | dvb_usb_ttusb2_debug_ci, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/ttusb2.c:42 | debug_ci |
| debug | 模块参数 | dvb_usb_vp702x_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/vp702x.c:19 | debug |
| debug | 模块参数 | dvb_usb_vp7045_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb/vp7045.c:16 | debug |
| remote | 模块参数 | dvb_usb_af9015_remote, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/af9015.c:13 | remote |
| xfer_debug | 模块参数 | az6007_xfer_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/az6007.c:25 | xfer_debug |
| disable_rc | 模块参数 | dvb_usb_dvbsky_disable_rc, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/dvbsky.c:19 | disable_rc |
| disable_rc_polling | 模块参数 | dvb_usbv2_disable_rc_polling, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/dvb_usb_core.c:13 | disable_rc_polling |
| force_pid_filter_usage | 模块参数 | dvb_usb_force_pid_filter_usage, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/dvb_usb_core.c:17 | force_pid_filter_usage |
| debug | 模块参数 | dvb_usb_lme2510_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/lmedm04.c:91 | debug |
| firmware | 模块参数 | dvb_usb_lme2510_firmware, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/lmedm04.c:95 | firmware |
| pid | 模块参数 | pid_filter, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/lmedm04.c:99 | pid |
| debug | 模块参数 | mxl111sf_demod_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/mxl111sf-demod.c:13 | debug |
| debug | 模块参数 | mxl111sf_tuner_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/mxl111sf-tuner.c:14 | debug |
| debug | 模块参数 | dvb_usb_mxl111sf_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/mxl111sf.c:25 | debug |
| isoc | 模块参数 | dvb_usb_mxl111sf_isoc, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/mxl111sf.c:29 | isoc |
| spi | 模块参数 | dvb_usb_mxl111sf_spi, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/mxl111sf.c:33 | spi |
| rfswitch | 模块参数 | dvb_usb_mxl111sf_rfswitch, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/mxl111sf.c:47 | rfswitch |
| disable_rc | 模块参数 | rtl28xxu_disable_rc, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/dvb-usb-v2/rtl28xxu.c:13 | disable_rc |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-audio.c:35 | debug |
| tuner | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-cards.c:32 | tuner |
| disable_ir | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-cards.c:36 | disable_ir |
| disable_usb_speed_check | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-cards.c:40 | disable_usb_speed_check |
| card | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-cards.c:45 | card |
| usb_xfer_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-cards.c:49 | usb_xfer_mode |
| core_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-core.c:36 | core_debug |
| reg_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-core.c:46 | reg_debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-dvb.c:69 | debug |
| i2c_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-i2c.c:26 | i2c_scan |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-i2c.c:30 | i2c_debug |
| ir_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-input.c:26 | ir_debug |
| isoc_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-video.c:41 | isoc_debug |
| disable_vbi | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-video.c:45 | disable_vbi |
| alt | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-video.c:49 | alt |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-video.c:81 | video_nr |
| vbi_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-video.c:82 | vbi_nr |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-video.c:83 | radio_nr |
| video_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/em28xx/em28xx-video.c:89 | video_debug |
| assume_endura | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/go7007/go7007-usb.c:25 | assume_endura |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/go7007/snd-go7007.c:28 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/go7007/snd-go7007.c:29 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/go7007/snd-go7007.c:30 | enable |
| debug | 模块参数 | gspca_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/gspca.c:1717 | debug |
| depth_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/kinect.c:473 | depth_mode |
| force_sensor_type | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/mr97310a.c:68 | force_sensor_type |
| webcam | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/nw80x.c:2091 | webcam |
| frame_rate | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/ov519.c:5029 | frame_rate |
| led_invert | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/pac207.c:46 | led_invert |
| force_sensor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/topro.c:4970 | force_sensor |
| ibm_netcam_pro | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/xirlink_cit.c:29 | ibm_netcam_pro |
| rca_input | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/xirlink_cit.c:35 | rca_input |
| force_sensor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/zc3xx.c:7027 | force_sensor |
| AC50Hz | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/gl860/gl860.c:39 | AC50Hz |
| force_sensor | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/m5602/m5602_core.c:438 | force_sensor |
| dump_bridge | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/m5602/m5602_core.c:442 | dump_bridge |
| dump_sensor | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/m5602/m5602_core.c:445 | dump_sensor |
| dump_bridge | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/stv06xx/stv06xx.c:643 | dump_bridge |
| dump_sensor | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/gspca/stv06xx/stv06xx.c:646 | dump_sensor |
| enable_rf_gain_ctrl | 模块参数 | hackrf_enable_rf_gain_ctrl, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/hackrf/hackrf.c:24 | enable_rf_gain_ctrl |
| video_nr | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/hdpvr/hdpvr-core.c:28 | video_nr |
| hdpvr_debug | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/hdpvr/hdpvr-core.c:35 | hdpvr_debug |
| default_video_input | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/hdpvr/hdpvr-core.c:39 | default_video_input |
| default_audio_input | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/hdpvr/hdpvr-core.c:43 | default_audio_input |
| boost_audio | 模块参数 | bool, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/hdpvr/hdpvr-core.c:47 | boost_audio |
| emulated_formats | 模块参数 | msi2500_emulated_fmt, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/msi2500/msi2500.c:27 | emulated_formats |
| ctlchg | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:63 | ctlchg |
| init_pause_msec | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:65 | init_pause_msec |
| procreload | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:67 | procreload |
| tuner | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:70 | tuner |
| video_std | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:72 | video_std |
| tolerance | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:74 | tolerance |
| tv_freq | 模块参数 | default_tv_freq, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:82 | tv_freq |
| radio_freq | 模块参数 | default_radio_freq, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-hdw.c:84 | radio_freq |
| i2c_scan | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-i2c-core.c:26 | i2c_scan |
| ir_mode | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-i2c-core.c:30 | ir_mode |
| disable_autoload_ir_video | 模块参数 | pvr2_disable_ir_video, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-i2c-core.c:34 | disable_autoload_ir_video |
| debug | 模块参数 | pvrusb2_debug, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-main.c:34 | debug |
| video_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-v4l2.c:65 | video_nr |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-v4l2.c:68 | radio_nr |
| vbi_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pvrusb2/pvrusb2-v4l2.c:71 | vbi_nr |
| trace | 模块参数 | pwc_trace, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pwc/pwc-if.c:1203 | trace |
| power_save | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pwc/pwc-if.c:1205 | power_save |
| leds | 模块参数 | int, &leds_nargs, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/pwc/pwc-if.c:1206 | leds |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/s2255/s2255drv.c:365 | debug |
| video_nr | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/s2255/s2255drv.c:367 | video_nr |
| jpeg_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/s2255/s2255drv.c:369 | jpeg_enable |
| input | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/stk1160/stk1160-core.c:32 | input |
| i2c_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/stk1160/stk1160-i2c.c:21 | i2c_debug |
| keep_buffers | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/stk1160/stk1160-v4l.c:32 | keep_buffers |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/stk1160/stk1160-video.c:21 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/ttusb-budget/dvb-ttusb-budget.c:60 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/ttusb-dec/ttusb_dec.c:34 | debug |
| output_pva | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/ttusb-dec/ttusb_dec.c:36 | output_pva |
| enable_rc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/ttusb-dec/ttusb_dec.c:38 | enable_rc |
| hwtimestamps | 模块参数 | uvc_hw_timestamps_param, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/uvc/uvc_driver.c:2480 | hwtimestamps |
| nodrop | 模块参数 | &param_ops_nodrop, &uvc_no_drop_param, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/uvc/uvc_driver.c:2497 | nodrop |
| quirks | 模块参数 | uvc_quirks_param, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/uvc/uvc_driver.c:2501 | quirks |
| trace | 模块参数 | uvc_dbg_param, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/uvc/uvc_driver.c:2503 | trace |
| timeout | 模块参数 | uvc_timeout_param, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/usb/uvc/uvc_driver.c:2505 | timeout |
| addr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/v4l2-core/tuner-core.c:56 | addr |
| no_autodetect | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/v4l2-core/tuner-core.c:57 | no_autodetect |
| show_i2c | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/v4l2-core/tuner-core.c:58 | show_i2c |
| debug | 模块参数 | tuner_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/v4l2-core/tuner-core.c:68 | debug |
| tv_range | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/v4l2-core/tuner-core.c:69 | tv_range |
| radio_range | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/v4l2-core/tuner-core.c:70 | radio_range |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/media/v4l2-core/v4l2-mem2mem.c:29 | debug |
| irqmode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memory/samsung/exynos5422-dmc.c:27 | irqmode |
| cmd_retries | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/core/memstick.c:22 | cmd_retries |
| major | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/core/mspro_block.c:24 | major |
| cache_flush_timeout | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/core/ms_block.c:2332 | cache_flush_timeout |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/core/ms_block.c:2335 | debug |
| verify_writes | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/core/ms_block.c:2338 | verify_writes |
| no_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/host/jmb38x_ms.c:21 | no_dma |
| enable_dma | 模块参数 | r592_enable_dma, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/host/r592.c:887 | enable_dma |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/host/r592.c:889 | debug |
| no_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/memstick/host/tifm_ms.c:22 | no_dma |
| mpt_msi_enable_spi | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptbase.c:83 | mpt_msi_enable_spi |
| mpt_msi_enable_fc | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptbase.c:88 | mpt_msi_enable_fc |
| mpt_msi_enable_sas | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptbase.c:93 | mpt_msi_enable_sas |
| mpt_channel_mapping | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptbase.c:98 | mpt_channel_mapping |
| mpt_fwfault_debug | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptbase.c:110 | mpt_fwfault_debug |
| mptfc_dev_loss_tmo | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptfc.c:82 | mptfc_dev_loss_tmo |
| max_lun | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptfc.c:91 | max_lun |
| mpt_pt_clear | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptsas.c:84 | mpt_pt_clear |
| max_lun | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptsas.c:92 | max_lun |
| mpt_loadtime_max_sectors | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptsas.c:96 | mpt_loadtime_max_sectors |
| mpt_saf_te | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/message/fusion/mptspi.c:84 | mpt_saf_te |
| modules | 模块参数 | charp, &num_modules, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mfd/janz-cmodio.c:35 | modules |
| enable_crc | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mfd/tps6594-i2c.c:23 | enable_crc |
| enable_crc | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mfd/tps6594-spi.c:26 | enable_crc |
| gpio_irq | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mfd/tqmx86.c:61 | gpio_irq |
| i2c1_irq | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mfd/tqmx86.c:65 | i2c1_irq |
| adcsync | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mfd/ucb1x00-ts.c:439 | adcsync |
| mfgptfix | 模块参数 | mfgpt_reset_timers, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/cs5535-mfgpt.c:24 | mfgptfix |
| max_ccb | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/hpilo.c:923 | max_ccb |
| buf_pool_size | 模块参数 | ibmvmc_max_buf_pool_size, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/ibmvmc.c:2408 | buf_pool_size |
| max_hmcs | 模块参数 | ibmvmc_max_hmcs, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/ibmvmc.c:2411 | max_hmcs |
| max_mtu | 模块参数 | ibmvmc_max_mtu, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/ibmvmc.c:2413 | max_mtu |
| vmwballoon_shrinker_enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/vmw_balloon.c:44 | vmwballoon_shrinker_enable |
| inject_request | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/xilinx_tmr_inject.c:45 | inject_request |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/altera-stapl/altera.c:23 | debug |
| auto_load | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/bcm-vk/bcm_vk_dev.c:100 | auto_load |
| nr_scratch_pages | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/bcm-vk/bcm_vk_dev.c:104 | nr_scratch_pages |
| nr_ib_sgl_blk | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/bcm-vk/bcm_vk_dev.c:108 | nr_ib_sgl_blk |
| hb_mon | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/bcm-vk/bcm_vk_msg.c:33 | hb_mon |
| batch_log | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/bcm-vk/bcm_vk_msg.c:36 | batch_log |
| msi_en | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/cardreader/rtsx_pcr.c:32 | msi_en |
| polling_pipe | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/cardreader/rtsx_usb.c:18 | polling_pipe |
| io_limit | 模块参数 | at24_io_limit, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/eeprom/at24.c:107 | io_limit |
| write_timeout | 模块参数 | at24_write_timeout, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/eeprom/at24.c:115 | write_timeout |
| ibmasm_debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/ibmasm/module.c:47 | ibmasm_debug |
| recur_count | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/lkdtm/core.c:111 | recur_count |
| cpoint_name | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/lkdtm/core.c:115 | cpoint_name |
| cpoint_type | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/lkdtm/core.c:119 | cpoint_type |
| cpoint_count | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/lkdtm/core.c:124 | cpoint_count |
| gru_options | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/sgi-gru/grufile.c:533 | gru_options |
| xpc_hb_interval | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/sgi-xp/xpc_main.c:1299 | xpc_hb_interval |
| xpc_hb_check_interval | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/sgi-xp/xpc_main.c:1303 | xpc_hb_check_interval |
| xpc_disengage_timelimit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/sgi-xp/xpc_main.c:1307 | xpc_disengage_timelimit |
| xpc_kdebug_ignore | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/sgi-xp/xpc_main.c:1311 | xpc_kdebug_ignore |
| xpc_mq_node | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/sgi-xp/xpc_uv.c:1731 | xpc_mq_node |
| disable_host | 模块参数 | vmci_disable_host, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/vmw_vmci/vmci_driver.c:19 | disable_host |
| disable_guest | 模块参数 | vmci_disable_guest, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/vmw_vmci/vmci_driver.c:24 | disable_guest |
| disable_msi | 模块参数 | vmci_disable_msi, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/vmw_vmci/vmci_guest.c:42 | disable_msi |
| disable_msix | 模块参数 | vmci_disable_msix, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/misc/vmw_vmci/vmci_guest.c:46 | disable_msix |
| perdev_minors | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/core/block.c:180 | perdev_minors |
| use_spi_crc | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/core/core.c:61 | use_spi_crc |
| fail_request | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/core/debugfs.c:31 | fail_request |
| rw_threshold | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/davinci_mmc.c:148 | rw_threshold |
| poll_threshold | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/davinci_mmc.c:153 | poll_threshold |
| poll_loopcount | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/davinci_mmc.c:158 | poll_loopcount |
| use_dma | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/davinci_mmc.c:163 | use_dma |
| fmax | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/mmci.c:2685 | fmax |
| maxfreq | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/mvsdio.c:823 | maxfreq |
| nodma | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/mvsdio.c:826 | nodma |
| debug_quirks | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/sdhci.c:5024 | debug_quirks |
| debug_quirks2 | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/sdhci.c:5025 | debug_quirks2 |
| switchlocked | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/sdricoh_cs.c:517 | switchlocked |
| no_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/tifm_sd.c:24 | no_dma |
| fixed_timeout | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/tifm_sd.c:25 | fixed_timeout |
| limit_speed_to_24_MHz | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:224 | limit_speed_to_24_MHz |
| pad_input_to_usb_pkt | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:228 | pad_input_to_usb_pkt |
| disable_offload_processing | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:233 | disable_offload_processing |
| force_1_bit_data_xfers | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:237 | force_1_bit_data_xfers |
| force_polling_for_irqs | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:242 | force_polling_for_irqs |
| firmware_irqpoll_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:246 | firmware_irqpoll_timeout |
| force_max_req_size | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:250 | force_max_req_size |
| firmware_rom_wait_states | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mmc/host/vub300.c:259 | firmware_rom_wait_states |
| shuffle_freq | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/ftl.c:81 | shuffle_freq |
| record_size | 模块参数 | ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/mtdoops.c:29 | record_size |
| dump_oops | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/mtdoops.c:39 | dump_oops |
| spare_eblocks | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/mtdswap.c:173 | spare_eblocks |
| header | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/mtdswap.c:178 | header |
| block_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/rfd_ftl.c:27 | block_size |
| cache_timeout | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/sm_ftl.c:25 | cache_timeout |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/sm_ftl.c:30 | debug |
| reliable_mode | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/devices/docg3.c:52 | reliable_mode |
| total_size | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/devices/mtdram.c:27 | total_size |
| erase_size | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/devices/mtdram.c:29 | erase_size |
| writebuf_size | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/devices/mtdram.c:31 | writebuf_size |
| msize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/devices/pmc551.c:643 | msize |
| asize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/devices/pmc551.c:645 | asize |
| map | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/devices/slram.c:68 | map |
| win_size_bits | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/amd76xrom.c:62 | win_size_bits |
| win_size_bits | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/ck804xrom.c:75 | win_size_bits |
| bankwidth | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/pcmciamtd.c:66 | bankwidth |
| mem_speed | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/pcmciamtd.c:68 | mem_speed |
| force_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/pcmciamtd.c:70 | force_size |
| setvpp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/pcmciamtd.c:72 | setvpp |
| vpp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/pcmciamtd.c:74 | vpp |
| mem_type | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/pcmciamtd.c:76 | mem_type |
| probe | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/scx200_docflash.c:32 | probe |
| size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/scx200_docflash.c:34 | size |
| width | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/scx200_docflash.c:36 | width |
| flashtype | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/scx200_docflash.c:38 | flashtype |
| physaddr | 模块参数 | ulong, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/maps/uclinux.c:40 | physaddr |
| flex_bdry | 模块参数 | int, NULL, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/onenand/onenand_base.c:42 | flex_bdry |
| otp | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/onenand/onenand_base.c:53 | otp |
| usedma | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/cafe_nand.c:77 | usedma |
| skipbbt | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/cafe_nand.c:80 | skipbbt |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/cafe_nand.c:83 | debug |
| regdebug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/cafe_nand.c:86 | regdebug |
| checkecc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/cafe_nand.c:89 | checkecc |
| timing | 模块参数 | int, &numtimings, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/cafe_nand.c:93 | timing |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/diskonchip.c:90 | debug |
| try_dword | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/diskonchip.c:93 | try_dword |
| no_ecc_failures | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/diskonchip.c:96 | no_ecc_failures |
| no_autopart | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/diskonchip.c:99 | no_autopart |
| show_firmware_partition | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/diskonchip.c:102 | show_firmware_partition |
| inftl_bbt_write | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/diskonchip.c:109 | inftl_bbt_write |
| doc_config_location | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/diskonchip.c:112 | doc_config_location |
| id_bytes | 模块参数 | byte, NULL, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:107 | id_bytes |
| first_id_byte | 模块参数 | id_bytes[0], byte, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:108 | first_id_byte |
| second_id_byte | 模块参数 | id_bytes[1], byte, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:109 | second_id_byte |
| third_id_byte | 模块参数 | id_bytes[2], byte, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:110 | third_id_byte |
| fourth_id_byte | 模块参数 | id_bytes[3], byte, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:111 | fourth_id_byte |
| access_delay | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:112 | access_delay |
| programm_delay | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:113 | programm_delay |
| erase_delay | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:114 | erase_delay |
| output_cycle | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:115 | output_cycle |
| input_cycle | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:116 | input_cycle |
| bus_width | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:117 | bus_width |
| do_delays | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:118 | do_delays |
| log | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:119 | log |
| dbg | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:120 | dbg |
| parts | 模块参数 | ulong, &parts_num, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:121 | parts |
| badblocks | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:122 | badblocks |
| weakblocks | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:123 | weakblocks |
| weakpages | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:124 | weakpages |
| bitflips | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:125 | bitflips |
| gravepages | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:126 | gravepages |
| overridesize | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:127 | overridesize |
| cache_file | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:128 | cache_file |
| bbt | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:129 | bbt |
| bch | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/nandsim.c:130 | bch |
| r852_enable_dma | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/r852.c:26 | r852_enable_dma |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/r852.c:30 | debug |
| avoiddma | 模块参数 | atmel_nand_avoid_dma, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/atmel/nand-controller.c:132 | avoiddma |
| wp_on | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/nand/raw/brcmnand/brcmnand.c:44 | wp_on |
| mtdparts | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/parsers/cmdlinepart.c:425 | mtdparts |
| directory | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/parsers/redboot.c:37 | directory |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/nandbiterrs.c:42 | dev |
| page_offset | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/nandbiterrs.c:46 | page_offset |
| seed | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/nandbiterrs.c:50 | seed |
| mode | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/nandbiterrs.c:54 | mode |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/oobtest.c:26 | dev |
| bitflip_limit | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/oobtest.c:28 | bitflip_limit |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/pagetest.c:25 | dev |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/readtest.c:23 | dev |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/speedtest.c:25 | dev |
| count | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/speedtest.c:29 | count |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/stresstest.c:25 | dev |
| count | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/stresstest.c:29 | count |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/subpagetest.c:23 | dev |
| eb | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/torturetest.c:29 | eb |
| ebcnt | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/torturetest.c:33 | ebcnt |
| pgcnt | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/torturetest.c:37 | pgcnt |
| dev | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/torturetest.c:41 | dev |
| gran | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/torturetest.c:45 | gran |
| check | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/torturetest.c:49 | check |
| cycles_count | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/tests/torturetest.c:53 | cycles_count |
| block | 模块参数 | &ubiblock_param_ops, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/ubi/block.c:158 | block |
| fm_autoconvert | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/ubi/build.c:1594 | fm_autoconvert |
| fm_debug | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/mtd/ubi/build.c:1596 | fm_debug |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bareudp.c:30 | log_ecn_error |
| numdummies | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/dummy.c:146 | numdummies |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/geneve.c:33 | log_ecn_error |
| numifbs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ifb.c:399 | numifbs |
| oops_only | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/netconsole.c:61 | oops_only |
| napi_weight | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/virtio_net.c:31 | napi_weight |
| csum | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/virtio_net.c:34 | csum |
| gso | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/virtio_net.c:35 | gso |
| napi_tx | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/virtio_net.c:36 | napi_tx |
| max_queues | 模块参数 | xennet_max_queues, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netfront.c:65 | max_queues |
| trusted | 模块参数 | xennet_trusted, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netfront.c:70 | trusted |
| node | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/arc-rimi.c:311 | node |
| io | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/arc-rimi.c:312 | io |
| irq | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/arc-rimi.c:313 | irq |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/arcnet.c:111 | debug |
| node | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-isa.c:131 | node |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-isa.c:135 | timeout |
| backplane | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-isa.c:136 | backplane |
| clockp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-isa.c:137 | clockp |
| clockm | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-isa.c:138 | clockm |
| node | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-pci.c:58 | node |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-pci.c:60 | timeout |
| backplane | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-pci.c:61 | backplane |
| clockp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-pci.c:62 | clockp |
| clockm | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020-pci.c:63 | clockm |
| node | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020_cs.c:94 | node |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020_cs.c:95 | timeout |
| backplane | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020_cs.c:96 | backplane |
| clockp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020_cs.c:97 | clockp |
| clockm | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com20020_cs.c:98 | clockm |
| shmem | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/arcnet/com90xx.c:93 | shmem |
| max_bonds | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:127 | max_bonds |
| tx_queues | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:129 | tx_queues |
| num_grat_arp | 模块参数 | num_peer_notif, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:131 | num_grat_arp |
| num_unsol_na | 模块参数 | num_peer_notif, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:134 | num_unsol_na |
| miimon | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:137 | miimon |
| updelay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:139 | updelay |
| downdelay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:141 | downdelay |
| use_carrier | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:144 | use_carrier |
| mode | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:146 | mode |
| primary | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:151 | primary |
| primary_reselect | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:153 | primary_reselect |
| lacp_rate | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:161 | lacp_rate |
| ad_select | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:164 | ad_select |
| min_links | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:168 | min_links |
| xmit_hash_policy | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:171 | xmit_hash_policy |
| arp_interval | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:176 | arp_interval |
| arp_ip_target | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:178 | arp_ip_target |
| arp_validate | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:180 | arp_validate |
| arp_all_targets | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:184 | arp_all_targets |
| fail_over_mac | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:186 | fail_over_mac |
| all_slaves_active | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:190 | all_slaves_active |
| resend_igmp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:194 | resend_igmp |
| packets_per_slave | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:197 | packets_per_slave |
| lp_interval | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/bonding/bond_main.c:201 | lp_interval |
| ser_loop | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/caif/caif_serial.c:43 | ser_loop |
| ser_use_stx | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/caif/caif_serial.c:47 | ser_use_stx |
| ser_use_fcs | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/caif/caif_serial.c:52 | ser_use_fcs |
| ser_write_chunk | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/caif/caif_serial.c:56 | ser_write_chunk |
| name | 模块参数 | grcan_module_config.name, \ 			   mtype, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/grcan.c:1468 | name |
| echo | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/vcan.c:69 | echo |
| msgobj15_eff | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/cc770/cc770.c:63 | msgobj15_eff |
| i82527_compat | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/cc770/cc770.c:68 | i82527_compat |
| clk | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/cc770/cc770_isa.c:89 | clk |
| cir | 模块参数 | byte, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/cc770/cc770_isa.c:93 | cir |
| cor | 模块参数 | byte, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/cc770/cc770_isa.c:96 | cor |
| bcr | 模块参数 | byte, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/cc770/cc770_isa.c:99 | bcr |
| internal_clk | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/sja1000/f81601.c:49 | internal_clk |
| external_clk | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/sja1000/f81601.c:53 | external_clk |
| clk | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/sja1000/sja1000_isa.c:52 | clk |
| cdr | 模块参数 | byte, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/sja1000/sja1000_isa.c:56 | cdr |
| ocr | 模块参数 | byte, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/can/sja1000/sja1000_isa.c:60 | ocr |
| polling_frequency | 模块参数 | long, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ec_bhf.c:589 | polling_frequency |
| buffer_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ethoc.c:28 | buffer_size |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/fealnx.c:106 | max_interrupt_work |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/fealnx.c:107 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/fealnx.c:108 | rx_copybreak |
| multicast_filter_limit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/fealnx.c:109 | multicast_filter_limit |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/fealnx.c:110 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/fealnx.c:111 | full_duplex |
| force_pseudohp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/jme.c:38 | force_pseudohp |
| no_pseudohp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/jme.c:41 | no_pseudohp |
| no_extplug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/jme.c:43 | no_extplug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c509.c:1365 | debug |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c509.c:1367 | max_interrupt_work |
| nopnp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c509.c:1372 | nopnp |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c515.c:396 | debug |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c515.c:397 | options |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c515.c:398 | rx_copybreak |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c515.c:399 | max_interrupt_work |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c574_cs.c:106 | n |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c589_cs.c:152 | n |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:804 | debug |
| global_options | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:805 | global_options |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:806 | options |
| global_full_duplex | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:807 | global_full_duplex |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:808 | full_duplex |
| hw_checksums | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:809 | hw_checksums |
| flow_ctrl | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:810 | flow_ctrl |
| global_enable_wol | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:811 | global_enable_wol |
| enable_wol | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:812 | enable_wol |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:813 | rx_copybreak |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:814 | max_interrupt_work |
| compaq_device_id | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:817 | compaq_device_id |
| watchdog | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:818 | watchdog |
| global_use_mmio | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:819 | global_use_mmio |
| use_mmio | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/3c59x.c:820 | use_mmio |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/typhoon.c:138 | rx_copybreak |
| use_mmio | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/3com/typhoon.c:139 | use_mmio |
| msg_enable | 模块参数 | apne_msg_enable, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/apne.c:114 | msg_enable |
| msg_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/lib8390.c:118 | msg_enable |
| bad | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/ne.c:78 | bad |
| msg_enable | 模块参数 | ne_msg_enable, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/ne.c:79 | msg_enable |
| msg_enable | 模块参数 | ne2k_msg_enable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/ne2k-pci.c:81 | msg_enable |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/ne2k-pci.c:82 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/ne2k-pci.c:83 | full_duplex |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/pcnet_cs.c:77 | n |
| hw_addr | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/pcnet_cs.c:89 | hw_addr |
| msg_enable | 模块参数 | ultra_msg_enable, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/smc-ultra.c:566 | msg_enable |
| msg_enable | 模块参数 | stnic_msg_enable, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/stnic.c:71 | msg_enable |
| msg_enable | 模块参数 | wd_msg_enable, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/8390/wd.c:511 | msg_enable |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/adaptec/starfire.c:172 | max_interrupt_work |
| mtu | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/adaptec/starfire.c:173 | mtu |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/adaptec/starfire.c:174 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/adaptec/starfire.c:175 | rx_copybreak |
| intr_latency | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/adaptec/starfire.c:176 | intr_latency |
| small_frames | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/adaptec/starfire.c:177 | small_frames |
| enable_hw_cksum | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/adaptec/starfire.c:178 | enable_hw_cksum |
| greth_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/aeroflex/greth.c:55 | greth_debug |
| macaddr | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/aeroflex/greth.c:60 | macaddr |
| greth_edcl | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/aeroflex/greth.c:64 | greth_edcl |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/allwinner/sun4i-emac.c:42 | debug |
| watchdog | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/allwinner/sun4i-emac.c:47 | watchdog |
| trace | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/alteon/acenic.c:409 | trace |
| tx_coal_tick | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/alteon/acenic.c:410 | tx_coal_tick |
| max_tx_desc | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/alteon/acenic.c:411 | max_tx_desc |
| rx_coal_tick | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/alteon/acenic.c:412 | rx_coal_tick |
| max_rx_desc | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/alteon/acenic.c:413 | max_rx_desc |
| tx_ratio | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/alteon/acenic.c:414 | tx_ratio |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/altera/altera_tse_main.c:51 | debug |
| dma_rx_num | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/altera/altera_tse_main.c:60 | dma_rx_num |
| dma_tx_num | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/altera/altera_tse_main.c:65 | dma_tx_num |
| speed_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/amd8111e.c:90 | speed_duplex |
| coalesce | 模块参数 | bool, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/amd8111e.c:92 | coalesce |
| dynamic_ipg | 模块参数 | bool, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/amd8111e.c:94 | dynamic_ipg |
| lance_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/atarilance.c:80 | lance_debug |
| lance_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/lance.c:325 | lance_debug |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/nmclan_cs.c:389 | n |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2980 | debug |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2982 | max_interrupt_work |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2985 | rx_copybreak |
| tx_start_pt | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2988 | tx_start_pt |
| pcnet32vlb | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2990 | pcnet32vlb |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2992 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2994 | full_duplex |
| homepna | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/pcnet32.c:2997 | homepna |
| lance_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/sun3lance.c:75 | lance_debug |
| ecc_sec_info_threshold | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/xgbe/xgbe-drv.c:30 | ecc_sec_info_threshold |
| ecc_sec_warn_threshold | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/xgbe/xgbe-drv.c:34 | ecc_sec_warn_threshold |
| ecc_sec_period | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/xgbe/xgbe-drv.c:38 | ecc_sec_period |
| ecc_ded_threshold | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/xgbe/xgbe-drv.c:41 | ecc_ded_threshold |
| ecc_ded_period | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/xgbe/xgbe-drv.c:44 | ecc_ded_period |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/amd/xgbe/xgbe-main.c:24 | debug |
| port_aaui | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/apple/mace.c:1024 | port_aaui |
| aq_itr | 模块参数 | aq_itr, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/aquantia/atlantic/aq_nic.c:32 | aq_itr |
| aq_itr_tx | 模块参数 | aq_itr_tx, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/aquantia/atlantic/aq_nic.c:36 | aq_itr_tx |
| aq_itr_rx | 模块参数 | aq_itr_rx, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/aquantia/atlantic/aq_nic.c:40 | aq_itr_rx |
| msg_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/asix/ax88796c_main.c:36 | msg_enable |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/atheros/atlx/atl1.c:230 | debug |
| b44_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/b44.c:101 | b44_debug |
| copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bcm63xx_enet.c:27 | copybreak |
| disable_msi | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bnx2.c:83 | disable_msi |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/sb1250-mac.c:53 | debug |
| int_pktcnt_tx | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/sb1250-mac.c:58 | int_pktcnt_tx |
| int_timeout_tx | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/sb1250-mac.c:62 | int_timeout_tx |
| int_pktcnt_rx | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/sb1250-mac.c:66 | int_pktcnt_rx |
| int_timeout_rx | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/sb1250-mac.c:70 | int_timeout_rx |
| tg3_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/tg3.c:234 | tg3_debug |
| num_queues | 模块参数 | bnx2x_num_queues, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bnx2x/bnx2x_main.c:107 | num_queues |
| disable_tpa | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bnx2x/bnx2x_main.c:112 | disable_tpa |
| int_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bnx2x/bnx2x_main.c:116 | int_mode |
| dropless_fc | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bnx2x/bnx2x_main.c:121 | dropless_fc |
| mrrs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bnx2x/bnx2x_main.c:125 | mrrs |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/broadcom/bnx2x/bnx2x_main.c:129 | debug |
| bnad_msix_disable | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/brocade/bna/bnad.c:34 | bnad_msix_disable |
| bnad_ioc_auto_recover | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/brocade/bna/bnad.c:38 | bnad_ioc_auto_recover |
| bna_debugfs_enable | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/brocade/bna/bnad.c:42 | bna_debugfs_enable |
| ddr_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cavium/liquidio/lio_main.c:52 | ddr_timeout |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cavium/liquidio/lio_main.c:59 | debug |
| console_bitmask | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cavium/liquidio/lio_main.c:67 | console_bitmask |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cavium/liquidio/lio_vf_main.c:37 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cavium/thunder/nicvf_main.c:67 | debug |
| cpi_alg | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cavium/thunder/nicvf_main.c:71 | cpi_alg |
| dflt_msg_enable | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb/cxgb2.c:95 | dflt_msg_enable |
| t1powersave | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb/cxgb2.c:105 | t1powersave |
| disable_msi | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb/cxgb2.c:109 | disable_msi |
| copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb/sge.c:1023 | copybreak |
| dflt_msg_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb3/cxgb3_main.c:112 | dflt_msg_enable |
| msi | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb3/cxgb3_main.c:126 | msi |
| ofld_disable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb3/cxgb3_main.c:136 | ofld_disable |
| msi | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb4/cxgb4_main.c:153 | msi |
| select_queue | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb4/cxgb4_main.c:177 | select_queue |
| dbfifo_int_thresh | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb4/cxgb4_main.c:337 | dbfifo_int_thresh |
| dbfifo_drain_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb4/cxgb4_main.c:344 | dbfifo_drain_delay |
| msi | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/chelsio/cxgb4vf/cxgb4vf_main.c:90 | msi |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cirrus/cs89x0.c:1706 | debug |
| duplex | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cirrus/cs89x0.c:1708 | duplex |
| dmasize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cirrus/cs89x0.c:1710 | dmasize |
| use_dma | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cirrus/cs89x0.c:1711 | use_dma |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cirrus/mac89x0.c:100 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/cortina/gemini.c:51 | debug |
| watchdog | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/davicom/dm9000.c:49 | watchdog |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/davicom/dm9000.c:56 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2143 | debug |
| mode | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2144 | mode |
| cr6set | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2145 | cr6set |
| chkmode | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2146 | chkmode |
| HPNA_mode | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2147 | HPNA_mode |
| HPNA_rx_cmd | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2148 | HPNA_rx_cmd |
| HPNA_tx_cmd | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2149 | HPNA_tx_cmd |
| HPNA_NoiseFloor | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2150 | HPNA_NoiseFloor |
| SF_mode | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/dmfe.c:2151 | SF_mode |
| tulip_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/tulip_core.c:102 | tulip_debug |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/tulip_core.c:103 | max_interrupt_work |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/tulip_core.c:104 | rx_copybreak |
| csr0 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/tulip_core.c:105 | csr0 |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/tulip_core.c:106 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/tulip_core.c:107 | full_duplex |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/uli526x.c:1751 | debug |
| mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/uli526x.c:1752 | mode |
| cr6set | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/uli526x.c:1753 | cr6set |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/winbond-840.c:143 | max_interrupt_work |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/winbond-840.c:144 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/winbond-840.c:145 | rx_copybreak |
| multicast_filter_limit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/winbond-840.c:146 | multicast_filter_limit |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/winbond-840.c:147 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dec/tulip/winbond-840.c:148 | full_duplex |
| mtu | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:36 | mtu |
| media | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:37 | media |
| vlan | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:38 | vlan |
| jumbo | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:39 | jumbo |
| tx_flow | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:40 | tx_flow |
| rx_flow | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:41 | rx_flow |
| copy_thresh | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:42 | copy_thresh |
| rx_coalesce | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:43 | rx_coalesce |
| rx_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:44 | rx_timeout |
| tx_coalesce | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/dl2k.c:45 | tx_coalesce |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/sundance.c:105 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/sundance.c:106 | rx_copybreak |
| media | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/sundance.c:107 | media |
| flowctrl | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/dlink/sundance.c:108 | flowctrl |
| num_vfs | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/emulex/benet/be_main.c:31 | num_vfs |
| rx_frag_size | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/emulex/benet/be_main.c:35 | rx_frag_size |
| macaddr | 模块参数 | byte, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/fec_main.c:209 | macaddr |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/fec_mpc52xx.c:86 | debug |
| debug | 模块参数 | debug.msg_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/ucc_geth.c:72 | debug |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/dpaa/dpaa_eth.c:47 | debug |
| tx_timeout | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/dpaa/dpaa_eth.c:51 | tx_timeout |
| fsl_fm_rx_extra_headroom | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/fman/fman.c:2415 | fsl_fm_rx_extra_headroom |
| fsl_fm_max_frm | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/fman/fman.c:2425 | fsl_fm_max_frm |
| fs_enet_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/freescale/fs_enet/fs_enet-main.c:55 | fs_enet_debug |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/fujitsu/fmvj18x_cs.c:67 | n |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/hisilicon/hns3/hns3_enet.c:56 | debug |
| tx_sgl | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/hisilicon/hns3/hns3_enet.c:60 | tx_sgl |
| page_pool_enabled | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/hisilicon/hns3/hns3_enet.c:64 | page_pool_enabled |
| tx_weight | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/huawei/hinic/hinic_main.c:42 | tx_weight |
| rx_weight | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/huawei/hinic/hinic_main.c:46 | rx_weight |
| set_vf_link_state | 模块参数 | byte, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/huawei/hinic/hinic_sriov.c:21 | set_vf_link_state |
| i596_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/i825xx/82596.c:155 | i596_debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/i825xx/82596.c:1510 | debug |
| i596_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/i825xx/lasi_82596.c:111 | i596_debug |
| i596_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/i825xx/sni_82596.c:41 | i596_debug |
| tx_copybreak | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ibmveth.c:57 | tx_copybreak |
| rx_copybreak | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ibmveth.c:62 | rx_copybreak |
| rx_flush | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ibmveth.c:67 | rx_flush |
| old_large_send | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ibmveth.c:71 | old_large_send |
| msg_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ehea/ehea_main.c:57 | msg_level |
| rq1_entries | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ehea/ehea_main.c:58 | rq1_entries |
| rq2_entries | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ehea/ehea_main.c:59 | rq2_entries |
| rq3_entries | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ehea/ehea_main.c:60 | rq3_entries |
| sq_entries | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ehea/ehea_main.c:61 | sq_entries |
| prop_carrier_state | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ehea/ehea_main.c:62 | prop_carrier_state |
| use_mcs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ibm/ehea/ehea_main.c:63 | use_mcs |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/e100.c:172 | debug |
| eeprom_bad_csum_allow | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/e100.c:173 | eeprom_bad_csum_allow |
| use_io | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/e100.c:174 | use_io |
| copybreak | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/e1000/e1000_main.c:163 | copybreak |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/e1000/e1000_main.c:195 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/e1000e/netdev.c:37 | debug |
| copybreak | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/e1000e/param.c:21 | copybreak |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/i40e/i40e_main.c:105 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/ice/ice_main.c:47 | debug |
| max_vfs | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/igb/igb_main.c:187 | max_vfs |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/igb/igb_main.c:209 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/igbvf/netdev.c:35 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/igc/igc_main.c:37 | debug |
| max_vfs | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/ixgbe/ixgbe_main.c:160 | max_vfs |
| allow_unsupported_sfp | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/ixgbe/ixgbe_main.c:166 | allow_unsupported_sfp |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/ixgbe/ixgbe_main.c:172 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/intel/ixgbevf/ixgbevf_main.c:89 | debug |
| rxq_number | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/mvneta.c:5976 | rxq_number |
| txq_number | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/mvneta.c:5977 | txq_number |
| rxq_def | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/mvneta.c:5979 | rxq_def |
| rx_copybreak | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/mvneta.c:5980 | rx_copybreak |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/skge.c:69 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/sky2.c:78 | debug |
| copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/sky2.c:82 | copybreak |
| disable_msi | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/sky2.c:86 | disable_msi |
| legacy_pme | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/sky2.c:90 | legacy_pme |
| queue_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/mvpp2/mvpp2_main.c:69 | queue_mode |
| mkex_profile | 模块参数 | charp, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/octeontx2/af/rvu.c:54 | mkex_profile |
| kpu_profile | 模块参数 | charp, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/marvell/octeontx2/af/rvu.c:58 | kpu_profile |
| msg_level | 模块参数 | mtk_msg_level, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mediatek/mtk_eth_soc.c:36 | msg_level |
| internal_err_reset | 模块参数 | mlx4_internal_err_reset, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/catas.c:46 | internal_err_reset |
| X | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/en_main.c:57 | X |
| enable_qos | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/fw.c:55 | enable_qos |
| debug_level | 模块参数 | mlx4_debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:68 | debug_level |
| msi_x | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:76 | msi_x |
| num_vfs | 模块参数 | byte, &num_vfs_argc, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:87 | num_vfs |
| probe_vf | 模块参数 | byte, &probe_vfs_argc, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:93 | probe_vf |
| log_num_mgm_entry_size | 模块参数 | mlx4_log_num_mgm_entry_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:98 | log_num_mgm_entry_size |
| enable_64b_cqe_eqe | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:108 | enable_64b_cqe_eqe |
| enable_4k_uar | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:113 | enable_4k_uar |
| log_num_mac | 模块参数 | log_num_mac, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:148 | log_num_mac |
| log_num_vlan | 模块参数 | log_num_vlan, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:152 | log_num_vlan |
| use_prio | 模块参数 | use_prio, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:160 | use_prio |
| log_mtts_per_seg | 模块参数 | log_mtts_per_seg, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:164 | log_mtts_per_seg |
| port_type_array | 模块参数 | int, &arr_argc, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx4/main.c:170 | port_type_array |
| debug_mask | 模块参数 | mlx5_core_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx5/core/main.c:83 | debug_mask |
| prof_sel | 模块参数 | prof_sel, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/mellanox/mlx5/core/main.c:87 | prof_sel |
| message | 模块参数 | msg_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ks8851_par.c:342 | message |
| message | 模块参数 | msg_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ks8851_spi.c:476 | message |
| message | 模块参数 | msg_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ksz884x.c:6867 | message |
| macaddr | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ksz884x.c:6870 | macaddr |
| mac1addr | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ksz884x.c:6871 | mac1addr |
| fast_aging | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ksz884x.c:6872 | fast_aging |
| multi_dev | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ksz884x.c:6873 | multi_dev |
| stp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/micrel/ksz884x.c:6874 | stp |
| debug | 模块参数 | debug.msg_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/microchip/enc28j60.c:1627 | debug |
| debug | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/microchip/encx24j600.c:28 | debug |
| myri10ge_fw_name | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:269 | myri10ge_fw_name |
| myri10ge_ecrc_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:280 | myri10ge_ecrc_enable |
| myri10ge_small_bytes | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:284 | myri10ge_small_bytes |
| myri10ge_msi | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:288 | myri10ge_msi |
| myri10ge_intr_coal_delay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:292 | myri10ge_intr_coal_delay |
| myri10ge_flow_control | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:296 | myri10ge_flow_control |
| myri10ge_deassert_wait | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:300 | myri10ge_deassert_wait |
| myri10ge_force_firmware | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:305 | myri10ge_force_firmware |
| myri10ge_initial_mtu | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:310 | myri10ge_initial_mtu |
| myri10ge_napi_weight | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:314 | myri10ge_napi_weight |
| myri10ge_watchdog_timeout | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:318 | myri10ge_watchdog_timeout |
| myri10ge_max_irq_loops | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:322 | myri10ge_max_irq_loops |
| myri10ge_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:329 | myri10ge_debug |
| myri10ge_fill_thresh | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:333 | myri10ge_fill_thresh |
| myri10ge_max_slices | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:339 | myri10ge_max_slices |
| myri10ge_rss_hash | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:343 | myri10ge_rss_hash |
| myri10ge_dca | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/myricom/myri10ge/myri10ge.c:347 | myri10ge_dca |
| mtu | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/natsemi.c:140 | mtu |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/natsemi.c:141 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/natsemi.c:142 | rx_copybreak |
| dspcfg_workaround | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/natsemi.c:143 | dspcfg_workaround |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/natsemi.c:144 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/natsemi.c:145 | full_duplex |
| lnksts | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/ns83820.c:2255 | lnksts |
| ihr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/ns83820.c:2258 | ihr |
| reset_phy | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/ns83820.c:2261 | reset_phy |
| sonic_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/natsemi/sonic.c:40 | sonic_debug |
| tx_fifo_len | 模块参数 | uint, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/neterion/s2io.c:459 | tx_fifo_len |
| rx_ring_sz | 模块参数 | uint, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/neterion/s2io.c:460 | rx_ring_sz |
| rts_frm_len | 模块参数 | uint, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/neterion/s2io.c:461 | rts_frm_len |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6467 | max_interrupt_work |
| optimization_mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6469 | optimization_mode |
| poll_interval | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6471 | poll_interval |
| msi | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6473 | msi |
| msix | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6475 | msix |
| dma_64bit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6477 | dma_64bit |
| phy_cross | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6479 | phy_cross |
| phy_power_down | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6481 | phy_power_down |
| debug_tx_timeout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/nvidia/forcedeth.c:6483 | debug_tx_timeout |
| TxDescriptors | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:22 | TxDescriptors |
| RxDescriptors | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:31 | RxDescriptors |
| Speed | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:44 | Speed |
| Duplex | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:56 | Duplex |
| AutoNeg | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:77 | AutoNeg |
| FlowControl | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:98 | FlowControl |
| XsumRX | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:109 | XsumRX |
| XsumTX | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/oki-semi/pch_gbe/pch_gbe_param.c:122 | XsumTX |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:514 | max_interrupt_work |
| mtu | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:515 | mtu |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:516 | debug |
| min_rx_pkt | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:517 | min_rx_pkt |
| max_rx_gap | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:518 | max_rx_gap |
| max_rx_latency | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:519 | max_rx_latency |
| min_tx_pkt | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:520 | min_tx_pkt |
| max_tx_gap | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:521 | max_tx_gap |
| max_tx_latency | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:522 | max_tx_latency |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:523 | rx_copybreak |
| rx_params | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:524 | rx_params |
| tx_params | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:525 | tx_params |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:526 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:527 | full_duplex |
| force32 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/hamachi.c:528 | force32 |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/yellowfin.c:117 | max_interrupt_work |
| mtu | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/yellowfin.c:118 | mtu |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/yellowfin.c:119 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/yellowfin.c:120 | rx_copybreak |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/yellowfin.c:121 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/yellowfin.c:122 | full_duplex |
| gx_fix | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/packetengines/yellowfin.c:123 | gx_fix |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/pasemi/pasemi_mac.c:64 | debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qla3xxx.c:60 | debug |
| msi | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qla3xxx.c:64 | msi |
| auto_fw_reset | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/netxen/netxen_nic_main.c:41 | auto_fw_reset |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qede/qede_main.c:45 | debug |
| qlcnic_mac_learn | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qlcnic/qlcnic_main.c:33 | qlcnic_mac_learn |
| use_msi | 模块参数 | qlcnic_use_msi, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qlcnic/qlcnic_main.c:39 | use_msi |
| use_msi_x | 模块参数 | qlcnic_use_msi_x, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qlcnic/qlcnic_main.c:43 | use_msi_x |
| auto_fw_reset | 模块参数 | qlcnic_auto_fw_reset, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qlcnic/qlcnic_main.c:47 | auto_fw_reset |
| load_fw_file | 模块参数 | qlcnic_load_fw_file, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qlogic/qlcnic/qlcnic_main.c:51 | load_fw_file |
| qcaspi_clkspeed | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qualcomm/qca_spi.c:46 | qcaspi_clkspeed |
| qcaspi_burst_len | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qualcomm/qca_spi.c:52 | qcaspi_burst_len |
| qcaspi_pluggable | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qualcomm/qca_spi.c:58 | qcaspi_pluggable |
| wr_verify | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/qualcomm/qca_spi.c:64 | wr_verify |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/8139cp.c:91 | debug |
| multicast_filter_limit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/8139cp.c:97 | multicast_filter_limit |
| use_io | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/8139too.c:628 | use_io |
| multicast_filter_limit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/8139too.c:630 | multicast_filter_limit |
| media | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/8139too.c:631 | media |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/8139too.c:632 | full_duplex |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/8139too.c:633 | debug |
| max_interrupt_work | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/atp.c:152 | max_interrupt_work |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/atp.c:153 | debug |
| xcvr | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/realtek/atp.c:156 | xcvr |
| eee_timer | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/samsung/sxgbe/sxgbe_main.c:57 | eee_timer |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/samsung/sxgbe/sxgbe_main.c:59 | debug |
| interrupt_mode | 模块参数 | efx_interrupt_mode, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx.c:48 | interrupt_mode |
| rss_cpus | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx.c:52 | rss_cpus |
| efx_separate_tx_channels | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx.c:64 | efx_separate_tx_channels |
| phy_flash_cfg | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx.c:88 | phy_flash_cfg |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx.c:95 | debug |
| irq_adapt_low_thresh | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx_channels.c:40 | irq_adapt_low_thresh |
| irq_adapt_high_thresh | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx_channels.c:45 | irq_adapt_high_thresh |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/efx_common.c:33 | debug |
| mcdi_logging_default | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/mcdi.c:55 | mcdi_logging_default |
| rx_refill_threshold | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/rx_common.c:23 | rx_refill_threshold |
| ef4_separate_tx_channels | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/efx.c:110 | ef4_separate_tx_channels |
| rss_cpus | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/efx.c:158 | rss_cpus |
| phy_flash_cfg | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/efx.c:162 | phy_flash_cfg |
| irq_adapt_low_thresh | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/efx.c:166 | irq_adapt_low_thresh |
| irq_adapt_high_thresh | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/efx.c:171 | irq_adapt_high_thresh |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/efx.c:179 | debug |
| interrupt_mode | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/efx.c:3152 | interrupt_mode |
| rx_refill_threshold | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/falcon/rx.c:837 | rx_refill_threshold |
| interrupt_mode | 模块参数 | efx_siena_interrupt_mode, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx.c:48 | interrupt_mode |
| rss_cpus | 模块参数 | efx_siena_rss_cpus, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx.c:52 | rss_cpus |
| efx_separate_tx_channels | 模块参数 | efx_siena_separate_tx_channels, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx.c:64 | efx_separate_tx_channels |
| phy_flash_cfg | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx.c:89 | phy_flash_cfg |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx.c:96 | debug |
| irq_adapt_low_thresh | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx_channels.c:40 | irq_adapt_low_thresh |
| irq_adapt_high_thresh | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx_channels.c:45 | irq_adapt_high_thresh |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/efx_common.c:32 | debug |
| mcdi_logging_default | 模块参数 | efx_siena_mcdi_logging_default, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/mcdi.c:56 | mcdi_logging_default |
| rx_refill_threshold | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/rx_common.c:23 | rx_refill_threshold |
| vf_max_tx_channels | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/siena_sriov.c:176 | vf_max_tx_channels |
| max_vfs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sfc/siena/siena_sriov.c:181 | max_vfs |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sgi/meth.c:54 | timeout |
| multicast_filter_limit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/silan/sc92031.c:47 | multicast_filter_limit |
| media | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/silan/sc92031.c:52 | media |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sis/sis190.c:348 | rx_copybreak |
| debug | 模块参数 | debug.msg_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sis/sis190.c:350 | debug |
| multicast_filter_limit | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sis/sis900.c:202 | multicast_filter_limit |
| max_interrupt_work | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sis/sis900.c:203 | max_interrupt_work |
| sis900_debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sis/sis900.c:204 | sis900_debug |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/epic100.c:102 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/epic100.c:103 | rx_copybreak |
| options | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/epic100.c:104 | options |
| full_duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/epic100.c:105 | full_duplex |
| ifport | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/smc9194.c:1509 | ifport |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/smc91c92_cs.c:70 | n |
| nowait | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/smc91x.c:91 | nowait |
| watchdog | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/smc91x.c:98 | watchdog |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/smsc911x.c:69 | debug |
| debug | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/smsc/smsc9420.c:84 | debug |
| watchdog | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:69 | watchdog |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:73 | debug |
| phyaddr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:77 | phyaddr |
| flow_ctrl | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:94 | flow_ctrl |
| pause | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:98 | pause |
| tc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:103 | tc |
| buf_sz | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:109 | buf_sz |
| eee_timer | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:118 | eee_timer |
| chain_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/stmicro/stmmac/stmmac_main.c:126 | chain_mode |
| cassini_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sun/cassini.c:184 | cassini_debug |
| link_mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sun/cassini.c:186 | link_mode |
| linkdown_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sun/cassini.c:198 | linkdown_timeout |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sun/niu.c:110 | debug |
| macaddr | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/sun/sunhme.c:69 | macaddr |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/synopsys/dwc-xlgmac-common.c:25 | debug |
| debug_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/cpsw.c:51 | debug_level |
| ale_ageout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/cpsw.c:55 | ale_ageout |
| rx_packet_max | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/cpsw.c:59 | rx_packet_max |
| descs_pool_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/cpsw.c:63 | descs_pool_size |
| debug_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/davinci_emac.c:62 | debug_level |
| netcp_debug_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/netcp_core.c:104 | netcp_debug_level |
| aui | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/tlan.c:60 | aui |
| duplex | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/tlan.c:61 | duplex |
| speed | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/tlan.c:62 | speed |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/ti/tlan.c:76 | debug |
| speed | 模块参数 | options.speed, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/toshiba/tc35815.c:2153 | speed |
| duplex | 模块参数 | options.duplex, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/toshiba/tc35815.c:2155 | duplex |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/via/via-rhine.c:122 | debug |
| rx_copybreak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/via/via-rhine.c:123 | rx_copybreak |
| avoid_D3 | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/via/via-rhine.c:124 | avoid_D3 |
| N | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/via/via-velocity.c:260 | N |
| rx_copybreak | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/via/via-velocity.c:352 | rx_copybreak |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ethernet/xircom/xirc2ps_cs.c:235 | n |
| loopback | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/fddi/defza.c:68 | loopback |
| mode | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hamradio/baycom_epp.c:1170 | mode |
| mode | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hamradio/baycom_par.c:481 | mode |
| mode | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hamradio/baycom_ser_fdx.c:575 | mode |
| baud | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hamradio/baycom_ser_fdx.c:581 | baud |
| mode | 模块参数 | charp, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hamradio/baycom_ser_hdx.c:627 | mode |
| crc_force | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hamradio/mkiss.c:974 | crc_force |
| ring_size | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hyperv/netvsc_drv.c:51 | ring_size |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/hyperv/netvsc_drv.c:61 | debug |
| numlbs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ieee802154/fakelb.c:124 | numlbs |
| chosen_phy | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/phy/dp83640.c:170 | chosen_phy |
| gpio_tab | 模块参数 | ushort, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/phy/dp83640.c:171 | gpio_tab |
| parport | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/plip/plip.c:1248 | parport |
| timid | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/plip/plip.c:1249 | timid |
| flag_time | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ppp/ppp_async.c:88 | flag_time |
| mp_protocol_compress | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/ppp/ppp_generic.c:1930 | mp_protocol_compress |
| slip_maxdev | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/slip/slip.c:100 | slip_maxdev |
| e2e | 模块参数 | tbnet_e2e, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/thunderbolt/main.c:217 | e2e |
| prefer_mbim | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/cdc_ncm.c:62 | prefer_mbim |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/hso.c:3295 | debug |
| tty_major | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/hso.c:3299 | tty_major |
| disable_net | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/hso.c:3303 | disable_net |
| msg_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/lan78xx.c:473 | msg_level |
| loopback | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/pegasus.c:83 | loopback |
| mii_mode | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/pegasus.c:84 | mii_mode |
| devid | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/pegasus.c:85 | devid |
| msg_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/pegasus.c:92 | msg_level |
| turbo_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/smsc75xx.c:65 | turbo_mode |
| turbo_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/usb/smsc95xx.c:82 | turbo_mode |
| udp_port | 模块参数 | vxlan_port, ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/vxlan/vxlan_core.c:51 | udp_port |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/vxlan/vxlan_core.c:55 | log_ecn_error |
| hw | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/c101.c:439 | hw |
| fst_txq_low | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/farsync.c:82 | fst_txq_low |
| fst_txq_high | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/farsync.c:83 | fst_txq_high |
| fst_max_reads | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/farsync.c:84 | fst_max_reads |
| fst_excluded_cards | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/farsync.c:85 | fst_excluded_cards |
| fst_excluded_list | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/farsync.c:86 | fst_excluded_list |
| hw | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/n2.c:545 | hw |
| pci_clock_freq | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/pc300too.c:507 | pci_clock_freq |
| use_crystal_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/pc300too.c:509 | use_crystal_clock |
| pci_clock_freq | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wan/pci200syn.c:430 | pci_clock_freq |
| tx_ring_size | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/admtek/adm8211.c:36 | tx_ring_size |
| rx_ring_size | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/admtek/adm8211.c:37 | rx_ring_size |
| debug_mask | 模块参数 | ath10k_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/core.c:48 | debug_mask |
| cryptmode | 模块参数 | ath10k_cryptmode_param, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/core.c:49 | cryptmode |
| uart_print | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/core.c:50 | uart_print |
| skip_otp | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/core.c:51 | skip_otp |
| fw_diag_log | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/core.c:52 | fw_diag_log |
| frame_mode | 模块参数 | ath10k_frame_mode, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/core.c:53 | frame_mode |
| coredump_mask | 模块参数 | ath10k_coredump_mask, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/core.c:54 | coredump_mask |
| irq_mode | 模块参数 | ath10k_pci_irq_mode, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/pci.c:36 | irq_mode |
| reset_mode | 模块参数 | ath10k_pci_reset_mode, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath10k/pci.c:39 | reset_mode |
| debug_mask | 模块参数 | ath11k_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath11k/core.c:25 | debug_mask |
| crypto_mode | 模块参数 | ath11k_crypto_mode, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath11k/core.c:29 | crypto_mode |
| frame_mode | 模块参数 | ath11k_frame_mode, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath11k/core.c:34 | frame_mode |
| ftm_mode | 模块参数 | ath11k_ftm_mode, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath11k/core.c:39 | ftm_mode |
| cold_boot_cal | 模块参数 | ath11k_cold_boot_cal, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath11k/qmi.c:30 | cold_boot_cal |
| debug_mask | 模块参数 | ath12k_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath12k/core.c:27 | debug_mask |
| ftm_mode | 模块参数 | ath12k_ftm_mode, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath12k/core.c:31 | ftm_mode |
| nohwcrypt | 模块参数 | ath5k_modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath5k/base.c:76 | nohwcrypt |
| fastchanswitch | 模块参数 | modparam_fastchanswitch, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath5k/base.c:80 | fastchanswitch |
| no_hw_rfkill_switch | 模块参数 | ath5k_modparam_no_hw_rfkill_switch, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath5k/base.c:84 | no_hw_rfkill_switch |
| debug | 模块参数 | ath5k_debug, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath5k/debug.c:75 | debug |
| debug_mask | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:40 | debug_mask |
| suspend_mode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:41 | suspend_mode |
| wow_mode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:42 | wow_mode |
| uart_debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:43 | uart_debug |
| uart_rate | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:44 | uart_rate |
| ath6kl_p2p | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:45 | ath6kl_p2p |
| testmode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:46 | testmode |
| recovery_enable | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:47 | recovery_enable |
| heart_beat_poll | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath6kl/core.c:48 | heart_beat_poll |
| debug | 模块参数 | ath9k_debug, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/htc_drv_init.c:26 | debug |
| nohwcrypt | 模块参数 | htc_modparam_nohwcrypt, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/htc_drv_init.c:30 | nohwcrypt |
| btcoex_enable | 模块参数 | ath9k_htc_btcoex_enable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/htc_drv_init.c:34 | btcoex_enable |
| ps_enable | 模块参数 | ath9k_ps_enable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/htc_drv_init.c:38 | ps_enable |
| use_dev_fw | 模块参数 | htc_use_dev_fw, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/htc_drv_init.c:42 | use_dev_fw |
| blink | 模块参数 | ath9k_htc_led_blink, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/htc_drv_init.c:47 | blink |
| debug | 模块参数 | ath9k_debug, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:43 | debug |
| nohwcrypt | 模块参数 | ath9k_modparam_nohwcrypt, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:47 | nohwcrypt |
| blink | 模块参数 | ath9k_led_blink, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:51 | blink |
| led_active_high | 模块参数 | ath9k_led_active_high, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:55 | led_active_high |
| btcoex_enable | 模块参数 | ath9k_btcoex_enable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:59 | btcoex_enable |
| bt_ant_diversity | 模块参数 | ath9k_bt_ant_diversity, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:63 | bt_ant_diversity |
| ps_enable | 模块参数 | ath9k_ps_enable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:67 | ps_enable |
| use_chanctx | 模块参数 | ath9k_use_chanctx, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:73 | use_chanctx |
| use_msi | 模块参数 | ath9k_use_msi, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/ath9k/init.c:79 | use_msi |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/carl9170/main.c:51 | nohwcrypt |
| noht | 模块参数 | modparam_noht, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/carl9170/main.c:55 | noht |
| debug_mask | 模块参数 | wcn36xx_dbg_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wcn36xx/main.c:33 | debug_mask |
| disable_ap_sme | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/cfg80211.c:34 | disable_ap_sme |
| debug_fw | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:24 | debug_fw |
| oob_mode | 模块参数 | byte, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:28 | oob_mode |
| no_fw_recovery | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:33 | no_fw_recovery |
| rx_ring_overflow_thrsh | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:40 | rx_ring_overflow_thrsh |
| mtu_max | 模块参数 | &mtu_max_ops, &mtu_max, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:70 | mtu_max |
| rx_ring_order | 模块参数 | &ring_order_ops, &rx_ring_order, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:99 | rx_ring_order |
| tx_ring_order | 模块参数 | &ring_order_ops, &tx_ring_order, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:101 | tx_ring_order |
| bcast_ring_order | 模块参数 | &ring_order_ops, &bcast_ring_order, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/main.c:103 | bcast_ring_order |
| n_msi | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/pcie_bus.c:17 | n_msi |
| ftm_mode | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/pcie_bus.c:21 | ftm_mode |
| rx_align_2 | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/txrx.c:24 | rx_align_2 |
| rx_large_buf | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/txrx.c:28 | rx_large_buf |
| max_assoc_sta | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/wmi.c:18 | max_assoc_sta |
| agg_wsize | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/wmi.c:22 | agg_wsize |
| led_id | 模块参数 | byte, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ath/wil6210/wmi.c:27 | led_id |
| debug | 模块参数 | at76_debug, uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/atmel/at76c50x-usb.c:2595 | debug |
| bad_frames_preempt | 模块参数 | modparam_bad_frames_preempt, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:76 | bad_frames_preempt |
| hwpctl | 模块参数 | modparam_hwpctl, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:85 | hwpctl |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:89 | nohwcrypt |
| hwtkip | 模块参数 | modparam_hwtkip, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:93 | hwtkip |
| qos | 模块参数 | modparam_qos, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:97 | qos |
| btcoex | 模块参数 | modparam_btcoex, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:101 | btcoex |
| verbose | 模块参数 | b43_modparam_verbose, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:105 | verbose |
| pio | 模块参数 | b43_modparam_pio, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:109 | pio |
| allhwsupport | 模块参数 | modparam_allhwsupport, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43/main.c:113 | allhwsupport |
| pio | 模块参数 | modparam_pio, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43legacy/main.c:54 | pio |
| bad_frames_preempt | 模块参数 | modparam_bad_frames_preempt, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/b43legacy/main.c:63 | bad_frames_preempt |
| txglomsz | 模块参数 | brcmf_sdiod_txglomsz, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:37 | txglomsz |
| debug | 模块参数 | brcmf_msg_level, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:42 | debug |
| p2pon | 模块参数 | brcmf_p2p_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:46 | p2pon |
| feature_disable | 模块参数 | brcmf_feature_disable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:50 | feature_disable |
| fcmode | 模块参数 | brcmf_fcmode, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:59 | fcmode |
| roamoff | 模块参数 | brcmf_roamoff, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:63 | roamoff |
| iapp | 模块参数 | brcmf_iapp_enable, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:67 | iapp |
| ignore_probe_fail | 模块参数 | brcmf_ignore_probe_fail, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:73 | ignore_probe_fail |
| struct device *dev | 模块参数 | enum brcmf_bus_type bus_type, u32 chip, u32 chiprev | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:513 | struct device *dev |
| struct brcmf_mp_device *module_param | 模块参数 |  | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/common.c:574 | struct brcmf_mp_device *module_param |
| &devinfo->pdev->dev | 模块参数 | BRCMF_BUSTYPE_PCIE, devinfo->ci->chip, devinfo->ci->chiprev | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/pcie.c:2486 | &devinfo->pdev->dev |
| devinfo->settings | 模块参数 |  | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/pcie.c:2571 | devinfo->settings |
| devinfo->settings | 模块参数 |  | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/pcie.c:2617 | devinfo->settings |
| sdiodev->dev | 模块参数 | BRCMF_BUSTYPE_SDIO, bus->ci->chip, bus->ci->chiprev | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/sdio.c:4004 | sdiodev->dev |
| bus->sdiodev->settings | 模块参数 |  | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/sdio.c:4604 | bus->sdiodev->settings |
| devinfo->settings | 模块参数 |  | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/usb.c:1077 | devinfo->settings |
| bus->dev | 模块参数 | BRCMF_BUSTYPE_USB, bus_pub->devid, bus_pub->chiprev | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmfmac/usb.c:1276 | bus->dev |
| debug | 模块参数 | brcm_msg_level, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/broadcom/brcm80211/brcmsmac/mac80211_if.c:111 | debug |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2100.c:183 | debug |
| mode | 模块参数 | network_mode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2100.c:184 | mode |
| channel | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2100.c:185 | channel |
| associate | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2100.c:186 | associate |
| disable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2100.c:187 | disable |
| disable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11908 | disable |
| associate | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11911 | associate |
| auto_create | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11914 | auto_create |
| led | 模块参数 | led_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11917 | led |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11920 | debug |
| channel | 模块参数 | default_channel, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11923 | channel |
| rtap_iface | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11927 | rtap_iface |
| qos_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11932 | qos_enable |
| qos_burst_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11935 | qos_burst_enable |
| qos_no_ack_mask | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11938 | qos_no_ack_mask |
| burst_duration_CCK | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11941 | burst_duration_CCK |
| burst_duration_OFDM | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11944 | burst_duration_OFDM |
| mode | 模块参数 | network_mode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11949 | mode |
| mode | 模块参数 | network_mode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11952 | mode |
| bt_coexist | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11956 | bt_coexist |
| hwcrypto | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11959 | hwcrypto |
| cmdlog | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11962 | cmdlog |
| roaming | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11966 | roaming |
| antenna | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/ipw2200.c:11969 | antenna |
| debug | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/ipw2x00/libipw_module.c:324 | debug |
| antenna | 模块参数 | il3945_mod_params.antenna, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/3945-mac.c:3873 | antenna |
| swcrypto | 模块参数 | il3945_mod_params.sw_crypto, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/3945-mac.c:3875 | swcrypto |
| disable_hw_scan | 模块参数 | il3945_mod_params.disable_hw_scan, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/3945-mac.c:3877 | disable_hw_scan |
| debug | 模块参数 | il_debug_level, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/3945-mac.c:3881 | debug |
| fw_restart | 模块参数 | il3945_mod_params.restart_fw, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/3945-mac.c:3884 | fw_restart |
| debug | 模块参数 | il_debug_level, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/4965-mac.c:6836 | debug |
| swcrypto | 模块参数 | il4965_mod_params.sw_crypto, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/4965-mac.c:6840 | swcrypto |
| queues_num | 模块参数 | il4965_mod_params.num_of_queues, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/4965-mac.c:6842 | queues_num |
| 11n_disable | 模块参数 | il4965_mod_params.disable_11n, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/4965-mac.c:6844 | 11n_disable |
| amsdu_size_8K | 模块参数 | il4965_mod_params.amsdu_size_8K, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/4965-mac.c:6846 | amsdu_size_8K |
| fw_restart | 模块参数 | il4965_mod_params.restart_fw, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/4965-mac.c:6848 | fw_restart |
| led_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/common.c:420 | led_mode |
| bt_coex_active | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlegacy/common.c:3364 | bt_coex_active |
| debug | 模块参数 | iwlwifi_mod_params.debug_level, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2111 | debug |
| swcrypto | 模块参数 | iwlwifi_mod_params.swcrypto, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2115 | swcrypto |
| 11n_disable | 模块参数 | iwlwifi_mod_params.disable_11n, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2117 | 11n_disable |
| amsdu_size | 模块参数 | iwlwifi_mod_params.amsdu_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2120 | amsdu_size |
| fw_restart | 模块参数 | iwlwifi_mod_params.fw_restart, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2124 | fw_restart |
| nvm_file | 模块参数 | iwlwifi_mod_params.nvm_file, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2127 | nvm_file |
| uapsd_disable | 模块参数 | iwlwifi_mod_params.uapsd_disable, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2130 | uapsd_disable |
| enable_ini | 模块参数 | iwlwifi_mod_params.enable_ini, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2134 | enable_ini |
| bt_coex_active | 模块参数 | iwlwifi_mod_params.bt_coex_active, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2155 | bt_coex_active |
| led_mode | 模块参数 | iwlwifi_mod_params.led_mode, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2159 | led_mode |
| power_save | 模块参数 | iwlwifi_mod_params.power_save, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2163 | power_save |
| power_level | 模块参数 | iwlwifi_mod_params.power_level, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2167 | power_level |
| disable_11ac | 模块参数 | iwlwifi_mod_params.disable_11ac, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2171 | disable_11ac |
| remove_when_gone | 模块参数 | iwlwifi_mod_params.remove_when_gone, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2174 | remove_when_gone |
| disable_11ax | 模块参数 | iwlwifi_mod_params.disable_11ax, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2180 | disable_11ax |
| disable_11be | 模块参数 | iwlwifi_mod_params.disable_11be, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/iwl-drv.c:2184 | disable_11be |
| force_cam | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/dvm/power.c:26 | force_cam |
| power_scheme | 模块参数 | iwlmld_mod_params.power_scheme, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/mld/mld.c:774 | power_scheme |
| power_scheme | 模块参数 | iwlmvm_mod_params.power_scheme, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intel/iwlwifi/mvm/ops.c:46 | power_scheme |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intersil/p54/main.c:27 | nohwcrypt |
| p54spi_gpio_power | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intersil/p54/p54spi.c:39 | p54spi_gpio_power |
| p54spi_gpio_irq | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/intersil/p54/p54spi.c:43 | p54spi_gpio_irq |
| ap_mode_default | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwl8k.c:34 | ap_mode_default |
| libertas_debug | 模块参数 | lbs_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/libertas/main.c:40 | libertas_debug |
| libertas_disablemesh | 模块参数 | lbs_disablemesh, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/libertas/main.c:43 | libertas_disablemesh |
| fw_name | 模块参数 | lbtf_fw_name, charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/libertas_tf/if_usb.c:26 | fw_name |
| libertas_tf_debug | 模块参数 | lbtf_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/libertas_tf/main.c:22 | libertas_tf_debug |
| reg_alpha2 | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/cfg80211.c:14 | reg_alpha2 |
| debug_mask | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/main.c:20 | debug_mask |
| cal_data_cfg | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/main.c:25 | cal_data_cfg |
| driver_mode | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/main.c:28 | driver_mode |
| mfg_mode | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/main.c:33 | mfg_mode |
| aggr_ctrl | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/main.c:37 | aggr_ctrl |
| drcs | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/sta_cmd.c:18 | drcs |
| disable_auto_ds | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/sta_cmd.c:22 | disable_auto_ds |
| disconnect_on_suspend | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/sta_ioctl.c:18 | disconnect_on_suspend |
| disable_tx_amsdu | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/marvell/mwifiex/wmm.c:29 | disable_tx_amsdu |
| disable_usb_sg | 模块参数 | disable_usb_sg, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/usb.c:15 | disable_usb_sg |
| prefer_offload_fw | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7615/mcu.c:15 | prefer_offload_fw |
| coredump_memdump | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7915/coredump.c:11 | coredump_memdump |
| enable_6ghz | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7915/eeprom.c:10 | enable_6ghz |
| sr_scene_detect | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7915/mcu.c:39 | sr_scene_detect |
| wed_enable | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7915/mmio.c:17 | wed_enable |
| disable_clc | 模块参数 | mt7921_disable_clc, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7921/mcu.c:15 | disable_clc |
| disable_aspm | 模块参数 | mt7921_disable_aspm, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7921/pci.c:33 | disable_aspm |
| disable_clc | 模块参数 | mt7925_disable_clc, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7925/mcu.c:14 | disable_clc |
| disable_aspm | 模块参数 | mt7925_disable_aspm, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7925/pci.c:22 | disable_aspm |
| coredump_memdump | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7996/coredump.c:11 | coredump_memdump |
| sr_scene_detect | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7996/mcu.c:105 | sr_scene_detect |
| wed_enable | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/mediatek/mt76/mt7996/mmio.c:18 | wed_enable |
| enable_crc7 | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/microchip/wilc1000/spi.c:19 | enable_crc7 |
| enable_crc16 | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/microchip/wilc1000/spi.c:27 | enable_crc16 |
| slave_radar | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/quantenna/qtnfmac/core.c:21 | slave_radar |
| dfs_offload | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/quantenna/qtnfmac/core.c:25 | dfs_offload |
| use_msi | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/quantenna/qtnfmac/pcie/pcie.c:29 | use_msi |
| tx_bd_size_param | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/quantenna/qtnfmac/pcie/pcie.c:33 | tx_bd_size_param |
| rx_bd_size_param | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/quantenna/qtnfmac/pcie/pcie.c:37 | rx_bd_size_param |
| flashboot | 模块参数 | byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/quantenna/qtnfmac/pcie/pcie.c:41 | flashboot |
| fw_blksize_param | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/quantenna/qtnfmac/pcie/pcie.c:45 | fw_blksize_param |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ralink/rt2x00/rt2500usb.c:29 | nohwcrypt |
| watchdog | 模块参数 | modparam_watchdog, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ralink/rt2x00/rt2800lib.c:34 | watchdog |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ralink/rt2x00/rt2800pci.c:41 | nohwcrypt |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ralink/rt2x00/rt2800soc.c:32 | nohwcrypt |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ralink/rt2x00/rt2800usb.c:35 | nohwcrypt |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ralink/rt2x00/rt61pci.c:32 | nohwcrypt |
| nohwcrypt | 模块参数 | modparam_nohwcrypt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ralink/rt2x00/rt73usb.c:30 | nohwcrypt |
| debug | 模块参数 | rtl8xxxu_debug, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtl8xxxu/core.c:46 | debug |
| ht40_2g | 模块参数 | rtl8xxxu_ht40_2g, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtl8xxxu/core.c:48 | ht40_2g |
| dma_aggregation | 模块参数 | rtl8xxxu_dma_aggregation, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtl8xxxu/core.c:50 | dma_aggregation |
| dma_agg_timeout | 模块参数 | rtl8xxxu_dma_agg_timeout, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtl8xxxu/core.c:52 | dma_agg_timeout |
| dma_agg_pages | 模块参数 | rtl8xxxu_dma_agg_pages, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtl8xxxu/core.c:54 | dma_agg_pages |
| swenc | 模块参数 | rtl88ee_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:360 | swenc |
| debug_level | 模块参数 | rtl88ee_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:361 | debug_level |
| debug_mask | 模块参数 | rtl88ee_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:362 | debug_mask |
| ips | 模块参数 | rtl88ee_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:363 | ips |
| swlps | 模块参数 | rtl88ee_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:364 | swlps |
| fwlps | 模块参数 | rtl88ee_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:365 | fwlps |
| msi | 模块参数 | rtl88ee_mod_params.msi_support, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:366 | msi |
| aspm | 模块参数 | rtl88ee_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:367 | aspm |
| disable_watchdog | 模块参数 | rtl88ee_mod_params.disable_watchdog, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8188ee/sw.c:368 | disable_watchdog |
| swenc | 模块参数 | rtl92ce_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ce/sw.c:345 | swenc |
| debug_level | 模块参数 | rtl92ce_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ce/sw.c:346 | debug_level |
| debug_mask | 模块参数 | rtl92ce_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ce/sw.c:347 | debug_mask |
| ips | 模块参数 | rtl92ce_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ce/sw.c:348 | ips |
| swlps | 模块参数 | rtl92ce_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ce/sw.c:349 | swlps |
| fwlps | 模块参数 | rtl92ce_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ce/sw.c:350 | fwlps |
| aspm | 模块参数 | rtl92ce_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ce/sw.c:351 | aspm |
| swenc | 模块参数 | rtl92cu_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192cu/sw.c:137 | swenc |
| debug_level | 模块参数 | rtl92cu_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192cu/sw.c:138 | debug_level |
| debug_mask | 模块参数 | rtl92cu_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192cu/sw.c:139 | debug_mask |
| swenc | 模块参数 | rtl92de_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192de/sw.c:350 | swenc |
| debug_level | 模块参数 | rtl92de_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192de/sw.c:351 | debug_level |
| ips | 模块参数 | rtl92de_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192de/sw.c:352 | ips |
| swlps | 模块参数 | rtl92de_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192de/sw.c:353 | swlps |
| fwlps | 模块参数 | rtl92de_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192de/sw.c:354 | fwlps |
| aspm | 模块参数 | rtl92de_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192de/sw.c:355 | aspm |
| debug_mask | 模块参数 | rtl92de_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192de/sw.c:356 | debug_mask |
| swenc | 模块参数 | rtl92du_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192du/sw.c:337 | swenc |
| debug_level | 模块参数 | rtl92du_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192du/sw.c:338 | debug_level |
| ips | 模块参数 | rtl92du_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192du/sw.c:339 | ips |
| swlps | 模块参数 | rtl92du_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192du/sw.c:340 | swlps |
| debug_mask | 模块参数 | rtl92du_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192du/sw.c:341 | debug_mask |
| swenc | 模块参数 | rtl92ee_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:346 | swenc |
| debug_level | 模块参数 | rtl92ee_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:347 | debug_level |
| debug_mask | 模块参数 | rtl92ee_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:348 | debug_mask |
| ips | 模块参数 | rtl92ee_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:349 | ips |
| swlps | 模块参数 | rtl92ee_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:350 | swlps |
| fwlps | 模块参数 | rtl92ee_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:351 | fwlps |
| msi | 模块参数 | rtl92ee_mod_params.msi_support, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:352 | msi |
| dma64 | 模块参数 | rtl92ee_mod_params.dma64, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:353 | dma64 |
| aspm | 模块参数 | rtl92ee_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:354 | aspm |
| disable_watchdog | 模块参数 | rtl92ee_mod_params.disable_watchdog, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192ee/sw.c:355 | disable_watchdog |
| swenc | 模块参数 | rtl92se_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192se/sw.c:393 | swenc |
| debug_level | 模块参数 | rtl92se_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192se/sw.c:394 | debug_level |
| debug_mask | 模块参数 | rtl92se_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192se/sw.c:395 | debug_mask |
| ips | 模块参数 | rtl92se_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192se/sw.c:396 | ips |
| swlps | 模块参数 | rtl92se_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192se/sw.c:397 | swlps |
| fwlps | 模块参数 | rtl92se_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192se/sw.c:398 | fwlps |
| aspm | 模块参数 | rtl92se_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8192se/sw.c:399 | aspm |
| swenc | 模块参数 | rtl8723e_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:356 | swenc |
| debug_level | 模块参数 | rtl8723e_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:357 | debug_level |
| debug_mask | 模块参数 | rtl8723e_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:358 | debug_mask |
| ips | 模块参数 | rtl8723e_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:359 | ips |
| swlps | 模块参数 | rtl8723e_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:360 | swlps |
| fwlps | 模块参数 | rtl8723e_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:361 | fwlps |
| msi | 模块参数 | rtl8723e_mod_params.msi_support, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:362 | msi |
| aspm | 模块参数 | rtl8723e_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:363 | aspm |
| disable_watchdog | 模块参数 | rtl8723e_mod_params.disable_watchdog, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723ae/sw.c:364 | disable_watchdog |
| swenc | 模块参数 | rtl8723be_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:361 | swenc |
| debug_level | 模块参数 | rtl8723be_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:362 | debug_level |
| debug_mask | 模块参数 | rtl8723be_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:363 | debug_mask |
| ips | 模块参数 | rtl8723be_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:364 | ips |
| swlps | 模块参数 | rtl8723be_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:365 | swlps |
| fwlps | 模块参数 | rtl8723be_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:366 | fwlps |
| msi | 模块参数 | rtl8723be_mod_params.msi_support, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:367 | msi |
| aspm | 模块参数 | rtl8723be_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:368 | aspm |
| disable_watchdog | 模块参数 | rtl8723be_mod_params.disable_watchdog, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:369 | disable_watchdog |
| ant_sel | 模块参数 | rtl8723be_mod_params.ant_sel, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8723be/sw.c:371 | ant_sel |
| swenc | 模块参数 | rtl8821ae_mod_params.sw_crypto, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:414 | swenc |
| debug_level | 模块参数 | rtl8821ae_mod_params.debug_level, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:415 | debug_level |
| debug_mask | 模块参数 | rtl8821ae_mod_params.debug_mask, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:416 | debug_mask |
| ips | 模块参数 | rtl8821ae_mod_params.inactiveps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:417 | ips |
| swlps | 模块参数 | rtl8821ae_mod_params.swctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:418 | swlps |
| fwlps | 模块参数 | rtl8821ae_mod_params.fwctrl_lps, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:419 | fwlps |
| msi | 模块参数 | rtl8821ae_mod_params.msi_support, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:420 | msi |
| aspm | 模块参数 | rtl8821ae_mod_params.aspm_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:421 | aspm |
| disable_watchdog | 模块参数 | rtl8821ae_mod_params.disable_watchdog, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:422 | disable_watchdog |
| int_clear | 模块参数 | rtl8821ae_mod_params.int_clear, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtlwifi/rtl8821ae/sw.c:424 | int_clear |
| disable_lps_deep | 模块参数 | rtw_disable_lps_deep_mode, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw88/main.c:38 | disable_lps_deep |
| support_bf | 模块参数 | rtw_bf_support, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw88/main.c:39 | support_bf |
| debug_mask | 模块参数 | rtw_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw88/main.c:40 | debug_mask |
| disable_msi | 模块参数 | rtw_disable_msi, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw88/pci.c:19 | disable_msi |
| disable_aspm | 模块参数 | rtw_pci_disable_aspm, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw88/pci.c:20 | disable_aspm |
| switch_usb_mode | 模块参数 | rtw_switch_usb_mode, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw88/usb.c:19 | switch_usb_mode |
| disable_ps_mode | 模块参数 | rtw89_disable_ps_mode, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw89/core.c:25 | disable_ps_mode |
| debug_mask | 模块参数 | rtw89_debug_mask, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw89/debug.c:21 | debug_mask |
| disable_clkreq | 模块参数 | rtw89_pci_disable_clkreq, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw89/pci.c:15 | disable_clkreq |
| disable_aspm_l1 | 模块参数 | rtw89_pci_disable_aspm_l1, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw89/pci.c:16 | disable_aspm_l1 |
| disable_aspm_l1ss | 模块参数 | rtw89_pci_disable_l1ss, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/realtek/rtw89/pci.c:17 | disable_aspm_l1ss |
| dev_oper_mode | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/rsi/rsi_91x_sdio.c:26 | dev_oper_mode |
| dev_oper_mode | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/rsi/rsi_91x_usb.c:27 | dev_oper_mode |
| cw1200_sdd_path | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/st/cw1200/main.c:50 | cw1200_sdd_path |
| cw1200_refclk | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/st/cw1200/main.c:53 | cw1200_refclk |
| cw1200_power_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/st/cw1200/main.c:57 | cw1200_power_mode |
| cw1200_ba_rx_tids | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/st/cw1200/main.c:244 | cw1200_ba_rx_tids |
| cw1200_ba_tx_tids | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/st/cw1200/main.c:245 | cw1200_ba_tx_tids |
| cw1200_bssloss_mitigation | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/st/cw1200/sta.c:144 | cw1200_bssloss_mitigation |
| fref | 模块参数 | fref_param, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl12xx/main.c:1951 | fref |
| tcxo | 模块参数 | tcxo_param, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl12xx/main.c:1954 | tcxo |
| ht_mode | 模块参数 | ht_mode_param, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2108 | ht_mode |
| board_type | 模块参数 | board_type_param, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2111 | board_type |
| checksum | 模块参数 | checksum_param, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2115 | checksum |
| dc2dc | 模块参数 | dc2dc_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2118 | dc2dc |
| n_antennas_2 | 模块参数 | n_antennas_2_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2121 | n_antennas_2 |
| n_antennas_5 | 模块参数 | n_antennas_5_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2125 | n_antennas_5 |
| low_band_component | 模块参数 | low_band_component_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2129 | low_band_component |
| low_band_component_type | 模块参数 | low_band_component_type_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2133 | low_band_component_type |
| high_band_component | 模块参数 | high_band_component_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2138 | high_band_component |
| high_band_component_type | 模块参数 | high_band_component_type_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2142 | high_band_component_type |
| pwr_limit_reference_11_abg | 模块参数 | pwr_limit_reference_11_abg_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2147 | pwr_limit_reference_11_abg |
| num_rx_desc | 模块参数 | num_rx_desc_param, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wl18xx/main.c:2152 | num_rx_desc |
| debug_level | 模块参数 | wl12xx_debug_level, uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wlcore/main.c:6866 | debug_level |
| fwlog | 模块参数 | fwlog_param, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wlcore/main.c:6869 | fwlog |
| fwlog_mem_blocks | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wlcore/main.c:6873 | fwlog_mem_blocks |
| bug_on_recovery | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wlcore/main.c:6876 | bug_on_recovery |
| no_recovery | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wlcore/main.c:6879 | no_recovery |
| dump | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/ti/wlcore/sdio.c:441 | dump |
| radios | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:49 | radios |
| channels | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:53 | channels |
| paged_rx | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:57 | paged_rx |
| rctbl | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:61 | rctbl |
| support_p2p_device | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:65 | support_p2p_device |
| mlo | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:69 | mlo |
| multi_radio | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:73 | multi_radio |
| regtest | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wireless/virtual/mac80211_hwsim.c:149 | regtest |
| devices | 模块参数 | wwan_hwsim_devsnum, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/wwan/wwan_hwsim.c:25 | devices |
| separate_tx_rx_irq | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netback/netback.c:57 | separate_tx_rx_irq |
| rx_drain_timeout_msecs | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netback/netback.c:63 | rx_drain_timeout_msecs |
| rx_stall_timeout_msecs | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netback/netback.c:69 | rx_stall_timeout_msecs |
| max_queues | 模块参数 | xenvif_max_queues, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netback/netback.c:73 | max_queues |
| fatal_skb_slots | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netback/netback.c:83 | fatal_skb_slots |
| hash_cache_size | 模块参数 | xenvif_hash_cache_size, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netback/netback.c:97 | hash_cache_size |
| provides_xdp_headroom | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/net/xen-netback/netback.c:105 | provides_xdp_headroom |
| flow_control | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nfc/nfcmrvl/uart.c:196 | flow_control |
| break_control | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nfc/nfcmrvl/uart.c:199 | break_control |
| hci_muxed | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nfc/nfcmrvl/uart.c:202 | hci_muxed |
| reset_n_io | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nfc/nfcmrvl/uart.c:205 | reset_n_io |
| max_mw_size | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/ntb_transport.c:78 | max_mw_size |
| transport_mtu | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/ntb_transport.c:82 | transport_mtu |
| max_num_clients | 模块参数 | byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/ntb_transport.c:86 | max_num_clients |
| copy_bytes | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/ntb_transport.c:90 | copy_bytes |
| use_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/ntb_transport.c:94 | use_dma |
| use_msi | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/ntb_transport.c:99 | use_msi |
| b2b_mw_idx | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:89 | b2b_mw_idx |
| b2b_mw_share | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:96 | b2b_mw_share |
| xeon_b2b_usd_bar2_addr64 | 模块参数 | xeon_b2b_usd_addr.bar2_addr64, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:102 | xeon_b2b_usd_bar2_addr64 |
| xeon_b2b_usd_bar4_addr64 | 模块参数 | xeon_b2b_usd_addr.bar4_addr64, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:107 | xeon_b2b_usd_bar4_addr64 |
| xeon_b2b_usd_bar4_addr32 | 模块参数 | xeon_b2b_usd_addr.bar4_addr32, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:112 | xeon_b2b_usd_bar4_addr32 |
| xeon_b2b_usd_bar5_addr32 | 模块参数 | xeon_b2b_usd_addr.bar5_addr32, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:117 | xeon_b2b_usd_bar5_addr32 |
| xeon_b2b_dsd_bar2_addr64 | 模块参数 | xeon_b2b_dsd_addr.bar2_addr64, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:122 | xeon_b2b_dsd_bar2_addr64 |
| xeon_b2b_dsd_bar4_addr64 | 模块参数 | xeon_b2b_dsd_addr.bar4_addr64, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:127 | xeon_b2b_dsd_bar4_addr64 |
| xeon_b2b_dsd_bar4_addr32 | 模块参数 | xeon_b2b_dsd_addr.bar4_addr32, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:132 | xeon_b2b_dsd_bar4_addr32 |
| xeon_b2b_dsd_bar5_addr32 | 模块参数 | xeon_b2b_dsd_addr.bar5_addr32, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/intel/ntb_hw_gen1.c:137 | xeon_b2b_dsd_bar5_addr32 |
| max_mw_size | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/mscc/ntb_hw_switchtec.c:22 | max_mw_size |
| use_lut_mws | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/hw/mscc/ntb_hw_switchtec.c:27 | use_lut_mws |
| num_irqs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/test/ntb_msi_test.c:16 | num_irqs |
| max_mw_size | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/test/ntb_perf.c:110 | max_mw_size |
| chunk_order | 模块参数 | byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/test/ntb_perf.c:114 | chunk_order |
| total_order | 模块参数 | byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/test/ntb_perf.c:118 | total_order |
| use_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/test/ntb_perf.c:122 | use_dma |
| unsafe | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/test/ntb_pingpong.c:92 | unsafe |
| delay_ms | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ntb/test/ntb_pingpong.c:96 | delay_ms |
| populate_procfs | 模块参数 | nubus_populate_procfs, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nubus/nubus.c:40 | populate_procfs |
| key_revalidate | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvdimm/security.c:22 | key_revalidate |
| admin_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:52 | admin_timeout |
| io_timeout | 模块参数 | nvme_io_timeout, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:57 | io_timeout |
| shutdown_timeout | 模块参数 | byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:62 | shutdown_timeout |
| max_retries | 模块参数 | nvme_max_retries, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:66 | max_retries |
| default_ps_max_latency_us | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:70 | default_ps_max_latency_us |
| force_apst | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:75 | force_apst |
| apst_primary_timeout_ms | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:79 | apst_primary_timeout_ms |
| apst_secondary_timeout_ms | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:84 | apst_secondary_timeout_ms |
| apst_primary_latency_tol_us | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:89 | apst_primary_latency_tol_us |
| apst_secondary_latency_tol_us | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:94 | apst_secondary_latency_tol_us |
| disable_pi_offsets | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/core.c:105 | disable_pi_offsets |
| fail_request | 模块参数 | charp, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/fault_inject.c:17 | fail_request |
| multipath | 模块参数 | &multipath_param_ops, &multipath, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/multipath.c:38 | multipath |
| multipath_always_on | 模块参数 | &multipath_always_on_ops, &multipath_always_on, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/multipath.c:63 | multipath_always_on |
| use_threaded_interrupts | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:76 | use_threaded_interrupts |
| use_cmb_sqes | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:79 | use_cmb_sqes |
| max_host_mem_size_mb | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:83 | max_host_mem_size_mb |
| sgl_threshold | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:88 | sgl_threshold |
| io_queue_depth | 模块参数 | &io_queue_depth_ops, &io_queue_depth, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:102 | io_queue_depth |
| write_queues | 模块参数 | &io_queue_count_ops, &write_queues, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:122 | write_queues |
| poll_queues | 模块参数 | &io_queue_count_ops, &poll_queues, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:128 | poll_queues |
| noacpi | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/pci.c:132 | noacpi |
| register_always | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/rdma.c:147 | register_always |
| so_priority | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/tcp.c:35 | so_priority |
| wq_unbound | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/tcp.c:43 | wq_unbound |
| tls_handshake_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/host/tcp.c:51 | tls_handshake_timeout |
| use_srq | 模块参数 | nvmet_rdma_use_srq, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/target/rdma.c:146 | use_srq |
| srq_size | 模块参数 | &srq_size_ops, &nvmet_rdma_srq_size, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/target/rdma.c:156 | srq_size |
| tls_handshake_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvme/target/tcp.c:80 | tls_handshake_timeout |
| read_raw_data | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/nvmem/qfprom.c:40 | read_raw_data |
| sba_reserve_agpgart | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/parisc/sba_iommu.c:118 | sba_reserve_agpgart |
| n | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/parport/parport_cs.c:64 | n |
| verbose_probing | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/parport/parport_ip32.c:2216 | verbose_probing |
| features | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/parport/parport_ip32.c:2219 | features |
| verbose_probing | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/parport/parport_pc.c:3220 | verbose_probing |
| init_mode | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/parport/parport_pc.c:3226 | init_mode |
| disable | 模块参数 | acpiphp_disabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/acpiphp_core.c:49 | disable |
| debug_acpi | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/acpi_pcihp.c:211 | debug_acpi |
| debug | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpcihp_generic.c:196 | debug |
| bridge | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpcihp_generic.c:198 | bridge |
| first_slot | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpcihp_generic.c:200 | first_slot |
| last_slot | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpcihp_generic.c:202 | last_slot |
| enum_bit | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpcihp_generic.c:206 | enum_bit |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpcihp_zt5550.c:306 | debug |
| poll | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpcihp_zt5550.c:308 | poll |
| power_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpqphp_core.c:58 | power_mode |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/cpqphp_core.c:61 | debug |
| debug | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/ibmphp_core.c:40 | debug |
| pciehp_poll_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/pciehp_core.c:41 | pciehp_poll_mode |
| pciehp_poll_time | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/pciehp_core.c:42 | pciehp_poll_time |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/pci_hotplug_core.c:578 | debug |
| debug | 模块参数 | rpaphp_debug, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/rpaphp_core.c:43 | debug |
| shpchp_poll_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/shpchp_core.c:35 | shpchp_poll_mode |
| shpchp_poll_time | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/hotplug/shpchp_core.c:36 | shpchp_poll_time |
| aer_mask_override | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/pcie/aer_inject.c:32 | aer_mask_override |
| max_devices | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/switch/switchtec.c:25 | max_devices |
| use_dma_mrpc | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/switch/switchtec.c:29 | use_dma_mrpc |
| nirqs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pci/switch/switchtec.c:34 | nirqs |
| cis_width | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/cistpl.c:59 | cis_width |
| n | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/cs.c:44 | n |
| ignore | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:112 | ignore |
| extra_sockets | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:113 | extra_sockets |
| async_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:117 | async_clock |
| cable_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:118 | cable_mode |
| wakeup | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:119 | wakeup |
| do_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:121 | do_scan |
| poll_interval | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:122 | poll_interval |
| cycle_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:123 | cycle_time |
| has_dma | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:124 | has_dma |
| has_led | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:125 | has_led |
| has_ring | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:126 | has_ring |
| dynamic_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:127 | dynamic_mode |
| freq_bypass | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:128 | freq_bypass |
| setup_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:129 | setup_time |
| cmd_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:130 | cmd_time |
| recov_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/i82365.c:131 | recov_time |
| io_speed | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/pcmcia_resource.c:34 | io_speed |
| irq_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/pd6729.c:53 | irq_mode |
| n | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/rsrc_nonstatic.c:39 | n |
| pc_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/soc_common.c:58 | pc_debug |
| ignore | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/tcic.c:89 | ignore |
| do_scan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/tcic.c:90 | do_scan |
| poll_interval | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/tcic.c:94 | poll_interval |
| poll_quick | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/tcic.c:95 | poll_quick |
| cycle_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/tcic.c:96 | cycle_time |
| disable_clkrun | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/yenta_socket.c:29 | disable_clkrun |
| isa_probe | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/yenta_socket.c:34 | isa_probe |
| pwr_irqs_off | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/yenta_socket.c:38 | pwr_irqs_off |
| override_bios | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pcmcia/yenta_socket.c:76 | override_bios |
| pmu_poll_period_us | 模块参数 | arm_ccn_pmu_poll_period_us, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/perf/arm-ccn.c:563 | pmu_poll_period_us |
| poll_period_sec | 模块参数 | cn10k_ddr_pmu_poll_period_sec, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/perf/marvell_cn10k_ddr_pmu.c:401 | poll_period_sec |
| preA3Chip | 模块参数 | preA3Chip, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/phy/phy-xgene.c:549 | preA3Chip |
| persist_gpio_outputs | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pinctrl/pinctrl-rp1.c:661 | persist_gpio_outputs |
| persist_gpio_outputs | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pinctrl/bcm/pinctrl-bcm2835.c:249 | persist_gpio_outputs |
| gpio | 模块参数 | tlmm_test_gpio, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pinctrl/qcom/tlmm-test.c:44 | gpio |
| name | 模块参数 | tlmm_reg_name, charp, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pinctrl/qcom/tlmm-test.c:45 | name |
| ecc_size | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/chrome/chromeos_pstore.c:13 | ecc_size |
| log_poll_period_ms | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/chrome/cros_ec_debugfs.c:30 | log_poll_period_ms |
| queue_size | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/chrome/wilco_ec/event.c:103 | queue_size |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/cznic/turris-omnia-mcu-watchdog.c:22 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/cznic/turris-omnia-mcu-watchdog.c:26 | nowayout |
| tablet_mode_in_slate_state | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/surface/surface_aggregator_tabletsw.c:326 | tablet_mode_in_slate_state |
| mailled | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:308 | mailled |
| brightness | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:309 | brightness |
| threeg | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:310 | threeg |
| force_series | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:311 | force_series |
| force_caps | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:312 | force_caps |
| ec_raw_mode | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:313 | ec_raw_mode |
| cycle_gaming_thermal_profile | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:314 | cycle_gaming_thermal_profile |
| predator_v4 | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acer-wmi.c:315 | predator_v4 |
| kernelmode | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acerhdf.c:86 | kernelmode |
| fanon | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acerhdf.c:88 | fanon |
| fanoff | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acerhdf.c:90 | fanoff |
| verbose | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acerhdf.c:92 | verbose |
| list_supported | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acerhdf.c:94 | list_supported |
| interval | 模块参数 | &interval_ops, &interval, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/acerhdf.c:770 | interval |
| wapf | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:64 | wapf |
| wled_type | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:70 | wled_type |
| bled_type | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:75 | bled_type |
| wlan_status | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:86 | wlan_status |
| bluetooth_status | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:91 | bluetooth_status |
| wimax_status | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:96 | wimax_status |
| wwan_status | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:101 | wwan_status |
| als_status | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-laptop.c:106 | als_status |
| wapf | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-nb-wmi.c:43 | wapf |
| tablet_mode_sw | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-nb-wmi.c:47 | tablet_mode_sw |
| fnlock | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-tf103c-dock.c:32 | fnlock |
| fnlock_default | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/asus-wmi.c:53 | fnlock_default |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/compal-laptop.c:181 | force |
| hotplug_disabled | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/eeepc-laptop.c:47 | hotplug_disabled |
| hotplug_wireless | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/eeepc-wmi.c:41 | hotplug_wireless |
| use_alt_lcd_levels | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/fujitsu-laptop.c:1168 | use_alt_lcd_levels |
| disable_brightness_adjust | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/fujitsu-laptop.c:1170 | disable_brightness_adjust |
| temp_limits | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/gpd-pocket-fan.c:31 | temp_limits |
| hysteresis | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/gpd-pocket-fan.c:36 | hysteresis |
| speed_on_ac | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/gpd-pocket-fan.c:41 | speed_on_ac |
| invert | 模块参数 | hdaps_invert, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/hdaps.c:621 | invert |
| battery_reset | 模块参数 | bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/huawei-wmi.c:100 | battery_reset |
| report_brightness | 模块参数 | bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/huawei-wmi.c:103 | report_brightness |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/ibm_rtl.c:25 | force |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/ibm_rtl.c:29 | debug |
| fw_debug | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lg-laptop.c:39 | fw_debug |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/meegopad_anx7428.c:57 | force |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/msi-laptop.c:93 | force |
| auto_brightness | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/msi-laptop.c:97 | auto_brightness |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/nvidia-wmi-ec-backlight.c:16 | force |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/portwell-ec.c:63 | force |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/samsung-laptop.c:379 | force |
| debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/samsung-laptop.c:384 | debug |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/samsung-q10.c:21 | force |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:78 | debug |
| no_spic | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:83 | no_spic |
| compat | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:88 | compat |
| mask | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:93 | mask |
| camera | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:98 | camera |
| minor | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:105 | minor |
| kbd_backlight | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:112 | kbd_backlight |
| kbd_backlight_timeout | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/sony-laptop.c:119 | kbd_backlight_timeout |
| turn_on_panel_on_resume | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/toshiba_acpi.c:56 | turn_on_panel_on_resume |
| hci_hotkey_quickstart | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/toshiba_acpi.c:61 | hci_hotkey_quickstart |
| disable_hotkeys | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/toshiba_acpi.c:235 | disable_hotkeys |
| x3d_mode | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/x3d_vcache.c:27 | x3d_mode |
| enable_stb | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/pmc/mp1_stb.c:45 | enable_stb |
| dump_custom_stb | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/pmc/mp1_stb.c:49 | dump_custom_stb |
| disable_workarounds | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/pmc/pmc.c:89 | disable_workarounds |
| metrics_table_loop_ms | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/pmf/core.c:48 | metrics_table_loop_ms |
| force_load | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/pmf/core.c:53 | force_load |
| pb_actions_ms | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/pmf/tee-if.c:24 | pb_actions_ms |
| pb_side_load | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/amd/pmf/tee-if.c:26 | pb_side_load |
| force_rfkill | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/dell/dell-laptop.c:118 | force_rfkill |
| probe_i2c_addr | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/dell/dell-lis3lv02d.c:68 | probe_i2c_addr |
| auto_remove_rfkill | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/dell/dell-rbtn.c:487 | auto_remove_rfkill |
| allocation_floor | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/dell/dell_rbu.c:71 | allocation_floor |
| enable_5_button_array | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/intel/hid.c:30 | enable_5_button_array |
| enable_sw_tablet_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/intel/hid.c:36 | enable_sw_tablet_mode |
| force | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/intel/oaktrail.c:82 | force |
| warn_on_s0ix_failures | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/intel/pmc/core.c:1890 | warn_on_s0ix_failures |
| ltr_ignore_all_suspend | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/intel/pmc/core.c:1894 | ltr_ignore_all_suspend |
| no_bt_rfkill | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ideapad-laptop.c:198 | no_bt_rfkill |
| allow_v4_dytc | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ideapad-laptop.c:202 | allow_v4_dytc |
| hw_rfkill_switch | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ideapad-laptop.c:208 | hw_rfkill_switch |
| set_fn_lock_led | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ideapad-laptop.c:214 | set_fn_lock_led |
| ctrl_ps2_aux_port | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ideapad-laptop.c:220 | ctrl_ps2_aux_port |
| touchpad_ctrl_via_ec | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ideapad-laptop.c:226 | touchpad_ctrl_via_ec |
| ymc_ec_trigger | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ideapad-laptop.c:232 | ymc_ec_trigger |
| debug_support | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/think-lmi.c:27 | debug_support |
| experimental | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11783 | experimental |
| debug | 模块参数 | dbg_level, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11787 | debug |
| force_load | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11790 | force_load |
| fan_control | 模块参数 | fan_control_allowed, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11794 | fan_control |
| brightness_mode | 模块参数 | brightness_mode, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11798 | brightness_mode |
| brightness_enable | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11802 | brightness_enable |
| volume_mode | 模块参数 | volume_mode, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11807 | volume_mode |
| volume_capabilities | 模块参数 | volume_capabilities, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11811 | volume_capabilities |
| volume_control | 模块参数 | volume_control_allowed, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11815 | volume_control |
| software_mute | 模块参数 | software_mute_requested, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11819 | software_mute |
| index | 模块参数 | alsa_index, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11824 | index |
| id | 模块参数 | alsa_id, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11826 | id |
| enable | 模块参数 | alsa_enable, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11828 | enable |
| dbg_wlswemul | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11849 | dbg_wlswemul |
| wlsw_state | 模块参数 | tpacpi_wlsw_emulstate, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11851 | wlsw_state |
| dbg_bluetoothemul | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11855 | dbg_bluetoothemul |
| bluetooth_state | 模块参数 | tpacpi_bluetooth_emulstate, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11857 | bluetooth_state |
| dbg_wwanemul | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11861 | dbg_wwanemul |
| wwan_state | 模块参数 | tpacpi_wwan_emulstate, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11863 | wwan_state |
| dbg_uwbemul | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11867 | dbg_uwbemul |
| uwb_state | 模块参数 | tpacpi_uwb_emulstate, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11869 | uwb_state |
| profile_force | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/thinkpad_acpi.c:11874 | profile_force |
| force | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/platform/x86/lenovo/ymc.c:24 | force |
| debug | 模块参数 | pnp_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pnp/core.c:223 | debug |
| isapnp_disable | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pnp/isapnp/core.c:44 | isapnp_disable |
| isapnp_rdp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pnp/isapnp/core.c:46 | isapnp_rdp |
| isapnp_reset | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pnp/isapnp/core.c:48 | isapnp_reset |
| isapnp_verbose | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pnp/isapnp/core.c:50 | isapnp_verbose |
| no_current_sense_res | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/axp288_fuel_gauge.c:96 | no_current_sense_res |
| dt_monitored_battery_updates_nvm | 模块参数 | bq27xxx_dt_to_nvm, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/bq27xxx_battery.c:1108 | dt_monitored_battery_updates_nvm |
| poll_interval | 模块参数 | &param_ops_poll_interval, &poll_interval, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/bq27xxx_battery.c:1142 | poll_interval |
| F_ID | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/bq27xxx_battery_hdq.c:25 | F_ID |
| ignore_temperature_probe | 模块参数 | bool, 0660 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/cpcap-battery.c:144 | ignore_temperature_probe |
| probe_with_fwk_charge_control | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/cros_charge-control.c:245 | probe_with_fwk_charge_control |
| cache_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/ds2760_battery.c:35 | cache_time |
| pmod_enabled | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/ds2760_battery.c:39 | pmod_enabled |
| rated_capacity | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/ds2760_battery.c:43 | rated_capacity |
| current_accum | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/ds2760_battery.c:47 | current_accum |
| force_load | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/sbs-battery.c:1293 | force_load |
| cache_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/surface_battery.c:143 | cache_time |
| ac_online | 模块参数 | ac_online, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:720 | ac_online |
| usb_online | 模块参数 | usb_online, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:723 | usb_online |
| battery_status | 模块参数 | battery_status, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:726 | battery_status |
| battery_present | 模块参数 | battery_present, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:730 | battery_present |
| battery_technology | 模块参数 | battery_technology, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:734 | battery_technology |
| battery_health | 模块参数 | battery_health, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:738 | battery_health |
| battery_capacity | 模块参数 | battery_capacity, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:742 | battery_capacity |
| battery_voltage | 模块参数 | battery_voltage, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:745 | battery_voltage |
| battery_charge_counter | 模块参数 | battery_charge_counter, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:748 | battery_charge_counter |
| battery_current | 模块参数 | battery_current, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:752 | battery_current |
| battery_extension | 模块参数 | battery_extension, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/test_power.c:755 | battery_extension |
| allow_usb | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/power/supply/twl4030_charger.c:109 | allow_usb |
| clear_wait | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pps/clients/pps_parport.c:34 | clear_wait |
| delay | 模块参数 | send_delay, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/pps/generators/pps_gen_parport.c:33 | delay |
| timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ps3/ps3av.c:30 | timeout |
| firmware | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ptp/ptp_clockmatrix.c:36 | firmware |
| firmware | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ptp/ptp_fc3.c:36 | firmware |
| phase_snap_threshold | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ptp/ptp_idt82p33.c:34 | phase_snap_threshold |
| firmware | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ptp/ptp_idt82p33.c:39 | firmware |
| scan | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/rio-scan.c:1130 | scan |
| hdid | 模块参数 | int, &ids_num, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/rio.c:50 | hdid |
| cmbox | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/rio_cm.c:70 | cmbox |
| chstart | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/rio_cm.c:74 | chstart |
| dbg_level | 模块参数 | uint, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/rio_cm.c:80 | dbg_level |
| dma_timeout | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/rio_mport_cdev.c:91 | dma_timeout |
| dbg_level | 模块参数 | uint, S_IWUSR \| S_IWGRP \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/rio_mport_cdev.c:96 | dbg_level |
| dbg_level | 模块参数 | tsi_dbg_level, uint, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/tsi721.c:28 | dbg_level |
| pcie_mrrs | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/tsi721.c:33 | pcie_mrrs |
| mbox_sel | 模块参数 | byte, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/tsi721.c:37 | mbox_sel |
| dma_desc_per_channel | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/tsi721_dma.c:33 | dma_desc_per_channel |
| dma_txqueue_sz | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/tsi721_dma.c:38 | dma_txqueue_sz |
| dma_sel | 模块参数 | byte, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rapidio/devices/tsi721_dma.c:43 | dma_sel |
| max_nr_entries | 模块参数 | byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ras/amd/fmpm.c:140 | max_nr_entries |
| da8xx_fw_name | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/remoteproc/da8xx_remoteproc.c:24 | da8xx_fw_name |
| no_mailboxes | 模块参数 | no_mailboxes, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/remoteproc/imx_dsp_rproc.c:35 | no_mailboxes |
| auto_boot | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/remoteproc/ingenic_rproc.c:31 | auto_boot |
| use_acpi_alarm | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rtc/rtc-cmos.c:59 | use_acpi_alarm |
| wdt_margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rtc/rtc-ds1374.c:378 | wdt_margin |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rtc/rtc-ds1374.c:382 | nowayout |
| wdt_margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rtc/rtc-m41t80.c:636 | wdt_margin |
| wtsr_en | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rtc/rtc-max8997.c:22 | wtsr_en |
| smpl_en | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/rtc/rtc-max8997.c:26 | smpl_en |
| dasd | 模块参数 | charp, NULL, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/block/dasd_devmap.c:81 | dasd |
| eer_pages | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/block/dasd_eer.c:78 | eer_pages |
| queue_depth | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/block/dasd_genhd.c:26 | queue_depth |
| nr_hw_queues | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/block/dasd_genhd.c:29 | nr_hw_queues |
| nr_requests | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/block/scm_blk.c:32 | nr_requests |
| nr_requests_per_io | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/block/scm_blk.c:35 | nr_requests_per_io |
| cachesize | 模块参数 | hmcdrv_mod_cachesize, ulong, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/char/hmcdrv_mod.c:29 | cachesize |
| max_bufs | 模块参数 | mon_max_bufs, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/char/monwriter.c:314 | max_bufs |
| tubxcorrect | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/char/raw3270.c:93 | tubxcorrect |
| format | 模块参数 | bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/cio/cmf.c:87 | format |
| maxchannels | 模块参数 | cmb_area.num_channels, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/cio/cmf.c:403 | maxchannels |
| domain | 模块参数 | ap_domain_index, int, 0440 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/crypto/ap_bus.c:56 | domain |
| poll_thread | 模块参数 | ap_thread_flag, int, 0440 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/crypto/ap_bus.c:61 | poll_thread |
| apmask | 模块参数 | apm_str, charp, 0440 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/crypto/ap_bus.c:65 | apmask |
| aqmask | 模块参数 | aqm_str, charp, 0440 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/crypto/ap_bus.c:69 | aqmask |
| useirq | 模块参数 | ap_useirq, int, 0440 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/crypto/ap_bus.c:73 | useirq |
| msgpool_min_items | 模块参数 | ap_msg_pool_min_items, uint, 0440 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/crypto/ap_bus.c:125 | msgpool_min_items |
| mempool_threshold | 模块参数 | zcrypt_mempool_threshold, uint, 0440 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/crypto/zcrypt_api.c:55 | mempool_threshold |
| sender | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/net/smsgiucv_app.c:45 | sender |
| device | 模块参数 | init_device, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_aux.c:49 | device |
| dbfsize | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_dbf.c:23 | dbfsize |
| dbflevel | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_dbf.c:29 | dbflevel |
| no_auto_port_rescan | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_fc.c:33 | no_auto_port_rescan |
| port_scan_backoff | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_fc.c:38 | port_scan_backoff |
| port_scan_ratelimit | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_fc.c:43 | port_scan_ratelimit |
| ber_stop | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_fsf.c:33 | ber_stop |
| datarouter | 模块参数 | enable_multibuffer, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_qdio.c:20 | datarouter |
| queue_depth | 模块参数 | default_depth, uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_scsi.c:25 | queue_depth |
| dif | 模块参数 | enable_dif, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_scsi.c:29 | dif |
| dix | 模块参数 | zfcp_experimental_dix, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_scsi.c:33 | dix |
| allow_lun_scan | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/scsi/zfcp_scsi.c:37 | allow_lun_scan |
| no_auto | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/s390/virtio/virtio_ccw.c:1240 | no_auto |
| sol_compat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/sbus/char/display7seg.c:46 | sol_compat |
| dax_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/sbus/char/oradax.c:236 | dax_debug |
| use_msi | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/3w-9xxx.c:117 | use_msi |
| use_msi | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/3w-sas.c:89 | use_msi |
| scsiid | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:349 | scsiid |
| reconnect | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:353 | reconnect |
| parity | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:357 | parity |
| sync | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:361 | sync |
| delay | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:365 | delay |
| exttrans | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:369 | exttrans |
| aha152x | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:373 | aha152x |
| aha152x1 | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha152x.c:377 | aha152x1 |
| isapnp | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha1542.c:31 | isapnp |
| bus_on | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha1542.c:40 | bus_on |
| bus_off | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha1542.c:45 | bus_off |
| dma_speed | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aha1542.c:50 | dma_speed |
| am53c974_debug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/am53c974.c:538 | am53c974_debug |
| am53c974_fenab | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/am53c974.c:541 | am53c974_fenab |
| setup_can_queue | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/atari_scsi.c:148 | setup_can_queue |
| setup_cmd_per_lun | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/atari_scsi.c:150 | setup_cmd_per_lun |
| setup_sg_tablesize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/atari_scsi.c:152 | setup_sg_tablesize |
| setup_hostid | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/atari_scsi.c:154 | setup_hostid |
| setup_toshiba_delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/atari_scsi.c:156 | setup_toshiba_delay |
| BusLogic | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/BusLogic.c:85 | BusLogic |
| init | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:48 | init |
| timeout_move | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:53 | timeout_move |
| timeout_init | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:58 | timeout_init |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:63 | verbose |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:67 | debug |
| dt_id | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:73 | dt_id |
| dt_lun | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:74 | dt_lun |
| vendor_firsts | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:79 | vendor_firsts |
| vendor_counts | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ch.c:80 | vendor_counts |
| safe | 模块参数 | use_safe_settings, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/dc395x.c:474 | safe |
| adapter_id | 模块参数 | cfg_data[CFG_ADAPTER_ID].value, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/dc395x.c:478 | adapter_id |
| max_speed | 模块参数 | cfg_data[CFG_MAX_SPEED].value, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/dc395x.c:481 | max_speed |
| dev_mode | 模块参数 | cfg_data[CFG_DEV_MODE].value, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/dc395x.c:484 | dev_mode |
| adapter_mode | 模块参数 | cfg_data[CFG_ADAPTER_MODE].value, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/dc395x.c:487 | adapter_mode |
| tags | 模块参数 | cfg_data[CFG_TAGS].value, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/dc395x.c:490 | tags |
| reset_delay | 模块参数 | cfg_data[CFG_RESET_DELAY].value, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/dc395x.c:493 | reset_delay |
| esp_bus_reset_settle | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esp_scsi.c:2760 | esp_bus_reset_settle |
| esp_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esp_scsi.c:2764 | esp_debug |
| ncr_5380 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/g_NCR5380.c:94 | ncr_5380 |
| ncr_53c400 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/g_NCR5380.c:95 | ncr_53c400 |
| ncr_53c400a | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/g_NCR5380.c:96 | ncr_53c400a |
| dtc_3181e | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/g_NCR5380.c:97 | dtc_3181e |
| hp_c2502 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/g_NCR5380.c:98 | hp_c2502 |
| card | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/g_NCR5380.c:109 | card |
| eh_deadline | 模块参数 | shost_eh_deadline, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/hosts.c:49 | eh_deadline |
| hpsa_simple_mode | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/hpsa.c:88 | hpsa_simple_mode |
| mode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/imm.c:59 | mode |
| max_speed | 模块参数 | ipr_max_speed, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:191 | max_speed |
| log_level | 模块参数 | ipr_log_level, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:193 | log_level |
| fastfail | 模块参数 | ipr_fastfail, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:195 | fastfail |
| transop_timeout | 模块参数 | ipr_transop_timeout, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:197 | transop_timeout |
| debug | 模块参数 | ipr_debug, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:199 | debug |
| dual_ioa_raid | 模块参数 | ipr_dual_ioa_raid, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:201 | dual_ioa_raid |
| max_devs | 模块参数 | ipr_max_devs, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:203 | max_devs |
| number_of_msix | 模块参数 | ipr_number_of_msix, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:206 | number_of_msix |
| fast_reboot | 模块参数 | ipr_fast_reboot, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ipr.c:208 | fast_reboot |
| ips | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ips.c:204 | ips |
| max_lun | 模块参数 | iscsi_max_lun, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/iscsi_tcp.c:53 | max_lun |
| recv_from_iscsi_q | 模块参数 | iscsi_recv_from_iscsi_q, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/iscsi_tcp.c:56 | recv_from_iscsi_q |
| debug_iscsi_tcp | 模块参数 | iscsi_sw_tcp_dbg, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/iscsi_tcp.c:60 | debug_iscsi_tcp |
| debug_libiscsi_conn | 模块参数 | iscsi_dbg_lib_conn, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/libiscsi.c:33 | debug_libiscsi_conn |
| debug_libiscsi_session | 模块参数 | iscsi_dbg_lib_session, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/libiscsi.c:40 | debug_libiscsi_session |
| debug_libiscsi_eh | 模块参数 | iscsi_dbg_lib_eh, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/libiscsi.c:47 | debug_libiscsi_eh |
| debug_libiscsi_tcp | 模块参数 | iscsi_dbg_libtcp, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/libiscsi_tcp.c:46 | debug_libiscsi_tcp |
| setup_can_queue | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mac_scsi.c:55 | setup_can_queue |
| setup_cmd_per_lun | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mac_scsi.c:57 | setup_cmd_per_lun |
| setup_sg_tablesize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mac_scsi.c:59 | setup_sg_tablesize |
| setup_use_pdma | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mac_scsi.c:61 | setup_use_pdma |
| setup_hostid | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mac_scsi.c:63 | setup_hostid |
| setup_toshiba_delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mac_scsi.c:65 | setup_toshiba_delay |
| max_cmd_per_lun | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid.c:67 | max_cmd_per_lun |
| max_sectors_per_io | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid.c:71 | max_sectors_per_io |
| max_mbox_busy_wait | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid.c:76 | max_mbox_busy_wait |
| sync_rate | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mesh.c:67 | sync_rate |
| sync_targets | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mesh.c:69 | sync_targets |
| resel_targets | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mesh.c:71 | resel_targets |
| debug_targets | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mesh.c:73 | debug_targets |
| init_reset_delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mesh.c:75 | init_reset_delay |
| disconnect_mask | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/NCR5380.c:132 | disconnect_mask |
| ncr53c8xx | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ncr53c8xx.c:8058 | ncr53c8xx |
| log_level | 模块参数 | pmcraid_log_level, uint, (S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pmcraid.c:77 | log_level |
| debug | 模块参数 | pmcraid_debug_log, uint, (S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pmcraid.c:83 | debug |
| disable_aen | 模块参数 | pmcraid_disable_aen, uint, (S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pmcraid.c:88 | disable_aen |
| mode | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ppa.c:49 | mode |
| qla1280 | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla1280.c:474 | qla1280 |
| scsi_logging_level | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi.c:1015 | scsi_logging_level |
| add_host | 模块参数 | sdebug_add_host, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7306 | add_host |
| ato | 模块参数 | sdebug_ato, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7307 | ato |
| cdb_len | 模块参数 | sdebug_cdb_len, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7308 | cdb_len |
| clustering | 模块参数 | sdebug_clustering, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7309 | clustering |
| delay | 模块参数 | sdebug_jdelay, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7310 | delay |
| dev_size_mb | 模块参数 | sdebug_dev_size_mb, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7311 | dev_size_mb |
| dif | 模块参数 | sdebug_dif, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7312 | dif |
| dix | 模块参数 | sdebug_dix, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7313 | dix |
| dsense | 模块参数 | sdebug_dsense, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7314 | dsense |
| every_nth | 模块参数 | sdebug_every_nth, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7315 | every_nth |
| fake_rw | 模块参数 | sdebug_fake_rw, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7316 | fake_rw |
| guard | 模块参数 | sdebug_guard, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7317 | guard |
| host_lock | 模块参数 | sdebug_host_lock, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7318 | host_lock |
| host_max_queue | 模块参数 | sdebug_host_max_queue, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7319 | host_max_queue |
| lbprz | 模块参数 | sdebug_lbprz, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7326 | lbprz |
| lbpu | 模块参数 | sdebug_lbpu, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7327 | lbpu |
| lbpws | 模块参数 | sdebug_lbpws, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7328 | lbpws |
| lbpws10 | 模块参数 | sdebug_lbpws10, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7329 | lbpws10 |
| atomic_wr | 模块参数 | sdebug_atomic_wr, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7330 | atomic_wr |
| lowest_aligned | 模块参数 | sdebug_lowest_aligned, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7331 | lowest_aligned |
| lun_format | 模块参数 | sdebug_lun_am_i, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7332 | lun_format |
| max_luns | 模块参数 | sdebug_max_luns, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7333 | max_luns |
| max_queue | 模块参数 | sdebug_max_queue, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7334 | max_queue |
| medium_error_count | 模块参数 | sdebug_medium_error_count, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7335 | medium_error_count |
| medium_error_start | 模块参数 | sdebug_medium_error_start, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7337 | medium_error_start |
| ndelay | 模块参数 | sdebug_ndelay, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7339 | ndelay |
| no_lun_0 | 模块参数 | sdebug_no_lun_0, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7340 | no_lun_0 |
| no_rwlock | 模块参数 | sdebug_no_rwlock, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7341 | no_rwlock |
| no_uld | 模块参数 | sdebug_no_uld, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7342 | no_uld |
| num_parts | 模块参数 | sdebug_num_parts, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7343 | num_parts |
| num_tgts | 模块参数 | sdebug_num_tgts, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7344 | num_tgts |
| opt_blks | 模块参数 | sdebug_opt_blks, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7345 | opt_blks |
| opt_xferlen_exp | 模块参数 | sdebug_opt_xferlen_exp, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7346 | opt_xferlen_exp |
| opts | 模块参数 | sdebug_opts, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7347 | opts |
| per_host_store | 模块参数 | sdebug_per_host_store, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7348 | per_host_store |
| physblk_exp | 模块参数 | sdebug_physblk_exp, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7350 | physblk_exp |
| ptype | 模块参数 | sdebug_ptype, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7351 | ptype |
| random | 模块参数 | sdebug_random, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7352 | random |
| removable | 模块参数 | sdebug_removable, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7353 | removable |
| scsi_level | 模块参数 | sdebug_scsi_level, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7354 | scsi_level |
| sector_size | 模块参数 | sdebug_sector_size, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7355 | sector_size |
| statistics | 模块参数 | sdebug_statistics, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7356 | statistics |
| strict | 模块参数 | sdebug_strict, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7357 | strict |
| submit_queues | 模块参数 | submit_queues, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7358 | submit_queues |
| poll_queues | 模块参数 | poll_queues, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7359 | poll_queues |
| tur_ms_to_ready | 模块参数 | sdeb_tur_ms_to_ready, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7360 | tur_ms_to_ready |
| unmap_alignment | 模块参数 | sdebug_unmap_alignment, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7361 | unmap_alignment |
| unmap_granularity | 模块参数 | sdebug_unmap_granularity, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7362 | unmap_granularity |
| unmap_max_blocks | 模块参数 | sdebug_unmap_max_blocks, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7363 | unmap_max_blocks |
| unmap_max_desc | 模块参数 | sdebug_unmap_max_desc, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7364 | unmap_max_desc |
| atomic_wr_max_length | 模块参数 | sdebug_atomic_wr_max_length, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7365 | atomic_wr_max_length |
| atomic_wr_align | 模块参数 | sdebug_atomic_wr_align, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7366 | atomic_wr_align |
| atomic_wr_gran | 模块参数 | sdebug_atomic_wr_gran, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7367 | atomic_wr_gran |
| atomic_wr_max_length_bndry | 模块参数 | sdebug_atomic_wr_max_length_bndry, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7368 | atomic_wr_max_length_bndry |
| atomic_wr_max_bndry | 模块参数 | sdebug_atomic_wr_max_bndry, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7369 | atomic_wr_max_bndry |
| uuid_ctl | 模块参数 | sdebug_uuid_ctl, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7370 | uuid_ctl |
| virtual_gb | 模块参数 | sdebug_virtual_gb, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7371 | virtual_gb |
| vpd_use_hostno | 模块参数 | sdebug_vpd_use_hostno, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7372 | vpd_use_hostno |
| wp | 模块参数 | sdebug_wp, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7374 | wp |
| write_same_length | 模块参数 | sdebug_write_same_length, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7375 | write_same_length |
| zbc | 模块参数 | sdeb_zbc_model_s, charp, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7377 | zbc |
| zone_cap_mb | 模块参数 | sdeb_zbc_zone_cap_mb, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7378 | zone_cap_mb |
| zone_max_open | 模块参数 | sdeb_zbc_max_open, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7379 | zone_max_open |
| zone_nr_conv | 模块参数 | sdeb_zbc_nr_conv, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7380 | zone_nr_conv |
| zone_size_mb | 模块参数 | sdeb_zbc_zone_size_mb, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7381 | zone_size_mb |
| allow_restart | 模块参数 | sdebug_allow_restart, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_debug.c:7382 | allow_restart |
| default_dev_flags | 模块参数 | scsi_default_dev_flags, ullong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_devinfo.c:729 | default_dev_flags |
| max_luns | 模块参数 | max_scsi_luns, ullong, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_scan.c:90 | max_luns |
| inq_timeout | 模块参数 | scsi_inq_timeout, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_scan.c:110 | inq_timeout |
| dev_loss_tmo | 模块参数 | fc_dev_loss_tmo, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_transport_fc.c:54 | dev_loss_tmo |
| debug_session | 模块参数 | dbg_session, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_transport_iscsi.c:42 | debug_session |
| debug_conn | 模块参数 | dbg_conn, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/scsi_transport_iscsi.c:50 | debug_conn |
| scatter_elem_sz | 模块参数 | scatter_elem_sz, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sg.c:1623 | scatter_elem_sz |
| allow_dio | 模块参数 | sg_allow_dio, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sg.c:1624 | allow_dio |
| def_reserved_size | 模块参数 | &def_reserved_size_ops, &def_reserved_size, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sg.c:1650 | def_reserved_size |
| sim710 | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sim710.c:42 | sim710 |
| xa_test | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sr_ioctl.c:34 | xa_test |
| buffer_kbs | 模块参数 | buffer_kbs, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/st.c:104 | buffer_kbs |
| max_sg_segs | 模块参数 | max_sg_segs, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/st.c:106 | max_sg_segs |
| try_direct_io | 模块参数 | try_direct_io, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/st.c:108 | try_direct_io |
| debug_flag | 模块参数 | debug_flag, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/st.c:110 | debug_flag |
| try_rdio | 模块参数 | try_rdio, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/st.c:115 | try_rdio |
| try_wdio | 模块参数 | try_wdio, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/st.c:117 | try_wdio |
| msi | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/stex.c:371 | msi |
| logging_level | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/storvsc_drv.c:159 | logging_level |
| storvsc_ringbuffer_size | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/storvsc_drv.c:348 | storvsc_ringbuffer_size |
| storvsc_max_hw_queues | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/storvsc_drv.c:351 | storvsc_max_hw_queues |
| storvsc_vcpus_per_sub_channel | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/storvsc_drv.c:354 | storvsc_vcpus_per_sub_channel |
| ring_avail_percent_lowater | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/storvsc_drv.c:358 | ring_avail_percent_lowater |
| setup_can_queue | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sun3_scsi.c:144 | setup_can_queue |
| setup_cmd_per_lun | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sun3_scsi.c:146 | setup_cmd_per_lun |
| setup_sg_tablesize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sun3_scsi.c:148 | setup_sg_tablesize |
| setup_hostid | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sun3_scsi.c:150 | setup_hostid |
| virtscsi_poll_queues | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/virtio_scsi.c:40 | virtscsi_poll_queues |
| ring_pages | 模块参数 | pvscsi_ring_pages, int, PVSCSI_RW | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/vmw_pvscsi.c:113 | ring_pages |
| msg_ring_pages | 模块参数 | pvscsi_msg_ring_pages, int, PVSCSI_RW | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/vmw_pvscsi.c:120 | msg_ring_pages |
| cmd_per_lun | 模块参数 | pvscsi_cmd_per_lun, int, PVSCSI_RW | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/vmw_pvscsi.c:124 | cmd_per_lun |
| disable_msi | 模块参数 | pvscsi_disable_msi, bool, PVSCSI_RW | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/vmw_pvscsi.c:128 | disable_msi |
| disable_msix | 模块参数 | pvscsi_disable_msix, bool, PVSCSI_RW | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/vmw_pvscsi.c:131 | disable_msix |
| use_msg | 模块参数 | pvscsi_use_msg, bool, PVSCSI_RW | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/vmw_pvscsi.c:134 | use_msg |
| use_req_threshold | 模块参数 | pvscsi_use_req_threshold, bool, PVSCSI_RW | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/vmw_pvscsi.c:137 | use_req_threshold |
| setup_strings | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/wd33c93.c:161 | setup_strings |
| aac_sync_mode | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:247 | aac_sync_mode |
| aac_convert_sgl | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:250 | aac_convert_sgl |
| nondasd | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:253 | nondasd |
| cache | 模块参数 | aac_cache, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:256 | cache |
| dacmode | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:261 | dacmode |
| commit | 模块参数 | aac_commit, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:264 | commit |
| msi | 模块参数 | aac_msi, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:269 | msi |
| startup_timeout | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:272 | startup_timeout |
| aif_timeout | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:277 | aif_timeout |
| aac_fib_dump | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:284 | aac_fib_dump |
| numacb | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:288 | numacb |
| acbsize | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:294 | acbsize |
| update_interval | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:300 | update_interval |
| check_interval | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:305 | check_interval |
| check_reset | 模块参数 | aac_check_reset, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:310 | check_reset |
| expose_physicals | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:316 | expose_physicals |
| reset_devices | 模块参数 | aac_reset_devices, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:321 | reset_devices |
| wwn | 模块参数 | aac_wwn, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aacraid/aachba.c:325 | wwn |
| aic79xx | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aic7xxx/aic79xx_osm.c:323 | aic79xx |
| aic7xxx | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aic7xxx/aic7xxx_osm.c:334 | aic7xxx |
| max_devs | 模块参数 | max_devs, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aic94xx/aic94xx_hwi.c:476 | max_devs |
| max_cmnds | 模块参数 | max_cmnds, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aic94xx/aic94xx_hwi.c:482 | max_cmnds |
| use_msi | 模块参数 | use_msi, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/aic94xx/aic94xx_init.c:31 | use_msi |
| msix_enable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arcmsr/arcmsr_hba.c:78 | msix_enable |
| msi_enable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arcmsr/arcmsr_hba.c:82 | msi_enable |
| host_can_queue | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arcmsr/arcmsr_hba.c:86 | host_can_queue |
| cmd_per_lun | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arcmsr/arcmsr_hba.c:90 | cmd_per_lun |
| dma_mask_64 | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arcmsr/arcmsr_hba.c:94 | dma_mask_64 |
| set_date_time | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arcmsr/arcmsr_hba.c:98 | set_date_time |
| cmd_timeout | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arcmsr/arcmsr_hba.c:102 | cmd_timeout |
| term | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arm/cumana_2.c:522 | term |
| term | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arm/eesox.c:644 | term |
| level_mask | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arm/fas216.c:99 | level_mask |
| term | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/arm/powertec.c:450 | term |
| be_iopoll_budget | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/be2iscsi/be_main.c:62 | be_iopoll_budget |
| enable_msix | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/be2iscsi/be_main.c:63 | enable_msix |
| be_max_phys_size | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/be2iscsi/be_main.c:64 | be_max_phys_size |
| beiscsi_##_name | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/be2iscsi/be_main.c:136 | beiscsi_##_name |
| os_name | 模块参数 | charp, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:82 | os_name |
| os_patch | 模块参数 | charp, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:84 | os_patch |
| host_name | 模块参数 | charp, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:86 | host_name |
| num_rports | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:88 | num_rports |
| num_ios | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:91 | num_ios |
| num_tms | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:93 | num_tms |
| num_fcxps | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:95 | num_fcxps |
| num_ufbufs | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:97 | num_ufbufs |
| reqq_size | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:100 | reqq_size |
| rspq_size | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:103 | rspq_size |
| num_sgpgs | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:106 | num_sgpgs |
| rport_del_timeout | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:108 | rport_del_timeout |
| bfa_lun_queue_depth | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:111 | bfa_lun_queue_depth |
| bfa_io_max_sge | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:113 | bfa_io_max_sge |
| bfa_log_level | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:115 | bfa_log_level |
| ioc_auto_recover | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:118 | ioc_auto_recover |
| bfa_linkup_delay | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:121 | bfa_linkup_delay |
| msix_disable_cb | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:125 | msix_disable_cb |
| msix_disable_ct | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:127 | msix_disable_ct |
| fdmi_enable | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:129 | fdmi_enable |
| pcie_max_read_reqsz | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:132 | pcie_max_read_reqsz |
| bfa_debugfs_enable | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:135 | bfa_debugfs_enable |
| max_xfer_size | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:138 | max_xfer_size |
| max_rport_logins | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bfa/bfad.c:141 | max_rport_logins |
| debug_logging | 模块参数 | bnx2fc_debug_level, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2fc/bnx2fc_fcoe.c:102 | debug_logging |
| devloss_tmo | 模块参数 | bnx2fc_devloss_tmo, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2fc/bnx2fc_fcoe.c:114 | devloss_tmo |
| max_luns | 模块参数 | bnx2fc_max_luns, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2fc/bnx2fc_fcoe.c:119 | max_luns |
| queue_depth | 模块参数 | bnx2fc_queue_depth, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2fc/bnx2fc_fcoe.c:124 | queue_depth |
| log_fka | 模块参数 | bnx2fc_log_fka, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2fc/bnx2fc_fcoe.c:129 | log_fka |
| event_coal_min | 模块参数 | int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2i/bnx2i_init.c:42 | event_coal_min |
| event_coal_div | 模块参数 | int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2i/bnx2i_init.c:46 | event_coal_div |
| en_tcp_dack | 模块参数 | int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2i/bnx2i_init.c:50 | en_tcp_dack |
| error_mask1 | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2i/bnx2i_init.c:54 | error_mask1 |
| error_mask2 | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2i/bnx2i_init.c:58 | error_mask2 |
| sq_size | 模块参数 | int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2i/bnx2i_init.c:62 | sq_size |
| rq_size | 模块参数 | int, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/bnx2i/bnx2i_init.c:66 | rq_size |
| dbg_level | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/libcxgbi.c:53 | dbg_level |
| dbg_level | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb3i/cxgb3i.c:47 | dbg_level |
| cxgb3i_rcv_win | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb3i/cxgb3i.c:51 | cxgb3i_rcv_win |
| cxgb3i_snd_win | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb3i/cxgb3i.c:55 | cxgb3i_snd_win |
| cxgb3i_rx_credit_thres | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb3i/cxgb3i.c:59 | cxgb3i_rx_credit_thres |
| cxgb3i_max_connect | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb3i/cxgb3i.c:64 | cxgb3i_max_connect |
| cxgb3i_sport_base | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb3i/cxgb3i.c:68 | cxgb3i_sport_base |
| dbg_level | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb4i/cxgb4i.c:57 | dbg_level |
| cxgb4i_rcv_win | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb4i/cxgb4i.c:62 | cxgb4i_rcv_win |
| cxgb4i_snd_win | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb4i/cxgb4i.c:67 | cxgb4i_snd_win |
| cxgb4i_rx_credit_thres | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb4i/cxgb4i.c:71 | cxgb4i_rx_credit_thres |
| cxgb4i_max_connect | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb4i/cxgb4i.c:76 | cxgb4i_max_connect |
| cxgb4i_sport_base | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/cxgbi/cxgb4i/cxgb4i.c:80 | cxgb4i_sport_base |
| optimize_stpg | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/device_handler/scsi_dh_alua.c:54 | optimize_stpg |
| rdac_logging | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/device_handler/scsi_dh_rdac.c:245 | rdac_logging |
| logmask | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/elx/efct/efct_driver.c:16 | logmask |
| event_log_level | 模块参数 | long, S_IRUGO \| S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_log.c:68 | event_log_level |
| sgl_page_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:257 | sgl_page_size |
| num_sg_lists | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:265 | num_sg_lists |
| sg_tablesize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:270 | sg_tablesize |
| num_requests | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:275 | num_requests |
| num_ae_requests | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:280 | num_ae_requests |
| cmd_per_lun | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:285 | cmd_per_lun |
| can_queue | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:291 | can_queue |
| esas2r_max_sectors | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:296 | esas2r_max_sectors |
| interrupt_mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/esas2r/esas2r_main.c:302 | interrupt_mode |
| ddp_min | 模块参数 | fcoe_ddp_min, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fcoe/fcoe.c:46 | ddp_min |
| debug_logging | 模块参数 | fcoe_debug_logging, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fcoe/fcoe.c:51 | debug_logging |
| e_d_tov | 模块参数 | fcoe_e_d_tov, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fcoe/fcoe.c:55 | e_d_tov |
| r_a_tov | 模块参数 | fcoe_r_a_tov, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fcoe/fcoe.c:59 | r_a_tov |
| fcf_dev_loss_tmo | 模块参数 | fcoe_fcf_dev_loss_tmo, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fcoe/fcoe_sysfs.c:34 | fcf_dev_loss_tmo |
| debug_logging | 模块参数 | libfcoe_debug_logging, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fcoe/fcoe_transport.c:40 | debug_logging |
| fnic_log_level | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:65 | fnic_log_level |
| fnic_fdmi_support | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:69 | fnic_fdmi_support |
| fnic_tgt_id_binding | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:73 | fnic_tgt_id_binding |
| io_completions | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:78 | io_completions |
| fnic_trace_max_pages | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:82 | fnic_trace_max_pages |
| fnic_fc_trace_max_pages | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:87 | fnic_fc_trace_max_pages |
| fnic_max_qdepth | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:92 | fnic_max_qdepth |
| pc_rscn_handling_feature_flag | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/fnic/fnic_main.c:96 | pc_rscn_handling_feature_flag |
| debugfs_enable | 模块参数 | hisi_sas_debugfs_enable, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/hisi_sas/hisi_sas_main.c:2660 | debugfs_enable |
| debugfs_dump_count | 模块参数 | hisi_sas_debugfs_dump_count, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/hisi_sas/hisi_sas_main.c:2665 | debugfs_dump_count |
| prot_mask | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:601 | prot_mask |
| experimental_iopoll_q_cnt | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:606 | experimental_iopoll_q_cnt |
| intr_conv | 模块参数 | hisi_sas_intr_conv, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/hisi_sas/hisi_sas_v3_hw.c:5324 | intr_conv |
| mq | 模块参数 | mq_enabled, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:61 | mq |
| scsi_host_queues | 模块参数 | nr_scsi_hw_queues, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:64 | scsi_host_queues |
| scsi_hw_channels | 模块参数 | nr_scsi_channels, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:67 | scsi_hw_channels |
| mig_channels_only | 模块参数 | mig_channels_only, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:70 | mig_channels_only |
| mig_no_less_channels | 模块参数 | mig_no_less_channels, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:73 | mig_no_less_channels |
| init_timeout | 模块参数 | init_timeout, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:77 | init_timeout |
| default_timeout | 模块参数 | default_timeout, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:80 | default_timeout |
| max_requests | 模块参数 | max_requests, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:84 | max_requests |
| max_sectors | 模块参数 | max_sectors, ushort, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:87 | max_sectors |
| scsi_qdepth | 模块参数 | scsi_qdepth, ushort, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:90 | scsi_qdepth |
| max_lun | 模块参数 | max_lun, ullong, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:93 | max_lun |
| max_targets | 模块参数 | max_targets, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:96 | max_targets |
| disc_threads | 模块参数 | disc_threads, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:99 | disc_threads |
| debug | 模块参数 | ibmvfc_debug, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:102 | debug |
| log_level | 模块参数 | log_level, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:105 | log_level |
| cls3_error | 模块参数 | cls3_error, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvfc.c:108 | cls3_error |
| max_id | 模块参数 | max_id, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvscsi.c:96 | max_id |
| max_channel | 模块参数 | max_channel, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvscsi.c:98 | max_channel |
| init_timeout | 模块参数 | init_timeout, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvscsi.c:100 | init_timeout |
| max_requests | 模块参数 | max_requests, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvscsi.c:102 | max_requests |
| fast_fail | 模块参数 | fast_fail, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvscsi.c:104 | fast_fail |
| client_reserve | 模块参数 | client_reserve, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/ibmvscsi/ibmvscsi.c:106 | client_reserve |
| no_outbound_task_to | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:95 | no_outbound_task_to |
| ssp_max_occ_to | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:99 | ssp_max_occ_to |
| stp_max_occ_to | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:103 | stp_max_occ_to |
| ssp_inactive_to | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:107 | ssp_inactive_to |
| stp_inactive_to | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:111 | stp_inactive_to |
| phy_gen | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:115 | phy_gen |
| max_concurr_spinup | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:119 | max_concurr_spinup |
| cable_selection_override | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/isci/init.c:123 | cable_selection_override |
| debug_logging | 模块参数 | fc_debug_logging, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/libfc/fc_libfc.c:24 | debug_logging |
| lpfc_enable_nvmet | 模块参数 | ullong, &lpfc_enable_nvmet_cnt, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:3704 | lpfc_enable_nvmet |
| lpfc_poll | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:3708 | lpfc_poll |
| lpfc_no_hba_reset | 模块参数 | ulong, &lpfc_no_hba_reset_cnt, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:3719 | lpfc_no_hba_reset |
| lpfc_nodev_tmo | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:3838 | lpfc_nodev_tmo |
| lpfc_devloss_tmo | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:3989 | lpfc_devloss_tmo |
| lpfc_tgt_queue_depth | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:4100 | lpfc_tgt_queue_depth |
| lpfc_restrict_login | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:4177 | lpfc_restrict_login |
| lpfc_link_speed | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:4527 | lpfc_link_speed |
| lpfc_aer_support | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:4591 | lpfc_aer_support |
| lpfc_req_fw_upgrade | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:4822 | lpfc_req_fw_upgrade |
| lpfc_force_rscn | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:4889 | lpfc_force_rscn |
| lpfc_fcp_imax | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:4987 | lpfc_fcp_imax |
| lpfc_cq_max_proc_limit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:5091 | lpfc_cq_max_proc_limit |
| lpfc_fcp_cpu_map | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:5281 | lpfc_fcp_cpu_map |
| lpfc_irq_chann | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:5708 | lpfc_irq_chann |
| lpfc_sg_seg_cnt | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:5916 | lpfc_sg_seg_cnt |
| lpfc_fabric_cgn_frequency | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:6067 | lpfc_fabric_cgn_frequency |
| lpfc_acqe_cgn_frequency | 模块参数 | byte, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:6071 | lpfc_acqe_cgn_frequency |
| lpfc_use_cgn_signal | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_attr.c:6075 | lpfc_use_cgn_signal |
| lpfc_debugfs_enable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_debugfs.c:92 | lpfc_debugfs_enable |
| lpfc_debugfs_max_disc_trc | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_debugfs.c:97 | lpfc_debugfs_max_disc_trc |
| lpfc_debugfs_max_slow_ring_trc | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_debugfs.c:103 | lpfc_debugfs_max_slow_ring_trc |
| lpfc_debugfs_max_nvmeio_trc | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_debugfs.c:109 | lpfc_debugfs_max_nvmeio_trc |
| lpfc_debugfs_mask_disc_trc | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/lpfc/lpfc_debugfs.c:114 | lpfc_debugfs_mask_disc_trc |
| unconf_disks | 模块参数 | megaraid_expose_unconf_disks, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_mbox.c:150 | unconf_disks |
| busy_wait | 模块参数 | max_mbox_busy_wait, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_mbox.c:158 | busy_wait |
| max_sectors | 模块参数 | megaraid_max_sectors, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_mbox.c:166 | max_sectors |
| cmd_per_lun | 模块参数 | megaraid_cmd_per_lun, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_mbox.c:174 | cmd_per_lun |
| fast_load | 模块参数 | megaraid_fast_load, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_mbox.c:185 | fast_load |
| debug_level | 模块参数 | mraid_debug_level, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_mbox.c:196 | debug_level |
| dlevel | 模块参数 | dbglevel, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_mm.c:50 | dlevel |
| max_sectors | 模块参数 | max_sectors, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:55 | max_sectors |
| msix_disable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:60 | msix_disable |
| msix_vectors | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:64 | msix_vectors |
| allow_vf_ioctls | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:68 | allow_vf_ioctls |
| throttlequeuedepth | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:72 | throttlequeuedepth |
| resetwaittime | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:77 | resetwaittime |
| smp_affinity_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:81 | smp_affinity_enable |
| rdpq_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:85 | rdpq_enable |
| dual_qdepth_disable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:89 | dual_qdepth_disable |
| scmd_timeout | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:93 | scmd_timeout |
| perf_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:97 | perf_mode |
| event_log_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:109 | event_log_level |
| enable_sdev_max_qd | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:113 | enable_sdev_max_qd |
| poll_queues | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:117 | poll_queues |
| host_tagset_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_base.c:126 | host_tagset_enable |
| lb_pending_cmds | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/megaraid/megaraid_sas_fp.c:49 | lb_pending_cmds |
| poll_queues | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpi3mr/mpi3mr_fw.c:22 | poll_queues |
| prot_mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpi3mr/mpi3mr_os.c:27 | prot_mask |
| prot_guard_mask | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpi3mr/mpi3mr_os.c:31 | prot_guard_mask |
| logging_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpi3mr/mpi3mr_os.c:34 | logging_level |
| max_sgl_entries | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpi3mr/mpi3mr_os.c:38 | max_sgl_entries |
| max_queue_depth | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:76 | max_queue_depth |
| max_sgl_entries | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:80 | max_sgl_entries |
| msix_disable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:84 | msix_disable |
| smp_affinity_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:88 | smp_affinity_enable |
| max_msix_vectors | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:92 | max_msix_vectors |
| irqpoll_weight | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:97 | irqpoll_weight |
| perf_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:106 | perf_mode |
| poll_queues | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_base.c:119 | poll_queues |
| max_sectors | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:115 | max_sectors |
| missing_delay | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:120 | missing_delay |
| max_lun | 模块参数 | ullong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:126 | max_lun |
| hbas_to_enumerate | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:130 | hbas_to_enumerate |
| diag_buffer_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:144 | diag_buffer_enable |
| disable_discovery | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:148 | disable_discovery |
| prot_mask | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:154 | prot_mask |
| enable_sdev_max_qd | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:158 | enable_sdev_max_qd |
| multipath_on_hba | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:163 | multipath_on_hba |
| host_tagset_enable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/mpt3sas/mpt3sas_scsih.c:172 | host_tagset_enable |
| host_id | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/aha152x_stub.c:71 | host_id |
| reconnect | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/aha152x_stub.c:72 | reconnect |
| parity | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/aha152x_stub.c:73 | parity |
| synchronous | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/aha152x_stub.c:74 | synchronous |
| reset_delay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/aha152x_stub.c:75 | reset_delay |
| ext_trans | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/aha152x_stub.c:76 | ext_trans |
| nsp_burst_mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/nsp_cs.c:65 | nsp_burst_mode |
| free_ports | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pcmcia/nsp_cs.c:70 | free_ports |
| logging_level | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pm8001/pm8001_init.c:48 | logging_level |
| link_rate | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pm8001/pm8001_init.c:52 | link_rate |
| use_msix | 模块参数 | pm8001_use_msix, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pm8001/pm8001_init.c:60 | use_msix |
| use_tasklet | 模块参数 | pm8001_use_tasklet, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pm8001/pm8001_init.c:64 | use_tasklet |
| read_wwn | 模块参数 | pm8001_read_wwn, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pm8001/pm8001_init.c:68 | read_wwn |
| pcs_event_log_severity | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/pm8001/pm8001_init.c:72 | pcs_event_log_severity |
| dev_loss_tmo | 模块参数 | qedf_dev_loss_tmo, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:40 | dev_loss_tmo |
| debug | 模块参数 | qedf_debug, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:45 | debug |
| fipvlan_retries | 模块参数 | qedf_fipvlan_retries, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:50 | fipvlan_retries |
| fallback_vlan | 模块参数 | qedf_fallback_vlan, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:55 | fallback_vlan |
| default_prio | 模块参数 | qedf_default_prio, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:60 | default_prio |
| dump_frames | 模块参数 | qedf_dump_frames, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:65 | dump_frames |
| queue_depth | 模块参数 | qedf_queue_depth, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:70 | queue_depth |
| io_tracing | 模块参数 | qedf_io_tracing, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:75 | io_tracing |
| max_lun | 模块参数 | qedf_max_lun, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:80 | max_lun |
| link_down_tmo | 模块参数 | qedf_link_down_tmo, int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:85 | link_down_tmo |
| retry_delay | 模块参数 | qedf_retry_delay, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:90 | retry_delay |
| dcbx_no_wait | 模块参数 | qedf_dcbx_no_wait, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:95 | dcbx_no_wait |
| dp_module | 模块参数 | qedf_dp_module, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:100 | dp_module |
| dp_level | 模块参数 | qedf_dp_level, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:105 | dp_level |
| enable_recovery | 模块参数 | qedf_enable_recovery, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedf/qedf_main.c:110 | enable_recovery |
| qedi_qed_debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedi/qedi_main.c:32 | qedi_qed_debug |
| qedi_fw_debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedi/qedi_main.c:36 | qedi_fw_debug |
| qedi_dbg_log | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedi/qedi_main.c:40 | qedi_dbg_log |
| qedi_io_tracing | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedi/qedi_main.c:44 | qedi_io_tracing |
| qedi_ll2_buf_size | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedi/qedi_main.c:49 | qedi_ll2_buf_size |
| qedi_flags_override | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qedi/qedi_main.c:54 | qedi_flags_override |
| ql2xfulldump_on_mpifail | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:43 | ql2xfulldump_on_mpifail |
| ql2xenforce_iocb_limit | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:48 | ql2xenforce_iocb_limit |
| ql2xsecenable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:63 | ql2xsecenable |
| ql2xenableclass2 | 模块参数 | int, S_IRUGO\|S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:68 | ql2xenableclass2 |
| ql2xlogintimeout | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:75 | ql2xlogintimeout |
| qlport_down_retry | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:80 | qlport_down_retry |
| ql2xplogiabsentdevice | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:86 | ql2xplogiabsentdevice |
| ql2xloginretrycount | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:93 | ql2xloginretrycount |
| ql2xallocfwdump | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:98 | ql2xallocfwdump |
| ql2xextended_error_logging | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:105 | ql2xextended_error_logging |
| logging | 模块参数 | ql2xextended_error_logging, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:106 | logging |
| ql2xextended_error_logging_ktrace | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:126 | ql2xextended_error_logging_ktrace |
| ql2xshiftctondsd | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:131 | ql2xshiftctondsd |
| ql2xfdmienable | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:137 | ql2xfdmienable |
| fdmi | 模块参数 | ql2xfdmienable, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:138 | fdmi |
| ql2xmaxqdepth | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:146 | ql2xmaxqdepth |
| ql2xenabledif | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:152 | ql2xenabledif |
| ql2xnvmeenable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:165 | ql2xnvmeenable |
| ql2xenablehba_err_chk | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:171 | ql2xenablehba_err_chk |
| ql2xmqsupport | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:180 | ql2xmqsupport |
| ql2xfwloadbin | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:187 | ql2xfwloadbin |
| fwload | 模块参数 | ql2xfwloadbin, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:188 | fwload |
| ql2xdbwr | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:197 | ql2xdbwr |
| ql2xgffidenable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:204 | ql2xgffidenable |
| ql2xasynctmfenable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:210 | ql2xasynctmfenable |
| ql2xdontresethba | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:216 | ql2xdontresethba |
| ql2xmaxlun | 模块参数 | ullong, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:223 | ql2xmaxlun |
| ql2xmdcapmask | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:229 | ql2xmdcapmask |
| ql2xmdenable | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:235 | ql2xmdenable |
| ql2xexlogins | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:242 | ql2xexlogins |
| ql2xexchoffld | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:248 | ql2xexchoffld |
| ql2xiniexchg | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:253 | ql2xiniexchg |
| ql2xfwholdabts | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:258 | ql2xfwholdabts |
| ql2xmvasynctoatio | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:265 | ql2xmvasynctoatio |
| ql2xautodetectsfp | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:272 | ql2xautodetectsfp |
| ql2xenablemsix | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:278 | ql2xenablemsix |
| qla2xuseresexchforels | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:287 | qla2xuseresexchforels |
| ql2xprotmask | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:293 | ql2xprotmask |
| ql2xprotguard | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:300 | ql2xprotguard |
| ql2xdifbundlinginternalbuffers | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:307 | ql2xdifbundlinginternalbuffers |
| ql2xsmartsan | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:314 | ql2xsmartsan |
| smartsan | 模块参数 | ql2xsmartsan, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:315 | smartsan |
| ql2xrdpenable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:322 | ql2xrdpenable |
| rdpenable | 模块参数 | ql2xrdpenable, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:323 | rdpenable |
| ql2xabts_wait_nvme | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:329 | ql2xabts_wait_nvme |
| ql2xdelay_before_pci_error_handling | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:335 | ql2xdelay_before_pci_error_handling |
| ql2xnvme_queues | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:345 | ql2xnvme_queues |
| ql2xfc2target | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_os.c:353 | ql2xfc2target |
| ql2xtgt_tape_enable | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_target.c:35 | ql2xtgt_tape_enable |
| qlini_mode | 模块参数 | charp, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_target.c:40 | qlini_mode |
| ql2xuctrlirq | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla2xxx/qla_target.c:52 | ql2xuctrlirq |
| ql4xdisablesysfsboot | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:36 | ql4xdisablesysfsboot |
| ql4xdontresethba | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:43 | ql4xdontresethba |
| ql4xextended_error_logging | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:50 | ql4xextended_error_logging |
| ql4xenablemsix | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:57 | ql4xenablemsix |
| ql4xmaxqdepth | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:66 | ql4xmaxqdepth |
| ql4xqfulltracking | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:72 | ql4xqfulltracking |
| ql4xsess_recovery_tmo | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:80 | ql4xsess_recovery_tmo |
| ql4xmdcapmask | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:86 | ql4xmdcapmask |
| ql4xenablemd | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/qla4xxx/ql4_os.c:93 | ql4xenablemd |
| disable_device_id_wildcards | 模块参数 | pqi_disable_device_id_wildcards, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:149 | disable_device_id_wildcards |
| disable_heartbeat | 模块参数 | pqi_disable_heartbeat, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:155 | disable_heartbeat |
| disable_ctrl_shutdown | 模块参数 | pqi_disable_ctrl_shutdown, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:161 | disable_ctrl_shutdown |
| lockup_action | 模块参数 | pqi_lockup_action_param, charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:167 | lockup_action |
| expose_ld_first | 模块参数 | pqi_expose_ld_first, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:174 | expose_ld_first |
| hide_vsep | 模块参数 | pqi_hide_vsep, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:179 | hide_vsep |
| disable_managed_interrupts | 模块参数 | pqi_disable_managed_interrupts, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:184 | disable_managed_interrupts |
| ctrl_ready_timeout | 模块参数 | pqi_ctrl_ready_timeout_secs, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/smartpqi/smartpqi_init.c:190 | ctrl_ready_timeout |
| snic_log_level | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/snic/snic_main.c:30 | snic_log_level |
| snic_trace_max_pages | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/snic/snic_main.c:35 | snic_trace_max_pages |
| snic_max_qdepth | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/snic/snic_main.c:41 | snic_max_qdepth |
| cmd_per_lun | 模块参数 | sym_driver_setup.max_tag, ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:48 | cmd_per_lun |
| burst | 模块参数 | sym_driver_setup.burst_order, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:49 | burst |
| led | 模块参数 | sym_driver_setup.scsi_led, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:50 | led |
| diff | 模块参数 | sym_driver_setup.scsi_diff, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:51 | diff |
| irqm | 模块参数 | sym_driver_setup.irq_mode, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:52 | irqm |
| buschk | 模块参数 | sym_driver_setup.scsi_bus_check, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:53 | buschk |
| hostid | 模块参数 | sym_driver_setup.host_id, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:54 | hostid |
| verb | 模块参数 | sym_driver_setup.verbose, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:55 | verb |
| debug | 模块参数 | sym_debug_flags, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:56 | debug |
| settle | 模块参数 | sym_driver_setup.settle_delay, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:57 | settle |
| nvram | 模块参数 | sym_driver_setup.use_nvram, byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:58 | nvram |
| excl | 模块参数 | excl_string, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:59 | excl |
| safe | 模块参数 | safe_string, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/scsi/sym53c8xx_2/sym_glue.c:60 | safe |
| use_wrapped_keys | 模块参数 | qcom_ice_use_wrapped_keys, bool, 0660 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/soc/qcom/ice.c:90 | use_wrapped_keys |
| sgi_num | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/soc/xilinx/xlnx_event_manager.c:719 | sgi_num |
| cnds_mcp_int_mask | 模块参数 | interrupt_mask, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/soundwire/cadence_master.c:28 | cnds_mcp_int_mask |
| sdw_md_flags | 模块参数 | md_flags, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/soundwire/intel_auxdevice.c:41 | sdw_md_flags |
| sdw_mclk_divider | 模块参数 | mclk_divider, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/soundwire/intel_auxdevice.c:45 | sdw_mclk_divider |
| usedma | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-au1550.c:30 | usedma |
| polling_limit_us | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-bcm2835.c:80 | polling_limit_us |
| polling_limit_us | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-bcm2835aux.c:30 | polling_limit_us |
| use_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-imx.c:35 | use_dma |
| polling_limit_us | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-imx.c:40 | polling_limit_us |
| writeable | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-intel.c:191 | writeable |
| ignore_protection_status | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-intel.c:194 | ignore_protection_status |
| simulate_only | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:27 | simulate_only |
| dump_messages | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:32 | dump_messages |
| loopback | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:39 | loopback |
| loop_req | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:46 | loop_req |
| no_cs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:52 | no_cs |
| run_only_iter_len | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:58 | run_only_iter_len |
| run_only_test | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:64 | run_only_test |
| use_vmalloc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:70 | use_vmalloc |
| check_ranges | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:76 | check_ranges |
| delay_ms | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-loopback-test.c:81 | delay_ms |
| use_dma | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spi-topcliff-pch.c:1680 | use_dma |
| bufsiz | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/spi/spidev.c:87 | bufsiz |
| read_timeout | 模块参数 | long, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/axis-fifo/axis-fifo.c:116 | read_timeout |
| write_timeout | 模块参数 | long, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/axis-fifo/axis-fifo.c:118 | write_timeout |
| debug | 模块参数 | ulong, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fbtft-core.c:34 | debug |
| emulate | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_hx8340bn.c:31 | emulate |
| bt | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_ili9325.c:26 | bt |
| vc | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_ili9325.c:30 | vc |
| vrh | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_ili9325.c:34 | vrh |
| vdv | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_ili9325.c:38 | vdv |
| vcm | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_ili9325.c:42 | vcm |
| tc | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_pcd8544.c:27 | tc |
| bs | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_pcd8544.c:31 | bs |
| reg11 | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_ssd1289.c:23 | reg11 |
| bs | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_tls8204.c:30 | bs |
| ratio | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_uc1611.c:36 | ratio |
| gain | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_uc1611.c:40 | gain |
| pot | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_uc1611.c:44 | pot |
| temp | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_uc1611.c:49 | temp |
| load | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_uc1611.c:54 | load |
| pump | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/fbtft/fb_uc1611.c:59 | pump |
| sn7516x_used | 模块参数 | int, 0660 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/gpib/gpio/gpib_bitbang.c:71 | sn7516x_used |
| pin_map | 模块参数 | charp, 0660 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/gpib/gpio/gpib_bitbang.c:77 | pin_map |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/gpib/gpio/gpib_bitbang.c:335 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/gpib/lpvo_usb_gpib/lpvo_usb_gpib.c:74 | debug |
| kfifo_depth | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/greybus/loopback.c:114 | kfifo_depth |
| dbg_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/atomisp/pci/atomisp_v4l2.c:48 | dbg_level |
| dbg_func | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/atomisp/pci/atomisp_v4l2.c:53 | dbg_func |
| pad_w | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/atomisp/pci/atomisp_v4l2.c:67 | pad_w |
| pad_h | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/atomisp/pci/atomisp_v4l2.c:71 | pad_h |
| debug | 模块参数 | av7110_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:72 | debug |
| vidmode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:74 | vidmode |
| pids_off | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:76 | pids_off |
| adac | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:78 | adac |
| hw_sections | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:80 | hw_sections |
| rgb_on | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:82 | rgb_on |
| volume | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:84 | volume |
| budgetpatch | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:86 | budgetpatch |
| full_ts | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:88 | full_ts |
| wss_cfg_4_3 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:90 | wss_cfg_4_3 |
| wss_cfg_16_9 | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:92 | wss_cfg_16_9 |
| tv_standard | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/av7110.c:94 | tv_standard |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/av7110/sp8870.c:620 | debug |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/deprecated/atmel/atmel-isc-base.c:36 | debug |
| sensor_preferred | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/media/deprecated/atmel/atmel-isc-base.c:40 | sensor_preferred |
| fcnt | 模块参数 | byte, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/most/dim2/dim2.c:43 | fcnt |
| num_packet_buffers | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/octeon/ethernet.c:34 | num_packet_buffers |
| pow_receive_group | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/octeon/ethernet.c:40 | pow_receive_group |
| receive_group_order | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/octeon/ethernet.c:48 | receive_group_order |
| pow_send_group | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/octeon/ethernet.c:57 | pow_send_group |
| always_use_pow | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/octeon/ethernet.c:64 | always_use_pow |
| rx_napi_weight | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/octeon/ethernet.c:86 | rx_napi_weight |
| rtw_ips_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:36 | rtw_ips_mode |
| rtw_usb_rxagg_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:44 | rtw_usb_rxagg_mode |
| rtw_ant_num | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:96 | rtw_ant_num |
| rtw_qos_opt_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:109 | rtw_qos_opt_enable |
| ifname | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:112 | ifname |
| rtw_initmac | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:117 | rtw_initmac |
| rtw_channel_plan | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:118 | rtw_channel_plan |
| rtw_chip_version | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:119 | rtw_chip_version |
| rtw_rfintfs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:120 | rtw_rfintfs |
| rtw_lbkmode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:121 | rtw_lbkmode |
| rtw_network_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:122 | rtw_network_mode |
| rtw_channel | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:123 | rtw_channel |
| rtw_wmm_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:124 | rtw_wmm_enable |
| rtw_vrtl_carrier_sense | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:125 | rtw_vrtl_carrier_sense |
| rtw_vcs_type | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:126 | rtw_vcs_type |
| rtw_busy_thresh | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:127 | rtw_busy_thresh |
| rtw_ht_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:129 | rtw_ht_enable |
| rtw_bw_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:130 | rtw_bw_mode |
| rtw_ampdu_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:131 | rtw_ampdu_enable |
| rtw_rx_stbc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:132 | rtw_rx_stbc |
| rtw_ampdu_amsdu | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:133 | rtw_ampdu_amsdu |
| rtw_lowrate_two_xmit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:135 | rtw_lowrate_two_xmit |
| rtw_power_mgnt | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:137 | rtw_power_mgnt |
| rtw_smart_ps | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:138 | rtw_smart_ps |
| rtw_low_power | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:139 | rtw_low_power |
| rtw_wifi_spec | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:140 | rtw_wifi_spec |
| rtw_antdiv_cfg | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:142 | rtw_antdiv_cfg |
| rtw_antdiv_type | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:143 | rtw_antdiv_type |
| rtw_hw_wps_pbc | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:146 | rtw_hw_wps_pbc |
| rtw_max_roaming_times | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:149 | rtw_max_roaming_times |
| rtw_mc2u_disable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:152 | rtw_mc2u_disable |
| rtw_80211d | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:154 | rtw_80211d |
| rtw_notch_filter | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:158 | rtw_notch_filter |
| rtw_hiq_filter | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:164 | rtw_hiq_filter |
| rtw_tx_pwr_lmt_enable | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:170 | rtw_tx_pwr_lmt_enable |
| rtw_tx_pwr_by_rate | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/rtl8723bs/os_dep/os_intfs.c:173 | rtw_tx_pwr_by_rate |
| g_option | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/sm750fb/sm750.c:1221 | g_option |
| force_bulk | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-audio/bcm2835-vchiq.c:24 | force_bulk |
| enable_hdmi | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-audio/bcm2835.c:16 | enable_hdmi |
| enable_headphones | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-audio/bcm2835.c:18 | enable_headphones |
| num_channels | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-audio/bcm2835.c:20 | num_channels |
| debug | 模块参数 | bcm2835_v4l2_debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-camera/bcm2835-camera.c:47 | debug |
| video_nr | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-camera/bcm2835-camera.c:52 | video_nr |
| max_video_width | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-camera/bcm2835-camera.c:57 | max_video_width |
| max_video_height | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vc04_services/bcm2835-camera/bcm2835-camera.c:59 | max_video_height |
| geoid | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vme_user/vme_fake.c:1302 | geoid |
| err_chk | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vme_user/vme_tsi148.c:2638 | err_chk |
| geoid | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vme_user/vme_tsi148.c:2641 | geoid |
| bus | 模块参数 | int, &bus_num, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/staging/vme_user/vme_user.c:796 | bus |
| global_max_data_area_mb | 模块参数 | &tcmu_global_max_data_area_op, NULL, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/target/target_core_user.c:263 | global_max_data_area_mb |
| block_netlink | 模块参数 | &tcmu_block_netlink_op, NULL, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/target/target_core_user.c:300 | block_netlink |
| reset_netlink | 模块参数 | &tcmu_reset_netlink_op, NULL, S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/target/target_core_user.c:352 | reset_netlink |
| nr_hw_queues | 模块参数 | tcm_loop_nr_hw_queues, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/target/loopback/tcm_loop.c:50 | nr_hw_queues |
| can_queue | 模块参数 | tcm_loop_can_queue, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/target/loopback/tcm_loop.c:53 | can_queue |
| cmd_per_lun | 模块参数 | tcm_loop_cmd_per_lun, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/target/loopback/tcm_loop.c:56 | cmd_per_lun |
| debug_logging | 模块参数 | ft_debug_logging, int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/target/tcm_fc/tfc_conf.c:40 | debug_logging |
| delay_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_pch_thermal.c:73 | delay_timeout |
| delay_cnt | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_pch_thermal.c:78 | delay_cnt |
| duration | 模块参数 | &duration_ops, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_powerclamp.c:120 | duration |
| cpumask | 模块参数 | &cpumask_ops, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_powerclamp.c:212 | cpumask |
| max_idle | 模块参数 | &max_idle_ops, &max_idle, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_powerclamp.c:261 | max_idle |
| window_size | 模块参数 | &window_size_ops, &window_size, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_powerclamp.c:308 | window_size |
| polling_delay | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_quark_dts_thermal.c:109 | polling_delay |
| crit_offset | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/intel_soc_dts_thermal.c:19 | crit_offset |
| notify_delay_ms | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/x86_pkg_temp_thermal.c:39 | notify_delay_ms |
| use_msi | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/int340x_thermal/processor_thermal_device_pci.c:19 | use_msi |
| slider_balance | 模块参数 | &slider_def_balance_ops, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/int340x_thermal/processor_thermal_soc_slider.c:91 | slider_balance |
| slider_offset | 模块参数 | &slider_offset_ops, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thermal/intel/int340x_thermal/processor_thermal_soc_slider.c:132 | slider_offset |
| clx | 模块参数 | clx_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/clx.c:15 | clx |
| start_icm | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/icm.c:50 | start_icm |
| host_reset | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/nhi.c:51 | host_reset |
| asym_threshold | 模块参数 | asym_threshold, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/tb.c:47 | asym_threshold |
| dprx_timeout | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/tunnel.c:86 | dprx_timeout |
| dma_credits | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/tunnel.c:92 | dma_credits |
| bw_alloc_mode | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/tunnel.c:97 | bw_alloc_mode |
| xdomain | 模块参数 | tb_xdomain_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/thunderbolt/xdomain.c:63 | xdomain |
| ttymajor | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/moxa.c:426 | ttymajor |
| ttymajor | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/mxser.c:248 | ttymajor |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/nozomi.c:53 | debug |
| debug | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/n_gsm.c:68 | debug |
| maxframe | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/n_hdlc.c:828 | maxframe |
| legacy_count | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/pty.c:492 | legacy_count |
| ttymajor | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/synclink_gt.c:126 | ttymajor |
| debug_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/synclink_gt.c:127 | debug_level |
| maxframe | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/synclink_gt.c:128 | maxframe |
| sysrq_downtime_ms | 模块参数 | sysrq_reset_downtime_ms, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/sysrq.c:1092 | sysrq_downtime_ms |
| vcc_dbg | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vcc.c:65 | vcc_dbg |
| vcc_dbg_ldc | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vcc.c:66 | vcc_dbg_ldc |
| vcc_dbg_vio | 模块参数 | uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vcc.c:67 | vcc_dbg_vio |
| hvcs_parm_num_devs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/hvc/hvcs.c:197 | hvcs_parm_num_devs |
| debug | 模块参数 | ipwireless_debug, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/ipwireless/main.c:54 | debug |
| loopback | 模块参数 | ipwireless_loopback, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/ipwireless/main.c:55 | loopback |
| out_queue | 模块参数 | ipwireless_out_queue, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/ipwireless/main.c:56 | out_queue |
| txlvl | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/men_z135_uart.c:103 | txlvl |
| rxlvl | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/men_z135_uart.c:107 | rxlvl |
| align | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/men_z135_uart.c:111 | align |
| rx_timeout | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/men_z135_uart.c:115 | rx_timeout |
| default_baud | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/pch_uart.c:1882 | default_baud |
| user_uartclk | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/pch_uart.c:1885 | user_uartclk |
| rx_trigger_level | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/xilinx_uartps.c:40 | rx_trigger_level |
| rx_timeout | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/xilinx_uartps.c:45 | rx_timeout |
| nr_uarts | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/8250/8250_platform.c:386 | nr_uarts |
| skip_txen_test | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/8250/8250_platform.c:389 | skip_txen_test |
| share_irqs | 模块参数 | &param_ops_uint, &share_irqs, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/8250/8250_platform.c:412 | share_irqs |
| nr_uarts | 模块参数 | &param_ops_uint, &nr_uarts, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/8250/8250_platform.c:413 | nr_uarts |
| skip_txen_test | 模块参数 | &param_ops_uint, &skip_txen_test, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/8250/8250_platform.c:414 | skip_txen_test |
| do_sound | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/8250/serial_cs.c:64 | do_sound |
| buggy_uart | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/8250/serial_cs.c:65 | buggy_uart |
| jsm_debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/serial/jsm/jsm_driver.c:48 | jsm_debug |
| brl_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/keyboard.c:947 | brl_timeout |
| brl_nbchords | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/keyboard.c:951 | brl_nbchords |
| default_utf8 | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:160 | default_utf8 |
| global_cursor_default | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:162 | global_cursor_default |
| cur_default | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:166 | cur_default |
| default_red | 模块参数 | byte, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:1378 | default_red |
| default_grn | 模块参数 | byte, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:1385 | default_grn |
| default_blu | 模块参数 | byte, NULL, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:1392 | default_blu |
| color | 模块参数 | default_color, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:3744 | color |
| italic | 模块参数 | default_italic_color, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:3745 | italic |
| underline | 模块参数 | default_underline_color, int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/tty/vt/vt.c:3746 | underline |
| trigger_eh | 模块参数 | &ufs_fault_ops, g_trigger_eh_str, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufs-fault-injection.c:26 | trigger_eh |
| timeout | 模块参数 | &ufs_fault_ops, g_timeout_str, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufs-fault-injection.c:32 | timeout |
| rw_queues | 模块参数 | &rw_queue_count_ops, &rw_queues, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufs-mcq.c:51 | rw_queues |
| read_queues | 模块参数 | &read_queue_count_ops, &read_queues, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufs-mcq.c:67 | read_queues |
| poll_queues | 模块参数 | &poll_queue_count_ops, &poll_queues, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufs-mcq.c:83 | poll_queues |
| use_mcq_mode | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufshcd.c:117 | use_mcq_mode |
| uic_cmd_timeout | 模块参数 | &uic_cmd_timeout_ops, &uic_cmd_timeout, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufshcd.c:133 | uic_cmd_timeout |
| dev_cmd_timeout | 模块参数 | &dev_cmd_timeout_ops, &dev_cmd_timeout, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/core/ufshcd.c:150 | dev_cmd_timeout |
| tc_type | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/ufs/host/tc-dwc-g210-pci.c:24 | tc_type |
| altsetting | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/speedtch.c:76 | altsetting |
| dl_512_first | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/speedtch.c:82 | dl_512_first |
| enable_isoc | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/speedtch.c:87 | enable_isoc |
| sw_buffering | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/speedtch.c:92 | sw_buffering |
| BMaxDSL | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/speedtch.c:97 | BMaxDSL |
| ModemMode | 模块参数 | byte, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/speedtch.c:101 | ModemMode |
| ModemOption | 模块参数 | byte, &num_ModemOption, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/speedtch.c:105 | ModemOption |
| debug | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/ueagle-atm.c:533 | debug |
| altsetting | 模块参数 | uint, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/ueagle-atm.c:535 | altsetting |
| sync_wait | 模块参数 | bool, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/ueagle-atm.c:538 | sync_wait |
| cmv_file | 模块参数 | charp, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/ueagle-atm.c:540 | cmv_file |
| annex | 模块参数 | uint, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/ueagle-atm.c:543 | annex |
| num_rcv_urbs | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/usbatm.c:103 | num_rcv_urbs |
| num_snd_urbs | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/usbatm.c:109 | num_snd_urbs |
| rcv_buf_bytes | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/usbatm.c:115 | rcv_buf_bytes |
| snd_buf_bytes | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/usbatm.c:121 | snd_buf_bytes |
| name | 模块参数 | parmtype, &num_##name, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/atm/xusbatm.c:19 | name |
| proto_bias | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/class/usblp.c:1486 | proto_bias |
| usbfs_snoop | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/devio.c:113 | usbfs_snoop |
| usbfs_snoop_max | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/devio.c:117 | usbfs_snoop_max |
| usbfs_memory_mb | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/devio.c:135 | usbfs_memory_mb |
| authorized_default | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/hcd.c:359 | authorized_default |
| blinkenlights | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/hub.c:91 | blinkenlights |
| initial_descriptor_timeout | 模块参数 | int, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/hub.c:100 | initial_descriptor_timeout |
| old_scheme_first | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/hub.c:120 | old_scheme_first |
| use_both_schemes | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/hub.c:125 | use_both_schemes |
| nousb | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/usb.c:54 | nousb |
| autosuspend | 模块参数 | usb_autosuspend_delay, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/core/usb.c:68 | autosuspend |
| log2_irq_thresh | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/fotg210/fotg210-hcd.c:64 | log2_irq_thresh |
| park | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/fotg210/fotg210-hcd.c:69 | park |
| hird | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/fotg210/fotg210-hcd.c:74 | hird |
| trace | 模块参数 | uvc_gadget_trace_param, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/function/f_uvc.c:33 | trace |
| p_chmask | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:25 | p_chmask |
| p_ssize | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:36 | p_ssize |
| p_hs_bint | 模块参数 | byte, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:41 | p_hs_bint |
| c_chmask | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:47 | c_chmask |
| c_ssize | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:58 | c_ssize |
| c_hs_bint | 模块参数 | byte, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:63 | c_hs_bint |
| p_chmask | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:73 | p_chmask |
| p_ssize | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:84 | p_ssize |
| c_chmask | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:89 | c_chmask |
| c_ssize | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:100 | c_ssize |
| fn_play | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:106 | fn_play |
| fn_cap | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:110 | fn_cap |
| fn_cntl | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:114 | fn_cntl |
| req_buf_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:118 | req_buf_size |
| req_count | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:122 | req_count |
| audio_buf_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/audio.c:126 | audio_buf_size |
| use_eem | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/ether.c:244 | use_eem |
| index | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/gmidi.c:42 | index |
| id | 模块参数 | charp, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/gmidi.c:46 | id |
| buflen | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/gmidi.c:50 | buflen |
| qlen | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/gmidi.c:54 | qlen |
| in_ports | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/gmidi.c:58 | in_ports |
| out_ports | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/gmidi.c:62 | out_ports |
| bDeviceClass | 模块参数 | gfs_dev_desc.bDeviceClass, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/g_ffs.c:78 | bDeviceClass |
| bDeviceSubClass | 模块参数 | gfs_dev_desc.bDeviceSubClass, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/g_ffs.c:80 | bDeviceSubClass |
| bDeviceProtocol | 模块参数 | gfs_dev_desc.bDeviceProtocol, byte, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/g_ffs.c:82 | bDeviceProtocol |
| iSerialNum | 模块参数 | coverwrite.serial_number, charp, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/printer.c:43 | iSerialNum |
| iPNPstring | 模块参数 | charp, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/printer.c:47 | iPNPstring |
| qlen | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/printer.c:52 | qlen |
| use_acm | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/serial.c:90 | use_acm |
| use_obex | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/serial.c:94 | use_obex |
| n_ports | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/serial.c:98 | n_ports |
| enable | 模块参数 | &enable_ops, &enable, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/serial.c:129 | enable |
| streaming_interval | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/webcam.c:23 | streaming_interval |
| streaming_maxpacket | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/webcam.c:27 | streaming_maxpacket |
| streaming_maxburst | 模块参数 | uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/webcam.c:31 | streaming_maxburst |
| loopdefault | 模块参数 | bool, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:60 | loopdefault |
| autoresume | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:93 | autoresume |
| max_autoresume | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:98 | max_autoresume |
| autoresume_interval_ms | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:103 | autoresume_interval_ms |
| buflen | 模块参数 | gzero_options.bulk_buflen, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:232 | buflen |
| pattern | 模块参数 | gzero_options.pattern, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:233 | pattern |
| isoc_interval | 模块参数 | gzero_options.isoc_interval, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:236 | isoc_interval |
| isoc_maxpacket | 模块参数 | gzero_options.isoc_maxpacket, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:240 | isoc_maxpacket |
| isoc_mult | 模块参数 | gzero_options.isoc_mult, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:244 | isoc_mult |
| isoc_maxburst | 模块参数 | gzero_options.isoc_maxburst, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:247 | isoc_maxburst |
| qlen | 模块参数 | gzero_options.qlen, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:254 | qlen |
| ss_bulk_qlen | 模块参数 | gzero_options.ss_bulk_qlen, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:257 | ss_bulk_qlen |
| ss_iso_qlen | 模块参数 | gzero_options.ss_iso_qlen, uint, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/legacy/zero.c:261 | ss_iso_qlen |
| fifo_mode | 模块参数 | ushort, 0x0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/atmel_usba_udc.c:273 | fifo_mode |
| use_fullspeed | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/bcm63xx_udc.c:69 | use_fullspeed |
| irq_coalesce | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/bcm63xx_udc.c:92 | irq_coalesce |
| is_super_speed | 模块参数 | mod_data.is_super_speed, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/dummy_hcd.c:76 | is_super_speed |
| is_high_speed | 模块参数 | mod_data.is_high_speed, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/dummy_hcd.c:78 | is_high_speed |
| num | 模块参数 | mod_data.num, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/dummy_hcd.c:80 | num |
| use_dma | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/goku_udc.c:76 | use_dma |
| fifo_mode | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/net2280.c:133 | fifo_mode |
| enable_suspend | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/net2280.c:143 | enable_suspend |
| fifo_mode | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/omap_udc.c:94 | fifo_mode |
| use_dma | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/omap_udc.c:103 | use_dma |
| speed_fs | 模块参数 | speed_fs, bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/pch_udc.c:375 | speed_fs |
| use_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/gadget/udc/renesas_usb3.c:401 | use_dma |
| dbg_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/isp1362-hcd.c:90 | dbg_level |
| dbg_level | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/isp1362-hcd.c:92 | dbg_level |
| log2_irq_thresh | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/oxu210hp-hcd.c:632 | log2_irq_thresh |
| park | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/oxu210hp-hcd.c:637 | park |
| ignore_oc | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/oxu210hp-hcd.c:642 | ignore_oc |
| ignore_oc | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/uhci-hcd.c:63 | ignore_oc |
| debug | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/uhci-hcd.c:76 | debug |
| link_quirk | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/xhci.c:37 | link_quirk |
| quirks | 模块参数 | ullong, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/host/xhci.c:41 | quirks |
| ring_buffer_size | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/ldusb.c:125 | ring_buffer_size |
| write_buffer_size | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/ldusb.c:131 | write_buffer_size |
| min_interrupt_in_interval | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/ldusb.c:144 | min_interrupt_in_interval |
| min_interrupt_out_interval | 模块参数 | int, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/ldusb.c:148 | min_interrupt_out_interval |
| read_buffer_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/legousbtower.c:99 | read_buffer_size |
| write_buffer_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/legousbtower.c:109 | write_buffer_size |
| packet_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/legousbtower.c:123 | packet_timeout |
| read_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/legousbtower.c:131 | read_timeout |
| interrupt_in_interval | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/legousbtower.c:144 | interrupt_in_interval |
| interrupt_out_interval | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/legousbtower.c:148 | interrupt_out_interval |
| alt | 模块参数 | override_alt, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/usbtest.c:19 | alt |
| pattern | 模块参数 | mod_pattern, uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/usbtest.c:339 | pattern |
| realworld | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/usbtest.c:666 | realworld |
| force_interrupt | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/usbtest.c:2749 | force_interrupt |
| vendor | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/usbtest.c:2754 | vendor |
| product | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/misc/usbtest.c:2758 | product |
| fifo_mode | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/musb/musb_core.c:1265 | fifo_mode |
| use_dma | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/musb/musb_core.c:1797 | use_dma |
| stats | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/cypress_m8.c:1219 | stats |
| interval | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/cypress_m8.c:1221 | interval |
| unstable_bauds | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/cypress_m8.c:1223 | unstable_bauds |
| ndi_latency_timer | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/ftdi_sio.c:2916 | ndi_latency_timer |
| initial_mode | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/garmin_gps.c:1444 | initial_mode |
| vendor | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/generic.c:29 | vendor |
| product | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/generic.c:32 | product |
| ignore_cpu_rev | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/io_ti.c:2767 | ignore_cpu_rev |
| default_uart_mode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/io_ti.c:2771 | default_uart_mode |
| connect_retries | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/ipaq.c:601 | connect_retries |
| initial_wait | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/ipaq.c:605 | initial_wait |
| xbof | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/ir-usb.c:483 | xbof |
| buffer_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/ir-usb.c:485 | buffer_size |
| xmas | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/iuu_phoenix.c:1191 | xmas |
| boost | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/iuu_phoenix.c:1194 | boost |
| clockmode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/iuu_phoenix.c:1197 | clockmode |
| cdmode | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/iuu_phoenix.c:1201 | cdmode |
| vcc_default | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/iuu_phoenix.c:1205 | vcc_default |
| safe | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/safe_serial.c:85 | safe |
| padded | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/safe_serial.c:88 | padded |
| nmea | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/serial/sierra.c:1057 | nmea |
| option_zero_cd | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/storage/option_ms.c:23 | option_zero_cd |
| auto_delink_en | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/storage/realtek_cr.c:41 | auto_delink_en |
| ss_en | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/storage/realtek_cr.c:46 | ss_en |
| ss_delay | 模块参数 | int, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/storage/realtek_cr.c:50 | ss_delay |
| swi_tru_install | 模块参数 | uint, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/storage/sierra_ms.c:27 | swi_tru_install |
| delay_use | 模块参数 | &delay_use_ops, &delay_use, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/storage/usb.c:165 | delay_use |
| usbip_debug_flag | 模块参数 | ulong, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/usbip/usbip_common.c:29 | usbip_debug_flag |
| num | 模块参数 | vudc_number, uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/usb/usbip/vudc_main.c:17 | num |
| batch_mapping | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vdpa/vdpa_sim/vdpa_sim.c:31 | batch_mapping |
| max_iotlb_entries | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vdpa/vdpa_sim/vdpa_sim.c:35 | max_iotlb_entries |
| use_va | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vdpa/vdpa_sim/vdpa_sim.c:40 | use_va |
| shared_backend | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vdpa/vdpa_sim/vdpa_sim_blk.c:60 | shared_backend |
| allow_unsafe_interrupts | 模块参数 | allow_unsafe_interrupts, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/vfio_iommu_type1.c:54 | allow_unsafe_interrupts |
| disable_hugepages | 模块参数 | disable_hugepages, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/vfio_iommu_type1.c:60 | disable_hugepages |
| dma_entry_limit | 模块参数 | dma_entry_limit, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/vfio_iommu_type1.c:66 | dma_entry_limit |
| enable_unsafe_noiommu_mode | 模块参数 | vfio_noiommu, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/vfio_main.c:60 | enable_unsafe_noiommu_mode |
| nointxmask | 模块参数 | nointxmask, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/pci/vfio_pci.c:38 | nointxmask |
| disable_vga | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/pci/vfio_pci.c:44 | disable_vga |
| disable_idle_d3 | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/pci/vfio_pci.c:49 | disable_idle_d3 |
| enable_sriov | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/pci/vfio_pci.c:55 | enable_sriov |
| disable_denylist | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/pci/vfio_pci.c:60 | disable_denylist |
| reset_required | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vfio/platform/vfio_platform.c:20 | reset_required |
| experimental_zcopytx | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vhost/net.c:39 | experimental_zcopytx |
| inline_sg_cnt | 模块参数 | &vhost_scsi_inline_sg_cnt_op, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vhost/scsi.c:95 | inline_sg_cnt |
| max_io_vqs | 模块参数 | vhost_scsi_max_io_vqs, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vhost/scsi.c:210 | max_io_vqs |
| max_mem_regions | 模块参数 | ushort, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vhost/vhost.c:38 | max_mem_regions |
| max_iotlb_entries | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vhost/vhost.c:42 | max_iotlb_entries |
| fork_from_owner_default | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/vhost/vhost.c:48 | fork_from_owner_default |
| debug | 模块参数 | debug, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/backlight/apple_bl.c:44 | debug |
| ili922x_id | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/backlight/ili922x.c:129 | ili922x_id |
| tx_invert | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/backlight/ili922x.c:132 | tx_invert |
| mda_first_vc | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/console/mdacon.c:78 | mda_first_vc |
| mda_last_vc | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/console/mdacon.c:80 | mda_last_vc |
| num_cols | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arcfb.c:589 | num_cols |
| num_rows | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arcfb.c:591 | num_rows |
| nosplash | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arcfb.c:593 | nosplash |
| arcfb_enable | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arcfb.c:595 | arcfb_enable |
| splashval | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arcfb.c:603 | splashval |
| tuhold | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arcfb.c:605 | tuhold |
| mode_option | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arkfb.c:106 | mode_option |
| mode | 模块参数 | mode_option, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arkfb.c:108 | mode |
| threshold | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/arkfb.c:113 | threshold |
| fb_mode | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/carminefb.c:38 | fb_mode |
| fb_mode_str | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/carminefb.c:42 | fb_mode_str |
| fb_displays | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/carminefb.c:52 | fb_displays |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/cirrusfb.c:2395 | mode_option |
| noaccel | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/cirrusfb.c:2397 | noaccel |
| default_font | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/cyber2000fb.c:103 | default_font |
| check_screenpage_bug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/ep93xx-fb.c:118 | check_screenpage_bug |
| mode | 模块参数 | fb_mode, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/fsl-diu-fb.c:1987 | mode |
| bpp | 模块参数 | default_bpp, ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/fsl-diu-fb.c:1990 | bpp |
| monitor | 模块参数 | monitor_string, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/fsl-diu-fb.c:1992 | monitor |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/gxt4500.c:800 | mode_option |
| nologo | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/hgafb.c:677 | nologo |
| mode_option | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i740fb.c:1311 | mode_option |
| mtrr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i740fb.c:1314 | mtrr |
| user_wfm_size | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/metronomefb.c:717 | user_wfm_size |
| nosplash | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/n411.c:194 | nosplash |
| splashval | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/n411.c:202 | splashval |
| internal | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/neofb.c:93 | internal |
| external | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/neofb.c:95 | external |
| libretto | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/neofb.c:97 | libretto |
| nostretch | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/neofb.c:99 | nostretch |
| nopciburst | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/neofb.c:102 | nopciburst |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/neofb.c:104 | mode_option |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/ocfb.c:427 | mode_option |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm2fb.c:1838 | mode_option |
| mode | 模块参数 | mode_option, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm2fb.c:1840 | mode |
| lowhsync | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm2fb.c:1842 | lowhsync |
| lowvsync | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm2fb.c:1844 | lowvsync |
| noaccel | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm2fb.c:1846 | noaccel |
| hwcursor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm2fb.c:1848 | hwcursor |
| nomtrr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm2fb.c:1851 | nomtrr |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm3fb.c:1568 | mode_option |
| noaccel | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm3fb.c:1570 | noaccel |
| hwcursor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm3fb.c:1572 | hwcursor |
| nomtrr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/pm3fb.c:1575 | nomtrr |
| ps3fb_mode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/ps3fb.c:261 | ps3fb_mode |
| mode_option | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/s3fb.c:166 | mode_option |
| mode | 模块参数 | mode_option, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/s3fb.c:168 | mode |
| mtrr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/s3fb.c:170 | mtrr |
| fasttext | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/s3fb.c:173 | fasttext |
| mode | 模块参数 | fb_mode, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sm501fb.c:2233 | mode |
| bpp | 模块参数 | default_bpp, ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sm501fb.c:2236 | bpp |
| console | 模块参数 | bool, S_IWUSR \| S_IRUSR \| S_IWGRP \| S_IRGRP | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/smscufx.c:1945 | console |
| fb_defio | 模块参数 | bool, S_IWUSR \| S_IRUSR \| S_IWGRP \| S_IRGRP | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/smscufx.c:1948 | fb_defio |
| refreshrate | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/ssd1307fb.c:49 | refreshrate |
| mem | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sstfb.c:1531 | mem |
| vgapass | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sstfb.c:1533 | vgapass |
| clipping | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sstfb.c:1535 | clipping |
| gfxclk | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sstfb.c:1537 | gfxclk |
| slowpci | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sstfb.c:1539 | slowpci |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sstfb.c:1541 | mode_option |
| hwcursor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tdfxfb.c:1660 | hwcursor |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tdfxfb.c:1663 | mode_option |
| nomtrr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tdfxfb.c:1665 | nomtrr |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:79 | mode_option |
| mode | 模块参数 | mode_option, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:81 | mode |
| bpp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:83 | bpp |
| center | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:84 | center |
| stretch | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:85 | stretch |
| noaccel | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:86 | noaccel |
| memsize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:87 | memsize |
| memdiff | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:88 | memdiff |
| nativex | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:89 | nativex |
| fp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:90 | fp |
| crt | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/tridentfb.c:92 | crt |
| console | 模块参数 | bool, S_IWUSR \| S_IRUSR \| S_IWGRP \| S_IRGRP | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/udlfb.c:1973 | console |
| fb_defio | 模块参数 | bool, S_IWUSR \| S_IRUSR \| S_IWGRP \| S_IRGRP | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/udlfb.c:1976 | fb_defio |
| shadow | 模块参数 | bool, S_IWUSR \| S_IRUSR \| S_IWGRP \| S_IRGRP | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/udlfb.c:1979 | shadow |
| pixel_limit | 模块参数 | int, S_IWUSR \| S_IRUSR \| S_IWGRP \| S_IRGRP | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/udlfb.c:1982 | pixel_limit |
| scroll | 模块参数 | ypan, scroll, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1959 | scroll |
| vgapal | 模块参数 | pmi_setpal, invbool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1962 | vgapal |
| pmipal | 模块参数 | pmi_setpal, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1964 | pmipal |
| mtrr | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1966 | mtrr |
| blank | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1969 | blank |
| nocrtc | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1971 | nocrtc |
| noedid | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1973 | noedid |
| vram_remap | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1976 | vram_remap |
| vram_total | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1978 | vram_total |
| maxclk | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1980 | maxclk |
| maxhf | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1982 | maxhf |
| maxvf | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1985 | maxvf |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1988 | mode_option |
| vbemode | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/uvesafb.c:1991 | vbemode |
| videomemorysize | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/vfb.c:37 | videomemorysize |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/vfb.c:41 | mode_option |
| vfb_enable | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/vfb.c:68 | vfb_enable |
| mode_option | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/vt8623fb.c:105 | mode_option |
| mode | 模块参数 | mode_option, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/vt8623fb.c:107 | mode |
| mtrr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/vt8623fb.c:109 | mtrr |
| video | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/xen-fbfront.c:65 | video |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/aty128fb.c:2527 | mode_option |
| nomtrr | 模块参数 | mtrr, invbool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/aty128fb.c:2529 | nomtrr |
| vmode | 模块参数 | default_vmode, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:339 | vmode |
| cmode | 模块参数 | default_cmode, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:341 | cmode |
| noaccel | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4012 | noaccel |
| vram | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4014 | vram |
| pll | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4016 | pll |
| mclk | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4018 | mclk |
| xclk | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4020 | xclk |
| comp_sync | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4022 | comp_sync |
| mode | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4024 | mode |
| nomtrr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/atyfb_base.c:4026 | nomtrr |
| noaccel | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2627 | noaccel |
| default_dynclk | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2628 | default_dynclk |
| nomodeset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2631 | nomodeset |
| mirror | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2633 | mirror |
| force_dfp | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2635 | force_dfp |
| ignore_edid | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2637 | ignore_edid |
| monitor_layout | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2639 | monitor_layout |
| force_measure_pll | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2641 | force_measure_pll |
| nomtrr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2643 | nomtrr |
| panel_yres | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2645 | panel_yres |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2647 | mode_option |
| force_sleep | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2650 | force_sleep |
| ignore_devlist | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/aty/radeon_base.c:2652 | ignore_devlist |
| crt | 模块参数 | crt_option, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/geode/gx1fb_core.c:469 | crt |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/geode/gxfb_core.c:533 | mode_option |
| vram | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/geode/gxfb_core.c:536 | vram |
| vt_switch | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/geode/gxfb_core.c:539 | vt_switch |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/geode/lxfb_core.c:670 | mode_option |
| vram | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/geode/lxfb_core.c:673 | vram |
| vt_switch | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/geode/lxfb_core.c:676 | vt_switch |
| vram | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2176 | vram |
| voffset | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2179 | voffset |
| bpp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2182 | bpp |
| xres | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2185 | xres |
| yres | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2187 | yres |
| vyres | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2189 | vyres |
| hsync1 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2192 | hsync1 |
| hsync2 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2195 | hsync2 |
| vsync1 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2198 | vsync1 |
| vsync2 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2201 | vsync2 |
| accel | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2204 | accel |
| mtrr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2206 | mtrr |
| extvga | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2208 | extvga |
| sync | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2210 | sync |
| dcolor | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2213 | dcolor |
| ddc3 | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2216 | ddc3 |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/i810/i810_main.c:2218 | mode_option |
| mem | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2508 | mem |
| disabled | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2510 | disabled |
| noaccel | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2512 | noaccel |
| nopan | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2514 | nopan |
| no_pci_retry | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2516 | no_pci_retry |
| novga | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2518 | novga |
| nobios | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2520 | nobios |
| noinit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2522 | noinit |
| memtype | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2524 | memtype |
| mtrr | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2526 | mtrr |
| sgram | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2528 | sgram |
| inv24 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2530 | inv24 |
| inverse | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2532 | inverse |
| dev | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2534 | dev |
| vesa | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2536 | vesa |
| xres | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2538 | xres |
| yres | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2540 | yres |
| upper | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2542 | upper |
| lower | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2544 | lower |
| vslen | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2546 | vslen |
| left | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2548 | left |
| right | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2550 | right |
| hslen | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2552 | hslen |
| pixclock | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2554 | pixclock |
| sync | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2556 | sync |
| depth | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2558 | depth |
| maxclk | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2560 | maxclk |
| fh | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2562 | fh |
| fv | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2564 | fv |
| grayscale | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2567 | grayscale |
| cross4MB | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2569 | cross4MB |
| dfp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2571 | dfp |
| dfp_type | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2573 | dfp_type |
| vmode | 模块参数 | default_vmode, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2578 | vmode |
| cmode | 模块参数 | default_cmode, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_base.c:2580 | cmode |
| mem | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/matrox/matroxfb_crtc2.c:26 | mem |
| flatpanel | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1554 | flatpanel |
| fpdither | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1558 | fpdither |
| hwcur | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1562 | hwcur |
| noaccel | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1566 | noaccel |
| noscale | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1570 | noscale |
| paneltweak | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1574 | paneltweak |
| forceCRTC | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1578 | forceCRTC |
| vram | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1582 | vram |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1586 | mode_option |
| bpp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1588 | bpp |
| reverse_i2c | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1591 | reverse_i2c |
| nomtrr | 模块参数 | bool, false | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/nvidia/nvidia.c:1593 | nomtrr |
| accel | 模块参数 | def_accel, uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap/omapfb_main.c:1914 | accel |
| vxres | 模块参数 | def_vxres, long, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap/omapfb_main.c:1916 | vxres |
| vyres | 模块参数 | def_vyres, long, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap/omapfb_main.c:1917 | vyres |
| rotate | 模块参数 | def_rotate, uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap/omapfb_main.c:1918 | rotate |
| mirror | 模块参数 | def_mirror, uint, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap/omapfb_main.c:1919 | mirror |
| manual_update | 模块参数 | manual_update, bool, 0664 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap/omapfb_main.c:1920 | manual_update |
| auto_update | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:39 | auto_update |
| auto_update_freq | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:40 | auto_update_freq |
| debug | 模块参数 | omapfb_debug, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:44 | debug |
| test | 模块参数 | omapfb_test_pattern, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:46 | test |
| mode | 模块参数 | def_mode, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:2623 | mode |
| vram | 模块参数 | def_vram, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:2624 | vram |
| rotate | 模块参数 | def_rotate, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:2625 | rotate |
| vrfb | 模块参数 | def_vrfb, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:2626 | vrfb |
| mirror | 模块参数 | def_mirror, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/omapfb-main.c:2627 | mirror |
| def_disp | 模块参数 | def_disp_name, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/dss/core.c:40 | def_disp |
| dsi_perf | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/omap2/omapfb/dss/dsi.c:398 | dsi_perf |
| noaccel | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/riva/fbdev.c:2186 | noaccel |
| flatpanel | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/riva/fbdev.c:2188 | flatpanel |
| forceCRTC | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/riva/fbdev.c:2190 | forceCRTC |
| nomtrr | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/riva/fbdev.c:2192 | nomtrr |
| strictmode | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/riva/fbdev.c:2194 | strictmode |
| mode_option | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/savage/savagefb_driver.c:2578 | mode_option |
| mem | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6682 | mem |
| noaccel | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6683 | noaccel |
| noypan | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6684 | noypan |
| nomax | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6685 | nomax |
| userom | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6686 | userom |
| useoem | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6687 | useoem |
| mode | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6688 | mode |
| vesa | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6689 | vesa |
| rate | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6690 | rate |
| forcecrt1 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6691 | forcecrt1 |
| forcecrt2type | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6692 | forcecrt2type |
| scalelcd | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6693 | scalelcd |
| pdc | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6694 | pdc |
| pdc1 | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6695 | pdc1 |
| specialtiming | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6696 | specialtiming |
| lvdshl | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6697 | lvdshl |
| tvstandard | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6698 | tvstandard |
| tvxposoffset | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6699 | tvxposoffset |
| tvyposoffset | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6700 | tvyposoffset |
| nocrt2rate | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6701 | nocrt2rate |
| resetcard | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6703 | resetcard |
| videoram | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/sis/sis_main.c:6704 | videoram |
| viafb_mode | 模块参数 | charp, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2074 | viafb_mode |
| viafb_mode1 | 模块参数 | charp, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2077 | viafb_mode1 |
| viafb_bpp | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2080 | viafb_bpp |
| viafb_bpp1 | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2083 | viafb_bpp1 |
| viafb_refresh | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2086 | viafb_refresh |
| viafb_refresh1 | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2090 | viafb_refresh1 |
| viafb_lcd_panel_id | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2094 | viafb_lcd_panel_id |
| viafb_lcd_dsp_method | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2098 | viafb_lcd_dsp_method |
| viafb_SAMM_ON | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2102 | viafb_SAMM_ON |
| viafb_accel | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2106 | viafb_accel |
| viafb_active_dev | 模块参数 | charp, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2110 | viafb_active_dev |
| viafb_display_hardware_layout | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2113 | viafb_display_hardware_layout |
| viafb_second_size | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2117 | viafb_second_size |
| viafb_dual_fb | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2121 | viafb_dual_fb |
| viafb_platform_epia_dvi | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2125 | viafb_platform_epia_dvi |
| viafb_device_lcd_dualedge | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2129 | viafb_device_lcd_dualedge |
| viafb_bus_width | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2133 | viafb_bus_width |
| viafb_lcd_mode | 模块参数 | int, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2137 | viafb_lcd_mode |
| viafb_lcd_port | 模块参数 | charp, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2141 | viafb_lcd_port |
| viafb_dvi_port | 模块参数 | charp, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/fbdev/via/viafbdev.c:2144 | viafb_dvi_port |
| nologo | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/video/logo/logo.c:22 | nologo |
| vmpck_id | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/virt/coco/sev-guest/sev-guest.c:52 | vmpck_id |
| ne_cpus | 模块参数 | &ne_cpu_pool_ops, &ne_cpus_arg, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/virt/nitro_enclaves/ne_misc_dev.c:100 | ne_cpus |
| unplug_online | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/virtio/virtio_mem.c:30 | unplug_online |
| force_bbm | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/virtio/virtio_mem.c:34 | force_bbm |
| bbm_block_size | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/virtio/virtio_mem.c:39 | bbm_block_size |
| force_legacy | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/virtio/virtio_pci_common.c:22 | force_legacy |
| timeout | 模块参数 | w1_timeout, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1.c:32 | timeout |
| timeout_us | 模块参数 | w1_timeout_us, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1.c:36 | timeout_us |
| max_slave_count | 模块参数 | w1_max_slave_count, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1.c:49 | max_slave_count |
| slave_ttl | 模块参数 | w1_max_slave_ttl, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1.c:54 | slave_ttl |
| search_count | 模块参数 | w1_search_count, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1_int.c:19 | search_count |
| enable_pullup | 模块参数 | w1_enable_pullup, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1_int.c:22 | enable_pullup |
| delay_coef | 模块参数 | w1_delay_parm, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1_io.c:15 | delay_coef |
| disable_irqs | 模块参数 | w1_disable_irqs, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/w1_io.c:18 | disable_irqs |
| active_pullup | 模块参数 | ds2482_active_pullup, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/masters/ds2482.c:33 | active_pullup |
| extra_config | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/masters/ds2482.c:39 | extra_config |
| w1_id | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/masters/omap_hdq.c:45 | w1_id |
| strong_pullup | 模块参数 | w1_strong_pullup, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/slaves/w1_ds28e04.c:32 | strong_pullup |
| speed | 模块参数 | i2c_speed, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/slaves/w1_ds28e17.c:34 | speed |
| stretch | 模块参数 | i2c_stretch, byte, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/slaves/w1_ds28e17.c:39 | stretch |
| strong_pullup | 模块参数 | w1_strong_pullup, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/w1/slaves/w1_therm.c:45 | strong_pullup |
| wdt_stop | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/acquirewdt.c:83 | wdt_stop |
| wdt_start | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/acquirewdt.c:88 | wdt_start |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/acquirewdt.c:92 | nowayout |
| wdt_stop | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/advantechwdt.c:63 | wdt_stop |
| wdt_start | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/advantechwdt.c:67 | wdt_start |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/advantechwdt.c:71 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/advantechwdt.c:77 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/advantech_ec_wdt.c:50 | timeout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/airoha_wdt.c:45 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/airoha_wdt.c:50 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/alim1535_wdt.c:34 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/alim1535_wdt.c:40 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/alim7101_wdt.c:64 | timeout |
| use_gpio | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/alim7101_wdt.c:70 | use_gpio |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/alim7101_wdt.c:82 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/armada_37xx_wdt.c:67 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/armada_37xx_wdt.c:71 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/arm_smc_wdt.c:189 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/arm_smc_wdt.c:192 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/aspeed_wdt.c:23 | nowayout |
| wdt_time | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/at91rm9200_wdt.c:38 | wdt_time |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/at91rm9200_wdt.c:43 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/at91sam9_wdt.c:71 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/at91sam9_wdt.c:76 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ath79_wdt.c:51 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ath79_wdt.c:56 | timeout |
| heartbeat | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/bcm2835_wdt.c:237 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/bcm2835_wdt.c:240 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/bcm47xx_wdt.c:34 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/bcm47xx_wdt.c:38 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/bcm7038_wdt.c:229 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/bd9576_wdt.c:18 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/bd96801_wdt.c:21 | nowayout |
| booke_wdt_enabled | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/booke_wdt.c:39 | booke_wdt_enabled |
| booke_wdt_period | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/booke_wdt.c:41 | booke_wdt_period |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/booke_wdt.c:43 | nowayout |
| wdt_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cadence_wdt.c:52 | wdt_timeout |
| nowayout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cadence_wdt.c:57 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cgbc_wdt.c:38 | timeout |
| pretimeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cgbc_wdt.c:44 | pretimeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cgbc_wdt.c:50 | nowayout |
| wd0_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cpwd.c:165 | wd0_timeout |
| wd1_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cpwd.c:167 | wd1_timeout |
| wd2_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/cpwd.c:169 | wd2_timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/da9052_wdt.c:34 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/da9052_wdt.c:40 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/da9055_wdt.c:23 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/davinci_wdt.c:251 | heartbeat |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/db8500_wdt.c:27 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/db8500_wdt.c:33 | nowayout |
| conceal | 模块参数 | conceal_on, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/diag288_wdt.c:52 | conceal |
| nowayout | 模块参数 | nowayout_info, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/diag288_wdt.c:55 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/digicolor_wdt.c:31 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/dw_wdt.c:67 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ebc-c384_wdt.c:31 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ebc-c384_wdt.c:36 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ep93xx_wdt.c:30 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ep93xx_wdt.c:34 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/eurotechwdt.c:77 | nowayout |
| ev | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/eurotechwdt.c:100 | ev |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/exar_wdt.c:70 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/exar_wdt.c:76 | nowayout |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/f71808e_wdt.c:77 | force_id |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/f71808e_wdt.c:81 | timeout |
| pulse_width | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/f71808e_wdt.c:88 | pulse_width |
| f71862fg_pin | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/f71808e_wdt.c:94 | f71862fg_pin |
| nowayout | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/f71808e_wdt.c:100 | nowayout |
| start_withtimeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/f71808e_wdt.c:104 | start_withtimeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/gef_wdt.c:71 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/geodewdt.c:34 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/geodewdt.c:40 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/gpio_wdt.c:18 | nowayout |
| soft_margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/hpwdt.c:418 | soft_margin |
| timeout | 模块参数 | soft_margin, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/hpwdt.c:421 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/hpwdt.c:424 | nowayout |
| kdumptimeout | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/hpwdt.c:428 | kdumptimeout |
| pretimeout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/hpwdt.c:432 | pretimeout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/i6300esb.c:80 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/i6300esb.c:86 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ib700wdt.c:96 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ib700wdt.c:102 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ibmasr.c:413 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ie6xx_wdt.c:49 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ie6xx_wdt.c:56 | nowayout |
| resetmode | 模块参数 | byte, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ie6xx_wdt.c:62 | resetmode |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/imgpdc_wdt.c:73 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/imgpdc_wdt.c:78 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/imx2_wdt.c:80 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/imx2_wdt.c:85 | timeout |
| nowayout | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/imx7ulp_wdt.c:52 | nowayout |
| nowayout | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/imx_sc_wdt.c:40 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/indydog.c:33 | nowayout |
| heartbeat | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/intel_oc_wdt.c:49 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/intel_oc_wdt.c:54 | nowayout |
| margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/it8712f_wdt.c:42 | margin |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/it8712f_wdt.c:46 | nowayout |
| wdt_control_reg | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/it8712f_wdt.c:85 | wdt_control_reg |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/it87_wdt.c:106 | timeout |
| testmode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/it87_wdt.c:109 | testmode |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/it87_wdt.c:112 | nowayout |
| vendorsupport | 模块参数 | iTCO_vendorsupport, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/iTCO_vendor_support.c:45 | vendorsupport |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/iTCO_wdt.c:117 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/iTCO_wdt.c:123 | nowayout |
| turn_SMI_watchdog_clear_off | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/iTCO_wdt.c:129 | turn_SMI_watchdog_clear_off |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/jz4740_wdt.c:27 | nowayout |
| heartbeat | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/jz4740_wdt.c:33 | heartbeat |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/keembay_wdt.c:41 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/keembay_wdt.c:46 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/kempld_wdt.c:85 | timeout |
| pretimeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/kempld_wdt.c:91 | pretimeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/kempld_wdt.c:97 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/lantiq_wdt.c:285 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/lenovo_se10_wdt.c:48 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/lenovo_se10_wdt.c:54 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/lenovo_se30_wdt.c:28 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/lenovo_se30_wdt.c:34 | nowayout |
| nowayout | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/loongson1_wdt.c:21 | nowayout |
| heartbeat | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/loongson1_wdt.c:24 | heartbeat |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/lpc18xx_wdt.c:42 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/lpc18xx_wdt.c:47 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/m54xx_wdt.c:218 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/m54xx_wdt.c:221 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/machzwd.c:91 | nowayout |
| action | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/machzwd.c:114 | action |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/max63xx_wdt.c:284 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/max63xx_wdt.c:290 | nowayout |
| nodelay | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/max63xx_wdt.c:294 | nodelay |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/max77620_wdt.c:257 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mena21_wdt.c:38 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/menf21bmc_wdt.c:29 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/menz69_wdt.c:30 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/meson_gxbb_wdt.c:32 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/meson_gxbb_wdt.c:37 | timeout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/meson_wdt.c:216 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/meson_wdt.c:219 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mixcomwd.c:107 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/moxart_wdt.c:160 | heartbeat |
| timeout | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mpc8xxx_wdt.c:57 | timeout |
| reset | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mpc8xxx_wdt.c:63 | reset |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mpc8xxx_wdt.c:68 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/msc313e_wdt.c:26 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mt7621_wdt.c:42 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mtk_wdt.c:524 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/mtk_wdt.c:527 | nowayout |
| timeout | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/nct6694_wdt.c:41 | timeout |
| pretimeout | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/nct6694_wdt.c:47 | pretimeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/nct6694_wdt.c:51 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ni903x_wdt.c:45 | timeout |
| nowayout | 模块参数 | int, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ni903x_wdt.c:51 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/nic7018_wdt.c:35 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/nic7018_wdt.c:41 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/nv_tco.c:56 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/nv_tco.c:61 | nowayout |
| heartbeat | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/octeon-wdt-main.c:93 | heartbeat |
| nowayout | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/octeon-wdt-main.c:99 | nowayout |
| disable | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/octeon-wdt-main.c:105 | disable |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/omap_wdt.c:47 | nowayout |
| timer_margin | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/omap_wdt.c:52 | timer_margin |
| early_enable | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/omap_wdt.c:58 | early_enable |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/orion_wdt.c:681 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/orion_wdt.c:684 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pc87413_wdt.c:582 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pc87413_wdt.c:587 | nowayout |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd.c:196 | debug |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd.c:203 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd.c:209 | nowayout |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd_pci.c:134 | debug |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd_pci.c:140 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd_pci.c:146 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd_usb.c:57 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pcwd_usb.c:63 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pika_wdt.c:40 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pika_wdt.c:45 | nowayout |
| heartbeat | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pnx4008_wdt.c:237 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pnx4008_wdt.c:243 | nowayout |
| action | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pseries-wdt.c:79 | action |
| nowayout | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pseries-wdt.c:84 | nowayout |
| timeout | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/pseries-wdt.c:90 | timeout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rc32434_wdt.c:58 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rc32434_wdt.c:63 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/renesas_wdt.c:45 | nowayout |
| riowd_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/riowd.c:64 | riowd_timeout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rn5t618_wdt.c:19 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rn5t618_wdt.c:22 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rt2880_wdt.c:52 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rti_wdt.c:384 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rzg2l_wdt.c:42 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/rzv2h_wdt.c:49 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/s32g_wdt.c:43 | nowayout |
| timeout_param | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/s32g_wdt.c:48 | timeout_param |
| early_enable | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/s32g_wdt.c:53 | early_enable |
| tmr_margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/s3c2410_wdt.c:151 | tmr_margin |
| tmr_atboot | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/s3c2410_wdt.c:152 | tmr_atboot |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/s3c2410_wdt.c:153 | nowayout |
| soft_noboot | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/s3c2410_wdt.c:154 | soft_noboot |
| margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sa1100_wdt.c:247 | margin |
| wdt_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sama5d4_wdt.c:41 | wdt_timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sama5d4_wdt.c:46 | nowayout |
| wdt_stop | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc60xxwdt.c:71 | wdt_stop |
| wdt_start | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc60xxwdt.c:75 | wdt_start |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc60xxwdt.c:98 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc60xxwdt.c:104 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc7240_wdt.c:35 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc7240_wdt.c:41 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc8360.c:197 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc8360.c:199 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc_epx_c3.c:34 | nowayout |
| margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc_fitpc2_wdt.c:257 | margin |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbc_fitpc2_wdt.c:260 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbsa_gwdt.c:104 | timeout |
| action | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbsa_gwdt.c:116 | action |
| nowayout | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sbsa_gwdt.c:121 | nowayout |
| timeout | 模块参数 | ulong, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sb_wdog.c:340 | timeout |
| isapnp | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sc1200wdt.c:81 | isapnp |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sc1200wdt.c:88 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sc1200wdt.c:92 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sc520_wdt.c:90 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sc520_wdt.c:96 | nowayout |
| force_id | 模块参数 | ushort, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sch311x_wdt.c:63 | force_id |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sch311x_wdt.c:68 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sch311x_wdt.c:74 | nowayout |
| margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/scx200_wdt.c:39 | margin |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/scx200_wdt.c:43 | nowayout |
| clock_division_ratio | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/shwdt.c:329 | clock_division_ratio |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/shwdt.c:334 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/shwdt.c:339 | nowayout |
| nowayout | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/simatic-ipc-wdt.c:43 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sl28cpld_wdt.c:32 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sl28cpld_wdt.c:37 | timeout |
| unit | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/smsc37b787_wdt.c:603 | unit |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/smsc37b787_wdt.c:608 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/smsc37b787_wdt.c:611 | nowayout |
| soft_margin | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/softdog.c:33 | soft_margin |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/softdog.c:39 | nowayout |
| soft_noboot | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/softdog.c:45 | soft_noboot |
| soft_panic | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/softdog.c:50 | soft_panic |
| soft_reboot_cmd | 模块参数 | charp, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/softdog.c:55 | soft_reboot_cmd |
| soft_active_on_boot | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/softdog.c:60 | soft_active_on_boot |
| action | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sp5100_tco.c:70 | action |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sp5100_tco.c:76 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sp5100_tco.c:81 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sp805_wdt.c:78 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/starfive-wdt.c:70 | heartbeat |
| early_enable | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/starfive-wdt.c:71 | early_enable |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/starfive-wdt.c:72 | nowayout |
| heartbeat | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/stmp3xxx_rtc_wdt.c:22 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/stpmic1_wdt.c:26 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sun4v_wdt.c:28 | timeout |
| nowayout | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sun4v_wdt.c:33 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sunplus_wdt.c:36 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sunplus_wdt.c:40 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sunxi_wdt.c:312 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/sunxi_wdt.c:315 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/tegra_wdt.c:67 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/tegra_wdt.c:73 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/tqmx86_wdt.c:23 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ts4800_wdt.c:18 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ts72xx_wdt.c:23 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ts72xx_wdt.c:27 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/twl4030_wdt.c:20 | nowayout |
| timeout | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/txx9wdt.c:27 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/txx9wdt.c:34 | nowayout |
| timeout | 模块参数 | uint, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/uniphier_wdt.c:245 | timeout |
| nowayout | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/uniphier_wdt.c:250 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/via_wdt.c:57 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/via_wdt.c:62 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/visconti_wdt.c:29 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83627hf_wdt.c:55 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83627hf_wdt.c:61 | nowayout |
| early_disable | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83627hf_wdt.c:67 | early_disable |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83877f_wdt.c:84 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83877f_wdt.c:91 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83977f_wdt.c:49 | timeout |
| testmode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83977f_wdt.c:53 | testmode |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/w83977f_wdt.c:57 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wafer5823wdt.c:61 | timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wafer5823wdt.c:67 | nowayout |
| stop_on_reboot | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/watchdog_core.c:48 | stop_on_reboot |
| handle_boot_enabled | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/watchdog_dev.c:1319 | handle_boot_enabled |
| open_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/watchdog_dev.c:1324 | open_timeout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdat_wdt.c:53 | nowayout |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdat_wdt.c:60 | timeout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt.c:60 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt.c:66 | nowayout |
| tachometer | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt.c:84 | tachometer |
| type | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt.c:89 | type |
| soft_margin | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt285.c:220 | soft_margin |
| timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt977.c:60 | timeout |
| testmode | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt977.c:63 | testmode |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt977.c:67 | nowayout |
| heartbeat | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt_pci.c:72 | heartbeat |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt_pci.c:78 | nowayout |
| tachometer | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt_pci.c:85 | tachometer |
| type | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wdt_pci.c:90 | type |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wm831x_wdt.c:22 | nowayout |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/wm8350_wdt.c:20 | nowayout |
| timeout | 模块参数 | uint, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/xen_wdt.c:31 | timeout |
| nowayout | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/xen_wdt.c:36 | nowayout |
| wwdt_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/xilinx_wwdt.c:48 | wwdt_timeout |
| closed_window_percent | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/xilinx_wwdt.c:52 | closed_window_percent |
| wdt_timeout | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ziirave_wdt.c:86 | wdt_timeout |
| reset_duration | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ziirave_wdt.c:90 | reset_duration |
| nowayout | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/watchdog/ziirave_wdt.c:95 | nowayout |
| balloon_boot_timeout | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/balloon.c:82 | balloon_boot_timeout |
| limit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/gntalloc.c:74 | limit |
| limit | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/gntdev.c:72 | limit |
| version | 模块参数 | xen_gnttab_version, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/grant-table.c:102 | version |
| free_per_iteration | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/grant-table.c:502 | free_per_iteration |
| dm_op_max_nr_bufs | 模块参数 | privcmd_dm_op_max_num, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/privcmd.c:66 | dm_op_max_nr_bufs |
| dm_op_buf_max_size | 模块参数 | privcmd_dm_op_buf_max_size, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/privcmd.c:71 | dm_op_buf_max_size |
| unrestricted | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/privcmd.c:77 | unrestricted |
| off | 模块参数 | no_hypercall, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/xen-acpi-processor.c:31 | off |
| log_print_stat | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/xen-scsiback.c:184 | log_print_stat |
| max_buffer_pages | 模块参数 | scsiback_max_buffer_pages, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/xen-scsiback.c:187 | max_buffer_pages |
| event_loop_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/events/events_base.c:138 | event_loop_timeout |
| event_eoi_delay | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/events/events_base.c:141 | event_eoi_delay |
| fifo_events | 模块参数 | xen_fifo_events, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/events/events_base.c:2253 | fifo_events |
| permissive | 模块参数 | xen_pcibk_permissive, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/xen-pciback/conf_space.c:23 | permissive |
| hide | 模块参数 | pci_devs_to_hide, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/xen-pciback/pci_stub.c:41 | hide |
| passthrough | 模块参数 | bool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | drivers/xen/xen-pciback/xenbus.c:23 | passthrough |
| debug | 模块参数 | afs_debug, uint, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | fs/afs/main.c:23 | debug |
| rootcell | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/afs/main.c:28 | rootcell |
| read_policy | 模块参数 | charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/btrfs/sysfs.c:1338 | read_policy |
| debug | 模块参数 | cachefiles_debug, uint, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | fs/cachefiles/main.c:27 | debug |
| disable_send_metrics | 模块参数 | &param_ops_metrics, &disable_send_metrics, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ceph/super.c:1682 | disable_send_metrics |
| mount_syntax_v1 | 模块参数 | &param_ops_mount_syntax, &mount_support, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ceph/super.c:1690 | mount_syntax_v1 |
| mount_syntax_v2 | 模块参数 | &param_ops_mount_syntax, &mount_support, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ceph/super.c:1691 | mount_syntax_v2 |
| enable_unsafe_idmap | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ceph/super.c:1694 | enable_unsafe_idmap |
| num_prealloc_crypto_pages | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/crypto/crypto.c:35 | num_prealloc_crypto_pages |
| ecryptfs_verbosity | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ecryptfs/main.c:33 | ecryptfs_verbosity |
| ecryptfs_message_buf_len | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ecryptfs/main.c:43 | ecryptfs_message_buf_len |
| ecryptfs_message_wait_timeout | 模块参数 | long, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ecryptfs/main.c:55 | ecryptfs_message_wait_timeout |
| ecryptfs_number_of_users | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ecryptfs/main.c:68 | ecryptfs_number_of_users |
| deflate_streams | 模块参数 | z_erofs_deflate_nstrms, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/erofs/decompressor_deflate.c:16 | deflate_streams |
| lzma_streams | 模块参数 | z_erofs_lzma_nstrms, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/erofs/decompressor_lzma.c:18 | lzma_streams |
| zstd_streams | 模块参数 | z_erofs_zstd_nstrms, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/erofs/decompressor_zstd.c:18 | zstd_streams |
| global_buffers | 模块参数 | z_erofs_gbuf_count, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/erofs/zutil.c:20 | global_buffers |
| reserved_pages | 模块参数 | z_erofs_rsv_nrpages, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/erofs/zutil.c:21 | reserved_pages |
| num_compress_pages | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/f2fs/compress.c:565 | num_compress_pages |
| enable_uring | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/fuse/dev_uring.c:16 | enable_uring |
| allow_sys_admin_access | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/fuse/dir.c:26 | allow_sys_admin_access |
| jbd2_debug | 模块参数 | jbd2_journal_enable_debug, ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/jbd2/journal.c:54 | jbd2_debug |
| nTxBlock | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/jfs/jfs_txnmgr.c:85 | nTxBlock |
| nTxLock | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/jfs/jfs_txnmgr.c:90 | nTxLock |
| commit_threads | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/jfs/super.c:49 | commit_threads |
| jfsloglevel | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/jfs/super.c:58 | jfsloglevel |
| nsm_use_hostnames | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/lockd/svc.c:544 | nsm_use_hostnames |
| debug | 模块参数 | netfs_debug, uint, S_IWUSR \| S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | fs/netfs/main.c:24 | debug |
| cache_getent_timeout | 模块参数 | nfs_cache_getent_timeout, ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/cache_lib.c:31 | cache_getent_timeout |
| delegation_watermark | 模块参数 | nfs_delegation_watermark, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/delegation.c:31 | delegation_watermark |
| nfs_access_max_cachesize | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/dir.c:2837 | nfs_access_max_cachesize |
| enable_ino64 | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/inode.c:2805 | enable_ino64 |
| localio_enabled | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/localio.c:59 | localio_enabled |
| nfs_mountpoint_expiry_timeout | 模块参数 | nfs_timeout, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/namespace.c:381 | nfs_mountpoint_expiry_timeout |
| nfs3_localio_probe_throttle | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/nfs3proc.c:857 | nfs3_localio_probe_throttle |
| layoutstats_timer | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/pnfs.c:3522 | layoutstats_timer |
| callback_tcpport | 模块参数 | nfs_callback_set_tcpport, portnr, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1436 | callback_tcpport |
| callback_nr_threads | 模块参数 | nfs_callback_nr_threads, ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1437 | callback_nr_threads |
| nfs_idmap_cache_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1440 | nfs_idmap_cache_timeout |
| nfs4_disable_idmapping | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1441 | nfs4_disable_idmapping |
| max_session_slots | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1446 | max_session_slots |
| max_session_cb_slots | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1449 | max_session_cb_slots |
| send_implementation_id | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1452 | send_implementation_id |
| recover_lost_locks | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1457 | recover_lost_locks |
| delay_retrans | 模块参数 | nfs_delay_retrans, short, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/super.c:1462 | delay_retrans |
| dataserver_retrans | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/filelayout/filelayoutdev.c:298 | dataserver_retrans |
| dataserver_timeo | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/filelayout/filelayoutdev.c:302 | dataserver_timeo |
| io_maxretrans | 模块参数 | ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/flexfilelayout/flexfilelayout.c:3041 | io_maxretrans |
| dataserver_retrans | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/flexfilelayout/flexfilelayoutdev.c:633 | dataserver_retrans |
| dataserver_timeo | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfs/flexfilelayout/flexfilelayoutdev.c:637 | dataserver_timeo |
| nfs4_disable_idmapping | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfsd/nfs4idmap.c:50 | nfs4_disable_idmapping |
| inter_copy_offload_enable | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfsd/nfs4proc.c:56 | inter_copy_offload_enable |
| nfsd4_ssc_umount_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfsd/nfs4proc.c:64 | nfsd4_ssc_umount_timeout |
| cltrack_legacy_disable | 模块参数 | bool, S_IRUGO\|S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | fs/nfsd/nfs4recover.c:1612 | cltrack_legacy_disable |
| hash_table_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/orangefs/orangefs-mod.c:55 | hash_table_size |
| module_parm_debug_mask | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/orangefs/orangefs-mod.c:56 | module_parm_debug_mask |
| op_timeout_secs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/orangefs/orangefs-mod.c:57 | op_timeout_secs |
| slot_timeout_secs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/orangefs/orangefs-mod.c:58 | slot_timeout_secs |
| redirect_max | 模块参数 | ovl_redirect_max, ushort, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/overlayfs/dir.c:21 | redirect_max |
| redirect_dir | 模块参数 | ovl_redirect_dir_def, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/overlayfs/params.c:15 | redirect_dir |
| redirect_always_follow | 模块参数 | ovl_redirect_always_follow, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/overlayfs/params.c:21 | redirect_always_follow |
| xino_auto | 模块参数 | ovl_xino_auto_def, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/overlayfs/params.c:27 | xino_auto |
| index | 模块参数 | ovl_index_def, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/overlayfs/params.c:32 | index |
| nfs_export | 模块参数 | ovl_nfs_export_def, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/overlayfs/params.c:37 | nfs_export |
| metacopy | 模块参数 | ovl_metacopy_def, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/overlayfs/params.c:42 | metacopy |
| kmsg_size | 模块参数 | long, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/blk.c:23 | kmsg_size |
| max_reason | 模块参数 | int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/blk.c:27 | max_reason |
| pmsg_size | 模块参数 | long, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/blk.c:36 | pmsg_size |
| console_size | 模块参数 | long, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/blk.c:44 | console_size |
| ftrace_size | 模块参数 | long, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/blk.c:52 | ftrace_size |
| best_effort | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/blk.c:56 | best_effort |
| record_ftrace | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ftrace.c:128 | record_ftrace |
| update_ms | 模块参数 | pstore_update_ms, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/platform.c:37 | update_ms |
| backend | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/platform.c:73 | backend |
| compress | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/platform.c:91 | compress |
| kmsg_bytes | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/platform.c:96 | kmsg_bytes |
| record_size | 模块参数 | ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:32 | record_size |
| console_size | 模块参数 | ramoops_console_size, ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:37 | console_size |
| ftrace_size | 模块参数 | ramoops_ftrace_size, ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:41 | ftrace_size |
| pmsg_size | 模块参数 | ramoops_pmsg_size, ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:45 | pmsg_size |
| mem_name | 模块参数 | mem_name, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:54 | mem_name |
| mem_size | 模块参数 | ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:58 | mem_size |
| mem_type | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:63 | mem_type |
| max_reason | 模块参数 | ramoops_max_reason, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:68 | max_reason |
| ecc | 模块参数 | ramoops_ecc, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:73 | ecc |
| dump_oops | 模块参数 | ramoops_dump_oops, int, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/pstore/ram.c:80 | dump_oops |
| CIFSMaxBufSize | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:103 | CIFSMaxBufSize |
| cifs_min_rcv | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:108 | cifs_min_rcv |
| cifs_min_small | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:112 | cifs_min_small |
| cifs_max_pending | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:116 | cifs_max_pending |
| dir_cache_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:121 | dir_cache_timeout |
| slow_rsp_threshold | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:166 | slow_rsp_threshold |
| enable_oplocks | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:172 | enable_oplocks |
| enable_gcm_256 | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:175 | enable_gcm_256 |
| require_gcm_256 | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:178 | require_gcm_256 |
| enable_negotiate_signing | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:181 | enable_negotiate_signing |
| disable_legacy_dialects | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/cifsfs.c:184 | disable_legacy_dialects |
| smbd_logging_class | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/smbdirect.c:154 | smbd_logging_class |
| smbd_logging_level | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/smb/client/smbdirect.c:161 | smbd_logging_level |
| default_version | 模块参数 | &ubifs_default_version_ops, &ubifs_default_version, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/ubifs/super.c:45 | default_version |
| follow_symlinks | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | fs/vboxsf/super.c:27 | follow_symlinks |
| csd_lock_timeout | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/smp.c:175 | csd_lock_timeout |
| panic_on_ipistall | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/smp.c:177 | panic_on_ipistall |
| disable_onoff_at_boot | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/torture.c:48 | disable_onoff_at_boot |
| ftrace_dump_at_shutdown | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/torture.c:51 | ftrace_dump_at_shutdown |
| verbose_sleep_frequency | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/torture.c:54 | verbose_sleep_frequency |
| verbose_sleep_duration | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/torture.c:57 | verbose_sleep_duration |
| random_shuffle | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/torture.c:60 | random_shuffle |
| cpu_intensive_thresh_us | 模块参数 | wq_cpu_intensive_thresh_us, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/workqueue.c:428 | cpu_intensive_thresh_us |
| cpu_intensive_warning_thresh | 模块参数 | wq_cpu_intensive_warning_thresh, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/workqueue.c:431 | cpu_intensive_warning_thresh |
| power_efficient | 模块参数 | wq_power_efficient, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/workqueue.c:436 | power_efficient |
| debug_force_rr_cpu | 模块参数 | wq_debug_force_rr_cpu, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/workqueue.c:486 | debug_force_rr_cpu |
| default_affinity_scope | 模块参数 | &wq_affn_dfl_ops, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/workqueue.c:7129 | default_affinity_scope |
| panic_on_stall | 模块参数 | wq_panic_on_stall, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/workqueue.c:7592 | panic_on_stall |
| watchdog_thresh | 模块参数 | &wq_watchdog_thresh_ops, &wq_watchdog_thresh, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/workqueue.c:7781 | watchdog_thresh |
| kgdb_use_con | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/debug/debug_core.c:94 | kgdb_use_con |
| kgdbreboot | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/debug/debug_core.c:95 | kgdbreboot |
| cmd_enable | 模块参数 | kdb_cmd_enabled, int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/debug/kdb/kdb_main.c:53 | cmd_enable |
| noirqdebug | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/irq/spurious.c:391 | noirqdebug |
| irqfixup | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/irq/spurious.c:406 | irqfixup |
| early_enable | 模块参数 | kcsan_early_enable, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/kcsan/core.c:39 | early_enable |
| udelay_task | 模块参数 | kcsan_udelay_task, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/kcsan/core.c:40 | udelay_task |
| udelay_interrupt | 模块参数 | kcsan_udelay_interrupt, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/kcsan/core.c:41 | udelay_interrupt |
| skip_watch | 模块参数 | kcsan_skip_watch, long, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/kcsan/core.c:42 | skip_watch |
| interrupt_watcher | 模块参数 | kcsan_interrupt_watcher, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/kcsan/core.c:43 | interrupt_watcher |
| weak_memory | 模块参数 | kcsan_weak_memory, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/kcsan/core.c:47 | weak_memory |
| prove_locking | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/locking/lockdep.c:75 | prove_locking |
| lock_stat | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/locking/lockdep.c:82 | lock_stat |
| check_consistency | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/locking/lockdep.c:1162 | check_consistency |
| torture_type | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/locking/locktorture.c:58 | torture_type |
| bind_readers | 模块参数 | &lt_bind_ops, &bind_readers, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/locking/locktorture.c:106 | bind_readers |
| bind_writers | 模块参数 | &lt_bind_ops, &bind_writers, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/locking/locktorture.c:107 | bind_writers |
| enable_dups_trace | 模块参数 | bool_enable_only, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/module/dups.c:39 | enable_dups_trace |
| async_probe | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/module/main.c:3017 | async_probe |
| char *param | 模块参数 | char *val, const char *modname, void *arg | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/module/main.c:3315 | char *param |
| param | 模块参数 | val, modname | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/module/main.c:3328 | param |
| sig_enforce | 模块参数 | bool_enable_only, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/module/signing.c:23 | sig_enforce |
| pm_test_delay | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/power/hibernate.c:153 | pm_test_delay |
| compressor | 模块参数 | &hibernate_compressor_param_ops, &hibernate_compressor_param_string, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/power/hibernate.c:1537 | compressor |
| pm_test_delay | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/power/suspend.c:339 | pm_test_delay |
| ignore_loglevel | 模块参数 | bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/printk/printk.c:1281 | ignore_loglevel |
| time | 模块参数 | printk_time, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/printk/printk.c:1346 | time |
| debug_non_panic_cpus | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/printk/printk.c:2365 | debug_non_panic_cpus |
| console_suspend | 模块参数 | console_suspend_enabled, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/printk/printk.c:2710 | console_suspend |
| console_no_auto_verbose | 模块参数 | printk_console_no_auto_verbose, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/printk/printk.c:2724 | console_no_auto_verbose |
| always_kmsg_dump | 模块参数 | always_kmsg_dump, bool, S_IRUGO \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/printk/printk.c:4736 | always_kmsg_dump |
| runtime_ms | 模块参数 | ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/printk/printk_ringbuffer_kunit_test.c:51 | runtime_ms |
| scale_type | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/rcuscale.c:105 | scale_type |
| torture_type | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/rcutorture.c:153 | torture_type |
| scale_type | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/refscale.c:73 | scale_type |
| exp_holdoff | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:36 | exp_holdoff |
| counter_wrap_check | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:40 | counter_wrap_check |
| convert_to_big | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:61 | convert_to_big |
| big_cpu_lim | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:65 | big_cpu_lim |
| small_contention_lim | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:69 | small_contention_lim |
| srcu_retry_check_delay | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:607 | srcu_retry_check_delay |
| srcu_max_nodelay_phase | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:633 | srcu_max_nodelay_phase |
| srcu_max_nodelay | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/srcutree.c:640 | srcu_max_nodelay |
| dump_tree | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:113 | dump_tree |
| use_softirq | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:117 | use_softirq |
| rcu_fanout_exact | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:121 | rcu_fanout_exact |
| rcu_fanout_leaf | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:124 | rcu_fanout_leaf |
| kthread_prio | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:176 | kthread_prio |
| gp_preinit_delay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:181 | gp_preinit_delay |
| gp_init_delay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:183 | gp_init_delay |
| gp_cleanup_delay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:185 | gp_cleanup_delay |
| nohz_full_patience_delay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:187 | nohz_full_patience_delay |
| rcu_unlock_delay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:193 | rcu_unlock_delay |
| blimit | 模块参数 | long, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:428 | blimit |
| qhimark | 模块参数 | long, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:429 | qhimark |
| qlowmark | 模块参数 | long, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:430 | qlowmark |
| qovld | 模块参数 | long, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:431 | qovld |
| rcu_divisor | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:437 | rcu_divisor |
| rcu_resched_ns | 模块参数 | long, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:441 | rcu_resched_ns |
| jiffies_till_sched_qs | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:448 | jiffies_till_sched_qs |
| jiffies_to_sched_qs | 模块参数 | ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:450 | jiffies_to_sched_qs |
| jiffies_till_first_fqs | 模块参数 | &first_fqs_jiffies_ops, &jiffies_till_first_fqs, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:510 | jiffies_till_first_fqs |
| jiffies_till_next_fqs | 模块参数 | &next_fqs_jiffies_ops, &jiffies_till_next_fqs, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:511 | jiffies_till_next_fqs |
| rcu_kick_kthreads | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:512 | rcu_kick_kthreads |
| rcu_normal_wake_from_gp | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:1638 | rcu_normal_wake_from_gp |
| enable_rcu_lazy | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:3153 | enable_rcu_lazy |
| do_rcu_barrier | 模块参数 | &do_rcu_barrier_ops, &do_rcu_barrier, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/tree.c:3979 | do_rcu_barrier |
| rcu_expedited | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:63 | rcu_expedited |
| rcu_normal | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:64 | rcu_normal |
| rcu_normal_after_boot | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:67 | rcu_normal_after_boot |
| rcu_cpu_stall_ftrace_dump | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:568 | rcu_cpu_stall_ftrace_dump |
| rcu_cpu_stall_notifiers | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:570 | rcu_cpu_stall_notifiers |
| rcu_cpu_stall_suppress | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:574 | rcu_cpu_stall_suppress |
| rcu_cpu_stall_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:576 | rcu_cpu_stall_timeout |
| rcu_exp_cpu_stall_timeout | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:578 | rcu_exp_cpu_stall_timeout |
| rcu_cpu_stall_cputime | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:580 | rcu_cpu_stall_cputime |
| rcu_exp_stall_task_details | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:582 | rcu_exp_stall_task_details |
| rcu_cpu_stall_suppress_at_boot | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:589 | rcu_cpu_stall_suppress_at_boot |
| rcu_self_test | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/rcu/update.c:610 | rcu_self_test |
| holdoff | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/time/clocksource-wdtest.c:29 | holdoff |
| verify_n_cpus | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/time/clocksource.c:249 | verify_n_cpus |
| delay | 模块参数 | delay, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/preemptirq_delay_test.c:26 | delay |
| burst_size | 模块参数 | burst_size, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/preemptirq_delay_test.c:28 | burst_size |
| cpu_affinity | 模块参数 | cpu_affinity, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/preemptirq_delay_test.c:29 | cpu_affinity |
| disable_reader | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/ring_buffer_benchmark.c:38 | disable_reader |
| write_iteration | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/ring_buffer_benchmark.c:42 | write_iteration |
| producer_nice | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/ring_buffer_benchmark.c:51 | producer_nice |
| consumer_nice | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/ring_buffer_benchmark.c:54 | consumer_nice |
| producer_fifo | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/ring_buffer_benchmark.c:57 | producer_fifo |
| consumer_fifo | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | kernel/trace/ring_buffer_benchmark.c:60 | consumer_fifo |
| run | 模块参数 | &run_ops, &dhry_run, 0200 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/dhry_run.c:23 | run |
| iterations | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/dhry_run.c:27 | iterations |
| verbose | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/dynamic_debug.c:76 | verbose |
| char *param | 模块参数 | char *val, const char *module | - | AI 可经模块参数控制该驱动/子系统行为 | lib/dynamic_debug.c:1306 | char *param |
| verbose | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/globtest.c:12 | verbose |
| name | 模块参数 | type, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/interval_tree_test.c:13 | name |
| priority | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/memory-notifier-error-inject.c:9 | priority |
| priority | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/netdev-notifier-error-inject.c:9 | priority |
| backtrace_idle | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/nmi_backtrace.c:92 | backtrace_idle |
| priority | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/of-reconfig-notifier-error-inject.c:9 | priority |
| priority | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/pm-notifier-error-inject.c:9 | priority |
| name | 模块参数 | type, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/rbtree_test.c:11 | name |
| test_id | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_bpf.c:14990 | test_id |
| test_range | 模块参数 | int, NULL, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_bpf.c:14993 | test_range |
| do_prints | 模块参数 | &param_ops_do_prints, NULL, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_dynamic_debug.c:30 | do_prints |
| _flags##_##_model | 模块参数 | &param_ops_dyndbg_classes, &_flags##_model, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_dynamic_debug.c:49 | _flags##_##_model |
| spm_addr_dev0 | 模块参数 | long, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_hmm.c:52 | spm_addr_dev0 |
| spm_addr_dev1 | 模块参数 | long, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_hmm.c:57 | spm_addr_dev1 |
| max_mem | 模块参数 | long, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_kho.c:30 | max_mem |
| force_init_test | 模块参数 | bool_enable_only, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_kmod.c:34 | force_init_test |
| start_driver | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_kmod.c:38 | start_driver |
| start_test_fs | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_kmod.c:42 | start_test_fs |
| time_secs | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:20 | time_secs |
| time_nsecs | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:24 | time_nsecs |
| cooldown_secs | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:28 | cooldown_secs |
| cooldown_nsecs | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:32 | cooldown_nsecs |
| iterations | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:36 | iterations |
| all_cpus | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:40 | all_cpus |
| state | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:45 | state |
| use_hrtimer | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:49 | use_hrtimer |
| iowait | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:53 | iowait |
| lock_read | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:57 | lock_read |
| lock_single | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:61 | lock_single |
| reacquire_locks | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:65 | reacquire_locks |
| touch_softlockup | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:69 | touch_softlockup |
| touch_hardlockup | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:73 | touch_hardlockup |
| call_cond_resched | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:77 | call_cond_resched |
| measure_lock_wait | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:81 | measure_lock_wait |
| lock_wait_threshold | 模块参数 | ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:85 | lock_wait_threshold |
| disable_irq | 模块参数 | test_disable_irq, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:89 | disable_irq |
| disable_softirq | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:93 | disable_softirq |
| disable_preempt | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:97 | disable_preempt |
| lock_rcu | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:101 | lock_rcu |
| lock_mmap_sem | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:105 | lock_mmap_sem |
| alloc_pages_order | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:129 | alloc_pages_order |
| alloc_pages_atomic | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:137 | alloc_pages_atomic |
| reallocate_pages | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:141 | reallocate_pages |
| lock_inode | 模块参数 | test_lock_inode, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:151 | lock_inode |
| lock_mapping | 模块参数 | test_lock_mapping, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:155 | lock_mapping |
| lock_sb_umount | 模块参数 | test_lock_sb_umount, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_lockup.c:159 | lock_sb_umount |
| parm_entries | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_rhashtable.c:31 | parm_entries |
| runs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_rhashtable.c:35 | runs |
| max_size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_rhashtable.c:39 | max_size |
| shrinking | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_rhashtable.c:43 | shrinking |
| size | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_rhashtable.c:47 | size |
| tcount | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_rhashtable.c:51 | tcount |
| enomem_retry | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_rhashtable.c:55 | enomem_retry |
| name | 模块参数 | type, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/test_vmalloc.c:23 | name |
| strict | 模块参数 | sw842_strict, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/842/842_compress.c:36 | strict |
| action | 模块参数 | action_param, charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/executor.c:30 | action |
| autorun | 模块参数 | autorun_param, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/executor.c:50 | autorun |
| filter_glob | 模块参数 | filter_glob_param, charp, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/executor.c:62 | filter_glob |
| filter | 模块参数 | filter_param, charp, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/executor.c:65 | filter |
| filter_action | 模块参数 | filter_action_param, charp, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/executor.c:68 | filter_action |
| enable | 模块参数 | enable_param, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/test.c:69 | enable |
| timeout | 模块参数 | kunit_base_timeout, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/test.c:76 | timeout |
| stats_enabled | 模块参数 | kunit_stats_enabled, int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/kunit/test.c:86 | stats_enabled |
| name | 模块参数 | type, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | lib/reed_solomon/test_rslib.c:29 | name |
| verbose | 模块参数 | kmemleak_verbose, bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/kmemleak.c:245 | verbose |
| memmap_on_memory | 模块参数 | &memmap_mode_ops, &memmap_mode, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/memory_hotplug.c:116 | memmap_on_memory |
| online_policy | 模块参数 | &online_policy_ops, &online_policy, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/memory_hotplug.c:170 | online_policy |
| auto_movable_ratio | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/memory_hotplug.c:183 | auto_movable_ratio |
| auto_movable_numa_aware | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/memory_hotplug.c:193 | auto_movable_numa_aware |
| page_reporting_order | 模块参数 | &page_reporting_param_ops, &page_reporting_order, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/page_reporting.c:36 | page_reporting_order |
| enable | 模块参数 | secretmem_enable, bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/secretmem.c:39 | enable |
| shuffle | 模块参数 | &shuffle_param_ops, &shuffle_param, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/shuffle.c:30 | shuffle |
| rcu_min_cached_objs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/slab_common.c:1316 | rcu_min_cached_objs |
| rcu_delay_page_cache_fill_msec | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/slab_common.c:1327 | rcu_delay_page_cache_fill_msec |
| enabled | 模块参数 | &zswap_enabled_param_ops, &zswap_enabled, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/zswap.c:96 | enabled |
| compressor | 模块参数 | &zswap_compressor_param_ops, &zswap_compressor, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/zswap.c:107 | compressor |
| max_pool_percent | 模块参数 | zswap_max_pool_percent, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/zswap.c:112 | max_pool_percent |
| accept_threshold_percent | 模块参数 | zswap_accept_thr_percent, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/zswap.c:116 | accept_threshold_percent |
| shrinker_enabled | 模块参数 | zswap_shrinker_enabled, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/zswap.c:122 | shrinker_enabled |
| commit_inputs | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:42 | commit_inputs |
| hot_thres_access_freq | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:53 | hot_thres_access_freq |
| cold_min_age | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:64 | cold_min_age |
| monitor_region_start | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:103 | monitor_region_start |
| monitor_region_end | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:112 | monitor_region_end |
| addr_unit | 模块参数 | &addr_unit_param_ops, &addr_unit, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:315 | addr_unit |
| enabled | 模块参数 | &enabled_param_ops, &enabled, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:360 | enabled |
| kdamond_pid | 模块参数 | &kdamond_pid_param_ops, NULL, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/lru_sort.c:398 | kdamond_pid |
| commit_inputs | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:42 | commit_inputs |
| min_age | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:51 | min_age |
| quota_mem_pressure_us | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:78 | quota_mem_pressure_us |
| quota_autotune_feedback | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:93 | quota_autotune_feedback |
| monitor_region_start | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:120 | monitor_region_start |
| monitor_region_end | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:129 | monitor_region_end |
| skip_anon | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:145 | skip_anon |
| addr_unit | 模块参数 | &addr_unit_param_ops, &addr_unit, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:319 | addr_unit |
| enabled | 模块参数 | &enabled_param_ops, &enabled, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:364 | enabled |
| kdamond_pid | 模块参数 | &kdamond_pid_param_ops, NULL, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/reclaim.c:402 | kdamond_pid |
| enabled | 模块参数 | &enabled_param_ops, NULL, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/stat.c:32 | enabled |
| estimated_memory_bandwidth | 模块参数 | ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/stat.c:36 | estimated_memory_bandwidth |
| memory_idle_ms_percentiles | 模块参数 | long, NULL, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/stat.c:41 | memory_idle_ms_percentiles |
| aggr_interval_us | 模块参数 | ulong, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/damon/stat.c:46 | aggr_interval_us |
| sample_interval | 模块参数 | &sample_interval_param_ops, &kfence_sample_interval, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/kfence/core.c:98 | sample_interval |
| skip_covered_thresh | 模块参数 | kfence_skip_covered_thresh, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/kfence/core.c:102 | skip_covered_thresh |
| burst | 模块参数 | kfence_burst, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/kfence/core.c:106 | burst |
| deferrable | 模块参数 | kfence_deferrable, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/kfence/core.c:110 | deferrable |
| check_on_panic | 模块参数 | kfence_check_on_panic, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/kfence/core.c:114 | check_on_panic |
| panic | 模块参数 | panic_on_kmsan, int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | mm/kmsan/report.c:33 | panic |
| garp_join_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/802/garp.c:22 | garp_join_time |
| mrp_join_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/802/mrp.c:22 | mrp_join_time |
| mrp_periodic_time | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/802/mrp.c:26 | mrp_periodic_time |
| debug | 模块参数 | p9_debug_level, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/9p/mod.c:28 | debug |
| routing_algo | 模块参数 | &batadv_param_ops_ra, &batadv_param_string_ra, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/batman-adv/bat_algo.c:147 | routing_algo |
| disable_ertm | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/l2cap_core.c:7923 | disable_ertm |
| enable_ecred | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/l2cap_core.c:7926 | enable_ecred |
| disable_esco | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/sco.c:1641 | disable_esco |
| compress_src | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/bnep/core.c:796 | compress_src |
| compress_dst | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/bnep/core.c:799 | compress_dst |
| disable_cfc | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/rfcomm/core.c:2304 | disable_cfc |
| channel_mtu | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/rfcomm/core.c:2307 | channel_mtu |
| l2cap_ertm | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/bluetooth/rfcomm/core.c:2310 | l2cap_ertm |
| stats_timer | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/can/af_can.c:76 | stats_timer |
| max_hops | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/can/gw.c:74 | max_hops |
| max_pdu_size | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/can/isotp.c:101 | max_pdu_size |
| supported_features | 模块参数 | &param_ops_supported_features, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ceph/ceph_common.c:58 | supported_features |
| carrier_timeout | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/core/netpoll.c:59 | carrier_timeout |
| pg_count_d | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/core/pktgen.c:4126 | pg_count_d |
| pg_delay_d | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/core/pktgen.c:4128 | pg_delay_d |
| pg_clone_skb_d | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/core/pktgen.c:4130 | pg_clone_skb_d |
| debug | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/core/pktgen.c:4132 | debug |
| debug | 模块参数 | dns_resolver_debug, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/dns_resolver/dns_key.c:42 | debug |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/ipip.c:116 | log_ecn_error |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/ip_gre.c:107 | log_ecn_error |
| fast_convergence | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_bic.c:36 | fast_convergence |
| max_increment | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_bic.c:38 | max_increment |
| low_window | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_bic.c:40 | low_window |
| beta | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_bic.c:42 | beta |
| initial_ssthresh | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_bic.c:44 | initial_ssthresh |
| smooth_part | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_bic.c:46 | smooth_part |
| window | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cdg.c:46 | window |
| backoff_beta | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cdg.c:48 | backoff_beta |
| backoff_factor | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cdg.c:50 | backoff_factor |
| hystart_detect | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cdg.c:52 | hystart_detect |
| use_ineff | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cdg.c:55 | use_ineff |
| use_shadow | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cdg.c:57 | use_shadow |
| use_tolerance | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cdg.c:59 | use_tolerance |
| fast_convergence | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:65 | fast_convergence |
| beta | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:67 | beta |
| initial_ssthresh | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:69 | initial_ssthresh |
| bic_scale | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:71 | bic_scale |
| tcp_friendliness | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:73 | tcp_friendliness |
| hystart | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:75 | hystart |
| hystart_detect | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:77 | hystart_detect |
| hystart_low_window | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:80 | hystart_low_window |
| hystart_ack_delta_us | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_cubic.c:82 | hystart_ack_delta_us |
| dctcp_shift_g | 模块参数 | &dctcp_shift_g_ops, &dctcp_shift_g, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_dctcp.c:72 | dctcp_shift_g |
| dctcp_alpha_on_init | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_dctcp.c:76 | dctcp_alpha_on_init |
| use_rtt_scaling | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_htcp.c:19 | use_rtt_scaling |
| use_bandwidth_switch | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_htcp.c:23 | use_bandwidth_switch |
| rtt0 | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_hybla.c:30 | rtt0 |
| win_thresh | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_illinois.c:36 | win_thresh |
| theta | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_illinois.c:40 | theta |
| nv_pad | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_nv.c:73 | nv_pad |
| nv_reset_period | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_nv.c:75 | nv_reset_period |
| nv_min_cwnd | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_nv.c:77 | nv_min_cwnd |
| alpha | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_vegas.c:48 | alpha |
| beta | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_vegas.c:50 | beta |
| gamma | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/tcp_vegas.c:52 | gamma |
| forward | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/netfilter/iptable_filter.c:35 | forward |
| raw_before_defrag | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv4/netfilter/iptable_raw.c:17 | raw_before_defrag |
| disable | 模块参数 | disable_ipv6_mod, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/af_inet6.c:91 | disable |
| disable_ipv6 | 模块参数 | ipv6_defaults.disable_ipv6, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/af_inet6.c:94 | disable_ipv6 |
| autoconf | 模块参数 | ipv6_defaults.autoconf, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/af_inet6.c:97 | autoconf |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/ip6_gre.c:59 | log_ecn_error |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/ip6_tunnel.c:69 | log_ecn_error |
| log_ecn_error | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/sit.c:67 | log_ecn_error |
| forward | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/netfilter/ip6table_filter.c:34 | forward |
| raw_before_defrag | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | net/ipv6/netfilter/ip6table_raw.c:16 | raw_before_defrag |
| max_nullfunc_tries | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/mac80211/mlme.c:54 | max_nullfunc_tries |
| max_probe_tries | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/mac80211/mlme.c:59 | max_probe_tries |
| beacon_loss_count | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/mac80211/mlme.c:72 | beacon_loss_count |
| probe_wait_ms | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/mac80211/mlme.c:87 | probe_wait_ms |
| ieee80211_default_rc_algo | 模块参数 | charp, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/mac80211/rate.c:27 | ieee80211_default_rc_algo |
| minstrel_vht_only | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/mac80211/rc80211_minstrel_ht.c:198 | minstrel_vht_only |
| acct | 模块参数 | nf_ct_acct, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_acct.c:22 | acct |
| master_timeout | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_amanda.c:35 | master_timeout |
| ts_algo | 模块参数 | charp, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_amanda.c:37 | ts_algo |
| expect_hashsize | 模块参数 | nf_ct_expect_hsize, uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_expect.c:734 | expect_hashsize |
| ports | 模块参数 | ushort, &ports_c, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_ftp.c:41 | ports |
| loose | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_ftp.c:44 | loose |
| default_rrq_ttl | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_h323_main.c:41 | default_rrq_ttl |
| gkrouted_only | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_h323_main.c:45 | gkrouted_only |
| callforward_filter | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_h323_main.c:49 | callforward_filter |
| ports | 模块参数 | ushort, &ports_c, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_irc.c:50 | ports |
| max_dcc_channels | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_irc.c:52 | max_dcc_channels |
| dcc_timeout | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_irc.c:55 | dcc_timeout |
| timeout | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_netbios_ns.c:33 | timeout |
| ports | 模块参数 | ushort, &ports_c, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_sane.c:40 | ports |
| ports | 模块参数 | ushort, &ports_c, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_sip.c:41 | ports |
| sip_timeout | 模块参数 | uint, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_sip.c:45 | sip_timeout |
| sip_direct_signalling | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_sip.c:49 | sip_direct_signalling |
| sip_direct_media | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_sip.c:54 | sip_direct_media |
| sip_external_media | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_sip.c:59 | sip_external_media |
| timeout | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_snmp.c:25 | timeout |
| enable_hooks | 模块参数 | bool, 0000 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_standalone.c:30 | enable_hooks |
| ports | 模块参数 | ushort, &ports_c, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_tftp.c:32 | ports |
| tstamp | 模块参数 | nf_ct_tstamp, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/nf_conntrack_timestamp.c:19 | tstamp |
| ip_list_tot | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/xt_recent.c:48 | ip_list_tot |
| ip_list_hash_size | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/xt_recent.c:49 | ip_list_hash_size |
| ip_list_perms | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/xt_recent.c:50 | ip_list_perms |
| ip_list_uid | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/xt_recent.c:51 | ip_list_uid |
| ip_list_gid | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/xt_recent.c:52 | ip_list_gid |
| ip_pkt_list_tot | 模块参数 | uint, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/xt_recent.c:61 | ip_pkt_list_tot |
| max_sets | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/ipset/ip_set_core.c:48 | max_sets |
| conn_tab_bits | 模块参数 | ip_vs_conn_tab_bits, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/ipvs/ip_vs_conn.c:48 | conn_tab_bits |
| ports | 模块参数 | ushort, &ports_count, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netfilter/ipvs/ip_vs_ftp.c:63 | ports |
| nr_ndevs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/netrom/af_netrom.c:1495 | nr_ndevs |
| rds_ib_mr_1m_pool_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rds/ib.c:54 | rds_ib_mr_1m_pool_size |
| rds_ib_mr_8k_pool_size | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rds/ib.c:56 | rds_ib_mr_8k_pool_size |
| rds_ib_retry_count | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rds/ib.c:58 | rds_ib_retry_count |
| send_batch_count | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rds/send.c:56 | send_batch_count |
| default_state | 模块参数 | rfkill_default_state, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rfkill/core.c:111 | default_state |
| master_switch_mode | 模块参数 | rfkill_master_switch_mode, uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rfkill/input.c:35 | master_switch_mode |
| rose_ndevs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rose/af_rose.c:1663 | rose_ndevs |
| debug | 模块参数 | rxrpc_debug, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/rxrpc/af_rxrpc.c:31 | debug |
| htb_rate_est | 模块参数 | int, 0640 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sched/sch_htb.c:66 | htb_rate_est |
| max_equalizers | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sched/sch_teql.c:471 | max_equalizers |
| no_checksums | 模块参数 | sctp_checksum_disable, bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sctp/protocol.c:1744 | no_checksums |
| auth_hashtable_size | 模块参数 | auth_hashbits, hashtbl_sz, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/auth.c:91 | auth_hashtable_size |
| auth_max_cred_cachesize | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/auth.c:95 | auth_max_cred_cachesize |
| svc_rpc_per_connection_limit | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/svc_xprt.c:27 | svc_rpc_per_connection_limit |
| min_resvport | 模块参数 | xprt_min_resvport, portnr, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/xprtsock.c:3720 | min_resvport |
| max_resvport | 模块参数 | xprt_max_resvport, portnr, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/xprtsock.c:3721 | max_resvport |
| tcp_slot_table_entries | 模块参数 | xprt_tcp_slot_table_entries, slot_table_size, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/xprtsock.c:3755 | tcp_slot_table_entries |
| tcp_max_slot_table_entries | 模块参数 | xprt_max_tcp_slot_table_entries, max_slot_table_size, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/xprtsock.c:3757 | tcp_max_slot_table_entries |
| udp_slot_table_entries | 模块参数 | xprt_udp_slot_table_entries, slot_table_size, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/xprtsock.c:3759 | udp_slot_table_entries |
| expired_cred_retry_delay | 模块参数 | gss_expired_cred_retry_delay, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/auth_gss/auth_gss.c:2294 | expired_cred_retry_delay |
| key_expire_timeo | 模块参数 | gss_key_expire_timeo, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/sunrpc/auth_gss/auth_gss.c:2300 | key_expire_timeo |
| cfg80211_disable_40mhz_24ghz | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/wireless/core.c:53 | cfg80211_disable_40mhz_24ghz |
| ieee80211_regdom | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | net/wireless/reg.c:291 | ieee80211_regdom |
| bss_entries_limit | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | net/wireless/scan.c:74 | bss_entries_limit |
| node0_start_addr | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:21 | node0_start_addr |
| node0_end_addr | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:24 | node0_end_addr |
| node1_start_addr | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:27 | node1_start_addr |
| node1_end_addr | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:30 | node1_end_addr |
| node0_mem_used_bp | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:33 | node0_mem_used_bp |
| node0_mem_free_bp | 模块参数 | ulong, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:36 | node0_mem_free_bp |
| enabled | 模块参数 | &enabled_param_ops, &enabled, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:47 | enabled |
| detect_node_addresses | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/mtier.c:51 | detect_node_addresses |
| target_pid | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/prcl.c:20 | target_pid |
| enabled | 模块参数 | &enabled_param_ops, &enabled, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/prcl.c:31 | enabled |
| target_pid | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/wsse.c:21 | target_pid |
| enabled | 模块参数 | &enabled_param_ops, &enabled, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/damon/wsse.c:32 | enabled |
| stackdump | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/fprobe/fprobe_example.c:35 | stackdump |
| use_trace | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/fprobe/fprobe_example.c:39 | use_trace |
| nr_function_calls | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:16 | nr_function_calls |
| nr_ops_relevant | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:25 | nr_ops_relevant |
| nr_ops_irrelevant | 模块参数 | uint, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:34 | nr_ops_irrelevant |
| save_regs | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:42 | save_regs |
| assist_recursion | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:46 | assist_recursion |
| assist_rcu | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:50 | assist_rcu |
| check_count | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:59 | check_count |
| persist | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/ftrace/ftrace-ops.c:68 | persist |
| sleep_secs | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/livepatch/livepatch-callbacks-busymod.c:31 | sleep_secs |
| pre_patch_ret | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/livepatch/livepatch-callbacks-demo.c:88 | pre_patch_ret |
| count | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/rpmsg/rpmsg_client_sample.c:19 | count |
| count | 模块参数 | max_mbytes, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/vfio-mdev/mbochs.c:95 | count |
| count | 模块参数 | mdpy_driver.max_instances, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | samples/vfio-mdev/mdpy.c:759 | count |
| hash_policy | 模块参数 | aa_g_hash_policy, aabool, S_IRUSR \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1843 | hash_policy |
| export_binary | 模块参数 | aa_g_export_binary, aabool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1849 | export_binary |
| rawdata_compression_level | 模块参数 | aa_g_rawdata_compression_level, aacompressionlevel, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1854 | rawdata_compression_level |
| audit_header | 模块参数 | aa_g_audit_header, aabool, S_IRUSR \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1871 | audit_header |
| lock_policy | 模块参数 | aa_g_lock_policy, aalockpolicy, S_IRUSR \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1879 | lock_policy |
| logsyscall | 模块参数 | aa_g_logsyscall, aabool, S_IRUSR \| S_IWUSR | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1884 | logsyscall |
| path_max | 模块参数 | aa_g_path_max, aauint, S_IRUSR | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1888 | path_max |
| paranoid_load | 模块参数 | aa_g_paranoid_load, aabool, S_IRUGO | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1896 | paranoid_load |
| enabled | 模块参数 | apparmor_enabled, aaintbool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | security/apparmor/lsm.c:1907 | enabled |
| ahash_minsize | 模块参数 | ima_ahash_minsize, ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | security/integrity/ima/ima_crypto.c:27 | ahash_minsize |
| ahash_bufsize | 模块参数 | ima_bufsize, bufsize, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | security/integrity/ima/ima_crypto.c:54 | ahash_bufsize |
| success_audit | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | security/ipe/eval.c:390 | success_audit |
| enforce | 模块参数 | bool, 0400 | - | AI 可经模块参数控制该驱动/子系统行为 | security/ipe/eval.c:392 | enforce |
| user_decrypted_data | 模块参数 | bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | security/keys/encrypted-keys/encrypted.c:77 | user_decrypted_data |
| rng | 模块参数 | trusted_rng, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | security/keys/trusted-keys/trusted_core.c:29 | rng |
| source | 模块参数 | trusted_key_source, charp, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | security/keys/trusted-keys/trusted_core.c:33 | source |
| dcp_use_otp_key | 模块参数 | use_otp_key, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | security/keys/trusted-keys/trusted_dcp.c:65 | dcp_use_otp_key |
| dcp_skip_zk_test | 模块参数 | skip_zk_test, bool, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | security/keys/trusted-keys/trusted_dcp.c:69 | dcp_skip_zk_test |
| enforce | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | security/loadpin/loadpin.c:442 | enforce |
| preclaim_oss | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sound_core.c:142 | preclaim_oss |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/aoa/core/alsa.c:11 | index |
| force | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/aoa/soundbus/i2sbus/core.c:30 | force |
| max_user_ctl_alloc_size | 模块参数 | max_user_ctl_alloc_size, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/control.c:24 | max_user_ctl_alloc_size |
| slots | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/init.c:44 | slots |
| preallocate_dma | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/pcm_memory.c:20 | preallocate_dma |
| maximum_substreams | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/pcm_memory.c:24 | maximum_substreams |
| max_alloc_per_card | 模块参数 | ulong, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/pcm_memory.c:30 | max_alloc_per_card |
| midi_map | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/rawmidi.c:33 | midi_map |
| amidi_map | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/rawmidi.c:35 | amidi_map |
| major | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/sound.c:30 | major |
| cards_limit | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/sound.c:32 | cards_limit |
| timer_limit | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/timer.c:41 | timer_limit |
| timer_tstamp_monotonic | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/timer.c:43 | timer_tstamp_monotonic |
| dsp_map | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/oss/pcm_oss.c:42 | dsp_map |
| adsp_map | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/oss/pcm_oss.c:44 | adsp_map |
| nonblock_open | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/oss/pcm_oss.c:46 | nonblock_open |
| seq_client_load | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq.c:46 | seq_client_load |
| seq_default_timer_class | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq.c:48 | seq_default_timer_class |
| seq_default_timer_sclass | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq.c:50 | seq_default_timer_sclass |
| seq_default_timer_card | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq.c:52 | seq_default_timer_card |
| seq_default_timer_device | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq.c:54 | seq_default_timer_device |
| seq_default_timer_subdevice | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq.c:56 | seq_default_timer_subdevice |
| seq_default_timer_resolution | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq.c:58 | seq_default_timer_resolution |
| ports | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq_dummy.c:57 | ports |
| duplex | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq_dummy.c:59 | duplex |
| ump | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq_dummy.c:64 | ump |
| output_buffer_size | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq_midi.c:32 | output_buffer_size |
| input_buffer_size | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/seq_midi.c:35 | input_buffer_size |
| maxqlen | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/core/seq/oss/seq_oss_init.c:27 | maxqlen |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/aloop.c:47 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/aloop.c:49 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/aloop.c:51 | enable |
| pcm_substreams | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/aloop.c:53 | pcm_substreams |
| pcm_notify | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/aloop.c:55 | pcm_notify |
| timer_source | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/aloop.c:57 | timer_source |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:63 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:65 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:67 | enable |
| model | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:69 | model |
| pcm_devs | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:71 | pcm_devs |
| pcm_substreams | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:73 | pcm_substreams |
| midi_devs | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:75 | midi_devs |
| mixer_volume_level_min | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:77 | mixer_volume_level_min |
| mixer_volume_level_max | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:79 | mixer_volume_level_max |
| fake_buffer | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:81 | fake_buffer |
| hrtimer | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/dummy.c:84 | hrtimer |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mtpav.c:69 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mtpav.c:71 | id |
| hwports | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mtpav.c:77 | hwports |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mts64.c:31 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mts64.c:33 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mts64.c:35 | enable |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:75 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:77 | id |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:79 | enable |
| fill_mode | 模块参数 | short, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:81 | fill_mode |
| inject_delay | 模块参数 | int, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:83 | inject_delay |
| inject_hwpars_err | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:85 | inject_hwpars_err |
| inject_prepare_err | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:87 | inject_prepare_err |
| inject_trigger_err | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:89 | inject_trigger_err |
| inject_open_err | 模块参数 | bool, 0600 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcmtest.c:91 | inject_open_err |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/portman2x4.c:50 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/portman2x4.c:52 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/portman2x4.c:54 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:67 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:69 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:71 | enable |
| speed | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:77 | speed |
| base | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:79 | base |
| outs | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:81 | outs |
| ins | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:83 | ins |
| droponfull | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:85 | droponfull |
| adaptor | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/serial-u16550.c:88 | adaptor |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/virmidi.c:54 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/virmidi.c:56 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/virmidi.c:58 | enable |
| midi_devs | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/virmidi.c:60 | midi_devs |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mpu401/mpu401.c:31 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mpu401/mpu401.c:33 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mpu401/mpu401.c:35 | enable |
| pnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mpu401/mpu401.c:38 | pnp |
| uart_enter | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/mpu401/mpu401.c:45 | uart_enter |
| use_internal_drums | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/opl3/opl3_seq.c:22 | use_internal_drums |
| volume_boost | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/opl4/opl4_seq.c:46 | volume_boost |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcsp/pcsp.c:32 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcsp/pcsp.c:34 | id |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcsp/pcsp.c:36 | enable |
| nopcm | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcsp/pcsp.c:38 | nopcm |
| nforce_wa | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/drivers/pcsp/pcsp_lib.c:20 | nforce_wa |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/bebob/bebob.c:24 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/bebob/bebob.c:26 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/bebob/bebob.c:28 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/fireworks/fireworks.c:29 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/fireworks/fireworks.c:31 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/fireworks/fireworks.c:33 | enable |
| resp_buf_size | 模块参数 | snd_efw_resp_buf_size, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/fireworks/fireworks.c:35 | resp_buf_size |
| resp_buf_debug | 模块参数 | snd_efw_resp_buf_debug, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/firewire/fireworks/fireworks.c:38 | resp_buf_debug |
| static_hdmi_pcm | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/codecs/hdmi/hdmi.c:39 | static_hdmi_pcm |
| enable_acomp | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/codecs/hdmi/hdmi.c:43 | enable_acomp |
| enable_all_pins | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/codecs/hdmi/hdmi.c:47 | enable_all_pins |
| enable_silent_stream | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/codecs/hdmi/intelhdmi.c:18 | enable_silent_stream |
| firmware_autostart | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/codecs/side-codecs/cs35l41_hda.c:92 | firmware_autostart |
| dump_coef | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/common/proc.c:18 | dump_coef |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:125 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:127 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:129 | enable |
| model | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:131 | model |
| position_fix | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:133 | position_fix |
| bdl_pos_adj | 模块参数 | int, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:136 | bdl_pos_adj |
| probe_mask | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:138 | probe_mask |
| probe_only | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:140 | probe_only |
| jackpoll_ms | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:142 | jackpoll_ms |
| single_cmd | 模块参数 | bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:144 | single_cmd |
| enable_msi | 模块参数 | bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:147 | enable_msi |
| patch | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:150 | patch |
| beep_mode | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:154 | beep_mode |
| dmic_detect | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:158 | dmic_detect |
| ctl_dev_id | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:162 | ctl_dev_id |
| power_save | 模块参数 | xint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:174 | power_save |
| pm_blacklist | 模块参数 | bint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:179 | pm_blacklist |
| power_save_controller | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:187 | power_save_controller |
| align_buffer_size | 模块参数 | bint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:196 | align_buffer_size |
| snoop | 模块参数 | hda_snoop, bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/intel.c:202 | snoop |
| power_save | 模块参数 | bint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/controllers/tegra.c:95 | power_save |
| gpu_bind | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/core/i915.c:16 | gpu_bind |
| dsp_driver | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/core/intel-dsp-config.c:20 | dsp_driver |
| sdw_link_mask | 模块参数 | ctrl_link_mask, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/core/intel-sdw-acpi.c:22 | sdw_link_mask |
| sdw_ctrl_addr | 模块参数 | ctrl_addr, ulong, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/hda/core/intel-sdw-acpi.c:26 | sdw_ctrl_addr |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/adlib.c:25 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/adlib.c:27 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/adlib.c:29 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/als100.c:41 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/als100.c:43 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/als100.c:45 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/azt2320.c:49 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/azt2320.c:51 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/azt2320.c:53 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cmi8328.c:50 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cmi8328.c:52 | id |
| gameport | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cmi8328.c:69 | gameport |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cmi8330.c:72 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cmi8330.c:74 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cmi8330.c:76 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cmi8330.c:79 | isapnp |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es18xx.c:1903 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es18xx.c:1905 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es18xx.c:1907 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es18xx.c:1910 | isapnp |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opl3sa2.c:42 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opl3sa2.c:44 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opl3sa2.c:46 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opl3sa2.c:49 | isapnp |
| opl3sa3_ymode | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opl3sa2.c:68 | opl3sa3_ymode |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sc6000.c:45 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sc6000.c:47 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sc6000.c:49 | enable |
| joystick | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sc6000.c:63 | joystick |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sscape.c:46 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sscape.c:49 | id |
| joystick | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sscape.c:70 | joystick |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1816a/ad1816a.c:36 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1816a/ad1816a.c:38 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1816a/ad1816a.c:40 | enable |
| clockfreq | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1816a/ad1816a.c:42 | clockfreq |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1848/ad1848.c:34 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1848/ad1848.c:36 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1848/ad1848.c:38 | enable |
| thinkpad | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/ad1848/ad1848.c:46 | thinkpad |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cs423x/cs4231.c:37 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cs423x/cs4231.c:39 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cs423x/cs4231.c:41 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cs423x/cs4236.c:42 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cs423x/cs4236.c:44 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cs423x/cs4236.c:46 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/cs423x/cs4236.c:49 | isapnp |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es1688/es1688.c:44 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es1688/es1688.c:46 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es1688/es1688.c:48 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/es1688/es1688.c:50 | isapnp |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/galaxy/galaxy.c:27 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/galaxy/galaxy.c:29 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/galaxy/galaxy.c:31 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusclassic.c:39 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusclassic.c:41 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusclassic.c:43 | enable |
| joystick_dac | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusclassic.c:53 | joystick_dac |
| channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusclassic.c:55 | channels |
| pcm_channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusclassic.c:57 | pcm_channels |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusextreme.c:47 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusextreme.c:49 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusextreme.c:51 | enable |
| joystick_dac | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusextreme.c:69 | joystick_dac |
| channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusextreme.c:71 | channels |
| pcm_channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusextreme.c:73 | pcm_channels |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusmax.c:37 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusmax.c:39 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusmax.c:41 | enable |
| joystick_dac | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusmax.c:51 | joystick_dac |
| channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusmax.c:53 | channels |
| pcm_channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/gusmax.c:55 | pcm_channels |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:62 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:64 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:66 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:69 | isapnp |
| joystick_dac | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:84 | joystick_dac |
| midi | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:86 | midi |
| pcm_channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:88 | pcm_channels |
| effect | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/gus/interwave.c:90 | effect |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/msnd/msnd_pinnacle.c:711 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/msnd/msnd_pinnacle.c:713 | id |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/msnd/msnd_pinnacle.c:742 | isapnp |
| write_ndelay | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/msnd/msnd_pinnacle.c:759 | write_ndelay |
| calibrate_signal | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/msnd/msnd_pinnacle.c:760 | calibrate_signal |
| digital | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/msnd/msnd_pinnacle.c:762 | digital |
| reset | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/msnd/msnd_pinnacle.c:764 | reset |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/miro.c:52 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/miro.c:54 | id |
| wss | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/miro.c:70 | wss |
| ide | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/miro.c:72 | ide |
| isapnp | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/miro.c:75 | isapnp |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/opti92x-ad1848.c:63 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/opti92x-ad1848.c:65 | id |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/opti92x-ad1848.c:67 | enable |
| isapnp | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/opti9xx/opti92x-ad1848.c:70 | isapnp |
| emu8000_reset_addr | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/emu8000_patch.c:16 | emu8000_reset_addr |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/jazz16.c:45 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/jazz16.c:47 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/jazz16.c:49 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb16.c:64 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb16.c:66 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb16.c:68 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb16.c:71 | isapnp |
| mic_agc | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb16.c:90 | mic_agc |
| csp | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb16.c:93 | csp |
| seq_ports | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb16.c:97 | seq_ports |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb8.c:29 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb8.c:31 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/sb/sb8.c:33 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront.c:42 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront.c:44 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront.c:46 | enable |
| isapnp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront.c:49 | isapnp |
| use_cs4232_midi | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront.c:70 | use_cs4232_midi |
| wf_raw | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:86 | wf_raw |
| fx_raw | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:88 | fx_raw |
| debug_default | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:90 | debug_default |
| wait_usecs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:92 | wait_usecs |
| sleep_interval | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:94 | sleep_interval |
| sleep_tries | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:96 | sleep_tries |
| ospath | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:98 | ospath |
| reset_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:100 | reset_time |
| ramcheck_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:102 | ramcheck_time |
| osrun_time | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/isa/wavefront/wavefront_synth.c:104 | osrun_time |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/mips/hal2.c:32 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/mips/hal2.c:34 | id |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/mips/sgio2audio.c:40 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/mips/sgio2audio.c:42 | id |
| dmasound_catchRadius | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/oss/dmasound/dmasound_core.c:200 | dmasound_catchRadius |
| numWriteBufs | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/oss/dmasound/dmasound_core.c:203 | numWriteBufs |
| writeBufSize | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/oss/dmasound/dmasound_core.c:205 | writeBufSize |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/parisc/harmony.c:50 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/parisc/harmony.c:52 | id |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ad1889.c:48 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ad1889.c:52 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ad1889.c:56 | enable |
| ac97_quirk | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ad1889.c:60 | ac97_quirk |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/als300.c:94 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/als300.c:96 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/als300.c:98 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/als4000.c:83 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/als4000.c:85 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/als4000.c:87 | enable |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp.c:34 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp.c:36 | id |
| ac97_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp.c:38 | ac97_clock |
| ac97_quirk | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp.c:40 | ac97_quirk |
| ac97_codec | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp.c:42 | ac97_codec |
| spdif_aclink | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp.c:44 | spdif_aclink |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp.c:49 | enable |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp_modem.c:31 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp_modem.c:33 | id |
| ac97_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp_modem.c:35 | ac97_clock |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/atiixp_modem.c:40 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/azt3328.c:227 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/azt3328.c:231 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/azt3328.c:235 | enable |
| seqtimer_scaling | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/azt3328.c:239 | seqtimer_scaling |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/bt87x.c:33 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/bt87x.c:35 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/bt87x.c:37 | enable |
| digital_rate | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/bt87x.c:39 | digital_rate |
| load_all | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/bt87x.c:41 | load_all |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cmipci.c:48 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cmipci.c:50 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cmipci.c:52 | enable |
| soft_ac3 | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cmipci.c:58 | soft_ac3 |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs4281.c:34 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs4281.c:36 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs4281.c:38 | enable |
| dual_codec | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs4281.c:40 | dual_codec |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs5530.c:46 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs5530.c:48 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs5530.c:50 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ens1370.c:79 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ens1370.c:81 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ens1370.c:83 | enable |
| joystick | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ens1370.c:90 | joystick |
| spdif | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ens1370.c:95 | spdif |
| lineio | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ens1370.c:97 | lineio |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1938.c:64 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1938.c:66 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1938.c:68 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:129 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:131 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:133 | enable |
| total_bufsize | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:135 | total_bufsize |
| pcm_substreams_p | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:137 | pcm_substreams_p |
| pcm_substreams_c | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:139 | pcm_substreams_c |
| clock | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:141 | clock |
| use_pm | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:143 | use_pm |
| enable_mpu | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:145 | enable_mpu |
| joystick | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:148 | joystick |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/es1968.c:151 | radio_nr |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/fm801.c:44 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/fm801.c:46 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/fm801.c:48 | enable |
| tea575x_tuner | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/fm801.c:50 | tea575x_tuner |
| radio_nr | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/fm801.c:52 | radio_nr |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:41 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:43 | id |
| ac97_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:45 | ac97_clock |
| ac97_quirk | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:47 | ac97_quirk |
| buggy_semaphore | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:49 | buggy_semaphore |
| buggy_irq | 模块参数 | bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:51 | buggy_irq |
| xbox | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:53 | xbox |
| spdif_aclink | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:55 | spdif_aclink |
| inside_vm | 模块参数 | bint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:57 | inside_vm |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:62 | enable |
| joystick | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0.c:64 | joystick |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0m.c:33 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0m.c:35 | id |
| ac97_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0m.c:37 | ac97_clock |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/intel8x0m.c:42 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/maestro3.c:51 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/maestro3.c:53 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/maestro3.c:55 | enable |
| external_amp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/maestro3.c:57 | external_amp |
| amp_gpio | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/maestro3.c:59 | amp_gpio |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme32.c:80 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme32.c:82 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme32.c:84 | enable |
| fullduplex | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme32.c:86 | fullduplex |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme96.c:39 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme96.c:41 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme96.c:43 | enable |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sis7019.c:33 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sis7019.c:35 | id |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sis7019.c:37 | enable |
| codecs | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sis7019.c:39 | codecs |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sonicvibes.c:44 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sonicvibes.c:46 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sonicvibes.c:48 | enable |
| reverb | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sonicvibes.c:50 | reverb |
| mge | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/sonicvibes.c:52 | mge |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:76 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:78 | id |
| joystick | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:83 | joystick |
| ac97_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:86 | ac97_clock |
| ac97_quirk | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:88 | ac97_quirk |
| dxs_support | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:90 | dxs_support |
| dxs_init_volume | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:92 | dxs_init_volume |
| nodelay | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:94 | nodelay |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx.c:99 | enable |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx_modem.c:46 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx_modem.c:48 | id |
| ac97_clock | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx_modem.c:50 | ac97_clock |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/via82xx_modem.c:55 | enable |
| enable_loopback | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ac97/ac97_codec.c:32 | enable_loopback |
| power_save | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ac97/ac97_codec.c:37 | power_save |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ali5451/ali5451.c:38 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ali5451/ali5451.c:40 | id |
| pcm_channels | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ali5451/ali5451.c:42 | pcm_channels |
| spdif | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ali5451/ali5451.c:44 | spdif |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ali5451/ali5451.c:49 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/asihpi.c:50 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/asihpi.c:53 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/asihpi.c:56 | enable |
| enable_hpi_hwdep | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/asihpi.c:59 | enable_hpi_hwdep |
| build_info | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/asihpi.c:66 | build_info |
| build_info | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/asihpi.c:70 | build_info |
| prealloc_stream_buf | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/hpioctl.c:42 | prealloc_stream_buf |
| hpi_debug_level | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/asihpi/hpioctl.c:49 | hpi_debug_level |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/au88x0/au88x0.c:33 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/au88x0/au88x0.c:35 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/au88x0/au88x0.c:37 | enable |
| pcifix | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/au88x0/au88x0.c:39 | pcifix |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/aw2/aw2-alsa.c:137 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/aw2/aw2-alsa.c:139 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/aw2/aw2-alsa.c:141 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ca0106/ca0106_main.c:147 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ca0106/ca0106_main.c:149 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ca0106/ca0106_main.c:151 | enable |
| subsystem | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ca0106/ca0106_main.c:153 | subsystem |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs46xx/cs46xx.c:32 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs46xx/cs46xx.c:34 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs46xx/cs46xx.c:36 | enable |
| external_amp | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs46xx/cs46xx.c:38 | external_amp |
| thinkpad | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs46xx/cs46xx.c:40 | thinkpad |
| mmap_valid | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs46xx/cs46xx.c:42 | mmap_valid |
| ac97_quirk | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs5535audio/cs5535audio.c:29 | ac97_quirk |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs5535audio/cs5535audio.c:48 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs5535audio/cs5535audio.c:50 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/cs5535audio/cs5535audio.c:52 | enable |
| use_system_timer | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ctxfi/cttimer.c:17 | use_system_timer |
| reference_rate | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ctxfi/xfi.c:25 | reference_rate |
| multiple | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ctxfi/xfi.c:27 | multiple |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ctxfi/xfi.c:34 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ctxfi/xfi.c:36 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ctxfi/xfi.c:38 | enable |
| subsystem | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ctxfi/xfi.c:40 | subsystem |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/echoaudio/echoaudio.c:20 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/echoaudio/echoaudio.c:22 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/echoaudio/echoaudio.c:24 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:37 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:39 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:41 | enable |
| extin | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:43 | extin |
| extout | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:45 | extout |
| seq_ports | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:47 | seq_ports |
| max_synth_voices | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:49 | max_synth_voices |
| max_buffer_size | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:51 | max_buffer_size |
| enable_ir | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:53 | enable_ir |
| subsystem | 模块参数 | uint, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1.c:55 | subsystem |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1x.c:41 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1x.c:43 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emu10k1x.c:45 | enable |
| high_res_gpr_volume | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/emu10k1/emufx.c:37 | high_res_gpr_volume |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1712.c:72 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1712.c:74 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1712.c:76 | enable |
| omni | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1712.c:78 | omni |
| cs8427_timeout | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1712.c:80 | cs8427_timeout |
| model | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1712.c:82 | model |
| dxr_enable | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1712.c:84 | dxr_enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1724.c:53 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1724.c:55 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1724.c:57 | enable |
| model | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ice1712/ice1724.c:59 | model |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/korg1212/korg1212.c:394 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/korg1212/korg1212.c:396 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/korg1212/korg1212.c:398 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lola/lola.c:27 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lola/lola.c:29 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lola/lola.c:31 | enable |
| granularity | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lola/lola.c:48 | granularity |
| sample_rate_min | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lola/lola.c:50 | sample_rate_min |
| debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lola/lola.c:62 | debug |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lx6464es/lx6464es.c:29 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lx6464es/lx6464es.c:31 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/lx6464es/lx6464es.c:33 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/mixart/mixart.c:40 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/mixart/mixart.c:42 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/mixart/mixart.c:44 | enable |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:51 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:53 | id |
| playback_bufsize | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:55 | playback_bufsize |
| capture_bufsize | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:57 | capture_bufsize |
| force_ac97 | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:59 | force_ac97 |
| buffer_top | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:61 | buffer_top |
| use_cache | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:63 | use_cache |
| vaio_hack | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:65 | vaio_hack |
| reset_workaround | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:67 | reset_workaround |
| reset_workaround_2 | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:69 | reset_workaround_2 |
| enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/nm256/nm256.c:74 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/oxygen.c:64 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/oxygen.c:66 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/oxygen.c:68 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/se6x.c:37 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/se6x.c:39 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/se6x.c:41 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/virtuoso.c:24 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/virtuoso.c:26 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/oxygen/virtuoso.c:28 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/pcxhr/pcxhr.c:44 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/pcxhr/pcxhr.c:46 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/pcxhr/pcxhr.c:48 | enable |
| mono | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/pcxhr/pcxhr.c:50 | mono |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/riptide/riptide.c:118 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/riptide/riptide.c:120 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/riptide/riptide.c:122 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/hdsp.c:38 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/hdsp.c:40 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/hdsp.c:42 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/hdspm.c:147 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/hdspm.c:150 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/hdspm.c:153 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/rme9652.c:31 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/rme9652.c:33 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/rme9652.c:35 | enable |
| precise_ptr | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/rme9652/rme9652.c:37 | precise_ptr |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/trident/trident.c:27 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/trident/trident.c:29 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/trident/trident.c:31 | enable |
| pcm_channels | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/trident/trident.c:33 | pcm_channels |
| wavetable_size | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/trident/trident.c:35 | wavetable_size |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/vx222/vx222.c:30 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/vx222/vx222.c:32 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/vx222/vx222.c:34 | enable |
| mic | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/vx222/vx222.c:36 | mic |
| ibl | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/vx222/vx222.c:38 | ibl |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ymfpci/ymfpci.c:31 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ymfpci/ymfpci.c:33 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ymfpci/ymfpci.c:35 | enable |
| rear_switch | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pci/ymfpci/ymfpci.c:45 | rear_switch |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pcmcia/pdaudiocf/pdaudiocf.c:30 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pcmcia/pdaudiocf/pdaudiocf.c:32 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pcmcia/pdaudiocf/pdaudiocf.c:34 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pcmcia/vx/vxpocket.c:29 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pcmcia/vx/vxpocket.c:31 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pcmcia/vx/vxpocket.c:33 | enable |
| ibl | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/pcmcia/vx/vxpocket.c:35 | ibl |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/ppc/powermac.c:27 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/ppc/powermac.c:29 | id |
| enable_beep | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/ppc/powermac.c:31 | enable_beep |
| start_delay | 模块参数 | snd_ps3_start_delay, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/ppc/snd_ps3.c:42 | start_delay |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/ppc/snd_ps3.c:48 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/ppc/snd_ps3.c:50 | id |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sh/aica.c:42 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sh/aica.c:44 | id |
| enable | 模块参数 | bool, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sh/aica.c:46 | enable |
| index | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sh/sh_dac_audio.c:32 | index |
| id | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sh/sh_dac_audio.c:34 | id |
| pmdown_time | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/soc-core.c:68 | pmdown_time |
| prealloc_buffer_size_kbytes | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/soc-generic-dmaengine-pcm.c:19 | prealloc_buffer_size_kbytes |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/amd/acp/acp-sdw-legacy-mach.c:21 | quirk |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/amd/acp/acp-sdw-sof-mach.c:21 | quirk |
| pdm_gain | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/amd/ps/ps-pdm-dma.c:23 | pdm_gain |
| pdm_gain | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/amd/renoir/acp3x-pdm-dma.c:22 | pdm_gain |
| acp_power_gating | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/amd/renoir/rn-pci-acp3x.c:20 | acp_power_gating |
| dmic_acpi_check | 模块参数 | bint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/amd/renoir/rn-pci-acp3x.c:29 | dmic_acpi_check |
| pdm_gain | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/amd/yc/acp6x-pdm-dma.c:23 | pdm_gain |
| caps_charge | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/alc5623.c:33 | caps_charge |
| modeswitch_delay | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/dmic.c:22 | modeswitch_delay |
| wakeup_delay | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/dmic.c:25 | wakeup_delay |
| quirk | 模块参数 | quirk_override, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/nau8821.c:34 | quirk |
| quirk | 模块参数 | quirk_override, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/nau8824.c:36 | quirk |
| quirk | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/rt5645.c:42 | quirk |
| quirk | 模块参数 | quirk_override, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/rt5670.c:49 | quirk |
| caps_charge | 模块参数 | int, 0 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/codecs/wm8753.c:50 | caps_charge |
| i2s_test | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/avs/board_selection.c:25 | i2s_test |
| obsolete_card_names | 模块参数 | obsolete_card_names, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/avs/board_selection.c:29 | obsolete_card_names |
| pgctl_mask | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/avs/core.c:35 | pgctl_mask |
| cgctl_mask | 模块参数 | uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/avs/core.c:39 | cgctl_mask |
| ignore_fw_version | 模块参数 | debug_ignore_fw_version, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/avs/loader.c:46 | ignore_fw_version |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/boards/bytcht_es8316.c:60 | quirk |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/boards/bytcr_rt5640.c:114 | quirk |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/boards/bytcr_rt5651.c:99 | quirk |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/boards/bytcr_wm5102.c:60 | quirk |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/boards/sof_es8336.c:57 | quirk |
| quirk | 模块参数 | quirk_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/intel/boards/sof_sdw.c:23 | quirk |
| fw_path | 模块参数 | override_fw_path, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:24 | fw_path |
| fw_filename | 模块参数 | override_fw_filename, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:28 | fw_filename |
| lib_path | 模块参数 | override_lib_path, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:32 | lib_path |
| tplg_path | 模块参数 | override_tplg_path, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:36 | tplg_path |
| tplg_filename | 模块参数 | override_tplg_filename, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:40 | tplg_filename |
| ipc_type | 模块参数 | override_ipc_type, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:44 | ipc_type |
| sof_debug | 模块参数 | sof_core_debug, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:49 | sof_debug |
| ipc_timeout | 模块参数 | sof_ipc_timeout_ms, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:55 | ipc_timeout |
| boot_timeout | 模块参数 | sof_boot_timeout_ms, uint, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/core.c:58 | boot_timeout |
| ipc4_ignore_cpc | 模块参数 | ignore_cpc, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/ipc4-topology.c:30 | ipc4_ignore_cpc |
| fw_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-acpi-dev.c:26 | fw_path |
| tplg_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-acpi-dev.c:30 | tplg_path |
| sof_acpi_debug | 模块参数 | sof_acpi_debug, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-acpi-dev.c:34 | sof_acpi_debug |
| enable | 模块参数 | sof_probes_enabled, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-client-probes.c:36 | enable |
| fw_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-of-dev.c:18 | fw_path |
| fw_filename | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-of-dev.c:22 | fw_filename |
| tplg_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-of-dev.c:26 | tplg_path |
| tplg_filename | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-of-dev.c:30 | tplg_filename |
| fw_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-pci-dev.c:24 | fw_path |
| fw_filename | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-pci-dev.c:28 | fw_filename |
| lib_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-pci-dev.c:32 | lib_path |
| tplg_path | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-pci-dev.c:36 | tplg_path |
| tplg_filename | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-pci-dev.c:40 | tplg_filename |
| sof_pci_debug | 模块参数 | sof_pci_debug, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-pci-dev.c:44 | sof_pci_debug |
| ipc_type | 模块参数 | sof_pci_ipc_type, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/sof-pci-dev.c:48 | ipc_type |
| disable_function_topology | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/topology.c:23 | disable_function_topology |
| enable_fw_debug | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/amd/acp.c:26 | enable_fw_debug |
| codec_mask | 模块参数 | hda_codec_mask, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-codec.c:25 | codec_mask |
| sof_use_tplg_nhlt | 模块参数 | hda_use_tplg_nhlt, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-dai.c:29 | sof_use_tplg_nhlt |
| enable_trace_D0I3_S0 | 模块参数 | hda_enable_trace_D0I3_S0, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-dsp.c:40 | enable_trace_D0I3_S0 |
| persistent_cl_buffer | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-loader.c:30 | persistent_cl_buffer |
| always_enable_dmi_l1 | 模块参数 | hda_always_enable_dmi_l1, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-pcm.c:35 | always_enable_dmi_l1 |
| disable_rewinds | 模块参数 | hda_disable_rewinds, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-pcm.c:39 | disable_rewinds |
| force_pause_support | 模块参数 | hda_force_pause_support, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-pcm.c:43 | force_pause_support |
| position_quirk | 模块参数 | sof_hda_position_quirk, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda-stream.c:28 | position_quirk |
| sdw_clock_stop_quirks | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda.c:56 | sdw_clock_stop_quirks |
| use_msi | 模块参数 | hda_use_msi, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda.c:465 | use_msi |
| hda_model | 模块参数 | charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda.c:472 | hda_model |
| dmic_num | 模块参数 | dmic_num_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda.c:476 | dmic_num |
| mclk_id | 模块参数 | mclk_id_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda.c:480 | mclk_id |
| bt_link_mask | 模块参数 | bt_link_mask_override, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/soc/sof/intel/hda.c:484 | bt_link_mask |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/amd7930.c:56 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/amd7930.c:58 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/amd7930.c:60 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/cs4231.c:46 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/cs4231.c:48 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/cs4231.c:50 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/dbri.c:86 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/dbri.c:88 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/dbri.c:90 | enable |
| dbri_debug | 模块参数 | int, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/sparc/dbri.c:103 | dbri_debug |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:81 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:83 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:85 | enable |
| vid | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:87 | vid |
| pid | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:89 | pid |
| device_setup | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:91 | device_setup |
| ignore_ctl_error | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:93 | ignore_ctl_error |
| autoclock | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:96 | autoclock |
| lowlatency | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:98 | lowlatency |
| quirk_alias | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:100 | quirk_alias |
| delayed_register | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:102 | delayed_register |
| implicit_fb | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:104 | implicit_fb |
| use_vmalloc | 模块参数 | snd_usb_use_vmalloc, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:106 | use_vmalloc |
| skip_validation | 模块参数 | snd_usb_skip_validation, bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:108 | skip_validation |
| quirk_flags | 模块参数 | quirkp, NULL, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/card.c:129 | quirk_flags |
| midi2_enable | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/midi2.c:27 | midi2_enable |
| midi2_ump_probe | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/midi2.c:31 | midi2_ump_probe |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/6fire/chip.c:36 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/6fire/chip.c:38 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/6fire/chip.c:40 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/caiaq/device.c:34 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/caiaq/device.c:36 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/caiaq/device.c:38 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/hiface/chip.c:32 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/hiface/chip.c:34 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/hiface/chip.c:36 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/misc/ua101.c:47 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/misc/ua101.c:49 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/misc/ua101.c:51 | enable |
| queue_length | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/misc/ua101.c:53 | queue_length |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/usx2y/us122l.c:29 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/usx2y/us122l.c:31 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/usx2y/us122l.c:33 | enable |
| index | 模块参数 | int, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/usx2y/usbusx2y.c:142 | index |
| id | 模块参数 | charp, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/usx2y/usbusx2y.c:144 | id |
| enable | 模块参数 | bool, NULL, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/usx2y/usbusx2y.c:146 | enable |
| nrpacks | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/usb/usx2y/usbusx2y.c:156 | nrpacks |
| msg_timeout_ms | 模块参数 | virtsnd_msg_timeout_ms, uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/virtio/virtio_card.c:15 | msg_timeout_ms |
| pcm_buffer_ms | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/virtio/virtio_pcm.c:12 | pcm_buffer_ms |
| pcm_periods_min | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/virtio/virtio_pcm.c:16 | pcm_periods_min |
| pcm_periods_max | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/virtio/virtio_pcm.c:20 | pcm_periods_max |
| pcm_period_ms_min | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/virtio/virtio_pcm.c:24 | pcm_period_ms_min |
| pcm_period_ms_max | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/virtio/virtio_pcm.c:28 | pcm_period_ms_max |
| index | 模块参数 | hdmi_card_index, int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/x86/intel_hdmi_audio.c:50 | index |
| id | 模块参数 | hdmi_card_id, charp, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/x86/intel_hdmi_audio.c:53 | id |
| single_port | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | sound/x86/intel_hdmi_audio.c:56 | single_port |
| size | 模块参数 | data_size, uint, 0660 | - | AI 可经模块参数控制该驱动/子系统行为 | tools/testing/crypto/chacha20-s390/test-cipher.c:359 | size |
| debug | 模块参数 | int, 0660 | - | AI 可经模块参数控制该驱动/子系统行为 | tools/testing/crypto/chacha20-s390/test-cipher.c:360 | debug |
| interleave_arithmetic | 模块参数 | int, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | tools/testing/cxl/test/cxl.c:1588 | interleave_arithmetic |
| halt_poll_ns | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | virt/kvm/kvm_main.c:83 | halt_poll_ns |
| halt_poll_ns_grow | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | virt/kvm/kvm_main.c:88 | halt_poll_ns_grow |
| halt_poll_ns_grow_start | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | virt/kvm/kvm_main.c:93 | halt_poll_ns_grow_start |
| halt_poll_ns_shrink | 模块参数 | uint, 0644 | - | AI 可经模块参数控制该驱动/子系统行为 | virt/kvm/kvm_main.c:98 | halt_poll_ns_shrink |
| allow_unsafe_mappings | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | virt/kvm/kvm_main.c:106 | allow_unsafe_mappings |
| enable_virt_at_load | 模块参数 | bool, 0444 | - | AI 可经模块参数控制该驱动/子系统行为 | virt/kvm/kvm_main.c:5592 | enable_virt_at_load |
