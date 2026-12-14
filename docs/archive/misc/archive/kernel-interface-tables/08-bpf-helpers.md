# 08 BPF 辅助函数

> **文档类别：** include/uapi/linux/bpf.h 全部 bpf helper｜**生成方式：** __BPF_FUNC_MAPPER(FN) 宏表 + 原型注释（含 AIKernel 新增 helper）｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> 条目总数：214。

### bpf_helper unspec (id=0)

- **路径：** BPF_FUNC_UNSPEC (id 0)
- **类型：** BPF helper
- **范围：** id=0（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 unspec
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** unspec（-）

### bpf_helper map_lookup_elem (id=1)

- **路径：** BPF_FUNC_MAP_LOOKUP_ELEM (id 1)
- **类型：** BPF helper
- **范围：** id=1（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 map_lookup_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** map_lookup_elem（-）

### bpf_helper map_update_elem (id=2)

- **路径：** BPF_FUNC_MAP_UPDATE_ELEM (id 2)
- **类型：** BPF helper
- **范围：** id=2（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 map_update_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** map_update_elem（-）

### bpf_helper map_delete_elem (id=3)

- **路径：** BPF_FUNC_MAP_DELETE_ELEM (id 3)
- **类型：** BPF helper
- **范围：** id=3（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 map_delete_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** map_delete_elem（-）

### bpf_helper probe_read (id=4)

- **路径：** BPF_FUNC_PROBE_READ (id 4)
- **类型：** BPF helper
- **范围：** id=4（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 probe_read
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** probe_read（-）

### bpf_helper ktime_get_ns (id=5)

- **路径：** BPF_FUNC_KTIME_GET_NS (id 5)
- **类型：** BPF helper
- **范围：** id=5（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ktime_get_ns
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ktime_get_ns（-）

### bpf_helper trace_printk (id=6)

- **路径：** BPF_FUNC_TRACE_PRINTK (id 6)
- **类型：** BPF helper
- **范围：** id=6（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 trace_printk
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** trace_printk（-）

### bpf_helper get_prandom_u32 (id=7)

- **路径：** BPF_FUNC_GET_PRANDOM_U32 (id 7)
- **类型：** BPF helper
- **范围：** id=7（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_prandom_u32
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_prandom_u32（-）

### bpf_helper get_smp_processor_id (id=8)

- **路径：** BPF_FUNC_GET_SMP_PROCESSOR_ID (id 8)
- **类型：** BPF helper
- **范围：** id=8（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_smp_processor_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_smp_processor_id（-）

### bpf_helper skb_store_bytes (id=9)

- **路径：** BPF_FUNC_SKB_STORE_BYTES (id 9)
- **类型：** BPF helper
- **范围：** id=9（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_store_bytes
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_store_bytes（-）

### bpf_helper l3_csum_replace (id=10)

- **路径：** BPF_FUNC_L3_CSUM_REPLACE (id 10)
- **类型：** BPF helper
- **范围：** id=10（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 l3_csum_replace
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** l3_csum_replace（-）

### bpf_helper l4_csum_replace (id=11)

- **路径：** BPF_FUNC_L4_CSUM_REPLACE (id 11)
- **类型：** BPF helper
- **范围：** id=11（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 l4_csum_replace
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** l4_csum_replace（-）

### bpf_helper tail_call (id=12)

- **路径：** BPF_FUNC_TAIL_CALL (id 12)
- **类型：** BPF helper
- **范围：** id=12（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tail_call
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tail_call（-）

### bpf_helper clone_redirect (id=13)

- **路径：** BPF_FUNC_CLONE_REDIRECT (id 13)
- **类型：** BPF helper
- **范围：** id=13（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 clone_redirect
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** clone_redirect（-）

### bpf_helper get_current_pid_tgid (id=14)

- **路径：** BPF_FUNC_GET_CURRENT_PID_TGID (id 14)
- **类型：** BPF helper
- **范围：** id=14（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_current_pid_tgid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_current_pid_tgid（-）

### bpf_helper get_current_uid_gid (id=15)

- **路径：** BPF_FUNC_GET_CURRENT_UID_GID (id 15)
- **类型：** BPF helper
- **范围：** id=15（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_current_uid_gid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_current_uid_gid（-）

### bpf_helper get_current_comm (id=16)

- **路径：** BPF_FUNC_GET_CURRENT_COMM (id 16)
- **类型：** BPF helper
- **范围：** id=16（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_current_comm
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_current_comm（-）

### bpf_helper get_cgroup_classid (id=17)

- **路径：** BPF_FUNC_GET_CGROUP_CLASSID (id 17)
- **类型：** BPF helper
- **范围：** id=17（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_cgroup_classid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_cgroup_classid（-）

### bpf_helper skb_vlan_push (id=18)

- **路径：** BPF_FUNC_SKB_VLAN_PUSH (id 18)
- **类型：** BPF helper
- **范围：** id=18（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_vlan_push
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_vlan_push（-）

### bpf_helper skb_vlan_pop (id=19)

- **路径：** BPF_FUNC_SKB_VLAN_POP (id 19)
- **类型：** BPF helper
- **范围：** id=19（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_vlan_pop
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_vlan_pop（-）

### bpf_helper skb_get_tunnel_key (id=20)

- **路径：** BPF_FUNC_SKB_GET_TUNNEL_KEY (id 20)
- **类型：** BPF helper
- **范围：** id=20（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_get_tunnel_key
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_get_tunnel_key（-）

### bpf_helper skb_set_tunnel_key (id=21)

- **路径：** BPF_FUNC_SKB_SET_TUNNEL_KEY (id 21)
- **类型：** BPF helper
- **范围：** id=21（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_set_tunnel_key
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_set_tunnel_key（-）

### bpf_helper perf_event_read (id=22)

- **路径：** BPF_FUNC_PERF_EVENT_READ (id 22)
- **类型：** BPF helper
- **范围：** id=22（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 perf_event_read
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** perf_event_read（-）

### bpf_helper redirect (id=23)

- **路径：** BPF_FUNC_REDIRECT (id 23)
- **类型：** BPF helper
- **范围：** id=23（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 redirect
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** redirect（-）

### bpf_helper get_route_realm (id=24)

- **路径：** BPF_FUNC_GET_ROUTE_REALM (id 24)
- **类型：** BPF helper
- **范围：** id=24（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_route_realm
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_route_realm（-）

### bpf_helper perf_event_output (id=25)

- **路径：** BPF_FUNC_PERF_EVENT_OUTPUT (id 25)
- **类型：** BPF helper
- **范围：** id=25（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 perf_event_output
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** perf_event_output（-）

### bpf_helper skb_load_bytes (id=26)

