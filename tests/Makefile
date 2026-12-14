# Test entry points that need explicit environments.
.DEFAULT_GOAL := inventory

ROOT := $(abspath ..)
AI := $(ROOT)/agent/ai
XVFB ?= /usr/bin/Xvfb
CC ?= cc
AI_SUITE := $(ROOT)/tests/ai-runtime/suite
STORAGE_LIB := $(ROOT)/user/shared/storage/libaikstore.a

.PHONY: inventory automount console desktop web-demo x11 packaging ai-runtime api-act catalog catalog-check tools
inventory:
	@cat "$(ROOT)/tests/catalog.tsv"
# B0: the thin wrapper gate over tests/catalog.tsv (per-row git ls-files
# counts only; whole-tree coverage belongs to make_map.py --check). Not
# wired into the gate script; the lead runs it once on the gate tree.
catalog-check:
	python3 "$(ROOT)/tools/test_catalog_map.py" --repo "$(ROOT)"

# R2-85/R2-06: the commit-message gate's own self-test. tools/check_commits.py
# reads every commit message, so its self-test gets a first-class entry point
# here like the other suites, and the root Makefile runs the same command in
# its make test list (item tools-tests). Listed per-file on purpose: unittest
# discover does not suit this suite, which reads sys.argv[1] as the optional
# path of the tool under test and gets the literal "discover" there instead.
# The fixtures live in temp dirs the suite creates and removes; nothing is
# written into the tree and no network is touched.
tools:
	python3 -I -B "$(ROOT)/tests/tools/test_check_commits.py"

automount:
# AM-1: 可移动介质自动挂载（先编出厂件——接线检查跑的就是它，对着旧的出厂件
# 查不出东西；P1.5 单测：普通构建 + ASAN/UBSAN 两轮；规则/单元/源码的接线静态核对）
	$(MAKE) -C "$(ROOT)/user/services/automount" -j1 all test
	$(MAKE) -C "$(ROOT)/user/services/automount" -j1 test-asan
	$(MAKE) -C "$(ROOT)/user/services/automount" -j1 test-wiring

console:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/occ" -j1 test
	$(MAKE) -C "$(ROOT)/user/console/tui" -j1 test
	$(MAKE) -C "$(ROOT)/user/console/session" -j1 test
# P0: shared UI-language switch unit test (own Makefile; source and
# extensionless binary live under tests/shared/lang/, covered
# by /tests/**/test_* in .gitignore) + the aikctl lang get|set round-trip.
	$(MAKE) -C "$(ROOT)/user/shared/lang" -j1 test
	bash "$(ROOT)/tests/services/aikctl/test_lang.sh"
# The greeter shows the language of the system file; its binary is
# tracked, so the test needs no build.
	python3 "$(ROOT)/tests/console/test_aik_greeter.py"
	python3 "$(ROOT)/tests/services/aikctl/test_media_list.py"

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
	$(MAKE) -C "$(ROOT)/user/ai-runtime/occ" -j1 ../../../tests/ai-runtime/occ/test_catalog
	OCC_SNAPSHOT="$(ROOT)/user/ai-runtime/occ/models.dev.snapshot.json" \
		"$(ROOT)/tests/ai-runtime/occ/test_catalog"
	"$(CHAT_CATALOG_TEST)" "$(ROOT)/user/ai-runtime/occ/models.dev.snapshot.json"

# The desktop's words in both languages. Chinese: the row as it always ran,
# every preview started in Chinese (AIK_TEST_LANG=zh: frame_input.py puts
# OCC_LANG=zh into the environment of the preview and points the language
# files of the machine away). English: the same suites with AIK_TEST_LANG=en,
# then the walk of test_english_words.py, which fails while a word of the
# desktop is cut with an ellipsis in English, is drawn in Chinese while the
# desktop speaks English, or differs between a desktop switched to a language
# while it runs and one started in it. One `make desktop` is green only when
# every word of it is. Both tiers run test-label-wrap, test-lang-follow,
# test-label-audit-cut and test-settings-lang as well; the English tier alone
# adds test-en-layout, the walk of the pages held against the list of the rows
# the Files window may still end in an ellipsis. test-label-audit-cut draws
# its rows through the label audit itself (tests/desktop/native/label_audit.c,
# linked with the wrap flags of the audit build) and switches the language in
# the process, so the two tiers run the same cases and the counting of the
# audit is held against the gate each time.
DESKTOP_TESTS := test-desktop-lang test test-chat test-ime test-component test-model-setup test-canvas test-canvas-draft test-apps test-file-ops test-wire test-ime-fields test-ime-recovery test-files-ui test-wallpaper-pick test-wallpaper-cache test-prepare-input test-files-ime test-files-text test-dock-tip test-lang-follow test-label-wrap test-label-audit-cut test-settings-lang
NATIVE := $(ROOT)/user/desktop/native
# The defaults of user/desktop/native/Makefile, which has no way to hand them out.
FONT ?= /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
FONT_FACE ?= 2
OCC ?= $(abspath $(ROOT)/user/ai-runtime/occ/occ)
IME ?= $(abspath $(ROOT)/user/input-method/aikime/aik-ime)
# The walk starts the input method with every preview, as the other suites do.
RIME_DATA ?= $(HOME)/p55-poc/rime-data
# The preview that carries english_words_probe.c is built in a directory of
# its own under the build directory: the probe never sits in the preview the
# Chinese tier tests, nor in one a package ships.
ENGLISH := $(abspath $(BUILD_DIR))/english
WORDS := $(abspath $(BUILD_DIR))/english-words
PROBE := $(WORDS)/english_words_probe.o
# What the probe wraps: the three ways the desktop cuts words with an
# ellipsis, and the glyph of the ellipsis.
WORD_WRAPS := -Wl,--wrap=label -Wl,--wrap=surface_caption -Wl,--wrap=surface_bar_item -Wl,--wrap=FT_Load_Char

