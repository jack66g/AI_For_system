# 10 关键数据结构

> **文档类别：** 关键结构体及其字段索引｜**生成方式：** include/linux/{sched.h,mm_types.h,fs.h,dcache.h,net.h,sock.h,netdevice.h,skbuff.h,blk-mq.h,sysctl.h} + AIKernel 字段级提取｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> 结构体数量：16。

### struct task_struct

- **路径：** include/linux/sched.h（struct task_struct）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/sched.h:820）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/sched.h:820
- **相关内核符号：** struct task_struct

| 字段 | 类型 | 注释 |
|------|------|------|
| thread_info | struct thread_info | - |
| __state | unsigned int | - |
| saved_state | unsigned int | - |
| usage | refcount_t | - |
| flags | unsigned int | - |
| ptrace | unsigned int | - |
| on_cpu | int | - |
| wake_entry | struct __call_single_node | - |
| wakee_flips | unsigned int | - |
| wakee_flip_decay_ts | unsigned long | - |
| recent_used_cpu | int | - |
| wake_cpu | int | - |
| on_rq | int | - |
| prio | int | - |
| static_prio | int | - |
| normal_prio | int | - |
| rt_priority | unsigned int | - |
| se | struct sched_entity | - |
| rt | struct sched_rt_entity | - |
| dl | struct sched_dl_entity | - |
| scx | struct sched_ext_entity | - |
| core_node | struct rb_node | - |
| core_cookie | unsigned long | - |
| core_occupation | unsigned int | - |
| sched_throttle_work | struct callback_head | - |
| throttle_node | struct list_head | - |
| throttled | bool | - |
| stats | struct sched_statistics | - |
| preempt_notifiers | struct hlist_head | - |
| btrace_seq | unsigned int | - |
| policy | unsigned int | - |
| max_allowed_capacity | unsigned long | - |
| nr_cpus_allowed | int | - |
| cpus_mask | cpumask_t | - |
| migration_disabled | unsigned short | - |
| migration_flags | unsigned short | - |
| rcu_read_lock_nesting | int | - |
| rcu_read_unlock_special | union rcu_special | - |
| rcu_node_entry | struct list_head | - |
| rcu_tasks_nvcsw | unsigned long | - |
| rcu_tasks_holdout | u8 | - |
| rcu_tasks_idx | u8 | - |
| rcu_tasks_idle_cpu | int | - |
| rcu_tasks_holdout_list | struct list_head | - |
| rcu_tasks_exit_cpu | int | - |
| rcu_tasks_exit_list | struct list_head | - |
| trc_reader_nesting | int | - |
| trc_ipi_to_cpu | int | - |
| trc_reader_special | union rcu_special | - |
| trc_holdout_list | struct list_head | - |
| trc_blkd_node | struct list_head | - |
| trc_blkd_cpu | int | - |
| sched_info | struct sched_info | - |
| tasks | struct list_head | - |
| pushable_tasks | struct plist_node | - |
| pushable_dl_tasks | struct rb_node | - |
| exit_state | int | - |
| exit_code | int | - |
| exit_signal | int | - |
| pdeath_signal | int | - |
| jobctl | unsigned long | - |
| personality | unsigned int | - |
| net_xmit | struct netdev_xmit | - |
| atomic_flags | unsigned long | - |
| restart_block | struct restart_block | - |
| pid | pid_t | - |
| tgid | pid_t | - |
| stack_canary | unsigned long | - |
| children | struct list_head | - |
| sibling | struct list_head | - |
| ptraced | struct list_head | - |
| ptrace_entry | struct list_head | - |
| thread_node | struct list_head | - |
| utime | u64 | - |
| stime | u64 | - |
| utimescaled | u64 | - |
| stimescaled | u64 | - |
| gtime | u64 | - |
| prev_cputime | struct prev_cputime | - |
| vtime | struct vtime | - |
| tick_dep_mask | atomic_t | - |
| nvcsw | unsigned long | - |
| nivcsw | unsigned long | - |
| start_time | u64 | - |
| start_boottime | u64 | - |
| min_flt | unsigned long | - |
| maj_flt | unsigned long | - |
| posix_cputimers | struct posix_cputimers | - |
| posix_cputimers_work | struct posix_cputimers_work | - |
| sysvsem | struct sysv_sem | - |
| sysvshm | struct sysv_shm | - |
| last_switch_count | unsigned long | - |
| last_switch_time | unsigned long | - |
| blocked | sigset_t | - |
| real_blocked | sigset_t | - |
| saved_sigmask | sigset_t | - |
| pending | struct sigpending | - |
| sas_ss_sp | unsigned long | - |
| sas_ss_size | size_t | - |
| sas_ss_flags | unsigned int | - |
| loginuid | kuid_t | - |
| sessionid | unsigned int | - |
| seccomp | struct seccomp | - |
| syscall_dispatch | struct syscall_user_dispatch | - |
| parent_exec_id | u64 | - |
| self_exec_id | u64 | - |
| alloc_lock | spinlock_t | - |
| pi_lock | raw_spinlock_t | - |
| wake_q | struct wake_q_node | - |
| pi_waiters | struct rb_root_cached | - |
| blocker | unsigned long | - |
| non_block_count | int | - |
| irqtrace | struct irqtrace_events | - |
| hardirq_threaded | unsigned int | - |
| hardirq_chain_key | u64 | - |
| softirqs_enabled | int | - |
| softirq_context | int | - |
| irq_config | int | - |
| softirq_disable_cnt | int | - |
| curr_chain_key | u64 | - |
| lockdep_depth | int | - |
| lockdep_recursion | unsigned int | - |
| in_ubsan | unsigned int | - |
| ptrace_message | unsigned long | - |
| ioac | struct task_io_accounting | - |
| psi_flags | unsigned int | - |
| acct_rss_mem1 | u64 | - |
| acct_vm_mem1 | u64 | - |
| acct_timexpd | u64 | - |
| mems_allowed | nodemask_t | - |
| mems_allowed_seq | seqcount_spinlock_t | - |
| cpuset_mem_spread_rotor | int | - |
| cg_list | struct list_head | - |
| closid | u32 | - |
| rmid | u32 | - |
| pi_state_list | struct list_head | - |
| futex_exit_mutex | struct mutex | - |
| futex_state | unsigned int | - |
| perf_event_mutex | struct mutex | - |
| perf_event_list | struct list_head | - |
| preempt_disable_ip | unsigned long | - |
| il_prev | short | - |
| il_weight | u8 | - |
| pref_node_fork | short | - |
| numa_scan_seq | int | - |
| numa_scan_period | unsigned int | - |
| numa_scan_period_max | unsigned int | - |
| numa_preferred_nid | int | - |
| numa_migrate_retry | unsigned long | - |
| node_stamp | u64 | - |
| last_task_numa_placement | u64 | - |
| last_sum_exec_runtime | u64 | - |
| numa_work | struct callback_head | - |
| total_numa_faults | unsigned long | - |
| numa_pages_migrated | unsigned long | - |
| rseq_len | u32 | - |
| rseq_sig | u32 | - |
| rseq_event_mask | unsigned long | - |
| mm_cid | int | - |
| last_mm_cid | int | - |
| migrate_from_cpu | int | - |
| mm_cid_active | int | - |
| cid_work | struct callback_head | - |
| tlb_ubc | struct tlbflush_unmap_batch | - |
| task_frag | struct page_frag | - |
| make_it_fail | int | - |
| fail_nth | unsigned int | - |
| nr_dirtied | int | - |
| nr_dirtied_pause | int | - |
| dirty_paused_when | unsigned long | - |
| latency_record_count | int | - |
| timer_slack_ns | u64 | - |
| default_timer_slack_ns | u64 | - |
| kasan_depth | unsigned int | - |
| kcsan_ctx | struct kcsan_ctx | - |
| kcsan_save_irqtrace | struct irqtrace_events | - |
| kcsan_stack_depth | int | - |
| kmsan_ctx | struct kmsan_ctx | - |
| curr_ret_stack | int | - |
| curr_ret_depth | int | - |
| ftrace_timestamp | unsigned long long | - |
| ftrace_sleeptime | unsigned long long | - |
| trace_overrun | atomic_t | - |
| tracing_graph_pause | atomic_t | - |
| trace_recursion | unsigned long | - |
| kcov_mode | unsigned int | - |
| kcov_size | unsigned int | - |
| kcov_handle | u64 | - |
| kcov_sequence | int | - |
| kcov_softirq | unsigned int | - |
| memcg_nr_pages_over_high | unsigned int | - |
| sequential_io | unsigned int | - |
| sequential_io_avg | unsigned int | - |
| kmap_ctrl | struct kmap_ctrl | - |
| task_state_change | unsigned long | - |
| saved_state_change | unsigned long | - |
| rcu | struct rcu_head | - |
| rcu_users | refcount_t | - |
| pagefault_disabled | int | - |
| oom_reaper_timer | struct timer_list | - |
| stack_refcount | refcount_t | - |
| patch_state | int | - |
| lowest_stack | unsigned long | - |
| prev_lowest_stack | unsigned long | - |
| kstack_offset | u32 | - |
| mce_kflags | __u64 | - |
| mce_addr | u64 | - |
| mce_kill_me | struct callback_head | - |
| mce_count | int | - |
| kretprobe_instances | struct llist_head | - |
| rethooks | struct llist_head | - |
| l1d_flush_kill | struct callback_head | - |
| unwind_info | struct unwind_task_info | - |
| thread | struct thread_struct | - |
| task | struct task_struct | - |
| thread_info | struct thread_info | - |

