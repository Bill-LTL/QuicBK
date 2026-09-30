CFLAGS = -Wall -I./common
LIBS = -lcrypto -lsqlite3

.PHONY: all server client debug_server debug_client \
        run_server run_client run_debug_server run_debug_client clean

MO_zh_TW = locale/zh_TW/LC_MESSAGES/ucsb.mo
MO_ja_JP = locale/ja_JP/LC_MESSAGES/ucsb.mo

PO_zh_TW = locale/zh_TW/LC_MESSAGES/zh_TW.po
PO_ja_JP = locale/ja_JP/LC_MESSAGES/ja_JP.po

SERVER_SRC = server/main.c \
             server/storage.c \
             server/db_manager.c \
             server/auth.c \
             common/utils.c

CLIENT_SRC = client/src/main.c \
             client/src/collector.c \
             client/src/streamer.c \
             client/src/ui_manager.c \
             client/src/index.c \
             client/src/packagescanner.c \
             common/utils.c \
             common/cJSON.c

all: server client

server: $(SERVER_SRC) $(MO_zh_TW) $(MO_ja_JP)
	gcc $(CFLAGS) $(SERVER_SRC) -o server/build/ucs_server

client: $(CLIENT_SRC) $(MO_zh_TW) $(MO_ja_JP)
	gcc $(CFLAGS) -lpthread $(CLIENT_SRC) -o client/build/ucs_client $(LIBS)
        

debug_server: $(SERVER_SRC) $(MO_zh_TW) $(MO_ja_JP)
	gcc $(CFLAGS) -g $(SERVER_SRC) -o server/build/debug/ucs_server

debug_client: $(CLIENT_SRC) $(MO_zh_TW) $(MO_ja_JP)
	gcc $(CFLAGS) -g -lpthread $(CLIENT_SRC) -o client/build/debug/ucs_client $(LIBS)

$(MO_zh_TW): $(PO_zh_TW)
	msgfmt $(PO_zh_TW) -o $(MO_zh_TW)

$(MO_ja_JP): $(PO_ja_JP)
	msgfmt $(PO_ja_JP) -o $(MO_ja_JP)

run_server: ./server/build/ucs_server
	./server/build/ucs_server

run_client: client/build/ucs_client
	./client/build/ucs_client

run_debug_server: debug_server
	gdb ./server/build/debug/ucs_server

run_debug_client: debug_client
	gdb ./client/build/debug/ucs_client

clean:
	rm -f server/build/* server/build/debug/*
	rm -f client/build/* client/build/debug/*