- **路径：** BPF_FUNC_SKB_LOAD_BYTES (id 26)
- **类型：** BPF helper
- **范围：** id=26（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_load_bytes
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_load_bytes（-）

### bpf_helper get_stackid (id=27)

- **路径：** BPF_FUNC_GET_STACKID (id 27)
- **类型：** BPF helper
- **范围：** id=27（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_stackid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_stackid（-）

### bpf_helper csum_diff (id=28)

- **路径：** BPF_FUNC_CSUM_DIFF (id 28)
- **类型：** BPF helper
- **范围：** id=28（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 csum_diff
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** csum_diff（-）

### bpf_helper skb_get_tunnel_opt (id=29)

- **路径：** BPF_FUNC_SKB_GET_TUNNEL_OPT (id 29)
- **类型：** BPF helper
- **范围：** id=29（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_get_tunnel_opt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_get_tunnel_opt（-）

### bpf_helper skb_set_tunnel_opt (id=30)

- **路径：** BPF_FUNC_SKB_SET_TUNNEL_OPT (id 30)
- **类型：** BPF helper
- **范围：** id=30（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_set_tunnel_opt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_set_tunnel_opt（-）

### bpf_helper skb_change_proto (id=31)

- **路径：** BPF_FUNC_SKB_CHANGE_PROTO (id 31)
- **类型：** BPF helper
- **范围：** id=31（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_change_proto
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_change_proto（-）

### bpf_helper skb_change_type (id=32)

- **路径：** BPF_FUNC_SKB_CHANGE_TYPE (id 32)
- **类型：** BPF helper
- **范围：** id=32（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_change_type
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_change_type（-）

### bpf_helper skb_under_cgroup (id=33)

- **路径：** BPF_FUNC_SKB_UNDER_CGROUP (id 33)
- **类型：** BPF helper
- **范围：** id=33（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_under_cgroup
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_under_cgroup（-）

### bpf_helper get_hash_recalc (id=34)

- **路径：** BPF_FUNC_GET_HASH_RECALC (id 34)
- **类型：** BPF helper
- **范围：** id=34（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_hash_recalc
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_hash_recalc（-）

### bpf_helper get_current_task (id=35)

- **路径：** BPF_FUNC_GET_CURRENT_TASK (id 35)
- **类型：** BPF helper
- **范围：** id=35（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_current_task
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_current_task（-）

### bpf_helper probe_write_user (id=36)

- **路径：** BPF_FUNC_PROBE_WRITE_USER (id 36)
- **类型：** BPF helper
- **范围：** id=36（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 probe_write_user
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** probe_write_user（-）

### bpf_helper current_task_under_cgroup (id=37)

- **路径：** BPF_FUNC_CURRENT_TASK_UNDER_CGROUP (id 37)
- **类型：** BPF helper
- **范围：** id=37（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 current_task_under_cgroup
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** current_task_under_cgroup（-）

### bpf_helper skb_change_tail (id=38)

- **路径：** BPF_FUNC_SKB_CHANGE_TAIL (id 38)
- **类型：** BPF helper
- **范围：** id=38（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_change_tail
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_change_tail（-）

### bpf_helper skb_pull_data (id=39)

- **路径：** BPF_FUNC_SKB_PULL_DATA (id 39)
- **类型：** BPF helper
- **范围：** id=39（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_pull_data
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_pull_data（-）

### bpf_helper csum_update (id=40)

- **路径：** BPF_FUNC_CSUM_UPDATE (id 40)
- **类型：** BPF helper
- **范围：** id=40（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 csum_update
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** csum_update（-）

### bpf_helper set_hash_invalid (id=41)

- **路径：** BPF_FUNC_SET_HASH_INVALID (id 41)
- **类型：** BPF helper
- **范围：** id=41（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 set_hash_invalid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** set_hash_invalid（-）

### bpf_helper get_numa_node_id (id=42)

- **路径：** BPF_FUNC_GET_NUMA_NODE_ID (id 42)
- **类型：** BPF helper
- **范围：** id=42（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_numa_node_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_numa_node_id（-）

### bpf_helper skb_change_head (id=43)

- **路径：** BPF_FUNC_SKB_CHANGE_HEAD (id 43)
- **类型：** BPF helper
- **范围：** id=43（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_change_head
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_change_head（-）

### bpf_helper xdp_adjust_head (id=44)

- **路径：** BPF_FUNC_XDP_ADJUST_HEAD (id 44)
- **类型：** BPF helper
- **范围：** id=44（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 xdp_adjust_head
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** xdp_adjust_head（-）

### bpf_helper probe_read_str (id=45)

- **路径：** BPF_FUNC_PROBE_READ_STR (id 45)
- **类型：** BPF helper
- **范围：** id=45（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 probe_read_str
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** probe_read_str（-）

### bpf_helper get_socket_cookie (id=46)

- **路径：** BPF_FUNC_GET_SOCKET_COOKIE (id 46)
- **类型：** BPF helper
- **范围：** id=46（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_socket_cookie
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_socket_cookie（-）

### bpf_helper get_socket_uid (id=47)

- **路径：** BPF_FUNC_GET_SOCKET_UID (id 47)
- **类型：** BPF helper
- **范围：** id=47（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_socket_uid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_socket_uid（-）

### bpf_helper set_hash (id=48)

- **路径：** BPF_FUNC_SET_HASH (id 48)
- **类型：** BPF helper
- **范围：** id=48（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 set_hash
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** set_hash（-）

### bpf_helper setsockopt (id=49)

- **路径：** BPF_FUNC_SETSOCKOPT (id 49)
- **类型：** BPF helper
- **范围：** id=49（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 setsockopt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** setsockopt（-）

### bpf_helper skb_adjust_room (id=50)

- **路径：** BPF_FUNC_SKB_ADJUST_ROOM (id 50)
- **类型：** BPF helper
- **范围：** id=50（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_adjust_room
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_adjust_room（-）

### bpf_helper redirect_map (id=51)

- **路径：** BPF_FUNC_REDIRECT_MAP (id 51)
- **类型：** BPF helper
- **范围：** id=51（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 redirect_map
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** redirect_map（-）

### bpf_helper sk_redirect_map (id=52)

- **路径：** BPF_FUNC_SK_REDIRECT_MAP (id 52)
- **类型：** BPF helper
- **范围：** id=52（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_redirect_map
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_redirect_map（-）

### bpf_helper sock_map_update (id=53)

- **路径：** BPF_FUNC_SOCK_MAP_UPDATE (id 53)
- **类型：** BPF helper
- **范围：** id=53（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sock_map_update
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sock_map_update（-）

### bpf_helper xdp_adjust_meta (id=54)