### struct mm_struct

- **路径：** include/linux/mm_types.h（struct mm_struct）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/mm_types.h:944）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/mm_types.h:944
- **相关内核符号：** struct mm_struct

| 字段 | 类型 | 注释 |
|------|------|------|
| mm_count | atomic_t | - |
| mm_mt | struct maple_tree | - |
| mmap_base | unsigned long | - |
| mmap_legacy_base | unsigned long | - |
| mmap_compat_base | unsigned long | - |
| mmap_compat_legacy_base | unsigned long | - |
| task_size | unsigned long | - |
| pgd | pgd_t * | - |
| membarrier_state | atomic_t | - |
| mm_users | atomic_t | - |
| mm_cid_next_scan | unsigned long | - |
| nr_cpus_allowed | unsigned int | - |
| max_nr_cid | atomic_t | - |
| cpus_allowed_lock | raw_spinlock_t | - |
| pgtables_bytes | atomic_long_t | - |
| map_count | int | - |
| page_table_lock | spinlock_t | - |
| mmap_lock | struct rw_semaphore | - |
| mmlist | struct list_head | - |
| vma_writer_wait | struct rcuwait | - |
| mm_lock_seq | seqcount_t | - |
| futex_hash_lock | struct mutex | - |
| futex_batches | unsigned long | - |
| futex_rcu | struct rcu_head | - |
| futex_atomic | atomic_long_t | - |
| hiwater_rss | unsigned long | - |
| hiwater_vm | unsigned long | - |
| total_vm | unsigned long | - |
| locked_vm | unsigned long | - |
| pinned_vm | atomic64_t | - |
| data_vm | unsigned long | - |
| exec_vm | unsigned long | - |
| stack_vm | unsigned long | - |
| def_flags | vm_flags_t | - |
| write_protect_seq | seqcount_t | - |
| arg_lock | spinlock_t | - |
| saved_e_flags | unsigned long | - |
| context | mm_context_t | - |
| flags | mm_flags_t | - |
| ioctx_lock | spinlock_t | - |
| pmd_huge_pte | pgtable_t | - |
| numa_next_scan | unsigned long | - |
| numa_scan_offset | unsigned long | - |
| numa_scan_seq | int | - |
| tlb_flush_pending | atomic_t | - |
| tlb_flush_batched | atomic_t | - |
| uprobes_state | struct uprobes_state | - |
| delayed_drop | struct rcu_head | - |
| hugetlb_usage | atomic_long_t | - |
| async_put_work | struct work_struct | - |
| ksm_merging_pages | unsigned long | - |
| ksm_rmap_items | unsigned long | - |
| ksm_zero_pages | atomic_long_t | - |
| list | struct list_head | - |
| bitmap | unsigned long | - |
| mm_id | mm_id_t | - |

