# SPDX-License-Identifier: GPL-2.0
#
# AIKernel agent 回归测试（T2 问题 1：UTF-8 请求体字节安全）
#
# 用法: make -C tests/ai-runtime/suite test

CC      ?= gcc
CFLAGS  := -Wall -Wextra -std=c11 -O2 -I../../../user/shared/include
RUNTIME := ../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_chat_proto.c \
	   ../../../user/ai-runtime/cloud/toolname_map.c
LOCAL   := ../../../user/ai-runtime/local/local_http.c
# CON-02(g) 线 G：审计行共享件（user/shared/audit/）。凡链接 executor.c
# 或 ai_user_policy.c 的目标一律补链本源（组行/报文/发送单点实现，
# 客户端回退=今天本地写路径，断言不变）。
AUDIT_LINE_SRC := ../../../user/shared/audit/audit_line.c
MBEDTLS_DIR := ../../../third_party/mbedtls
MBEDTLS_LIBS := $(MBEDTLS_DIR)/library/libmbedtls.a \
	        $(MBEDTLS_DIR)/library/libmbedx509.a \
	        $(MBEDTLS_DIR)/library/libmbedcrypto.a

# CON-03：测试私钥不随源码入库。test_tls_srv 编译前由 tls_certs_regen.sh
# 生成一次性证书头文件；目录被 .gitignore 忽略，生成物不提交。
TLS_CERT_DIR := $(CURDIR)/.tls-certs
TLS_CERT_HEADER := $(TLS_CERT_DIR)/tls_test_certs.h

TESTS   := test_workspace test_utf8_body test_http_retry test_cloud_stream test_provider_stream \
	   test_parallel_toolcalls test_toolcall_backfill test_toolname_map \
	   test_sandbox_tools test_plan_mode test_sme_degraded test_export_path \
	   test_memory_api test_trace test_router_activation test_router_cap \
	   test_ask_status_budget test_prompt_policy test_ask_autocompact \
	   test_compact_loop test_ask_repair test_exec_contract test_paste_merge \
	   test_memory_degraded_all test_exec_risk_matrix test_max_rounds \
	   test_sandbox_programming test_compact_20turns test_lease test_lease_gate \
	   test_confirm_store test_lease_store_policy \
	   test_sysctl_tools \
	   test_desktop_tools test_w77_route test_w77_offline \
	   test_w77_offline_gate test_model_lifecycle \
	   test_onboarding_cloud test_clarify test_streams test_macros test_net_admin test_tls_srv \
	   test_sched test_bpf test_net_intent test_net_hit test_app_profile \
	   test_net_chain test_workspace_net test_range test_app_ctl \
	   test_app_policy test_device_tools test_workspace_backend test_compat \
	   test_telemetry_rate test_auditd

# W65：Makefile 头依赖回归（shell 脚本，clean 不得删除）
DEPS_TEST := test_make_deps.sh
all: $(TESTS)

# Local fixture binaries are never used as shipped executables.
test_lease test_lease_gate test_confirm_store test_desktop_tools test_exec_contract test_clarify: CFLAGS += -DAI_LEASE_FIXTURE_OVERRIDES

test_utf8_body: test_utf8_body.c $(RUNTIME)
	$(CC) $(CFLAGS) -o $@ test_utf8_body.c $(RUNTIME)

# W55 P1: 检索激活集成（cmd_ask 真循环 + mock runtime/executor）
ASK_CORE := ../../../user/ai-runtime/shell/commands/cmd_ask.c ../../../user/ai-runtime/shell/commands/ask_context.c \
	    ../../../user/ai-runtime/shell/commands/ask_compact.c ../../../user/ai-runtime/shell/commands/ask_clarify.c \
	    ../../../user/ai-runtime/executor/tool_registry.c ../../../user/ai-runtime/i18n/lang.c ../../../user/ai-runtime/runtime/ai_json_util.c \
	    ../../../user/ai-runtime/runtime/ai_types.c ../../../user/ai-runtime/runtime/ai_chat_proto.c \
	    ../../../user/ai-runtime/cloud/toolname_map.c
test_router_activation: test_router_activation.c test_ask_stubs.c test_ask_stubs.h $(ASK_CORE)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_router_activation.c test_ask_stubs.c $(ASK_CORE) -lpthread

# W72: router 激活上限 32（40 个检索命中只扩入 25 个，默认 7 件保留）
test_router_cap: test_router_cap.c test_ask_stubs.c test_ask_stubs.h $(ASK_CORE)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_router_cap.c test_ask_stubs.c $(ASK_CORE) -lpthread

