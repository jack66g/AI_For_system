# SPDX-License-Identifier: GPL-2.0
#
# user/ai-runtime/occ/Makefile - T9a1 occ_llm 双协议层 + SSE + 差分台架驱动
#                       + T9a2 目录/注册表/头通道
#                       + T9a3 occ_core 会话环 + SQLite + headless occ
#
# 独立目标（暂不挂 agent/ai 根 Makefile 的 all——T9e 整合时挂）：
#   make              # occ 主程序 + 单测/驱动二进制（tests/）
#   make test         # 构建并运行单测（a1 五套 + a2 两套 + a3 三套）
#   make p-smoke      # occ -p 冒烟（本地 mock LLM；须先 make）
#   make clean
#
# 只读复用（不改它们，各自编译进本目录对象）：
#   ../cloud/http/http_client.c   HTTPS+SSE 传输（mbedTLS；编译参数照
#                                 desktop/Makefile:24-33 mbedtls-trim 先例）
#   ../../../user/shared/storage/libaikstore.a        aik_json DOM（链既有 .a，不重建 store/）
#   ../../../user/shared/storage/libsqlite3.a         SQLite 引擎（T2 amalgamation 编译产物，
#                                 T9a3 occ_core 会话库只读复用）
#   ../../../user/sme/client/sme_client.c        SME REST 客户端（T9d §8——36 路由正典
#                                 C 客户端，复用不重写；配方照 aistreamd/
#                                 tests 的 SME_SRCS 先例）
#   ../local/local_http.c         纯 HTTP/1.1（sme_client 与 ac 绑定同底座）
#   ../runtime/ai_json_util.c     sme_client 的 JSON 转义依赖
#   ../runtime/ai_types.c         AI_OK/AI_ERR_* 错误码表
#
# 构建串行（照 aistreamd/desktop 先例：.NOTPARALLEL）。

.NOTPARALLEL:

CC      ?= cc
CFLAGS  := -Wall -Wextra -Werror -std=c11 -O2 -g -MMD -MP

# CTOPO1 棒1: 撤 -Iocc_llm/-Iocc_tools/-Itests（子目录头统一 子目录/名.h 形态经 -I.；occ_norm.h 等同目录裸名）
TUI_DIR := ../../../user/console/tui
INCLUDES := -I. -I../../../user/shared/include -I$(TUI_DIR)

OBJ_DIR  := obj
REUSE_DIR := $(OBJ_DIR)/reuse
# P0：共享语言开关（桌面/文字端同一份设置；libc-only）。优先级链
# 进 occ_lang.o 的 tui_lang_init_env，随 LANG_OBJ 一起进所有链接面。
UI_LANG_OBJ := $(REUSE_DIR)/ui_lang.o

$(UI_LANG_OBJ): ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ ../../../user/shared/lang/ui_lang.c

LANG_OBJ := $(OBJ_DIR)/occ_core/occ_lang.o $(UI_LANG_OBJ)

# cloud/http http_client（只读源码 → 本目录对象）
CLOUD_HTTP_SRC := ../cloud/http/http_client.c
HTTP_CLIENT_OBJ := $(REUSE_DIR)/http_client.o
MBEDTLS_DIR := ../../../third_party/mbedtls
CFLAGS_HTTP := $(CFLAGS) -I../../../user/shared/include -I$(MBEDTLS_DIR)/include \
	       -DCONFIG_AI_STREAM_MODE \
	       -DMBEDTLS_CONFIG_FILE='"mbedtls/mbedtls-trim.h"'
MBEDTLS_LIBS := \
	$(MBEDTLS_DIR)/library/libmbedtls.a \
	$(MBEDTLS_DIR)/library/libmbedx509.a \
	$(MBEDTLS_DIR)/library/libmbedcrypto.a

STORE_LIB := ../../../user/shared/storage/libaikstore.a
SQLITE_LIB := ../../../user/shared/storage/libsqlite3.a
SQLITE_INC := -I../../../third_party/sqlite3

LDLIBS := -lm -lpthread -lcrypt

# occ_llm 库对象（llm_call.o 依赖 http_client.h，仅在链传输的程序使用）
# retry.c（T9b2）：重试参数族/分级/退避——纯计算，单测 test_retry 直链
LLM_SRCS := occ_llm/occ_sse.c occ_llm/openai.c occ_llm/anthropic.c \
	    occ_llm/provider.c occ_llm/catalog.c occ_llm/registry.c \
	    occ_llm/retry.c
LLM_OBJS := $(LLM_SRCS:%.c=$(OBJ_DIR)/%.o)
LLM_CALL_OBJ := $(OBJ_DIR)/occ_llm/llm_call.o

# occ_core（T9a3+b2）：session/loop/tokens/revert（/undo 三段式）
# T9d：+ occ_sme（§8 记忆注入/写回）+ occ_ac（§9 transcript/轮询/换窗）
#       + occ_telemetry（§9.6 会话遥测 → T8 parquet 链）
# OCC-DEBT：+ replay（TUI 历史回放规划器——纯函数）
# E1：+ task（ORCH §2 任务数据面——occ_task/occ_task_event+状态机；
#     session.c 开库迁移装配其 DDL，链接面随 session.o 成对出现）
# E2：+ orch（ORCH §8 子智能体运行时——R4 进程隔离 spawn/回收/取消
#     两段/超时/并发闸 2+退避 30s；只读消费 E1 会话/任务面）
#     E3 起内建文件集互斥+结果文件 env 通道+OCC_ORCH_TOOLS 总闸
# E4：+ review（ORCH §4 验收环——verdict 机械判解析器/整改词渲染/
#     rework 计数升级三路驱动；只读消费 E1 task API）
# B3：+ occ_settings（PL-3 用户行为开关持久化——libc-only，单测
#     test_settings 只链本对象，不拖 occ 二进制）
CORE_SRCS := occ_core/session.c occ_core/loop.c occ_core/tokens.c \
	     occ_core/revert.c occ_core/occ_sme.c occ_core/occ_ac.c \
	     occ_core/occ_telemetry.c occ_core/replay.c occ_core/task.c \
	     occ_core/orch.c occ_core/review.c occ_core/occ_settings.c
CORE_OBJS := $(CORE_SRCS:%.c=$(OBJ_DIR)/%.o)