### struct vm_area_struct

- **路径：** include/linux/mm_types.h（struct vm_area_struct）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/mm_types.h:813）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/mm_types.h:813
- **相关内核符号：** struct vm_area_struct

| 字段 | 类型 | 注释 |
|------|------|------|
| vm_start | unsigned long | - |
| vm_end | unsigned long | - |
| vm_freeptr | freeptr_t | - |

### struct page

- **路径：** include/linux/mm_types.h（struct page）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/mm_types.h:78）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/mm_types.h:78
- **相关内核符号：** struct page

| 字段 | 类型 | 注释 |
|------|------|------|
| flags | memdesc_flags_t | - |
| lru | struct list_head | - |
| buddy_list | struct list_head | - |
| pcp_list | struct list_head | - |
| pcp_llist | struct llist_node | - |
| __folio_index | pgoff_t | - |
| share | unsigned long | - |
| private | unsigned long | - |
| pp_magic | unsigned long | - |
| _pp_mapping_pad | unsigned long | - |
| dma_addr | unsigned long | - |
| pp_ref_count | atomic_long_t | - |
| compound_head | unsigned long | - |
| rcu_head | struct rcu_head | - |

### struct file

- **路径：** include/linux/fs.h（struct file）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/fs.h:1211）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/fs.h:1211
- **相关内核符号：** struct file

