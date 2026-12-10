# Test entry points that need explicit environments.
.DEFAULT_GOAL := inventory

ROOT := $(abspath ..)
AI := $(ROOT)/agent/ai
XVFB ?= /usr/bin/Xvfb
CC ?= cc
AI_SUITE := $(ROOT)/tests/ai-runtime/suite
STORAGE_LIB := $(ROOT)/user/shared/storage/libaikstore.a

.PHONY: inventory console desktop web-demo x11 packaging ai-runtime api-act
inventory:
	@cat "$(ROOT)/tests/catalog.tsv"

console:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/occ" -j1 test
	$(MAKE) -C "$(ROOT)/user/console/tui" -j1 test
	$(MAKE) -C "$(ROOT)/user/console/session" -j1 test
# P0: shared UI-language switch unit test (own Makefile, in-tree
# build; its test binary is covered by /user/**/tests/test_* in
# .gitignore) + the aikctl lang get|set round-trip.
	$(MAKE) -C "$(ROOT)/user/shared/lang" -j1 test
	bash "$(ROOT)/user/services/aikctl/tests/test_lang.sh"
# The greeter shows the language of the system file; its binary is
# tracked, so the test needs no build.
	python3 "$(ROOT)/tests/console/test_aik_greeter.py"

# BE-1: the model catalog queries of the text UI and the desktop, pinned
# byte-for-byte against each other on the committed snapshot. Needs a
# BUILD_DIR outside the tree, like the desktop entry point does.
SQLITE_LIB := $(ROOT)/user/shared/storage/libsqlite3.a
# The OCC suite the gate runs needs the storage library too, and the OCC
# Makefile does not build its sibling directory: both are built here first.
STORE_LIB := $(ROOT)/user/shared/storage/libaikstore.a

$(SQLITE_LIB) $(STORE_LIB):
	$(MAKE) -C "$(ROOT)/user/shared/storage" -j1 libsqlite3.a libaikstore.a

CHAT_CATALOG_TEST := $(BUILD_DIR)/test_chat_catalog

$(CHAT_CATALOG_TEST): $(ROOT)/tests/desktop/native/test_chat_catalog.c \
		$(ROOT)/user/desktop/native/chat_process.c $(ROOT)/user/desktop/native/chat_process.h \
		$(ROOT)/user/ai-runtime/observation/wire.c $(ROOT)/user/ai-runtime/observation/wire.h \
		$(ROOT)/user/shared/storage/store_json.c $(ROOT)/user/ai-runtime/occ/occ_llm/catalog.c \
		$(ROOT)/user/ai-runtime/occ/occ_llm/occ_catalog.h $(SQLITE_LIB)
	mkdir -p "$(BUILD_DIR)"
	$(CC) -Wall -Wextra -Werror -std=c11 -O2 -g \
		-I"$(ROOT)/user/desktop/native" -I"$(ROOT)/user/ai-runtime/observation" \
		-I"$(ROOT)/user/shared/include" -I"$(ROOT)/third_party/sqlite3" \
		-I"$(ROOT)/user/ai-runtime/occ" -o "$@" \
		$(ROOT)/tests/desktop/native/test_chat_catalog.c \
		$(ROOT)/user/desktop/native/chat_process.c \
		$(ROOT)/user/ai-runtime/observation/wire.c \
		$(ROOT)/user/shared/storage/store_json.c \
		$(ROOT)/user/ai-runtime/occ/occ_llm/catalog.c \
		"$(SQLITE_LIB)" -lm -lpthread -ldl

.PHONY: catalog
catalog: $(CHAT_CATALOG_TEST) $(STORE_LIB)
	$(MAKE) -C "$(ROOT)/user/ai-runtime/occ" -j1 tests/test_catalog
	OCC_SNAPSHOT="$(ROOT)/user/ai-runtime/occ/models.dev.snapshot.json" \
		"$(ROOT)/user/ai-runtime/occ/tests/test_catalog"
	"$(CHAT_CATALOG_TEST)" "$(ROOT)/user/ai-runtime/occ/models.dev.snapshot.json"

desktop:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/observation" BUILD_DIR="$(BUILD_DIR)" -j1 test
	$(MAKE) -C "$(ROOT)/user/desktop/native" BUILD_DIR="$(BUILD_DIR)" -j1 test-desktop-lang test test-chat test-ime test-component test-model-setup test-canvas test-canvas-draft test-apps test-file-ops test-wire test-ime-fields test-ime-recovery test-files-ui test-wallpaper-pick test-wallpaper-cache test-prepare-input test-files-ime test-files-text test-dock-tip
	python3 "$(ROOT)/build/i18n/test_i18n_check_desktop.py"
	python3 "$(ROOT)/build/i18n/gen_desktop_lang.py" --check
	python3 "$(ROOT)/build/i18n/i18n_check_desktop.py" --strict

