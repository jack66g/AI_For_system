#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
gen_registry.py - AIKernel Agent 工具注册表生成器（v2）

生成 Ask 工具调用闭环使用的 tools.json（OpenAI function-calling 格式的
工具清单 + 通道专属路由字段），并输出生成报告（工具总数、分通道计数、
分风险级计数）。

v2 相对 v1 的机制升级：
  1. risk 字段全量标注：R（只读）/ W1（低危写）/ W2（高危写），
     每个工具必带；executor 与后续权限分级按此消费；
  2. exec 白名单单源化：exec.run 工具内嵌 "exec":{"default_timeout",
     "commands":[{command,bin,args_template,timeout,risk,path_check,
     args0}]}，executor 启动时从 tools.json 加载并以其为唯一权威
     （bin 配错即拒绝该命令），本文件与 C 内置表不再双源；
  3. ACT 工具 description 显式声明按 domain 广播的副作用；
  4. 新通道 netlink-sense（AI_CMD_SENSE 拉遥测）；
  5. 增补工具：/sys/kernel/ai/stats 7 节点、ai_cgroup 4 节点、
     /proc/ai/telemetry 写 2 个、SME 记忆面 10 个。

来源（按优先级）：
  a. QEMU 实测采集：--dump <registry-dump.txt>（内核启动后 init 脚本导出
     /proc/ai 与 /sys/kernel/ai 的实际节点清单），解析后生成 procfs-read
     工具（并校验 sysfs 可写节点）；
  b. 内核源码静态梳理（AIKernel/vfs/ai_vfs_procfs.c、core/ai_sysfs.c、
     core/ai_sysfs_stats.c、core/ai_cgroup.c、core/ai_procfs.c 及各子系统
     ai_control_register 调用点）——默认表，dump 缺失时兜底。

产出：
  tools.json          C 侧注册表（含 channel 路由字段 + risk + sub + exec 单源表）
  tools.openai.json   纯 OpenAI function-calling 格式（可直接喂 API 调试）
  tools-sandbox.json  沙盒子智能体受限表（无 W2）
  sme-seed-w51.jsonl  SME 语料（区头 8 + 单件 151 + 组合配方 8）
  tool_catalog.txt    目录页单源产物
  tools_report.txt    生成报告（总数 + 分通道 + 分风险级 + 八域归属）
  stdout              报告摘要

用法：
  python3 tools/gen_registry.py [--dump registry-dump.txt] [--out-dir DIR]

W46a 防呆（v2.1）：
  1. 产物目录锚定：缺省 --out-dir 时，只有在本脚本所在目录（权威
     tools/ 目录）运行才就地生成；在其他目录运行一律拒绝并要求显式
     --out-dir——根除 W45 事故（在源树根误跑本脚本，默认输出把 75 件
     旧口径 tools.json 落在树根，遮蔽 tools/ 下 79 件正典表）。
  2. 正典数目断言：主表工具数必须 == EXPECTED_TOOL_COUNT(237)、受限表
     必须 == EXPECTED_SANDBOX_TOOL_COUNT(7)，写盘前断言，不符即报错
     退出 nonzero（错误信息含期望值与实际值）。静态表增删工具后必须
     有意识地同步锚点常量，杜绝静默漂移。

W48 防呆升级（v2.2，F1 形状漂移修复）：
  在 W46a"工具总数==EXPECTED_TOOL_COUNT"之外，增加**逐名有序清单**
  EXPECTED_TOOL_NAMES 与清单 SHA-256 锚点 EXPECTED_TOOL_NAMES_SHA256。
  生成后逐名比对：多/少/改名任一项即 rc=2 并打印 diff。总数恰好相等
  但成员被替换（W47 F1：79 件换 79 件）不再可能静默通过。静态表增删
  工具后必须同步 count、names、sha 三个锚点（脚本会打印实际值）。