| 字段 | 类型 | 注释 |
|------|------|------|
| f_lock | spinlock_t | - |
| f_mode | fmode_t | - |
| f_flags | unsigned int | - |
| f_iocb_flags | unsigned int | - |
| f_path | const struct path | - |
| __f_path | struct path | - |

### struct inode

- **路径：** include/linux/fs.h（struct inode）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/fs.h:793）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/fs.h:793
- **相关内核符号：** struct inode

| 字段 | 类型 | 注释 |
|------|------|------|
| i_mode | umode_t | - |
| i_opflags | unsigned short | - |
| i_uid | kuid_t | - |
| i_gid | kgid_t | - |
| i_flags | unsigned int | - |
| i_ino | unsigned long | - |
| i_nlink | const unsigned int | - |
| __i_nlink | unsigned int | - |

### struct super_block

- **路径：** include/linux/fs.h（struct super_block）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/fs.h:1446）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/fs.h:1446
- **相关内核符号：** struct super_block

| 字段 | 类型 | 注释 |
|------|------|------|
| s_list | struct list_head | - |
| s_dev | dev_t | - |
| s_blocksize_bits | unsigned char | - |
| s_blocksize | unsigned long | - |
| s_maxbytes | loff_t | - |
| s_flags | unsigned long | - |
| s_iflags | unsigned long | - |
| s_magic | unsigned long | - |
| s_umount | struct rw_semaphore | - |
| s_count | int | - |
| s_active | atomic_t | - |
| s_encoding_flags | __u16 | - |
| s_roots | struct hlist_bl_head | - |
| s_instances | struct hlist_node | - |
| s_quota_types | unsigned int | - |
| s_dquot | struct quota_info | - |
| s_writers | struct sb_writers | - |
| s_time_gran | u32 | - |
| s_time_min | time64_t | - |
| s_time_max | time64_t | - |
| s_fsnotify_mask | u32 | - |
| s_uuid | uuid_t | - |
| s_uuid_len | u8 | - |
| s_max_links | unsigned int | - |
| s_d_flags | unsigned int | - |
| s_vfs_rename_mutex | struct mutex | - |
| s_remove_count | atomic_long_t | - |
| s_readonly_remount | int | - |
| s_wb_err | errseq_t | - |
| s_pins | struct hlist_head | - |
| s_dentry_lru | struct list_lru | - |
| s_inode_lru | struct list_lru | - |
| rcu | struct rcu_head | - |
| destroy_work | struct work_struct | - |
| s_sync_lock | struct mutex | - |
| s_stack_depth | int | - |
| ____cacheline_aligned_in_smp | spinlock_t		s_inode_list_lock | - |
| s_inodes | struct list_head | - |
| s_inode_wblist_lock | spinlock_t | - |
| s_inodes_wb | struct list_head | - |
| kuid | kuid_t | - |
| kgid | kgid_t | - |

