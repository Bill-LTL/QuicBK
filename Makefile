CFLAGS = -Wall -I./common
LIBS = -lcrypto


all: ucs_server ucs_client


ucs_server: server/main.c server/storage.c server/db_manager.c server/auth.c common/utils.c
	gcc $(CFLAGS) server/main.c server/storage.c server/db_manager.c server/auth.c common/utils.c -o ucs_server


ucs_client: client/main.c client/collector.c client/streamer.c client/ui_manager.c client/index.c common/utils.c common/cJSON.c
	gcc $(CFLAGS) -lpthread client/main.c client/collector.c client/streamer.c client/ui_manager.c client/index.c common/utils.c common/cJSON.c -o ucs_client $(LIBS)


clean:
	rm -f ucs_server ucs_client