# W72: 最大轮数 12 + 触顶强制最终结论（13 次模型请求）
test_max_rounds: test_max_rounds.c test_ask_stubs.c test_ask_stubs.h $(ASK_CORE)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_max_rounds.c test_ask_stubs.c $(ASK_CORE) -lpthread

# W55 P2: /proc/ai/status 紧凑摘要 + 请求预算口径（W56 T3/T5 扩展）
test_ask_status_budget: test_ask_status_budget.c ../../../user/ai-runtime/shell/commands/ask_context.c \
		$(RUNTIME) ../../../user/ai-runtime/i18n/lang.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../../../user/ai-runtime/shell/commands -o $@ test_ask_status_budget.c \
		../../../user/ai-runtime/shell/commands/ask_context.c $(RUNTIME) ../../../user/ai-runtime/i18n/lang.c

# W56 T1/T4: system prompt 运行时策略段（assume_yes/语言默认/plan 优先）
test_prompt_policy: test_prompt_policy.c ../../../user/ai-runtime/shell/commands/ask_context.c \
		../../../user/ai-runtime/i18n/lang.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../../../user/ai-runtime/shell/commands -o $@ test_prompt_policy.c \
		../../../user/ai-runtime/shell/commands/ask_context.c ../../../user/ai-runtime/i18n/lang.c

# W56 T5: 长历史+大工具输出触发自动 compact，压缩后预算 ≤100%
test_ask_autocompact: test_ask_autocompact.c test_ask_stubs.c test_ask_stubs.h $(ASK_CORE)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_ask_autocompact.c test_ask_stubs.c $(ASK_CORE) -lpthread

# W59: 自动压缩死循环回归（最多 2 次 -> 截断；压缩提示不入历史）
test_compact_loop: test_compact_loop.c test_ask_stubs.c test_ask_stubs.h $(ASK_CORE)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_compact_loop.c test_ask_stubs.c $(ASK_CORE) -lpthread

# W72: 20 轮压缩序列（真实 plan/阈值/冷却常量；无 IO/LLM）
test_compact_20turns: test_compact_20turns.c ../../../user/ai-runtime/shell/commands/ask_compact.c \
		../../../user/ai-runtime/shell/commands/ask_context.c ../../../user/ai-runtime/i18n/lang.c $(RUNTIME)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_compact_20turns.c ../../../user/ai-runtime/shell/commands/ask_compact.c \
		../../../user/ai-runtime/shell/commands/ask_context.c ../../../user/ai-runtime/i18n/lang.c $(RUNTIME)

# 单轮并行多 tool_calls 序列化回归（主控合并态回归：孤儿剔除不得误杀同组）
NATIVE_SRCS := ../../../user/ai-runtime/local/ollama_native.c ../../../user/ai-runtime/local/local_chat.c ../../../user/ai-runtime/local/local_http.c \
	       ../../../user/ai-runtime/runtime/ai_types.c