### struct dentry

- **路径：** include/linux/dcache.h（struct dentry）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/dcache.h:92）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/dcache.h:92
- **相关内核符号：** struct dentry

| 字段 | 类型 | 注释 |
|------|------|------|
| d_flags | unsigned int | - |
| d_seq | seqcount_spinlock_t | - |
| d_hash | struct hlist_bl_node | - |
| __d_name | struct qstr | - |
| d_name | const struct qstr | - |

### struct sock

- **路径：** include/net/sock.h（struct sock）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/net/sock.h:354）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/net/sock.h:354
- **相关内核符号：** struct sock

| 字段 | 类型 | 注释 |
|------|------|------|
| __sk_common | struct sock_common | - |
| sk_drops | atomic_t | - |
| sk_error_queue | struct sk_buff_head | - |
| sk_receive_queue | struct sk_buff_head | - |
| rmem_alloc | atomic_t | - |
| len | int | - |

### struct socket

- **路径：** include/linux/net.h（struct socket）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/net.h:116）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/net.h:116
- **相关内核符号：** struct socket

| 字段 | 类型 | 注释 |
|------|------|------|
| type | short | - |
| flags | unsigned long | - |
| wq | struct socket_wq | - |
| written | size_t | - |
| count | size_t | - |

### struct net_device

- **路径：** include/linux/netdevice.h（struct net_device）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/netdevice.h:2093）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/netdevice.h:2093
- **相关内核符号：** struct net_device

| 字段 | 类型 | 注释 |
|------|------|------|
| gso_partial_features | netdev_features_t | - |
| real_num_tx_queues | unsigned int | - |
| gso_max_size | unsigned int | - |
| gso_ipv4_max_size | unsigned int | - |
| gso_max_segs | u16 | - |
| num_tc | s16 | - |
| mtu | unsigned int | - |
| needed_headroom | unsigned short | - |

### struct sk_buff

- **路径：** include/linux/skbuff.h（struct sk_buff）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/skbuff.h:885）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/skbuff.h:885
- **相关内核符号：** struct sk_buff

| 字段 | 类型 | 注释 |
|------|------|------|
| dev_scratch | unsigned long | - |
| rbnode | struct rb_node | - |
| list | struct list_head | - |
| ll_node | struct llist_node | - |

### struct request

- **路径：** include/linux/blk-mq.h（struct request）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/blk-mq.h:103）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/blk-mq.h:103
- **相关内核符号：** struct request

| 字段 | 类型 | 注释 |
|------|------|------|
| cmd_flags | blk_opf_t | - |
| rq_flags | req_flags_t | - |
| tag | int | - |
| internal_tag | int | - |
| timeout | unsigned int | - |
| __data_len | unsigned int | - |
| __sector | sector_t | - |
| queuelist | struct list_head | - |

### struct ctl_table

- **路径：** include/linux/sysctl.h（struct ctl_table）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 include/linux/sysctl.h:133）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** include/linux/sysctl.h:133
- **相关内核符号：** struct ctl_table

| 字段 | 类型 | 注释 |
|------|------|------|
| maxlen | int | - |
| mode | umode_t | - |
| node | struct rb_node | - |
| ctl_table_size | int | - |
| used | int | - |
| count | int | - |
| nreg | int | - |
| rcu | struct rcu_head | - |

### struct ai_runtime

- **路径：** agent/ai/include/ai_runtime.h（struct ai_runtime）
- **类型：** 内核数据结构
- **范围：** -
- **默认值：** -
- **含义：** 内核关键结构体（定义于 agent/ai/include/ai_runtime.h:32）
- **AI 控制用途：** 字段是 AI 感知/控制的基础（经 ai_telemetry/ai_policy 访问）
- **相关源码：** agent/ai/include/ai_runtime.h:32
- **相关内核符号：** struct ai_runtime

| 字段 | 类型 | 注释 |
|------|------|------|