- **路径：** BPF_FUNC_XDP_ADJUST_META (id 54)
- **类型：** BPF helper
- **范围：** id=54（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 xdp_adjust_meta
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** xdp_adjust_meta（-）

### bpf_helper perf_event_read_value (id=55)

- **路径：** BPF_FUNC_PERF_EVENT_READ_VALUE (id 55)
- **类型：** BPF helper
- **范围：** id=55（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 perf_event_read_value
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** perf_event_read_value（-）

### bpf_helper perf_prog_read_value (id=56)

- **路径：** BPF_FUNC_PERF_PROG_READ_VALUE (id 56)
- **类型：** BPF helper
- **范围：** id=56（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 perf_prog_read_value
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** perf_prog_read_value（-）

### bpf_helper getsockopt (id=57)

- **路径：** BPF_FUNC_GETSOCKOPT (id 57)
- **类型：** BPF helper
- **范围：** id=57（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 getsockopt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** getsockopt（-）

### bpf_helper override_return (id=58)

- **路径：** BPF_FUNC_OVERRIDE_RETURN (id 58)
- **类型：** BPF helper
- **范围：** id=58（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 override_return
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** override_return（-）

### bpf_helper sock_ops_cb_flags_set (id=59)

- **路径：** BPF_FUNC_SOCK_OPS_CB_FLAGS_SET (id 59)
- **类型：** BPF helper
- **范围：** id=59（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sock_ops_cb_flags_set
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sock_ops_cb_flags_set（-）

### bpf_helper msg_redirect_map (id=60)

- **路径：** BPF_FUNC_MSG_REDIRECT_MAP (id 60)
- **类型：** BPF helper
- **范围：** id=60（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 msg_redirect_map
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** msg_redirect_map（-）

### bpf_helper msg_apply_bytes (id=61)

- **路径：** BPF_FUNC_MSG_APPLY_BYTES (id 61)
- **类型：** BPF helper
- **范围：** id=61（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 msg_apply_bytes
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** msg_apply_bytes（-）

### bpf_helper msg_cork_bytes (id=62)

- **路径：** BPF_FUNC_MSG_CORK_BYTES (id 62)
- **类型：** BPF helper
- **范围：** id=62（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 msg_cork_bytes
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** msg_cork_bytes（-）

### bpf_helper msg_pull_data (id=63)

- **路径：** BPF_FUNC_MSG_PULL_DATA (id 63)
- **类型：** BPF helper
- **范围：** id=63（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 msg_pull_data
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** msg_pull_data（-）

### bpf_helper bind (id=64)

- **路径：** BPF_FUNC_BIND (id 64)
- **类型：** BPF helper
- **范围：** id=64（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 bind
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** bind（-）

### bpf_helper xdp_adjust_tail (id=65)

- **路径：** BPF_FUNC_XDP_ADJUST_TAIL (id 65)
- **类型：** BPF helper
- **范围：** id=65（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 xdp_adjust_tail
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** xdp_adjust_tail（-）

### bpf_helper skb_get_xfrm_state (id=66)

- **路径：** BPF_FUNC_SKB_GET_XFRM_STATE (id 66)
- **类型：** BPF helper
- **范围：** id=66（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_get_xfrm_state
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_get_xfrm_state（-）

### bpf_helper get_stack (id=67)

- **路径：** BPF_FUNC_GET_STACK (id 67)
- **类型：** BPF helper
- **范围：** id=67（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_stack
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_stack（-）

### bpf_helper skb_load_bytes_relative (id=68)

- **路径：** BPF_FUNC_SKB_LOAD_BYTES_RELATIVE (id 68)
- **类型：** BPF helper
- **范围：** id=68（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_load_bytes_relative
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_load_bytes_relative（-）

### bpf_helper fib_lookup (id=69)

- **路径：** BPF_FUNC_FIB_LOOKUP (id 69)
- **类型：** BPF helper
- **范围：** id=69（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 fib_lookup
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** fib_lookup（-）

### bpf_helper sock_hash_update (id=70)

- **路径：** BPF_FUNC_SOCK_HASH_UPDATE (id 70)
- **类型：** BPF helper
- **范围：** id=70（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sock_hash_update
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sock_hash_update（-）

### bpf_helper msg_redirect_hash (id=71)

- **路径：** BPF_FUNC_MSG_REDIRECT_HASH (id 71)
- **类型：** BPF helper
- **范围：** id=71（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 msg_redirect_hash
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** msg_redirect_hash（-）

### bpf_helper sk_redirect_hash (id=72)

- **路径：** BPF_FUNC_SK_REDIRECT_HASH (id 72)
- **类型：** BPF helper
- **范围：** id=72（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_redirect_hash
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_redirect_hash（-）

### bpf_helper lwt_push_encap (id=73)

- **路径：** BPF_FUNC_LWT_PUSH_ENCAP (id 73)
- **类型：** BPF helper
- **范围：** id=73（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 lwt_push_encap
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** lwt_push_encap（-）

### bpf_helper lwt_seg6_store_bytes (id=74)

- **路径：** BPF_FUNC_LWT_SEG6_STORE_BYTES (id 74)
- **类型：** BPF helper
- **范围：** id=74（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 lwt_seg6_store_bytes
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** lwt_seg6_store_bytes（-）

### bpf_helper lwt_seg6_adjust_srh (id=75)

- **路径：** BPF_FUNC_LWT_SEG6_ADJUST_SRH (id 75)
- **类型：** BPF helper
- **范围：** id=75（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 lwt_seg6_adjust_srh
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** lwt_seg6_adjust_srh（-）

### bpf_helper lwt_seg6_action (id=76)

- **路径：** BPF_FUNC_LWT_SEG6_ACTION (id 76)
- **类型：** BPF helper
- **范围：** id=76（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 lwt_seg6_action
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** lwt_seg6_action（-）

### bpf_helper rc_repeat (id=77)

- **路径：** BPF_FUNC_RC_REPEAT (id 77)
- **类型：** BPF helper
- **范围：** id=77（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 rc_repeat
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** rc_repeat（-）

### bpf_helper rc_keydown (id=78)

- **路径：** BPF_FUNC_RC_KEYDOWN (id 78)
- **类型：** BPF helper
- **范围：** id=78（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 rc_keydown
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** rc_keydown（-）

### bpf_helper skb_cgroup_id (id=79)

- **路径：** BPF_FUNC_SKB_CGROUP_ID (id 79)
- **类型：** BPF helper
- **范围：** id=79（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_cgroup_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_cgroup_id（-）

### bpf_helper get_current_cgroup_id (id=80)

- **路径：** BPF_FUNC_GET_CURRENT_CGROUP_ID (id 80)
- **类型：** BPF helper
- **范围：** id=80（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_current_cgroup_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_current_cgroup_id（-）