# T9d 绑定复用对象（只读源码 → 本目录对象；显式规则防模式规则歧义）
SME_REUSE_SRCS := ../../../user/sme/client/sme_client.c ../local/local_http.c \
		  ../runtime/ai_json_util.c ../runtime/ai_types.c
SME_REUSE_OBJS := $(REUSE_DIR)/sme_client.o $(REUSE_DIR)/local_http.o \
		  $(REUSE_DIR)/ai_json_util.o $(REUSE_DIR)/ai_types.o

# T8 parquet writer（aistreamd 只读复用：as_parquet + as_snappy，零第三方库）
# L1 棒①：as_parquet.c 内嵌 curated 镜像调用 as_value_* → 复用面随之
# 增链 as_value.c（纯函数+进程级策略快照，依赖仅 libc/as_conf.h）。
PQ_REUSE_SRCS := ../../services/event-stream/as_parquet.c ../../services/event-stream/as_snappy.c \
		 ../../services/event-stream/as_value.c
PQ_REUSE_OBJS := $(REUSE_DIR)/as_parquet.o $(REUSE_DIR)/as_snappy.o \
		 $(REUSE_DIR)/as_value.o

# O-10（UX-O §3）：用户档位（只读复用 policy/ai_user_policy.c——
# libc-only：INI 解析 + /etc/passwd、/etc/group 静态判档）
POLICY_REUSE_OBJS := $(REUSE_DIR)/ai_user_policy.o \
		  $(REUSE_DIR)/ai_lease.o \
		  $(REUSE_DIR)/lang.o \
		  $(REUSE_DIR)/ai_trace.o \
		  $(REUSE_DIR)/audit_line.o

# occ_tools（T9b1）：六件套 + aik-sandbox 对接 + trace 审计
# S-FINDING-01：快照完整性 sha256（libc-only 自含）
# B2 §4.3 路 B：model_tools 独立对象（OCC_MODEL_TOOLS=1 才注册；默认
# 零变化）。tools.c 弱引用 occ_model_tool_exec——只链 TOOLS_OBJS 的
# 既有单测不拖 LLM/provider 闭包；occ 主程序与 test_model_tools 强链。
TOOLS_SRCS := occ_tools/tools.c occ_tools/sandbox.c occ_tools/trace.c \
	      occ_tools/sha256.c
TOOLS_OBJS := $(TOOLS_SRCS:%.c=$(OBJ_DIR)/%.o)
MODEL_TOOLS_OBJ := $(OBJ_DIR)/occ_tools/model_tools.o

# B4 §A：15 件宿主只读系统工具（OCC_READ_TOOLS=1 才注册；默认零变化）。
# tools.c 对 occ_read_tool_* 弱引用——只链 TOOLS_OBJS 的既有单测不拖
# read_tools.o；occ 主程序、test_kernel_tools、test_plan_gate 强链生产
# 对象。test_read_tools 用 -DOCC_READ_TEST 的独立对象（exec hook/根路径
# 前缀接缝只存在于测试二进制，生产行为不变）。
READ_TOOLS_OBJ := $(OBJ_DIR)/occ_tools/read_tools.o
READ_TOOLS_TEST_OBJ := $(OBJ_DIR)/occ_tools/read_tools_test.o

# B2 §4.3 路 C：netlink_sense（OCC_KERNEL_TOOLS=1 才注册；默认零变化）。
# 客户端为单文件 libc-only（socket/recvmsg），复用为 REUSE 对象；生产
# occ 强链，tools.c 对 occ_kernel_tool_exec 弱引用（未链接的单测面
# fail-closed）。
KERNEL_TOOLS_OBJ := $(OBJ_DIR)/occ_tools/kernel_tools.o
NETLINK_CLIENT_SRC := ../runtime/netlink/ai_netlink_client.c
NETLINK_CLIENT_OBJ := $(REUSE_DIR)/ai_netlink_client.o

# P-2a：occ 终局退出 marker 路径/写面（per-uid；occ.c tui_exit_marker
# 收口消费；单测 ../../../tests/ai-runtime/occ/tests/test_exit_marker_path 直链——纯 libc 零依赖）
EXITMARK_SRCS := occ_exit_marker.c
EXITMARK_OBJS := $(EXITMARK_SRCS:%.c=$(OBJ_DIR)/%.o)

# occ_tui（T9c1 原语 + T9c2 视图层 + T9c3 overlay/keymap/theme/usage）：
# 交互入口链入；单测走 user/console/tui/Makefile
# c3：tui_data（/tools /trace /lease 读取器，链 aik_json——只入 occ 与
#     test_tui_data，不进 occ_tui 库）
TUI_SRCS := tui_utf8.c tui_core.c tui_input.c tui_input_trace.c \
	    tui_frame.c tui_chat.c tui_inputbox.c \
	    tui_sidebar.c tui_view.c tui_theme.c \
	    tui_usage.c tui_keymap.c tui_overlay.c \
	    tui_data.c tui_gate.c
TUI_OBJS := $(TUI_SRCS:%.c=$(OBJ_DIR)/occ_tui/%.o) $(OBJ_DIR)/occ_zoomrc.o

# 纯协议程序（不含传输）：单测 + 构造/回放驱动
PURE_BINS := ../../../tests/ai-runtime/occ/tests/test_provider ../../../tests/ai-runtime/occ/tests/test_openai_build \
	     ../../../tests/ai-runtime/occ/tests/test_anthropic_build ../../../tests/ai-runtime/occ/tests/test_sse_openai \
	     ../../../tests/ai-runtime/occ/tests/test_sse_anthropic ../../../tests/ai-runtime/occ/tests/occ_reqbuild \
	     ../../../tests/ai-runtime/occ/tests/occ_ssereplay ../../../tests/ai-runtime/occ/tests/test_catalog ../../../tests/ai-runtime/occ/tests/test_registry \
	     ../../../tests/ai-runtime/occ/tests/test_models_chain ../../../tests/ai-runtime/occ/tests/test_exit_marker_path

# 真传输程序（链 http_client + mbedtls）：occ_smoke（差分台架真调用证据）
# + test_http_headers（本地 mock 断言请求头字节——共享文件增量行为门）
# + test_net_timeout（O-27：黑洞地址 connect 超时先置的有界失败）
NET_BINS := ../../../tests/ai-runtime/occ/tests/occ_smoke ../../../tests/ai-runtime/occ/tests/test_http_headers ../../../tests/ai-runtime/occ/tests/test_net_timeout

