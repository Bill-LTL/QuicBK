CC = gcc

CFLAGS = -Wall -Icommon -g -O0 -Iclient_core/include -Iucs_cli/include -Iucs_gui/include
PICFLAGS = -fPIC
DEBUGFLAGS = -g

LIBS = -lcrypto -lsqlite3 -lpthread


# =========================
# Directories
# =========================

SERVER_BUILD = build/server
CLIENT_BUILD = build/client
CLIENT_DEBUG_BUILD = build/client/debug


# =========================
# Source files
# =========================

SERVER_SRC = \
	server/main.c \
	server/storage.c \
	server/db_manager.c \
	server/auth.c \
	common/utils.c

CLIENTCORE_SRC = \
	client_core/src/index.c \
	client_core/src/storage_sqlite.c \
	client_core/src/packagescanner.c \
	client_core/src/main.c \
	common/utils.c \
	common/cJSON.c

CLIENT_CLI_SRC = \
	ucs_cli/src/main.c \
	ucs_cli/src/cli.c

CLIENT_GUI_SRC = \
	ucs_gui/src/main.c


# =========================
# Object files
# =========================

SERVER_OBJ = $(SERVER_SRC:.c=.o)

CLIENTCORE_OBJ = $(CLIENTCORE_SRC:.c=.o)

CLIENT_CLI_OBJ = $(CLIENT_CLI_SRC:.c=.o)

CLIENT_GUI_OBJ = $(CLIENT_GUI_SRC:.c=.o)


# =========================
# Output
# =========================

SERVER = $(SERVER_BUILD)/ucs_server

CLIENT_LIB = $(CLIENT_BUILD)/libucsbc.so

CLIENT_CLI = $(CLIENT_BUILD)/ucs

CLIENT_GUI = $(CLIENT_BUILD)/ucs-gui


# =========================
# Localization
# =========================

MO_zh_TW = locale/zh_TW/LC_MESSAGES/ucsb.mo
MO_ja_JP = locale/ja_JP/LC_MESSAGES/ucsb.mo

PO_zh_TW = locale/zh_TW/LC_MESSAGES/zh_TW.po
PO_ja_JP = locale/ja_JP/LC_MESSAGES/ja_JP.po

MO_FILES = \
	$(MO_zh_TW) \
	$(MO_ja_JP)


# =========================
# Phony targets
# =========================

.PHONY: all \
	server \
	client \
	client-core \
	client-cli \
	client-gui \
	debug_server \
	debug_client \
	run_server \
	run_client \
	run_debug_server \
	run_debug_client \
	locale \
	clean


# =========================
# Default
# =========================

all: server client


# =========================
# Server
# =========================

server: $(SERVER)

$(SERVER): $(SERVER_OBJ) $(MO_FILES)
	mkdir -p $(SERVER_BUILD)
	$(CC) $(SERVER_OBJ) $(LIBS) -o $@


# =========================
# Client
# =========================

client: client-core client-cli client-gui


# =========================
# Client Core
# =========================

client-core: $(CLIENT_LIB)

$(CLIENT_LIB): $(CLIENTCORE_OBJ) $(MO_FILES)
	mkdir -p $(CLIENT_BUILD)
	$(CC) -shared $(CLIENTCORE_OBJ) $(LIBS) -o $@


# =========================
# CLI
# =========================

client-cli: $(CLIENT_CLI)

$(CLIENT_CLI): $(CLIENT_CLI_OBJ) $(CLIENT_LIB)
	mkdir -p $(CLIENT_BUILD)
	$(CC) $(CLIENT_CLI_OBJ) \
		-L$(CLIENT_BUILD) \
		-lucsbc \
		-o $@


# =========================
# GUI
# =========================

client-gui: $(CLIENT_GUI)

$(CLIENT_GUI): $(CLIENT_GUI_OBJ) $(CLIENT_LIB)
	mkdir -p $(CLIENT_BUILD)
	$(CC) $(CLIENT_GUI_OBJ) \
		-L$(CLIENT_BUILD) \
		-lucsbc \
		-o $@


# =========================
# Object compilation
# =========================

client_core/src/%.o: client_core/src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(PICFLAGS) -c $< -o $@

common/%.o: common/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(PICFLAGS) -c $< -o $@

server/%.o: server/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

ucs_cli/src/%.o: ucs_cli/src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

ucs_gui/src/%.o: ucs_gui/src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@


# =========================
# Debug
# =========================

debug_server: $(SERVER_BUILD)/debug/ucs_server

$(SERVER_BUILD)/debug/ucs_server: $(SERVER_OBJ)
	mkdir -p $(SERVER_BUILD)/debug
	$(CC) $(DEBUGFLAGS) $(SERVER_OBJ) $(LIBS) -o $@

debug_client: CFLAGS += $(DEBUGFLAGS)
debug_client: client-cli


# =========================
# Localization
# =========================

locale: $(MO_FILES)

$(MO_zh_TW): $(PO_zh_TW)
	mkdir -p $(dir $@)
	msgfmt $< -o $@

$(MO_ja_JP): $(PO_ja_JP)
	mkdir -p $(dir $@)
	msgfmt $< -o $@


# =========================
# Run
# =========================

run_server: server
	./$(SERVER)

run_client: client-cli
	LD_LIBRARY_PATH=$(CLIENT_BUILD) ./$(CLIENT_CLI)

run_debug_server: debug_server
	gdb ./$(SERVER_BUILD)/debug/ucs_server

run_debug_client: debug_client
	LD_LIBRARY_PATH=$(CLIENT_BUILD) gdb ./$(CLIENT_CLI)


# =========================
# Clean
# =========================

clean:
	rm -f $(SERVER_OBJ)
	rm -f $(CLIENTCORE_OBJ)
	rm -f $(CLIENT_CLI_OBJ)
	rm -f $(CLIENT_GUI_OBJ)

	rm -rf $(SERVER_BUILD)
	rm -rf $(CLIENT_BUILD)