### bpf_helper get_local_storage (id=81)

- **路径：** BPF_FUNC_GET_LOCAL_STORAGE (id 81)
- **类型：** BPF helper
- **范围：** id=81（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_local_storage
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_local_storage（-）

### bpf_helper sk_select_reuseport (id=82)

- **路径：** BPF_FUNC_SK_SELECT_REUSEPORT (id 82)
- **类型：** BPF helper
- **范围：** id=82（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_select_reuseport
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_select_reuseport（-）

### bpf_helper skb_ancestor_cgroup_id (id=83)

- **路径：** BPF_FUNC_SKB_ANCESTOR_CGROUP_ID (id 83)
- **类型：** BPF helper
- **范围：** id=83（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_ancestor_cgroup_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_ancestor_cgroup_id（-）

### bpf_helper sk_lookup_tcp (id=84)

- **路径：** BPF_FUNC_SK_LOOKUP_TCP (id 84)
- **类型：** BPF helper
- **范围：** id=84（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_lookup_tcp
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_lookup_tcp（-）

### bpf_helper sk_lookup_udp (id=85)

- **路径：** BPF_FUNC_SK_LOOKUP_UDP (id 85)
- **类型：** BPF helper
- **范围：** id=85（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_lookup_udp
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_lookup_udp（-）

### bpf_helper sk_release (id=86)

- **路径：** BPF_FUNC_SK_RELEASE (id 86)
- **类型：** BPF helper
- **范围：** id=86（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_release
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_release（-）

### bpf_helper map_push_elem (id=87)

- **路径：** BPF_FUNC_MAP_PUSH_ELEM (id 87)
- **类型：** BPF helper
- **范围：** id=87（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 map_push_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** map_push_elem（-）

### bpf_helper map_pop_elem (id=88)

- **路径：** BPF_FUNC_MAP_POP_ELEM (id 88)
- **类型：** BPF helper
- **范围：** id=88（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 map_pop_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** map_pop_elem（-）

### bpf_helper map_peek_elem (id=89)

- **路径：** BPF_FUNC_MAP_PEEK_ELEM (id 89)
- **类型：** BPF helper
- **范围：** id=89（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 map_peek_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** map_peek_elem（-）

### bpf_helper msg_push_data (id=90)

- **路径：** BPF_FUNC_MSG_PUSH_DATA (id 90)
- **类型：** BPF helper
- **范围：** id=90（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 msg_push_data
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** msg_push_data（-）

### bpf_helper msg_pop_data (id=91)

- **路径：** BPF_FUNC_MSG_POP_DATA (id 91)
- **类型：** BPF helper
- **范围：** id=91（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 msg_pop_data
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** msg_pop_data（-）

### bpf_helper rc_pointer_rel (id=92)

- **路径：** BPF_FUNC_RC_POINTER_REL (id 92)
- **类型：** BPF helper
- **范围：** id=92（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 rc_pointer_rel
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** rc_pointer_rel（-）

### bpf_helper spin_lock (id=93)

- **路径：** BPF_FUNC_SPIN_LOCK (id 93)
- **类型：** BPF helper
- **范围：** id=93（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 spin_lock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** spin_lock（-）

### bpf_helper spin_unlock (id=94)

- **路径：** BPF_FUNC_SPIN_UNLOCK (id 94)
- **类型：** BPF helper
- **范围：** id=94（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 spin_unlock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** spin_unlock（-）

### bpf_helper sk_fullsock (id=95)

- **路径：** BPF_FUNC_SK_FULLSOCK (id 95)
- **类型：** BPF helper
- **范围：** id=95（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_fullsock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_fullsock（-）

### bpf_helper tcp_sock (id=96)

- **路径：** BPF_FUNC_TCP_SOCK (id 96)
- **类型：** BPF helper
- **范围：** id=96（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_sock（-）

### bpf_helper skb_ecn_set_ce (id=97)

- **路径：** BPF_FUNC_SKB_ECN_SET_CE (id 97)
- **类型：** BPF helper
- **范围：** id=97（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_ecn_set_ce
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_ecn_set_ce（-）

### bpf_helper get_listener_sock (id=98)

- **路径：** BPF_FUNC_GET_LISTENER_SOCK (id 98)
- **类型：** BPF helper
- **范围：** id=98（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_listener_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_listener_sock（-）

### bpf_helper skc_lookup_tcp (id=99)

- **路径：** BPF_FUNC_SKC_LOOKUP_TCP (id 99)
- **类型：** BPF helper
- **范围：** id=99（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_lookup_tcp
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_lookup_tcp（-）

### bpf_helper tcp_check_syncookie (id=100)

- **路径：** BPF_FUNC_TCP_CHECK_SYNCOOKIE (id 100)
- **类型：** BPF helper
- **范围：** id=100（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_check_syncookie
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_check_syncookie（-）

### bpf_helper sysctl_get_name (id=101)

- **路径：** BPF_FUNC_SYSCTL_GET_NAME (id 101)
- **类型：** BPF helper
- **范围：** id=101（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sysctl_get_name
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sysctl_get_name（-）

### bpf_helper sysctl_get_current_value (id=102)

- **路径：** BPF_FUNC_SYSCTL_GET_CURRENT_VALUE (id 102)
- **类型：** BPF helper
- **范围：** id=102（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sysctl_get_current_value
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sysctl_get_current_value（-）

### bpf_helper sysctl_get_new_value (id=103)

- **路径：** BPF_FUNC_SYSCTL_GET_NEW_VALUE (id 103)
- **类型：** BPF helper
- **范围：** id=103（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sysctl_get_new_value
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sysctl_get_new_value（-）

### bpf_helper sysctl_set_new_value (id=104)

- **路径：** BPF_FUNC_SYSCTL_SET_NEW_VALUE (id 104)
- **类型：** BPF helper
- **范围：** id=104（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sysctl_set_new_value
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sysctl_set_new_value（-）

### bpf_helper strtol (id=105)

- **路径：** BPF_FUNC_STRTOL (id 105)
- **类型：** BPF helper
- **范围：** id=105（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 strtol
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** strtol（-）

### bpf_helper strtoul (id=106)

- **路径：** BPF_FUNC_STRTOUL (id 106)
- **类型：** BPF helper
- **范围：** id=106（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 strtoul
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** strtoul（-）

### bpf_helper sk_storage_get (id=107)

- **路径：** BPF_FUNC_SK_STORAGE_GET (id 107)
- **类型：** BPF helper
- **范围：** id=107（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_storage_get
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_storage_get（-）

### bpf_helper sk_storage_delete (id=108)