# occ_core 单测（T9a3）：session（sqlite）+ tokens（纯计算）
# + loop（fixture 回放全环，链传输因 loop 默认路径引用 occ_llm_call）
# occ_tools 单测（T9b1）：六件套边界 + 快照 + trace + bash 契约（stub）
# b2：test_revert（/undo 三段式+schema 迁移）+ test_retry（重试分级/参数族）
# c2：test_sink（输出 sink 双路对拍——headless FILE 与 TUI sink 逐字节合同）
# c3：test_tui_data（tools.json/trace/lease 读取器夹具对拍——链 aik_json）
# d1：test_sme（§8 注入/写回配额/降级）+ test_ac（§9 transcript/轮询/换窗）
#     + test_telemetry（§9.6 会话遥测落 T8 parquet + footer 读回）
# OCC-DEBT：test_replay（回放规划器——纯规划 + mock db 夹具两相）
# E1：test_task（任务状态机全路径+schema v3 迁移+/clear 归档库面）
# E2：test_orch（运行时面：并发闸/退避/取消两段/超时/收尸/结果回收
#     +B2 并发写库两腿压测→../../../tests/ai-runtime/occ/tests/orch_b2_report.txt）
# E3：test_tools 扩 task 工具开关/参数边界；test_orch 扩 G 文件集互斥
#     +H task 五动作全链（sim 子进程）；loop.c 判级段默认关零变化
# E4：test_review（验收环：机械判判据表/整改词渲染/回炉回路「一拒一改
#     一过」+超限升级+防转述；orch sim 端到端 + task return 工具面）
CORE_BINS := ../../../tests/ai-runtime/occ/tests/test_session ../../../tests/ai-runtime/occ/tests/test_tokens ../../../tests/ai-runtime/occ/tests/test_loop \
	     ../../../tests/ai-runtime/occ/tests/test_tools ../../../tests/ai-runtime/occ/tests/test_revert ../../../tests/ai-runtime/occ/tests/test_retry ../../../tests/ai-runtime/occ/tests/test_zoomrc \
	     ../../../tests/ai-runtime/occ/tests/test_sink ../../../tests/ai-runtime/occ/tests/test_tui_data ../../../tests/ai-runtime/occ/tests/test_sme \
	     ../../../tests/ai-runtime/occ/tests/test_ac ../../../tests/ai-runtime/occ/tests/test_telemetry ../../../tests/ai-runtime/occ/tests/test_replay \
	     ../../../tests/ai-runtime/occ/tests/test_task ../../../tests/ai-runtime/occ/tests/test_orch ../../../tests/ai-runtime/occ/tests/test_review \
	     ../../../tests/ai-runtime/occ/tests/test_cli_rc ../../../tests/ai-runtime/occ/tests/test_model_tools ../../../tests/ai-runtime/occ/tests/test_kernel_tools \
	     ../../../tests/ai-runtime/occ/tests/test_settings ../../../tests/ai-runtime/occ/tests/test_read_tools ../../../tests/ai-runtime/occ/tests/test_desktop ../../../tests/ai-runtime/occ/tests/test_perms \
	     ../../../tests/ai-runtime/occ/tests/test_events

BIN_OCC := occ

NORM_SRC := ../../../tests/ai-runtime/occ/tests/occ_norm.c

.PHONY: all test p-smoke durable-drill recover-drill interrupt-drill \
	unstuck-drill retry-drill b2-drills orch-conc-drill orch-drill clean

all: $(BIN_OCC) $(PURE_BINS) $(NET_BINS) $(CORE_BINS)

test: $(BIN_OCC) $(PURE_BINS) $(CORE_BINS) ../../../tests/ai-runtime/occ/tests/test_w2gate ../../../tests/ai-runtime/occ/tests/test_plan_gate ../../../tests/ai-runtime/occ/tests/test_netcfg ../../../tests/ai-runtime/occ/tests/test_cli_rc ../../../tests/ai-runtime/occ/tests/test_net_timeout ../../../tests/ai-runtime/occ/tests/test_lang ../../../tests/ai-runtime/occ/tests/test_lang_tools ../../../tests/ai-runtime/occ/tests/test_models_chain ../../../tests/ai-runtime/occ/tests/test_exit_marker_path
	@for t in ../../../tests/ai-runtime/occ/tests/test_provider ../../../tests/ai-runtime/occ/tests/test_openai_build \
		  ../../../tests/ai-runtime/occ/tests/test_anthropic_build ../../../tests/ai-runtime/occ/tests/test_sse_openai \
		  ../../../tests/ai-runtime/occ/tests/test_sse_anthropic ../../../tests/ai-runtime/occ/tests/test_catalog \
		  ../../../tests/ai-runtime/occ/tests/test_registry ../../../tests/ai-runtime/occ/tests/test_models_chain \
		  ../../../tests/ai-runtime/occ/tests/test_exit_marker_path ../../../tests/ai-runtime/occ/tests/test_session \
		  ../../../tests/ai-runtime/occ/tests/test_tokens ../../../tests/ai-runtime/occ/tests/test_loop ../../../tests/ai-runtime/occ/tests/test_tools \
		  ../../../tests/ai-runtime/occ/tests/test_revert ../../../tests/ai-runtime/occ/tests/test_retry ../../../tests/ai-runtime/occ/tests/test_zoomrc ../../../tests/ai-runtime/occ/tests/test_sink \
		  ../../../tests/ai-runtime/occ/tests/test_tui_data ../../../tests/ai-runtime/occ/tests/test_sme ../../../tests/ai-runtime/occ/tests/test_ac \
		  ../../../tests/ai-runtime/occ/tests/test_telemetry ../../../tests/ai-runtime/occ/tests/test_replay ../../../tests/ai-runtime/occ/tests/test_task \
			  ../../../tests/ai-runtime/occ/tests/test_orch ../../../tests/ai-runtime/occ/tests/test_review ../../../tests/ai-runtime/occ/tests/test_w2gate \
				  ../../../tests/ai-runtime/occ/tests/test_plan_gate ../../../tests/ai-runtime/occ/tests/test_netcfg ../../../tests/ai-runtime/occ/tests/test_cli_rc ../../../tests/ai-runtime/occ/tests/test_net_timeout \
				  ../../../tests/ai-runtime/occ/tests/test_lang ../../../tests/ai-runtime/occ/tests/test_lang_tools ../../../tests/ai-runtime/occ/tests/test_model_tools \
				  ../../../tests/ai-runtime/occ/tests/test_kernel_tools ../../../tests/ai-runtime/occ/tests/test_read_tools ../../../tests/ai-runtime/occ/tests/test_settings \
				  ../../../tests/ai-runtime/occ/tests/test_desktop ../../../tests/ai-runtime/occ/tests/test_perms ../../../tests/ai-runtime/occ/tests/test_events; do \
		./$$t || exit 1; \
	done
	@bash ../../../tests/ai-runtime/occ/tests/desktop_drill.sh
	@echo "occ unit tests (a1+a2+a3+b1+b2+c2+c3+d1+debt+e1+e2+e4+uxo+p2a+b2plan+b2model+b2kernel+b3settings+b4read): ALL GREEN"