test_parallel_toolcalls: test_parallel_toolcalls.c $(RUNTIME) $(NATIVE_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../local -o $@ test_parallel_toolcalls.c \
		$(RUNTIME) $(NATIVE_SRCS) -lpthread

# W41 bug1: 多 tool_calls 回填链路（parse→render→池化回填→重建请求）
test_toolcall_backfill: test_toolcall_backfill.c $(RUNTIME)
	$(CC) $(CFLAGS) -o $@ test_toolcall_backfill.c $(RUNTIME)

# W41 bug2: 工具名点号双向映射（往返一致性 + 重名检测）
test_toolname_map: test_toolname_map.c $(RUNTIME)
	$(CC) $(CFLAGS) -o $@ test_toolname_map.c $(RUNTIME)

# W42: sandbox 通道（隔离区+子智能体）——executor/tool_registry 真实现
# + netlink/SME/策略闸门桩（mock 进程级：mock aik-sandbox + mock ai）
SB_EXEC_SRCS := ../../../user/ai-runtime/executor/executor.c ../../../user/ai-runtime/executor/telemetry_rate.c ../../../user/ai-runtime/executor/macro_tools.c ../../../user/ai-runtime/executor/net_admin.c ../../../user/ai-runtime/executor/net_intent.c ../../../user/ai-runtime/executor/net_hit.c ../../../user/ai-runtime/executor/net_chain.c ../../../user/ai-runtime/executor/net_range.c ../../../user/ai-runtime/executor/app_profile.c ../../../user/ai-runtime/executor/app_ctl.c ../../../user/ai-runtime/executor/app_policy.c ../../../user/ai-runtime/executor/device_tools.c ../../../user/ai-runtime/executor/compat_tools.c ../../../user/ai-runtime/executor/workspace_tools.c ../../../user/ai-runtime/executor/sched_tools.c ../../../user/ai-runtime/executor/bpf_tools.c ../../../user/ai-runtime/runtime/netlink/ai_streams.c ../../../user/ai-runtime/executor/tool_registry.c \
	 ../../../user/ai-runtime/config/config_manager.c \
	 ../../../user/ai-runtime/shell/commands/model_lifecycle.c \
		 ../../../user/ai-runtime/policy/ai_lease.c \
		 ../../../user/ai-runtime/i18n/lang.c ../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c \
		 ../../../user/ai-runtime/cloud/toolname_map.c ../../../user/ai-runtime/trace/ai_trace.c ../../../user/ai-runtime/local/local_http.c
test_sandbox_tools: test_sandbox_tools.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_sandbox_tools.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W79：workspace 通道（纯函数校验 + 不存在/非法参数的诚实错误；
# 真机持久性由 sudo ./test_workspace --live 走真 aik-sandbox 验证）
test_workspace: test_workspace.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_workspace.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W82B：V6 应用兼容（probe/generate/apply/verify）。默认非 root 只测纯函数/
# 静态探测/注册表接线/诚实错误；真 workspace + /usr overlay + 行为契约由
# sudo ./test_compat --live 验证（构造样本 A/B，含负向契约自检）。
test_compat: test_compat.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_compat.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W81d：工作区网络（net=veth）。默认非 root 只测纯函数/注册表/元数据往返/
# 诚实错误；真网络拓扑由 sudo ./test_workspace_net --live 验证（netns +
# veth + aikbr0 + 缺省拒出站 nft + 零残留 + 宿主 ruleset/路由逐字节一致）
test_workspace_net: test_workspace_net.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_workspace_net.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W82e（V1.8）：sandbox = workspace 的 tmpfs backend。区名映射 / 建区元数据 /
# run 参数面翻译 / 单一销毁路径 / 持久盘保护 / 长区名历史兼容 / 统一采集。
# 纯 mock（AIKERNEL_SANDBOX_BIN），无需 root。
test_workspace_backend: test_workspace_backend.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_workspace_backend.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W65 P2-01/P2-03/P2-04/P2-05: exec_run 参数契约 / stdin 别名 / 写回读 /
# 能力探测（执行器与注册表真实现，policy/netlink/SME 桩）
test_exec_contract: test_exec_contract.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_exec_contract.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W48: sysctl/sysfs 通道路径与风险回归（含 /proc/net realpath 修复）
test_sysctl_tools: test_sysctl_tools.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c
	$(CC) $(CFLAGS) -DW42_REAL_POLICY -I../../../user/ai-runtime -I../runtime -o $@ \
		test_sysctl_tools.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c $(AUDIT_LINE_SRC) -lpthread

# W65 P2-03: 参数错误自动纠正重试一次（cmd_ask 真循环 + mock 模型/执行器）
# W69 round 2: 全 97 命令风险矩阵（R 危险选项/子命令表驱动）
test_exec_risk_matrix: test_exec_risk_matrix.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_exec_risk_matrix.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W72: 沙箱受限表编程冒烟（python3/gcc/cc/which；AIKERNEL_SANDBOX 下）
test_sandbox_programming: test_sandbox_programming.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_sandbox_programming.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W74：租约解析/IO 安全/scope/D0-D4/纯决策（真 policy + 真 trace）
LEASE_SRCS := ../../../user/ai-runtime/policy/ai_lease.c ../../../user/ai-runtime/policy/ai_user_policy.c \
	      ../../../user/ai-runtime/i18n/lang.c ../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c \
	      ../../../user/ai-runtime/trace/ai_trace.c
test_lease: test_lease.c $(LEASE_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_lease.c \
		$(LEASE_SRCS) $(AUDIT_LINE_SRC) -lpthread

test_lease_store_policy: test_lease_store_policy.c $(LEASE_SRCS) $(AUDIT_LINE_SRC)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -o $@ $^ -lpthread

# W74：executor 闸门集成 / -y 短租约 / 显式租约 / 非 TTY pending→approved
test_lease_gate: test_lease_gate.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c
	$(CC) $(CFLAGS) -DW42_REAL_POLICY -I../../../user/ai-runtime -I../runtime -o $@ \
		test_lease_gate.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c $(AUDIT_LINE_SRC) -lpthread

# CON-02(h)：确认存储按 uid 隔离（目录级隔离/自批/代批/GC，真 policy 无 executor）
# CON-02(g)/(h) 合并：ai_user_policy.c 现链审计发送件（线 G）——补链 AUDIT_LINE_SRC
test_confirm_store: test_confirm_store.c $(LEASE_SRCS) $(AUDIT_LINE_SRC)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_confirm_store.c \
		$(LEASE_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W76：desktop 通道（真 executor/registry/lease/local_http + 本机 mock HTTP）
# 覆盖 20 件工具注册、D0/D1/D2/D3、NONE 确认、-y/显式租约放行、错误结构化
test_desktop_tools: test_desktop_tools.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c
	$(CC) $(CFLAGS) -DW42_REAL_POLICY -I../../../user/ai-runtime -I../runtime -o $@ \
		test_desktop_tools.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c $(AUDIT_LINE_SRC) -lpthread

# W77：模型路由（真 config_manager/local_http/trace；ai_runtime_set_model
# 由测试 stub，避免拉入通信层）
W77_ROUTE_CORE := ../../../user/ai-runtime/runtime/ai_route.c ../../../user/ai-runtime/config/config_manager.c \
		  ../../../user/ai-runtime/runtime/ai_types.c ../../../user/ai-runtime/runtime/ai_json_util.c \
		  ../../../user/ai-runtime/runtime/ai_chat_proto.c ../../../user/ai-runtime/cloud/toolname_map.c \
		  ../../../user/ai-runtime/trace/ai_trace.c
test_w77_route: test_w77_route.c $(W77_ROUTE_CORE) ../../../user/ai-runtime/local/local_http.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_w77_route.c \
		$(W77_ROUTE_CORE) ../../../user/ai-runtime/local/local_http.c -lpthread

# W77：离线意图层（临时根 /proc/文件/沙箱/租约；SME 不可用降级）
test_w77_offline: test_w77_offline.c ../../../user/ai-runtime/local/offline_intent.c \
		../../../user/sme/client/sme_client.c $(W77_ROUTE_CORE) ../../../user/ai-runtime/local/local_http.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../local -o $@ \
		test_w77_offline.c ../../../user/ai-runtime/local/offline_intent.c \
		../../../user/sme/client/sme_client.c $(W77_ROUTE_CORE) \
		../../../user/ai-runtime/local/local_http.c -lpthread

# W77：离线/本地路由不绕过 W74 租约（真 policy）
test_w77_offline_gate: test_w77_offline_gate.c $(LEASE_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_w77_offline_gate.c \
		$(LEASE_SRCS) $(AUDIT_LINE_SRC) -lpthread

test_ask_repair: test_ask_repair.c test_ask_stubs.c test_ask_stubs.h $(ASK_CORE)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_ask_repair.c test_ask_stubs.c $(ASK_CORE) -lpthread

# W65 P3-03: NoTTY/TERM=dumb bracketed paste 标记剥离与连续行合并
test_paste_merge: test_paste_merge.c ../../../user/ai-runtime/shell/repl_paste.c ../../../user/ai-runtime/shell/repl_paste.h
	$(CC) $(CFLAGS) -I../shell -o $@ test_paste_merge.c ../../../user/ai-runtime/shell/repl_paste.c

# W42 演示（手动跑，不在 test 循环）：主进程经真执行器+真策略闸门
# spawn 子智能体全链路（aik-sandbox/ai/引擎全真，W2 用 assume-yes 预授权）
#   sudo ./demo_sandbox_chain ../../../user/ai-runtime/executor/tools.json demo1 "任务文本"
DEMO_SRCS := $(SB_EXEC_SRCS) ../../../user/ai-runtime/policy/ai_user_policy.c
demo_sandbox_chain: demo_sandbox_chain.c test_sandbox_stubs.c $(DEMO_SRCS)
	$(CC) $(CFLAGS) -DW42_REAL_POLICY -I../../../user/ai-runtime -I../runtime -o $@ \
		demo_sandbox_chain.c test_sandbox_stubs.c $(DEMO_SRCS) $(AUDIT_LINE_SRC) -lpthread

test_http_retry: test_http_retry.c $(LOCAL) ../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../local -o $@ test_http_retry.c $(LOCAL) ../../../user/ai-runtime/runtime/ai_types.c

# 云通道真增量流式（审计 A1）：provider 层 openai_stream 直调 +
# 内嵌 SSE/chunked 假服务端；真实端点模式 ./test_cloud_stream <url> <model>
STREAM_SRCS := ../../../user/ai-runtime/cloud/provider_openai_compatible.c \
	../../../user/ai-runtime/cloud/http/http_client.c \
	../../../user/ai-runtime/runtime/communication/stream_parse.c \
	$(RUNTIME)
test_cloud_stream: test_cloud_stream.c $(STREAM_SRCS)
	$(CC) $(CFLAGS) -DCONFIG_AI_STREAM_MODE -I../../../user/ai-runtime -I../cloud -I../runtime -DMBEDTLS_CONFIG_FILE=\"mbedtls/mbedtls-trim.h\" \
		-I$(MBEDTLS_DIR)/include -o $@ test_cloud_stream.c \
		$(STREAM_SRCS) $(MBEDTLS_LIBS) -lpthread

# provider 层 local ops.stream 真实现（审计 B1）：直调 local provider
# 工厂 + ops.stream，内嵌 SSE 假服务端
LOCAL_STREAM_SRCS := ../../../user/ai-runtime/local/provider_local.c \
	../../../user/ai-runtime/local/local_chat.c \
	../../../user/ai-runtime/local/local_stream.c \
	../../../user/ai-runtime/local/local_http.c \
	../../../user/ai-runtime/local/ollama_native.c \
	../../../user/ai-runtime/runtime/communication/stream_parse.c \
	$(RUNTIME)
test_provider_stream: test_provider_stream.c $(LOCAL_STREAM_SRCS)
	$(CC) $(CFLAGS) -DCONFIG_AI_STREAM_MODE -I../../../user/ai-runtime -I../local -I../runtime \
		-o $@ test_provider_stream.c $(LOCAL_STREAM_SRCS)

# W43: plan 只读模式（真执行器+真策略+真 i18n；SME/netlink 桩，sandbox mock）
test_plan_mode: test_plan_mode.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c
	$(CC) $(CFLAGS) -DW42_REAL_POLICY -I../../../user/ai-runtime -I../runtime -o $@ \
		test_plan_mode.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/policy/ai_user_policy.c $(AUDIT_LINE_SRC) -lpthread

# W43: SME 失忆降级（真 sme_client；无服务环境快速失败语义+原因码）
SME_SRCS := ../../../user/sme/client/sme_client.c ../../../user/ai-runtime/local/local_http.c \
	    ../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c
test_sme_degraded: test_sme_degraded.c $(SME_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../local -o $@ test_sme_degraded.c \
		$(SME_SRCS) -lpthread

# W43: memory_export 路径白名单（安全 finding 修复回归）
test_export_path: test_export_path.c $(SME_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../local -o $@ test_export_path.c \
		$(SME_SRCS) -lpthread

# W50: SME 完整记忆管理面（mock HTTP：方法/路径/编码/降级/risk）
test_memory_api: test_memory_api.c $(SME_SRCS) ../../../user/ai-runtime/executor/tool_registry.c \
		../../../user/ai-runtime/i18n/lang.c ../../../user/ai-runtime/cloud/toolname_map.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../local -o $@ test_memory_api.c \
		$(SME_SRCS) ../../../user/ai-runtime/executor/tool_registry.c ../../../user/ai-runtime/i18n/lang.c \
		../../../user/ai-runtime/cloud/toolname_map.c -lpthread

# W66：30 件 memory_* 全量降级 + 超时/HTTP500/路径白名单/Unicode/长文本
# （executor/tool_registry/sme_client/local_http 全真；netlink/policy 桩）
MEM_ALL_SRCS := ../../../user/ai-runtime/executor/executor.c ../../../user/ai-runtime/executor/telemetry_rate.c ../../../user/ai-runtime/executor/macro_tools.c ../../../user/ai-runtime/executor/net_admin.c ../../../user/ai-runtime/executor/net_intent.c ../../../user/ai-runtime/executor/net_hit.c ../../../user/ai-runtime/executor/net_chain.c ../../../user/ai-runtime/executor/net_range.c ../../../user/ai-runtime/executor/app_profile.c ../../../user/ai-runtime/executor/app_ctl.c ../../../user/ai-runtime/executor/app_policy.c ../../../user/ai-runtime/executor/device_tools.c ../../../user/ai-runtime/executor/compat_tools.c ../../../user/ai-runtime/executor/workspace_tools.c ../../../user/ai-runtime/executor/sched_tools.c ../../../user/ai-runtime/executor/bpf_tools.c ../../../user/ai-runtime/runtime/netlink/ai_streams.c ../../../user/ai-runtime/executor/tool_registry.c \
	 ../../../user/ai-runtime/config/config_manager.c \
	 ../../../user/ai-runtime/shell/commands/model_lifecycle.c \
		../../../user/ai-runtime/policy/ai_lease.c \
		../../../user/ai-runtime/i18n/lang.c ../../../user/ai-runtime/runtime/ai_json_util.c \
		../../../user/ai-runtime/runtime/ai_types.c ../../../user/ai-runtime/cloud/toolname_map.c \
		../../../user/ai-runtime/trace/ai_trace.c ../../../user/sme/client/sme_client.c \
		../../../user/ai-runtime/local/local_http.c
test_memory_degraded_all: test_memory_degraded_all.c test_memory_stubs.c \
		$(MEM_ALL_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../local -o $@ \
		test_memory_degraded_all.c test_memory_stubs.c \
		$(MEM_ALL_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W48B: 全轨迹日志（JSONL/脱敏/截断/轮转/并发/降级）
test_trace: test_trace.c ../../../user/ai-runtime/trace/ai_trace.c $(RUNTIME)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -o $@ test_trace.c ../../../user/ai-runtime/trace/ai_trace.c \
		$(RUNTIME) -lpthread

# W77c：结构化澄清（解析/校验/多选/非 TTY JSON/检测器/无租约/轨迹）
CLARIFY_SRCS := ../../../user/ai-runtime/shell/commands/ask_clarify.c ../../../user/ai-runtime/trace/ai_trace.c \
		../../../user/ai-runtime/policy/ai_lease.c ../../../user/ai-runtime/policy/ai_user_policy.c \
		../../../user/ai-runtime/i18n/lang.c ../../../user/ai-runtime/runtime/ai_types.c $(RUNTIME)
test_clarify: test_clarify.c $(CLARIFY_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../../../user/ai-runtime/shell/commands -o $@ test_clarify.c \
		$(CLARIFY_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W77d：本地模型生命周期（真引擎+真 config+mock ollama HTTP）
ML_SRCS := ../../../user/ai-runtime/shell/commands/model_lifecycle.c ../../../user/ai-runtime/config/config_manager.c \
	   ../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c \
	   ../../../user/ai-runtime/cloud/toolname_map.c ../../../user/ai-runtime/local/local_http.c
test_model_lifecycle: test_model_lifecycle.c $(ML_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -o $@ test_model_lifecycle.c $(ML_SRCS) -lpthread

# W77d：云端优先 onboarding（cmd_onboarding 真实现 + mock stdin + mock 云）
OB_SRCS := ../../../user/ai-runtime/shell/commands/cmd_onboarding.c $(ML_SRCS) \
	   ../../../user/ai-runtime/i18n/lang.c ../../../user/ai-runtime/runtime/ai_chat_proto.c
test_onboarding_cloud: test_onboarding_cloud.c $(OB_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -I../../../user/ai-runtime/shell/commands -o $@ \
		test_onboarding_cloud.c $(OB_SRCS) -lpthread

test: all
	@. ./test_home.sh; \
	for t in $(TESTS); do ./$$t || exit 1; done; \
	./$(DEPS_TEST)

# W77c: real ai binary + mock OpenAI, non-TTY CLARIFY_REQUIRED + PTY menu
test-e2e: all
	cd .. && python3 tests/test_clarify_e2e.py --agent-dir .

clean:
	rm -f $(TESTS) test_sched_live netlink_probe test_netlink_batch
	rm -rf .tls-certs

.PHONY: all test test-e2e clean

# W78：六条事件流工具单测（只依赖 ai_streams.c，无需全量链接）
test_streams: test_streams.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_streams.c \
		../../../user/ai-runtime/runtime/netlink/ai_streams.c ../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c ../../../user/ai-runtime/runtime/ai_types.c

# W78 agent-D：mbedtls 服务端能力回归（SSL_SRV_C 回开）。
# 私钥解析存留 + 回环 mTLS 握手（正/无证书/野CA 三路），证书在编译前
# 由 tls_certs_regen.sh 一次性生成（生成物 .tls-certs/ 不入库）。
test_tls_srv: test_tls_srv.c $(TLS_CERT_HEADER)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I$(TLS_CERT_DIR) -DMBEDTLS_CONFIG_FILE=\"mbedtls/mbedtls-trim.h\" \
		-I$(MBEDTLS_DIR)/include -o $@ test_tls_srv.c $(MBEDTLS_LIBS) -lpthread

$(TLS_CERT_HEADER): tls_certs_regen.sh
	sh ./tls_certs_regen.sh $(TLS_CERT_HEADER)

# W78：宏工具单测（纯函数+R 件真跑；W 件的 executor 依赖以桩满足链接）
test_macros: test_macros.c ../../../user/ai-runtime/executor/macro_tools.c \
		../../../user/ai-runtime/runtime/netlink/ai_streams.c ../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c \
		../../../user/ai-runtime/runtime/ai_types.c ../../../user/ai-runtime/trace/ai_trace.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_macros.c \
		../../../user/ai-runtime/executor/macro_tools.c ../../../user/ai-runtime/runtime/netlink/ai_streams.c \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c ../../../user/ai-runtime/runtime/ai_types.c \
		../../../user/ai-runtime/trace/ai_trace.c

# W78 agent-E：P2 网络执行面单测（纯函数 + 注入拒绝 + 无 root 诚实错误路径）
test_net_admin: test_net_admin.c ../../../user/ai-runtime/executor/net_admin.c \
		../../../user/ai-runtime/runtime/netlink/ai_streams.c ../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c \
		../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_net_admin.c \
		../../../user/ai-runtime/executor/net_admin.c ../../../user/ai-runtime/runtime/netlink/ai_streams.c \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c ../../../user/ai-runtime/runtime/ai_types.c

# W81 V3.1：网络意图 ↔ nft 双向编译单测（纯函数 + 注入拒绝 +
# 空/畸形/截断 JSON 摘要 + 非 root 诚实错误；零 side effect）
test_net_intent: test_net_intent.c ../../../user/ai-runtime/executor/net_intent.c ../../../user/ai-runtime/executor/net_hit.c ../../../user/ai-runtime/executor/net_admin.c \
		../../../user/ai-runtime/runtime/netlink/ai_streams.c ../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c \
		../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_net_intent.c \
		../../../user/ai-runtime/executor/net_intent.c ../../../user/ai-runtime/executor/net_hit.c ../../../user/ai-runtime/executor/net_admin.c \
		../../../user/ai-runtime/runtime/netlink/ai_streams.c \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c ../../../user/ai-runtime/runtime/ai_types.c

# W81 V3.2：命中观测闭环单测（阈值/窗口/文本解析/策略 IO/非 root 诚实错误）
test_net_hit: test_net_hit.c ../../../user/ai-runtime/executor/net_hit.c ../../../user/ai-runtime/executor/net_intent.c ../../../user/ai-runtime/executor/net_admin.c \
		../../../user/ai-runtime/runtime/netlink/ai_streams.c ../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c \
		../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_net_hit.c \
		../../../user/ai-runtime/executor/net_hit.c ../../../user/ai-runtime/executor/net_intent.c ../../../user/ai-runtime/executor/net_admin.c \
		../../../user/ai-runtime/runtime/netlink/ai_streams.c \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c ../../../user/ai-runtime/runtime/ai_types.c

# W81 E1：conntrack 事件流 + 攻击链关联单测（阈值/文本解析/三规则/工具 IO）
test_net_chain: test_net_chain.c ../../../user/ai-runtime/executor/net_chain.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_net_chain.c ../../../user/ai-runtime/executor/net_chain.c

# W81 E2：靶场攻击面（默认关闭/TTL/硬 CIDR/全量审计）。默认非 root 只测
# 边界拒绝/纯函数/watchdog；真 netns 靶场由 sudo ./test_range --live 验证。
test_range: test_range.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_range.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W82 V4.4：控制面适配器（probe/call/task；真 tar 任务、失败步骤、取消）
test_app_ctl: test_app_ctl.c ../../../user/ai-runtime/executor/app_ctl.c ../../../user/ai-runtime/executor/app_policy.c \
		../../../user/ai-runtime/executor/app_profile.c ../../../user/ai-runtime/executor/workspace_tools.c \
		../../../user/ai-runtime/executor/tool_registry.c \
		../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_app_ctl.c \
		../../../user/ai-runtime/executor/app_ctl.c ../../../user/ai-runtime/executor/app_policy.c ../../../user/ai-runtime/executor/app_profile.c \
		../../../user/ai-runtime/executor/workspace_tools.c ../../../user/ai-runtime/executor/tool_registry.c \
		../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c \
		../../../user/ai-runtime/cloud/toolname_map.c

# W82 V4.5：画像 → 自动策略（生成/校验/探测/下发状态机/工具级）
test_app_policy: test_app_policy.c ../../../user/ai-runtime/executor/app_policy.c ../../../user/ai-runtime/executor/app_profile.c \
		../../../user/ai-runtime/executor/workspace_tools.c ../../../user/ai-runtime/executor/tool_registry.c \
		../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_app_policy.c \
		../../../user/ai-runtime/executor/app_policy.c ../../../user/ai-runtime/executor/app_profile.c \
		../../../user/ai-runtime/executor/workspace_tools.c ../../../user/ai-runtime/executor/tool_registry.c \
		../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c \
		../../../user/ai-runtime/cloud/toolname_map.c

# W82 V5.1/V5.2：USB 设备身份 + 绑定控制面（假 sysfs 树；--live 真机 1-1）
test_device_tools: test_device_tools.c ../../../user/ai-runtime/executor/device_tools.c \
		../../../user/ai-runtime/executor/tool_registry.c \
		../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_device_tools.c \
		../../../user/ai-runtime/executor/device_tools.c ../../../user/ai-runtime/executor/tool_registry.c \
		../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c \
		../../../user/ai-runtime/cloud/toolname_map.c

# UE（I-2）：采样率写口工具面单测（纯函数 + 临时文件写读回；
# 不碰真 /proc/ai——L1 无内核面，真内核轮随 ISO 棒）
test_telemetry_rate: test_telemetry_rate.c ../../../user/ai-runtime/executor/telemetry_rate.c \
		../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../tools -o $@ test_telemetry_rate.c \
		../../../user/ai-runtime/executor/telemetry_rate.c ../../../user/ai-runtime/runtime/ai_types.c

# CON-02(g) 线 G：aik-auditd 守护 + 共享组行件 + 客户端回退 + 迁移脚本。
# 守护二进制经依赖先建（夹具 fork/exec；可用 AIK_AUDITD_BIN 指替身——
# 测试定位钩子，非守护配置覆盖）。链接面=test_lease 闭包（ai_user_policy
# 的 tr/ai_trace 依赖）+ 共享 audit_line；运行需可 fork/exec（无沙箱约束）。
AIK_AUDITD_BIN := ../../../user/services/aik-auditd/aik-auditd
$(AIK_AUDITD_BIN): FORCE
	$(MAKE) -C ../../../user/services/aik-auditd -j1 all

test_auditd: test_auditd.c $(AIK_AUDITD_BIN) $(LEASE_SRCS) $(AUDIT_LINE_SRC)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -o $@ test_auditd.c \
		$(LEASE_SRCS) $(AUDIT_LINE_SRC) -lpthread

# 跨目录依赖哨兵（照 user/services/api/Makefile FORCE 先例）
.PHONY: FORCE
FORCE:

# CON-02(g) R-G-3 越界验证：同源 ASan+UBSan 构建（手工跑，不进 TESTS 循环）
test_auditd-asan: test_auditd.c $(AIK_AUDITD_BIN) $(LEASE_SRCS) $(AUDIT_LINE_SRC)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -g -O1 \
		-I../../../user/ai-runtime -o $@ test_auditd.c \
		$(LEASE_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W81c：应用静态/动态画像 + 差集风险报告单测（纯函数 + 静态真文件 +
# 动态白名单拒绝 + 非 root 诚实错误 + 差集三栏；零 side effect）
test_app_profile: test_app_profile.c ../../../user/ai-runtime/executor/app_profile.c ../../../user/ai-runtime/executor/workspace_tools.c \
		../../../user/ai-runtime/executor/tool_registry.c ../../../user/ai-runtime/runtime/ai_json_util.c ../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_app_profile.c \
		../../../user/ai-runtime/executor/app_profile.c ../../../user/ai-runtime/executor/workspace_tools.c \
		../../../user/ai-runtime/executor/tool_registry.c ../../../user/ai-runtime/runtime/ai_json_util.c \
		../../../user/ai-runtime/runtime/ai_types.c ../../../user/ai-runtime/cloud/toolname_map.c

# W79：双调度台单测（真 sched_tools + 假 cgroup/状态目录；
# 范围校验/读回不一致/未知旋钮/未知 mode/ml 拒绝/快照 save-restore 往返）
test_sched: test_sched.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_sched.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# W79：qemu 真内核 live（真 NETLINK_AI 客户端；不用 netlink 桩）。
# 手动目标，不进 TESTS/run_all（需要 AIKernel 内核与 root）。
test_sched_live: test_sched.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c
	$(CC) $(CFLAGS) -DAI_SB_REAL_NETLINK -I../../../user/ai-runtime -I../runtime -o $@ \
		test_sched.c test_sandbox_stubs.c $(SB_EXEC_SRCS) \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c -lpthread

# W80：BPF loader + nfqueue（真 bpf_tools + 合成 BTF；默认非 root 零副作用；
# root live / nfqueue-e2e 为证据手动目标）
test_bpf: test_bpf.c test_sandbox_stubs.c $(SB_EXEC_SRCS)
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_bpf.c \
		test_sandbox_stubs.c $(SB_EXEC_SRCS) $(AUDIT_LINE_SRC) -lpthread

# K2b：ACT_BATCH 嵌套 NLA 编码单测（纯打包，L1 可跑）
test_netlink_batch: test_netlink_batch.c ../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c \
		../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ test_netlink_batch.c \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c ../../../user/ai-runtime/runtime/ai_types.c

# W79：NETLINK_AI 逐层 errno 诊断（真客户端；手动目标）
netlink_probe: netlink_probe.c ../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c \
		../../../user/ai-runtime/runtime/ai_types.c
	$(CC) $(CFLAGS) -I../../../user/ai-runtime -I../runtime -o $@ netlink_probe.c \
		../../../user/ai-runtime/runtime/netlink/ai_netlink_client.c ../../../user/ai-runtime/runtime/ai_types.c