.PHONY: desktop desktop-zh desktop-en desktop-en-suites desktop-en-words desktop-frames
desktop: desktop-zh desktop-en

desktop-zh:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/observation" BUILD_DIR="$(BUILD_DIR)" -j1 test
	AIK_TEST_LANG=zh $(MAKE) -C "$(NATIVE)" BUILD_DIR="$(BUILD_DIR)" -j1 $(DESKTOP_TESTS)
	python3 "$(ROOT)/tests/build/i18n/test_i18n_check_desktop.py"
	python3 "$(ROOT)/build/i18n/gen_desktop_lang.py" --check
	python3 "$(ROOT)/build/i18n/i18n_check_desktop.py" --strict

desktop-en: desktop-en-suites desktop-en-words

desktop-en-suites:
	AIK_TEST_LANG=en $(MAKE) -C "$(NATIVE)" BUILD_DIR="$(BUILD_DIR)" -j1 $(DESKTOP_TESTS) test-en-layout

$(PROBE): $(ROOT)/tests/desktop/native/english_words_probe.c $(NATIVE)/surface.h $(NATIVE)/desktop_lang.h
	mkdir -p "$(WORDS)"
	$(CC) -Wall -Wextra -Werror -std=c11 -O2 -g -I"$(NATIVE)" -I"$(ROOT)/user/shared/include" \
		-I"$(ROOT)/user/ai-runtime/observation" -I"$(ROOT)/user/ai-runtime/occ" -I"$(ROOT)/third_party/sqlite3" \
		$(shell pkg-config --cflags freetype2) -c $< -o $@

.PHONY: english-probe english-plain
# The preview that carries the probe, in a directory of its own. Its make is
# asked every time, for it alone knows what the preview is made of, and links
# it again when any of that changed. The probe goes in as a library on the
# command line, which that make does not count as something the preview is
# made of: when the probe is newer than the preview, the preview is taken away
# first, to be linked again.
english-probe: $(PROBE)
	@if [ "$(PROBE)" -nt "$(ENGLISH)/aik-desktop-graphics" ]; then rm -f "$(ENGLISH)/aik-desktop-graphics"; fi
	$(MAKE) -C "$(NATIVE)" BUILD_DIR="$(ENGLISH)" LDFLAGS="$(WORD_WRAPS)" LDLIBS="$(PROBE)" \
		"$(ENGLISH)/aik-desktop-graphics"

# The preview without the probe, the one the Chinese tier tests, and the two
# fixtures every desktop test runs a preview with. The walk is taken under this
# preview too, and must be the walk under the probe.
english-plain:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/observation" BUILD_DIR="$(abspath $(BUILD_DIR))" -j1 all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	$(MAKE) -C "$(NATIVE)" BUILD_DIR="$(abspath $(BUILD_DIR))" "$(abspath $(BUILD_DIR))/aik-desktop-graphics"

desktop-en-words: english-probe english-plain
	@set -eu; out="$(WORDS)/out"; log="$(WORDS)/walk.log"; rm -rf "$$out"; mkdir -p "$$out"; \
		rc=0; env -u AIK_TEST_LANG AIK_WORDS_DIR="$$out" AIK_WORDS_PROOF="$$out/frames" \
			AIK_LABEL_GLYPHS="$$out/ellipsis.tsv" AIK_IME_DATA="$(RIME_DATA)" \
			AIK_WORDS_KEEP_DIFFERENCES=1 AIK_WORDS_PLAIN="$(abspath $(BUILD_DIR))/aik-desktop-graphics" \
			python3 "$(ROOT)/tests/desktop/native/test_english_words.py" "$(ENGLISH)/aik-desktop-graphics" \
			"$(abspath $(BUILD_DIR))/aik-occ-watch" "$(abspath $(BUILD_DIR))/test_occ_database" \
			"$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)" \
			> "$$log" 2>&1 || rc=$$?; \
		cat "$$log"; echo "test-english-words: the tables and the frames of the walk are in $$out (rc=$$rc)"; exit $$rc

# The frames of both languages with the commit of the tree that drew them: the
# gate as it runs, keeping every frame the suites keep, and the frames of the
# walk. One command, for a fresh set after the layout of a language changed;
# what it says about the gate is written beside the frames, and the frames
# are kept whatever it says.
desktop-frames:
	bash "$(ROOT)/tests/desktop/native/capture_frames.sh" "$(ROOT)" "$(abspath $(BUILD_DIR))" "$(FRAMES_OUT)"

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
	python3 "$(ROOT)/tests/packaging/test_image_manifest.py"
	python3 "$(ROOT)/tests/packaging/test_edition_fixture.py"
	python3 "$(ROOT)/tests/packaging/test_no_tests_in_image.py"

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