# B5：web 桌面（席位进程）——desktopd 组件单测 + OCC 契约/鉴权/静态壳/
# 不再直连模型四套台架（隔离 HOME，不碰真实 ~/.occ）。
web-demo:
	$(MAKE) -C "$(ROOT)/user/desktop/web-demo" -j1 all
	$(MAKE) -C "$(ROOT)/user/desktop/web-demo" -j1 test
	@for t in test_occ_contract test_auth test_static_shell test_no_direct_model test_confirm test_model_config test_mode_file; do \
		echo "== $$t =="; python3 "$(ROOT)/tests/desktop/web-demo/$$t.py" || exit 1; \
	done

x11:
	$(MAKE) -C "$(ROOT)/user/desktop/native" BUILD_DIR="$(BUILD_DIR)" XVFB="$(XVFB)" -j1 test-x11

packaging:
	python3 "$(ROOT)/packaging/factory/factory_manifest.py" --selftest
	python3 "$(ROOT)/tests/packaging/test_release_history.py"
	python3 "$(ROOT)/build/factory_tree_inventory.py" --selftest
	bash "$(ROOT)/tests/packaging/test_factory_wants.sh"
	python3 "$(ROOT)/tests/packaging/test_compare_rootfs.py"
	python3 "$(ROOT)/tests/packaging/test_desktop_extra_component.py"
	python3 "$(ROOT)/tests/packaging/test_desktop_voice_component.py"
	python3 "$(ROOT)/tests/packaging/test_first_boot_guide.py"
	bash "$(ROOT)/tests/packaging/test_fbterm_splash.sh"
	python3 "$(ROOT)/tests/packaging/test_install_plan.py"
	python3 "$(ROOT)/tests/packaging/test_install_executor.py"
	python3 "$(ROOT)/tests/packaging/test_install_rescue.py"
	python3 "$(ROOT)/tests/packaging/test_factory_accounts.py"
	python3 "$(ROOT)/tests/packaging/test_iso_model_free.py"
	python3 "$(ROOT)/tests/packaging/test_voice_model.py"
	python3 "$(ROOT)/tests/packaging/test_ssh_ai.py"

# B5-3：netlink 人类写面（固定面/审计/非 tty/EACCES）+ 既有 batch 编码。
# 新套件直接链 cmd_netlink.c 的 NL_CTRL_PARSE_ONLY 纯函数面，无需 AI 内核。
# CON-02(g) 线 G：cmd_netlink.c 的审计写口改走共享 audit_line（组行/报文/
# 发送），补链同源；socket 缺席=回退今天本地写路径，断言不变。
ai-runtime:
	$(MAKE) -C "$(AI_SUITE)" -j1 test_netlink_batch
	$(CC) -Wall -Wextra -std=c11 -O2 -I"$(ROOT)/user/shared/include" \
		-DNL_CTRL_PARSE_ONLY -o "$(AI_SUITE)/test_netlink_audit" \
		"$(AI_SUITE)/test_netlink_audit.c" \
		"$(ROOT)/user/ai-runtime/shell/commands/cmd_netlink.c" \
		"$(ROOT)/user/shared/audit/audit_line.c"
	"$(AI_SUITE)/test_netlink_batch"
	"$(AI_SUITE)/test_netlink_audit"

# B5-3：/act 默认 403 write_disabled + 审计诚实 + 越过门后内核诚实失败。
# API 源码就地编译（user/services/api/Makefile 的 ../desktop 复用路径在
# 本树为 ../desktop/web-demo，历史遗留；本目标不依赖该 Makefile）。
API_SRCS := $(ROOT)/user/services/api/aikapi.c \
	    $(ROOT)/user/services/api/apiask.c \
	    $(ROOT)/user/services/api/apihttp.c \
	    $(ROOT)/user/services/api/apinl.c \
	    $(ROOT)/user/services/api/apiredact.c \
	    $(ROOT)/user/services/api/apiv2.c
API_REUSE := $(ROOT)/user/desktop/web-demo/dtcore.c \
	     $(ROOT)/user/desktop/web-demo/dtjson.c

$(STORAGE_LIB):
	$(MAKE) -C "$(ROOT)/user/shared/storage" -j1 all

api-act: $(STORAGE_LIB)
	$(CC) -Wall -Wextra -std=c11 -O2 -I"$(ROOT)/user/shared/include" \
		-o "$(ROOT)/tests/api/test_act_closed" \
		"$(ROOT)/tests/api/test_act_closed.c" $(API_SRCS) $(API_REUSE) \
		"$(STORAGE_LIB)" -lpthread -lm -lz \
		-Wl,--wrap=open -Wl,--wrap=open64 \
		-Wl,--wrap=api_http_read_body -Wl,--wrap=api_nl_act
	"$(ROOT)/tests/api/test_act_closed"
