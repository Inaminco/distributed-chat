# Distributed Chat Server - Root Makefile

# Compiler
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -I.

# Platform detection
ifeq ($(OS),Windows_NT)
    TARGET_EXT = .exe
    LDFLAGS = -lws2_32
else
    TARGET_EXT =
    LDFLAGS = -lpthread
endif

# Source files
COMMON_SRC = common/utils.c
SERVER_SRC = server/server.c server/client_manager.c server/room_manager.c $(COMMON_SRC)
CLIENT_SRC = client/client.c $(COMMON_SRC)

# Targets
SERVER = server/chat_server$(TARGET_EXT)
CLIENT = client/chat_client$(TARGET_EXT)

.PHONY: all clean server client

all: server client

server: $(SERVER)

client: $(CLIENT)

$(SERVER): $(SERVER_SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(CLIENT): $(CLIENT_SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(SERVER) $(CLIENT)
ifeq ($(OS),Windows_NT)
	del /Q $(SERVER) $(CLIENT) 2>nul
endif

# Help
help:
	@echo "Distributed Chat Server"
	@echo "======================="
	@echo ""
	@echo "Targets:"
	@echo "  make all      - Build both server and client"
	@echo "  make server   - Build server only"
	@echo "  make client   - Build client only"
	@echo "  make clean    - Remove built files"
	@echo ""
	@echo "Usage:"
	@echo "  Server: ./server/chat_server [port]"
	@echo "  Client: ./client/chat_client [host] [port]"