- **路径：** BPF_FUNC_SK_STORAGE_DELETE (id 108)
- **类型：** BPF helper
- **范围：** id=108（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_storage_delete
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_storage_delete（-）

### bpf_helper send_signal (id=109)

- **路径：** BPF_FUNC_SEND_SIGNAL (id 109)
- **类型：** BPF helper
- **范围：** id=109（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 send_signal
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** send_signal（-）

### bpf_helper tcp_gen_syncookie (id=110)

- **路径：** BPF_FUNC_TCP_GEN_SYNCOOKIE (id 110)
- **类型：** BPF helper
- **范围：** id=110（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_gen_syncookie
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_gen_syncookie（-）

### bpf_helper skb_output (id=111)

- **路径：** BPF_FUNC_SKB_OUTPUT (id 111)
- **类型：** BPF helper
- **范围：** id=111（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_output
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_output（-）

### bpf_helper probe_read_user (id=112)

- **路径：** BPF_FUNC_PROBE_READ_USER (id 112)
- **类型：** BPF helper
- **范围：** id=112（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 probe_read_user
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** probe_read_user（-）

### bpf_helper probe_read_kernel (id=113)

- **路径：** BPF_FUNC_PROBE_READ_KERNEL (id 113)
- **类型：** BPF helper
- **范围：** id=113（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 probe_read_kernel
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** probe_read_kernel（-）

### bpf_helper probe_read_user_str (id=114)

- **路径：** BPF_FUNC_PROBE_READ_USER_STR (id 114)
- **类型：** BPF helper
- **范围：** id=114（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 probe_read_user_str
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** probe_read_user_str（-）

### bpf_helper probe_read_kernel_str (id=115)

- **路径：** BPF_FUNC_PROBE_READ_KERNEL_STR (id 115)
- **类型：** BPF helper
- **范围：** id=115（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 probe_read_kernel_str
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** probe_read_kernel_str（-）

### bpf_helper tcp_send_ack (id=116)

- **路径：** BPF_FUNC_TCP_SEND_ACK (id 116)
- **类型：** BPF helper
- **范围：** id=116（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_send_ack
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_send_ack（-）

### bpf_helper send_signal_thread (id=117)

- **路径：** BPF_FUNC_SEND_SIGNAL_THREAD (id 117)
- **类型：** BPF helper
- **范围：** id=117（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 send_signal_thread
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** send_signal_thread（-）

### bpf_helper jiffies64 (id=118)

- **路径：** BPF_FUNC_JIFFIES64 (id 118)
- **类型：** BPF helper
- **范围：** id=118（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 jiffies64
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** jiffies64（-）

### bpf_helper read_branch_records (id=119)

- **路径：** BPF_FUNC_READ_BRANCH_RECORDS (id 119)
- **类型：** BPF helper
- **范围：** id=119（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 read_branch_records
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** read_branch_records（-）

### bpf_helper get_ns_current_pid_tgid (id=120)

- **路径：** BPF_FUNC_GET_NS_CURRENT_PID_TGID (id 120)
- **类型：** BPF helper
- **范围：** id=120（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_ns_current_pid_tgid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_ns_current_pid_tgid（-）

### bpf_helper xdp_output (id=121)

- **路径：** BPF_FUNC_XDP_OUTPUT (id 121)
- **类型：** BPF helper
- **范围：** id=121（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 xdp_output
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** xdp_output（-）

### bpf_helper get_netns_cookie (id=122)

- **路径：** BPF_FUNC_GET_NETNS_COOKIE (id 122)
- **类型：** BPF helper
- **范围：** id=122（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_netns_cookie
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_netns_cookie（-）

### bpf_helper get_current_ancestor_cgroup_id (id=123)

- **路径：** BPF_FUNC_GET_CURRENT_ANCESTOR_CGROUP_ID (id 123)
- **类型：** BPF helper
- **范围：** id=123（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_current_ancestor_cgroup_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_current_ancestor_cgroup_id（-）

### bpf_helper sk_assign (id=124)

- **路径：** BPF_FUNC_SK_ASSIGN (id 124)
- **类型：** BPF helper
- **范围：** id=124（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_assign
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_assign（-）

### bpf_helper ktime_get_boot_ns (id=125)

- **路径：** BPF_FUNC_KTIME_GET_BOOT_NS (id 125)
- **类型：** BPF helper
- **范围：** id=125（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ktime_get_boot_ns
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ktime_get_boot_ns（-）

### bpf_helper seq_printf (id=126)

- **路径：** BPF_FUNC_SEQ_PRINTF (id 126)
- **类型：** BPF helper
- **范围：** id=126（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 seq_printf
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** seq_printf（-）

### bpf_helper seq_write (id=127)

- **路径：** BPF_FUNC_SEQ_WRITE (id 127)
- **类型：** BPF helper
- **范围：** id=127（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 seq_write
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** seq_write（-）

### bpf_helper sk_cgroup_id (id=128)

- **路径：** BPF_FUNC_SK_CGROUP_ID (id 128)
- **类型：** BPF helper
- **范围：** id=128（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_cgroup_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_cgroup_id（-）

### bpf_helper sk_ancestor_cgroup_id (id=129)

- **路径：** BPF_FUNC_SK_ANCESTOR_CGROUP_ID (id 129)
- **类型：** BPF helper
- **范围：** id=129（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sk_ancestor_cgroup_id
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sk_ancestor_cgroup_id（-）

### bpf_helper ringbuf_output (id=130)

- **路径：** BPF_FUNC_RINGBUF_OUTPUT (id 130)
- **类型：** BPF helper
- **范围：** id=130（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_output
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_output（-）

### bpf_helper ringbuf_reserve (id=131)

- **路径：** BPF_FUNC_RINGBUF_RESERVE (id 131)
- **类型：** BPF helper
- **范围：** id=131（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_reserve
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_reserve（-）

### bpf_helper ringbuf_submit (id=132)

- **路径：** BPF_FUNC_RINGBUF_SUBMIT (id 132)
- **类型：** BPF helper
- **范围：** id=132（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_submit
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_submit（-）

### bpf_helper ringbuf_discard (id=133)

- **路径：** BPF_FUNC_RINGBUF_DISCARD (id 133)
- **类型：** BPF helper
- **范围：** id=133（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_discard
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_discard（-）

### bpf_helper ringbuf_query (id=134)

- **路径：** BPF_FUNC_RINGBUF_QUERY (id 134)
- **类型：** BPF helper
- **范围：** id=134（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_query
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_query（-）

### bpf_helper csum_level (id=135)

- **路径：** BPF_FUNC_CSUM_LEVEL (id 135)
- **类型：** BPF helper
- **范围：** id=135（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 csum_level
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** csum_level（-）