# occ -p 冒烟（本地 mock LLM 回放 SSE；mock 仅测试，明标）
p-smoke: $(BIN_OCC)
	bash ../../../tests/ai-runtime/occ/tests/run_p_smoke.sh

# E2 并发演练（mock LLM）：orch 运行时 spawn 2 路真 occ -p 并发对话
# （同库并发写=B2 生产路径）+第三路撞限即拒——test_orch 内置 drill 模式
orch-conc-drill: $(BIN_OCC) ../../../tests/ai-runtime/occ/tests/test_orch
	../../../tests/ai-runtime/occ/tests/test_orch --conc-drill ./occ

# E9 回路演练（mock 三角色 LLM+mock ac REST）：headless occ -p 主控
# （task 工具 spawn→wait→read_result→return）×子两报×E4 机械判「一拒
# 一改一过」×回炉再派（test_orch --e9-redrive——工具面缺再派参数的
# 测试侧桥）×E5 压缩/蒸馏×E6 archived×E7 记账——orch_drill.sh 断言
orch-drill: $(BIN_OCC) ../../../tests/ai-runtime/occ/tests/test_orch
	bash ../../../tests/ai-runtime/occ/tests/orch_drill.sh

# durable 演练（kill -9 流式中途 → 库一致 → --recover 续跑；mock 端点）
durable-drill: $(BIN_OCC)
	bash ../../../tests/ai-runtime/occ/tests/durable_drill.sh

# ---- T9b2 演练（夹具全在 /tmp/occ-b2-*；mock 端点，无真网） ----
# 恢复对拍：kill 于 LLM 流式中 / 工具执行中 → recover 续跑产物 ==
# 不间断跑产物（recover_drill.sh）
recover-drill: $(BIN_OCC)
	bash ../../../tests/ai-runtime/occ/tests/recover_drill.sh

# 中断重试：SIGINT 安全点停 → status=interrupted → occ retry 重发
interrupt-drill: $(BIN_OCC)
	bash ../../../tests/ai-runtime/occ/tests/interrupt_drill.sh

# P-48 轻量解僵：楔死/强杀残留 running → occ unstuck 归位 interrupted
# （零重放，上下文/token 原地）→ undo 放行；幂等/不存在/--help 面
unstuck-drill: $(BIN_OCC)
	bash ../../../tests/ai-runtime/occ/tests/unstuck_drill.sh

# 自动重试矩阵：第 N 次成功 / 永不成功封顶 / 超时类上限 / 4xx 不重试
retry-drill: $(BIN_OCC)
	bash ../../../tests/ai-runtime/occ/tests/retry_drill.sh

b2-drills: recover-drill interrupt-drill retry-drill

$(OBJ_DIR)/occ_model_setup.o: ../../../user/shared/include/desktop/occ_setup.h occ_llm/occ_provider.h

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

# occ_core 对象：额外需要 sqlite3.h（T2 third_party amalgamation 头）
$(OBJ_DIR)/occ_core/%.o: occ_core/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -c -o $@ $<

$(HTTP_CLIENT_OBJ): $(CLOUD_HTTP_SRC)
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS_HTTP) -c $< -o $@

# ---- T9d 绑定复用对象（sme_client/local_http/ai_json_util/ai_types）----
$(REUSE_DIR)/sme_client.o: ../../../user/sme/client/sme_client.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_user_policy.o: ../policy/ai_user_policy.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

# CON-02(g) 线 G：审计行共享件（组行/报文/发送单点；policy 客户端依赖）
$(REUSE_DIR)/audit_line.o: ../../../user/shared/audit/audit_line.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_lease.o: ../policy/ai_lease.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/lang.o: ../i18n/lang.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_trace.o: ../trace/ai_trace.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/local_http.o: ../local/local_http.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_json_util.o: ../runtime/ai_json_util.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_types.o: ../runtime/ai_types.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

# B2 §4.3 路 C：NETLINK_AI 客户端（单文件 libc-only；kernel_tools.o 的
# 强链实现——测试面可用桩替换弱引用，不拖本对象）
$(NETLINK_CLIENT_OBJ): $(NETLINK_CLIENT_SRC)
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/as_parquet.o: ../../services/event-stream/as_parquet.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/as_snappy.o: ../../services/event-stream/as_snappy.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/as_value.o: ../../services/event-stream/as_value.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

# O-9/O-4（UX-O §2）：W2 门单测（分类器+三态矩阵；无 TUI/无 DB，
# 放行路径仅触 /var/tmp 探针——真实无害）
../../../tests/ai-runtime/occ/tests/test_w2gate: ../../../tests/ai-runtime/occ/tests/test_w2gate.c $(TOOLS_OBJS) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_w2gate.c \
		  $(TOOLS_OBJS) $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# B2 §4.3：plan 只读门单测（风险表全矩阵 + 双入口 + 副作用/负对照 +
# 审计/trace；与 w2gate 同链接面——走 occ_tool_exec 真链，沙箱用 stub）
../../../tests/ai-runtime/occ/tests/test_plan_gate: ../../../tests/ai-runtime/occ/tests/test_plan_gate.c $(TOOLS_OBJS) $(READ_TOOLS_OBJ) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_plan_gate.c \
		  $(TOOLS_OBJS) $(READ_TOOLS_OBJ) $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# B2 路 B：model 生命周期工具单测（真 tools.c 链 + model_tools.o +
# provider/LLM 对象；mock ollama 进程内，零真网）
../../../tests/ai-runtime/occ/tests/test_model_tools: ../../../tests/ai-runtime/occ/tests/test_model_tools.c $(TOOLS_OBJS) $(MODEL_TOOLS_OBJ) $(LLM_OBJS) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_model_tools.c \
		  $(TOOLS_OBJS) $(MODEL_TOOLS_OBJ) $(LLM_OBJS) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# C-P2a：netcfg 工具单测（与 w2gate 同链接面——走 occ_tool_exec 真链）