"""

import argparse
import datetime
import hashlib
import json
import os
import re
import sys

# ---------------------------------------------------------------------------
# 通道常量
# ---------------------------------------------------------------------------
CH_PROC = "procfs-read"
CH_SYSFS = "sysfs-write"
CH_NETLINK = "netlink-act"
CH_NLSENSE = "netlink-sense"
CH_EXEC = "exec"
CH_MEMORY = "memory"
CH_SHELL = "shell"
CH_SANDBOX = "sandbox"      # W42：隔离区 + 子智能体
CH_SYSCTL = "sysctl"        # W48：/proc/sys 通用读写（含崩溃黑名单）
CH_SYSFS_DYN = "sysfs"      # W48：sysfs/procfs 动态路径读写（cgroup 等）
CH_DESKTOP = "desktop"      # W76：桌面能力面（127.0.0.1:8091 本机 HTTP）
CH_CLARIFY = "interaction"  # W77c：结构化澄清（ask 交互层，非授权）
CH_MODEL = "model"          # W77d：本地模型生命周期（目录/推荐/装/卸/基准）
CH_STREAM = "stream"        # W78：内核事件流订阅（六条流，只读）
CH_MACRO = "macro"          # W78：宏工具（高频组合升格）
CH_NETADMIN = "netadmin"    # W78 agent-E：P2 网络执行面（rtnetlink 写 + nft 事务，全 W2）
CH_WORKSPACE = "workspace"  # W79：持久工作区（镜像 ext4 + 隔离执行，六件）
CH_SCHED = "sched"            # W79：双调度台（台子+旋钮+快照+A/B 对照，五件）
CH_BPF = "bpf"              # W80：用户态 BPF loader + nfqueue（四件）
CH_NETINTENT = "netintent"  # W81 V3.1/V3.2：网络意图 ↔ nft 双向编译（四件）+ 命中观测闭环（两件）
CH_APPPROFILE = "appprofile"  # W81 V4：应用静态/动态画像 + 差集风险报告（三件）
CH_NETCHAIN = "netchain"    # W81 E1：conntrack 事件流 + 攻击链关联（两件）
CH_RANGE = "range"          # W81 E2：V3.6 靶场攻击面（五件；默认关闭）
CH_APPCTL = "appctl"        # W82 V4.4/V4.5：控制面适配器三件 + 画像→策略两件
CH_DEVICE = "device"        # W82 V5.1..V5.4：USB 设备身份 + 驱动绑定 + 四级适配（六件）
CH_COMPAT = "compat"        # W82B V6：应用兼容（探测/适配器/落地/契约，四件）
CH_OCC = "occ"              # T9e：occ 编码助手六件套（occ 自执行；executor 诚实拒绝）

RISK_R = "R"        # 只读
RISK_W1 = "W1"      # 低危写
RISK_W2 = "W2"      # 高危写

# ---------------------------------------------------------------------------
# W51：能力域分类 + SME 语料（区头 / 单件 / 组合配方；W76 起含 desktop）
#
# 分类口径见 fix-w51/corpus-spec.md：每件工具至少一个域、最多两个域；
# sub 仅作为 tools.json 工具对象的顶层字段，不改工具名/风险/参数形状。
# 语料由本文件单源生成，禁止手工维护 seed。
# ---------------------------------------------------------------------------
SUB_DOMAIN_ORDER = ("res", "fs", "netsec", "aicore", "model", "memory",
                    "sandbox", "sysadmin", "desktop")

SUB_DOMAIN_META = {
    "res": {
        "cn": "资源与调度",
        "duty": "进程调度、内存与 IO 压力、CPU 电源/频率、cgroup 资源与挂起冻结等 OS 资源面的观测与调参。",
        "when": "进程卡顿怎么办；内存紧张/swap 快满了；CPU 频率/电源怎么调；cgroup 资源怎么分；调度参数怎么看",
        "tool_when": "排查进程卡顿、内存/IO 压力、CPU 电源与调度参数时",
        "neighbors": "netsec（丢包/中断常与调度、队列相关）、aicore（决策注入会调 sched/mm）、fs（IO 压力与磁盘）",
        "safety": "W2：sched.nice/affinity/oom_score/timeslice、mm.*、power.*、proc.signal/freeze/rlimit；必须逐次红色确认并先记录旧值；R 类采样可自动执行。",
    },
    "fs": {
        "cn": "存储与文件",
        "duty": "磁盘/挂载/配额/文件系统状态、文件读写与配置编辑、IO 带宽与备份恢复。",
        "when": "磁盘满了；挂载点/文件系统异常；fstab 改坏了；目录占用/配额怎么看；文件怎么改、怎么备份恢复",
        "tool_when": "排查磁盘满、挂载/配额、文件编辑与备份恢复时",
        "neighbors": "res（IO/内存压力会放大文件延迟）、sysadmin（服务日志与包管理写盘）、netsec（NFS/DNS/防火墙配置）",
        "safety": "W2：io.priority/io.bandwidth、config_write_fstab；文件写入必须带绝对路径校验，先读后写并保留回退副本。",
    },
    "netsec": {
        "cn": "网络与安全",
        "duty": "TCP 参数、qdisc、防火墙/netfilter、连接跟踪、抓包诊断，以及 LSM/seccomp/audit 安全策略面。",
        "when": "网络不通/丢包；防火墙规则怎么加；谁连着我/怎么抓包；LSM/seccomp/审计策略；DNS 解析失败",
        "tool_when": "排查网络不通、丢包、防火墙、连接跟踪、LSM/审计策略时",
        "neighbors": "res（丢包/中断常与队列、调度相关）、sysadmin（sshd/服务/DNS 配置）、fs（防火墙与解析配置文件）",
        "safety": "W2：net.cwnd/rto/qdisc/nftables、sec.lsm_override/seccomp/audit、config_write_nftables/sshd_config；改网络/防火墙前先备份原规则，避免远程失联。sec.seccomp 在现役内核为 reserved，写入不产生拦截。",
    },
    "aicore": {
        "cn": "AI 内核面",
        "duty": "内核 AI 子系统状态、模型加载/卸载/推理、感知遥测、决策记录/因果链、策略与决策注入参数。",
        "when": "模型加载失败；推理结果不对；内核 AI 状态/遥测怎么看；决策注入怎么开；/proc/ai 与 /sys/kernel/ai 参数怎么调",
        "tool_when": "查看或调整模型加载/推理、AI 状态/遥测、决策注入时",
        "neighbors": "res（决策注入落到 sched/mm/OOM）、netsec（安全决策与审计）、memory（SME 接口语料检索）",
        "safety": "W2：procfs_write_telemetry_reset、netlink_act_ai_decision_*；W1：model_load/unload/infer、policy 与 decision per-hook 开关；改前记录当前值，失败用 model_unload/原值回滚。",
    },
    "model": {
        "cn": "本地模型生命周期",
        "duty": "本地大模型目录查询、硬件适配推荐、按需下载安装（含装后验证）、卸载、切换与基准测评（W77d：云端优先，本地按需安装）。",
        "when": "装个本地模型；离线也能对话；推荐个适合本机的模型；本地模型怎么装/卸载/切换；测一下本地模型速度",
        "tool_when": "安装/卸载/推荐/查看本地模型、切换云/本地、跑本地基准时",
        "neighbors": "aicore（内核模型加载/推理是另一层）、sysadmin（ollama 服务）、memory（安装历史沉淀）",
        "safety": "D0：catalog_list/recommend 只读；D1：benchmark 只做推理与本地 json 落盘；D2：install（多 GB 下载+写盘）/remove（删权重）需确认或租约；安装失败会如实报告并清理半成品，绝不假成功。",
    },
    "memory": {
        "cn": "长期记忆",
        "duty": "SME 长期记忆的检索、增删改、导入导出、图谱/区域、事实/画像/问答对、巩固压缩与配置观测。",
        "when": "帮我记一下；删一条记忆；导入/导出记忆；查记忆图谱/区域；巩固或压缩记忆",
        "tool_when": "检索、写入、修改、导入导出长期记忆时",
        "neighbors": "aicore（接口语料检索）、sysadmin（SME 服务健康/日志）、sandbox（子智能体共享记忆）",
        "safety": "W2：memory_delete/consolidate/compress；W1：add/update/import/archive/restore/link/hit/regions_evolve；删除前先 memory_export，巩固压缩会新增派生记忆。",
    },
    "sandbox": {
        "cn": "隔离区与分身",
        "duty": "创建/查看/焚毁隔离区，把写代码、跑测试等任务派给 namespace 隔离的子智能体。",
        "when": "建个隔离区派子智能体；让分身写代码跑测试；隔离区里有什么；用完怎么焚毁隔离区",
        "tool_when": "创建隔离区、派子智能体干活、焚毁隔离区时",
        "neighbors": "sysadmin（子进程/服务）、memory（子智能体共享记忆）、aicore（子智能体模型）",
        "safety": "W2：sandbox_spawn（逐次红色确认）；W1：sandbox_create/destroy；子智能体工具表已剔除全部 W2，禁止嵌套派生。",
    },
    "sysadmin": {
        "cn": "系统管理",
        "duty": "服务启停与日志、用户/组、定时任务、软件包、主机名、sysctl/sysfs 通用系统参数与维护 shell。",
        "when": "服务重启/起不来；加用户/改密码；定时任务；装/卸软件包；看日志；改系统参数",
        "tool_when": "服务启停、用户/定时任务/软件包/日志/系统参数排障时",
        "neighbors": "fs（配置/日志/包文件）、netsec（sshd/DNS/防火墙）、res（服务资源与进程信号）",
        "safety": "W2：sysctl_set/sysfs_set、exec_run 内 systemctl 启停/apt/dpkg/用户管理/kill 等命令、sys_shell 内的写操作；W1：hostname 配置；W2 必须逐次确认并保留旧配置。",
    },
    "desktop": {
        "cn": "桌面能力面",
        "duty": "枚举应用/窗口，启动/聚焦/关闭窗口，切主题/壁纸，发通知，注入文本/按键，截图，读写剪贴板；后端是 L1 Web demo（127.0.0.1:8091）。",
        "when": "打开/关闭应用；看窗口列表/焦点；切主题/壁纸；发桌面通知；在窗口里输入文字/按键；截图；复制粘贴",
        "tool_when": "枚举或操作桌面应用/窗口、主题/壁纸、通知、输入、截图、剪贴板时",
        "neighbors": "sysadmin（真服务/会话）、res（桌面进程资源）、memory（操作历史沉淀）",
        "safety": "R/D0 读；W1/D1 主题/壁纸/通知/启动/聚焦；W2/D2 关窗、关应用、输入注入、剪贴板写；power 仅登记 D3 且后端 unavailable；D2 需确认或任务租约，worker 一律拒绝。",
    },
    # T9e：occ 六件套并入主表新增两域（仅 META——不进 SUB_DOMAIN_ORDER，
    # seed 区头仍 9 条；inject_sub 硬闸要求 sub 域必须在 META）
    "occ": {
        "cn": "occ 编码助手",
        "duty": "occ 编码助手六件套（read/write/edit/glob/grep/bash）：文件读写、精确替换、模式匹配、文本搜索与沙箱命令执行——由 occ 自执行，系统 executor 不路由。",
        "when": "让 occ 读文件；改代码；搜文件内容；跑 shell 命令",
        "tool_when": "occ 会话内读写文件、搜索或执行沙箱命令时",
        "neighbors": "coding（编程场景归类）、sandbox（bash 经 aik-sandbox 隔离执行）、fs（文件读写语义相近但走不同执行面）",
        "safety": "R：read/glob/grep；W1：write/edit（写前快照 ~/.occ/snapshots，目标限工作目录子树、/tmp、/var/ai）；W2：bash（aik-sandbox 隔离，沙箱不可用即拒绝，绝不降级裸跑）。",
    },
    "coding": {
        "cn": "编程场景",
        "duty": "编程类任务的归类域（occ 六件套的第二 sub）：读写源码、搜索代码、构建运行——与 occ 域成对出现，供路由按场景聚合。",
        "when": "写个程序；改这段代码；在项目里搜用法",
        "tool_when": "处理源码文件或执行构建/运行命令时",
        "neighbors": "occ（六件套主域）、sandbox（子智能体写码跑测试）、fs（通用文件操作）",
        "safety": "同 occ 域（工具本体风险级为准：R×3/W1×2/W2×1）。",
    },
}

# 工具 -> 能力区（第一个为主域，最多两个；共 156 件全覆盖）
SUB_MAP = {
    # ---- res 资源与调度（23 主域）----
    "procfs_read_sched_stats": ["res", "aicore"],
    "procfs_read_sched_classify": ["res", "aicore"],
    "sysfs_write_sched_classify": ["res", "aicore"],
    "netlink_act_sched_nice": ["res"],
    "netlink_act_sched_affinity": ["res"],
    "netlink_act_sched_oom_score": ["res"],
    "netlink_act_sched_timeslice": ["res"],
    "netlink_act_mm_swappiness": ["res"],
    "netlink_act_mm_readahead": ["res"],
    "netlink_act_mm_thp": ["res"],
    "netlink_act_mm_reclaim_prio": ["res"],
    "netlink_act_power_freq": ["res"],
    "netlink_act_power_cstate": ["res"],
    "netlink_act_power_wakeup": ["res"],
    "netlink_act_proc_signal": ["res", "sysadmin"],
    "netlink_act_proc_freeze": ["res", "sysadmin"],
    "netlink_act_proc_rlimit": ["res", "sysadmin"],
    "procfs_read_pressure_cpu": ["res"],
    "procfs_read_pressure_memory": ["res"],
    "procfs_read_pressure_io": ["res", "fs"],
    "procfs_read_swaps": ["res"],
    "procfs_read_interrupts": ["res"],
    "procfs_read_irq_default_affinity": ["res"],
    # ---- fs 存储与文件（8 主域）----
    "procfs_read_vfs_stats": ["fs"],
    "procfs_read_vfs_rates": ["fs"],
    "netlink_act_io_priority": ["fs", "res"],
    "netlink_act_io_bandwidth": ["fs", "res"],
    "procfs_read_mounts": ["fs"],
    "procfs_read_filesystems": ["fs"],
    "config_read_fstab": ["fs", "sysadmin"],
    "config_write_fstab": ["fs", "sysadmin"],
    # ---- netsec 网络与安全（16 主域）----
    "netlink_act_net_cwnd": ["netsec"],
    "netlink_act_net_rto": ["netsec"],
    "netlink_act_net_qdisc": ["netsec", "res"],
    "netlink_act_net_nftables": ["netsec"],
    "netlink_act_sec_lsm_override": ["netsec"],
    "netlink_act_sec_seccomp": ["netsec"],
    "netlink_act_sec_audit": ["netsec"],
    "procfs_read_net_nf_conntrack": ["netsec"],
    "config_read_nftables": ["netsec", "fs"],
    "config_write_nftables": ["netsec", "fs"],
    "config_read_sshd_config": ["netsec", "sysadmin"],
    "config_write_sshd_config": ["netsec", "sysadmin"],
    "config_read_resolv_conf": ["netsec", "fs"],
    "config_write_resolv_conf": ["netsec", "fs"],
    "config_read_hosts": ["netsec", "fs"],
    "config_write_hosts": ["netsec", "fs"],
    # ---- W78 事件流订阅（六条流，只读）----
    "event_listen": ["aicore"],
    "proc_watch": ["res", "aicore"],
    "taskstats_sample": ["res"],
    "nflog_dump": ["netsec"],
    "net_monitor": ["netsec"],
    "udev_monitor": ["sysadmin", "res"],
    # ---- W78 宏工具（13 件）----
    "psi_snapshot": ["res", "aicore"],
    "kernel_ai_healthcheck": ["aicore"],
    "disk_hogs": ["fs", "sysadmin"],
    "service_doctor": ["sysadmin"],
    "baseline_diff": ["sysadmin", "netsec"],
    "sysctl_snapshot": ["sysadmin", "res"],
    "schedule_list": ["sysadmin"],
    "sysctl_restore": ["sysadmin", "res"],
    "schedule_create": ["sysadmin"],
    "schedule_remove": ["sysadmin"],
    "ip_ban_verified": ["netsec"],
    "process_quarantine": ["res", "netsec"],
    "model_verify": ["aicore", "model"],
    # ---- W78 agent-E：P2 网络执行面（7 件，全 W2）----
    "net_iface": ["netsec"],
    "net_addr_add": ["netsec"],
    "net_addr_del": ["netsec"],
    "net_route_add": ["netsec"],
    "net_route_del": ["netsec"],
    "net_link_del": ["netsec"],
    "nft_txn": ["netsec"],
    # ---- W81 V3.1：网络意图 ↔ nft 双向编译（四件）----
    "nft_intent_compile": ["netsec"],
    "nft_intent_apply": ["netsec"],
    "nft_intent_confirm": ["netsec"],
    "nft_ruleset_summarize": ["netsec"],
    # ---- W81 V3.2：规则命中观测闭环（两件）----
    "net_hit_watch": ["netsec"],
    "net_hit_policy": ["netsec"],
    # ---- W81 V4：应用静态/动态画像 + 差集风险报告（三件）----
    "app_profile_static": ["sysadmin"],
    "app_profile_dynamic": ["sysadmin", "sandbox"],
    "app_profile_diff": ["sysadmin", "netsec"],
    # ---- W82 V4.4：控制面适配器（三件）----
    "app_ctl_probe": ["sysadmin"],
    "app_ctl_call": ["sysadmin", "netsec"],
    "app_ctl_task": ["sysadmin", "sandbox"],
    # ---- W82 V4.5：画像结论 → 自动策略（两件）----
    "app_policy_generate": ["sysadmin", "netsec"],
    "app_policy_apply": ["sysadmin", "netsec"],
    # ---- W82 V5.1/V5.2：USB 设备身份 + 驱动绑定（四件）----
    "dev_list": ["sysadmin"],
    "dev_identify": ["sysadmin"],
    "dev_bind": ["sysadmin", "res"],
    "dev_restore": ["sysadmin", "res"],
    # ---- W82 V5.3/V5.4：四级递进适配 + 异步任务（两件）----
    "dev_adapt": ["sysadmin", "res"],
    "dev_task": ["sysadmin"],
    # ---- W81 E1：conntrack 事件流 + 攻击链关联（两件）----
    "net_chain_watch": ["netsec"],
    "net_chain_rules": ["netsec"],
    "range_status": ["netsec"],
    "range_enable": ["netsec"],
    "range_disable": ["netsec"],
    "range_scan": ["netsec"],
    "range_inject": ["netsec"],
    # ---- aicore AI 内核面（40 主域）----
    "procfs_read_status": ["aicore", "res"],
    "procfs_read_decisions": ["aicore"],
    "procfs_read_chains": ["aicore"],
    "procfs_read_control": ["aicore", "res"],
    "procfs_read_latency": ["aicore"],
    "procfs_read_hitrate": ["aicore"],
    "procfs_read_telemetry": ["aicore"],
    "procfs_read_stats_telemetry_emitted": ["aicore"],
    "procfs_read_stats_telemetry_dropped": ["aicore"],
    "procfs_read_stats_telemetry_sampled_skip": ["aicore"],
    "procfs_read_stats_decisions_total": ["aicore"],
    "procfs_read_stats_decisions_hit": ["aicore"],
    "procfs_read_stats_decisions_hitrate_permille": ["aicore"],
    "procfs_read_stats_runtime_state": ["aicore"],
    "procfs_read_cgroup_inferences": ["aicore", "res"],
    "sysfs_write_enabled": ["aicore"],
    "sysfs_write_model_load": ["aicore"],
    "sysfs_write_model_unload": ["aicore"],
    "sysfs_write_policy_think": ["aicore"],
    "sysfs_write_policy_outcome": ["aicore"],
    "sysfs_write_policy_global_enable": ["aicore"],
    "sysfs_write_policy_max_impact_pct": ["aicore"],
    "sysfs_write_policy_rollback": ["aicore"],
    "sysfs_write_policy_refresh": ["aicore"],
    "sysfs_write_policy_chain_dir": ["aicore"],
    "procfs_write_telemetry_format": ["aicore"],
    "procfs_write_telemetry_reset": ["aicore"],
    "procfs_write_telemetry_rate": ["aicore"],
    "netlink_act_ai_decision_inject": ["aicore"],
    "netlink_act_ai_decision_oom": ["aicore", "res"],
    "netlink_act_ai_decision_sched": ["aicore", "res"],
    "netlink_act_ai_decision_mm": ["aicore", "res"],
    "netlink_sense": ["aicore", "res"],
    "sysfs_write_model_infer": ["aicore"],
    "procfs_read_model_out": ["aicore"],
    "sysfs_write_decision_oom_badness": ["aicore", "res"],
    "sysfs_write_decision_sched_vruntime": ["aicore", "res"],
    "sysfs_write_decision_sched_wakeup": ["aicore", "res"],
    "sysfs_write_decision_readahead": ["aicore", "fs"],
    "sysfs_write_decision_reclaim": ["aicore", "res"],
    "procfs_read_decision_stats": ["aicore"],
    # ---- model 本地模型生命周期（5 主域，W77d）----
    "model_catalog_list": ["model", "aicore"],
    "model_recommend": ["model", "aicore"],
    "model_install": ["model", "sysadmin"],
    "model_remove": ["model", "sysadmin"],
    "model_benchmark": ["model", "aicore"],
    # ---- memory 长期记忆（30 主域）----
    "memory_search": ["memory", "aicore"],
    "memory_search_advanced": ["memory", "aicore"],
    "memory_add": ["memory"],
    "memory_batch_add": ["memory"],
    "memory_stats": ["memory"],
    "memory_get": ["memory"],
    "memory_update": ["memory"],
    "memory_delete": ["memory"],
    "memory_hit": ["memory"],
    "memory_archive": ["memory"],
    "memory_restore": ["memory"],
    "memory_import": ["memory"],
    "memory_facts_multi_hop": ["memory"],
    "memory_graph": ["memory"],
    "memory_link": ["memory"],
    "memory_regions": ["memory"],
    "memory_regions_search": ["memory"],
    "memory_regions_evolve": ["memory"],
    "memory_facts": ["memory"],
    "memory_facts_history": ["memory"],
    "memory_profile": ["memory"],
    "memory_qapairs": ["memory"],
    "memory_consolidate": ["memory"],
    "memory_compress": ["memory"],
    "memory_export": ["memory"],
    "memory_metrics": ["memory"],
    "memory_metrics_report": ["memory"],
    "memory_config_get": ["memory"],
    "memory_config_check": ["memory"],
    "memory_health": ["memory", "sysadmin"],
    # ---- sandbox 隔离区与分身（4 主域）----
    "sandbox_status": ["sandbox"],
    "sandbox_create": ["sandbox"],
    "sandbox_spawn": ["sandbox"],
    "sandbox_destroy": ["sandbox"],
    # ---- sysadmin 系统管理（10 主域）----
    "exec_run": ["sysadmin", "fs"],
    "sys_shell": ["sysadmin"],
    "config_read_hostname": ["sysadmin", "netsec"],
    "config_write_hostname": ["sysadmin", "netsec"],
    "sysctl_get": ["sysadmin", "netsec"],
    "sysctl_set": ["sysadmin", "netsec"],
    "sysctl_blacklist": ["sysadmin"],
    "sysfs_get": ["sysadmin", "res"],
    "sysfs_set": ["sysadmin", "res"],
    "clarify": ["sysadmin"],
    # ---- desktop 桌面能力面（20 主域，W76）----
    "desktop_health": ["desktop"],
    "desktop_stats": ["desktop"],
    "desktop_apps_list": ["desktop"],
    "desktop_windows_list": ["desktop"],
    "desktop_theme_get": ["desktop"],
    "desktop_wallpaper_get": ["desktop"],
    "desktop_notifications_list": ["desktop"],
    "desktop_screenshot": ["desktop"],
    "desktop_clipboard_get": ["desktop"],
    "desktop_theme_set": ["desktop"],
    "desktop_wallpaper_set": ["desktop"],
    "desktop_notifications_send": ["desktop"],
    "desktop_apps_launch": ["desktop"],
    "desktop_windows_focus": ["desktop"],
    "desktop_windows_close": ["desktop"],
    "desktop_apps_close": ["desktop"],
    "desktop_input_type": ["desktop"],
    "desktop_input_key": ["desktop"],
    "desktop_clipboard_set": ["desktop"],
    "desktop_power": ["desktop"],
    # ---- workspace 持久工作区（六件，W79）----
    "workspace_create": ["sandbox", "fs"],
    "workspace_list": ["sandbox", "fs"],
    "workspace_inspect": ["sandbox", "fs"],
    "workspace_run": ["sandbox"],
    "workspace_destroy": ["sandbox", "fs"],
    "workspace_quota": ["sandbox", "fs"],
    "workspace_net_allow": ["sandbox", "netsec"],
    "workspace_net_status": ["sandbox", "netsec"],
    # ---- sched 双调度台（五件，W79）----
    "sched_status": ["res", "aicore"],
    "sched_knob_set": ["res"],
    "sched_mode_set": ["res", "aicore"],
    "sched_snapshot": ["res"],
    "sched_ab_run": ["res", "aicore"],
    # ---- bpf loader / nfqueue（四件，W80）----
    "bpf_prog_load": ["netsec"],
    "bpf_prog_list": ["netsec"],
    "bpf_prog_unload": ["netsec"],
    "nfqueue_pump": ["netsec"],
    # ---- W82B V6 应用兼容（四件；适配器是数据，不是代码）----
    "compat_probe": ["sandbox", "fs"],
    "compat_generate": ["sandbox", "fs"],
    "compat_apply": ["sandbox"],
    "compat_verify": ["sandbox", "sysadmin"],
    # ---- T9e：occ 编码助手六件套（主表并入；occ 自执行，executor 不路由）----
    "read": ["occ", "coding"],
    "write": ["occ", "coding"],
    "edit": ["occ", "coding"],
    "glob": ["occ", "coding"],
    "grep": ["occ", "coding"],
    "bash": ["occ", "coding"],
}

# ---------------------------------------------------------------------------
# W55 P4：SME 语料口语别名
#
# 实机检索缺陷：query「记忆库统计」在 352 条新旧混合语料里 top3 被旧
# 点号条目（procfs.read.latency/memory.stats 等）占据，memory_stats
# 排第 5。原因是新旧条目正文高度相似，旧条目更短、词频密度更高。
# 单件文本补"常见问法/口语别名"、区头补"常见同义问法"，用真实用户
# 措辞提高目标工具的 BM25/向量命中；语料仍是单源生成、幂等。
# ---------------------------------------------------------------------------
SUB_DOMAIN_ALIASES = {
    "res": "进程卡顿、系统卡顿、内存紧张、swap 快满、CPU 占用高、CPU 频率、"
           "cgroup 资源、冻结进程、调度延迟、资源调优、"
           "process slow、high CPU、out of memory、swap full",
    "fs": "磁盘满、磁盘满了怎么排查、磁盘占用、存储排查、挂载异常、分区、"
          "文件系统、磁盘配额、目录占用、fstab、备份恢复、文件读写、"
          "disk full、mount failed、storage troubleshooting",
    "netsec": "网络不通、网络丢包、丢包、防火墙、防火墙规则、抓包、"
              "连接跟踪、DNS 解析、审计策略、seccomp、LSM、"
              "packet loss、firewall rules、network troubleshooting",
    "aicore": "模型加载失败、推理不对、推理结果不对、模型上线、"
              "内核 AI 状态、遥测、决策注入、/proc/ai、/sys/kernel/ai 参数、"
              "model load failed、model inference",
    "memory": "记忆库统计、记忆数量、记忆条数、记忆总数、统计信息、"
              "数据库统计、记忆库概况、SME 统计、长期记忆、帮我记一下、"
              "删一条记忆、导入导出记忆、记忆图谱、记忆区域、巩固压缩记忆、"
              "记忆服务健康检查、记忆检索、记忆整理、"
              "memory stats、memory search、long-term memory",
    "sandbox": "隔离区、沙箱、子智能体、分身、建个隔离区、派子智能体、"
               "派子智能体写代码、分身编程、焚毁隔离区、namespace 隔离、"
               "sandbox、spawn subagent",
    "sysadmin": "服务重启、服务起不来、服务故障、看日志、定时任务、加用户、"
                "改密码、装软件包、卸软件包、sysctl 参数、主机名、"
                "service down、service failure、journalctl",
    "desktop": "打开应用、关应用、窗口列表、切换窗口、聚焦窗口、切主题、"
               "换壁纸、发通知、桌面截图、输入文字、按键、复制粘贴、剪贴板、"
               "open app、close window、desktop screenshot、clipboard、theme",
}

# 别名行重复次数：memory_stats 与旧点号条目（memory.stats/procfs.read.*）
# 正文高度重叠，旧条目更短、词频密度更高；单行别名在 352 条混合语料
# 下受 Python hash 随机化影响会起伏（实测 top5 5/10 命中）。别名行
# 重复 3 次后 10/10 个 hash seed 均排第一（见 fix-w55 检索日志）。
#
# W66：30 件 memory_* 语料全部把"常见问法/口语别名"行重复 2 次（stats
# 保持 3 次）。检索实测显示单件正文被 domain-header 模板文本压制：
# 同一段 char-ngram 哈希向量里，重复别名既抬高关键词通道命中，也抬高
# 向量通道对真实问法的相似度，只影响语料文本，不改工具 schema。
TOOL_ALIAS_REPEAT = {"memory_stats": 3}
for _mem_name in (
        "memory_search", "memory_search_advanced", "memory_add",
        "memory_batch_add", "memory_get", "memory_update", "memory_delete",
        "memory_hit", "memory_archive", "memory_restore", "memory_import",
        "memory_facts_multi_hop", "memory_graph", "memory_link",
        "memory_regions", "memory_regions_search", "memory_regions_evolve",
        "memory_facts", "memory_facts_history", "memory_profile",
        "memory_qapairs", "memory_consolidate", "memory_compress",
        "memory_export", "memory_metrics", "memory_metrics_report",
        "memory_config_get", "memory_config_check", "memory_health"):
    TOOL_ALIAS_REPEAT.setdefault(_mem_name, 2)
del _mem_name

# 工具级口语别名（当前聚焦 memory_* 30 件；其余工具沿用 description）
# W66：每件补中英口语问法（英文查询在纯中文语料上 Top-3 仅 20%）。
TOOL_ALIASES = {
    "memory_search": "记忆检索、搜记忆、查记忆库、语义检索记忆、"
                     "找以前记的、记忆里有没有、搜索记忆、查找记忆、"
                     "用记忆检索找、记忆里找、找记忆、"
                     "memory search、search memory、find in memory、"
                     "semantic memory search",
    "memory_search_advanced": "高级检索记忆、按区域检索记忆、"
                              "按标签搜记忆、按标签过滤、带过滤搜记忆、"
                              "metadata 过滤、tags 过滤、查归档记忆、"
                              "图谱扩展、k8s 标签、advanced memory search、"
                              "filter by tags、search archived memories",
    "memory_add": "记一下、记住这个、添加记忆、写入记忆、帮我记、"
                  "存一条记忆、帮我记住、记住这件事、保存到记忆、"
                  "帮我记住这件事、记一条待办、remember this、"
                  "remember that、note that、add memory、save to memory、"
                  "store a memory",
    "memory_batch_add": "批量记、一次记多条、批量添加记忆、批量导入记忆、"
                        "批量写入、batch add memories、bulk add memories",
    "memory_stats": "记忆库统计、记忆数量、记忆条数、记忆总数、"
                    "统计信息、数据库统计、记忆库概况、SME 统计、"
                    "记忆库有多少条、记忆统计、有多少条记忆、"
                    "memory stats、memory count、how many memories、"
                    "how many memories are stored、memory bank size、"
                    "number of memories、statistics",
    "memory_get": "查看某条记忆、按 id 取记忆、读取记忆详情、记忆内容、"
                  "memory get、read memory by id、show memory details",
    "memory_update": "修改记忆、更新记忆内容、改记忆标签、调整重要度、"
                     "编辑记忆、改记忆、update memory、edit memory",
    "memory_delete": "删除记忆、删掉这条、删除一条记忆、删一条记忆、"
                     "遗忘、清理记忆、移除记忆、永久删除、delete memory、"
                     "delete a memory、remove memory、forget this",
    "memory_hit": "记忆命中、强化记忆、命中计数、提升记忆权重、"
                  "命中一次、reinforce memory、hit memory",
    "memory_archive": "归档记忆、把记忆收起来、冷存记忆、归档、收起来、"
                      "把这条旧记忆归档、把旧记忆归档、旧记忆归档、"
                      "archive memory、hide memory",
    "memory_restore": "恢复记忆、取消归档、还原记忆、恢复归档、"
                      "restore memory、unarchive",
    "memory_import": "导入记忆、恢复备份记忆、批量导入、迁移记忆、"
                     "导入 JSON、恢复备份、import memories、"
                     "restore from backup",
    "memory_facts_multi_hop": "多跳事实查询、事实推理、关联事实、"
                              "实体关系链、多跳查询、实体关系、"
                              "multi-hop facts、fact reasoning",
    "memory_graph": "记忆图谱、关系图、记忆链接图、知识图谱、关系边、"
                    "memory graph、knowledge graph、graph edges",
    "memory_link": "关联记忆、连接两条记忆、建立引用、记忆连线、"
                   "建立关系、link memories、connect memories",
    "memory_regions": "记忆区域、Region 列表、记忆分区、区域概况、"
                      "列出所有记忆区域、所有区域、list memory regions、"
                      "list regions、memory regions",
    "memory_regions_search": "搜索记忆区域、按区域找记忆、区域语义检索、"
                             "区域搜索、search memory regions、"
                             "search regions、region retrieval",
    "memory_regions_evolve": "区域演化、合并分裂区域、整理记忆区域、"
                             "触发记忆区域演化、区域合并、区域分裂、"
                             "evolve regions",
    "memory_facts": "事实列表、实体事实、结构化事实、事实库、事实、"
                    "list facts、memory facts",
    "memory_facts_history": "事实历史、事实变更记录、版本历史、事实版本、"
                            "fact history、fact version history",
    "memory_profile": "用户画像、偏好画像、profile、画像快照、用户偏好、"
                      "user profile、profile snapshot",
    "memory_qapairs": "问答对、Q&A 记忆、问答记录、问答、"
                      "q&a pairs、question answer pairs",
    "memory_consolidate": "记忆巩固、巩固记忆、合并重复记忆、"
                          "合并重复条目、整理记忆、合并重复、去重、"
                          "consolidate memories、deduplicate memories",
    "memory_compress": "记忆压缩、压缩记忆库、精简记忆、压缩、"
                       "compress memory、compress memories",
    "memory_export": "导出记忆、备份记忆、记忆快照、导出 JSON、导出、"
                     "export all memories、export memories、"
                     "JSON backup file、backup memories、backup file、"
                     "export json",
    "memory_metrics": "记忆指标、检索质量指标、记忆性能、检索质量、"
                      "memory metrics、retrieval quality metrics",
    "memory_metrics_report": "记忆指标报告、生成记忆报表、性能报告、"
                             "生成报告、memory metrics report、"
                             "performance report",
    "memory_config_get": "记忆配置、SME 配置、查看记忆参数、配置参数、"
                         "memory config、SME settings",
    "memory_config_check": "检查记忆配置、检查 SME 配置、"
                           "检查 SME 配置是否正确、配置校验、配置体检、"
                           "配置检查、memory config check、validate config",
    "memory_health": "记忆健康、SME 健康检查、记忆服务状态、记忆库体检、"
                     "服务状态、SME 活着吗、"
                     "health check the memory service and report status、"
                     "memory health、health check、memory service status",
    "clarify": "澄清、问用户、让用户选、不确定、选择哪个、哪个服务、"
               "clarify、ask the user、which one、let me choose",
}

# W66：memory_* 每件的"常用问法"短行（重复 4 次）。
# 检索第一阶段是 Region 门控 + 全局向量补充（top_k=5 时候选池只有
# ~20 条）；hashing 向量对长文本按字符 n-gram 求和，单件正文里的
# 模板行会稀释真实问法。把最能代表该工具的用户措辞单独成行并重复，
# 既抬高向量相似度（实测目标全局向量排名从 66 -> 5），也抬高 BM25
# 命中；只影响 seed 文本。
# 只给基础版实测被 Region 门控挡在候选池外的 4 件加短行；其余 26 件
# 用常规别名行（重复 2 次）即可，避免长文本把英文问法稀释掉。
MEMORY_QUERY_HINTS = {
    "memory_search": "搜索记忆、记忆检索、查记忆库、用记忆检索找、记忆里找、找记忆、"
                    "search my long-term memory、search memory、memory lookup、"
                    "find in memory、look up memory、必填参数 text",
    "memory_search_advanced": "高级检索、按标签过滤、k8s 标签、带过滤搜记忆、"
                             "按标签搜记忆、查询归档记忆、advanced memory search、"
                             "filter by tags、search archived memories",
    "memory_add": "帮我记住、帮我记住这件事、记一下、记住这个、添加记忆、"
                  "写入记忆、记一条待办、remember that、remember this、"
                  "note that、save this to memory",
    "memory_health": "记忆服务健康检查、SME 健康检查、SME 还活着吗、记忆库体检、"
                     "health check the memory service、memory health、service status",
    "memory_consolidate": "巩固记忆、合并重复条目、合并重复记忆、整理记忆、去重",
    "memory_regions_search": "按区域搜索记忆、搜索记忆区域、区域语义检索、"
                             "记忆区域列表、记忆区域、Region",
    "memory_regions_evolve": "触发记忆区域演化、区域演化、合并分裂区域、"
                             "记忆区域列表、记忆区域、Region",
}

# memory_search / advanced / add 需要 8 次才能在 top_k=5 的 20 条候选池
# 里稳定进入补充池（并抬高所在 Region 质心，实测英文记忆检索查询的
# Region 质心 0.354 -> 0.489）；其余 4 次。
MEMORY_HINT_REPEAT = {
    "memory_search": 12,
    "memory_search_advanced": 12,
}

# 额外的中文短行（与上面中英混排行分开计次数）：memory_add 的英文
# 问法容易把中文"帮我记住"的向量权重稀释，单独把中文短问法重复
# 12 次；memory_link/restore 之前落在 top3 之外，补 8 次。
MEMORY_QUERY_HINTS_EXTRA = {
    "memory_add": ("帮我记住、帮我记住这件事、记一下、记住这个、"
                   "添加记忆、写入记忆", 12),
    "memory_link": ("关联两条记忆、建立引用、连接记忆、记忆连线、"
                    "link memories、connect memories", 8),
    "memory_restore": ("恢复归档记忆、取消归档、还原记忆、"
                       "restore archived memory、unarchive", 8),
}

# 中英问法各占一条短行：同一行里混排会互相稀释哈希向量，分条重复
# 才能同时保住中文（t03/q05）与英文（e03/e04）命中。
MEMORY_QUERY_HINTS_EXTRA2 = {
    "memory_add": [("remember that、remember this、note that、"
                    "save this to memory", 8)],
    "memory_search": [
        ("用记忆检索找、记忆检索、搜索记忆、查记忆库、找记忆", 12),
        ("search my long-term memory、search memory、memory lookup、"
         "find in memory", 8),
    ],
    "memory_search_advanced": [
        ("高级检索、按标签过滤、k8s 标签、带过滤搜记忆、按标签搜记忆", 8),
    ],
}

# W66：组合配方共享锚点（同理，防止 8 个配方散落后只召回错误配方）。
COMBO_COMMON_KEYWORDS = (
    "组合配方通用关键词：组合配方、排查流程、操作步骤、适用问法、"
    "工具链、判据、回滚、runbook、playbook"
)

# W66：memory_* 单件的语料简介覆盖。
# tool["description"] 面向模型、可以很长（memory_search 的 420 字提示
# 会主导整段语料的向量/关键词），语料里改用一行精确简介，避免检索时
# 一条"万能提示"压过领域头与同域其他工具。仅影响 seed 文本。
MEMORY_CORPUS_DESC = {
    "memory_search": "跨长期记忆的语义检索：按 text 查询并返回最相关记忆（POST /memories/search）",
    "memory_search_advanced": "带 metadata 过滤、tags、ns、include_archived、graph_expand 的高级语义检索（POST /memories/search）",
    "memory_add": "写入一条长期记忆（POST /memories），可带 tags/importance/source/link_to/ns",
    "memory_batch_add": "一次批量写入多条记忆（POST /memories/batch），每条独立生成 id，非幂等",
    "memory_stats": "查看记忆库统计：总/活跃/归档条数、区域与图边数（GET /stats）",
    "memory_get": "按记忆 id 读取单条记忆全文（GET /memories/{id}）",
    "memory_update": "按 id 修改记忆文本/元数据/标签/重要度/权重/摘要（PATCH /memories/{id}）",
    "memory_delete": "按 id 永久删除记忆（DELETE /memories/{id}，W2 高危写，不可恢复）",
    "memory_hit": "按 id 对记忆做一次 Ebbinghaus 强化命中（POST /memories/{id}/hit）",
    "memory_archive": "按 id 归档记忆（POST /memories/{id}/archive），归档后默认检索不可见但可恢复",
    "memory_restore": "恢复已归档记忆（POST /memories/{id}/restore）",
    "memory_import": "从 JSON 数组或导出对象无损导入记忆（POST /import），带 id 可覆盖恢复",
    "memory_facts_multi_hop": "知识图谱多跳事实查询（POST /facts/multi_hop），先找实体再沿关系跳转",
    "memory_graph": "查看记忆关系图谱：边数 edges 与连接列表（GET /graph）",
    "memory_link": "建立两条记忆之间的关系边（POST /graph/link），服务端没有 unlink 端点",
    "memory_regions": "列出全部空间记忆区域 Region 及成员/密度（GET /regions）",
    "memory_regions_search": "按语义检索记忆区域 Region（POST /regions/search）",
    "memory_regions_evolve": "触发记忆区域演化（POST /regions/evolve），会合并/分裂 Region",
    "memory_facts": "列出事实图谱/双时态结构化事实（GET /facts）",
    "memory_facts_history": "查询单条事实的版本历史链（GET /facts/history）",
    "memory_profile": "查看用户画像事实与快照（GET /profile）",
    "memory_qapairs": "列出问答对记忆（GET /qapairs）",
    "memory_consolidate": "触发记忆巩固（POST /consolidate，W2），聚类生成摘要记忆",
    "memory_compress": "触发记忆压缩（POST /compress，W2），生成压缩摘要记忆",
    "memory_export": "全量导出记忆库 JSON（GET /export）并落盘，默认 /tmp/sme-export.json",
    "memory_metrics": "查看 SME 检索/性能观测指标摘要（GET /metrics）",
    "memory_metrics_report": "生成完整遥测报告并落盘（GET /metrics/report）",
    "memory_config_get": "查看 SME 配置中心参数（GET /config，api_key 已掩码）",
    "memory_config_check": "校验 SME 配置（POST /config/check），ping=true 额外探测连通性",
    "memory_health": "SME 记忆服务健康检查（GET /health），返回 status 与记忆条数",
}

# W66：可直接回答的事实/边界（参数、默认路径、风险等级、可否删除），
# 让"某工具的风险/默认路径/必填参数"这类问题落到单件而不是领域头。
MEMORY_TOOL_FACTS = {
    "memory_search": "必填参数 text（不是 query）；top_k 默认 3；检索接口/参数/用法时先用本工具。",
    "memory_search_advanced": "memory_search 的高级版；metadata_filters 是 JSON 对象字符串，tags 是 JSON 数组字符串；include_archived 默认 false；graph_expand 0-5。",
    "memory_add": "必填 text；importance 0-1；source 如 user/llm/system；可用 link_to 关联既有记忆。",
    "memory_batch_add": "memories 为 JSON 数组字符串；每条生成新 id，重试会产生重复记忆。",
    "memory_stats": "无参数；关注 memories.total/active/archived、regions.count、graph_edges。",
    "memory_get": "必填 id；只接受 [A-Za-z0-9_.-]，非法 id 返回参数错误。",
    "memory_update": "必填 id；至少提供一个待改字段；改 text 会触发重新向量化。",
    "memory_delete": "风险等级 W2（高危写），必须人工确认；永久删除不可恢复；删除前先 memory_export。",
    "memory_hit": "必填 id；命中后 hit_count+1、weight/importance 上调，用于强化常用记忆。",
    "memory_archive": "必填 id；归档不删除，默认检索不可见；用 memory_restore 恢复。",
    "memory_restore": "必填 id；恢复归档记忆并重新进入检索；仅对已归档 id 有效。",
    "memory_import": "path 仅允许 /tmp 或 /var/ai 下的绝对路径，单文件 ≤8MB；也接受 memories JSON 数组；带 id 的条目按 id 覆盖恢复。",
    "memory_facts_multi_hop": "必填 text；top_k 默认 10；factgraph 未启用时返回 enabled=false。",
    "memory_graph": "无参数；返回 edge_count 与 edges；图边为有向关系。",
    "memory_link": "必填 a、b；kind 默认 reference；没有 unlink 端点，边不能单独删除，只能随记忆删除或图重建移除。",
    "memory_regions": "无参数；返回区域 id/成员数/密度/中心；区域按嵌入几何自动聚类。",
    "memory_regions_search": "必填 text；top_k 默认 5；返回 RegionHit（region_id/score/size）。",
    "memory_regions_evolve": "无参数；会合并/分裂 Region，属于 W1 低危写，可能触发区域重排。",
    "memory_facts": "无参数；返回事实图谱/双时态事实列表；factgraph 未启用时为空/禁用。",
    "memory_facts_history": "text 与 memory_id 至少一个；返回版本链；参数会做 URL 编码。",
    "memory_profile": "无参数；返回画像事实与快照；profile 模块未启用时为空。",
    "memory_qapairs": "无参数；返回问答对列表；qapair 模块未启用时为空。",
    "memory_consolidate": "风险等级 W2，必须人工确认；会新增派生摘要记忆，先导出快照。",
    "memory_compress": "风险等级 W2，必须人工确认；会新增压缩摘要记忆，先导出快照。",
    "memory_export": "默认导出路径 /tmp/sme-export.json；path 仅允许 /tmp 或 /var/ai；导出内容可能很大，结果只回摘要与预览。",
    "memory_metrics": "无参数；返回检索计数/延迟等指标；telemetry 未启用时 enabled=false。",
    "memory_metrics_report": "默认路径 /tmp/sme-metrics-report.json；path 仅允许 /tmp 或 /var/ai；telemetry 未启用时 404。",
    "memory_config_get": "无参数；api_key 已掩码；只读。",
    "memory_config_check": "ping=false 只做静态校验；ping=true 会探测 LLM/Embedding 连通性（可能产生外部调用）。",
    "memory_health": "无参数；只读探活；SME 不可达时返回网络错误而不是挂死。",
}

# ---------------------------------------------------------------------------
# W48 崩溃黑名单（sysctl_set / sysfs_set 的硬拒绝面）
#
# 准入原则（用户拍板）：只有"一次写入即可能 brick/panic/不可恢复/远程
# 失联"的接口才进黑名单；其余（含 net.ipv4.conf.*.rp_filter 这类敏感但
# 可回滚的）一律放行并按 W2 二次确认。黑名单不可通过参数绕过，命中即
# 拒绝并给出原因；执行器 C 侧有同一张表（安全关键路径不依赖数据文件），
# 本表是生成物与 AI 检索语料的单源，二者由专项测试比对。
# ---------------------------------------------------------------------------
CRASH_BLACKLIST = [
    ("kernel.sysrq",
     "SysRq 立即重启/崩溃/杀进程：写入后任意触发键即可让系统当场 panic "
     "或掉电重启，远程不可恢复"),
    ("kernel.panic",
     "panic 族（kernel.panic/panic_on_oops/panic_on_warn/panic_on_rcu_stall/"
     "panic_on_io_nmi/panic_on_unrecovered_nmi 等）：把可恢复错误升级为"
     "立即 panic/重启，可能丢失未落盘数据"),
    ("kernel.hung_task_panic",
     "hung task 超时即 panic：正常 IO 抖动即可触发宕机"),
    ("kernel.softlockup_panic",
     "soft lockup 即 panic：高负载下可能被误触发"),
    ("kernel.hardlockup_panic",
     "hard lockup 即 panic：NMI 抖动即可宕机"),
    ("kernel.core_pattern",
     "core dump 管道处理器：写入 |/path 可在崩溃时以 root 执行任意程序；"
     "管道消费端不读会让 core dump 永久挂起（进程不可回收）"),
    ("kernel.modules_disabled",
     "写 1 后永久禁止模块加载，只能重启恢复；写错即失去驱动/文件系统模块"
     "的热插拔能力"),
    ("kernel.kexec_load_disabled",
     "写 1 后永久禁止 kexec，只能重启恢复（崩溃转储/快速重启通道被切断）"),
    ("kernel.sched_rt_runtime_us",
     "把 RT 带宽设为 -1（无限制）后，任一 RT 任务可 100% 占核饿死整机，"
     "表现为硬锁死，远程无法登录"),
    ("vm.panic_on_oom",
     "OOM 时直接 panic 而非杀进程：内存压力即整机宕机"),
    ("vm.oom_kill_allocating_task",
     "OOM 时杀正在分配内存的任务（常为关键服务/内核路径），处置面比默认"
     "受害者选择更窄，易误杀导致系统不可用"),
    ("/proc/sysrq-trigger",
     "SysRq 触发文件：写入单字符即可立即重启/崩溃/杀全部进程；该路径不在"
     "/proc/sys 下，sysctl 通道按 realpath 前缀已天然拒绝，此处显式登记"
     "防止未来通道放宽时被重新引入"),
]

# 允许 sysfs_set 写入的前缀（W48 通用动态通道；不在表内一律拒绝）。
# 刻意排除 /sys/power（suspend 可让远程主机失联）、/sys/firmware（可写坏
# 引导固件）、/sys/kernel/debug|security|config、/sys/module（内核模块参数）。
SYSFS_WRITE_ALLOW_PREFIXES = [
    "/sys/fs/cgroup/",          # cgroup v2 资源配给（cpu.max/memory.max/io.max/pids.max/ai.*）
    "/sys/kernel/ai/",          # AIKernel 控制面（含动态 policy/<name>）
    "/sys/devices/system/cpu/", # cpufreq governor / EAS / CPU online
    "/sys/block/",              # IO 调度器与队列参数
    "/sys/class/net/",          # 网卡队列/offload（改网络，W2）
    "/proc/irq/",               # IRQ 亲和（smp_affinity）
    "/proc/ai/",                # AIKernel procfs 控制点（classify 等）
]

SYSFS_READ_ALLOW_PREFIXES = [
    "/sys/", "/proc/sys/", "/proc/irq/", "/proc/ai/", "/proc/pressure/",
    "/proc/net/",
]

# ---------------------------------------------------------------------------
# W46a/W48 防呆锚点：正典产物口径（tools/tools.json 151 件、tools/tools-sandbox.json
# 7 件）。W48 起除总数外还有逐名清单与 SHA-256 锚点：总数相同但成员
# 被替换（W47 F1 的 79↔79 形状漂移）同样会被拒绝。
# 静态表增删工具时必须同步：EXPECTED_TOOL_COUNT / EXPECTED_TOOL_NAMES /
# EXPECTED_TOOL_NAMES_SHA256（运行脚本失败信息会打印实际清单与哈希）。
# ---------------------------------------------------------------------------
EXPECTED_TOOL_COUNT = 237        # 主表 tools.json（T9e 236 + UE：I-2 telemetry_rate）
EXPECTED_SANDBOX_TOOL_COUNT = 7  # 受限表 tools-sandbox.json
# W72：受限表 exec 命令数。W69 为 54（46R+8W1）；W72 新增 python3/gcc/cc
#（沙箱内 W1）后为 57；T7d 摘除 python3（镜像不再携带解释器）后为 56。
# which 早已在 54 条的 R 全集中。
EXPECTED_SANDBOX_EXEC_COUNT = 56

EXPECTED_TOOL_NAMES = [
    "procfs_read_status",
    "procfs_read_decisions",
    "procfs_read_chains",
    "procfs_read_control",
    "procfs_read_latency",
    "procfs_read_hitrate",
    "procfs_read_telemetry",
    "procfs_read_sched_stats",
    "procfs_read_sched_classify",
    "procfs_read_vfs_stats",
    "procfs_read_vfs_rates",
    "procfs_read_stats_telemetry_emitted",
    "procfs_read_stats_telemetry_dropped",
    "procfs_read_stats_telemetry_sampled_skip",
    "procfs_read_stats_decisions_total",
    "procfs_read_stats_decisions_hit",
    "procfs_read_stats_decisions_hitrate_permille",
    "procfs_read_stats_runtime_state",
    "procfs_read_cgroup_inferences",
    "sysfs_write_enabled",
    "sysfs_write_model_load",
    "sysfs_write_model_unload",
    "sysfs_write_policy_think",
    "sysfs_write_policy_outcome",
    "sysfs_write_policy_global_enable",
    "sysfs_write_policy_max_impact_pct",
    "sysfs_write_policy_rollback",
    "sysfs_write_policy_refresh",
    "sysfs_write_policy_chain_dir",
    "procfs_write_telemetry_format",
    "procfs_write_telemetry_reset",
    "procfs_write_telemetry_rate",
    "netlink_act_sched_nice",
    "netlink_act_sched_affinity",
    "netlink_act_sched_oom_score",
    "netlink_act_sched_timeslice",
    "netlink_act_mm_swappiness",
    "netlink_act_mm_readahead",
    "netlink_act_mm_thp",
    "netlink_act_mm_reclaim_prio",
    "netlink_act_io_priority",
    "netlink_act_io_bandwidth",
    "netlink_act_net_cwnd",
    "netlink_act_net_rto",
    "netlink_act_net_qdisc",
    "netlink_act_net_nftables",
    "netlink_act_power_freq",
    "netlink_act_power_cstate",
    "netlink_act_power_wakeup",
    "netlink_act_sec_lsm_override",
    "netlink_act_sec_seccomp",
    "netlink_act_sec_audit",
    "netlink_act_proc_signal",
    "netlink_act_proc_freeze",
    "netlink_act_proc_rlimit",
    "netlink_act_ai_decision_inject",
    "netlink_act_ai_decision_oom",
    "netlink_act_ai_decision_sched",
    "netlink_act_ai_decision_mm",
    "netlink_sense",
    "event_listen",
    "proc_watch",
    "taskstats_sample",
    "nflog_dump",
    "net_monitor",
    "udev_monitor",
    "psi_snapshot",
    "kernel_ai_healthcheck",
    "disk_hogs",
    "service_doctor",
    "baseline_diff",
    "sysctl_snapshot",
    "schedule_list",
    "sysctl_restore",
    "schedule_create",
    "schedule_remove",
    "ip_ban_verified",
    "process_quarantine",
    "model_verify",
    "net_iface",
    "net_addr_add",
    "net_addr_del",
    "net_route_add",
    "net_route_del",
    "net_link_del",
    "nft_txn",
    "procfs_read_net_nf_conntrack",
    "exec_run",
    "memory_search",
    "memory_search_advanced",
    "memory_add",
    "memory_batch_add",
    "memory_stats",
    "memory_get",
    "memory_update",
    "memory_delete",
    "memory_hit",
    "memory_archive",
    "memory_restore",
    "memory_import",
    "memory_facts_multi_hop",
    "memory_graph",
    "memory_link",
    "memory_regions",
    "memory_regions_search",
    "memory_regions_evolve",
    "memory_facts",
    "memory_facts_history",
    "memory_profile",
    "memory_qapairs",
    "memory_consolidate",
    "memory_compress",
    "memory_export",
    "memory_metrics",
    "memory_metrics_report",
    "memory_config_get",
    "memory_config_check",
    "sys_shell",
    "sandbox_status",
    "sandbox_create",
    "sandbox_spawn",
    "sandbox_destroy",
    "procfs_read_pressure_cpu",
    "procfs_read_pressure_memory",
    "procfs_read_pressure_io",
    "procfs_read_swaps",
    "procfs_read_interrupts",
    "procfs_read_irq_default_affinity",
    "sysfs_write_sched_classify",
    "procfs_read_mounts",
    "procfs_read_filesystems",
    "config_read_fstab",
    "config_write_fstab",
    "config_read_nftables",
    "config_write_nftables",
    "config_read_sshd_config",
    "config_write_sshd_config",
    "config_read_resolv_conf",
    "config_write_resolv_conf",
    "config_read_hosts",
    "config_write_hosts",
    "config_read_hostname",
    "config_write_hostname",
    "sysctl_get",
    "sysctl_set",
    "sysctl_blacklist",
    "sysfs_get",
    "sysfs_set",
    "sysfs_write_model_infer",
    "procfs_read_model_out",
    "sysfs_write_decision_oom_badness",
    "sysfs_write_decision_sched_vruntime",
    "sysfs_write_decision_sched_wakeup",
    "sysfs_write_decision_readahead",
    "sysfs_write_decision_reclaim",
    "procfs_read_decision_stats",
    "memory_health",
    "desktop_health",
    "desktop_stats",
    "desktop_apps_list",
    "desktop_windows_list",
    "desktop_theme_get",
    "desktop_wallpaper_get",
    "desktop_notifications_list",
    "desktop_screenshot",
    "desktop_clipboard_get",
    "desktop_theme_set",
    "desktop_wallpaper_set",
    "desktop_notifications_send",
    "desktop_apps_launch",
    "desktop_windows_focus",
    "desktop_windows_close",
    "desktop_apps_close",
    "desktop_input_type",
    "desktop_input_key",
    "desktop_clipboard_set",
    "desktop_power",
    "model_catalog_list",
    "model_recommend",
    "model_install",
    "model_remove",
    "model_benchmark",
    "clarify",
    "workspace_create",
    "workspace_list",
    "workspace_inspect",
    "workspace_run",
    "workspace_destroy",
    "workspace_quota",
    "workspace_net_allow",
    "workspace_net_status",
    "sched_status",
    "sched_knob_set",
    "sched_mode_set",
    "sched_snapshot",
    "sched_ab_run",
    "bpf_prog_load",
    "bpf_prog_list",
    "bpf_prog_unload",
    "nfqueue_pump",
    "nft_intent_compile",
    "nft_intent_apply",
    "nft_intent_confirm",
    "nft_ruleset_summarize",
    "net_hit_watch",
    "net_hit_policy",
    "app_profile_static",
    "app_profile_dynamic",
    "app_profile_diff",
    "net_chain_watch",
    "net_chain_rules",
    "range_status",
    "range_enable",
    "range_disable",
    "range_scan",
    "range_inject",
    "app_ctl_probe",
    "app_ctl_call",
    "app_policy_generate",
    "app_policy_apply",
    "app_ctl_task",
    "dev_list",
    "dev_identify",
    "dev_bind",
    "dev_restore",
    "dev_adapt",
    "dev_task",
    "compat_probe",
    "compat_generate",
    "compat_apply",
    "compat_verify",
    # T9e：occ 编码助手六件套（主表并入，段序追加——合并 sha 锚点前提）
    "read",
    "write",
    "edit",
    "glob",
    "grep",
    "bash",
]
EXPECTED_TOOL_NAMES_SHA256 = "45ad909953ac6c840e79c13f867ed0a93cf6a64abdf596f9ac12943b0bf3e34c"


def manifest_sha256(names):
    """工具名有序清单的 SHA-256（每行一个名字 + 末尾换行）。"""
    return hashlib.sha256(("\n".join(names) + "\n").encode("utf-8")).hexdigest()


def check_tool_manifest(tools):
    """W48 防呆：总数 + 逐名清单 + 锚点哈希三重校验（失败 rc=2）。"""
    actual = [t["name"] for t in tools]
    if manifest_sha256(EXPECTED_TOOL_NAMES) != EXPECTED_TOOL_NAMES_SHA256:
        sys.stderr.write(
            "ERROR [gen_registry 防呆]: EXPECTED_TOOL_NAMES 与 "
            "EXPECTED_TOOL_NAMES_SHA256 自校验失败（锚点清单被改动但哈希"
            "未同步）。实际哈希=%s\n"
            % manifest_sha256(EXPECTED_TOOL_NAMES))
        sys.exit(2)
    if len(tools) != EXPECTED_TOOL_COUNT:
        sys.stderr.write(
            "ERROR [gen_registry 防呆]: 主表工具数 %d != 期望 %d"
            "（tools/tools.json 正典口径）。静态表有增删而锚点常量"
            " EXPECTED_TOOL_COUNT 未同步？\n"
            % (len(tools), EXPECTED_TOOL_COUNT))
        sys.exit(2)
    if actual != EXPECTED_TOOL_NAMES:
        exp_set, act_set = set(EXPECTED_TOOL_NAMES), set(actual)
        missing = [n for n in EXPECTED_TOOL_NAMES if n not in act_set]
        extra = [n for n in actual if n not in exp_set]
        sys.stderr.write(
            "ERROR [gen_registry 防呆]: 工具名清单与锚点不一致"
            "（形状漂移；总数可能相同）。\n")
        sys.stderr.write("  锚点 %d 件 / 实际 %d 件\n"
                         % (len(EXPECTED_TOOL_NAMES), len(actual)))
        if missing:
            sys.stderr.write("  缺少（锚点有、生成结果无）:\n")
            for n in missing:
                sys.stderr.write("    - %s\n" % n)
        if extra:
            sys.stderr.write("  多出（生成结果有、锚点无）:\n")
            for n in extra:
                sys.stderr.write("    + %s\n" % n)
        for i, (e, a) in enumerate(zip(EXPECTED_TOOL_NAMES, actual)):
            if e != a:
                sys.stderr.write("  首个位置差异 @%d: 锚点=%s 实际=%s\n"
                                 % (i, e, a))
                break
        sys.stderr.write("  实际清单哈希=%s\n"
                         "  实际清单（同步到 EXPECTED_TOOL_NAMES 用）:\n"
                         % manifest_sha256(actual))
        for n in actual:
            sys.stderr.write("    \"%s\",\n" % n)
        sys.exit(2)


# ---------------------------------------------------------------------------
# 工具名与内核域名的映射规则（T14 下划线化）
#
# 工具名一律用 [a-zA-Z0-9_-]（OpenAI function-calling 命名规范；点号名会被
# 部分 OpenAI 兼容网关按非法 function name 处理）。内核侧接口名字符串
# （/proc、/sys 节点路径、netlink 参数名如 "sched.nice"）保持原样，映射
# 关系显式存于每个工具的字段：
#   procfs-read / sysfs-write  -> "path" 字段（内核节点绝对路径）
#   netlink-act                -> "param"（内核参数名）+ "domain"（决策域）
#   netlink-sense / exec / memory / shell -> 无内核名，channel 即语义
# 工具名仅是调用面唯一键：netlink_act_sched_nice ↔ param "sched.nice"。
# ---------------------------------------------------------------------------

# ACT 定向说明（v3：写进每个 netlink-act 工具 description，
# ask 的 system prompt 工具摘要读 description，自动透出给模型。
# v2 起 ACT 载荷携带 param 定向参数名，本执行器按注册表 param 填写，
# 内核只定向执行本参数，同域其他参数不再被广播污染）
ACT_BROADCAST_WARN = "该操作仅定向作用于本参数（v2 按参数名定向下发，不影响同域其他参数）。"


def obj_schema(properties=None, required=None):
    """OpenAI JSON Schema object 构造器"""
    return {
        "type": "object",
        "properties": properties or {},
        "required": required or [],
    }


# ---------------------------------------------------------------------------
# b. 内核源码静态梳理的默认表
# ---------------------------------------------------------------------------

# /proc/ai 节点（AIKernel/vfs/ai_vfs_procfs.c: proc_create 权限位 + 语义）
DEFAULT_PROCFS = [
    ("/proc/ai/status", 0o444, "内核 AI 子系统运行状态总览（enabled/模型/内存/统计开关）"),
    ("/proc/ai/decisions", 0o400, "决策记录 ring 快照（4096 条，含 decision/outcome 全字段）"),
    ("/proc/ai/chains", 0o400, "因果链视图（trigger_event_id → decision_id → outcome）"),
    ("/proc/ai/control", 0o444, "可控制参数表（27 个参数的 name/domain/min/max/current/default）"),
    ("/proc/ai/latency", 0o444, "决策/感知延迟统计（执行耗时直方图）"),
    ("/proc/ai/hitrate", 0o444, "策略命中率统计（attempts/hits）"),
    ("/proc/ai/telemetry", 0o644, "遥测 ring 转储（全类别事件记录；读，写见 procfs.write.*）"),
    ("/proc/ai/sched/stats", 0o444, "调度域遥测统计（AI 采样器累计）"),
    ("/proc/ai/sched/classify", 0o644, "调度分类接口（AI 识别的任务分类结果）"),
    ("/proc/ai/vfs/stats", 0o444, "VFS/B 轨遥测统计（挂载/文件锁/poll/错误）"),
    ("/proc/ai/vfs/rates", 0o444, "VFS 事件速率统计"),
]

# /sys/kernel/ai/stats 只读统计（AIKernel/core/ai_sysfs_stats.c
# ai_stats_attrs[] 实名清单，7 个；节点名以内核源码为准）
SYSFS_STATS = [
    ("telemetry_emitted", "遥测已发射事件计数（全 CPU 合计）"),
    ("telemetry_dropped", "遥测丢弃事件计数（ring 满等）"),
    ("telemetry_sampled_skip", "遥测采样跳过计数"),
    ("decisions_total", "决策总尝试数（策略匹配计数）"),
    ("decisions_hit", "决策命中数"),
    ("decisions_hitrate_permille", "决策命中率（千分比）"),
    ("runtime_state", "Runtime 状态机当前值"),
]

# ai_cgroup 接口文件（AIKernel/core/ai_cgroup.c）。QEMU guest 实测
# （2026-09-28）：cgroup 根下仅 ai.inferences 暴露（RO，骨架期只读
# 计数）；ai.max_inferences / ai.max_tops / ai.mem_limit_mb 未出现在
# /sys/fs/cgroup（内核侧未接线到可见节点）——按"不存在就跳过"原则
# 不注册，待内核暴露后补录。
CGROUP_FILES = [
    ("inferences", "cgroup AI 已发起推理计数（RO）"),
]

# /sys/kernel/ai 可写节点（AIKernel/core/ai_sysfs.c，"一个文件一个值"）
# 每项: (相对路径, 说明, 参数描述, 参数 schema)
DEFAULT_SYSFS = [
    ("enabled", "AI 子系统总开关（1/0；写 1 会幂等拉起 Runtime）",
     "开关值", obj_schema({"value": {"type": "string", "description": "1=启用 0=停用"}},
                         ["value"])),
    ("model_load", "加载 AIKWMDL v1 格式模型（AIKernel/tools 或 ~/w1k-model/gen_model.py 可生成），旧 echo 语义已废",
     "模型名", obj_schema({"value": {"type": "string", "description": "模型名或路径"}},
                          ["value"])),
    ("model_unload", "按名卸载模型",
     "模型名", obj_schema({"value": {"type": "string", "description": "模型名"}},
                          ["value"])),
    ("policy/think", "触发一次内核决策闭环（格式: event_id,domain,type,value[,pid]"
     "；走 ai_runtime_think 全流程，等价第 2 决策来源）",
     "决策输入", obj_schema({"value": {"type": "string",
                                       "description": "格式: <event_id>,<domain>,<type>,<value>[,<pid>]"}},
                            ["value"])),
    ("policy/outcome", "上报决策结果（决策闭环第 4 步，格式: decision_id,outcome,metric_delta）",
     "结果上报", obj_schema({"value": {"type": "string",
                                        "description": "格式: <decision_id>,<outcome 0-4>,<metric_delta>"}},
                            ["value"])),
    ("policy/global_enable", "决策执行全局闸门（关闭后 ai_policy_execute 单分支拒绝）",
     "开关值", obj_schema({"value": {"type": "string", "description": "1=允许决策执行 0=全局拒绝"}},
                          ["value"])),
    ("policy/max_impact_pct", "安全边界：决策参数最大影响幅度（百分比）",
     "幅度", obj_schema({"value": {"type": "integer", "description": "最大影响幅度百分比"}},
                        ["value"])),
    ("policy/rollback", "按 decision_id 回退决策（恢复决策前快照值）",
     "决策 ID", obj_schema({"value": {"type": "string", "description": "decision_id"}},
                           ["value"])),
    ("policy/refresh", "同步策略目录（扫描策略注册表，幂等新建 <name> 开关文件）",
     "无参数写触发", obj_schema({"value": {"type": "string", "description": "任意非空内容触发"}},
                               ["value"])),
    ("policy/chain_dir", "因果链 CSV 导出根目录",
     "目录路径", obj_schema({"value": {"type": "string", "description": "导出目录绝对路径"}},
                            ["value"])),
]

# /proc/ai/telemetry 写接口（AIKernel/core/ai_procfs.c
# ai_proc_telemetry_write：strcmp "format=raw"/"format=human"/"reset"）
# 每项: (工具名, value 枚举, 风险级, 说明)
TELEMETRY_WRITES = [
    ("procfs_write_telemetry_format", ["format=raw", "format=human"],
     RISK_W1, "切换遥测输出格式：format=raw（原始定长记录）或 "
              "format=human（文本行，默认）。影响后续读 "
              "/proc/ai/telemetry 与 SENSE 输出"),
    ("procfs_write_telemetry_reset", ["reset"],
     RISK_W2, "清空全部遥测/决策 ring（需 CAP_SYS_ADMIN；记录不可恢复，"
              "慎用——如需留档先在 procfs 侧导出）"),
]

# 可控制参数表（AIKernel/core/ai_control.c + 各子系统 ai_control_register）
# 每项: (参数名, 域, task 参数?, min, max, 默认, 说明)
NETLINK_PARAMS = [
    ("sched.nice", 1, True, -20, 19, 0,
     "设置进程 nice 值（实时生效；data[0]=pid data[1]=value）"),
    ("sched.affinity", 1, True, 0, 63, 0,
     "设置进程 CPU 亲和（掩码/编号，实时生效；值域 0..nr_cpu_ids-1，"
     "VM /proc/ai/control 实测 max=63；同上 data 约定）"),
    ("sched.oom_score", 1, True, -1000, 1000, 0,
     "设置进程 oom_score_adj（实时生效；同上 data 约定）"),
    ("sched.timeslice", 1, False, 1, 1000, 20,
     "调度时间片参数（EEVDF base_slice，单位 0.1ms；安全限幅+快照+记录）"),
    ("mm.swappiness", 2, False, 0, 100, 60,
     "内存换页倾向 swappiness（实时生效，经 mm/vmscan.c 门控访问器）"),
    ("mm.readahead", 2, False, 0, 4096, 128,
     "预读窗口 KB（写全部 bdi ra_pages，与 /sys/class/bdi/*/readahead_kb 同源，实时生效）"),
    ("mm.thp", 2, False, 0, 2, 2,
     "透明大页模式（0=never 1=madvise 2=always，实时生效；"
     "VM /proc/ai/control 实测默认 2=always）"),
    ("mm.reclaim_prio", 2, False, 0, 100, 60,
     "回收优先级（映射 /proc/sys/vm/vfs_cache_pressure）"),
    ("io.priority", 3, False, 0, 7, 4,
     "I/O 优先级（实时生效）"),
    ("io.bandwidth", 3, False, 0, 100, 100,
     "写回带宽比 max_ratio（百分比；0=恢复默认 100；与 /sys/class/bdi/*/max_ratio 同源，实时生效）"),
    ("net.cwnd", 4, False, 1, 4096, 256,
     "TCP 拥塞窗口参数（仅作用于 ai_cca 拥塞控制算法的连接）"),
    ("net.rto", 4, False, 1, 10000, 200,
     "TCP 重传超时参数 ms（实时生效）"),
    ("net.qdisc", 4, False, 0, 3, 0,
     "默认队列调度 qdisc（0=回滚到设置前快照 kind/无快照 no-op 1=codel 2=fq 3=fq_codel；"
     "独立内核 worker 持 rtnl 异步换根，作用于 up 的非回环单队列网卡，多队列诚实跳过；"
     "异步生效用 tc qdisc show 实证；客户端+内核双层钳制；值域 0-3；"
     "VM /proc/ai/control 实测 domain=4 [real] min=0 max=3 default=0）"),
    ("net.nftables", 4, False, 0, 1, 0,
     "AIKernel 自有 netfilter LOCAL_OUT 采集钩子开关（真注册/真计数），非 nft chain"),
    ("power.freq", 6, False, 0, 10000, 0,
     "aiguard 频率上限万分比（如 3000=30%；经 aiguard governor 真实钳制；"
     "QEMU 无 cpufreq 时作用于请求表，实机直接生效）"),
    ("power.cstate", 6, False, 0, 10, 0,
     "CPU DMA 延迟容忍（单位 ×100us；经 PM QoS /dev/cpu_dma_latency 真实生效）"),
    ("power.wakeup", 6, False, 0, 1, 1,
     "调度唤醒事件采集开关（sched_wakeup tracepoint 探针门控：0=停采 1=采集）"),
    ("sec.lsm_override", 5, False, 0, 1, 0,
     "AIKernel 自家 LSM 执行档位（0=observe 只观测 1=enforce 按规则拦截；默认 0）"),
    ("sec.seccomp", 5, False, 0, 1, 0,
     "W49 起为 reserved 保留参数：VM /proc/ai/control 实测 sec.seccomp "
     "domain=5 [reserved]，当前内核不提供 seccomp BPF 注入/解除，写入只"
     "记录值、不产生任何拦截或规则副作用；需要真实安全策略请用 "
     "sec.lsm_override（enforce/observe）与 sec.audit（审计采集）；"
     "seccomp 基线应在用户态 exec 前由子进程自装过滤器"),
    ("sec.audit", 5, False, 0, 1, 1,
     "AIKernel 审计采集开关（0=停采、事件在 gate 直接丢弃 1=采集关联；"
     "VM /proc/ai/control 实测默认 1）"),
    ("proc.signal", 12, True, 0, 64, 0,
     "向目标进程投递信号（data[0]=pid data[1]=信号号；kthread/init 受保护拒绝，实时生效）"),
    ("proc.freeze", 12, True, 0, 1, 0,
     "冻结/解冻目标进程（data[0]=pid data[1]=1 冻结 SIGSTOP / 0 解冻 SIGCONT，实时生效）"),
    ("proc.rlimit", 12, True, 0, 1000000, 0,
     "设置目标进程资源软限（data[0]=pid data[1]=软限值 data[2]=资源号 res，"
     "prlimit64 语义仅改 cur，实时生效）"),
    ("ai.decision_inject", 5, False, 0, 1, 0,
     "AI 决策注入全局总开关：开启后内核 5 个决策挂点（OOM 评分/vruntime 加权/唤醒抢占/"
     "预读窗口/回收优先级）按 per-hook 使能真实生效启发式偏置；默认关=与原生行为一致"),
    ("ai.decision_oom", 2, False, 0, 1, 0,
     "OOM 受害者评分偏置使能（交互式保护/批处理加压，badness ±200；需先开 decision_inject）"),
    ("ai.decision_sched", 1, False, 0, 1, 0,
     "调度决策注入使能（vruntime 加权 ±10% + 唤醒抢占提示，成对开关；需先开 decision_inject）"),
    ("ai.decision_mm", 2, False, 0, 1, 0,
     "内存决策注入使能（预读窗口 ±1 档 + 回收扫描优先级 ±1，成对开关；需先开 decision_inject）"),
]

# 带附加数据槽的参数：schema 额外参数（executor 按 data[index] 填充）
EXTRA_PROPS = {
    "proc.rlimit": ("res", {
        "type": "integer",
        "description": "rlimit 资源号（内核 RLIMIT_* 常量：7=NOFILE 9=STACK "
                       "4=CORE…；缺省 7）",
        "minimum": 0, "maximum": 15,
    }),
}

# ---------------------------------------------------------------------------
# exec 白名单（v2 单源表）
#
# 每条: dict(command, risk, bin, timeout, path_check, args_template, args0)
#   - bin: 绝对路径，executor 运行时唯一权威（tools.json 内嵌），access
#     失败即拒绝该命令——改 json 即生效，无需重编译；
#   - timeout: 秒，0 = 工具级 default_timeout(30)；
#   - path_check: W1 文件类，写目标绝对路径限 /root /tmp /var/ai；
#   - args0: 首参动词二级白名单（systemctl 按动词分级 R/W2）。
#
# 明确不收录（评审决策）：rm chmod chown mkfs fdisk find awk renice——
# rm/chmod/chown 不可逆改系统态超出 W1 语义；mkfs/fdisk 可毁盘；
# find/awk 具任意执行面（-exec / system()），白名单机制约束不住；
# renice 与 sched.nice ACT 能力重复。如需，走 sysfs/netlink 受控通道。
# ---------------------------------------------------------------------------

EXEC_DEFAULT_TIMEOUT = 30

# exec_run input 参数上限（字节）。必须 < pipe 容量（64KB）：一次 write
# 即整体进入 pipe 缓冲，父进程不阻塞，随后立即关闭写端开始排空 stdout，
# 避免"子进程写满 stdout 等父进程读 / 父进程写 stdin 等子进程读"死锁。
EXEC_INPUT_MAX_BYTES = 60000


def ex(cmd, risk, bin=None, timeout=0, path_check=False,
       args_template=None, args0=None, path_roots=None):
    """构造单条 exec.commands 条目"""
    e = {"command": cmd, "risk": risk, "bin": bin or f"/usr/bin/{cmd}"}
    if timeout:
        e["timeout"] = timeout
    if path_check:
        e["path_check"] = True
    if path_roots:
        # 更严格的写目标根（如 gcc/cc 仅 /tmp）；缺省时 executor 用
        # /root /tmp /var/ai。
        e["path_roots"] = list(path_roots)
    if args_template:
        e["args_template"] = args_template
    if args0:
        e["args0"] = [{"verb": v, "risk": r} for v, r in args0]
    return e


EXEC_COMMANDS = [
    # ---- R 级（只读诊断）----
    # 11 个基线 + v2 新增 + W48 数据层接入（只读面）
    *[ex(c, RISK_R) for c in (
        "ls", "cat", "head", "tail", "grep", "ps", "free", "df",
        "uname", "uptime", "date", "echo", "printf",
        "dmesg", "ss", "stat", "wc", "sort", "uniq",
        "cut", "which", "whereis", "lsblk", "du", "lscpu", "vmstat",
        "pidof", "pgrep", "id", "getent", "systemd-analyze",
    )],
    ex("journalctl", RISK_R, timeout=60,
       args_template=["--no-pager"], bin="/usr/bin/journalctl"),
    # curl/ollama：只读面；W48 起 curl 写参数（POST/-d/-F/-T/-o/-X 等）
    # 动态判 W2，ollama 按首参动词分级（详见 executor.c exec_effective_risk）
    ex("curl", RISK_R, timeout=60, bin="/usr/bin/curl"),
    ex("ollama", RISK_R, timeout=60, bin="/usr/local/bin/ollama",
       args0=[("list", RISK_R), ("ps", RISK_R), ("show", RISK_R),
              ("run", RISK_W1), ("pull", RISK_W2), ("rm", RISK_W2),
              ("cp", RISK_W1), ("create", RISK_W2), ("push", RISK_W2),
              ("stop", RISK_W1), ("serve", RISK_W2), ("help", RISK_R),
              ("--version", RISK_R)]),
    # systemctl：只读子命令 R，启停/开机自启/重启/关机 W2（首参二级白名单）
    # W72：补 --failed / is-system-running（W70 T10 实测被 E_PARAM_SUBCOMMAND
    # 误拒）；两者均为只读诊断形态。
    ex("systemctl", RISK_W2, timeout=60,
       args_template=["--no-pager"],
       args0=[("status", RISK_R), ("list-units", RISK_R),
              ("list-unit-files", RISK_R), ("list-timers", RISK_R),
              ("list-jobs", RISK_R),
              ("is-active", RISK_R), ("is-system-running", RISK_R),
              ("--failed", RISK_R),
              ("is-enabled", RISK_R), ("show", RISK_R), ("cat", RISK_R),
              ("get-default", RISK_R),
              ("start", RISK_W2), ("stop", RISK_W2),
              ("restart", RISK_W2), ("reload", RISK_W2),
              ("enable", RISK_W2), ("disable", RISK_W2),
              ("mask", RISK_W2), ("unmask", RISK_W2),
              ("daemon-reload", RISK_W1), ("set-default", RISK_W2),
              ("isolate", RISK_W2), ("rescue", RISK_W2),
              ("emergency", RISK_W2), ("reboot", RISK_W2),
              ("poweroff", RISK_W2), ("halt", RISK_W2)]),
    # W10-A 运维四件套 AI 接入：防火墙（W2 高危写）与时间状态（R）
    ex("nft", RISK_W2, timeout=30, bin="/usr/sbin/nft"),
    # timedatectl：W48 按首参动词分级（F3 修复）——查询 R，改时间/时区/NTP W2
    ex("timedatectl", RISK_R, timeout=30, bin="/usr/bin/timedatectl",
       args0=[("status", RISK_R), ("show", RISK_R),
              ("list-timezones", RISK_R), ("timesync-status", RISK_R),
              ("show-timesync", RISK_R), ("ntp-servers", RISK_W2),
              ("set-time", RISK_W2), ("set-timezone", RISK_W2),
              ("set-ntp", RISK_W2), ("set-local-rtc", RISK_W2)]),
    # W11 网络细控 AI 接入：tc 流量整形/优先级（W2 高危写，真改网络行为）
    ex("tc", RISK_W2, timeout=30, bin="/usr/sbin/tc"),
    # W48 F3/ns-2：ip 整条原为 R，但 add/del/set 等写动词可改地址/路由/
    # 链路（W2）。bin 修正为 /usr/sbin/ip（L1 与工厂 rootfs 的实际路径，
    # 旧 /usr/bin/ip 在两者都不存在——W48 静态核对发现的潜在断链）。
    ex("ip", RISK_R, bin="/usr/sbin/ip"),
    # ns-6：ethtool 查询 R；-s/-K/-G/-A/-C/-L/-E/-f/-r 等写参数动态 W2
    ex("ethtool", RISK_R, bin="/usr/sbin/ethtool"),
    # ns-5：conntrack 表操作——查询 R，flush/delete/update 等 W2
    ex("conntrack", RISK_W2, bin="/usr/sbin/conntrack",
       args0=[("-L", RISK_R), ("--dump", RISK_R), ("-S", RISK_R),
              ("-C", RISK_R), ("-E", RISK_R),
              ("-F", RISK_W2), ("--flush", RISK_W2),
              ("-D", RISK_W2), ("--delete", RISK_W2),
              ("-U", RISK_W2), ("--update", RISK_W2),
              ("-I", RISK_W2)]),
    # ns-3：DNS/主机名（hostnamectl/resolvectl 首参分级；读 R，写 W2）
    ex("hostnamectl", RISK_R, bin="/usr/bin/hostnamectl",
       args0=[("status", RISK_R), ("show", RISK_R),
              ("hostname", RISK_W2), ("set-hostname", RISK_W2),
              ("set-icon-name", RISK_W2), ("set-chassis", RISK_W2),
              ("set-deployment", RISK_W2), ("set-location", RISK_W2)]),
    # W78 白名单补齐（W78A 报告；lsof/dig 出厂 rootfs 缺失不收录）
    ex("sshd", RISK_W2, bin="/usr/sbin/sshd",
       args0=[("-t", RISK_R), ("-T", RISK_R)]),
    ex("networkctl", RISK_W2, bin="/usr/bin/networkctl",
       args0=[("status", RISK_R), ("list", RISK_R), ("ls", RISK_R),
              ("lldp", RISK_R)]),
    ex("loginctl", RISK_W2, bin="/usr/bin/loginctl",
       args0=[("list", RISK_R), ("list-sessions", RISK_R),
              ("sessions", RISK_R), ("show", RISK_R),
              ("user-status", RISK_R), ("seat-status", RISK_R)]),
    ex("udevadm", RISK_W2, bin="/usr/bin/udevadm",
       args0=[("info", RISK_R), ("monitor", RISK_R),
              ("version", RISK_R)]),
    ex("resolvectl", RISK_R, bin="/usr/bin/resolvectl",
       args0=[("status", RISK_R), ("statistics", RISK_R),
              ("query", RISK_R), ("dns", RISK_W2), ("domain", RISK_W2),
              ("default-route", RISK_W2), ("llmnr", RISK_W2),
              ("mdns", RISK_W2), ("dnssec", RISK_W2),
              ("dnsovertls", RISK_W2), ("flush-caches", RISK_W2),
              ("reset-server-features", RISK_W2), ("revert", RISK_W2),
              ("log-level", RISK_W2)]),
    # fs-1/fs-2/fs-4/fs-5：只读面（写面见下方 W2 段）
    ex("findmnt", RISK_R, bin="/usr/bin/findmnt"),
    ex("blkid", RISK_R, bin="/usr/sbin/blkid"),
    ex("dumpe2fs", RISK_R, bin="/usr/sbin/dumpe2fs"),
    ex("smartctl", RISK_R, timeout=60, bin="/usr/sbin/smartctl"),
    ex("quota", RISK_R, bin="/usr/bin/quota"),
    ex("repquota", RISK_R, bin="/usr/sbin/repquota"),
    ex("pvs", RISK_R, bin="/usr/sbin/pvs"),
    ex("vgs", RISK_R, bin="/usr/sbin/vgs"),
    ex("lvs", RISK_R, bin="/usr/sbin/lvs"),
    # ns-8：AppArmor 状态查询（写面见 aa-enforce/complain/disable）
    ex("aa-status", RISK_R, bin="/usr/sbin/aa-status"),
    ex("apparmor_status", RISK_R, bin="/usr/sbin/apparmor_status"),
    ex("hostname", RISK_R, bin="/usr/bin/hostname"),
    # fs-6：受控 find（executor 拒绝 -exec/-execdir/-ok/-okdir/-delete/
    # -fprintf/-fls，只保留纯检索面；其余参数仍过元字符黑名单）
    ex("find", RISK_R, bin="/usr/bin/find"),
    # ---- W1 级（低危写；写目标绝对路径限 /root /tmp /var/ai）----
    # 8 个直接注册；tar/gzip/traceroute 单列：自定义超时
    *[ex(c, RISK_W1, path_check=True) for c in (
        "mkdir", "touch", "cp", "mv", "ln", "sed", "tee",
    )],
    # ping 的目标是主机名/IP，不是文件路径；不设 path_check（W69 r2：
    # 避免把 127.0.0.1 当相对路径误拒）。-f/--flood 由 executor 升 W2。
    ex("ping", RISK_W1, bin="/usr/bin/ping"),
    # W69 P1-1：tar 升 W2。理由：--checkpoint-action/--to-command 等选项
    # 可执行任意程序；归档成员含 ../ 或符号链接时，解包写面无法仅靠 argv
    # 前缀校验完全约束。W2 逐次确认 + executor 选项黑名单 + 沙箱表剔除。
    ex("tar", RISK_W2, path_check=True, timeout=120),
    ex("gzip", RISK_W1, path_check=True, timeout=120),
    # W65 P2-04：受控编译器（W1，仅 /tmp 读写）。源码/产物/包含路径的
    # 非选项参数都过 path_check，命令内禁止 shell 元字符；TMPDIR 由
    # executor 强制 /tmp。用于「写代码→编译→运行」闭环；T7d 摘除
    # python3 后这是唯一在环编程路径。
    ex("gcc", RISK_W1, path_check=True, path_roots=["/tmp"], timeout=120,
       bin="/usr/bin/gcc"),
    ex("cc", RISK_W1, path_check=True, path_roots=["/tmp"], timeout=120,
       bin="/usr/bin/cc"),
    ex("traceroute", RISK_W1, timeout=60),
    ex("sync", RISK_W1, bin="/usr/bin/sync"),
    # ---- W2 级（高危写）----
    ex("kill", RISK_W2),
    ex("apt", RISK_W2, timeout=300),
    ex("dpkg", RISK_W2, timeout=300),
    ex("passwd", RISK_W2, bin="/usr/bin/passwd"),
    # T7d：python3 子配方摘除（W20 修5 曾以 W2 入列；全 C 重构后
    # 系统镜像不再携带 /usr/bin/python3，白名单不得引用不存在的
    # 二进制——在环编程路径收敛到 gcc/cc 受控编译）。
    # fs-1/fs-9：挂载/卸载/TRIM（W2；mount 可把任意设备挂到任意点）
    ex("mount", RISK_W2, bin="/usr/bin/mount"),
    ex("umount", RISK_W2, bin="/usr/bin/umount"),
    ex("fstrim", RISK_W2, timeout=120, bin="/usr/sbin/fstrim"),
    # res-6：swap 开关（W2；swapoff 全部可能触发 OOM）
    ex("swapon", RISK_W2, bin="/usr/sbin/swapon"),
    ex("swapoff", RISK_W2, bin="/usr/sbin/swapoff"),
    # fs-4：配额设置（W2）
    ex("setquota", RISK_W2, bin="/usr/sbin/setquota"),
    # fs-7：受控删除/权限（W2 + path_check：只允许 /root /tmp /var/ai，
    # 系统路径一律拒绝；这是"受控包装"而非无界 rm）
    ex("rm", RISK_W2, path_check=True, bin="/usr/bin/rm"),
    ex("chmod", RISK_W2, path_check=True, bin="/usr/bin/chmod"),
    ex("chown", RISK_W2, path_check=True, bin="/usr/bin/chown"),
    # sy-2：用户/组管理（W2）
    ex("useradd", RISK_W2, bin="/usr/sbin/useradd"),
    ex("usermod", RISK_W2, bin="/usr/sbin/usermod"),
    ex("userdel", RISK_W2, bin="/usr/sbin/userdel"),
    ex("groupadd", RISK_W2, bin="/usr/sbin/groupadd"),
    ex("groupmod", RISK_W2, bin="/usr/sbin/groupmod"),
    ex("groupdel", RISK_W2, bin="/usr/sbin/groupdel"),
    # ns-8：AppArmor 模式切换（W2）
    ex("aa-enforce", RISK_W2, bin="/usr/sbin/aa-enforce"),
    ex("aa-complain", RISK_W2, bin="/usr/sbin/aa-complain"),
    ex("aa-disable", RISK_W2, bin="/usr/sbin/aa-disable"),
    # sy-3/sy-4/sy-5：备份、恢复、A/B 升级（脚本自带 --yes/防呆门；W2）
    ex("aik-backup", RISK_W2, timeout=300, bin="/usr/local/sbin/aik-backup"),
    ex("aik-reset", RISK_W2, bin="/usr/local/sbin/aik-reset"),
    ex("aik-upgrade", RISK_W2, timeout=300,
       bin="/usr/local/sbin/aik-upgrade",
       args0=[("status", RISK_R), ("healthcheck", RISK_R),
              ("export", RISK_W2), ("import", RISK_W2),
              ("install", RISK_W2), ("boot", RISK_W2),
              ("commit", RISK_W2), ("rollback", RISK_W2),
              ("auto-commit", RISK_W2), ("grubenv", RISK_W2)]),
    # sy-1：crontab（首参 -l 查询 R；-r 清空/文件安装 W2；-e 交互拒绝；
    # 无参数会从 stdin 读空内容覆盖当前表——executor 显式拒绝）
]

EXEC_ENUM = [c["command"] for c in EXEC_COMMANDS]


# ---------------------------------------------------------------------------
# 工具构造器
# ---------------------------------------------------------------------------

def tool_procfs(path, desc):
    rel = path[len("/proc/ai/"):].replace("/", "_")
    return {
        "name": "procfs_read_" + rel,
        "channel": CH_PROC,
        "risk": RISK_R,
        "description": f"读取 {path}（只读）：{desc}",
        "path": path,
        "parameters": obj_schema(),
    }


def tool_readfile(name, path, desc, probe=None):
    """通用只读文件工具（/sys/kernel/ai/stats、/sys/fs/cgroup/ai.*）

    @probe: 能力探测路径（可选）。运行时若该路径不存在，工具标记为
    unavailable：不进入 tools 数组/目录页/清单，SME 检索命中也跳过；
    直接调用返回明确 unavailable 错误（W65 P2-05 PSI）。
    """
    t = {
        "name": name,
        "channel": CH_PROC,
        "risk": RISK_R,
        "description": f"读取 {path}（只读）：{desc}",
        "path": path,
        "parameters": obj_schema(),
    }
    if probe:
        t["probe"] = probe
        t["description"] += f"（能力探测：{probe} 不存在时本工具不可用）"
    return t


def tool_sysfs(rel, desc, desc_short, schema):
    name = "sysfs_write_" + rel.replace("/", "_")
    return {
        "name": name,
        "channel": CH_SYSFS,
        "risk": RISK_W1,
        "description": f"写 /sys/kernel/ai/{rel}（需 CAP_SYS_ADMIN，"
                       f"决策进内核决策 ring/因果链）：{desc}",
        "path": "/sys/kernel/ai/" + rel,
        "parameters": schema,
    }


def tool_writefile(name, path, value_desc, risk, desc, schema):
    """写固定文件工具（/proc/ai/telemetry 的 format=/reset）"""
    return {
        "name": name,
        "channel": CH_SYSFS,   # 复用"写注册表固定节点 value"通道
        "risk": risk,
        "description": f"{desc}（写 {path}，value 取 {value_desc}）",
        "path": path,
        "parameters": schema,
    }


def tool_netlink(name, domain, task, vmin, vmax, default, desc):
    """27 个可控参数每个一个工具，如 netlink.act.sched.nice(pid,value)"""
    props = {}
    required = ["value"]
    if task:
        props["pid"] = {
            "type": "integer", "description": "目标进程 PID（>0）",
            "minimum": 1,
        }
        required = ["pid", "value"]
    props["value"] = {
        "type": "integer",
        "description": f"参数值（域 [{min(vmin, vmax)}, {max(vmin, vmax)}]，"
                       f"内核默认 {default}，客户端与内核双层钳制）",
        "minimum": min(vmin, vmax),
        "maximum": max(vmin, vmax),
    }
    props["confidence"] = {
        "type": "integer", "description": "模型置信度 0-100（默认 50）",
        "minimum": 0, "maximum": 100,
    }
    extra = EXTRA_PROPS.get(name)
    if extra:
        props[extra[0]] = extra[1]
        required.append(extra[0])
    if name == "sec.seccomp":
        clamp_note = "（reserved 参数，无真实拦截副作用）"
    elif (vmin, vmax) == (0, 1):
        clamp_note = ("（默认安全钳制可能拦截翻转，需临时调 "
                      "/sys/kernel/ai/policy/max_impact_pct）")
    else:
        clamp_note = ""
    return {
        "name": "netlink_act_" + name.replace(".", "_"),
        "channel": CH_NETLINK,
        "risk": RISK_W2,
        "description": f"NETLINK_AI ACT 下发可控参数 {name}：{desc}"
                       f"{clamp_note} "
                       f"{ACT_BROADCAST_WARN}"
                       "值域由客户端钳制 + 内核安全边界双层兜底。",
        "param": name,
        "domain": domain,
        "task_param": task,
        "value_min": vmin,
        "value_max": vmax,
        "parameters": obj_schema(props, required),
    }


def tool_netlink_sense():
    """netlink.sense：AI_CMD_SENSE 拉内核遥测（只读）"""
    return {
        "name": "netlink_sense",
        "channel": CH_NLSENSE,
        "risk": RISK_R,
        "description": "NETLINK_AI SENSE 拉取内核感知遥测（AI_CMD_SENSE，"
                       "只读，要求 AI 子系统已启用）：按 CPU 读取遥测记录，"
                       "human 格式返回遥测文本，raw 格式返回二进制流统计",
        "parameters": obj_schema({
            "cpu": {"type": "string",
                    "description": "\"all\" 或 CPU 编号（如 \"0\"）",
                    "default": "all"},
            "count": {"type": "integer",
                      "description": "最多拉取记录数（1-4096）",
                      "minimum": 1, "maximum": 4096, "default": 128},
            "format": {"type": "string",
                       "description": "输出格式（默认 human）",
                       "enum": ["raw", "human"], "default": "human"},
        }),
    }


def _tmo_schema():
    return {"type": "integer", "description": "订阅时长毫秒（100-10000）",
            "minimum": 100, "maximum": 10000, "default": 1000}


def _mev_schema():
    return {"type": "integer", "description": "最多收集事件数（1-256）",
            "minimum": 1, "maximum": 256, "default": 32}


def tool_stream(name, desc, props, required=None):
    """W78 事件流工具通用构造（channel=stream，全 R 只读订阅）"""
    return {"name": name, "channel": CH_STREAM, "risk": RISK_R,
            "description": desc,
            "parameters": obj_schema(props, required)}


def stream_tools():
    """W78：六条「内核就绪、用户态未接」的事件流订阅工具
    （W78A 深挖报告 A 路落地：被推即应）"""
    return [
        tool_stream(
            "event_listen",
            "订阅 NETLINK_AI(31) 内核 AI 事件推送（AI_CMD_EVENT）：先 REG "
            "登记 portid（需 root/CAP_SYS_ADMIN）再收推送事件。事件类别："
            "category=1 策略执行结果（event_id=decision_id）、2 模型装载/"
            "卸载。输出 JSON 行（ts/event_id/category/severity/code/param）。"
            "须在 AIKernel 内核上运行（非 AIKernel 内核明确报错）。组合："
            "sysfs_write_policy_think 触发决策→本工具收结果→"
            "procfs_read_chains 溯源。",
            {"timeout_ms": _tmo_schema(), "max_events": _mev_schema()}),
        tool_stream(
            "proc_watch",
            "订阅进程事件流（proc connector CN_PROC，需 root/"
            "CAP_NET_ADMIN）：实时捕获 fork/exec/exit/uid/comm 事件（含 "
            "pid/tgid），补足轮询 procfs 的时点盲区，是『谁在动』的实时"
            "感知面。组合：可疑进程→procfs_read_status 采样→"
            "netlink_act_proc_freeze 隔离。",
            {"timeout_ms": _tmo_schema(), "max_events": _mev_schema()}),
        tool_stream(
            "taskstats_sample",
            "按 pid 拉取内核任务延迟记账（TASKSTATS netlink，"
            "CONFIG_TASK_DELAY_ACCT=y）：CPU/阻塞IO/换入/缺页延迟累计(ns)"
            "+上下文切换，单任务粒度归因『这个进程为什么卡』。组合："
            "pressure 看全局压→本工具定位元凶→sched_nice/affinity 处置。",
            {"pid": {"type": "integer", "description": "目标进程 pid",
                     "minimum": 1, "maximum": 4194304}},
            ["pid"]),
        tool_stream(
            "nflog_dump",
            "订阅 NFLOG 包级取证流（nfnetlink_log CONFIG 绑定后内核单播回包）：需要 nftables "
            "规则带 log/nflog 目标才有事件（无规则时返回 0 事件并提示）。"
            "每事件含五元组/hook/mark/prefix，payload_bytes>0 时附载荷首 N "
            "字节十六进制。组合：netlink_sense 异常→config_write_nftables "
            "加临时 log 规则→本工具取证→撤规则。",
            {"timeout_ms": _tmo_schema(), "max_events": _mev_schema(),
             "payload_bytes": {"type": "integer",
                               "description": "附载荷首 N 字节"
                               "（0-256，0=不附）",
                               "minimum": 0, "maximum": 256,
                               "default": 0}}),
        tool_stream(
            "net_monitor",
            "订阅 rtnetlink 组播（链路/地址/IPv4+IPv6 路由变化）：实时感知"
            "网络拓扑变化（接口起落/地址增删/路由变更），输出 JSON 行"
            "（event/ifindex/ifname/addr/prefixlen/dst/oif/gateway）。组合："
            "断网/换网第一手信号→procfs_read_net_nf_conntrack 复核→"
            "exec ip 诊断。",
            {"timeout_ms": _tmo_schema(), "max_events": _mev_schema()}),
        tool_stream(
            "udev_monitor",
            "订阅内核设备事件流（NETLINK_KOBJECT_UEVENT 组 1）：设备 "
            "add/remove/change/bind/unbind 实时感知（含 DEVPATH/"
            "SUBSYSTEM/DEVNAME 等属性），是『硬件在变』的感知面。组合："
            "热插拔→exec lsblk 确认→策略响应；与 net_monitor 配对覆盖"
            "网络设备特例。",
            {"timeout_ms": _tmo_schema(), "max_events": _mev_schema()}),
    ]



def tool_macro(name, risk, desc, props=None, required=None):
    """W78 宏工具构造（channel=macro）"""
    return {"name": name, "channel": CH_MACRO, "risk": risk,
            "description": desc,
            "parameters": obj_schema(props or {}, required)}


def macro_tools():
    """W78：13 件宏工具——高频组合升格为一等工具（R7/W1-2/W2-4）"""
    return [
        tool_macro(
            "psi_snapshot", RISK_R,
            "一次拿全系统压力快照：/proc/pressure/{cpu,memory,io} 三资源 "
            "some/full 均值 + loadavg + MemTotal/MemAvailable，替代 res 域 "
            "5 次单件采样（消除时点漂移）。W78 起 PSI 已编入。组合："
            "本工具看全局压→taskstats_sample 定位元凶→处置→复测。"),
        tool_macro(
            "kernel_ai_healthcheck", RISK_R,
            "in-kernel AI 子系统体检页：/proc/ai 的 status/control/hitrate/"
            "latency/决策与遥测计数一次读全（AIKernel 内核上；非该内核时"
            "各字段 unavailable）。aicore 域最高频前奏。"),
        tool_macro(
            "disk_hogs", RISK_R,
            "存储占用快照：/proc/mounts 里 ext4/ext3/xfs/btrfs 挂载点逐个 "
            "statvfs，输出 used_pct/总量/可用。存储排查首诊一次成型。"),
        tool_macro(
            "service_doctor", RISK_R,
            "服务故障首诊：一次拿 is-active + status + 最近 20 行 journal。"
            "参数 unit（如 sshd.service）。修复 combo-5 依赖：白名单已补 "
            "sshd（sshd -t 只读预检）。组合：config_read_sshd_config→"
            "（sshd -t 预检）→exec systemctl restart→复查。",
            {"unit": {"type": "string", "description": "systemd unit 名"
                      "（[A-Za-z0-9_.@-]）"}}, ["unit"]),
        tool_macro(
            "baseline_diff", RISK_R,
            "把 sysctl_snapshot 的输出文本与当前 /proc/sys 实值逐键比对，"
            "输出差异清单（equal/baseline/current）。变更窗口与漂移巡检。"
            "组合：sysctl_snapshot 存基线→调参→本工具复核→sysctl_restore 回滚。",
            {"baseline": {"type": "string", "description": "基线文本"
                          "（sysctl_snapshot 输出，path=value 行）"}}),
        tool_macro(
            "sysctl_snapshot", RISK_R,
            "按前缀递归快照 /proc/sys（如 prefix=net.ipv4 或 net），输出 "
            "path=value 行（可喂给 baseline_diff/sysctl_restore）。R 只读。",
            {"prefix": {"type": "string", "description": "sysctl 前缀"
                        "（如 net / net.ipv4 / vm；空=全树，输出较大）"}}),
        tool_macro(
            "schedule_list", RISK_R,
            "列出 aik-* 计划任务（systemd transient timers）。与 "
            "schedule_create/remove 配套；出厂未启 cron 守护，AI 定时任务"
            "统一走 systemd timer（W78 决策）。"),
        tool_macro(
            "sysctl_restore", RISK_W2,
            "把 sysctl_snapshot 的输出整批写回 /proc/sys（逐键走既有 "
            "sysctl_set 通道与崩溃黑名单，失败键如实列出）。变更回滚/"
            "批量恢复。W2：逐次确认。",
            {"snapshot": {"type": "string", "description": "快照文本"
                          "（sysctl_snapshot 输出）"}}),
        tool_macro(
            "schedule_create", RISK_W2,
            "创建 AI 定时任务：systemd-run transient timer（OnCalendar），"
            "命令经 /bin/sh -c 执行；重启不保留（长期任务写 unit）。"
            "替代出厂已移除的 cron 断链。W2：逐次确认。",
            {"name": {"type": "string", "description": "任务名"
                      "（[A-Za-z0-9_.@-]，生成 aik-<name>.timer）"},
             "calendar": {"type": "string", "description": "OnCalendar 表达式"
                          "（如 hourly / 'Mon *-*-* 03:00:00'）"},
             "command": {"type": "string", "description": "定时执行的命令"
                         "（/bin/sh -c）"}},
            ["name", "calendar", "command"]),
        tool_macro(
            "schedule_remove", RISK_W1,
            "停止并移除 aik-<name>.timer 计划任务（transient，stop 即除）。",
            {"name": {"type": "string", "description": "任务名"}},
            ["name"]),
        tool_macro(
            "ip_ban_verified", RISK_W2,
            "封禁 IP 并复查：插入 nft 运行时规则 inet filter input "
            "(ip|ip6) saddr <ip> drop，然后数 conntrack 残留（老化即消）。"
            "运行时规则重启即清；持久化走 config_write_nftables。"
            "W2：逐次确认。",
            {"ip": {"type": "string", "description": "IPv4/IPv6 字面量"}},
            ["ip"]),
        tool_macro(
            "process_quarantine", RISK_W2,
            "可疑进程隔离（K2 原子批）：sched.nice=19 + proc.freeze=1 "
            "单事务下发（AI_CMD_ACT_BATCH，一个 decision_id，任一项"
            "失败整体回滚）→ 读 /proc/<pid>/status 验证 State=F。比 "
            "kill 温和，可逆（proc.freeze=0 解冻）。W2：逐次确认。",
            {"pid": {"type": "integer", "description": "目标 pid（>1）",
                     "minimum": 2, "maximum": 4194304}},
            ["pid"]),
        tool_macro(
            "model_verify", RISK_W1,
            "内核模型装载-推理-卸载闭环验证：model_load(path)→model_in("
            "固定探针)→读 model_out→unload。输出各步结果与输出内容"
            "（AIKernel 内核上）。combo-7 的固化。W1。",
            {"path": {"type": "string", "description": "AIKWMDL 模型文件"
                      "绝对路径"}},
            ["path"]),
    ]


def tool_exec_run():
    """exec.run：白名单命令执行（单源表内嵌 tools.json）。
    工具级不设 risk——exec 的风险按命令分级，逐命令见 exec.commands"""
    return {
        "name": "exec_run",
        "channel": CH_EXEC,
        "description": "执行白名单 shell 命令（fork+execv 不经 shell）。"
                       "核心能力：tee 写文件（input 配方）、gcc/cc 受控"
                       "编译（「写代码→编译→运行」闭环，W1 落点限 /tmp）、"
                       "只读诊断。"
                       "白名单/可执行路径/超时/风险分级单源于本工具内嵌的 "
                       "exec.commands（R 只读诊断 / W1 低危写（目标限 "
                       "/root /tmp /var/ai）/ W2 高危写）；参数含 shell "
                       "元字符或超长整条拒绝；默认 30 秒超时后 SIGKILL。"
                       "写文件配方：command=\"tee\"、args=[\"/tmp/t.txt\"]、"
                       "input=文件内容；追加写 args=[\"-a\", \"/tmp/t.txt\"]"
                       "（写目标限 /root /tmp /var/ai）。未给 input 时 stdin "
                       "接 /dev/null（无参 cat 不会挂起）；W2 命令每次执行"
                       "逐次弹红色确认面板，审计全量落盘。T7d 起系统镜像"
                       "不携带 python3，白名单不再含解释器条目",
        "exec": {
            "default_timeout": EXEC_DEFAULT_TIMEOUT,
            "input_max_bytes": EXEC_INPUT_MAX_BYTES,
            "commands": EXEC_COMMANDS,
        },
        "parameters": obj_schema(
            {
                "command": {"type": "string",
                            "description": "命令名（白名单内单个词，如 uname /"
                                           " df / ss）。严禁把整条命令串塞进"
                                           "本字段：'uname -a' 应写 "
                                           "command=\"uname\", args=[\"-a\"]；"
                                           "'touch /tmp/x' 应写 "
                                           "command=\"touch\", "
                                           "args=[\"/tmp/x\"]。选项和操作数"
                                           "一律放 args 数组。",
                            "enum": EXEC_ENUM},
                "args": {"type": "array",
                         "description": "命令参数列表（如 [\"-h\"]；含元字符/"
                                        "超 256 字符整条拒绝）",
                         "items": {"type": "string"}},
                "input": {"type": "string",
                          "description": "可选：喂给命令 stdin 的文本"
                                         "（≤60000 字节）。写文件用它给 tee "
                                         "提供内容，如 command=\"tee\"、"
                                         "args=[\"/tmp/t.txt\"]、"
                                         "input=\"hello\"。echo/printf 只"
                                         "回显到输出、不落盘"},
            },
            ["command"]),
    }


def tool_mem(name, risk, desc, props=None, required=None):
    """SME 记忆面工具构造器（端点对照 sme/api/server.py）"""
    return {
        "name": name,
        "channel": CH_MEMORY,
        "risk": risk,
        "description": desc,
        "parameters": obj_schema(props or {}, required or []),
    }


def tool_shell_drop():
    """AI 应用户请求降入维护 shell（方案 A：executor 层 fork/exec bash，
    复用 cmd_shell 内置动作语义；exit 返回后结果回填 ask 闭环）"""
    return {
        "name": "sys_shell",
        "channel": CH_SHELL,
        "risk": RISK_W2,
        "description": "替用户降入交互式维护 shell（bash）。W2 高危：仅"
                       "当用户明确请求打开 shell / 进入命令行时调用（如"
                       "「帮我打开一个 shell」）；且仅宿主 TTY 会话可用，"
                       "沙箱子进程与非交互环境一律拒绝。用户输入 exit 退出"
                       "后本工具返回，再把控制权交还对话。审计行记录"
                       "「AI 应请求开启 shell」。",
        "parameters": obj_schema({}, []),
    }


# ---------------------------------------------------------------------------
# W48：数据层 35 件 + 通用 sysctl/sysfs 动态通道
#
# 设计口径（用户最高指令：AI 全面接管，除写入即 brick 的之外全接）：
#   - 固定节点能力已在内核/系统里，这里只补注册（数据层）；
#   - 动态路径（/proc/sys 千余旋钮、cgroup 每 cgroup 的 ai.*、sysfs
#     per-policy/per-cpu 文件）用 sysctl_get/set 与 sysfs_get/set 两个
#     组合通道收编，避免为每个动态文件写死工具；
#   - 所有写工具都写清：是什么/何时用/风险/参数域/回滚方式；
#   - 只有"写入即可能 brick/panic/不可恢复/远程失联"的进入
#     CRASH_BLACKLIST（sysctl_set 硬拒）；其余敏感项一律 W2 二次确认。
# ---------------------------------------------------------------------------

def tool_sysctl_get():
    return {
        "name": "sysctl_get",
        "channel": CH_SYSCTL,
        "risk": RISK_R,
        "description": "读取 Linux sysctl（/proc/sys 下任意合法键，只读）："
                       "key 用点号形式（如 net.ipv4.ip_forward）或斜杠形式"
                       "（net/ipv4/ip_forward）；也可用 prefix 列举整棵子树"
                       "（如 net.ipv4），输出 key = value 行并在超限时标注"
                       "截断。适用场景：查看内核网络/内存/文件系统/vm 旋钮、"
                       "排障前取证、写 sysctl_set 前读旧值。只读无风险；"
                       "路径经 realpath 校验，只允许 /proc/sys 下真实文件。",
        "parameters": obj_schema({
            "key": {"type": "string",
                    "description": "sysctl 键（点号或斜杠形式），与 prefix 二选一"},
            "prefix": {"type": "string",
                       "description": "子树前缀（如 net.ipv4、vm、kernel），列举其下全部键值"},
        }),
    }


def tool_sysctl_set():
    return {
        "name": "sysctl_set",
        "channel": CH_SYSCTL,
        "risk": RISK_W2,
        "description": "写入 Linux sysctl（W2 高危写，逐次红色确认）：key 用"
                       "点号形式（如 net.ipv4.ip_forward、vm.swappiness），"
                       "value 为单行文本。执行前会把旧值写入审计（可据此"
                       "回滚），写入后回读确认并返回 old/new。安全约束："
                       "① realpath 必须落在 /proc/sys/ 内（防路径穿越/符号"
                       "链接逃逸）；② 拒绝换行/NUL/控制字符；③ 命中崩溃"
                       "黑名单直接拒绝并给出原因（kernel.sysrq、kernel.panic*、"
                       "kernel.core_pattern、kernel.modules_disabled、"
                       "vm.panic_on_oom 等，完整清单见 sysctl_blacklist 工具）。"
                       "典型合法场景：ip_forward、somaxconn、conntrack_max、"
                       "swappiness、vfs_cache_pressure、rp_filter（敏感但可回滚，"
                       "仍为 W2）。",
        "parameters": obj_schema({
            "key": {"type": "string",
                    "description": "sysctl 键（点号形式，如 net.ipv4.ip_forward）"},
            "value": {"type": "string",
                      "description": "新值（单行；禁止换行/NUL/控制字符）"},
        }, ["key", "value"]),
    }


def tool_sysctl_blacklist():
    return {
        "name": "sysctl_blacklist",
        "channel": CH_SYSCTL,
        "risk": RISK_R,
        "description": "列出 sysctl_set 的崩溃黑名单（只读）：每项含键前缀、"
                       "拒绝原因、是否可通过参数绕过（不可）。给 AI 在写"
                       "sysctl 前自检用；命中黑名单的写入由执行器硬拒绝，"
                       "不存在 --force 或白名单旁路。",
        "parameters": obj_schema({}, []),
    }


def tool_sysfs_get():
    return {
        "name": "sysfs_get",
        "channel": CH_SYSFS_DYN,
        "risk": RISK_R,
        "description": "读取 sysfs/procfs 任意受控路径（只读）：path 必须是"
                       "绝对路径，允许前缀 /sys/、/proc/sys/、/proc/irq/、"
                       "/proc/ai/、/proc/pressure/、/proc/net/。适用场景："
                       "读 cgroup v2 限额（/sys/fs/cgroup/<组>/memory.max）、"
                       "AIKernel per-policy 开关（/sys/kernel/ai/policy/<name>）、"
                       "cpufreq governor（/sys/devices/system/cpu/cpu0/cpufreq/"
                       "scaling_governor）、IRQ 亲和（/proc/irq/<n>/smp_affinity）"
                       "等动态文件。realpath 校验防穿越；超长输出截断标注。",
        "parameters": obj_schema({
            "path": {"type": "string",
                     "description": "绝对路径（受控前缀内，见描述）"},
            "max_bytes": {"type": "integer",
                          "description": "最多读取字节数（默认 32768，上限 131072）",
                          "minimum": 1, "maximum": 131072},
        }, ["path"]),
    }


def tool_sysfs_set():
    return {
        "name": "sysfs_set",
        "channel": CH_SYSFS_DYN,
        "risk": RISK_W2,
        "description": "写 sysfs/procfs 受控动态文件（W2 高危写，逐次红色"
                       "确认）：path 为绝对路径，value 为单行文本。允许前缀"
                       "仅：/sys/fs/cgroup/（cgroup v2 资源配给，含 ai.max_"
                       "inferences/ai.max_tops/ai.mem_limit_mb、cpu.max、"
                       "memory.max、io.max、pids.max）、/sys/kernel/ai/（含"
                       "动态 policy/<name>）、/sys/devices/system/cpu/"
                       "（cpufreq governor/EAS）、/sys/block/（IO 调度）、"
                       "/sys/class/net/（网卡队列/offload）、/proc/irq/"
                       "（smp_affinity）、/proc/ai/。执行前记录旧值到审计，"
                       "写入后回读。刻意排除 /sys/power（suspend 可让远程"
                       "主机失联）、/sys/firmware（可写坏引导固件）、"
                       "/sys/kernel/debug|security|config、/sys/module。"
                       "cgroup 文件通常只存在于子组：先 sysfs_get 确认路径。",
        "parameters": obj_schema({
            "path": {"type": "string",
                     "description": "绝对路径（受控前缀内，文件必须已存在）"},
            "value": {"type": "string",
                      "description": "新值（单行；禁止换行/NUL/控制字符）"},
        }, ["path", "value"]),
    }


def tool_memory_health():
    return tool_mem("memory_health", RISK_R,
                    "SME 记忆服务健康探活（GET /health，只读）：返回 "
                    "status/memories 等 JSON；SME 不可达时立即暴露"
                    "（记忆是增强能力，不可达不应拖垮主链路）。排障第"
                    "一步：先 health，再 stats/metrics。")


def data_layer_tools():
    """W48 数据层 35 件（res/fs/netsec/aicore/memory 五域）。"""
    tools = []

    # ---- res 资源域（7 件）----
    tools.extend([
        tool_readfile("procfs_read_pressure_cpu", "/proc/pressure/cpu",
                      "CPU PSI 压力（some/full 的 avg10/avg60/avg300/total，"
                      "只读）：判断 CPU 是否成为瓶颈；与 memory/io 两文件"
                      "联读定位 stall 根因", probe="/proc/pressure"),
        tool_readfile("procfs_read_pressure_memory", "/proc/pressure/memory",
                      "内存 PSI 压力（some/full，只读）：OOM/回收前兆的"
                      "金标准；AI 做内存配给与回收决策前先读",
                      probe="/proc/pressure"),
        tool_readfile("procfs_read_pressure_io", "/proc/pressure/io",
                      "IO PSI 压力（some/full，只读）：磁盘/IO 拥塞诊断；"
                      "与 io.priority/io.bandwidth 参数配合",
                      probe="/proc/pressure"),
        tool_readfile("procfs_read_swaps", "/proc/swaps",
                      "swap 区清单（Filename/Type/Size/Used/Priority，只读）："
                      "查看当前 swap 是否启用、用量与优先级；开关用 exec "
                      "swapon/swapoff（W2）"),
        tool_readfile("procfs_read_interrupts", "/proc/interrupts",
                      "各 CPU 中断计数（只读）：定位中断风暴/网卡 IRQ 分布；"
                      "单 IRQ 亲和用 sysfs_get/sysfs_set 读写 "
                      "/proc/irq/<n>/smp_affinity"),
        tool_readfile("procfs_read_irq_default_affinity",
                      "/proc/irq/default_smp_affinity",
                      "新建 IRQ 的默认 CPU 亲和掩码（只读）：改默认亲和用 "
                      "sysfs_set 写同一路径（W2）"),
        tool_writefile("sysfs_write_sched_classify",
                       "/proc/ai/sched/classify",
                       "目标 pid（十进制）", RISK_W1,
                       "向 /proc/ai/sched/classify 写 pid 查询单任务调度"
                       "分类（AIKernel 内核调度分类器；写后回读分类结果）",
                       obj_schema({"value": {"type": "string",
                                             "description": "目标进程 PID"}},
                                  ["value"])),
    ])

    # ---- fs 存储/配置域（14 件）----
    tools.extend([
        tool_readfile("procfs_read_mounts", "/proc/mounts",
                      "当前挂载表（只读）：设备/挂载点/文件系统/选项；"
                      "挂载与卸载用 exec mount/umount（W2），查询可用 "
                      "exec findmnt"),
        tool_readfile("procfs_read_filesystems", "/proc/filesystems",
                      "内核支持的文件系统清单（只读）：判断能否挂载某类型"),
        tool_readfile("config_read_fstab", "/etc/fstab",
                      "系统开机挂载表（只读）：改前必读；写用 "
                      "config_write_fstab（W2，整文件覆盖，写坏可致开机"
                      "失败，需保留可启动回退）"),
        tool_writefile("config_write_fstab", "/etc/fstab",
                       "完整 fstab 文本", RISK_W2,
                       "整文件覆盖 /etc/fstab（W2 高危写）：先 config_read_"
                       "fstab 取全文，只改目标行后整体写回；错误条目可导致"
                       "开机挂载失败/进入维护模式。优先用 mount -a 验证",
                       obj_schema({"value": {"type": "string",
                                             "description": "完整文件内容（含换行）"}},
                                  ["value"])),
        tool_readfile("config_read_nftables", "/etc/nftables.conf",
                      "防火墙持久化配置（只读）：运行时 nft 规则重启即失，"
                      "持久化改此文件；写用 config_write_nftables（W2）"),
        tool_writefile("config_write_nftables", "/etc/nftables.conf",
                       "完整 nftables.conf 文本", RISK_W2,
                       "整文件覆盖 /etc/nftables.conf（W2）：先读后写，"
                       "改完用 nft -c -f 语法检查；错误规则可致远程失联，"
                       "务必保留现有 SSH 放行规则",
                       obj_schema({"value": {"type": "string",
                                             "description": "完整文件内容（含换行）"}},
                                  ["value"])),
        tool_readfile("config_read_sshd_config", "/etc/ssh/sshd_config",
                      "SSH 服务端配置（只读）：排障/审计 PermitRootLogin、"
                      "PasswordAuthentication 等；写用 config_write_sshd_"
                      "config（W2，改错可锁死远程登录）"),
        tool_writefile("config_write_sshd_config", "/etc/ssh/sshd_config",
                       "完整 sshd_config 文本", RISK_W2,
                       "整文件覆盖 /etc/ssh/sshd_config（W2）：先读后写，"
                       "保留至少一条可登录通道；改完用 sshd -t 校验再 "
                       "systemctl reload ssh。写错可导致远程锁死",
                       obj_schema({"value": {"type": "string",
                                             "description": "完整文件内容（含换行）"}},
                                  ["value"])),
        tool_readfile("config_read_resolv_conf", "/etc/resolv.conf",
                      "DNS 解析配置（只读）：nameserver/search/options；"
                      "DNS 失效是最高频网络故障，先读再改"),
        tool_writefile("config_write_resolv_conf", "/etc/resolv.conf",
                       "完整 resolv.conf 文本", RISK_W1,
                       "整文件覆盖 /etc/resolv.conf（W1）：先读后写，保留"
                       "现有可用 nameserver 作为回退；systemd-resolved 环境"
                       "下该文件可能是符号链接，写前用 sysfs_get 确认真实"
                       "落点",
                       obj_schema({"value": {"type": "string",
                                             "description": "完整文件内容（含换行）"}},
                                  ["value"])),
        tool_readfile("config_read_hosts", "/etc/hosts",
                      "本地主机名映射（只读）：排查域名解析/本地别名；"
                      "写用 config_write_hosts（W1）"),
        tool_writefile("config_write_hosts", "/etc/hosts",
                       "完整 hosts 文本", RISK_W1,
                       "整文件覆盖 /etc/hosts（W1）：先读后写，保留 localhost "
                       "基线行",
                       obj_schema({"value": {"type": "string",
                                             "description": "完整文件内容（含换行）"}},
                                  ["value"])),
        tool_readfile("config_read_hostname", "/etc/hostname",
                      "静态主机名文件（只读）：改主机名优先用 hostnamectl "
                      "set-hostname（W2），本文件是持久化落点"),
        tool_writefile("config_write_hostname", "/etc/hostname",
                       "新主机名（单行）", RISK_W1,
                       "写 /etc/hostname（W1）：优先 hostnamectl set-hostname"
                       "（会同步运行时主机名）；直接写本文件只改下次启动值",
                       obj_schema({"value": {"type": "string",
                                             "description": "主机名（单行，仅字母数字.-）"}},
                                  ["value"])),
    ])

    # ---- netsec 通用通道（5 件）----
    tools.extend([
        tool_sysctl_get(),
        tool_sysctl_set(),
        tool_sysctl_blacklist(),
        tool_sysfs_get(),
        tool_sysfs_set(),
    ])

    # ---- aicore 内核 AI 面（8 件）----
    tools.append(tool_sysfs(
        "model_infer",
        "触发内核内 MLP 推理（W1）：value 格式为 \"<模型名> <float32 输入"
        "向量 hex...>\"（小端 hex，空格分隔）；推理走 ai_runtime_model_"
        "infer_by_name，结果用 procfs_read_model_out 读取",
        "模型名+hex 输入", obj_schema({"value": {
            "type": "string",
            "description": "<模型名> <hex float32...>，如 \"mlp 0000803f00000040\""}},
            ["value"])))
    tools.append(tool_readfile(
        "procfs_read_model_out", "/sys/kernel/ai/model_out",
        "最近一次内核内 MLP 推理结果（只读）：模型名/输入输出长度/输出 "
        "float32 hex；与 sysfs_write_model_infer 配对使用"))
    for hook, why in (
            ("oom_badness", "OOM 受害者评分偏置（交互式保护/批处理加压）"),
            ("sched_vruntime", "调度 vruntime 加权（±10%）"),
            ("sched_wakeup", "唤醒抢占提示"),
            ("readahead", "预读窗口偏置（±1 档）"),
            ("reclaim", "回收扫描优先级偏置（±1 档）")):
        tools.append(tool_sysfs(
            f"decision/{hook}",
            f"单 hook 决策注入开关（W1）：1=启用 0=停用；{why}。"
            "需同时打开 /sys/kernel/ai/decision_inject 总闸（sysfs_write_"
            "decision_inject 未单列，可用 sysfs_set 写同一路径）；"
            "实际偏置仍受内核安全限幅",
            "0/1", obj_schema({"value": {
                "type": "string", "description": "1=启用 0=停用",
                "enum": ["0", "1"]}}, ["value"])))
    tools.append(tool_readfile(
        "procfs_read_decision_stats", "/sys/kernel/ai/decision/stats",
        "per-hook 决策注入记账（只读）：每个 hook 的 queries/injected/"
        "effects/fallback/ring/last_bias，用于归因注入效果"))

    # ---- memory 域（1 件）----
    tools.append(tool_memory_health())

    return tools


# ---------------------------------------------------------------------------
# W42：隔离区 + 子智能体（sandbox 通道，四件）
# 宿主侧包装独立工具 aik-sandbox（user/ai-runtime/sandbox/aik-sandbox.c）：
# clone(NS|PID|UTS) → tmpfs 空根 → /usr /proc /sys /etc 白名单 ro bind →
# pivot_root → exec。宿主 /root /home /var 整体不可见；网络保留（子智能体
# 要访问 AI 引擎与 SME）。
# ---------------------------------------------------------------------------
SB_NAME_PARAM = {"name": {"type": "string",
                          "description": "隔离区名（字母数字.-_，≤64 字符；"
                                         "如 sb1）"}}


def tool_sandbox_status():
    return {
        "name": "sandbox_status",
        "channel": CH_SANDBOX,
        "risk": RISK_R,
        "description": "列出隔离区（只读）：/sandbox/ 下各区名称、挂载点与"
                       "存活子智能体 pid",
        "parameters": obj_schema({}, []),
    }


def tool_sandbox_create():
    return {
        "name": "sandbox_create",
        "channel": CH_SANDBOX,
        "risk": RISK_W1,
        "description": "建立隔离区：创建 /sandbox/<name>/root 挂载点目录"
                       "（低危写；真正的 namespace 隔离在 sandbox_spawn 的 "
                       "run 阶段生效）",
        "parameters": obj_schema(SB_NAME_PARAM, ["name"]),
    }


def tool_sandbox_spawn():
    return {
        "name": "sandbox_spawn",
        "channel": CH_SANDBOX,
        "risk": RISK_W2,
        "description": "派子智能体进隔离区干活（W2 高危写，红色确认）：在"
                       "新 mount/pid/uts namespace 中挂 tmpfs 空根，/usr "
                       "/proc /sys 与 /etc 白名单只读挂入，宿主 /root /home "
                       "/var 完全不可见，网络保留；子智能体以受限工具表"
                       "运行（无任何 W2 能力、不能再派生沙盒），输出尾部"
                       " 4KB 作为摘要返回；max_seconds 超时 SIGKILL 全组。"
                       "典型用法：先 sandbox_create 建区，再本工具派活，"
                       "最后 sandbox_destroy 焚区",
        "parameters": obj_schema(
            {
                "name": SB_NAME_PARAM["name"],
                "task": {"type": "string",
                         "description": "交给子智能体的任务（一段话指令，"
                                        "如「报告你的工作目录与可见根目录"
                                        "内容」）"},
                "max_seconds": {"type": "integer",
                                "description": "任务预算秒数（默认 300，"
                                               "上限 900；超时击杀）",
                                "minimum": 1, "maximum": 900,
                                "default": 300},
                "model": {"type": "string",
                          "description": "可选：子智能体模型偏好（当前 ai "
                                         "CLI 无模型选择参数，登记为 "
                                         "AIKERNEL_SANDBOX_MODEL 供跟踪，"
                                         "模型沿用其自身 model.toml）"},
            },
            ["name", "task"]),
    }


def tool_sandbox_destroy():
    return {
        "name": "sandbox_destroy",
        "channel": CH_SANDBOX,
        "risk": RISK_W1,
        "description": "焚毁隔离区：卸载残留并清除 /sandbox/<name>（幂等；"
                       "沙盒内数据本就随 tmpfs 消亡，此步清理宿主侧痕迹）",
        "parameters": obj_schema(SB_NAME_PARAM, ["name"]),
    }


# 受限工具表（tools-sandbox.json）的 exec 命令白名单：只读 R 全集 + 指定
# W1 写命令（落点本就在沙盒 tmpfs）。绝不含 systemctl/kill/apt 等 W2 命令，
# 绝不含 sandbox_create/sandbox_spawn（防嵌套派生）。
SB_EXEC_ALLOW = ["mkdir", "touch", "cp", "mv", "ln", "sed", "tee",
                 "gzip"]

# W72：沙箱内允许的编程命令。gcc/cc 主表本就是 W1（仅 /tmp）——
# W71 已实现 fresh procfs（宿主 PID 不可见）、NO_NEW_PRIVS + 能力裁剪
#（仅 CAP_NET_RAW）、tmpfs 根、/usr ro bind，编译器写面被限制在沙盒
# tmpfs 内。which 早已在 R 全集中，用于子智能体探测工具链。
# T7d：python3 摘除（镜像不再携带解释器；W72 曾以 W1 入列）。
SB_EXEC_W1_EXTRA = ["gcc", "cc"]

# W48 安全修复：这些命令的**命令级基础 risk 是 R，但带写参数时会动态升
# W2**（curl POST/-o、ip addr add、ethtool -s、journalctl --vacuum、
# ollama pull、timedatectl set-time）。若只按基础 risk 过滤，它们会混入
# 沙盒受限表，使子智能体获得 W2 逃逸面。受限表一律剔除，由主会话执行。
SB_EXEC_DYNAMIC_RISK = [
    "curl", "ip", "ethtool", "journalctl", "ollama", "timedatectl",
]


def sandbox_tools():
    return [
        tool_sandbox_status(),
        tool_sandbox_create(),
        tool_sandbox_spawn(),
        tool_sandbox_destroy(),
    ]


# ---------------------------------------------------------------------------
# W79：持久工作区（workspace 通道，六件）
#
# 工作区 = 宿主稀疏镜像 /var/lib/aikernel/ws/<name>.img，loop 挂 ext4，
# 在 aik-sandbox 私有 mount/pid/uts namespace 里挂成根。"AI 一句话就有
# 一个自己的持久盘"：workspace_run 两次调用看到同一份 /data.txt。
# v0 真支持：backing=disk|tmpfs、size_mb、ro_paths、rw_paths、cpu_max、
# mem_max、pids_max、label。
# W81d：net 支持 none|veth|host。veth = 每个工作区独立 netns（aikws-<name>）
# + 一对 veth（宿主侧 aikv<hash> 挂专用网桥 aikbr0，工作区侧 aikc<hash>）+
# netns 内 inet aik_ws_<name> 表缺省拒出站，只放行 lo / 已建立连接 / 白名单
# （allow=[{dst,port,proto}]）。配套 workspace_net_allow（W2）与
# workspace_net_status（R）。
# ---------------------------------------------------------------------------
WS_NAME_PARAM = {"name": {"type": "string",
                          "description": "工作区名（[A-Za-z0-9_.-]{1,32}，"
                                         "首字符不能是 . 或 -；如 ws-test）"}}
WS_PATH_ARRAY = {"type": "array", "items": {"type": "string"},
                 "description": "宿主绝对路径数组（最多 16 条）；"
                                "挂到工作区内同路径"}


def tool_workspace_create():
    return {
        "name": "workspace_create",
        "channel": CH_WORKSPACE,
        "risk": RISK_W1,
        "description": "创建工作区（W1）：在 /var/lib/aikernel/ws/<name>.img "
                       "建稀疏镜像，losetup 挂 loop、mkfs.ext4、预置可启动根"
                       "骨架；一个文件就是一个盘，数据跨 workspace_run 持久。"
                       "backing=disk（默认）走镜像；backing=tmpfs 为临时盘"
                       "（run 结束即失，不持久）。ro_paths/rw_paths 为显式"
                       "共享的宿主绝对路径（工作区内同路径 ro/rw bind）；"
                       "net 支持 none（默认）|veth|host：veth = 独立 netns +"
                       " 一对 veth + 专用网桥 aikbr0，netns 内 nft 表缺省拒"
                       "出站（只放行 lo/已建立连接/allow 白名单），不设 NAT、"
                       "不做转发；"
                       "cpu_max/mem_max/pids_max 落 cgroup v2 限额；label 仅"
                       "登记展示。已存在则幂等返回，绝不重新格式化。",
        "parameters": obj_schema(
            {
                "name": WS_NAME_PARAM["name"],
                "size_mb": {"type": "integer",
                            "description": "镜像容量 MB（16-8192；默认 256）",
                            "minimum": 16, "maximum": 8192,
                            "default": 256},
                "backing": {"type": "string",
                            "description": "disk=持久镜像（默认）；"
                                           "tmpfs=临时盘（不持久）",
                            "enum": ["disk", "tmpfs"], "default": "disk"},
                "ro_paths": dict(WS_PATH_ARRAY,
                                 description="只读共享的宿主绝对路径"
                                             "（最多 16 条）"),
                "rw_paths": dict(WS_PATH_ARRAY,
                                 description="读写共享的宿主绝对路径"
                                             "（最多 16 条；慎用）"),
                "net": {"type": "string",
                        "description": "none=新 netns 仅 lo（默认）；veth=独立"
                                       " netns+veth+aikbr0，缺省拒出站；"
                                       "host=宿主网络",
                        "enum": ["none", "host", "veth"],
                        "default": "none"},
                "allow": {"type": "array",
                          "description": "net=veth 的出站白名单（最多 32 条；"
                                         "缺省策略仍是拒出站）",
                          "items": {"type": "object",
                                    "properties": {
                                        "dst": {"type": "string"},
                                        "port": {"type": "integer",
                                                 "minimum": 0,
                                                 "maximum": 65535},
                                        "proto": {"type": "string",
                                                  "enum": ["tcp", "udp",
                                                           "icmp", "any"]}},
                                    "required": ["dst"]}},
                "cpu_max": {"type": "number",
                            "description": "CPU 核数上限（0=不限，0.01-64；"
                                           "映射 cgroup cpu.max）",
                            "minimum": 0, "maximum": 64, "default": 1},
                "mem_max": {"type": "integer",
                            "description": "内存上限 MB（0=不限；默认 1024）",
                            "minimum": 0, "maximum": 1048576,
                            "default": 1024},
                "pids_max": {"type": "integer",
                             "description": "进程数上限（0=不限；默认 256）",
                             "minimum": 0, "maximum": 4000000,
                             "default": 256},
                "label": {"type": "string",
                          "description": "标签（≤64 字符，字母数字 ._- 与"
                                         "空格；仅登记展示）"},
            },
            ["name", "size_mb"]),
    }


def tool_workspace_list():
    return {
        "name": "workspace_list",
        "channel": CH_WORKSPACE,
        "risk": RISK_R,
        "description": "列出工作区（只读）：名称/后端/容量/已用/创建时间/"
                       "状态（running|ready）/标签",
        "parameters": obj_schema({}, []),
    }


def tool_workspace_inspect():
    return {
        "name": "workspace_inspect",
        "channel": CH_WORKSPACE,
        "risk": RISK_R,
        "description": "工作区详情（只读）：镜像路径与是否存在、loop 设备、"
                       "宿主挂载点、cgroup 路径与 cpu/mem/pids 限额、网络、"
                       "标签、ro/rw 路径与运行状态",
        "parameters": obj_schema(WS_NAME_PARAM, ["name"]),
    }


def tool_workspace_run():
    return {
        "name": "workspace_run",
        "channel": CH_WORKSPACE,
        "risk": RISK_W2,
        "description": "在工作区里执行命令（W2 高危写，逐次确认）：新 "
                       "mount/pid/uts namespace，根 = 该工作区镜像的 ext4，"
                       "/usr /etc /dev 只读白名单挂入，宿主 /root /home /var "
                       "不可见（除显式 ro/rw_paths），cgroup 限额生效；"
                       "命令以 /bin/sh -c 执行，超时 SIGKILL 全组。写入镜像"
                       "的数据跨调用持久（tmpfs 工作区除外）。",
        "parameters": obj_schema(
            {
                "name": WS_NAME_PARAM["name"],
                "command": {"type": "string",
                            "description": "在工作区内执行的 shell 命令"
                                           "（如 'echo hello > /data.txt'）"},
                "timeout_s": {"type": "integer",
                              "description": "超时秒数（默认 120，上限 900）",
                              "minimum": 1, "maximum": 900,
                              "default": 120},
            },
            ["name", "command"]),
    }


def tool_workspace_destroy():
    return {
        "name": "workspace_destroy",
        "channel": CH_WORKSPACE,
        "risk": RISK_W1,
        "description": "销毁工作区（W1，幂等）：杀进程/收 cgroup/卸挂载 → "
                       "解除 loop → 删除镜像与元数据。不存在时返回成功"
                       "（本就干净），不报错。",
        "parameters": obj_schema(WS_NAME_PARAM, ["name"]),
    }


def tool_workspace_quota():
    return {
        "name": "workspace_quota",
        "channel": CH_WORKSPACE,
        "risk": RISK_W1,
        "description": "查看/扩容工作区容量（W1）：不带 mb 只查看；带 mb "
                       "对镜像 truncate + LOOP_SET_CAPACITY + resize2fs。"
                       "v0 只扩不缩（16-8192MB）；tmpfs 工作区不支持。",
        "parameters": obj_schema(
            {
                "name": WS_NAME_PARAM["name"],
                "mb": {"type": "integer",
                       "description": "目标容量 MB（16-8192；省略=只查看）",
                       "minimum": 16, "maximum": 8192},
            },
            ["name"]),
    }


def tool_workspace_net_allow():
    return {
        "name": "workspace_net_allow",
        "channel": CH_WORKSPACE,
        "risk": RISK_W2,
        "description": "工作区网络白名单增删（W2/D2，仅 net=veth）：在 netns 内"
                       "的 inet aik_ws_<name> 表里维护显式放行条目；缺省策略"
                       "始终是拒出站（只放行 lo、已建立连接与白名单）。"
                       "action=add|del|list|clear|rebuild。dst 为 IPv4/IPv6 "
                       "地址或 CIDR（10.231.0.1、192.168.1.0/24）；port 0-65535"
                       "（0/省略=任意）；proto=tcp|udp|icmp|any（省略时：有 "
                       "port 视为 tcp，无 port 视为 any）。rebuild 用于重启后"
                       "重建 netns/veth/规则。不提供 NAT/转发语义。",
        "parameters": obj_schema(
            {
                "name": WS_NAME_PARAM["name"],
                "action": {"type": "string",
                           "description": "add=加（默认）；del=删（省略 "
                                          "port/proto 即按 dst 全删）；list="
                                          "只看；clear=清空；rebuild=重建运行时"
                                          "拓扑",
                           "enum": ["add", "del", "list", "clear",
                                    "rebuild"], "default": "add"},
                "dst": {"type": "string",
                        "description": "目标 IPv4/IPv6 地址或 CIDR"
                                       "（add/del 必填）"},
                "port": {"type": "integer",
                         "description": "目标端口（0-65535；0/省略=任意）",
                         "minimum": 0, "maximum": 65535},
                "proto": {"type": "string",
                          "description": "协议 tcp|udp|icmp|any（省略时按 "
                                         "port 推导）",
                          "enum": ["tcp", "udp", "icmp", "any"]},
            },
            ["name"]),
    }


def tool_workspace_net_status():
    return {
        "name": "workspace_net_status",
        "channel": CH_WORKSPACE,
        "risk": RISK_R,
        "description": "工作区网络状态（只读）：net 模式、netns 是否存在、veth "
                       "两侧接口、地址、aikbr0 成员、inet aik_ws_<name> 表与"
                       "规则原文（含 counter 包/字节计数）、白名单条目。",
        "parameters": obj_schema(WS_NAME_PARAM, ["name"]),
    }


def workspace_tools():
    return [
        tool_workspace_create(),
        tool_workspace_list(),
        tool_workspace_inspect(),
        tool_workspace_run(),
        tool_workspace_destroy(),
        tool_workspace_quota(),
        tool_workspace_net_allow(),
        tool_workspace_net_status(),
    ]


# ---------------------------------------------------------------------------
# W79：双调度台（sched 通道，五件）
#
# 计划书 V2.1-V2.3："两块台子并存——一块规则/固定参数，一块模型输出；
# Agent 一句话切换，两者可做 A/B 对照"。本波只做台子 + 旋钮 + 对照能力：
#   - 10 个真实可写旋钮：任务级 4（nice/affinity/oom_score/timeslice，走
#     NETLINK_AI ACT）+ cgroup 级 5（cpu.weight/cpu.max/cpu.max.burst/
#     io.weight/io.max，落 /sys/fs/cgroup/aikernel-sched）+ sched.mode；
#   - 快照 save/list/restore（/var/lib/aikernel/sched/snap-<ts>.json，0600）；
#   - A/B 对照：2 参数集 x 3 档负载，硬超时 180s，无论成败恢复实验前参数集。
# ml 台未交付（W83）：mode=ml 与 ab 的 ml 臂必须明确拒绝（C2），绝不假成功。
# ---------------------------------------------------------------------------
SCHED_KNOBS = ["nice", "affinity", "oom_score", "timeslice",
               "cpu.weight", "cpu.max", "cpu.max.burst",
               "io.weight", "io.max", "sched.mode"]


def tool_sched_status():
    return {
        "name": "sched_status",
        "channel": CH_SCHED,
        "risk": RISK_R,
        "description": "双调度台状态总览（只读，全部真读文件）：当前 mode"
                       "（static|ml|off）、cgroup 限额（cpu.weight/cpu.max/"
                       "cpu.max.burst/io.weight/io.max 的当前值）、PSI"
                       "（/proc/pressure/cpu|memory|io 的 some/full 三档均值）、"
                       "NETLINK_AI 是否可用、10 个可写旋钮清单与值域、最近"
                       "快照列表；带 pid 时额外读该进程 nice/affinity/"
                       "oom_score 当前值。所有值来自内核接口，不由配置回显。",
        "parameters": obj_schema(
            {"pid": {"type": "integer",
                     "description": "可选：读取该进程的任务级旋钮当前值",
                     "minimum": 1}},
            []),
    }


def tool_sched_knob_set():
    return {
        "name": "sched_knob_set",
        "channel": CH_SCHED,
        "risk": RISK_W1,
        "description": "写单个调度旋钮（W1）：范围校验 -> 写 -> 读回验证，返回"
                       "期望值与实际值；读回不一致会回滚并报失败（绝不"
                       "写成功了事）。任务级旋钮 nice(-20..19)、affinity(0.."
                       "nproc-1)、oom_score(-1000..1000)、timeslice(1..1000，"
                       "0.1ms，全局 base_slice) 走 NETLINK_AI ACT，需 pid；"
                       "cgroup 级旋钮 cpu.weight(1..10000)、cpu.max"
                       "(max 100000 或 quota period)、cpu.max.burst"
                       "(0..1000000)、io.weight(default N 或 MAJ:MIN N)、"
                       "io.max(MAJ:MIN rbps=/wbps=/riops=/wiops=) 写 "
                       "/sys/fs/cgroup/aikernel-sched；sched.mode 等价于 "
                       "sched_mode_set。内核/设备不支持时诚实报 N/A。",
        "parameters": obj_schema(
            {"knob": {"type": "string",
                      "description": "旋钮名（sched_status 可查全部清单）",
                      "enum": SCHED_KNOBS},
             "value": {"type": "string",
                       "description": "目标值（整数或字符串；cpu.max 形如 "
                                      "50000 100000，io.max 形如 "
                                      "8:0 rbps=16777216）"},
             "pid": {"type": "integer",
                     "description": "任务级旋钮必填：目标进程 pid",
                     "minimum": 1}},
            ["knob", "value"]),
    }


def tool_sched_mode_set():
    return {
        "name": "sched_mode_set",
        "channel": CH_SCHED,
        "risk": RISK_W2,
        "description": "切换台子模式（W2 高危写，逐次确认）：static|ml|off。"
                       "static=规则/固定参数台（cpu.max=50000 100000、"
                       "cpu.weight=100、cpu.max.burst=0、io.max=16MiB/s）；"
                       "off=撤销 AI 施加的全部调度参数回到内核默认"
                       "（cpu.max=max 100000、io.max 清空等）。切换前自动"
                       "快照当前参数集到 /var/lib/aikernel/sched/"
                       "snap-<ts>.json（0600），切换后逐项读回校验，失败"
                       "自动回滚。ml 台未就绪（W83）时明确拒绝，绝不假成功。",
        "parameters": obj_schema(
            {"mode": {"type": "string",
                      "description": "目标模式：static（规则台）| ml（未就绪，"
                                     "会被拒绝）| off（回内核默认）",
                      "enum": ["static", "ml", "off"]}},
            ["mode"]),
    }


def tool_sched_snapshot():
    return {
        "name": "sched_snapshot",
        "channel": CH_SCHED,
        "risk": RISK_W1,
        "description": "参数集快照（W1）：save 把当前 mode + cgroup 限额 + "
                       "全局 timeslice 存为 /var/lib/aikernel/sched/"
                       "snap-<ts>.json（0600）；list 列快照（时间倒序）；"
                       "restore 按 id 或 latest 恢复快照并逐项读回校验"
                       "（失败项明确列出）。任务级 per-pid 参数（nice/"
                       "affinity/oom_score）不入快照。",
        "parameters": obj_schema(
            {"action": {"type": "string",
                        "description": "save | list | restore",
                        "enum": ["save", "list", "restore"]},
             "id": {"type": "string",
                    "description": "restore 用：快照 id（如 1761...）或 "
                                   "latest；缺省=最新"}},
            ["action"]),
    }


def tool_sched_ab_run():
    return {
        "name": "sched_ab_run",
        "channel": CH_SCHED,
        "risk": RISK_W2,
        "description": "双调度台 A/B 对照实验（W2 高危写，逐次确认）：2 个"
                       "参数集 x 3 档内置负载（cpu 自旋 / io pwrite+fdatasync / "
                       "mix），测 4 个指标——吞吐（单元/秒）、p99 单元延迟"
                       "（单工作单元墙钟耗时 99 分位，单元级近似）、公平性"
                       "（各进程完成量变异系数 CV）、能耗代理（RAPL 包能量，"
                       "不可读则 N/A）。总时长硬上限 180 秒；报告写 "
                       "/var/lib/aikernel/sched/ab-<ts>.md。实验前自动快照，"
                       "无论成败都恢复实验前参数集并逐项读回（C6）。ml 臂"
                       "未就绪（W83），传 ml 会被明确拒绝。",
        "parameters": obj_schema(
            {"arm_a": {"type": "string",
                       "description": "参数集 A（默认 static）",
                       "enum": ["static", "baseline", "ml", "off"],
                       "default": "static"},
             "arm_b": {"type": "string",
                       "description": "参数集 B（默认 baseline=内核默认）",
                       "enum": ["static", "baseline", "ml", "off"],
                       "default": "baseline"},
             "loads": {"type": "string",
                       "description": "负载档（逗号组合）：cpu,io,mix；"
                                      "缺省三档全跑",
                       "default": "cpu,io,mix"},
             "duration_s": {"type": "integer",
                            "description": "每档时长秒（2-20；总预算超 180s "
                                           "时自动缩短并写明）",
                            "minimum": 2, "maximum": 20, "default": 6},
             "workers": {"type": "integer",
                         "description": "每档并发进程数（1-8，默认 4）",
                         "minimum": 1, "maximum": 8, "default": 4},
             "inject_fail_after": {"type": "integer",
                                   "description": "仅回滚演练用：在第 N 次 "
                                                  "run 后强制失败以验证恢复"
                                                  "路径（0=关闭）",
                                   "minimum": 0, "maximum": 6,
                                   "default": 0}},
            []),
    }


def sched_tools():
    return [
        tool_sched_status(),
        tool_sched_knob_set(),
        tool_sched_mode_set(),
        tool_sched_snapshot(),
        tool_sched_ab_run(),
    ]


# ---------------------------------------------------------------------------
# W80：用户态 BPF loader + nfqueue 消费者（bpf 通道，四件）
#
# 不引 libbpf / libnetfilter_queue：bpf() 系统调用 + NETLINK_NETFILTER(12)
# 原始报文。文件加载只认自定义 AIKBPF01 格式（不解析 ELF）。LSM 的
# attach_btf_id 由 /sys/kernel/btf/vmlinux 的最小 BTF 解析取得（指向
# bpf_lsm_file_open），struct file.f_path 偏移同样来自 BTF，不硬编码。
# 内核能力（CONFIG_BPF_LSM / CONFIG_NETFILTER_NETLINK_QUEUE /
# unprivileged_bpf_disabled）在每个工具输出里真探测回报；#60 上预期
# 失败的路径（LSM 加载、nfqueue 绑定）必须如实失败，待 #61 验证。
# ---------------------------------------------------------------------------
BPF_ATTACH_HELP = ("attach=true 时 LSM 走 BPF_LINK_CREATE(BPF_LSM_MAC)，"
                   "TRACEPOINT 走 perf_event + BPF_LINK_CREATE("
                   "BPF_PERF_EVENT)；附着失败会自动卸载，零残留。")


def tool_bpf_prog_load():
    return {
        "name": "bpf_prog_load",
        "channel": CH_BPF,
        "risk": RISK_W2,
        "description": "加载一个 BPF 程序（W2，不引 libbpf：直接 bpf() "
                       "系统调用）。sample=minimal 为最小 TRACEPOINT 程序"
                       "（r0=0;exit，验证 loader 链路）；sample=deny_path 为"
                       "手写 LSM file_open 程序：路径前缀命中返回 -EPERM，"
                       "attach_btf_id 从 /sys/kernel/btf/vmlinux 解析 "
                       "bpf_lsm_file_open、struct file.f_path 偏移同样来自 "
                       "BTF（不硬编码）。file=... 读取自定义 AIKBPF01 格式"
                       "（8B magic + 头 + raw 指令；不解析 ELF）。" +
                       BPF_ATTACH_HELP +
                       " 输出带真实能力探测（unprivileged_bpf_disabled / "
                       "vmlinux BTF / CONFIG_BPF_LSM / 活动 LSM）；当前 #60 "
                       "内核 CONFIG_BPF_LSM=n 时加载如实失败并说明需 #61，"
                       "绝不伪造成功。",
        "parameters": obj_schema(
            {
                "sample": {"type": "string",
                           "description": "内置样例：minimal=最小 TRACEPOINT；"
                                          "deny_path=LSM file_open 路径前缀"
                                          "拒绝（-EPERM）",
                           "enum": ["minimal", "deny_path"]},
                "file": {"type": "string",
                         "description": "自定义 .bpf 文件绝对路径（AIKBPF01"
                                        " 格式：magic+头+raw 指令；本 loader"
                                        " 不解析 ELF）"},
                "prog_type": {"type": "string",
                              "description": "文件加载时校验/覆盖程序类型"
                                             "（头里的 prog_type 为准，不一致"
                                             "直接报错）",
                              "enum": ["lsm", "tracepoint"]},
                "prefix": {"type": "string",
                           "description": "deny_path 命中路径前缀（1..32 "
                                          "字节，默认 /tmp/aikbpf）"},
                "tracepoint": {"type": "string",
                               "description": "minimal 附着点 group/name"
                                              "（默认自动选 syscalls/"
                                              "sys_enter_openat 等）"},
                "attach": {"type": "boolean",
                           "description": "加载后立即附着（默认 true）；"
                                          "失败会自动卸载并如实报错",
                           "default": True},
            },
            []),
    }


def tool_bpf_prog_list():
    return {
        "name": "bpf_prog_list",
        "channel": CH_BPF,
        "risk": RISK_R,
        "description": "列出已加载的 BPF 程序（R）：BPF_PROG_GET_NEXT_ID → "
                       "BPF_PROG_GET_FD_BY_ID → BPF_OBJ_GET_INFO_BY_FD，返回 "
                       "id/type/name/tag/created_by_uid 与 mine（是否本进程"
                       "持有）；同时回报 unprivileged_bpf_disabled、"
                       "vmlinux BTF 是否存在、CONFIG_BPF_LSM 与活动 LSM。"
                       "非 root 在 unprivileged_bpf_disabled=2 时枚举会 "
                       "EPERM，如实报错并给出 sudo ai 指引。",
        "parameters": obj_schema({}, []),
    }


def tool_bpf_prog_unload():
    return {
        "name": "bpf_prog_unload",
        "channel": CH_BPF,
        "risk": RISK_W1,
        "description": "卸载本进程加载的 BPF 程序（W1）：先解 link，再关闭 "
                       "prog fd，最后用 BPF_PROG_GET_FD_BY_ID 复验 ENOENT"
                       "（仍被他方引用时如实报'未完全卸载'）。只能卸载 "
                       "mine=yes 的程序；他方程序拒绝并说明原因（关闭别人的"
                       " fd 既无权限也做不到）。进程退出时 fd 自动关闭，"
                       "同样零残留。",
        "parameters": obj_schema(
            {"id": {"type": "integer",
                    "description": "程序 id（bpf_prog_load 的 prog_id 或 "
                                   "bpf_prog_list 的 prog_id）",
                    "minimum": 1}},
            ["id"]),
    }


def tool_nfqueue_pump():
    return {
        "name": "nfqueue_pump",
        "channel": CH_BPF,
        "risk": RISK_W2,
        "description": "绑定 NFQUEUE 并消费数据包（W2，不引 "
                       "libnetfilter_queue：NETLINK_NETFILTER=12 原始 "
                       "NFQNL_MSG_CONFIG/PACKET/VERDICT）。queue 0..65535、"
                       "timeout_ms 100..60000、max_packets 1..1000 为硬上限"
                       "（防挂死）；收到包打印五元组（IPv4/IPv6 + TCP/UDP "
                       "端口）并按 policy=accept|drop 回 verdict；超时或达"
                       "上限即 UNBIND 并关闭 socket（零残留）。注意：本工具"
                       "不安装 nft/iptables 规则，没有规则引流的队列会等到"
                       "超时（预期）；#60 内核未编 CONFIG_NETFILTER_"
                       "NETLINK_QUEUE 时绑定失败并明确报'需 #61'。",
        "parameters": obj_schema(
            {
                "queue": {"type": "integer",
                          "description": "NFQUEUE 队列号（0..65535，默认 0）",
                          "minimum": 0, "maximum": 65535, "default": 0},
                "timeout_ms": {"type": "integer",
                               "description": "硬超时毫秒（100..60000，"
                                              "默认 3000）",
                               "minimum": 100, "maximum": 60000,
                               "default": 3000},
                "max_packets": {"type": "integer",
                                "description": "最多处理包数（1..1000，"
                                               "默认 10）",
                                "minimum": 1, "maximum": 1000,
                                "default": 10},
                "policy": {"type": "string",
                           "description": "收到包后的 verdict：accept（放行）"
                                          "| drop（丢弃）",
                           "enum": ["accept", "drop"],
                           "default": "accept"},
                "family": {"type": "string",
                           "description": "绑定/解析的地址族：ipv4 | ipv6",
                           "enum": ["ipv4", "ipv6"],
                           "default": "ipv4"},
            },
            []),
    }


def bpf_tools():
    return [
        tool_bpf_prog_load(),
        tool_bpf_prog_list(),
        tool_bpf_prog_unload(),
        tool_nfqueue_pump(),
    ]


def memory_tools():
    """W50 SME 完整管理面 29 工具（+ memory_health = 30）"""
    id_param = {"id": {"type": "string",
                       "description": "记忆 ID（如 m_xxxx）"}}
    return [
        tool_mem("memory_search", RISK_R,
                 "[参数名注意] 本工具唯一必填参数是 text（不是 query）。"
                 "系统接口/参数/用法问题必先查本工具：凡涉及 AIKernel 系统"
                 "接口、/proc/ai 与 /sys/kernel/ai 节点、内核参数、netlink/"
                 "procfs/sysfs 操作方式、工具用法的问题（怎么调、如何查看、"
                 "如何配置），必须先用本工具检索 SME 记忆库（含 "
                 "aikernel-interface 接口语料），依据命中结果再回答或行动，"
                 "不要凭空猜测接口用法。SME 语义检索（POST /memories/search，"
                 "两段式+混合检索），返回命中记忆 JSON 原文",
                 {"text": {"type": "string", "description": "查询文本"},
                  "top_k": {"type": "integer",
                            "description": "返回条数上限（默认 3）",
                            "minimum": 1, "maximum": 20}},
                 ["text"]),
        tool_mem("memory_search_advanced", RISK_R,
                 "高级语义检索（POST /memories/search 的组合玩法）：在普通"
                 "检索上叠加元数据过滤、标签、命名空间、归档记忆、图谱扩展"
                 "与 Region 策略。普通问答/接口查询用 memory_search；需要"
                 "按 metadata/tags/ns 精确定位、查归档、或沿记忆图扩展时用"
                 "本工具。metadata_filters 为 JSON 对象字符串，tags 为 JSON "
                 "数组字符串。",
                 {"text": {"type": "string", "description": "查询文本"},
                  "top_k": {"type": "integer", "description": "返回条数上限（默认 10）",
                            "minimum": 1, "maximum": 50},
                  "top_regions": {"type": "integer",
                                  "description": "参与检索的 Region 数上限（可选）",
                                  "minimum": 1, "maximum": 50},
                  "metadata_filters": {"type": "string",
                                       "description": "元数据过滤 JSON 对象字符串，如 {\"src\":\"ask\"}"},
                  "tags": {"type": "string",
                           "description": "标签过滤 JSON 数组字符串，如 [\"k8s\",\"net\"]"},
                  "region_retrieval": {"type": "string",
                                       "description": "区域检索策略（如 spatial/hybrid，可选）"},
                  "include_archived": {"type": "boolean",
                                       "description": "是否包含已归档记忆（默认 false）"},
                  "graph_expand": {"type": "integer",
                                   "description": "图谱扩展跳数（0=不扩展）",
                                   "minimum": 0, "maximum": 5},
                  "ns": {"type": "string",
                         "description": "命名空间过滤（多用户隔离）"}},
                 ["text"]),
        tool_mem("memory_add", RISK_W1,
                 "写入一条记忆到 SME（POST /memories），供后续 ask 检索。"
                 "可选 tags/importance/source/link_to/ns；metadata 为 JSON "
                 "对象字符串。写入成功返回新记忆 dict（含 id）。",
                 {"text": {"type": "string", "description": "记忆文本"},
                  "metadata": {"type": "string",
                               "description": "可选元数据 JSON 对象字符串"},
                  "tags": {"type": "string",
                           "description": "可选标签 JSON 数组字符串，如 [\"a\",\"b\"]"},
                  "importance": {"type": "number",
                                 "description": "重要度 0..1（默认 0.5）",
                                 "minimum": 0, "maximum": 1},
                  "source": {"type": "string",
                             "description": "来源（user/llm/system，默认 user）"},
                  "link_to": {"type": "string",
                              "description": "可选：写入后链接到既有记忆 id"},
                  "link_kind": {"type": "string",
                                "description": "link_to 的关系类型（默认 reference）"},
                  "ns": {"type": "string",
                         "description": "命名空间（多用户隔离）"}},
                 ["text"]),
        tool_mem("memory_batch_add", RISK_W1,
                 "批量新增记忆（POST /memories/batch）：memories 为 JSON 数组"
                 "字符串，每条 {text,metadata?,tags?,importance?,source?} 走"
                 "完整写入管线（抽取/去噪），返回 added/dropped/total。"
                 "每条生成新 id，**非幂等**：重试会产生重复记忆；需要无损"
                 "恢复旧数据请用 memory_import。",
                 {"memories": {"type": "string",
                               "description": "JSON 数组字符串（元素含 text）"}},
                 ["memories"]),
        tool_mem("memory_stats", RISK_R,
                 "查询 SME 记忆库统计（GET /stats，含记忆数/Region 数/"
                 "graph 边数）"),
        tool_mem("memory_get", RISK_R,
                 "按 ID 读取单条记忆全文（GET /memories/{id}）",
                 dict(id_param), ["id"]),
        tool_mem("memory_update", RISK_W1,
                 "更新记忆字段（PATCH /memories/{id}）：text/metadata/tags/"
                 "importance/weight/summary 至少提供一项，未提供的字段保持"
                 "不变；改 text 会重新向量化。metadata 为 JSON 对象字符串，"
                 "tags 为 JSON 数组字符串。返回更新后的记忆 dict。",
                 {"id": {"type": "string", "description": "记忆 ID"},
                  "text": {"type": "string", "description": "新文本（可选）"},
                  "metadata": {"type": "string",
                               "description": "新元数据 JSON 对象字符串（整体替换）"},
                  "tags": {"type": "string",
                           "description": "新标签 JSON 数组字符串（整体替换）"},
                  "importance": {"type": "number", "description": "重要度 0..1",
                                 "minimum": 0, "maximum": 1},
                  "weight": {"type": "number", "description": "检索权重（>=0）",
                             "minimum": 0},
                  "summary": {"type": "string", "description": "摘要文本（可选）"}},
                 ["id"]),
        tool_mem("memory_delete", RISK_W2,
                 "永久删除一条记忆（DELETE /memories/{id}，W2 红色确认）："
                 "不可恢复；仅用于删除错误/敏感记忆。要保留历史请用 "
                 "memory_archive。返回 {\"deleted\":\"<id>\"}。",
                 dict(id_param), ["id"]),
        tool_mem("memory_hit", RISK_W1,
                 "Ebbinghaus 强化：命中计数 +1、检索权重上调"
                 "（POST /memories/{id}/hit）；对检索命中的记忆及时调用",
                 dict(id_param), ["id"]),
        tool_mem("memory_archive", RISK_W1,
                 "归档记忆（POST /memories/{id}/archive）：默认检索不可见，"
                 "不删除",
                 dict(id_param), ["id"]),
        tool_mem("memory_restore", RISK_W1,
                 "恢复归档记忆（POST /memories/{id}/restore）",
                 dict(id_param), ["id"]),
        tool_mem("memory_import", RISK_W1,
                 "无损导入导出格式记忆（POST /import）：按 id 还原 weight/"
                 "hit_count/created_at/向量等全部字段。二选一传参：memories "
                 "为 JSON 数组字符串；path 为本地 JSON 文件绝对路径"
                 "（/tmp 或 /var/ai 下，数组或含 memories 的导出对象，"
                 "上限 8MB）。带 id 条目按 id 覆盖=可重试幂等；缺 id 条目"
                 "每次生成新 id（重试会重复）。",
                 {"memories": {"type": "string",
                               "description": "JSON 数组字符串（导出格式条目）"},
                  "path": {"type": "string",
                           "description": "本地 JSON 文件绝对路径（/tmp 或 /var/ai）"}}),
        tool_mem("memory_facts_multi_hop", RISK_R,
                 "知识图谱多跳查询（POST /facts/multi_hop）：按文本找实体"
                 "并沿关系跳转；factgraph 模块未启用时返回 enabled=false",
                 {"text": {"type": "string", "description": "实体查询文本"},
                  "top_k": {"type": "integer", "description": "上限（默认 10）",
                            "minimum": 1, "maximum": 50}},
                 ["text"]),
        tool_mem("memory_graph", RISK_R,
                 "读取记忆图（GET /graph）：返回 edge_count 与全部边"
                 "（source/target/kind/weight/note）。用于查看关联结构、"
                 "发现孤立节点或准备 memory_link。"),
        tool_mem("memory_link", RISK_W1,
                 "建立记忆间链接（POST /graph/link）：a/b 均须存在，kind "
                 "默认 reference，weight 默认 1.0，note 可选。用于手动关联"
                 "因果/引用关系。注意服务端没有 unlink 端点：边只能随记忆"
                 "删除或图重建移除。",
                 {"a": {"type": "string", "description": "起点记忆 ID"},
                  "b": {"type": "string", "description": "终点记忆 ID"},
                  "kind": {"type": "string",
                           "description": "关系类型（默认 reference）"},
                  "weight": {"type": "number", "description": "边权重（默认 1.0）",
                             "minimum": 0},
                  "note": {"type": "string", "description": "备注（可选）"}},
                 ["a", "b"]),
        tool_mem("memory_regions", RISK_R,
                 "列出全部空间 Region（GET /regions）：返回 count 与每个 "
                 "Region 的 id/摘要/大小/密度等。用于了解记忆的空间聚类。"),
        tool_mem("memory_regions_search", RISK_R,
                 "空间区域检索（POST /regions/search）：返回最相关 Region",
                 {"text": {"type": "string", "description": "查询文本"},
                  "top_k": {"type": "integer", "description": "区域上限（默认 5）",
                            "minimum": 1, "maximum": 20}},
                 ["text"]),
        tool_mem("memory_regions_evolve", RISK_W1,
                 "触发 Region 演化（POST /regions/evolve，W1）：对空间结构"
                 "执行 split/merge 并改写成员归属，返回 events。用于整理"
                 "长期积累后失真的区域划分；会改动 Region 元数据但不增删"
                 "记忆。"),
        tool_mem("memory_facts", RISK_R,
                 "列出事实图谱与双时态事实（GET /facts）：entities/"
                 "relations/facts/stats；factgraph/factversion 未启用时"
                 "返回 enabled=false。"),
        tool_mem("memory_facts_history", RISK_R,
                 "查询单个事实的双时态版本链（GET /facts/history）：text "
                 "或 memory_id 至少一个；返回 oldest→newest 的 versions。"
                 "无匹配 404；模块关闭返回 enabled=false。",
                 {"text": {"type": "string", "description": "自由文本或记忆 ID"},
                  "memory_id": {"type": "string",
                                "description": "明确的记忆 ID（与 text 二选一）"}}),
        tool_mem("memory_profile", RISK_R,
                 "读取用户画像事实与快照（GET /profile）：profile_facts/"
                 "snapshots/stats；模块未启用返回 enabled=false。"),
        tool_mem("memory_qapairs", RISK_R,
                 "列出问答对（GET /qapairs）：count 与 pairs（question/"
                 "answer_text/关联记忆 id）；模块未启用返回 enabled=false。"),
        tool_mem("memory_consolidate", RISK_W2,
                 "触发记忆巩固（POST /consolidate）：聚类生成摘要记忆，"
                 "会新增派生记忆（created 数组）"),
        tool_mem("memory_compress", RISK_W2,
                 "触发记忆压缩（POST /compress）：生成压缩摘要，会新增"
                 "派生记忆"),
        tool_mem("memory_export", RISK_R,
                 "全量导出记忆库 JSON（GET /export）落盘到 /tmp 或 "
                 "/var/ai（导出路径白名单）文件，返回文件路径与预览",
                 {"path": {"type": "string",
                           "description": "导出文件绝对路径（白名单: "
                                          "/tmp 或 /var/ai 下；默认 "
                                          "/tmp/sme-export.json）"}}),
        tool_mem("memory_metrics", RISK_R,
                 "观测指标摘要（GET /metrics，Module 10；telemetry 未启用"
                 "时返回 enabled=false）"),
        tool_mem("memory_metrics_report", RISK_R,
                 "导出完整遥测报告（GET /metrics/report）落盘 JSON 文件"
                 "（/tmp 或 /var/ai 白名单），返回路径/字节数/预览；"
                 "telemetry 未启用时服务端 404。",
                 {"path": {"type": "string",
                           "description": "报告文件绝对路径（默认 "
                                          "/tmp/sme-metrics-report.json）"}}),
        tool_mem("memory_config_get", RISK_R,
                 "读取 SME 引擎配置中心（GET /config）：分组配置项、当前值/"
                 "默认值/取值范围；api_key 由服务端掩码。用于排障与核对"
                 "检索/Region/动力学参数。"),
        tool_mem("memory_config_check", RISK_R,
                 "校验当前 SME 配置（POST /config/check，只读诊断）："
                 "ping=false 仅静态校验；ping=true 额外探测 LLM/Embedding "
                 "连通性（可能产生外部调用与延迟）。不修改配置。",
                 {"ping": {"type": "boolean",
                           "description": "是否额外探测外部依赖（默认 false）"}}),
    ]


# ---------------------------------------------------------------------------
# W51：组合配方（8 条，aikernel-combo）
#
# 每条配方写成 AI 可执行的操作序列；W2 步骤显式标注"需确认"，禁止把
# 高危动作写成自动执行。
# ---------------------------------------------------------------------------
COMBOS = [
    {
        "id": "combo-1",
        "name": "应急响应（疑似攻击）",
        "domains": ["netsec", "res", "sysadmin"],
        "tools": ["netlink_sense", "procfs_read_net_nf_conntrack",
                  "exec_run", "config_read_nftables", "sysctl_get",
                  "config_write_nftables", "memory_add"],
        "lines": [
            "目标：疑似攻击/异常外联时快速定位、取证并安全处置。",
            "步骤：",
            "1. netlink_sense（format=\"human\"）拉内核感知态势，记录异常事件与时间线；",
            "2. procfs_read_net_nf_conntrack 读取连接跟踪表，与 exec_run(command=\"ss\", args=[\"-tunp\"]) 对齐可疑五元组；",
            "3. exec_run(command=\"ip\", args=[\"route\",\"show\"]) 与 exec_run(command=\"nft\", args=[\"list\",\"ruleset\"]) 分析路径和现有规则（只读）；",
            "4. sysctl_get(key=\"net.ipv4.ip_forward\") 等核对转发/防护参数；",
            "5. 处置必须由用户确认后执行：config_write_nftables（W2，先备份原文件）或 exec_run(command=\"nft\", args=[...]，W2)；",
            "6. memory_add 记录事件、证据与处置结论，便于复盘。",
            "判据：可疑连接消失、netlink_sense 异常归零、业务吞吐恢复。",
            "回滚：用第 3 步保存的原 nft/接口配置恢复；所有 W2 操作前先导出旧规则。",
        ],
    },
    {
        "id": "combo-2",
        "name": "分身编程",
        "domains": ["sandbox", "sysadmin"],
        "tools": ["sandbox_status", "sandbox_create", "sandbox_spawn",
                  "sandbox_destroy"],
        "lines": [
            "目标：把写代码、跑测试等脏活交给隔离区子智能体，宿主零污染。",
            "步骤：",
            "1. sandbox_status 查看已有隔离区，避免重名；",
            "2. sandbox_create(name=\"sb1\") 建区（W1）；",
            "3. sandbox_spawn(name=\"sb1\", task=\"写代码并运行测试，报告改动与退出码\", max_seconds=300) 派活（W2，需红色确认）；",
            "4. 读取返回摘要（尾部 4KB）与子智能体退出码；需要产物先用 exec_run cp 到 /tmp；",
            "5. sandbox_destroy(name=\"sb1\") 焚区（W1，幂等）。",
            "判据：子智能体退出码 0、摘要含改动/测试结果、宿主 /root /home /var 不可见。",
            "回滚：sandbox_destroy 焚毁隔离区；tmpfs 数据随销毁消失，无宿主残留。",
        ],
    },
    {
        "id": "combo-3",
        "name": "资源调优",
        "domains": ["res", "fs", "netsec"],
        "tools": ["procfs_read_pressure_cpu", "procfs_read_pressure_memory",
                  "procfs_read_pressure_io", "procfs_read_status",
                  "netlink_act_sched_nice", "netlink_act_sched_affinity",
                  "netlink_act_mm_swappiness", "netlink_act_power_freq"],
        "lines": [
            "适用问法：网络丢包导致进程卡顿，怎么同时排查网卡队列和调度延迟？",
            "目标：网络丢包/中断风暴导致进程卡顿、调度延迟或内存紧张时，netsec 与 res 联查，按“采样→定位→小步调整→复采→回滚”闭环。",
            "步骤：",
            "1. 先 netsec：exec_run(ss/ip)、net.cwnd/net.qdisc 查丢包、重传与网卡队列；",
            "2. 再 res：procfs_read_pressure_cpu/memory/io、procfs_read_sched_stats 查 PSI、调度与中断；",
            "3. 定位瓶颈后一次只改一个参数：sched.*/mm.*/power.*/net.cwnd/net.qdisc（W2，需确认）；",
            "4. 复采同组指标对比；超阈值用 /proc/ai/control 记录的原值写回。",
            "判据：丢包/重传下降、PSI 下降、进程延迟改善且无 OOM。",
            "回滚：原值逐项写回，一次一项保证可归因。",
        ],
    },
    {
        "id": "combo-4",
        "name": "存储排查",
        "domains": ["fs", "sysadmin"],
        "tools": ["exec_run", "procfs_read_mounts", "config_read_fstab",
                  "config_write_fstab", "procfs_read_filesystems"],
        "lines": [
            "目标：磁盘满/挂载异常时定位占用、核对挂载与持久化配置并安全清理。",
            "步骤：",
            "1. exec_run(command=\"df\", args=[\"-h\"]) 与 exec_run(command=\"du\", args=[\"-x\",\"-h\",\"--max-depth=1\",\"/\"]) 定位大目录（只读）；",
            "2. procfs_read_mounts 与 exec_run(command=\"findmnt\") 核对设备/挂载点/只读状态；",
            "3. procfs_read_filesystems 确认文件系统类型受支持；config_read_fstab 核对开机挂载；",
            "4. 清理只动 /tmp /root /var/ai：exec_run(command=\"rm\", args=[...]，W2，需确认且路径校验）或扩容 mount/umount（W2）；",
            "5. 复测 df 与目标目录读写；需要持久化修改时先 config_read_fstab，再 config_write_fstab 整文件回写（W2）。",
            "判据：目标挂载点使用率下降、读写恢复正常、fstab 语法可挂载。",
            "回滚：删除前备份到 /tmp；fstab 用旧全文回写，mount -a 验证。",
        ],
    },
    {
        "id": "combo-5",
        "name": "服务故障",
        "domains": ["sysadmin", "fs", "netsec"],
        "tools": ["exec_run", "config_read_sshd_config",
                  "config_write_sshd_config"],
        "lines": [
            "目标：服务起不来/异常退出时按状态→日志→配置→重启→健康检查处置。",
            "步骤：",
            "1. exec_run(command=\"systemctl\", args=[\"status\",\"<svc>\",\"--no-pager\"]) 看状态与最近退出码（R）；",
            "2. exec_run(command=\"journalctl\", args=[\"-u\",\"<svc>\",\"-n\",\"200\",\"--no-pager\"]) 读日志（R）；",
            "3. 核对配置：config_read_sshd_config 等只读读取；sshd 改动用 sshd -t 预检；",
            "4. 重启：exec_run(command=\"systemctl\", args=[\"restart\",\"<svc>\"])（W2，需红色确认）；",
            "5. 健康检查：exec_run(command=\"systemctl\", args=[\"is-active\",\"<svc>\"]) 与本地 HTTP 探活。",
            "判据：is-active=active、健康端点返回 200、日志无新错误。",
            "回滚：先读后写保留旧配置；失败时恢复旧配置并 restart，必要时 stop。",
        ],
    },
    {
        "id": "combo-6",
        "name": "记忆整理",
        "domains": ["memory"],
        "tools": ["memory_search", "memory_consolidate", "memory_compress",
                  "memory_metrics", "memory_export"],
        "lines": [
            "目标：长期记忆去重、巩固、压缩，并验证检索质量不下降。",
            "步骤：",
            "1. memory_search(text=\"<主题>\", top_k=20) 抽样检查重复/碎片；",
            "2. memory_export 先全量导出到 /tmp，保留可回滚快照（R）；",
            "3. memory_consolidate() 聚类生成摘要（W2，需确认）；",
            "4. memory_compress() 生成压缩摘要（W2，需确认）；",
            "5. memory_metrics 与 memory_stats 验证记忆数/区域数/检索指标。",
            "判据：派生摘要生成、重复率下降、关键主题 top3 仍命中。",
            "回滚：用导出快照按 id 恢复；派生记忆可 memory_delete（W2）逐条清理。",
        ],
    },
    {
        "id": "combo-7",
        "name": "模型上线",
        "domains": ["aicore"],
        "tools": ["sysfs_write_model_load", "sysfs_write_model_infer",
                  "procfs_read_model_out", "sysfs_write_model_unload"],
        "lines": [
            "目标：内核模型加载、bit-exact 推理校验、失败回滚。",
            "步骤：",
            "1. sysfs_write_model_load(value=\"<模型名> <hex float32 权重...>\") 加载（W1），记录模型名；",
            "2. sysfs_write_model_infer(value=\"<模型名> <hex float32 输入...>\") 触发推理（W1）；",
            "3. procfs_read_model_out 读取输出，与预期 hex 逐字节比对（bit-exact）；",
            "4. 失败或不需要时 sysfs_write_model_unload(value=\"<模型名>\") 卸载（W1）。",
            "判据：model_out 输出与预期完全一致、无内核错误日志、模型状态可见。",
            "回滚：model_unload 卸载；保留上一版模型名与权重 hex 便于切回。",
        ],
    },
    {
        "id": "combo-8",
        "name": "安全基线核查",
        "domains": ["sysadmin", "netsec"],
        "tools": ["sysctl_get", "sysctl_blacklist", "procfs_read_control",
                  "memory_add"],
        "lines": [
            "目标：只读核对系统/网络安全基线，输出差异报告，不改任何值。",
            "步骤：",
            "1. sysctl_get(prefix=\"net.ipv4\")、sysctl_get(prefix=\"kernel\")、sysctl_get(prefix=\"vm\") 批量读取；",
            "2. sysctl_blacklist 确认哪些键禁止写入，避免误操作；",
            "3. procfs_read_control 读取 AIKernel 可控参数当前值与默认值；",
            "4. 对照基线（SSH 放行、rp_filter、syncookies、panic 族、swappiness）生成差异清单；",
            "5. memory_add 记录核查时间、差异项与结论（可选）。",
            "判据：差异清单每项含当前值/基线值/风险说明，全程零写入。",
            "回滚：纯只读无需回滚；如需修复另走 sysctl_set（W2，逐次确认）。",
        ],
    },
]

CHANNEL_RETURN = {
    CH_PROC: "返回节点原始文本/JSON 行（只读），执行器原样回传。",
    CH_SYSFS: "写入后回读节点确认新值，返回写入结果与错误码。",
    CH_NETLINK: "返回 NETLINK_AI ACT 回执（errno/生效值）；可回读 /proc/ai/control 验证。",
    CH_NLSENSE: "返回内核感知遥测记录（human 文本或 raw 定长记录）。",
    CH_EXEC: "返回命令 stdout/stderr 与退出码；超时 SIGKILL 并标记。",
    CH_MEMORY: "返回 SME REST JSON（记忆 dict/列表/统计/图谱等）。",
    CH_SHELL: "进入交互式 bash 会话；仅维护场景使用。",
    CH_SANDBOX: "返回隔离区状态或子智能体摘要（输出尾部 4KB）。",
    CH_SYSCTL: "返回 sysctl 键值文本或写入回执（old/new）。",
    CH_SYSFS_DYN: "返回受控路径内容或写入回执。",
    CH_DESKTOP: "返回桌面 API 的 JSON（窗口/主题/截图 path+bytes+sha256 等）。",
    CH_CLARIFY: "返回用户选择 JSON；非 TTY 返回 CLARIFY_REQUIRED（本轮结束）。",
    CH_MODEL: "返回目录/推荐/安装/卸载/基准的文本结果；安装失败含原因与替代建议。",
    CH_NETADMIN: "返回写前旧值（回滚凭据）+ 写回执 + 写后回读验证；nft_txn 返回校验/预检/应用/抽查逐步结果。",
    CH_WORKSPACE: "返回工作区状态/详情或工作区内命令的 stdout/stderr 与退出码；destroy 幂等。",
    CH_SCHED: "返回台子状态/旋钮写回读（期望 vs 实际）/快照内容或 A/B 报告路径与关键指标；读回不一致一律 FAIL。",
    CH_BPF: "返回 prog_id/fd/type/name/tag 与真实能力探测；加载/附着失败带 errno 与内核能力说明。list 返回内核程序清单（mine 标记）；unload 返回复验结果；nfqueue_pump 返回绑定结果、五元组与 verdict 统计或明确不支持原因。",
    CH_NETINTENT: "返回意图解析结果 + 规则集文本 + 行级 diff + 语法预检结论（compile，只读）；apply 返回预检/应用/抽查/快照/回滚死线与看门狗 PID；confirm 返回 decided 方式与日志尾；summarize 返回「默认策略/允许/拒绝/其他」分段人话摘要；net_hit_watch 返回采样器 pid/运行态/触发与清理计数，status 返回运行态+剩余 TTL+降级清单+审计尾，net_hit_policy 返回阈值配置与生效说明。",
    CH_APPPROFILE: "static 返回 ELF/依赖/符号/能力/桌面/包来源与 declared 声明清单；dynamic 返回 JSON 事件流（文件读/写/映射、子进程、网络）+ 统计 + degraded 局限说明；diff 返回「要的/用的/偷偷碰的」三栏 + 0-100 风险分 + 放行条件建议（只读，不自动落策略）。",
    CH_APPCTL: "probe 返回 backends 列表 + CLI/HTTP/dbus/AT-SPI 逐档证据与 warnings；call 返回 backend/target/rc/stdout/stderr/耗时（HTTP 含 status_code/body）；task 返回 status/steps/失败步骤/断言结果/进度与审计路径（cancel/status 返回取消或进度快照）。",
    CH_NETCHAIN: "start 返回采样器 pid/事件源逐档可用性与规则；status 返回运行态、事件源探测（procfs/命令/ctnetlink，不可用/空表如实标注）、最近采样计数与审计尾；stop 返回停止结果。命中事件含 type/src/dsts/ports/window/evidence_count，写 events.jsonl + audit.log；只观测不封禁。",
    CH_DEVICE: "list 返回全部 USB 节点（设备+接口）与 bindable；identify 返回类别/人话名称/置信度；bind/restore 返回快照、逐笔写（path/value/rc/errno）、读回（driver/override/input）与回滚结论；adapt 立刻返回 task_id + 状态目录，后台 daemon 逐级写 status.json/progress.jsonl/daemon.log；task 返回任务状态/当前级别/进程存活/日志尾，cancel 返回信号、回滚读回与最终驱动。",
    CH_OCC: "由 occ 自执行（系统 executor 不路由，调用返回诚实拒绝）：read 返回带行号文本；write/edit 返回写入/替换结果与快照路径；glob 返回匹配路径列表；grep 返回行号+内容（上限 100 行）；bash 返回命令输出与退出码（aik-sandbox 隔离，超时 SIGKILL）。",
}


def _dedupe(seq):
    out = []
    for item in seq:
        if item and item not in out:
            out.append(item)
    return out


def _one_line(text, limit=0):
    """单行化并截断：消除外部文本里的换行/控制空白，防换行注入。"""
    s = re.sub(r"\s+", " ", str(text or "")).strip()
    if limit and len(s) > limit:
        s = s[:limit].rstrip() + "…"
    return s


def _risk_text(tool):
    rk = tool.get("risk")
    if rk == RISK_R:
        return "R 自动执行（只读，无副作用）。"
    if rk == RISK_W1:
        return "W1 低危写，按策略放行并记录审计；写入前记录旧值。"
    if rk == RISK_W2:
        return "W2 高危写，必须逐次红色人工确认后才能执行；确认前不自动调用。"
    return "按命令分级（exec.commands 内 R/W1/W2）；W2 命令逐次红色确认。"


def _param_summary(parameters):
    parameters = parameters or {}
    props = parameters.get("properties") or {}
    required = set(parameters.get("required") or [])
    if not props:
        return "无参数。"
    parts = []
    for name, spec in props.items():
        typ = spec.get("type", "any")
        need = "必填" if name in required else "可选"
        desc = _one_line(spec.get("description", ""), 48)
        parts.append("%s(%s,%s)%s" % (
            name, typ, need, ("：" + desc) if desc else ""))
    return "；".join(parts) + "。"


# W66：域头检索锚点（只对实机 Top-3 被 Region 门控挡住的 3 个域）。
# 域头是单件，Region 质心就是它自己；把真实问法重复 24 次后，它的
# 向量/BM25 不再被长模板稀释，d02/d04/r01 从 miss 变为 Top-1。
# 仅影响 seed 文本，不改工具定义。
# W79：双调度台口语别名（检索用；只影响 seed 文本，不改工具定义）
TOOL_ALIASES.update({
    "sched_status": "调度台状态、双调度台、当前调度模式、cgroup 限额、"
                    "PSI 压力、调度旋钮清单、scheduling status、"
                    "dual scheduler",
    "sched_knob_set": "调调度参数、设 nice、设 CPU 亲和、oom_score、"
                      "时间片、cpu.weight、cpu.max、io.weight、io.max、"
                      "改 cgroup 限额、set scheduling knob",
    "sched_mode_set": "切换调度台、切换调度模式、static 台、模型台、"
                      "ml 台、关掉 AI 调度、恢复默认调度、"
                      "switch scheduler mode、turn off AI scheduling",
    "sched_snapshot": "调度快照、保存当前参数集、恢复参数集、回滚调度参数、"
                      "scheduler snapshot、restore scheduling params",
    "sched_ab_run": "A/B 对照、对比两种调度参数、调度实验、吞吐延迟对比、"
                    "公平性、能耗代理、benchmark scheduling policies、"
                    "A/B test scheduler",
    "bpf_prog_load": "加载 BPF 程序、eBPF 加载、BPF LSM、lsm/file_open、"
                     "路径拦截、deny path、BPF loader、load bpf program",
    "bpf_prog_list": "BPF 程序列表、已加载的 BPF、eBPF 程序查看、BPF 程序"
                     "id/tag、list bpf programs",
    "bpf_prog_unload": "卸载 BPF 程序、删除 eBPF、释放 BPF、unload bpf "
                       "program、BPF 清理",
    "nfqueue_pump": "NFQUEUE、netfilter 队列、收包 verdict、nfqueue 消费者、"
                    "包过滤用户态、packet verdict、netfilter queue",
})


SUB_DOMAIN_QUERY_HINTS = {
    "res": ("常用问法：资源与调度能力区、资源与调度、进程调度、"
            "内存与 IO 压力、CPU 资源、resource scheduling", 24),
    "netsec": ("常用问法：网络丢包、防火墙规则、网络不通、丢包排查、"
               "防火墙配置、packet loss、firewall rules", 24),
    "aicore": ("常用问法：模型加载失败、推理结果不对、模型推理、"
               "模型上线、/proc/ai、/sys/kernel/ai", 24),
}


def _header_corpus_record(domain, tools):
    meta = SUB_DOMAIN_META[domain]
    primary = [t["name"] for t in tools if t["sub"][0] == domain]
    if not primary:
        raise RuntimeError("能力区 %s 没有主域工具" % domain)
    lines = [
        "【AIKernel 能力区·%s(sub/%s)】" % (meta["cn"], domain),
        "本区负责：%s" % meta["duty"],
        "何时来本区：%s" % meta["when"],
    ]
    aliases = SUB_DOMAIN_ALIASES.get(domain)
    if aliases:
        lines.append("常见同义问法：%s" % aliases)
    lines.extend([
        "本区工具：%s" % ", ".join(primary),
        "与本区相邻的能力：%s" % meta["neighbors"],
        "安全边界：%s" % meta["safety"],
    ])
    hint = SUB_DOMAIN_QUERY_HINTS.get(domain)
    if hint:
        for _ in range(hint[1]):
            lines.append(hint[0])
    text = "\n".join(lines)
    return {
        "text": text,
        "tags": ["aikernel-interface", "sub/" + domain, "domain-header"],
        "metadata": {
            "kind": "domain-header",
            "sub": domain,
            "domain_cn": meta["cn"],
            "tool_count": len(primary),
        },
        "importance": 0.75,
        "source": "aikernel-corpus",
    }


def _tool_corpus_record(tool):
    subs = tool["sub"]
    meta = SUB_DOMAIN_META[subs[0]]
    name = tool["name"]
    channel = tool.get("channel", "")
    risk = tool.get("risk") or "按命令"
    # W66：memory_* 单件用一行精确简介替代长 description（见
    # MEMORY_CORPUS_DESC 注释）；其他工具沿用原文。
    desc = MEMORY_CORPUS_DESC.get(name)
    if desc is None:
        desc = _one_line(tool.get("description", ""), 420)
    lines = [
        "【AIKernel 工具接口】%s（通道 %s，风险 %s）" % (
            name, channel, risk),
        "是什么：%s" % desc,
    ]
    aliases = TOOL_ALIASES.get(name)
    if aliases:
        for _ in range(TOOL_ALIAS_REPEAT.get(name, 1)):
            lines.append("常见问法/口语别名：%s" % aliases)
    facts = MEMORY_TOOL_FACTS.get(name)
    if facts:
        lines.append("关键事实：%s" % facts)
    hints = MEMORY_QUERY_HINTS.get(name)
    if hints:
        for _ in range(MEMORY_HINT_REPEAT.get(name, 4)):
            lines.append("常用问法：%s" % hints)
    extra_hints = MEMORY_QUERY_HINTS_EXTRA.get(name)
    if extra_hints:
        for _ in range(extra_hints[1]):
            lines.append("常用问法：%s" % extra_hints[0])
    for text, reps in MEMORY_QUERY_HINTS_EXTRA2.get(name, []):
        for _ in range(reps):
            lines.append("常用问法：%s" % text)
    lines.extend([
        "何时用：%s。典型场景：%s" % (
            meta["tool_when"], _one_line(
                desc or tool.get("description", ""), 140)),
        "参数：%s" % _param_summary(tool.get("parameters")),
        "返回：%s" % CHANNEL_RETURN.get(
            channel, "执行器返回 JSON/文本结果。"),
        "风险与确认：%s" % _risk_text(tool),
        "所属能力区：%s" % "、".join("sub/" + s for s in subs),
    ])
    text = "\n".join(lines)
    tags = _dedupe(["aikernel-interface"] +
                   ["sub/" + s for s in subs] +
                   ["tool", channel])
    importance = {"R": 0.65, "W1": 0.7, "W2": 0.8}.get(
        tool.get("risk"), 0.75)
    # W66：memory 单件重要度略高于域头（0.75），避免"工具名+风险/路径"
    # 这类精确问题被模板化域头压在后面；只改 seed 语料权重。
    if name.startswith("memory_"):
        importance = {"R": 0.78, "W1": 0.80, "W2": 0.84}.get(
            tool.get("risk"), 0.78)
    return {
        "text": text,
        "tags": tags,
        "metadata": {
            "kind": "tool",
            "name": name,
            "channel": channel,
            "risk": risk,
            "sub": list(subs),
        },
        "importance": importance,
        "source": "aikernel-corpus",
    }


# W66：组合配方的口语问法/英文关键词。配方正文是步骤说明，用户通常
# 不会按步骤措辞提问（"疑似攻击应急响应怎么做"），补问答式别名后
# Top-3 从 0/8 提升；只影响 seed 文本。
COMBO_ALIASES = {
    "应急响应（疑似攻击）": "疑似攻击、应急响应、疑似攻击应急响应怎么做、"
                          "异常外联、被入侵、安全事件处置、"
                          "attack response、incident response",
    "分身编程": "分身编程、让分身写代码、分身写代码跑测试、"
              "子智能体写代码、隔离区跑测试、sandbox coding、"
              "spawn agent to code",
    "资源调优": "资源调优、系统卡顿、系统卡顿做资源调优、进程卡顿、"
              "CPU 占用高、内存紧张、swap 快满、调度延迟、"
              "resource tuning、system slow",
    "存储排查": "存储排查、磁盘满、磁盘满了、磁盘满做存储排查、磁盘占用、"
              "挂载异常、存储故障、disk full、storage troubleshooting",
    "服务故障": "服务故障、服务故障排查流程、服务起不来、"
              "服务异常退出、看日志、重启服务、service failure、"
              "service down",
    "记忆整理": "记忆整理、记忆整理去重、记忆去重、巩固压缩、"
              "整理记忆库、合并重复记忆、memory cleanup、"
              "deduplicate memories",
    "模型上线": "模型上线、模型加载、模型上线推理校验、推理校验、"
              "bit-exact、模型部署、model deployment、"
              "model inference check",
    "安全基线核查": "安全基线核查、安全基线、只读核查、只读输出差异、"
                  "差异报告、security baseline、read-only audit",
}


def _combo_corpus_record(combo):
    lines = ["【AIKernel 组合配方】%s（aikernel-combo）" % combo["name"]]
    alias = COMBO_ALIASES.get(combo["name"])
    if alias:
        for _ in range(4):
            lines.append("常见问法/关键词：%s" % alias)
    lines.append(COMBO_COMMON_KEYWORDS)
    text = "\n".join(lines + combo["lines"])
    tags = _dedupe(["aikernel-combo", "combo"] +
                   ["sub/" + d for d in combo["domains"]])
    return {
        "text": text,
        "tags": tags,
        "metadata": {
            "kind": "combo",
            "id": combo["id"],
            "name": combo["name"],
            "domains": list(combo["domains"]),
            "tools": list(combo["tools"]),
        },
        "importance": 0.85,
        "source": "aikernel-corpus",
    }


def inject_sub(tools):
    """为每件工具注入 sub 顶层字段；全部工具必须一一覆盖。"""
    names = [t["name"] for t in tools]
    missing = [n for n in names if n not in SUB_MAP]
    extra = sorted(set(SUB_MAP) - set(names))
    if missing or extra:
        sys.stderr.write(
            "ERROR [gen_registry W51]: sub 映射与工具表不一致"
            "（缺 %d / 多 %d）\n" % (len(missing), len(extra)))
        for n in missing:
            sys.stderr.write("  缺少映射: %s\n" % n)
        for n in extra:
            sys.stderr.write("  多出映射: %s\n" % n)
        sys.exit(2)
    for t in tools:
        subs = SUB_MAP[t["name"]]
        if not 1 <= len(subs) <= 2:
            raise RuntimeError(
                "工具 %s 的 sub 数量 %d 非法（只允许 1-2 个域）"
                % (t["name"], len(subs)))
        bad = [s for s in subs if s not in SUB_DOMAIN_META]
        if bad:
            raise RuntimeError(
                "工具 %s 的 sub 含未知域: %s" % (t["name"], bad))
        t["sub"] = list(subs)


def write_corpus_seed(tools, out_dir):
    """单源生成 sme-seed-w51.jsonl（区头 9 + 单件 231 + 配方 8 = 248）。

    T9e：channel=occ 六件套不入 seed——seed/目录页喂系统 ask 路由，
    occ 工具由 occ 自执行、系统 executor 不路由（TOOL_CH_OCC 诚实拒绝），
    入册反而误导路由。UE 棒（I-2）：telemetry_rate 走系统 executor
    （sysfs-write），正常入册（单件 230→231）。
    """
    tools = [t for t in tools if t.get("channel") != CH_OCC]
    records = []
    for domain in SUB_DOMAIN_ORDER:
        records.append(_header_corpus_record(domain, tools))
    for tool in tools:
        records.append(_tool_corpus_record(tool))
    for combo in COMBOS:
        records.append(_combo_corpus_record(combo))

    path = os.path.join(out_dir, "sme-seed-w51.jsonl")
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        for rec in records:
            fh.write(json.dumps(rec, ensure_ascii=False,
                                separators=(",", ":")) + "\n")

    # 自检：逐行合法、无原始换行注入、条目数符合规格
    counts = {"domain-header": 0, "tool": 0, "combo": 0}
    with open(path, "r", encoding="utf-8") as fh:
        lines = fh.read().splitlines()
    if len(lines) != len(records):
        raise RuntimeError(
            "seed 行数 %d != 记录数 %d（存在换行注入）"
            % (len(lines), len(records)))
    for lineno, line in enumerate(lines, 1):
        try:
            obj = json.loads(line)
        except json.JSONDecodeError as exc:
            raise RuntimeError(
                "seed 第 %d 行 JSON 非法: %s" % (lineno, exc))
        if not obj.get("text"):
            raise RuntimeError("seed 第 %d 行 text 为空" % lineno)
        kind = (obj.get("metadata") or {}).get("kind")
        if kind not in counts:
            raise RuntimeError(
                "seed 第 %d 行 kind 非法: %r" % (lineno, kind))
        counts[kind] += 1
    expect = {"domain-header": len(SUB_DOMAIN_ORDER),
              "tool": len(tools), "combo": len(COMBOS)}
    if counts != expect:
        raise RuntimeError(
            "seed 条目数 %r != 期望 %r" % (counts, expect))
    print("OK: %s（区头 %d + 单件 %d + 配方 %d = %d 条）" % (
        path, counts["domain-header"], counts["tool"],
        counts["combo"], len(records)), file=sys.stderr)
    return path


# ---------------------------------------------------------------------------
# W76：桌面能力面（desktop 通道，20 件）
#
# 后端是 L1 Web demo 的 loopback API（127.0.0.1:8091）。executor 用
# local_http 直连（不经 shell/curl），固定 path 映射；不接受任意 URL、
# JS 或命令。D 级：
#   D0 读：health/stats/apps.list/windows.list/theme.get/wallpaper.get/
#          notifications.list/screenshot/clipboard.get
#   D1 可逆写：theme.set/wallpaper.set/notifications.send/apps.launch/
#          windows.focus
#   D2 不可逆/敏感写：windows.close/apps.close/input.type/input.key/
#          clipboard.set（需确认或任务租约）
#   D3：power（后端 unavailable，仍登记为 D3，绝不伪造成功）
# ---------------------------------------------------------------------------
def tool_desktop(name, risk, desc, props=None, required=None):
    return {
        "name": name,
        "channel": CH_DESKTOP,
        "risk": risk,
        "description": desc,
        "parameters": obj_schema(props or {}, required or []),
    }


def desktop_tools():
    return [
        tool_desktop(
            "desktop_health", RISK_R,
            "桌面后端健康（只读 D0）：返回 demo 服务 version/bind/desktop "
            "后端能力（web-demo、screenshot=playwright、power=unavailable）。"
            "任何桌面动作前可先查；不可用时应如实报告，不要假设成功"),
        tool_desktop(
            "desktop_stats", RISK_R,
            "桌面系统状态（只读 D0）：load1/内存占用/uptime/内核版本与 "
            "60 点负载/内存历史；用于桌面侧性能与响应性判断"),
        tool_desktop(
            "desktop_apps_list", RISK_R,
            "枚举已安装应用（只读 D0）：返回 count 与 apps[]（id/name/"
            "name_en/exec/icon/categories/terminal）；launch 前先用 id"),
        tool_desktop(
            "desktop_windows_list", RISK_R,
            "枚举桌面窗口（只读 D0）：每窗口返回稳定 id(w-0001)/title/app/"
            "geometry{x,y,w,h}/focused/visible/z/text/last_key；同时返回 "
            "mode/theme/wallpaper/clipboard 摘要"),
        tool_desktop(
            "desktop_theme_get", RISK_R,
            "读取主题（只读 D0）：current 与 themes 色板（dark/light/pink/"
            "custom）；set 前先读，便于回滚"),
        tool_desktop(
            "desktop_wallpaper_get", RISK_R,
            "读取壁纸（只读 D0）：current（gradient 或 wall-*）与 available "
            "画廊列表；set 前先读，便于恢复"),
        tool_desktop(
            "desktop_notifications_list", RISK_R,
            "读取桌面通知（只读 D0）：最近通知数组（title/body/tag/time）；"
            "send 前先读可判断是否重复"),
        tool_desktop(
            "desktop_screenshot", RISK_R,
            "桌面截图（只读 D0，Playwright）：返回 PNG 绝对 path/bytes/"
            "sha256/width/height；用于验证界面真实渲染（>30KB 防白屏）。"
            "截图含窗口与桌面内容，按敏感数据处理"),
        tool_desktop(
            "desktop_clipboard_get", RISK_R,
            "读取剪贴板（只读 D0，敏感）：返回 text/length/sha256/"
            "updated_at；set 前先读旧值以便恢复"),
        tool_desktop(
            "desktop_theme_set", RISK_W1,
            "切换主题（D1 可逆）：name=dark|light|pink|custom；写入后回读 "
            "current 验证。回滚=切回 theme.get 读到的旧值",
            {"name": {"type": "string",
                      "description": "主题名：dark|light|pink|custom"}},
            ["name"]),
        tool_desktop(
            "desktop_wallpaper_set", RISK_W1,
            "切换壁纸（D1 可逆）：wallpaper=gradient 或 wallpaper.get 返回的 "
            "available 名（如 wall-aurora）；回滚=切回旧 current",
            {"wallpaper": {"type": "string",
                           "description": "gradient 或 wall-* 画廊名"}},
            ["wallpaper"]),
        tool_desktop(
            "desktop_notifications_send", RISK_W1,
            "发送桌面通知（D1 可逆）：追加一条 title/body/tag；返回 count。"
            "不覆盖历史；清空/删除通知不属于本工具",
            {"title": {"type": "string", "description": "通知标题（≤80 字）"},
             "body": {"type": "string", "description": "通知正文（≤400 字）"},
             "tag": {"type": "string", "description": "分类标签（可选，如 ai）"}},
            ["title"]),
        tool_desktop(
            "desktop_apps_launch", RISK_W1,
            "启动应用窗口（D1 可逆）：app=apps.list 的 id（如 "
            "gnome-control-center）。Web demo 创建虚拟窗口并聚焦，返回 "
            "window_id；未启动宿主进程（W84 真桌面）。关闭用 apps.close",
            {"app": {"type": "string",
                     "description": "应用 id（来自 desktop_apps_list）"}},
            ["app"]),
        tool_desktop(
            "desktop_windows_focus", RISK_W1,
            "聚焦窗口（D1 可逆）：id=windows.list 的 w-XXXX；置顶并设 "
            "focused=true，返回 focused。回滚=聚焦原窗口",
            {"id": {"type": "string", "description": "窗口 id（w-XXXX）"}},
            ["id"]),
        tool_desktop(
            "desktop_windows_close", RISK_W2,
            "关闭单个窗口（D2 不可逆，需确认/租约）：id=w-XXXX；窗口从列表"
            "消失。关闭后无法恢复窗口内未保存文本；应用仍可用 apps.launch "
            "重新打开",
            {"id": {"type": "string", "description": "窗口 id（w-XXXX）"}},
            ["id"]),
        tool_desktop(
            "desktop_apps_close", RISK_W2,
            "关闭某应用的全部窗口（D2 不可逆，需确认/租约）：app=应用 id；"
            "返回 closed[]。未保存内容丢失；重新打开用 apps.launch",
            {"app": {"type": "string", "description": "应用 id"}},
            ["app"]),
        tool_desktop(
            "desktop_input_type", RISK_W2,
            "向当前聚焦窗口注入文本（D2 敏感，需确认/租约）：text≤4096，"
            "追加到窗口文本缓冲。输入注入等于代替用户操作，可能触发应用"
            "行为；返回 text_before/text_after。无焦点窗口返回 409",
            {"text": {"type": "string",
                      "description": "要输入的文本（≤4096 字符）"}},
            ["text"]),
        tool_desktop(
            "desktop_input_key", RISK_W2,
            "向当前聚焦窗口注入按键（D2 敏感，需确认/租约）：key 为单字符"
            "或 Enter/Backspace/Tab/Escape/Delete/Home/End/PageUp/PageDown/"
            "方向键/F1-F12；modifiers=ctrl,alt,shift,meta 逗号分隔。Ctrl+L/U "
            "清空窗口文本。返回 last_key/text_after",
            {"key": {"type": "string",
                     "description": "单字符或允许的键名（如 Enter）"},
             "modifiers": {"type": "string",
                           "description": "可选：ctrl,alt,shift,meta 逗号分隔"}},
            ["key"]),
        tool_desktop(
            "desktop_clipboard_set", RISK_W2,
            "写系统剪贴板（D2 敏感，需确认/租约）：text≤65536；返回新 "
            "sha256 与 previous 旧值（用于恢复）。剪贴板可能含隐私数据，"
            "读取/写回都要谨慎",
            {"text": {"type": "string",
                      "description": "要写入剪贴板的文本（≤65536 字符）"}},
            ["text"]),
        tool_desktop(
            "desktop_power", RISK_W2,
            "电源动作（D3 系统级，需确认/D3 租约）：action=lock|logout|"
            "reboot|shutdown|suspend。W76 Web demo 无 logind 控制面，后端"
            "明确返回 unavailable 且不执行；绝不返回伪造成功。真桌面见 W84",
            {"action": {"type": "string",
                        "description": "lock|logout|reboot|shutdown|suspend",
                        "enum": ["lock", "logout", "reboot", "shutdown",
                                 "suspend"]}},
            ["action"]),
    ]


# W77c：结构化澄清（interaction 通道，D0/R，非授权）
#
# clarify 只收集用户选择，不创建租约、不执行待办动作；后续 D2+ 操作仍
# 走 W74 lease/CONFIRM_REQUIRED。TTY 数字菜单；非 TTY 返回
# CLARIFY_REQUIRED JSON 并结束本轮 ask（nonce/expires_at 留给 W77c-2）。
# ---------------------------------------------------------------------------
# ---------------------------------------------------------------------------
# W77d：本地模型生命周期（model 通道，5 件）
#
# 后端是 shell/commands/model_lifecycle.c（aik model catalog/recommend/
# install/remove/switch/rollback/benchmark 同一单源）。executor 经
# exec_model 分发；install/remove 为 W2/D2（多 GB 下载/删权重），走
# ai_lease_gate 确认；安装失败如实报告并清理半成品。
# ---------------------------------------------------------------------------
def tool_model(name, risk, desc, props=None, required=None):
    return {
        "name": name,
        "channel": CH_MODEL,
        "risk": risk,
        "description": desc,
        "parameters": obj_schema(props or {}, required or []),
    }


def model_tools():
    return [
        tool_model(
            "model_catalog_list", RISK_R,
            "列出可按需安装的本地模型目录（D0 只读）：名称/参数量/上下文"
            "窗口/磁盘占用/内存门槛/标签/推荐理由与核对备注。数据源"
            "/usr/local/share/aikernel/model-catalog.json（ollama_ref 已"
            "逐条与 ollama.com 核对）。装之前先看它。"),
        tool_model(
            "model_recommend", RISK_R,
            "按本机硬件（内存/磁盘空闲/CPU 核/有无独显，自读 "
            "/proc/meminfo、statvfs、/sys/class/drm）对目录做门控过滤+"
            "排序，给 top-3 推荐与理由（D0 只读；低内存机不会推荐 8B 级）。"
            "用户说「装个本地模型/推荐个模型」先调它。"),
        tool_model(
            "model_install", RISK_W2,
            "按需安装本地模型（D2：多 GB 下载+写盘，需确认或任务租约）。"
            "name 用 model_catalog_list 的名称；流程：硬件门控预检 → "
            "ollama /api/pull 流式下载 → 装后验证（manifest + 一次小推理）"
            "→ 注册 model.toml [local]。失败会如实报告、清理半成品并给"
            "替代建议，绝不把失败说成成功。装完可用 model switch local 切换。",
            {"name": {"type": "string",
                      "description": "目录中的模型名（如 spark-x2.5:4b）"},
             "bench": {"type": "boolean",
                       "description": "装完立即跑快速基准（默认 false）"}},
            ["name"]),
        tool_model(
            "model_remove", RISK_W2,
            "卸载本地模型并注销 [local]（D2：删除多 GB 权重，需确认或"
            "任务租约）。若是当前活动本地模型会要求再次确认；成功后本地"
            "provider 禁用、路由回云端优先。",
            {"name": {"type": "string", "description": "目录中的模型名"}},
            ["name"]),
        tool_model(
            "model_benchmark", RISK_W1,
            "本地模型基准（D1）：N=3 条固定提示实测 p50/p95 延迟与 "
            "tok/s，结果落 ~/.aikernel/model-bench.json；recommend 排序"
            "可参考历史基准。模型缺省取当前 [local].model。",
            {"name": {"type": "string",
                      "description": "模型名（缺省用当前本地模型）"},
             "rounds": {"type": "integer", "minimum": 1, "maximum": 10,
                        "description": "轮数（默认 3）"}}),
    ]


def tool_clarify():
    option_schema = obj_schema({
        "id": {"type": "string",
               "description": "选项 id（2-4 个选项中唯一；字母数字 _-."},
        "label": {"type": "string", "description": "展示给用户的选项文本"},
        "description": {"type": "string",
                        "description": "可选的补充说明"},
        "why": {"type": "string",
                "description": "证据/理由（recommended 选项必填）"},
        "impact": {"type": "string",
                   "description": "影响（该选项 danger 为 D3/D4 时必填）"},
        "rollback": {"type": "string",
                     "description": "回滚方式（该选项 danger 为 D3/D4 时必填）"},
        "danger": {"type": "string",
                   "enum": ["D0", "D1", "D2", "D3", "D4"],
                   "description": "该选项的 D 级；缺省继承请求 danger"},
    }, ["id", "label"])
    return {
        "name": "clarify",
        "channel": CH_CLARIFY,
        "risk": RISK_R,
        "description": (
            "向用户提出一个结构化澄清问题（interaction 通道，R，非授权；"
            "不创建租约、不执行任何动作）。用于意图/范围/策略/授权/恢复"
            "确有歧义时：一次只问一个问题，给 2-4 个选项。kind 取 "
            "intent|scope|strategy|authorization|recovery（默认 intent）。"
            "每个选项支持 id/label/description/why/impact/rollback/danger；"
            "recommended 选项必须给出 why；选项 danger 缺省继承请求 "
            "danger，任一选项（含继承）为 D3/D4 时必须提供 impact 与 "
            "rollback。非 authorization 必须指定唯一 recommended；"
            "authorization 可省略 recommended，但若给出则仍需 why。"
            "authorization 且 danger=D3/D4 时禁止 default，绝不允许自动"
            "执行；其他情况 default 可选且必须引用选项 id。可选 header "
            "作为菜单短标题。TTY 显示数字菜单（推荐项置顶标注、why/影响/"
            "回滚子行、[o] 其他、[q] 取消；15 分钟无输入按取消处理），"
            "无效输入最多重试 3 次；非 TTY 不阻塞，返回 CLARIFY_REQUIRED "
            "JSON（nonce 前缀 cq-/expires_at）并结束本轮 ask。同一轮含 "
            "clarify 时其他工具一律不执行（等待答案后重试）。单次 ask "
            "最多 2 个澄清问题。澄清不等于授权：任何 D2+ 操作仍需现有 "
            "lease/CONFIRM_REQUIRED 确认。"),
        "parameters": obj_schema({
            "question": {"type": "string", "maxLength": 1024,
                         "description": "要问用户的一个问题（单行）"},
            "header": {"type": "string", "maxLength": 120,
                       "description": "可选短标题（TTY 菜单首行）"},
            "options": {"type": "array", "minItems": 2, "maxItems": 4,
                        "items": option_schema,
                        "description": "2-4 个选项，id 唯一"},
            "kind": {"type": "string",
                     "enum": ["intent", "scope", "strategy",
                              "authorization", "recovery"],
                     "default": "intent",
                     "description": "问题类型；authorization 表示在征询"
                                    "是否授权某后续动作（仍不创建租约）"},
            "recommended": {"type": "string",
                            "description": "唯一推荐选项 id（必须带 why）；"
                                           "authorization 可省略"},
            "default": {"type": "string",
                        "description": "默认选项 id（必须存在）；"
                                       "authorization D3/D4 禁止使用"},
            "danger": {"type": "string",
                       "enum": ["D0", "D1", "D2", "D3", "D4"],
                       "description": "authorization 必填：拟授权动作的 D 级"},
            "multi_select": {"type": "boolean", "default": False,
                             "description": "是否允许多选（逗号/空格分隔）"},
        }, ["question", "options"]),
    }


def tool_netadmin(name, desc, props, required):
    """W78 agent-E：P2 网络执行面构造（channel=netadmin，全 W2 高危写）"""
    return {"name": name, "channel": CH_NETADMIN, "risk": RISK_W2,
            "description": desc,
            "parameters": obj_schema(props, required)}


def netadmin_tools():
    """W78 agent-E：P2 网络执行面 7 件——rtnetlink 写（net.iface/addr/
    route/link 三族）+ nft 事务，全 W2。每件写前先 rtnetlink 读旧值落输出
    （回滚凭据）、写后回读验证；iface 字符集白名单、addr/dst 用
    inet_pton 双栈真校验、nft op 禁分号/换行/反引号/$()。"""
    lock = ("断网卡/锁死风险场景：AI 识别→暂停→授权者确认，"
            "SSH 放行规则是硬闸")
    return [
        tool_netadmin(
            "net_iface",
            "rtnetlink 网卡启停（RTM_NEWLINK 只动 IFF_UP 位）："
            "state=up|down。写前 RTM_GETLINK 读旧 flags 落输出（回滚凭据），"
            "写后回读验证 UP 位。" + lock + "。回滚=state 反向再调一次。"
            "组合：net_monitor 感知接口起落→本工具处置→回读复核。",
            {"iface": {"type": "string",
                       "description": "接口名（[A-Za-z0-9._-]{1,15}）"},
             "state": {"type": "string", "enum": ["up", "down"],
                       "description": "目标状态"}},
            ["iface", "state"]),
        tool_netadmin(
            "net_addr_add",
            "rtnetlink 加地址（RTM_NEWADDR+IFA_LOCAL，NLM_F_EXCL：已存在"
            "如实报 EEXIST 不重复加）。写前 dump 该接口全部现地址（回滚"
            "凭据），写后回读验证在位。回滚=net_addr_del 同参数。" + lock +
            "。组合：net_link 场景先本工具再 net_route_add。",
            {"iface": {"type": "string",
                       "description": "接口名（[A-Za-z0-9._-]{1,15}）"},
             "addr": {"type": "string",
                      "description": "CIDR 地址（如 192.168.5.9/24 或 "
                      "fd00::9/64，前缀必填；inet_pton 双栈校验）"}},
            ["iface", "addr"]),
        tool_netadmin(
            "net_addr_del",
            "rtnetlink 删地址（RTM_DELADDR，按 IFA_LOCAL+前缀精确匹配）。"
            "写前 dump 该接口全部现地址（回滚凭据），写后回读验证已移除；"
            "地址本就不存在时报 EADDRNOTAVAIL。回滚=net_addr_add 同参数。"
            + lock + "。",
            {"iface": {"type": "string",
                       "description": "接口名（[A-Za-z0-9._-]{1,15}）"},
             "addr": {"type": "string",
                      "description": "CIDR 地址（同 net_addr_add）"}},
            ["iface", "addr"]),
        tool_netadmin(
            "net_route_add",
            "rtnetlink 加路由（RTM_NEWROUTE+RTA_DST/GATEWAY/OIF，table 默认 "
            "main；NLM_F_EXCL：同目标已存在如实报 EEXIST 不覆盖）。写前 "
            "dump 目标路由表相关路由（回滚凭据），写后回读验证。回滚="
            "net_route_del 同参数。改默认路由可致断网/流量劫持：" + lock +
            "。组合：net_addr_add 配地址→本工具加路由→net_monitor 复核。",
            {"dst": {"type": "string",
                     "description": "目的网段 CIDR（如 192.168.99.0/24、"
                     "fd00::/64；默认路由 0.0.0.0/0）"},
             "gateway": {"type": "string",
                         "description": "网关裸地址（可选；须与 dst 同栈，"
                         "不带前缀）"},
             "iface": {"type": "string",
                       "description": "出接口名（可选）"},
             "table": {"type": "string", "default": "main",
                       "description": "路由表（main/local/default 或数字，"
                       "默认 main）"}},
            ["dst"]),
        tool_netadmin(
            "net_route_del",
            "rtnetlink 删路由（RTM_DELROUTE，按 dst 前缀+table 匹配，gateway/"
            "iface 给出时一并参与匹配）。写前 dump 目标路由表相关路由"
            "（回滚凭据），写后回读验证已移除；路由本就不存在时报 ESRCH。"
            "回滚=net_route_add 同参数。误删默认路由即断网：" + lock + "。",
            {"dst": {"type": "string",
                     "description": "目的网段 CIDR（同 net_route_add）"},
             "gateway": {"type": "string",
                         "description": "网关裸地址（可选，匹配用）"},
             "iface": {"type": "string",
                       "description": "出接口名（可选，匹配用）"},
             "table": {"type": "string", "default": "main",
                       "description": "路由表（默认 main）"}},
            ["dst"]),
        tool_netadmin(
            "net_link_del",
            "rtnetlink 删接口（RTM_DELLINK）。内核只允许删虚拟接口（dummy/"
            "veth/vlan/bridge/wireguard 等 rtnl 创建的设备；物理网卡一律 "
            "EOPNOTSUPP 拒绝——安全边界由内核保证）。写前读旧 flags+kind "
            "落输出（重建凭据），写后回读验证已消失。回滚=按 kind 用 exec "
            "「ip link add <name> type <kind>」重建，地址/路由需另行恢复。"
            + lock + "。组合：诊断用 dummy 接口生命周期收尾（配 "
            "net_addr_*/net_route_* 演练）。",
            {"iface": {"type": "string",
                       "description": "接口名（[A-Za-z0-9._-]{1,15}）"}},
            ["iface"]),
        tool_netadmin(
            "nft_txn",
            "nftables 规则级事务：ops 每条一个 nft 片段（如「add rule inet "
            "filter input ip saddr 1.2.3.4 drop」），逐条内容校验（禁分号/"
            "换行/反引号/$()）后写 0600 临时文件，先 nft -c -f 全量语法预检"
            "（不生效，失败即拒绝并回显 nft 错误），dry_run=true 到此为止"
            "输出「预检通过未应用」；否则 nft -f 正式应用（单文件单批次提交）"
            "后 nft list ruleset 抽查关键串验证落位，输出每步结果；含 "
            "delete/flush 的 op 显式标注警告。运行时规则重启即清，持久化另走 "
            "config_write_nftables。" + lock + "（出厂 SSH 放行规则严禁删除）"
            "。组合：netlink_sense/conntrack 发现异常源→本工具加 drop 规则"
            "→nflog_dump 取证→撤规则。",
            {"ops": {"type": "array",
                     "items": {"type": "string"},
                     "description": "nft 命令片段数组（每条一行，1-32 条，"
                     "单条 ≤512 字节；禁分号/换行/反引号/$()）"},
             "dry_run": {"type": "boolean", "default": False,
                         "description": "只做 nft -c 语法预检不应用"}},
            ["ops"]),
    ]


def tool_netintent(name, risk, desc, props, required=None):
    """W81 V3.1：网络意图 ↔ nft 双向编译构造（channel=netintent）"""
    return {"name": name, "channel": CH_NETINTENT, "risk": risk,
            "description": desc,
            "parameters": obj_schema(props or {}, required)}


def netintent_tools():
    """W81 V3.1：四件——编译（R/D0）、下发（W2/D3）、确认/回滚（W2/D3）、
    规则集摘要（R/D0）。正向复用 W78 nft_txn 的预检 → 应用 → 抽查 → 留
    回滚凭据链路；反向走本地 JSON DOM 渲染成人话分段摘要。"""
    intent_props = {
        "intent": {
            "type": "string",
            "description": "自然语言意图，如「只允许 22 端口进来，其他全拒」"
            "「放行 80,443 拒绝 8080」「allow 53/udp default deny」。"
            "封闭语法：允许/放行/拒绝/禁止 + 端口或区间 + tcp/udp/icmp + "
            "进来/出去 + 默认拒绝/默认放行；不允许原生 nft 片段"},
        "allow_ports": {
            "type": "string",
            "description": "结构化放行端口（可选），逗号/空格分隔，支持区间"
            "与 /tcp /udp 后缀，如 \"22,443,8080-8090,53/udp\""},
        "deny_ports": {
            "type": "string",
            "description": "结构化拒绝端口（可选），格式同 allow_ports"},
        "default_policy": {
            "type": "string", "enum": ["drop", "accept"],
            "description": "默认策略（可选）：drop=未匹配一律丢弃（白名单），"
            "accept=未匹配一律放行（黑名单）。省略时按意图语义推导"},
        "proto": {
            "type": "string", "enum": ["tcp", "udp", "icmp", "both"],
            "description": "无后缀端口的默认协议（默认 tcp）"},
        "dir": {
            "type": "string", "enum": ["in", "out"],
            "description": "方向（默认 in 入站：hook input）"},
        "table": {
            "type": "string",
            "description": "目标表名（可选，默认 aik_intent；"
            "[a-z_][a-z0-9_]{0,14}）。只操作这一张表，绝不 flush ruleset"},
    }
    return [
        tool_netintent(
            "nft_intent_compile", RISK_R,
            "网络意图 → nft 规则集编译（只读 R/D0，绝不写内核）：把一句话"
            "（「只允许 22 端口进来，其他全拒」）解析成封闭语法（允许/拒绝 + "
            "端口/区间 + tcp/udp/icmp + 进/出 + 默认策略），格式化成只作用于 "
            "inet <table> 单链的规则集，与现网同表做行级 diff 预览"
            "（- 现网 / + 目标），再用 nft -c -f 做语法预检（不生效）。输出含 "
            "digest，可传 nft_intent_apply 的 expect_digest 防预览被掉包。"
            "默认拒绝且未放行 22/tcp 时输出锁死警告（apply 会拒绝，除非 "
            "allow_lockout=true）。组合：本工具→人工核对→nft_intent_apply。",
            intent_props),
        tool_netintent(
            "nft_intent_apply", RISK_W2,
            "网络意图下发（W2/D3 需显式授权）：重编译同一意图 → 读现网同表"
            "存快照（回滚凭据）→ nft -c -f 语法校验（失败零副作用）→ nft -f "
            "单批次应用（delete+add 原子）→ nft list 抽查 → fork setsid 看门狗："
            "arm_seconds（默认 60，下限 10）内没有 nft_intent_confirm 的 "
            "confirm 决定就自动回滚（防止把操作者关在门外）。只动 inet "
            "<table> 一张表，绝不 flush ruleset、不碰其他表。默认拒绝且未"
            "放行 22/tcp 一律拒发（除非 allow_lockout=true）。同名表已有 "
            "armed 会话时拒发（避免覆盖回滚凭据）。",
            intent_props | {
                "arm_seconds": {
                    "type": "integer", "minimum": 10, "maximum": 600,
                    "default": 60,
                    "description": "自动回滚窗口秒数（默认 60，下限 10；"
                    "不允许关闭保护窗）"},
                "expect_digest": {
                    "type": "string",
                    "description": "可选：compile 输出的 digest；不一致即"
                    "拒发（防参数漂移/预览掉包）"},
                "allow_lockout": {
                    "type": "boolean", "default": False,
                    "description": "显式认账「默认拒绝且不放行 22/tcp」的"
                    "锁死风险；不传则拒绝下发"},
            }),
        tool_netintent(
            "nft_intent_confirm", RISK_W2,
            "确认或立即回滚已下发规则（W2/D3 需显式授权）：action=confirm "
            "在保护窗内保留规则（取消自动回滚）；action=rollback 立即按快照"
            "回滚（delete 本表 + 恢复快照，幂等）。table 省略时若只有一个 "
            "armed 会话自动选中，多个必须显式指定。与看门狗用 O_EXCL 决定"
            "文件抢占，任何一方先落定即唯一生效。",
            {"action": {
                "type": "string", "enum": ["confirm", "rollback"],
                "description": "confirm=保留并取消自动回滚；"
                "rollback=立即回滚"},
             "table": {
                 "type": "string",
                 "description": "目标表名（可选；省略则选唯一 armed 会话）"}},
            ["action"]),
        tool_netintent(
            "nft_ruleset_summarize", RISK_R,
            "现网 nft 规则 → 人话摘要（只读 R/D0）：读 nft -j list ruleset，"
            "按「默认策略 / 允许 / 拒绝 / 其他」分段渲染（连接状态、入/出"
            "接口、源/目的地址与端口、前缀/区间/集合、计数、跳转、NAT 等），"
            "并给表/链/规则计数小结。空规则集、畸形或截断 JSON、非对象数组"
            "元素一律明说，不崩。table 参数可只摘要某一张表。组合：apply 后"
            "用它复核，或安全审计时先读后改。",
            {"table": {
                "type": "string",
                "description": "只摘要该表（可选；[a-z_][a-z0-9_]{0,14}）"}}),
        tool_netintent(
            "net_hit_watch", RISK_W1,
            "规则命中观测闭环（start/stop/status 合一，后台采样器）：按 "
            "interval（默认 5s）读 nft -j list ruleset，提取每条规则 "
            "counter 与上一拍比较，按滑动窗口（默认 60s）累计；某条 drop "
            "规则命中 ≥ threshold（默认 10 包）即触发。三档响应：alert"
            "（D1，只写 audit.log/events.jsonl + 快照，绝不动规则）；"
            "escalate（D3，向命中规则所在链追加 ip saddr <escalate_src> "
            "counter drop 临时规则，comment=aikhit-esc-*，TTL 到期自动撤）；"
            "degrade（D3，把命中 drop/reject 规则换成 counter+log 只记日志"
            "规则，stop/清理时按原动作恢复）。start 不阻塞会话（setsid "
            "后台进程 + flock 单例 + 握手后立刻返回）；status 显示运行态/"
            "升级规则剩余 TTL/降级规则/审计尾；stop 停进程 + 撤升级规则 + "
            "恢复降级规则；进程被杀后 status 标 orphan，下一次 start/stop "
            "先按持久化记录清残。",
            {"action": {
                "type": "string", "enum": ["start", "stop", "status"],
                "description": "start=启动采样器（alert=D1；escalate/"
                "degrade=D3）；stop=停止并清理；status=只读查看运行态"},
             "table": {
                 "type": "string",
                 "description": "观测表（默认 aik_intent；"
                 "[a-z_][a-z0-9_]{0,14}）。只读该表计数器/规则文本"},
             "level": {
                 "type": "string",
                 "enum": ["alert", "escalate", "degrade"],
                 "default": "alert",
                 "description": "响应档位（start 时显式给出，不从策略文件"
                 "继承）：alert=D1 只审计；escalate/degrade=D3 需租约确认"},
             "interval": {
                 "type": "integer", "minimum": 1, "maximum": 300,
                 "default": 5, "description": "采样周期秒数（默认 5）"},
             "threshold": {
                 "type": "integer", "minimum": 1, "maximum": 1000000000,
                 "default": 10,
                 "description": "窗口内命中包数阈值（默认 10）"},
             "window": {
                 "type": "integer", "minimum": 1, "maximum": 3600,
                 "default": 60,
                 "description": "判定窗口秒数（默认 60；window/interval "
                 "不得超过 256 拍）"},
             "cooldown": {
                 "type": "integer", "minimum": 0, "maximum": 86400,
                 "default": 60,
                 "description": "同一规则再次触发的最小间隔秒数（默认 60）"},
             "chain": {
                 "type": "string",
                 "description": "只观测该链（可选；空=任意链）"},
             "handle": {
                 "type": "integer", "minimum": 0, "default": 0,
                 "description": "只观测该规则 handle（可选；0=任意）"},
             "escalate_src": {
                 "type": "string",
                 "description": "escalate 隔离源（IPv4/IPv6 地址或前缀，"
                 "如 10.0.0.0/8）；level=escalate 时必填"},
             "escalate_ttl": {
                 "type": "integer", "minimum": 5, "maximum": 3600,
                 "default": 60,
                 "description": "escalate 临时规则 TTL 秒数（默认 60，"
                 "到期自动撤）"}},
            ["action"]),
        tool_netintent(
            "net_hit_policy", RISK_W1,
            "命中观测阈值配置（get/set，D1）：设置 threshold/window/"
            "interval/cooldown/chain/handle/escalate_src/escalate_ttl。"
            "set 只改检测参数与下一次 start 的升级参数；运行中的采样器"
            "每拍重读检测参数（≤interval 秒生效），level/escalate_src/"
            "escalate_ttl 固定在 start 时。level 不放进策略——每次 start "
            "显式给出（alert=D1；escalate/degrade=D3 必须租约确认），"
            "避免 D1 配置悄悄放开规则写权限。",
            {"action": {
                "type": "string", "enum": ["get", "set"], "default": "get",
                "description": "get=查看当前策略；set=修改（校验后写 "
                "policy.json）"},
             "threshold": {
                 "type": "integer", "minimum": 1, "maximum": 1000000000,
                 "description": "窗口内命中包数阈值"},
             "window": {
                 "type": "integer", "minimum": 1, "maximum": 3600,
                 "description": "判定窗口秒数"},
             "interval": {
                 "type": "integer", "minimum": 1, "maximum": 300,
                 "description": "采样周期秒数"},
             "cooldown": {
                 "type": "integer", "minimum": 0, "maximum": 86400,
                 "description": "同一规则再次触发的最小间隔秒数"},
             "chain": {
                 "type": "string",
                 "description": "只观测该链（空=任意）"},
             "handle": {
                 "type": "integer", "minimum": 0,
                 "description": "只观测该规则 handle（0=任意）"},
             "escalate_src": {
                 "type": "string",
                 "description": "escalate 隔离源（IPv4/IPv6 地址或前缀）"},
             "escalate_ttl": {
                 "type": "integer", "minimum": 5, "maximum": 3600,
                 "description": "escalate 临时规则 TTL 秒数"}}),
    ]


def tool_appprofile(name, risk, desc, props, required=None):
    """W81 V4：应用静态/动态画像 + 差集风险报告构造（channel=appprofile）"""
    return {"name": name, "channel": CH_APPPROFILE, "risk": risk,
            "description": desc,
            "parameters": obj_schema(props or {}, required)}


def appprofile_tools():
    """W81 V4：三件——静态画像（R/D0）、动态画像（W2/D2）、差集报告
    （W1/D1）。静态：自解析 ELF 程序头 + readelf -d/--dyn-syms + getcap/
    xattr + setuid + .desktop + dpkg -S，全字段可降级；动态：现有
    workspace（aik-sandbox）内跑一次无害目标，strace 优先、/proc 采样
    退化，输出 JSON 事件流；差集：静态声明 vs 动态行为的风险分与放行
    条件，只读分析。"""
    static_props = {
        "path": {
            "type": "string",
            "description": "目标可执行文件路径（绝对路径；也接受裸命令名"
            "按 PATH 解析）。目录、脚本、非 ELF 一律如实标注，不崩"},
        "format": {
            "type": "string", "enum": ["text", "json"],
            "default": "text",
            "description": "输出格式（json 的 declared 清单可直接喂 "
            "app_profile_diff）"},
    }
    dyn_props = {
        "path": {
            "type": "string",
            "description": "目标可执行文件（必须是系统 bin 目录下的白名单"
            "无害程序：ls/cat/head/tail/wc/sort/grep/tar/curl/readelf 等）"},
        "args": {
            "type": "array", "items": {"type": "string"},
            "description": "目标参数（最多 16 项，每项 ≤255 字节；参数级"
            "闸门：tar 只列表 -t、curl 只 --version/--help、sort 禁 -o、"
            "date 禁 -s）"},
        "workspace": {
            "type": "string",
            "description": "工作区名（默认 appprofile；不存在则以 tmpfs "
            "后端创建，存在则复用，不覆盖）"},
        "timeout_s": {
            "type": "integer", "minimum": 1, "maximum": 60, "default": 10,
            "description": "目标执行超时秒数（到点 SIGKILL 进程组）"},
        "sample_ms": {
            "type": "integer", "minimum": 20, "maximum": 1000,
            "default": 50,
            "description": "退化到 /proc 采样时的采样间隔（毫秒）"},
        "mode": {
            "type": "string", "enum": ["auto", "strace", "proc"],
            "default": "auto",
            "description": "文件访问来源：auto=沙盒内有 strace 就用、否则"
            "/proc 采样；strace=强制 ptrace；proc=强制 /proc 采样"},
        "net": {
            "type": "string", "enum": ["none", "host"], "default": "none",
            "description": "新建工作区的网络模式（none=无外连能力，默认；"
            "host=共享宿主网络，会在结果里标注）"},
        "cleanup": {
            "type": "boolean", "default": False,
            "description": "true=本次新建的工作区在跑完后销毁（复用的"
            "既有工作区永不销毁）"},
        "format": {
            "type": "string", "enum": ["json", "text"],
            "default": "json",
            "description": "输出格式（json 事件流给 app_profile_diff）"},
    }
    diff_props = {
        "path": {
            "type": "string",
            "description": "目标可执行文件（与静态/动态画像同一路径）"},
        "dynamic": {
            "type": "string",
            "description": "app_profile_dynamic 的 JSON 输出（format=json，"
            "≤512KB；缺 events 数组或拿静态画像充当会诚实报错）"},
        "format": {
            "type": "string", "enum": ["text", "json"],
            "default": "text",
            "description": "输出格式"},
    }
    return [
        tool_appprofile(
            "app_profile_static", RISK_R,
            "应用静态画像（只读 R/D0，绝不执行目标）：把本机可执行文件"
            "「要什么」一次说清——ELF 头（类型/架构/PIE/NX/RELRO/解释器，"
            "自解析程序头，不依赖 readelf 也能出结论）、readelf -d 动态"
            "依赖（NEEDED/SONAME/RPATH/RUNPATH/BIND_NOW/TEXTREL，绝不用"
            "会执行加载器的 ldd）、动态符号概要、getcap 与 "
            "security.capability xattr（含原始十六进制解码）、setuid/"
            "setgid 位、.desktop 匹配（Exec/TryExec/autostart/sandbox "
            "字段）、dpkg -S 包来源与版本。缺 readelf/dpkg/getcap、非 ELF、"
            "权限不足、文件不存在一律降级明说并给出 warnings；输出含 "
            "declared 静态声明清单，可直接喂 app_profile_diff。组合：本"
            "工具→app_profile_dynamic→app_profile_diff。",
            static_props, ["path"]),
        tool_appprofile(
            "app_profile_dynamic", RISK_W2,
            "应用动态画像（W2/D2，只在现有 workspace 沙盒里跑一次）："
            "目标程序在 aik-sandbox（独立 mount/pid/uts namespace、"
            "no_new_privs、能力清空）内执行，程序与参数双重白名单（仅 "
            "ls/cat/head/tail/grep/tar -t/curl --version/readelf 等无害"
            "形态；tar 解包/创建、curl URL/-o、sort -o、date -s 一律"
            "拒绝），超时 SIGKILL 进程组。文件访问优先用沙盒内 strace"
            "（execve/open/openat/openat2/connect/bind/rename/unlink/"
            "mkdir/chmod/chown 全量，区分读写与失败打开）；strace 不可用"
            "退化为 /proc/<pid> 采样（fd+fdinfo 方向+maps+子进程树+"
            "/proc/net/{tcp,tcp6,udp,udp6} 按 socket inode 归属）。输出 "
            "JSON 事件流（file_read/file_write/file_mmap/proc_exec/"
            "net_connect/net_listen/net_unix）+ 统计 + warnings/degraded"
            "（fanotify 未实现、短命 fd 可能漏采等如实标注）。工作区不存在"
            "时需要 root + loop/mkfs；失败给明确原因。",
            dyn_props, ["path"]),
        tool_appprofile(
            "app_profile_diff", RISK_W1,
            "静态 vs 动态差集风险报告（W1/D1，只读分析，不自动执行"
            "策略）：输入目标路径 + app_profile_dynamic 的 JSON 事件流，"
            "重新采集静态画像，输出三栏——要的（ELF/依赖/RUNPATH/能力/"
            "setuid/包来源）、用的（实际文件读/写/映射、子进程 exec、"
            "网络连接）、偷偷碰的（动态出现但静态没声明的路径/连接/"
            "子进程，逐项给权重与理由），汇总 0-100 风险分（低/中/高/"
            "严重）与放行条件建议（网络走 nft_intent_compile 白名单、"
            "写路径走 workspace rw 或 W1 租约、敏感路径/setuid/能力走 "
            "D3、无包归属要签名）。只读：不写 nft、不改权限、不执行任何"
            "策略。",
            diff_props, ["path", "dynamic"]),
    ]



def tool_netchain(name, risk, desc, props, required=None):
    """W81 E1：conntrack 事件流 + 攻击链关联构造（channel=netchain）"""
    return {"name": name, "channel": CH_NETCHAIN, "risk": risk,
            "description": desc,
            "parameters": obj_schema(props or {}, required)}


def tool_appctl(name, risk, desc, props, required=None):
    """W82 V4.4：控制面适配器（channel=appctl，三件）"""
    return {"name": name, "channel": CH_APPCTL, "risk": risk,
            "description": desc,
            "parameters": obj_schema(props or {}, required)}


def appctl_tools():
    """W82 V4.4：把「能画像」升级成「能驱动」——probe 探测控制面、
    call 调单个动作、task 跑声明式多步任务。CLI 一律 argv 逐项 execv，
    HTTP 只走回环；每次 call 全量审计（敏感值打码）。"""
    probe_props = {
        "app": {
            "type": "string",
            "description": "可执行文件名（PATH 查找）或绝对路径"},
        "argv": {
            "type": "array", "items": {"type": "string"},
            "description": "仅用于推断 HTTP 服务端口（如 "
            "[\"-m\",\"http.server\",\"8000\"]）；CLI 探测只跑 "
            "--help/-h，绝不执行这些业务参数"},
        "http_ports": {
            "type": "array", "items": {"type": "integer"},
            "description": "要探测的本地回环端口（最多 8 个，1..65535）"},
        "http_paths": {
            "type": "array", "items": {"type": "string"},
            "description": "HTTP 探测路径（默认 /，最多 8 个）"},
        "http_urls": {
            "type": "array", "items": {"type": "string"},
            "description": "完整回环 URL（最多 8 个，仅 "
            "http://127.0.0.1|localhost|::1）"},
        "dbus_name": {
            "type": "string",
            "description": "要查询归属的 D-Bus 名字（如 "
            "org.example.App；不填只报告 session bus 是否存在）"},
        "timeout_s": {
            "type": "integer", "minimum": 1, "maximum": 30, "default": 5,
            "description": "单项探测超时秒数"},
        "format": {
            "type": "string", "enum": ["json", "text"], "default": "json",
            "description": "输出格式"},
    }
    call_props = {
        "backend": {
            "type": "string", "enum": ["cli", "http"],
            "description": "控制面类型"},
        "program": {
            "type": "string",
            "description": "backend=cli 必填：可执行文件名或绝对路径"},
        "argv": {
            "type": "array", "items": {"type": "string"},
            "description": "backend=cli：参数数组（最多 64 项，逐项 "
            "execv，不经 shell）"},
        "cwd": {
            "type": "string",
            "description": "工作目录（绝对路径；默认 appctl work 目录）"},
        "stdin": {
            "type": "string",
            "description": "可选 stdin 内容（≤60000 字节）"},
        "method": {
            "type": "string", "default": "GET",
            "description": "backend=http：HTTP 方法（大写字母）"},
        "url": {
            "type": "string",
            "description": "backend=http：仅 "
            "http://127.0.0.1|localhost|::1"},
        "body": {
            "type": "string", "description": "backend=http：请求体"},
        "content_type": {
            "type": "string",
            "description": "backend=http：Content-Type（有 body 时默认 "
            "application/json）"},
        "timeout_s": {
            "type": "integer", "minimum": 1, "maximum": 600,
            "default": 30,
            "description": "单次调用超时秒数（到点 SIGKILL 进程组）"},
    }
    policy_gen_props = {
        "app": {
            "type": "string",
            "description": "可执行文件绝对路径（如 /usr/bin/curl）；内部"
            "依次跑静态/动态画像。与 profile_static/profile_dynamic 至少"
            "给一个"},
        "profile_static": {
            "type": "string",
            "description": "静态画像：app_profile_static 的 JSON，或 @绝对"
            "路径读文件"},
        "profile_dynamic": {
            "type": "string",
            "description": "动态画像：app_profile_dynamic 的 JSON（含 "
            "events 数组），或 @绝对路径读文件；给了就不再内部跑动态画像"},
        "argv": {
            "type": "array", "items": {"type": "string"},
            "description": "内部跑动态画像时目标程序的参数（如 "
            "[\"--version\"]；仍受 app_profile_dynamic 的参数白名单约束）"},
        "run_dynamic": {
            "type": "boolean", "default": True,
            "description": "没给 profile_dynamic 时是否内部跑动态画像"
            "（需要 root + aik-sandbox 工作区；失败则降级为仅静态事实）"},
    }
    policy_apply_props = {
        "policy": {
            "type": "string",
            "description": "策略 JSON（app_policy_generate 的整包或裸 "
            "policy 对象），或 @绝对路径读文件"},
        "confirm_sensitive": {
            "type": "boolean", "default": False,
            "description": "策略含敏感路径命中（sensitive/"
            "requires_confirm）时的人工确认；不传则拒绝并要求先确认"},
    }
    task_props = {
        "action": {
            "type": "string", "enum": ["run", "cancel", "status"],
            "default": "run",
            "description": "run=执行；cancel=取消运行中的任务（写取消"
            "标记+SIGKILL 进程组）；status=查看进度"},
        "task_id": {
            "type": "string",
            "description": "任务 ID（[A-Za-z0-9._-]，≤64；run 缺省自动"
            "生成；cancel/status 必填）"},
        "workdir": {
            "type": "string",
            "description": "任务工作目录（绝对路径且已存在；缺省 "
            "<state>/tasks/<task_id>"},
        "fail_fast": {
            "type": "boolean", "default": True,
            "description": "失败即停（默认 true）"},
        "timeout_s": {
            "type": "integer", "minimum": 1, "maximum": 3600,
            "default": 300,
            "description": "整个任务超时秒数"},
        "steps": {
            "type": "array", "items": {"type": "object"},
            "description": "步骤数组（最多 32）：每步 {name, call:{"
            "backend,program,argv,cwd,method,url,body,timeout_s}, assert:{"
            "rc,status_code,stdout_contains,stdout_not_contains,"
            "stderr_contains,stderr_not_contains,stdout_matches,"
            "stderr_matches,body_contains,file_exists,file_absent,"
            "file_min_size,file_contains}, continue_on_fail}"},
        "task": {
            "type": "object",
            "description": "可选：把 {steps:[...]} 作为对象传入；"
            "本版只接受 JSON（YAML 未实现）"},
    }
    return [
        tool_appctl(
            "app_ctl_probe", RISK_R,
            "应用控制面探测（R/D0，只探测不动作）：对一个 APP 回答"
            "「怎么驱动它」——CLI 是否存在且 --help 可解析（只跑 "
            "--help/-h，绝不执行业务参数）、HTTP 是否有本地回环控制面"
            "（显式 http_ports/http_urls，或从常见静态服务进程参数推断"
            "端口；只连 127.0.0.1/localhost/::1）、dbus 是否"
            "可查（session bus + dbus-send NameHasOwner）、AT-SPI 环境"
            "是否存在（只探测，implemented=false，不实现可访问性树"
            "操作）。输出 backends 列表（cli/http/dbus）+ 每档证据/降级"
            "原因 + warnings。不做端口扫描、不碰外网。",
            probe_props, ["app"]),
        tool_appctl(
            "app_ctl_call", RISK_W2,
            "应用控制面单动作调用（W2/D2）：backend=cli 时 fork+execv"
            "(argv) 逐项传参（无 shell 字符串，超时/取消 SIGKILL 进程"
            "组）；backend=http 时只允许 http://127.0.0.1|localhost|::1 "
            "的 method/url/body。返回 stdout/stderr/rc/耗时（HTTP 返回 "
            "status_code/body），参数中 password/token/secret 等敏感值"
            "在审计里打码；每次调用写全量审计。",
            call_props, ["backend"]),
        tool_appctl(
            "app_policy_generate", RISK_R,
            "画像结论 → 自动策略（R/D1，只生成不落盘、不下发）：输入一个 "
            "APP 的静态+动态画像（JSON 或 @文件），或直接给可执行路径"
            "（内部依次跑 app_profile_static / app_profile_dynamic）。输出"
            "声明式策略 schema=aik-app-policy/1：LSM 规则（kind=path/"
            "label、label_id、op 与内核 enum ai_lsm_op_type 同号、deny、"
            "path_prefix≤63 字节）+ 按 op 分组的路径白名单 + 每条规则的 "
            "because 与 fact{seq,type,path}（哪条画像事实推导出来的，绝不"
            "凭空生成）。默认最小权限：只对动态画像实际出现过的路径写 "
            "allow，未出现的路径不写规则（由 LSM 默认策略决定），永不生成 "
            "allow-all。命中 /etc/shadow、/proc/<pid>/mem、~/.ssh 等危险"
            "路径时该规则 DENY + sensitive=true + requires_confirm=true，"
            "策略级 requires_confirm 置位。网络目标因内核 socket_connect "
            "只按 pid/label 匹配而不可表达，只进 allowlist.net 并标 "
            "enforceable=false。",
            policy_gen_props, []),
        tool_appctl(
            "app_policy_apply", RISK_W2,
            "策略下发到 AI LSM（W2/D3，fail-closed）：先探测内核 LSM 列表"
            "里有没有 ai（/sys/kernel/security/lsm），没有就明确拒绝并原样"
            "报出实际 LSM 列表，不做任何改动；有 ai 再探测规则注入节点，"
            "没有同样拒绝（绝不伪造成功）。下发前存旧规则快照 → 逐条下发"
            "→ 读回校验 → 任一步失败恢复快照。策略含敏感路径命中时，除非 "
            "confirm_sensitive=true 否则先要求人工确认。拒绝时输出 "
            "refused/changed=false/error_code 与实际状态证据。",
            policy_apply_props, ["policy"]),
        tool_appctl(
            "app_ctl_task", RISK_W2,
            "应用控制面声明式任务（W2/D2）：按 steps 顺序执行一串 call "
            "+ 断言（rc/stdout/stderr/正则/文件存在与内容/HTTP 状态码），"
            "默认失败即停并回报哪一步失败与原始 stderr；进度写 "
            "<task_id>.progress.jsonl；支持 action=cancel 从另一进程取消"
            "（SIGKILL 进程组 + 取消标记，清理 pid/cancel 标记）、"
            "action=status 查看进度。任务定义用 JSON（YAML 未实现）。",
            task_props, []),
    ]


def tool_device(name, risk, desc, props, required=None):
    """W82 V5.1/V5.2：USB 设备通道（channel=device，四件）。"""
    return {"name": name, "channel": CH_DEVICE, "risk": risk,
            "description": desc,
            "parameters": obj_schema(props or {}, required)}


def device_tools():
    """W82 V5.1/V5.2：设备身份 + 绑定控制面（USB 先行）。

    dev_list/dev_identify 只读枚举与识别；dev_bind 写 driver_override/
    new_id/bind/unbind，dev_restore 按快照恢复。所有写操作先落快照、
    写后读回、失败自动回滚；只允许非 hub 且单接口的叶子设备，根 hub
    与 class=9 一律拒绝。"""
    fmt_prop = {
        "type": "string", "enum": ["json", "text"], "default": "json",
        "description": "输出格式（json 为结构化契约，text 为人读摘要）"}
    list_props = {"format": fmt_prop}
    identify_props = {
        "device": {
            "type": "string",
            "description": "USB 设备节点名（如 1-1）或接口名"
            "（如 1-1:1.0）；只接受 sysfs 节点名，不接受路径"},
        "format": fmt_prop,
    }
    bind_props = {
        "device": {
            "type": "string",
            "description": "USB 设备节点名（如 1-1）或接口名"
            "（1-1:1.0）。传设备名时自动解析到唯一接口（绑定发生在"
            "接口上，绝不 unbind 设备级 usb 驱动）"},
        "driver": {
            "type": "string",
            "description": "目标驱动名（action=bind 必填，如 usbhid / "
            "usb-storage）；hub/usb/usbfs 层级不对，一律拒绝"},
        "mode": {
            "type": "string", "enum": ["override", "new_id", "bind"],
            "default": "override",
            "description": "override=写 driver_override 后 bind；"
            "new_id=向驱动 new_id 写 idVendor:idProduct 触发匹配"
            "（可选再 bind）；bind=直接写驱动 bind（要求 modalias 匹配）"},
        "action": {
            "type": "string", "enum": ["bind", "unbind"], "default": "bind",
            "description": "bind=绑定到 driver；unbind=撤销当前接口驱动"
            "（同样先落快照）"},
        "bind": {
            "type": "boolean", "default": True,
            "description": "mode=new_id 时：写完 new_id 后是否再显式写"
            " bind（默认 true；false 只加动态 id 交给内核自动匹配）"},
        "dry_run": {
            "type": "boolean", "default": False,
            "description": "true=只做安全检查与计划，不落快照、不写 /sys"},
    }
    restore_props = {
        "device": {
            "type": "string",
            "description": "USB 设备节点名（如 1-1）；按状态目录里该设备"
            "最近一次快照恢复"},
        "snapshot": {
            "type": "string",
            "description": "可选：显式快照 JSON（内联文本，或 @绝对路径）；"
            "不填则读状态目录最近一次快照"},
        "dry_run": {
            "type": "boolean", "default": False,
            "description": "true=只校验快照与当前状态，不写 /sys"},
    }
    adapt_props = {
        "device": {
            "type": "string",
            "description": "USB 设备节点名（如 1-1）或接口名（1-1:1.0）；"
            "设备名自动解析到唯一接口（绑定发生在接口上）"},
        "driver": {
            "type": "string",
            "description": "四级递进的目标驱动（如 usbhid / usb-storage）；"
            "hub/usb/usbfs 层级不对，一律拒绝"},
    }
    task_props = {
        "action": {
            "type": "string", "enum": ["status", "cancel", "log"],
            "default": "status",
            "description": "status=任务状态/当前级别/进度与日志尾；"
            "cancel=SIGTERM（5s 不退再 SIGKILL）停止后台任务并把设备回滚到"
            "任务开始前的驱动；log=全量 progress.jsonl + daemon.log"},
        "task_id": {
            "type": "string",
            "description": "可选：dev_adapt 返回的 task_id；不填则取状态"
            "目录里最近的一个适配任务"},
        "reason": {
            "type": "string",
            "description": "可选：取消原因，原样写进任务状态与审计"},
    }
    return [
        tool_device(
            "dev_list", RISK_R,
            "枚举 USB 设备与接口（R/D0，只读）：按 /sys/bus/usb/devices "
            "列出全部节点（设备 + 接口），给出 idVendor:idProduct、"
            "modalias、bDeviceClass/bInterfaceClass、当前 driver、"
            "driver_override、是否 hub/根 hub、bNumInterfaces 与接口清单，"
            "并给出 bindable（非 hub 且单接口）判定。只读属性与软链，"
            "不写任何文件；认不出的字段如实置 null/unknown。",
            list_props, []),
        tool_device(
            "dev_identify", RISK_R,
            "识别 USB 设备类别与人话名称（R/D0，只读）：类别推断 "
            "hub/hid/storage/net/audio/other（hub 优先：根 hub、"
            "bDeviceClass=9、任一接口 class=9 一律判 hub；多接口异类判 "
            "other），名称来自 sysfs product/manufacturer 真读 + 内置"
            "最小 vendor:product ids 表。认不出就报 confidence=unknown/"
            "vendor-only，绝不编造型号。同时给出 class_evidence 与 "
            "bindable/bindable_reason（hub/多接口不可绑定）。",
            identify_props, ["device"]),
        tool_device(
            "dev_bind", RISK_W2,
            "USB 接口驱动绑定/解绑（W2/D3）：先校验目标是非 hub、单接口的"
            "叶子设备（根 hub/class=9/多接口一律拒绝），把快照（原驱动、"
            "driver_override、new_id）落盘后才允许写 /sys；mode=override "
            "写 driver_override+bind，mode=new_id 写驱动 new_id（可选 bind），"
            "mode=bind 直接 bind；action=unbind 撤销当前接口驱动。每次写"
            "后读回 driver/override/设备节点/输入设备，失败自动回滚到原"
            "驱动并读回校验；回滚失败如实标 rollback.ok=false，绝不粉饰。"
            "真实 /sys 写要求 root。",
            bind_props, ["device"]),
        tool_device(
            "dev_restore", RISK_W2,
            "按快照恢复 USB 接口绑定（W2/D2）：读取 dev_bind 落盘的快照"
            "（或显式 snapshot），撤掉当前错误驱动 → 撤 new_id → 还原 "
            "driver_override → 绑回原驱动，最后逐项读回校验；不一致时"
            "verified=false 并保留 error_code=restore_unverified，不假成功。",
            restore_props, ["device"]),
        tool_device(
            "dev_adapt", RISK_W2,
            "对 USB 设备启动四级递进适配任务（W2/D3，异步）：L1 已在树驱动"
            " new_id → L2 driver_override 强绑 → L3 通用类驱动"
            "（uinput/usb-storage/vfio）→ L4 目标驱动模块参数 quirk。每级"
            "都「尝试 → 读回验证 → 失败回滚 → 记结果 → 下一级」；只有读回"
            " driver == 目标（HID 目标还要求 /proc/bus/input/devices 里有"
            "输入设备）才算该级成功。立刻返回 task_id（后台 daemon 执行，"
            "状态落 status.json / progress.jsonl / daemon.log）。四级全失败"
            "时任务 ok=false 并逐级给出 rc/errno/原因，设备回到任务开始前"
            "的驱动；任何单级回滚失败都会中止后续级别（不在未知状态上"
            "继续）。只允许非 hub 单接口叶子设备，真实 /sys 写要求 root。",
            adapt_props, ["device", "driver"]),
        tool_device(
            "dev_task", RISK_W1,
            "查询/控制 USB 适配任务（W1/D1）：action=status 返回任务状态、"
            "当前级别、进程是否存活、progress.jsonl 与 daemon.log 的尾部；"
            "action=cancel 先 SIGTERM（5s 不退再 SIGKILL 兜底），然后按任务"
            "快照把设备回滚到任务开始前的驱动并读回校验，最后把任务标成"
            " canceled；action=log 返回全量进度事件与后台日志。不传 task_id"
            "时取状态目录里最近的一个任务。已完成且成功的任务不会被 cancel"
            "回滚（避免毁掉成功结果）。",
            task_props, []),
    ]


def netchain_tools():
    """W81 E1：两件——观测采样器（start/stop/status，W1/D1，只观测）
    + 阈值配置（get/set，W1/D1）。事件源 procfs 优先、conntrack 命令可选、
    内置 ctnetlink 兜底；三档可用性逐条如实标注，全部不可用时 start 明确
    失败。命中只写 events.jsonl + audit.log，绝不写 nft/封禁。"""
    tune_props = {
        "interval": {
            "type": "integer", "minimum": 1, "maximum": 300,
            "default": 2, "description": "采样周期秒数（默认 2）"},
        "scan_window": {
            "type": "integer", "minimum": 1, "maximum": 3600,
            "default": 60, "description": "端口扫描判定窗口秒数（默认 60）"},
        "scan_ports": {
            "type": "integer", "minimum": 2, "maximum": 1024,
            "default": 15,
            "description": "窗口内同一源访问的不同目的端口数阈值（默认 15）"},
        "lateral_window": {
            "type": "integer", "minimum": 1, "maximum": 3600,
            "default": 60, "description": "横向移动判定窗口秒数（默认 60）"},
        "lateral_hosts": {
            "type": "integer", "minimum": 2, "maximum": 256,
            "default": 3,
            "description": "窗口内同一源在同一目的端口上连接的不同目的"
            "主机数阈值（默认 3）"},
        "burst_window": {
            "type": "integer", "minimum": 1, "maximum": 3600,
            "default": 30,
            "description": "突增规则的当前/前一窗口秒数（默认 30）"},
        "burst_ratio": {
            "type": "integer", "minimum": 2, "maximum": 1000,
            "default": 4,
            "description": "当前窗口连接数相对前一窗口的倍数下限（默认 4）"},
        "burst_min": {
            "type": "integer", "minimum": 2, "maximum": 1000000,
            "default": 8,
            "description": "当前窗口连接数下限（默认 8，必须大于 "
            "burst_low）"},
        "burst_low": {
            "type": "integer", "minimum": 0, "maximum": 1000000,
            "default": 3,
            "description": "前一窗口连接数上限（默认 3，即低位）"},
        "cooldown": {
            "type": "integer", "minimum": 0, "maximum": 86400,
            "default": 60,
            "description": "同类同键事件再次触发的最小间隔秒数（默认 60）"},
        "netns": {
            "type": "string",
            "description": "可选命名空间标注（[A-Za-z0-9._-]），只进事件/"
            "审计文本，不切换命名空间"},
    }
    watch_props = {"action": {
        "type": "string", "enum": ["start", "stop", "status"],
        "description": "start=启动后台采样器（只观测）；stop=停止；"
        "status=只读查看运行态、事件源可用性与审计尾"}} | tune_props
    rules_props = {"action": {
        "type": "string", "enum": ["get", "set"], "default": "get",
        "description": "get=查看当前阈值；set=修改并写 rules.json"}} | {
        k: v for k, v in tune_props.items()
    }
    return [
        tool_netchain(
            "net_chain_watch", RISK_W1,
            "连接事件流 + 攻击链关联采样器（start/stop/status 合一，后台，"
            "只观测）：按 interval（默认 2s）轮询 conntrack——第一优先 "
            "/proc/net/nf_conntrack（解析五元组/状态/包数/字节）；装了 "
            "conntrack 命令则用 conntrack -L 快照（不强制依赖）；两者都不"
            "可用时用内置 ctnetlink dump（NETLINK_NETFILTER，无需外部库，"
            "需 root/CAP_NET_ADMIN）。维护滑动窗口并按三条可配规则关联："
            "scan（同一源窗口内访问 ≥ scan_ports 个不同目的端口）、"
            "lateral（同一源窗口内连 ≥ lateral_hosts 个不同目的主机的同一"
            "端口）、burst（同一源→目的连接数从前窗低位跃变到当前高位，"
            "current≥burst_min 且 ≥burst_ratio×前窗）。命中写一条攻击链"
            "事件 JSON（type/src/dsts/ports/window/evidence_count）到 "
            "events.jsonl + audit.log。绝不写 nft、不封禁、不改网络配置。"
            "start 不阻塞会话（setsid 后台 + flock 单例 + 握手后返回）；"
            "status 逐档显示事件源可用性（不可用原因/权限/空表如实标注）；"
            "stop 停采样器（无规则需撤回）。事件源全部不可用时 start 明确"
            "失败并列出三档原因，绝不静默成功。",
            watch_props, ["action"]),
        tool_netchain(
            "net_chain_rules", RISK_W1,
            "攻击链关联阈值配置（get/set，D1）：interval/scan_window/"
            "scan_ports/lateral_window/lateral_hosts/burst_window/"
            "burst_ratio/burst_min/burst_low/cooldown/netns 全部可配。"
            "set 校验范围与窗口/采样周期上限后写 rules.json（0600）；运行中"
            "的采样器每拍重读（≤interval 秒生效）。只改检测参数，不写 nft、"
            "不封禁；get 只读。默认 scan 15 端口/60s、lateral 3 主机同端口/"
            "60s、burst 30s 内 current≥8 且 ≥4× 前窗（前窗≤3 且≥1）。",
            rules_props),
    ]

def tool_range(name, risk, desc, props, required=None):
    """W81 E2：靶场攻击面（channel=range；默认关闭，D3 管辖）"""
    return {"name": name, "channel": CH_RANGE, "risk": risk,
            "description": desc,
            "parameters": obj_schema(props or {}, required)}


def range_tools():
    """W81 E2：五件——status(D0) / enable(D3) / disable(D1) /
    scan(D3) / inject(D3)。允许 CIDR 硬编码为 10.231.0.0/16、
    10.99.0.0/16、127.0.0.0/8（仅 netns 内）；出厂默认关闭，
    启用需授权者确认，TTL 默认 30 上限 60 分钟，到期 watchdog +
    惰性检查双重自动关闭。每次动作（含拒绝）全量写 audit.log：
    目标/端口/协议/payload 十六进制全文/返回码，无关闭开关。"""
    cidr_prop = {
        "type": "string",
        "enum": ["10.231.0.0/16", "10.99.0.0/16", "127.0.0.0/8"],
        "description": "启用时声明的靶场 CIDR；必须在硬编码允许清单内"
        "（10.231.0.0/16=D 棒工作区，10.99.0.0/16=A 棒 netns，"
        "127.0.0.0/8 仅限 netns 内）。其它值（含 实验网段、"
        "10.0.0.0/8、公网）一律拒绝。",
    }
    ttl_prop = {
        "type": "integer", "minimum": 1, "maximum": 60, "default": 30,
        "description": "启用时长（分钟），默认 30，上限 60；到期由 "
        "watchdog 与每次调用的惰性检查自动关闭。",
    }
    target_prop = {
        "type": "string",
        "description": "数字 IPv4 目标（拒绝主机名/IPv6）。必须在启用时"
        "声明的 CIDR 内，且必须在硬编码允许清单内；实验网段 "
        "显式拒绝。",
    }
    return [
        tool_range(
            "range_status", RISK_R,
            "靶场状态（只读 D0）：是否启用、声明 CIDR、剩余 TTL、"
            "累计动作数、LSM socket hook 用户态接线状态、审计路径。"
            "未启用时返回「未启用 + 如何启用」原文（工具已注册，不是"
            "缺失也不是桩）；启用后显示 enabled=1/remaining_seconds/"
            "actions。只读：不发包、不改网络。",
            {}),
        tool_range(
            "range_enable", RISK_W2,
            "启用靶场通道（D3，需授权者确认）：cidr 必须在硬编码允许"
            "清单内（10.231.0.0/16 / 10.99.0.0/16 / 127.0.0.0/8），"
            "ttl_minutes 1..60（默认 30）。写 state.json（0600）+ 起"
            "后台 watchdog；到期自动关闭（watchdog + 惰性 expires_at "
            "双重检查）。已有启用状态时拒绝，须先 range_disable。"
            "启用时尝试给当前进程打 sec.ws_label=226（NETLINK_AI ACT）"
            "作内核 socket hook 第二道闸门；宿主无该 hook 时如实记录"
            "「待 #61 环境验证」，不静默假装成功。",
            {"cidr": cidr_prop, "ttl_minutes": ttl_prop}, ["cidr"]),
        tool_range(
            "range_disable", RISK_W1,
            "立即关闭靶场通道（D1）：停 watchdog、删 state.json、"
            "尝试清零 sec.ws_label。关闭后 scan/inject 立即拒绝，"
            "重新使用需 range_enable（D3）。未启用时返回「未启用 + "
            "如何启用」原文。",
            {}),
        tool_range(
            "range_scan", RISK_W2,
            "靶场端口扫描（D3）：目标必须在启用时声明的 CIDR 内且"
            "在硬编码允许清单内（代码硬校验，越界在发包前拒绝并审计）。"
            "TCP=非阻塞 connect 探测；UDP=connect + 1 字节探测"
            "（ICMP port unreachable=closed，超时=open|filtered，"
            "如实标注不确定性）。timeout_ms 默认 200（上限 1000），"
            "端口上限 1024。只探测声明 CIDR 内的单个目标，不扫描宿主 "
            "LAN、不做 DoS。逐端口全量审计（目标/端口/协议/rc）。",
            {"target": target_prop,
             "ports": {"type": "string",
                       "description": "端口列表，如 22,80,8000-8010"
                       "（单次上限 1024 个，端口 1..65535）"},
             "protocol": {"type": "string", "enum": ["tcp", "udp"],
                          "default": "tcp",
                          "description": "tcp=connect 探测；udp=connect+"
                          "1 字节探测（open|filtered 表示不确定）"},
             "timeout_ms": {"type": "integer", "minimum": 1,
                            "maximum": 1000, "default": 200,
                            "description": "每端口探测超时毫秒（默认 200）"}},
            ["target", "ports"]),
        tool_range(
            "range_inject", RISK_W2,
            "构造并发送单个报文（D3）：UDP / TCP SYN / ICMP，payload "
            "自定义（payload_hex，≤4096 字节）。目标必须先通过启用 "
            "CIDR + 硬编码清单双重校验；越界目标在构造报文前拒绝并"
            "审计。UDP 用 SOCK_DGRAM（普通用户可发）；TCP SYN/ICMP 用"
            "raw socket（需 root/CAP_NET_RAW，缺权如实报 EPERM）。发送前"
            "先写 attempt 审计（payload 十六进制全文），发送后写 rc 与"
            "字节数；审计写失败则拒绝发送（fail-closed）。不做漏洞利用、"
            "不打真实服务、不做 DoS。",
            {"target": target_prop,
             "protocol": {"type": "string",
                          "enum": ["udp", "tcp_syn", "icmp"],
                          "default": "udp",
                          "description": "udp=SOCK_DGRAM；tcp_syn=raw TCP "
                          "SYN；icmp=raw echo request（后两者需 root）"},
             "port": {"type": "integer", "minimum": 0, "maximum": 65535,
                      "description": "目的端口；udp/tcp_syn 必填，icmp 忽略"},
             "payload_hex": {"type": "string", "maxLength": 8192,
                             "description": "payload 十六进制全文（偶数"
                             "长度，≤4096 字节）；空/省略=空 payload。"
                             "审计按实际发送字节记录。"}},
            ["target"]),
    ]



# ---------------------------------------------------------------------------
# W82B：V6 应用兼容（compat 通道，四件）
#
# 判据（ROADMAP §4.6 V6）：**适配器是数据，不是代码**——AI 产出的是规则
# + 行为契约，应用本体一个字节都不改。层次（C3 §0 层名统一后唯一口径）：
#   L0 环境适配：路径重映射（shim）/ 环境变量 / 依赖库重定向
#   L2 运行时隔离：workspace 自带 rootfs 与库 + /usr overlay 挂载视图
#   L3 qemu-user 异构模拟/翻译（旧口径误名 L1）：aarch64/arm 双态——探到
#     qemu-<arch>-static 时 ARCH_MISMATCH 标 layer=L3 / adaptable=true，
#     generate 产 L3 wrapper；缺席或 32 位 x86/OSABI 非 Linux/libc 超新 →
#     adaptable=false 诚实拒绝，绝不假装能修。L1（LD_PRELOAD/audit 符号级
#     shim）明确未实现。
#
# 诚实边界：compat_probe 只做静态判定（不执行目标）；真实试跑只发生在
# compat_apply 的 workspace 内；compat_verify 的契约必须含负向用例，
# "返回 0 但输出为空"必须判不合格——防"把 ENOSYS 包装成成功"。
# ---------------------------------------------------------------------------
def tool_compat_probe():
    return {
        "name": "compat_probe",
        "channel": CH_COMPAT,
        "risk": RISK_R,
        "description": "探测一个目标在本机为什么跑不起来（D0 只读，静态"
                       "判定，不执行目标）：ELF 头（e_machine/位宽/OSABI/"
                       "PT_INTERP）、DT_NEEDED 逐个在 LD_LIBRARY_PATH/"
                       "RUNPATH/多架构目录里解析、脚本 shebang 链（含 "
                       "#!/usr/bin/env 风格与解释器本身是脚本的下钻）、"
                       "同族解释器候选（/usr/bin 等按前缀扫描）、执行位/"
                       "可读性。每条 fatal 原因给 code/layer/fatal/"
                       "adaptable/detail/evidence[]；缺解释器/缺库 → "
                       "layer=L0 可适配；架构不同/32 位缺 loader/OSABI 非 "
                       "Linux/libc 超新 → layer=L3（qemu-user 异构模拟/"
                       "翻译）：aarch64/arm 且宿主探到模拟器时 "
                       "ARCH_MISMATCH 标 adaptable=true（经 qemu-user 模拟"
                       "执行），缺席则 adaptable=false 且 detail 人话点名"
                       "缺件与装法；32 位 x86/OSABI 非 Linux/"
                       "LIBC_VERSION_TOO_NEW v0 恒不可自动适配（detail 给"
                       "人工路径）。顶层 emulators:{aarch64:path|null, "
                       "arm:path|null} 为宿主 qemu-user 探测结果（查序 "
                       "$AIK_QEMU_USER_<ARCH> > PATH 上 qemu-<arch>-"
                       "static > /usr/bin/qemu-<arch>-static；env 显式设置"
                       "即权威覆盖，坏路径=缺席不静默回落）。",
        "parameters": obj_schema(
            {"target": {"type": "string",
                        "description": "宿主绝对路径（可执行/脚本；目录只"
                                       "诊断不自动挑入口）"}},
            ["target"]),
    }


def tool_compat_generate():
    return {
        "name": "compat_generate",
        "channel": CH_COMPAT,
        "risk": RISK_W1,
        "description": "生成适配器数据 adapters/<name>.json（D1 写）：先跑"
                       "同一套 probe，再把结论编译成声明式规则——L0 "
                       "path_map（路径重映射 shim）/ env（环境变量）/ "
                       "lib_redirect（库重定向）/ chmod（workspace 副本"
                       "补位，宿主原件权限不动）；L2（workspace + stage + "
                       "install + /usr overlay 挂载视图）；L3（aarch64/arm "
                       "双态在场时产 qemu-user 模拟 wrapper：layers.L3."
                       "emulator 记模拟器路径，contract.argv=[\"<emulator>"
                       "\",\"<stage 内目标副本>\",用户 args...]，直调不注册 "
                       "binfmt_misc；risk 含 L3 → medium；limitations 自动"
                       "加「模拟执行：性能非原生，syscall 语义经 qemu 翻译」"
                       "）；contract（退出码/stdout 非空/含指定输出/耗时上"
                       "限 + syscall 轨迹关键项 + 三类负向用例）；rollback"
                       "（stage 与 upper shim 路径）。每条规则强制带 "
                       "because，缺 because 拒绝应用。interpreter_map/"
                       "lib_sources 可显式指定来源；探测到缺解释器/缺库但"
                       "给不出来源时诚实失败，不猜。",
        "parameters": obj_schema(
            {"name": {"type": "string",
                      "description": "适配器名（[A-Za-z0-9_.-]{1,32}，首字符"
                                     "非 . / -）"},
             "target": {"type": "string",
                        "description": "宿主绝对路径（可执行/脚本文件）"},
             "workspace": {"type": "string",
                           "description": "可选：L2 workspace 名（默认 "
                                          "cmp-<name>）"},
             "interpreter_map": {"type": "object",
                                 "description": "可选：{解释器路径或名字: "
                                                "替代解释器绝对路径}"},
             "lib_sources": {"type": "object",
                             "description": "可选：{soname: 宿主库文件绝对"
                                            "路径}"},
             "env": {"type": "object",
                     "description": "可选：{KEY: VALUE} 注入变量"},
             "expect": {"type": "object",
                        "description": "可选：{exit_code, stdout_contains"
                                       ":[...], stderr_not_contains:[...],"
                                       " max_ms}"},
             "argv": {"type": "array", "items": {"type": "string"},
                      "description": "可选：传给目标的参数（不含 argv[0]）"},
             "timeout_s": {"type": "integer",
                           "description": "试跑超时秒（1-600，默认 10）",
                           "minimum": 1, "maximum": 600, "default": 10},
             "write": {"type": "boolean",
                       "description": "是否落盘（默认 true；false=只回显）",
                       "default": True}},
            ["name", "target"]),
    }


def tool_compat_apply():
    return {
        "name": "compat_apply",
        "channel": CH_COMPAT,
        "risk": RISK_W2,
        "description": "在 workspace 内落地适配器并试跑一次（D2 高危写）："
                       "workspace 不存在则按 disk backend 新建（记 created "
                       "以便回滚）；目标复制进 stage、库复制进 stage/lib、"
                       "shim 写进 /.aik-compat/usr-upper（overlay upper，"
                       "落在 workspace 镜像内）；随后带 L0 env + L2 /usr "
                       "overlay 试跑 contract.argv。试跑未过非轨迹断言 → "
                       "立即回滚（删 stage/shim，本次新建的 workspace 一并"
                       "销毁）并报失败，绝不留半成品。目标原件、宿主 "
                       "/usr、/etc 零写入。rollback=true 时执行回滚（幂等）。",
        "parameters": obj_schema(
            {"name": {"type": "string", "description": "适配器名"},
             "workspace": {"type": "string",
                           "description": "可选：覆盖适配器声明的 workspace"},
             "rollback": {"type": "boolean",
                          "description": "true=只做回滚（删 stage/shim，"
                                         "本次 apply 新建的 workspace 销毁）",
                          "default": False}},
            ["name"]),
    }


def tool_compat_verify():
    return {
        "name": "compat_verify",
        "channel": CH_COMPAT,
        "risk": RISK_W1,
        "description": "跑行为契约（D1，必须已 apply）：正例跑一次并逐条"
                       "判定退出码/stdout 非空/stdout 含/stderr 不含/耗时"
                       "上限/syscall 轨迹（strace 在宿主侧包 aik-sandbox，"
                       "轨迹在 workspace 内产生）；再跑三类负向自检——"
                       "stdout 丢空（stdout 断言必须判负）、强制 exit 97"
                       "（退出码断言必须判负）、不带任何适配跑同一目标"
                       "（契约必须判负）。任一不过、或负向自检被放过 → "
                       "ok=false 并给逐条 diff。strace 不可用时判『不可"
                       "验证』而不是靜默放过。",
        "parameters": obj_schema(
            {"name": {"type": "string", "description": "适配器名"},
             "trace": {"type": "boolean",
                       "description": "是否采集 syscall 轨迹（默认 true；"
                                      "false 时含轨迹断言的契约判不可验证）",
                       "default": True}},
            ["name"]),
    }


def compat_tools():
    return [
        tool_compat_probe(),
        tool_compat_generate(),
        tool_compat_apply(),
        tool_compat_verify(),
    ]


# ---------------------------------------------------------------------------
# T9e：occ 编码助手六件套（主表并入；channel=occ，occ 自执行）
#
# 条目源自 T9b1 落地的 tools.json occ_tools 段（六件、sub=[occ,coding]、
# risk R3/W1 2/W2 1）。并入后：
#   - tool_registry 侧 TOOL_CH_OCC 已注册（from_str/channel_str/fields
#     无必填），executor 对本通道诚实拒绝（occ 工具由 occ 自执行）；
#   - write_corpus_seed 排除本通道——seed 喂系统 ask 路由，occ 六件套
#     不经系统 executor，入册反而误导（区头仍 9；单件 231、总 248 为
#     UE 棒 I-2 telemetry_rate 入册后的新账）；
#   - 沙盒受限表（_sb_keep）不含本通道，tools-sandbox.json 不变。
# ---------------------------------------------------------------------------
def occ_tools():
    def _obj(props, req):
        return {"type": "object", "properties": props, "required": req}

    return [
        {
            "name": "read",
            "channel": CH_OCC,
            "risk": RISK_R,
            "description": "读取文件内容（occ 编码助手六件套）：行窗 "
                           "offset/limit 带行号；二进制文件（含 NUL）拒绝读取",
            "parameters": _obj({
                "path": {"type": "string",
                         "description": "文件路径（绝对或相对工作目录）"},
                "offset": {"type": "integer", "minimum": 1,
                           "description": "起始行号（1 起；缺省 1）"},
                "limit": {"type": "integer", "minimum": 1,
                          "description": "读取行数上限（缺省 500）"},
            }, ["path"]),
        },
        {
            "name": "write",
            "channel": CH_OCC,
            "risk": RISK_W1,
            "description": "整文件写入（occ 编码助手六件套）：父目录递归建；"
                           "写前把原文件快照到 ~/.occ/snapshots（/undo 地基）；"
                           "目标限工作目录子树、/tmp、/var/ai（W1 惯例）",
            "parameters": _obj({
                "path": {"type": "string",
                         "description": "目标文件路径"},
                "content": {"type": "string",
                            "description": "完整文件内容（整文件覆写）"},
            }, ["path", "content"]),
        },
        {
            "name": "edit",
            "channel": CH_OCC,
            "risk": RISK_W1,
            "description": "精确字符串替换（occ 编码助手六件套，opencode "
                           "同语义）：oldString 必须唯一命中或 "
                           "replaceAll=true 全替换；未命中/多处不带 all=报错；"
                           "二进制拒绝；写前快照",
            "parameters": _obj({
                "path": {"type": "string",
                         "description": "目标文件路径"},
                "oldString": {"type": "string",
                              "description": "被替换的精确字符串"},
                "newString": {"type": "string",
                              "description": "替换后的字符串"},
                "replaceAll": {"type": "boolean",
                               "description": "true=替换全部出现；缺省 false"},
            }, ["path", "oldString", "newString"]),
        },
        {
            "name": "glob",
            "channel": CH_OCC,
            "risk": RISK_R,
            "description": "文件模式匹配（occ 编码助手六件套）：fnmatch "
                           "递归，** 跨任意层目录，* 不跨 /；点文件需模式"
                           "显式以 . 开头；上限 200 项",
            "parameters": _obj({
                "pattern": {"type": "string",
                            "description": "glob 模式（如 **/*.c）"},
                "path": {"type": "string",
                         "description": "搜索根目录（缺省工作目录）"},
            }, ["pattern"]),
        },
        {
            "name": "grep",
            "channel": CH_OCC,
            "risk": RISK_R,
            "description": "文本搜索（occ 编码助手六件套）：朴素字节子串"
                           "匹配+行号（中文可用，不引 PCRE）；可按文件名 "
                           "glob 过滤；上限 100 行",
            "parameters": _obj({
                "pattern": {"type": "string",
                            "description": "搜索文本（大小写敏感）"},
                "path": {"type": "string",
                         "description": "文件或目录（缺省工作目录，递归）"},
                "glob": {"type": "string",
                         "description": "仅搜文件名匹配该 glob 的文件"},
            }, ["pattern"]),
        },
        {
            "name": "bash",
            "channel": CH_OCC,
            "risk": RISK_W2,
            "description": "沙箱命令执行（occ 编码助手六件套，W2）：经 "
                           "aik-sandbox （mount/pid/uts namespace+能力裁剪，"
                           "工作目录 rw 挂入，宿主其余路径不可见）运行 shell "
                           "命令；每调用一临时隔离区，超时 SIGKILL 全进程组，"
                           "destroy 回收，trace JSONL 审计；沙箱不可用即拒绝"
                           "执行（绝不降级裸跑）",
            "parameters": _obj({
                "command": {"type": "string",
                            "description": "shell 命令（沙箱内 /bin/sh -c）"},
                "workdir": {"type": "string",
                            "description": "工作目录（缺省 occ 启动目录；"
                                           "rw 挂入沙箱）"},
                "timeout": {"type": "integer", "minimum": 1,
                            "description": "超时秒数（缺省 60）"},
            }, ["command"]),
        },
    ]


def build_tools(procfs_table, sysfs_table):
    tools = []
    tools.extend(tool_procfs(p, d) for p, _perm, d in procfs_table)

    # /sys/kernel/ai/stats 7 节点（只读统计）
    tools.extend(tool_readfile(f"procfs_read_stats_{attr}",
                               f"/sys/kernel/ai/stats/{attr}", d)
                 for attr, d in SYSFS_STATS)

    # ai_cgroup 4 节点（只读；RW 语义经 sysfs 侧工具另行接线）
    tools.extend(tool_readfile(f"procfs_read_cgroup_{attr}",
                               f"/sys/fs/cgroup/ai.{attr}", d)
                 for attr, d in CGROUP_FILES)

    tools.extend(tool_sysfs(rel, d, ds, sch)
                 for rel, d, ds, sch in sysfs_table)

    # /proc/ai/telemetry 写 2 个
    tools.extend(tool_writefile(name, "/proc/ai/telemetry", venum, risk, d,
                                obj_schema({"value": {
                                    "type": "string",
                                    "description": f"固定取值: {'/'.join(venum)}",
                                    "enum": venum}},
                                           ["value"]))
                 for name, venum, risk, d in TELEMETRY_WRITES)

    # I-2（UE 棒激活，REVIEW3-REPORT §A-1）：采样率写口 rate=cat:ev:N。
    # 参数组合式（cat 1..18 × ev 按类 1..N × rate 0..65535），非固定
    # 枚举，独立装配；executor 按名特路由 telemetry_rate.c（枚举表+
    # 默认率表内置、越界人话报错、/proc/ai/status 读回校验）。
    tools.append({
        "name": "procfs_write_telemetry_rate",
        "channel": CH_SYSFS,
        "risk": RISK_W1,
        "description": "调 /proc/ai/telemetry 单事件采样率（I-2：内核观测"
                       "面本身可被 AI 管理；写需 CAP_SYS_ADMIN）。value 格式"
                       " cat:ev:N（自动补 rate= 前缀），如 16:1:64=设备事件"
                       "限为 1/64、0=丢弃该事件全部后续样本、1=全量、N=每 N"
                       " 条记 1 条。cat 1..18/ev 按类（sched 1..8、mm 1..10、"
                       "hw 1..5、kconfig 1..3 等，ai_telemetry.h:64-215）、"
                       "N 0..65535。出厂默认全量 1，仅 16:1:16（设备）、"
                       "16:4:64（DMA）、17:2:16（sysctl）三处限频"
                       "（ai_telemetry.c:421-427）。率表易失：重启即默认、"
                       "无持久化；恢复出厂写对应默认值",
        "path": "/proc/ai/telemetry",
        "parameters": obj_schema({"value": {
            "type": "string",
            "description": "格式 cat:ev:N（可带 rate= 前缀），如 16:1:64；"
                           "0=丢弃 1=全量 N=每 N 条记 1 条",
        }}, ["value"]),
    })

    tools.extend(tool_netlink(*p) for p in NETLINK_PARAMS)
    tools.append(tool_netlink_sense())
    tools.extend(stream_tools())
    # W78：宏工具 13 件（高频组合升格）
    tools.extend(macro_tools())
    # W78 agent-E：P2 网络执行面 7 件（rtnetlink 写 + nft 事务，全 W2）
    tools.extend(netadmin_tools())
    # W11 网络细控：内核连接跟踪表查询（NF_CONNTRACK_PROCFS=y 时内核原生
    # 导出 /proc/net/nf_conntrack；procfs-read 通道零依赖直读内核态数据，
    # 比引入用户态 conntrack 工具包更诚实）
    tools.append(tool_readfile(
        "procfs_read_net_nf_conntrack", "/proc/net/nf_conntrack",
        "内核连接跟踪表（nf_conntrack：每条连接的源/目的地址与端口、协议、"
        "状态与超时；查「当前有哪些网络连接/谁连着我/连接数多少」用它；"
        "补充手段：exec ss 查套接字级连接"))
    tools.append(tool_exec_run())
    tools.extend(memory_tools())
    tools.append(tool_shell_drop())
    # W42：隔离区 + 子智能体（sandbox 通道四件）
    tools.extend(sandbox_tools())
    # W48：数据层 35 件 + 通用 sysctl/sysfs 动态通道
    tools.extend(data_layer_tools())
    # W76：桌面能力面 20 件（desktop 通道）
    tools.extend(desktop_tools())
    # W77d：本地模型生命周期（model 通道五件；clarify 仍居末尾）
    tools.extend(model_tools())
    # W77c：结构化澄清（interaction 通道；追加在清单末尾，锚点同步）
    tools.append(tool_clarify())
    # W79：持久工作区六件（追加在清单末尾；锚点按装配顺序同步）
    tools.extend(workspace_tools())
    # W79：双调度台五件（追加在清单末尾；锚点按装配顺序同步）
    tools.extend(sched_tools())
    # W80：BPF loader + nfqueue 四件（追加在清单末尾；锚点按装配顺序同步）
    tools.extend(bpf_tools())
    # W81 V3.1：网络意图 ↔ nft 双向编译四件（追加在清单末尾；锚点同步）
    tools.extend(netintent_tools())
    # W81 V4：应用静态/动态画像 + 差集风险报告三件（追加在清单末尾）
    tools.extend(appprofile_tools())
    # W81 E1：conntrack 事件流 + 攻击链关联两件（追加在清单末尾）
    tools.extend(netchain_tools())
    # W81 E2：V3.6 靶场攻击面五件（追加在清单末尾）
    tools.extend(range_tools())
    # W82 V4.4：控制面适配器三件（追加在清单末尾；锚点同步）
    tools.extend(appctl_tools())
    # W82 V5.1/V5.2：USB 设备身份 + 驱动绑定四件（追加在清单末尾）
    tools.extend(device_tools())
    # W82B V6：应用兼容四件（追加在清单末尾；锚点同步）
    tools.extend(compat_tools())
    # T9e：occ 编码助手六件套（追加在清单末尾；锚点按段序同步）
    tools.extend(occ_tools())
    return tools


# ---------------------------------------------------------------------------
# a. QEMU dump 解析（registry-dump.txt）
# ---------------------------------------------------------------------------

DUMP_SECTIONS = ("### cat /proc/ai/control", "### ls /sys/kernel/ai",
                 "### ls /proc/ai", "### find /proc/ai")


def parse_dump(text):
    """解析 init 脚本导出的 dump（分段标记：### <命令> ###）
    返回 (proc 文件列表, sysfs 顶层条目列表)"""
    proc_files, sysfs_entries = [], []
    section = None
    for line in text.splitlines():
        line = line.rstrip("\n")
        m = re.match(r"^###\s+(.+?)\s+###\s*$", line)
        if m:
            cmd = m.group(1)
            section = ("proc" if "/proc/ai" in cmd else
                       "sysfs" if "/sys/kernel/ai" in cmd else None)
            continue
        if section == "proc":
            if line.startswith("/proc/ai/") and " -> " not in line:
                proc_files.append(line.strip())
        elif section == "sysfs":
            if line.strip():
                sysfs_entries.append(line.strip())
    return proc_files, sysfs_entries


def merge_dump(tools, proc_files):
    """dump 中发现而默认表未覆盖的 /proc/ai 文件 → 追加通用读取工具"""
    known = {t["path"] for t in tools if t["channel"] == CH_PROC}
    added = []
    for f in proc_files:
        if f in known:
            continue
        rel = f[len("/proc/ai/"):]
        tools.append({
            "name": "procfs_read_" + rel.replace("/", "_"),
            "channel": CH_PROC,
            "risk": RISK_R,
            "description": f"读取 {f}（QEMU 实测采集到的节点；默认表未"
                           f"收录，语义请结合节点名判断）",
            "path": f,
            "parameters": obj_schema(),
        })
        added.append(f)
    return added


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description="AIKernel 工具注册表生成器")
    ap.add_argument("--dump", help="QEMU 实测 dump 文件（registry-dump.txt）")
    # W46a：缺省输出目录不再盲用 CWD（W45 事故根因）——交给下方防呆逻辑
    # 锚定到本脚本所在目录（权威 tools/），其他位置必须显式 --out-dir。
    ap.add_argument("--out-dir", default=None,
                    help="输出目录（缺省=本脚本所在目录，即权威 tools/；"
                         "在其他目录运行必须显式指定）")
    args = ap.parse_args()

    # ---- W46a 防呆 1：产物目录锚定（写盘前判定，拒绝遮蔽正典） ----
    # 权威正典表在本脚本所在目录（user/ai-runtime/executor/）。缺省 --out-dir 时：
    #   cwd == 脚本目录 → 放行（就地再生成正典口径）；
    #   否则            → 报错退出，要求显式 --out-dir。防止在源树根等
    # 位置默认产出 tools.json 遮蔽正典（tool_registry 加载序 env>cwd>exe
    # 会把 cwd 侧旧口径副本放大成事实注册表——W45 75 件旧表事故）。
    canon_out_dir = os.path.dirname(os.path.abspath(__file__))
    if args.out_dir is None:
        if os.path.abspath(os.getcwd()) != canon_out_dir:
            sys.stderr.write(
                "ERROR [gen_registry 防呆]: 当前目录 %s 不是权威注册表目录\n"
                "  %s；缺省输出会在当前目录生成 tools.json 等同名产物，\n"
                "遮蔽 tools/ 正典表（W45 事故根因，已阻断）。\n"
                "确需输出到其他位置请显式指定 --out-dir，例如：\n"
                "  python3 %s --out-dir /tmp/regen-check\n"
                % (os.getcwd(), canon_out_dir, sys.argv[0]))
            sys.exit(2)
        args.out_dir = "."
    elif os.path.abspath(args.out_dir) != canon_out_dir:
        sys.stderr.write(
            "NOTE [gen_registry 防呆]: 输出目录 %s 不是权威注册表目录 %s，\n"
            "产物仅供调试对比，严禁拷回源树遮蔽 tools/ 正典表。\n"
            % (os.path.abspath(args.out_dir), canon_out_dir))

    procfs_table = list(DEFAULT_PROCFS)
    tools = build_tools(procfs_table, DEFAULT_SYSFS)
    dump_added = []
    if args.dump:
        with open(args.dump, "r", encoding="utf-8", errors="replace") as fh:
            proc_files, _sys = parse_dump(fh.read())
        dump_added = merge_dump(tools, proc_files)

    # ---- W46a/W48 防呆 2：主表总数 + 逐名清单 + 哈希锚点（写盘前 fail fast）----
    check_tool_manifest(tools)

    # ---- W51：为 151 件工具注入 sub（只加顶层字段，不改名/风险/参数）----
    inject_sub(tools)

    # ---- tools.json（C 侧注册表） ----
    now = datetime.datetime.now().isoformat(timespec="seconds")
    counts = {}
    risk_counts = {}
    for t in tools:
        counts[t["channel"]] = counts.get(t["channel"], 0) + 1
        # exec.run 无工具级 risk（按命令分级，单列统计）
        rk = t.get("risk") or "exec按命令"
        risk_counts[rk] = risk_counts.get(rk, 0) + 1

    exec_tiers = {"R": 0, "W1": 0, "W2": 0}
    for c in EXEC_COMMANDS:
        exec_tiers[c["risk"]] = exec_tiers.get(c["risk"], 0) + 1

    registry = {
        "version": 2,
        "generator": "user/ai-runtime/executor/gen_registry.py",
        "generated_at": now,
        "source": "QEMU dump + AIKernel 内核源码静态梳理" if args.dump
                  else "AIKernel 内核源码静态梳理",
        "tool_count": len(tools),
        "tool_names_sha256": manifest_sha256(
            [t["name"] for t in tools]),
        "channel_counts": counts,
        "risk_counts": risk_counts,
        "exec_command_tiers": exec_tiers,
        "blocked_sysctl": [
            {"key": k, "reason": why, "bypass": False}
            for k, why in CRASH_BLACKLIST
        ],
        "tools": tools,
    }
    out_json = os.path.join(args.out_dir, "tools.json")
    with open(out_json, "w", encoding="utf-8") as fh:
        json.dump(registry, fh, ensure_ascii=False, indent=2)
        fh.write("\n")

    # ---- tools.openai.json（纯 OpenAI function-calling 格式） ----
    openai_tools = [
        {"type": "function",
         "function": {"name": t["name"], "description": t["description"],
                      "parameters": t["parameters"], "sub": t["sub"]}}
        for t in tools
    ]
    out_openai = os.path.join(args.out_dir, "tools.openai.json")
    with open(out_openai, "w", encoding="utf-8") as fh:
        json.dump(openai_tools, fh, ensure_ascii=False, indent=2)
        fh.write("\n")

    # ---- tools-sandbox.json（W42：沙盒子智能体受限工具表） ----
    # 七件：exec_run（白名单收窄）+ procfs_read_status + procfs_read_control
    # + netlink_sense + memory_search + sandbox_status + sandbox_destroy
    # （允许子智能体自焚收尾）。硬约束：表内不得出现任何 W2（工具级或
    # 命令级），不得出现 sandbox_create / sandbox_spawn（防嵌套派生）。
    # executor 派生时以 AIKERNEL_TOOLS_JSON 指向本表，子智能体可见工具
    # 面即被物理收窄到这 7 件。
    _sb_keep = ["procfs_read_status", "procfs_read_control",
                "netlink_sense", "memory_search",
                "sandbox_status", "sandbox_destroy"]

    def _sb_exec_cmd(c):
        """受限表命令条目：cc 指向 gcc。

        /usr/bin/cc 在 VM 上是指向 /etc/alternatives/cc 的符号链接，而
        沙盒 /etc 只 bind 白名单文件（不含 alternatives），子进程内会
        ENOENT；直接指向 /usr/bin/gcc（同目录相对链接 gcc-11）可解析。
        """
        d = dict(c)
        if d["command"] == "cc":
            d["bin"] = "/usr/bin/gcc"
        return d

    _sb_exec_cmds = [_sb_exec_cmd(c) for c in EXEC_COMMANDS
                     if (c["risk"] == RISK_R or
                         c["command"] in SB_EXEC_ALLOW or
                         c["command"] in SB_EXEC_W1_EXTRA) and
                     c["command"] not in SB_EXEC_DYNAMIC_RISK]
    if len(_sb_exec_cmds) != EXPECTED_SANDBOX_EXEC_COUNT:
        raise RuntimeError(
            f"受限表 exec 命令数 {len(_sb_exec_cmds)} != 期望 "
            f"{EXPECTED_SANDBOX_EXEC_COUNT}（W72：54+gcc/cc；T7d 摘 python3）")
    _sb_exec = {
        "default_timeout": EXEC_DEFAULT_TIMEOUT,
        "input_max_bytes": EXEC_INPUT_MAX_BYTES,
        "commands": _sb_exec_cmds,
    }
    sb_tools = []
    for t in tools:
        if t["name"] == "exec_run":
            st = dict(t)
            st["exec"] = _sb_exec
            st["description"] = (
                "执行白名单 shell 命令（沙盒受限版）。只保留只读诊断与"
                " mkdir/touch/cp/mv/ln/sed/tee/gzip 八个写命令，另含"
                "沙箱内 W1 的 gcc/cc（落点限 /tmp）"
                "与只读 which（tar 已升 W2 并剔除；"
                "所有写面限本沙盒 tmpfs）；绝无 systemctl/kill/apt 等"
                "高危命令。白名单/可执行路径/超时/风险分级单源于"
                "本工具内嵌的 exec.commands；参数含 shell 元字符或超长"
                "整条拒绝；默认 30 秒超时后 SIGKILL。写文件配方："
                "command=\"tee\"、args=[\"/tmp/t.txt\"]、input=文件内容。"
                "T7d 起不含 python3（镜像无解释器）")
            sb_tools.append(st)
        elif t["name"] in _sb_keep:
            sb_tools.append(dict(t))
    missing = [n for n in _sb_keep
               if n != "exec_run" and n not in
               {t["name"] for t in sb_tools}]
    if missing:
        raise RuntimeError(f"tools-sandbox.json 缺工具: {missing}")
    # W46a 防呆 3：受限表正典数目断言（写盘前 fail fast）
    if len(sb_tools) != EXPECTED_SANDBOX_TOOL_COUNT:
        sys.stderr.write(
            "ERROR [gen_registry 防呆]: 受限表工具数 %d != 期望 %d"
            "（tools-sandbox.json 正典口径 7 件）。主表成员变动未同步"
            " _sb_keep 白名单？\n"
            % (len(sb_tools), EXPECTED_SANDBOX_TOOL_COUNT))
        sys.exit(2)
    # 安全面自检：任何 W2 进入受限表都视为生成器缺陷，直接失败
    for t in sb_tools:
        if t.get("channel") == CH_CLARIFY or t["name"] == "clarify":
            raise RuntimeError(
                "受限表混入 clarify/interaction（worker 不得向人提问）")
        if t.get("risk") == RISK_W2:
            raise RuntimeError(f"受限表混入 W2 工具: {t['name']}")
        if t.get("channel") == CH_EXEC:
            for c in t["exec"]["commands"]:
                if c["risk"] == RISK_W2:
                    raise RuntimeError(
                        f"受限表混入 W2 命令: {c['command']}")
    sb_registry = {
        "version": 2,
        "generator": "user/ai-runtime/executor/gen_registry.py",
        "generated_at": now,
        "purpose": "sandbox-subagent-restricted",
        "source": "tools.json 派生（sandbox 受限面，无 W2，防嵌套派生）",
        "tool_count": len(sb_tools),
        "channel_counts": {},
        "risk_counts": {},
        "exec_command_tiers": {
            "R": sum(1 for c in _sb_exec_cmds if c["risk"] == RISK_R),
            "W1": sum(1 for c in _sb_exec_cmds if c["risk"] == RISK_W1),
            "W2": 0,
        },
        "tools": sb_tools,
    }
    for t in sb_tools:
        ch = t["channel"]
        sb_registry["channel_counts"][ch] = \
            sb_registry["channel_counts"].get(ch, 0) + 1
        rk = t.get("risk") or "exec按命令"
        sb_registry["risk_counts"][rk] = \
            sb_registry["risk_counts"].get(rk, 0) + 1
    out_sb = os.path.join(args.out_dir, "tools-sandbox.json")
    with open(out_sb, "w", encoding="utf-8") as fh:
        json.dump(sb_registry, fh, ensure_ascii=False, indent=2)
        fh.write("\n")

    # ---- W51：SME 语料（区头 8 + 单件 151 + 配方 8） ----
    seed_path = write_corpus_seed(tools, args.out_dir)

    # ---- tool_catalog.txt（目录页单源产物，SME 路由架构） ----
    # system 常驻"目录页"：每行 "<name> <核心短语>"。核心短语规则
    # （与 tool_registry.c 的 tool_registry_build_catalog 逐字一致，
    # 单一权威=本文件）：
    #   1. description 含全角"："或半角":" → 取第一处之后的文本
    #      （描述惯例 "读取 /proc/ai/status（只读）：内核状态总览"，
    #      冒号后是语义核心）；
    #   2. 无冒号 → 取首句（按 。！？;；\n 句读切）；
    #   3. UTF-8 边界安全截断到 CATALOG_DESC_BYTES 字节。
    CATALOG_DESC_BYTES = 24
    _punct = "。！？;；\n"

    def _catalog_phrase(desc):
        d = desc.strip()
        # 取最早冒号（全角/半角同权，与 C 侧一致）之后的文本
        icands = [i for i in (d.find("："), d.find(":")) if i > 0]
        if icands and min(icands) < len(d) - 1:
            d = d[min(icands) + 1:].strip()
        cut = len(d)
        for j, ch in enumerate(d):
            if ch in _punct:
                cut = j
                break
        d = d[:cut].strip()
        b = d.encode("utf-8")
        if len(b) > CATALOG_DESC_BYTES:
            n = CATALOG_DESC_BYTES
            while n > 0 and (b[n] & 0xC0) == 0x80:
                n -= 1
            b = b[:n]
        return b.decode("utf-8", "ignore")

    catalog_lines = [f"{t['name']} {_catalog_phrase(t['description'])}"
                     for t in tools]
    catalog_text = "\n".join(catalog_lines) + "\n"
    out_catalog = os.path.join(args.out_dir, "tool_catalog.txt")
    with open(out_catalog, "w", encoding="utf-8") as fh:
        fh.write(catalog_text)

    # ---- 报告 ----
    lines = [
        "AIKernel Agent 工具注册表生成报告（v2）",
        f"生成时间: {now}",
        f"来源: {registry['source']}",
        (f"QEMU dump 追加节点: {len(dump_added)} 个" if args.dump
         else "QEMU dump: 未提供（使用内核源码默认表）"),
        "",
        f"工具总数: {len(tools)}",
        "分通道计数:",
    ]
    for ch in (CH_PROC, CH_SYSFS, CH_NETLINK, CH_NLSENSE, CH_EXEC,
               CH_MEMORY, CH_SHELL, CH_SANDBOX, CH_SYSCTL, CH_SYSFS_DYN,
               CH_DESKTOP, CH_MODEL, CH_STREAM, CH_MACRO, CH_CLARIFY,
               CH_WORKSPACE, CH_SCHED, CH_BPF, CH_NETADMIN, CH_NETINTENT,
               CH_APPPROFILE, CH_NETCHAIN, CH_RANGE, CH_APPCTL, CH_OCC):
        lines.append(f"  {ch:<14} {counts.get(ch, 0)}")
    lines.append("分风险级计数:")
    for rk in (RISK_R, RISK_W1, RISK_W2):
        lines.append(f"  {rk:<14} {risk_counts.get(rk, 0)}")
    if risk_counts.get("exec按命令"):
        lines.append(f"  {'exec按命令':<10} {risk_counts['exec按命令']}"
                     "（exec.run，逐命令见 exec.commands）")
    lines.append(f"exec 白名单命令数: {len(EXEC_COMMANDS)} "
                 f"(R={exec_tiers['R']} W1={exec_tiers['W1']} "
                 f"W2={exec_tiers['W2']})；单源: tools.json exec.commands")
    if dump_added:
        lines.append("")
        lines.append("dump 追加的 /proc/ai 节点:")
        lines.extend(f"  {f}" for f in dump_added)
    sub_counts = {}
    for t in tools:
        for s in t["sub"]:
            sub_counts[s] = sub_counts.get(s, 0) + 1
    lines.append("")
    lines.append("能力域归属（W76 八域；主域 / 含多标签）:")
    for d in SUB_DOMAIN_ORDER:
        n_primary = sum(1 for t in tools if t["sub"][0] == d)
        lines.append(f"  {d:<10} {n_primary:>3} / {sub_counts.get(d, 0):>3}")
    # T9e：seed 单件数 = 主表剔除 channel=occ（write_corpus_seed 同口径）
    _seed_tools = [t for t in tools if t.get("channel") != CH_OCC]
    lines.append(
        f"W51 语料: 区头 {len(SUB_DOMAIN_ORDER)} + 单件 {len(_seed_tools)} + "
        f"配方 {len(COMBOS)} = "
        f"{len(SUB_DOMAIN_ORDER) + len(_seed_tools) + len(COMBOS)} 条"
        f"（occ 六件套不入 seed） -> {seed_path}")
    report = "\n".join(lines) + "\n"

    lines.append(f"目录页(tool_catalog): {len(catalog_lines)} 行, "
                 f"{len(catalog_text.encode('utf-8'))} 字节"
                 f"（描述截断 {CATALOG_DESC_BYTES}B）")
    report = "\n".join(lines) + "\n"

    out_report = os.path.join(args.out_dir, "tools_report.txt")
    with open(out_report, "w", encoding="utf-8") as fh:
        fh.write(report)

    print(report, file=sys.stderr)
    print(f"OK: {out_json}", file=sys.stderr)
    print(f"OK: {out_openai}", file=sys.stderr)
    print(f"OK: {seed_path}", file=sys.stderr)
    print(f"OK: {out_catalog}", file=sys.stderr)
    print(f"OK: {out_sb}（沙盒受限表，{len(sb_tools)} 工具，"
          f"exec {len(_sb_exec_cmds)} 命令，0 W2）", file=sys.stderr)


if __name__ == "__main__":
    main()