### bpf_helper skc_to_tcp6_sock (id=136)

- **路径：** BPF_FUNC_SKC_TO_TCP6_SOCK (id 136)
- **类型：** BPF helper
- **范围：** id=136（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_to_tcp6_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_to_tcp6_sock（-）

### bpf_helper skc_to_tcp_sock (id=137)

- **路径：** BPF_FUNC_SKC_TO_TCP_SOCK (id 137)
- **类型：** BPF helper
- **范围：** id=137（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_to_tcp_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_to_tcp_sock（-）

### bpf_helper skc_to_tcp_timewait_sock (id=138)

- **路径：** BPF_FUNC_SKC_TO_TCP_TIMEWAIT_SOCK (id 138)
- **类型：** BPF helper
- **范围：** id=138（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_to_tcp_timewait_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_to_tcp_timewait_sock（-）

### bpf_helper skc_to_tcp_request_sock (id=139)

- **路径：** BPF_FUNC_SKC_TO_TCP_REQUEST_SOCK (id 139)
- **类型：** BPF helper
- **范围：** id=139（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_to_tcp_request_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_to_tcp_request_sock（-）

### bpf_helper skc_to_udp6_sock (id=140)

- **路径：** BPF_FUNC_SKC_TO_UDP6_SOCK (id 140)
- **类型：** BPF helper
- **范围：** id=140（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_to_udp6_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_to_udp6_sock（-）

### bpf_helper get_task_stack (id=141)

- **路径：** BPF_FUNC_GET_TASK_STACK (id 141)
- **类型：** BPF helper
- **范围：** id=141（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_task_stack
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_task_stack（-）

### bpf_helper load_hdr_opt (id=142)

- **路径：** BPF_FUNC_LOAD_HDR_OPT (id 142)
- **类型：** BPF helper
- **范围：** id=142（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 load_hdr_opt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** load_hdr_opt（-）

### bpf_helper store_hdr_opt (id=143)

- **路径：** BPF_FUNC_STORE_HDR_OPT (id 143)
- **类型：** BPF helper
- **范围：** id=143（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 store_hdr_opt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** store_hdr_opt（-）

### bpf_helper reserve_hdr_opt (id=144)

- **路径：** BPF_FUNC_RESERVE_HDR_OPT (id 144)
- **类型：** BPF helper
- **范围：** id=144（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 reserve_hdr_opt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** reserve_hdr_opt（-）

### bpf_helper inode_storage_get (id=145)

- **路径：** BPF_FUNC_INODE_STORAGE_GET (id 145)
- **类型：** BPF helper
- **范围：** id=145（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 inode_storage_get
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** inode_storage_get（-）

### bpf_helper inode_storage_delete (id=146)

- **路径：** BPF_FUNC_INODE_STORAGE_DELETE (id 146)
- **类型：** BPF helper
- **范围：** id=146（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 inode_storage_delete
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** inode_storage_delete（-）

### bpf_helper d_path (id=147)

- **路径：** BPF_FUNC_D_PATH (id 147)
- **类型：** BPF helper
- **范围：** id=147（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 d_path
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** d_path（-）

### bpf_helper copy_from_user (id=148)

- **路径：** BPF_FUNC_COPY_FROM_USER (id 148)
- **类型：** BPF helper
- **范围：** id=148（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 copy_from_user
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** copy_from_user（-）

### bpf_helper snprintf_btf (id=149)

- **路径：** BPF_FUNC_SNPRINTF_BTF (id 149)
- **类型：** BPF helper
- **范围：** id=149（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 snprintf_btf
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** snprintf_btf（-）

### bpf_helper seq_printf_btf (id=150)

- **路径：** BPF_FUNC_SEQ_PRINTF_BTF (id 150)
- **类型：** BPF helper
- **范围：** id=150（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 seq_printf_btf
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** seq_printf_btf（-）

### bpf_helper skb_cgroup_classid (id=151)

- **路径：** BPF_FUNC_SKB_CGROUP_CLASSID (id 151)
- **类型：** BPF helper
- **范围：** id=151（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_cgroup_classid
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_cgroup_classid（-）

### bpf_helper redirect_neigh (id=152)

- **路径：** BPF_FUNC_REDIRECT_NEIGH (id 152)
- **类型：** BPF helper
- **范围：** id=152（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 redirect_neigh
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** redirect_neigh（-）

### bpf_helper per_cpu_ptr (id=153)

- **路径：** BPF_FUNC_PER_CPU_PTR (id 153)
- **类型：** BPF helper
- **范围：** id=153（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 per_cpu_ptr
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** per_cpu_ptr（-）

### bpf_helper this_cpu_ptr (id=154)

- **路径：** BPF_FUNC_THIS_CPU_PTR (id 154)
- **类型：** BPF helper
- **范围：** id=154（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 this_cpu_ptr
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** this_cpu_ptr（-）

### bpf_helper redirect_peer (id=155)

- **路径：** BPF_FUNC_REDIRECT_PEER (id 155)
- **类型：** BPF helper
- **范围：** id=155（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 redirect_peer
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** redirect_peer（-）

### bpf_helper task_storage_get (id=156)

- **路径：** BPF_FUNC_TASK_STORAGE_GET (id 156)
- **类型：** BPF helper
- **范围：** id=156（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 task_storage_get
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** task_storage_get（-）

### bpf_helper task_storage_delete (id=157)

- **路径：** BPF_FUNC_TASK_STORAGE_DELETE (id 157)
- **类型：** BPF helper
- **范围：** id=157（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 task_storage_delete
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** task_storage_delete（-）

### bpf_helper get_current_task_btf (id=158)

- **路径：** BPF_FUNC_GET_CURRENT_TASK_BTF (id 158)
- **类型：** BPF helper
- **范围：** id=158（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_current_task_btf
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_current_task_btf（-）

### bpf_helper bprm_opts_set (id=159)

- **路径：** BPF_FUNC_BPRM_OPTS_SET (id 159)
- **类型：** BPF helper
- **范围：** id=159（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 bprm_opts_set
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** bprm_opts_set（-）

### bpf_helper ktime_get_coarse_ns (id=160)

- **路径：** BPF_FUNC_KTIME_GET_COARSE_NS (id 160)
- **类型：** BPF helper
- **范围：** id=160（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ktime_get_coarse_ns
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ktime_get_coarse_ns（-）

### bpf_helper ima_inode_hash (id=161)

- **路径：** BPF_FUNC_IMA_INODE_HASH (id 161)
- **类型：** BPF helper
- **范围：** id=161（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ima_inode_hash
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ima_inode_hash（-）

### bpf_helper sock_from_file (id=162)