../../../tests/ai-runtime/occ/tests/test_netcfg: ../../../tests/ai-runtime/occ/tests/test_netcfg.c $(TOOLS_OBJS) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_netcfg.c \
		  $(TOOLS_OBJS) $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# B2 §4.3 路 C：netlink_sense + /config + /tools 两段式单测。
# kernel_tools.o + 真 tools.c/occ_tool_exec 链；NETLINK_AI 客户端不链
# （测试以强定义桩替换弱引用，不碰真内核/CAP_SYS_ADMIN）。TUI_OBJS 供
# tui_data 与 overlay 过滤断言；provider 闭包供 /config 只读解析。
../../../tests/ai-runtime/occ/tests/test_kernel_tools: ../../../tests/ai-runtime/occ/tests/test_kernel_tools.c $(TOOLS_OBJS) $(KERNEL_TOOLS_OBJ) \
		  $(READ_TOOLS_OBJ) $(TUI_OBJS) $(LLM_OBJS) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_kernel_tools.c \
		  $(TOOLS_OBJS) $(KERNEL_TOOLS_OBJ) $(READ_TOOLS_OBJ) $(TUI_OBJS) $(LLM_OBJS) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# B4 §A：read_tools 测试对象（-DOCC_READ_TEST 才导出 exec hook/根路径
# 前缀接缝；生产 read_tools.o 无这些符号，行为不变）。
$(READ_TOOLS_TEST_OBJ): occ_tools/read_tools.c occ_tools/read_tools.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -DOCC_READ_TEST -c -o $@ occ_tools/read_tools.c

# B4 §A/G.1：15 件只读工具单测（真 tools.c/occ_tool_exec 链 + 测试接缝
# read_tools_test.o；审计桩强定义压过 tools.c 弱引用）。
../../../tests/ai-runtime/occ/tests/test_read_tools: ../../../tests/ai-runtime/occ/tests/test_read_tools.c $(TOOLS_OBJS) $(READ_TOOLS_TEST_OBJ) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -DOCC_READ_TEST -o $@ ../../../tests/ai-runtime/occ/tests/test_read_tools.c \
		  $(TOOLS_OBJS) $(READ_TOOLS_TEST_OBJ) \
		  $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# ---- occ 主程序（T9a3+b1+c2+d1）：headless 一次对话 + 工具环 + 交互 TUI ----
