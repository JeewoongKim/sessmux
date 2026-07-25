CXX := g++
CPPFLAGS := -Iinclude
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -g -O0

BUILD_DIR := build

COMMON_SRCS := \
	src/protocol.cpp \
	src/ipv4_endpoint.cpp \
	src/socket_io.cpp

SERVER_SRCS := src/ref_server_main.cpp $(COMMON_SRCS)
CLIENT_SRCS := src/client_main.cpp $(COMMON_SRCS)

SERVER_BIN := $(BUILD_DIR)/sessmux_ref_server
CLIENT_BIN := $(BUILD_DIR)/sessmux_client

.PHONY: all server client clean

all: server client

server: $(SERVER_BIN)

client: $(CLIENT_BIN)

$(SERVER_BIN): $(SERVER_SRCS)
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SERVER_SRCS) -o $(SERVER_BIN)

$(CLIENT_BIN): $(CLIENT_SRCS)
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CLIENT_SRCS) -o $(CLIENT_BIN)

clean:
	 rm -rf $(BUILD_DIR)