- **路径：** BPF_FUNC_SOCK_FROM_FILE (id 162)
- **类型：** BPF helper
- **范围：** id=162（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sock_from_file
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sock_from_file（-）

### bpf_helper check_mtu (id=163)

- **路径：** BPF_FUNC_CHECK_MTU (id 163)
- **类型：** BPF helper
- **范围：** id=163（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 check_mtu
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** check_mtu（-）

### bpf_helper for_each_map_elem (id=164)

- **路径：** BPF_FUNC_FOR_EACH_MAP_ELEM (id 164)
- **类型：** BPF helper
- **范围：** id=164（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 for_each_map_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** for_each_map_elem（-）

### bpf_helper snprintf (id=165)

- **路径：** BPF_FUNC_SNPRINTF (id 165)
- **类型：** BPF helper
- **范围：** id=165（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 snprintf
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** snprintf（-）

### bpf_helper sys_bpf (id=166)

- **路径：** BPF_FUNC_SYS_BPF (id 166)
- **类型：** BPF helper
- **范围：** id=166（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sys_bpf
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sys_bpf（-）

### bpf_helper btf_find_by_name_kind (id=167)

- **路径：** BPF_FUNC_BTF_FIND_BY_NAME_KIND (id 167)
- **类型：** BPF helper
- **范围：** id=167（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 btf_find_by_name_kind
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** btf_find_by_name_kind（-）

### bpf_helper sys_close (id=168)

- **路径：** BPF_FUNC_SYS_CLOSE (id 168)
- **类型：** BPF helper
- **范围：** id=168（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 sys_close
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** sys_close（-）

### bpf_helper timer_init (id=169)

- **路径：** BPF_FUNC_TIMER_INIT (id 169)
- **类型：** BPF helper
- **范围：** id=169（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 timer_init
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** timer_init（-）

### bpf_helper timer_set_callback (id=170)

- **路径：** BPF_FUNC_TIMER_SET_CALLBACK (id 170)
- **类型：** BPF helper
- **范围：** id=170（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 timer_set_callback
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** timer_set_callback（-）

### bpf_helper timer_start (id=171)

- **路径：** BPF_FUNC_TIMER_START (id 171)
- **类型：** BPF helper
- **范围：** id=171（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 timer_start
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** timer_start（-）

### bpf_helper timer_cancel (id=172)

- **路径：** BPF_FUNC_TIMER_CANCEL (id 172)
- **类型：** BPF helper
- **范围：** id=172（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 timer_cancel
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** timer_cancel（-）

### bpf_helper get_func_ip (id=173)

- **路径：** BPF_FUNC_GET_FUNC_IP (id 173)
- **类型：** BPF helper
- **范围：** id=173（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_func_ip
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_func_ip（-）

### bpf_helper get_attach_cookie (id=174)

- **路径：** BPF_FUNC_GET_ATTACH_COOKIE (id 174)
- **类型：** BPF helper
- **范围：** id=174（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_attach_cookie
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_attach_cookie（-）

### bpf_helper task_pt_regs (id=175)

- **路径：** BPF_FUNC_TASK_PT_REGS (id 175)
- **类型：** BPF helper
- **范围：** id=175（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 task_pt_regs
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** task_pt_regs（-）

### bpf_helper get_branch_snapshot (id=176)

- **路径：** BPF_FUNC_GET_BRANCH_SNAPSHOT (id 176)
- **类型：** BPF helper
- **范围：** id=176（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_branch_snapshot
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_branch_snapshot（-）

### bpf_helper trace_vprintk (id=177)

- **路径：** BPF_FUNC_TRACE_VPRINTK (id 177)
- **类型：** BPF helper
- **范围：** id=177（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 trace_vprintk
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** trace_vprintk（-）

### bpf_helper skc_to_unix_sock (id=178)

- **路径：** BPF_FUNC_SKC_TO_UNIX_SOCK (id 178)
- **类型：** BPF helper
- **范围：** id=178（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_to_unix_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_to_unix_sock（-）

### bpf_helper kallsyms_lookup_name (id=179)

- **路径：** BPF_FUNC_KALLSYMS_LOOKUP_NAME (id 179)
- **类型：** BPF helper
- **范围：** id=179（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 kallsyms_lookup_name
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** kallsyms_lookup_name（-）

### bpf_helper find_vma (id=180)

- **路径：** BPF_FUNC_FIND_VMA (id 180)
- **类型：** BPF helper
- **范围：** id=180（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 find_vma
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** find_vma（-）

### bpf_helper loop (id=181)

- **路径：** BPF_FUNC_LOOP (id 181)
- **类型：** BPF helper
- **范围：** id=181（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 loop
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** loop（-）

### bpf_helper strncmp (id=182)

- **路径：** BPF_FUNC_STRNCMP (id 182)
- **类型：** BPF helper
- **范围：** id=182（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 strncmp
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** strncmp（-）

### bpf_helper get_func_arg (id=183)

- **路径：** BPF_FUNC_GET_FUNC_ARG (id 183)
- **类型：** BPF helper
- **范围：** id=183（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_func_arg
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_func_arg（-）

### bpf_helper get_func_ret (id=184)

- **路径：** BPF_FUNC_GET_FUNC_RET (id 184)
- **类型：** BPF helper
- **范围：** id=184（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_func_ret
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_func_ret（-）

### bpf_helper get_func_arg_cnt (id=185)

- **路径：** BPF_FUNC_GET_FUNC_ARG_CNT (id 185)
- **类型：** BPF helper
- **范围：** id=185（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_func_arg_cnt
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_func_arg_cnt（-）

### bpf_helper get_retval (id=186)

- **路径：** BPF_FUNC_GET_RETVAL (id 186)
- **类型：** BPF helper
- **范围：** id=186（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 get_retval
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** get_retval（-）

### bpf_helper set_retval (id=187)

- **路径：** BPF_FUNC_SET_RETVAL (id 187)
- **类型：** BPF helper
- **范围：** id=187（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 set_retval
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** set_retval（-）

### bpf_helper xdp_get_buff_len (id=188)

- **路径：** BPF_FUNC_XDP_GET_BUFF_LEN (id 188)
- **类型：** BPF helper
- **范围：** id=188（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 xdp_get_buff_len
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** xdp_get_buff_len（-）

### bpf_helper xdp_load_bytes (id=189)

- **路径：** BPF_FUNC_XDP_LOAD_BYTES (id 189)
- **类型：** BPF helper
- **范围：** id=189（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 xdp_load_bytes
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** xdp_load_bytes（-）

### bpf_helper xdp_store_bytes (id=190)

- **路径：** BPF_FUNC_XDP_STORE_BYTES (id 190)
- **类型：** BPF helper
- **范围：** id=190（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 xdp_store_bytes
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** xdp_store_bytes（-）

