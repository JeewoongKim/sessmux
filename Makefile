CXX := g++
CPPFLAGS := -Iinclude
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -g -O0

BUILD_DIR := build
TEST_DIR := tests
TEST_BUILD_DIR := $(BUILD_DIR)/tests

PROTOCOL_TEST := $(TEST_BUILD_DIR)/protocol_test
IPV4_ENDPOINT_TEST := $(TEST_BUILD_DIR)/ipv4_endpoint_test
SOCKET_IO_TEST := $(TEST_BUILD_DIR)/socket_io_test

COMMON_SRCS := \
	src/protocol.cpp \
	src/ipv4_endpoint.cpp \
	src/socket_io.cpp

SERVER_SRCS := src/ref_server_main.cpp $(COMMON_SRCS)
CLIENT_SRCS := src/client_main.cpp $(COMMON_SRCS)

SERVER_BIN := $(BUILD_DIR)/sessmux_ref_server
CLIENT_BIN := $(BUILD_DIR)/sessmux_client

TEST_BINS := \
	$(PROTOCOL_TEST) \
	$(IPV4_ENDPOINT_TEST) \
	$(SOCKET_IO_TEST)

.PHONY: all server client clean test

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

test: $(TEST_BINS)
	$(PROTOCOL_TEST)
	$(IPV4_ENDPOINT_TEST)
	$(SOCKET_IO_TEST)

$(PROTOCOL_TEST): \
		$(TEST_DIR)/protocol_test.cpp \
		$(TEST_DIR)/test_helpers.hpp \
		src/protocol.cpp
	mkdir -p $(TEST_BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Itests \
		$(TEST_DIR)/protocol_test.cpp \
		src/protocol.cpp \
		-o $(PROTOCOL_TEST)

$(IPV4_ENDPOINT_TEST): \
		$(TEST_DIR)/ipv4_endpoint_test.cpp \
		$(TEST_DIR)/test_helpers.hpp \
		src/ipv4_endpoint.cpp
	mkdir -p $(TEST_BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Itests \
		$(TEST_DIR)/ipv4_endpoint_test.cpp \
		src/ipv4_endpoint.cpp \
		-o $(IPV4_ENDPOINT_TEST)

$(SOCKET_IO_TEST): \
		$(TEST_DIR)/socket_io_test.cpp \
		$(TEST_DIR)/test_helpers.hpp \
		src/socket_io.cpp
	mkdir -p $(TEST_BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Itests \
		$(TEST_DIR)/socket_io_test.cpp \
		src/socket_io.cpp \
		-o $(SOCKET_IO_TEST)