$(BIN_OCC): occ.c $(OBJ_DIR)/occ_model_setup.o $(CORE_OBJS) $(TOOLS_OBJS) $(MODEL_TOOLS_OBJ) $(KERNEL_TOOLS_OBJ) $(READ_TOOLS_OBJ) $(NETLINK_CLIENT_OBJ) $(TUI_OBJS) $(LANG_OBJ) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(POLICY_REUSE_OBJS) $(EXITMARK_OBJS) $(STORE_LIB) $(SQLITE_LIB)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ occ.c $(OBJ_DIR)/occ_model_setup.o $(CORE_OBJS) \
		$(TOOLS_OBJS) $(MODEL_TOOLS_OBJ) $(KERNEL_TOOLS_OBJ) $(READ_TOOLS_OBJ) $(NETLINK_CLIENT_OBJ) $(TUI_OBJS) $(LANG_OBJ) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) \
		$(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(POLICY_REUSE_OBJS) $(EXITMARK_OBJS) \
		$(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) $(LDLIBS)

# occ_tui 对象：-D_DEFAULT_SOURCE（与各 .c 顶部同值定义共存，照 user/console/tui/Makefile）
# +$(INCLUDES)：tui_data.c 需 store/store_json.h（-I../../../user/shared/include）
$(OBJ_DIR)/occ_tui/%.o: $(TUI_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -D_DEFAULT_SOURCE -c -o $@ $<

# 纯协议链接（无 http_client/mbedtls；aik_json 来自 STORE_LIB）
../../../tests/ai-runtime/occ/tests/test_provider: ../../../tests/ai-runtime/occ/tests/test_provider.c $(LLM_OBJS) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_provider.c $(LLM_OBJS) $(STORE_LIB) $(LDLIBS) $(LANG_OBJ)

# P-2a：models 三层查找链（env 显式＞用户层＞系统层 models.d 文件名
# 序；同名 id 用户层覆盖；坏层跳过诚实降级）——链接面同 test_provider
../../../tests/ai-runtime/occ/tests/test_models_chain: ../../../tests/ai-runtime/occ/tests/test_models_chain.c $(LLM_OBJS) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_models_chain.c $(LLM_OBJS) $(STORE_LIB) $(LDLIBS) $(LANG_OBJ)

# P-2a：退出 marker per-uid 路径/写面（纯 libc 直链）
../../../tests/ai-runtime/occ/tests/test_exit_marker_path: ../../../tests/ai-runtime/occ/tests/test_exit_marker_path.c $(EXITMARK_OBJS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_exit_marker_path.c $(EXITMARK_OBJS)

../../../tests/ai-runtime/occ/tests/test_openai_build: ../../../tests/ai-runtime/occ/tests/test_openai_build.c $(LLM_OBJS) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_openai_build.c $(LLM_OBJS) $(STORE_LIB) $(LDLIBS) $(LANG_OBJ)

../../../tests/ai-runtime/occ/tests/test_anthropic_build: ../../../tests/ai-runtime/occ/tests/test_anthropic_build.c $(LLM_OBJS) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_anthropic_build.c $(LLM_OBJS) $(STORE_LIB) $(LDLIBS) $(LANG_OBJ)

../../../tests/ai-runtime/occ/tests/test_sse_openai: ../../../tests/ai-runtime/occ/tests/test_sse_openai.c $(OBJ_DIR)/occ_llm/occ_sse.o $(OBJ_DIR)/occ_llm/openai.o $(OBJ_DIR)/occ_llm/anthropic.o $(NORM_SRC) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_sse_openai.c $(OBJ_DIR)/occ_llm/occ_sse.o $(OBJ_DIR)/occ_llm/openai.o $(OBJ_DIR)/occ_llm/anthropic.o $(NORM_SRC) $(STORE_LIB) $(LANG_OBJ) $(LDLIBS)

../../../tests/ai-runtime/occ/tests/test_sse_anthropic: ../../../tests/ai-runtime/occ/tests/test_sse_anthropic.c $(OBJ_DIR)/occ_llm/occ_sse.o $(OBJ_DIR)/occ_llm/openai.o $(OBJ_DIR)/occ_llm/anthropic.o $(NORM_SRC) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_sse_anthropic.c $(OBJ_DIR)/occ_llm/occ_sse.o $(OBJ_DIR)/occ_llm/openai.o $(OBJ_DIR)/occ_llm/anthropic.o $(NORM_SRC) $(STORE_LIB) $(LANG_OBJ) $(LDLIBS)

../../../tests/ai-runtime/occ/tests/occ_reqbuild: ../../../tests/ai-runtime/occ/tests/occ_reqbuild.c $(LLM_OBJS) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/occ_reqbuild.c $(LLM_OBJS) $(STORE_LIB) $(LDLIBS) $(LANG_OBJ)

../../../tests/ai-runtime/occ/tests/occ_ssereplay: ../../../tests/ai-runtime/occ/tests/occ_ssereplay.c $(OBJ_DIR)/occ_llm/occ_sse.o $(OBJ_DIR)/occ_llm/openai.o $(OBJ_DIR)/occ_llm/anthropic.o $(NORM_SRC) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/occ_ssereplay.c $(OBJ_DIR)/occ_llm/occ_sse.o $(OBJ_DIR)/occ_llm/openai.o $(OBJ_DIR)/occ_llm/anthropic.o $(NORM_SRC) $(STORE_LIB) $(LANG_OBJ) $(LDLIBS)

# 真传输（cloud/http + mbedtls；occ_llm_call 全链）
../../../tests/ai-runtime/occ/tests/occ_smoke: ../../../tests/ai-runtime/occ/tests/occ_smoke.c $(LLM_OBJS) $(LLM_CALL_OBJ) $(NORM_SRC) $(HTTP_CLIENT_OBJ) $(STORE_LIB) $(MBEDTLS_LIBS) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/occ_smoke.c $(LLM_OBJS) $(LLM_CALL_OBJ) $(NORM_SRC) $(HTTP_CLIENT_OBJ) $(STORE_LIB) $(MBEDTLS_LIBS) $(LDLIBS) $(LANG_OBJ)

# 头注入行为门（T9a2）：本地 mock 断言 ex/旧通道请求字节（明文 http）
../../../tests/ai-runtime/occ/tests/test_http_headers: ../../../tests/ai-runtime/occ/tests/test_http_headers.c $(HTTP_CLIENT_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_http_headers.c $(HTTP_CLIENT_OBJ) $(MBEDTLS_LIBS) $(LDLIBS)

# O-27：黑洞地址 connect 超时先置的有界失败（TEST-NET-1 不可路由）
../../../tests/ai-runtime/occ/tests/test_net_timeout: ../../../tests/ai-runtime/occ/tests/test_net_timeout.c $(HTTP_CLIENT_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_net_timeout.c $(HTTP_CLIENT_OBJ) $(MBEDTLS_LIBS) $(LDLIBS)

# O-20 A 部：语档基建（zh 指针恒等/en 查表降级/OCC_LANG 解析）
../../../tests/ai-runtime/occ/tests/test_lang: ../../../tests/ai-runtime/occ/tests/test_lang.c $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_lang.c $(LANG_OBJ) $(LDLIBS)

# 目录/注册表单测（aik_json only）
../../../tests/ai-runtime/occ/tests/test_catalog: ../../../tests/ai-runtime/occ/tests/test_catalog.c $(OBJ_DIR)/occ_llm/catalog.o $(STORE_LIB)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_catalog.c $(OBJ_DIR)/occ_llm/catalog.o $(STORE_LIB) $(LDLIBS)

../../../tests/ai-runtime/occ/tests/test_registry: ../../../tests/ai-runtime/occ/tests/test_registry.c $(LLM_OBJS) $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_registry.c $(LLM_OBJS) $(STORE_LIB) $(LDLIBS) $(LANG_OBJ)

# ---- occ_core 单测（T9a3） ----

# session：CRUD + 崩溃安全事务 + 回滚注入（sqlite 只读复用 T2 库）
# E1：session.c 开库迁移调 task.c DDL——链接面成对（task.o 同链）
../../../tests/ai-runtime/occ/tests/test_session: ../../../tests/ai-runtime/occ/tests/test_session.c $(OBJ_DIR)/occ_core/session.o \
		    $(OBJ_DIR)/occ_core/task.o $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_session.c \
		$(OBJ_DIR)/occ_core/session.o $(OBJ_DIR)/occ_core/task.o \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# task（E1）：状态机全路径 + schema v2→v3 迁移 + /clear 归档库面
../../../tests/ai-runtime/occ/tests/test_task: ../../../tests/ai-runtime/occ/tests/test_task.c $(OBJ_DIR)/occ_core/task.o \
		 $(OBJ_DIR)/occ_core/session.o $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_task.c \
		$(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/session.o \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# orch（E2）：子智能体运行时——并发闸/退避/取消两段/超时/收尸/结果
# 分类 + B2 并发写库两腿压测（自 exec 多进程 worker；报告落
# ../../../tests/ai-runtime/occ/tests/orch_b2_report.txt）。链集合同 test_task（orch.o 只读消费
# session/task 面）；--sim/--b2w/--b2rw/--conc-drill 为子模式入口。
# E3：+ TOOLS_OBJS（task 第七工具五动作全链演练经 occ_tool_exec）。
# E4：+ review.o（orch.o collect 终局机械预判挂点引用）。
# E7：+ catalog.o+tokens.o（tools.o budget 段定价查询；orch.o 记账
#     估算兜底 occ_tokens_estimate_len 引用）。
../../../tests/ai-runtime/occ/tests/test_orch: ../../../tests/ai-runtime/occ/tests/test_orch.c $(OBJ_DIR)/occ_core/orch.o \
		 $(OBJ_DIR)/occ_core/session.o $(OBJ_DIR)/occ_core/task.o \
		 $(OBJ_DIR)/occ_core/review.o \
		 $(OBJ_DIR)/occ_llm/catalog.o \
		 $(OBJ_DIR)/occ_core/tokens.o \
		 $(TOOLS_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_orch.c \
		$(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		$(OBJ_DIR)/occ_core/orch.o $(OBJ_DIR)/occ_core/session.o \
		$(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/review.o \
		$(OBJ_DIR)/occ_llm/catalog.o \
		$(OBJ_DIR)/occ_core/tokens.o \
		$(TOOLS_OBJS) \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# review（E4）：验收环——verdict 机械判判据表/整改词渲染/回炉回路
# 「一拒一改一过」+超限升级+防转述用例（fixture 纯逻辑，不起子进程）
# + orch sim 端到端（自 exec 子模式同 test_orch）+ task return 工具面。
# E7：+ catalog.o+tokens.o（tools.o budget 段定价查询；orch.o 记账
#     估算兜底引用）。
../../../tests/ai-runtime/occ/tests/test_review: ../../../tests/ai-runtime/occ/tests/test_review.c $(OBJ_DIR)/occ_core/review.o \
		   $(OBJ_DIR)/occ_core/orch.o $(OBJ_DIR)/occ_core/session.o \
		   $(OBJ_DIR)/occ_core/task.o \
		   $(OBJ_DIR)/occ_llm/catalog.o \
		   $(OBJ_DIR)/occ_core/tokens.o \
		   $(TOOLS_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_review.c \
		$(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		$(OBJ_DIR)/occ_core/review.o $(OBJ_DIR)/occ_core/orch.o \
		$(OBJ_DIR)/occ_core/session.o $(OBJ_DIR)/occ_core/task.o \
		$(OBJ_DIR)/occ_llm/catalog.o \
		$(OBJ_DIR)/occ_core/tokens.o \
		$(TOOLS_OBJS) \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# tokens：五项账本 + len/4 估算（纯计算，无外部依赖）
../../../tests/ai-runtime/occ/tests/test_tokens: ../../../tests/ai-runtime/occ/tests/test_tokens.c $(OBJ_DIR)/occ_core/tokens.o
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_tokens.c \
		$(OBJ_DIR)/occ_core/tokens.o $(LDLIBS)

# loop：fixture 回放驱动全环（注入伪传输；链真传输符号因默认路径引用）
# T9d：注入伪传输 = 绑定总闸关闭（occ_bind_active），单测零触网
../../../tests/ai-runtime/occ/tests/test_loop: ../../../tests/ai-runtime/occ/tests/test_loop.c $(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_loop.c \
		$(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) \
		$(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) \
		$(LDLIBS) $(LANG_OBJ)

# tools（T9b1）：六件套边界 + 快照 + trace + bash 沙箱契约（stub）
# E3：+ orch.o（task 第七工具开关 occ_orch_tools_enabled 消费）+ 全链
# 演练在 test_orch（sim 子进程 harness）
# E4：+ review.o（tools.o task return 走验收环引用）
# E7：+ catalog.o+tokens.o（tools.o budget 段定价查询；orch.o 记账
#     估算兜底引用）
../../../tests/ai-runtime/occ/tests/test_tools: ../../../tests/ai-runtime/occ/tests/test_tools.c $(TOOLS_OBJS) $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_llm/catalog.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_tools.c \
		$(TOOLS_OBJS) $(OBJ_DIR)/occ_core/session.o \
		$(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		$(OBJ_DIR)/occ_core/review.o \
		$(OBJ_DIR)/occ_llm/catalog.o \
		$(OBJ_DIR)/occ_core/tokens.o \
		$(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# O-20 A3：工具定义面语档单测（真实 12 件 defs 全档切 + openai/anthropic
# 请求体铁证；闭包同 test_tools——orch/task/review/occ_sme/catalog 在链上）
../../../tests/ai-runtime/occ/tests/test_lang_tools: ../../../tests/ai-runtime/occ/tests/test_lang_tools.c $(TOOLS_OBJS) $(LLM_OBJS) $(OBJ_DIR)/occ_core/session.o \
		  $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		  $(OBJ_DIR)/occ_core/review.o \
		  $(OBJ_DIR)/occ_core/tokens.o \
		  $(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		  $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_lang_tools.c \
		$(TOOLS_OBJS) $(LLM_OBJS) $(OBJ_DIR)/occ_core/session.o \
		$(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		$(OBJ_DIR)/occ_core/review.o \
		$(OBJ_DIR)/occ_core/tokens.o \
		$(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# sink（T9c2）：输出 sink 双路对拍（链集合同 test_loop——伪传输驱动全环）
../../../tests/ai-runtime/occ/tests/test_sink: ../../../tests/ai-runtime/occ/tests/test_sink.c $(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_sink.c \
		$(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) \
		$(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) \
		$(LDLIBS) $(LANG_OBJ)

# B5 §4.3（W1）：桌面入口环语义单测（no_pending/工具面/W2 档位）
# + desktop_drill.sh 的 --make-pending 造数器；链集合同 test_sink。
../../../tests/ai-runtime/occ/tests/test_desktop: ../../../tests/ai-runtime/occ/tests/test_desktop.c $(CORE_OBJS) $(TOOLS_OBJS) $(READ_TOOLS_OBJ) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_desktop.c \
		$(CORE_OBJS) $(TOOLS_OBJS) $(READ_TOOLS_OBJ) $(LLM_OBJS) $(LLM_CALL_OBJ) \
		$(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) \
		$(LDLIBS) $(LANG_OBJ)

# ---- T9d 绑定单测（链集合同 test_sink）----
# test_sme：§8 检索注入块/写回配额 20/降级 NOTICE/OCC_SME 开关
# test_ac ：§9 transcript 行流/session-start+check+judge+begin+commit 全链
#           （本地 mock ac HTTP 服务 + 注入 fill，零真网）/换窗四证
../../../tests/ai-runtime/occ/tests/test_sme: ../../../tests/ai-runtime/occ/tests/test_sme.c $(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_sme.c \
		$(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) \
		$(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) \
		$(LDLIBS) $(LANG_OBJ)

../../../tests/ai-runtime/occ/tests/test_ac: ../../../tests/ai-runtime/occ/tests/test_ac.c $(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_ac.c \
		$(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) \
		$(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) \
		$(LDLIBS) $(LANG_OBJ)

# telemetry（T9d §9.6）：T8 writer 直链（as_parquet+as_snappy，零第三方）
../../../tests/ai-runtime/occ/tests/test_telemetry: ../../../tests/ai-runtime/occ/tests/test_telemetry.c $(OBJ_DIR)/occ_core/occ_telemetry.o $(PQ_REUSE_OBJS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_telemetry.c \
		$(OBJ_DIR)/occ_core/occ_telemetry.o $(PQ_REUSE_OBJS) $(LDLIBS)

# B5-3 §7：~/.occ 新建路径权限（目录 0700 / 文件 0600）+ 存量 0755/0644
# 不动（umask(002) 下直调生产 API；链集合同 test_ac）
../../../tests/ai-runtime/occ/tests/test_perms: ../../../tests/ai-runtime/occ/tests/test_perms.c $(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) $(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_perms.c \
		$(CORE_OBJS) $(TOOLS_OBJS) $(LLM_OBJS) $(LLM_CALL_OBJ) \
		$(HTTP_CLIENT_OBJ) $(SME_REUSE_OBJS) $(PQ_REUSE_OBJS) $(STORE_LIB) $(SQLITE_LIB) $(MBEDTLS_LIBS) \
		$(LDLIBS) $(LANG_OBJ)

# revert（T9b2）：/undo 三段式 + schema v1→v2 迁移 + 快照回滚（链
# tools 对象——mangle/快照与执行同口径；E7 + catalog.o+tokens.o=
# tools.o budget 段定价查询+orch.o 估算兜底引用）
# T4 /zoom：fbtermrc 编辑器单测（纯函数）
# O-23：CLI 退出码六案（fork+exec 真 ./occ；运行时未构建则诚实 skip）
../../../tests/ai-runtime/occ/tests/test_cli_rc: ../../../tests/ai-runtime/occ/tests/test_cli_rc.c
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_cli_rc.c

../../../tests/ai-runtime/occ/tests/test_zoomrc: ../../../tests/ai-runtime/occ/tests/test_zoomrc.c $(OBJ_DIR)/occ_zoomrc.o $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_zoomrc.c $(OBJ_DIR)/occ_zoomrc.o $(LANG_OBJ)

# B7-4a：D/G 工具进度帧净化/截断/组帧/开关（header-only，零链接依赖）
../../../tests/ai-runtime/occ/tests/test_events: ../../../tests/ai-runtime/occ/tests/test_events.c occ_events.h ../../../user/shared/include/desktop/occ_chat.h
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_events.c

../../../tests/ai-runtime/occ/tests/test_revert: ../../../tests/ai-runtime/occ/tests/test_revert.c $(OBJ_DIR)/occ_core/revert.o \
		   $(TOOLS_OBJS) $(OBJ_DIR)/occ_core/session.o \
		   $(OBJ_DIR)/occ_core/task.o $(OBJ_DIR)/occ_core/orch.o \
		   $(OBJ_DIR)/occ_core/review.o \
		   $(OBJ_DIR)/occ_llm/catalog.o \
		   $(OBJ_DIR)/occ_core/tokens.o \
		   $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_revert.c \
		$(OBJ_DIR)/occ_core/occ_sme.o $(SME_REUSE_OBJS) \
		$(OBJ_DIR)/occ_core/revert.o $(TOOLS_OBJS) \
		$(OBJ_DIR)/occ_core/session.o $(OBJ_DIR)/occ_core/task.o \
		$(OBJ_DIR)/occ_core/orch.o $(OBJ_DIR)/occ_core/review.o \
		$(OBJ_DIR)/occ_llm/catalog.o \
		$(OBJ_DIR)/occ_core/tokens.o \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# retry（T9b2）：重试分级矩阵 + 参数族（旋钮/env/缺省）+ 退避曲线
# （retry.c 纯计算，无传输依赖）
../../../tests/ai-runtime/occ/tests/test_retry: ../../../tests/ai-runtime/occ/tests/test_retry.c $(OBJ_DIR)/occ_llm/retry.o
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_retry.c \
		$(OBJ_DIR)/occ_llm/retry.o $(LDLIBS)

# replay（OCC-DEBT）：回放规划器——纯规划 + mock db 夹具（链 session）
../../../tests/ai-runtime/occ/tests/test_replay: ../../../tests/ai-runtime/occ/tests/test_replay.c $(OBJ_DIR)/occ_core/replay.o \
		   $(OBJ_DIR)/occ_core/session.o $(OBJ_DIR)/occ_core/task.o \
		   $(STORE_LIB) $(SQLITE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) $(SQLITE_INC) -o $@ ../../../tests/ai-runtime/occ/tests/test_replay.c \
		$(OBJ_DIR)/occ_core/replay.o $(OBJ_DIR)/occ_core/session.o \
		$(OBJ_DIR)/occ_core/task.o \
		$(STORE_LIB) $(SQLITE_LIB) $(LDLIBS) $(LANG_OBJ)

# tui_data（T9c3）：tools.json/trace/lease 读取器夹具对拍（aik_json only）
../../../tests/ai-runtime/occ/tests/test_tui_data: ../../../tests/ai-runtime/occ/tests/test_tui_data.c $(OBJ_DIR)/occ_tui/tui_data.o \
		     $(STORE_LIB) $(LANG_OBJ)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_tui_data.c \
		$(OBJ_DIR)/occ_tui/tui_data.o $(STORE_LIB) $(LANG_OBJ) $(LDLIBS)

# B3（PL-3 §4.13）：用户设置持久化单测——只链 occ_settings.o（libc-only，
# 不链 occ 二进制/DB/SME/ac；HOME 夹具隔离 + OCC_SETTINGS_PATH 覆盖）
../../../tests/ai-runtime/occ/tests/test_settings: ../../../tests/ai-runtime/occ/tests/test_settings.c $(OBJ_DIR)/occ_core/occ_settings.o
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ ../../../tests/ai-runtime/occ/tests/test_settings.c \
		$(OBJ_DIR)/occ_core/occ_settings.o $(LDLIBS)

$(STORE_LIB) $(SQLITE_LIB):
	@echo "缺 $@：请先在 user/shared/storage 构建（本 Makefile 不重建兄弟目录）"; exit 1

clean:
	rm -rf $(OBJ_DIR) $(PURE_BINS) $(NET_BINS) $(CORE_BINS) $(BIN_OCC) ../../../tests/ai-runtime/occ/tests/*.d

-include $(LLM_OBJS:.o=.d) $(LLM_CALL_OBJ:.o=.d) $(CORE_OBJS:.o=.d) \
	$(TUI_OBJS:.o=.d) $(LANG_OBJ:.o=.d) $(POLICY_REUSE_OBJS:.o=.d)