### bpf_helper copy_from_user_task (id=191)

- **路径：** BPF_FUNC_COPY_FROM_USER_TASK (id 191)
- **类型：** BPF helper
- **范围：** id=191（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 copy_from_user_task
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** copy_from_user_task（-）

### bpf_helper skb_set_tstamp (id=192)

- **路径：** BPF_FUNC_SKB_SET_TSTAMP (id 192)
- **类型：** BPF helper
- **范围：** id=192（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skb_set_tstamp
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skb_set_tstamp（-）

### bpf_helper ima_file_hash (id=193)

- **路径：** BPF_FUNC_IMA_FILE_HASH (id 193)
- **类型：** BPF helper
- **范围：** id=193（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ima_file_hash
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ima_file_hash（-）

### bpf_helper kptr_xchg (id=194)

- **路径：** BPF_FUNC_KPTR_XCHG (id 194)
- **类型：** BPF helper
- **范围：** id=194（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 kptr_xchg
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** kptr_xchg（-）

### bpf_helper map_lookup_percpu_elem (id=195)

- **路径：** BPF_FUNC_MAP_LOOKUP_PERCPU_ELEM (id 195)
- **类型：** BPF helper
- **范围：** id=195（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 map_lookup_percpu_elem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** map_lookup_percpu_elem（-）

### bpf_helper skc_to_mptcp_sock (id=196)

- **路径：** BPF_FUNC_SKC_TO_MPTCP_SOCK (id 196)
- **类型：** BPF helper
- **范围：** id=196（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 skc_to_mptcp_sock
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** skc_to_mptcp_sock（-）

### bpf_helper dynptr_from_mem (id=197)

- **路径：** BPF_FUNC_DYNPTR_FROM_MEM (id 197)
- **类型：** BPF helper
- **范围：** id=197（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 dynptr_from_mem
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** dynptr_from_mem（-）

### bpf_helper ringbuf_reserve_dynptr (id=198)

- **路径：** BPF_FUNC_RINGBUF_RESERVE_DYNPTR (id 198)
- **类型：** BPF helper
- **范围：** id=198（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_reserve_dynptr
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_reserve_dynptr（-）

### bpf_helper ringbuf_submit_dynptr (id=199)

- **路径：** BPF_FUNC_RINGBUF_SUBMIT_DYNPTR (id 199)
- **类型：** BPF helper
- **范围：** id=199（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_submit_dynptr
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_submit_dynptr（-）

### bpf_helper ringbuf_discard_dynptr (id=200)

- **路径：** BPF_FUNC_RINGBUF_DISCARD_DYNPTR (id 200)
- **类型：** BPF helper
- **范围：** id=200（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ringbuf_discard_dynptr
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ringbuf_discard_dynptr（-）

### bpf_helper dynptr_read (id=201)

- **路径：** BPF_FUNC_DYNPTR_READ (id 201)
- **类型：** BPF helper
- **范围：** id=201（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 dynptr_read
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** dynptr_read（-）

### bpf_helper dynptr_write (id=202)

- **路径：** BPF_FUNC_DYNPTR_WRITE (id 202)
- **类型：** BPF helper
- **范围：** id=202（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 dynptr_write
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** dynptr_write（-）

### bpf_helper dynptr_data (id=203)

- **路径：** BPF_FUNC_DYNPTR_DATA (id 203)
- **类型：** BPF helper
- **范围：** id=203（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 dynptr_data
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** dynptr_data（-）

### bpf_helper tcp_raw_gen_syncookie_ipv4 (id=204)

- **路径：** BPF_FUNC_TCP_RAW_GEN_SYNCOOKIE_IPV4 (id 204)
- **类型：** BPF helper
- **范围：** id=204（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_raw_gen_syncookie_ipv4
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_raw_gen_syncookie_ipv4（-）

### bpf_helper tcp_raw_gen_syncookie_ipv6 (id=205)

- **路径：** BPF_FUNC_TCP_RAW_GEN_SYNCOOKIE_IPV6 (id 205)
- **类型：** BPF helper
- **范围：** id=205（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_raw_gen_syncookie_ipv6
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_raw_gen_syncookie_ipv6（-）

### bpf_helper tcp_raw_check_syncookie_ipv4 (id=206)

- **路径：** BPF_FUNC_TCP_RAW_CHECK_SYNCOOKIE_IPV4 (id 206)
- **类型：** BPF helper
- **范围：** id=206（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_raw_check_syncookie_ipv4
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_raw_check_syncookie_ipv4（-）

### bpf_helper tcp_raw_check_syncookie_ipv6 (id=207)

- **路径：** BPF_FUNC_TCP_RAW_CHECK_SYNCOOKIE_IPV6 (id 207)
- **类型：** BPF helper
- **范围：** id=207（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 tcp_raw_check_syncookie_ipv6
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** tcp_raw_check_syncookie_ipv6（-）

### bpf_helper ktime_get_tai_ns (id=208)

- **路径：** BPF_FUNC_KTIME_GET_TAI_NS (id 208)
- **类型：** BPF helper
- **范围：** id=208（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ktime_get_tai_ns
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ktime_get_tai_ns（-）

### bpf_helper user_ringbuf_drain (id=209)

- **路径：** BPF_FUNC_USER_RINGBUF_DRAIN (id 209)
- **类型：** BPF helper
- **范围：** id=209（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 user_ringbuf_drain
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** user_ringbuf_drain（-）

### bpf_helper cgrp_storage_get (id=210)

- **路径：** BPF_FUNC_CGRP_STORAGE_GET (id 210)
- **类型：** BPF helper
- **范围：** id=210（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 cgrp_storage_get
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** cgrp_storage_get（-）

### bpf_helper cgrp_storage_delete (id=211)

- **路径：** BPF_FUNC_CGRP_STORAGE_DELETE (id 211)
- **类型：** BPF helper
- **范围：** id=211（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 cgrp_storage_delete
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** cgrp_storage_delete（-）

### bpf_helper ai_query (id=212)

- **路径：** BPF_FUNC_AI_QUERY (id 212)
- **类型：** BPF helper
- **范围：** id=212（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ai_query
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ai_query（-）

### bpf_helper ai_telemetry (id=213)

- **路径：** BPF_FUNC_AI_TELEMETRY (id 213)
- **类型：** BPF helper
- **范围：** id=213（稳定 ABI）
- **默认值：** -
- **含义：** BPF 辅助函数 ai_telemetry
- **AI 控制用途：** AI 程序（BPF）内调用该 helper 感知/控制系统
- **相关源码：** include/uapi/linux/bpf.h
- **相关内核符号：** ai_telemetry（-）

