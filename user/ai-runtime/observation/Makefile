CC ?= cc
CPPFLAGS += -I../../../user/shared/include
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Werror

ifndef BUILD_DIR
$(error Specify BUILD_DIR outside the source tree)
endif

preview := $(BUILD_DIR)/aik-desktop-preview
bridge := $(BUILD_DIR)/aik-occ-watch
fixture := $(BUILD_DIR)/test_occ_database
json := ../../shared/storage/store_json.c
json_header := ../../../user/shared/include/store/store_json.h
wire := wire.c $(json)
# P0：occ_lang 的优先级链依赖共享语言开关 ui_lang（libc-only）
core := ../../../user/ai-runtime/occ/occ_core/session.c ../../../user/ai-runtime/occ/occ_core/task.c ../../../user/ai-runtime/occ/occ_core/occ_lang.c ../../../user/shared/lang/ui_lang.c
core_headers := ../../../user/ai-runtime/occ/occ_core/occ_session.h ../../../user/ai-runtime/occ/occ_core/task.h \
	../../../user/ai-runtime/occ/occ_core/occ_lang.h ../../../user/ai-runtime/occ/occ_core/occ_lang_tab.h ../../../user/ai-runtime/occ/occ_llm/occ_llm.h ../../../user/shared/include/ui_lang.h
core_flags := -I../../../user/ai-runtime/occ -I../../../third_party/sqlite3
sqlite := ../../shared/storage/libsqlite3.a

.PHONY: all test test-systemd
all: $(preview) $(bridge)

$(preview): watch.c $(wire) wire.h observer.h $(json_header)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) watch.c $(wire) $(LDLIBS) -lm -o "$@"

$(sqlite): ../../../third_party/sqlite3/sqlite3.c ../../../third_party/sqlite3/sqlite3.h
	$(MAKE) -C ../../shared/storage libsqlite3.a

$(bridge): bridge.c $(wire) wire.h ../../../user/shared/include/desktop/component_lease.h $(json_header) $(core) $(core_headers) $(sqlite)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(core_flags) $(CFLAGS) $(LDFLAGS) bridge.c $(wire) $(core) $(sqlite) $(LDLIBS) -lm -lpthread -o "$@"

$(fixture): ../../../tests/ai-runtime/observation/test_occ_database.c $(json) $(json_header) $(core) $(core_headers) $(sqlite)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(core_flags) $(CFLAGS) $(LDFLAGS) ../../../tests/ai-runtime/observation/test_occ_database.c $(json) $(core) $(sqlite) $(LDLIBS) -lm -lpthread -o "$@"

test: $(preview) $(bridge) $(fixture)
	python3 ../../../tests/ai-runtime/observation/test_watch.py "$(preview)"
	python3 ../../../tests/ai-runtime/observation/test_bridge.py "$(bridge)" "$(preview)" "$(fixture)"

# Explicit L1 check using uniquely named runtime-only user units.
test-systemd: $(preview) $(bridge) $(fixture)
	python3 ../../../tests/ai-runtime/observation/test_systemd.py "$(bridge)" "$(preview)" "$(fixture)"
