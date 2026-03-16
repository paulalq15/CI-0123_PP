CXX := g++
CXXFLAGS := -g -std=c++11 -c
PTHREAD := -pthread

# OpenSSL paths from Homebrew
OPENSSL_PATH := /opt/homebrew/opt/openssl
OPENSSL_CFLAGS := $(shell pkg-config --cflags openssl)
OPENSSL_LDFLAGS := $(shell pkg-config --libs openssl)

CXXFLAGS += $(OPENSSL_CFLAGS)
LDFLAGS := $(OPENSSL_LDFLAGS)

SRC_DIR := src
BUILD_DIR := build
BIN_DIR := bin
CERT_FILES := cert.pem key.pem

TARGETS := $(BIN_DIR)/client $(BIN_DIR)/server $(BIN_DIR)/fork $(BIN_DIR)/simulation

SRCS := Client.cc Server.cc Fork.cc Simulation.cc Socket.cc VSocket.cc SSLSocket.cc
SRCS := $(addprefix $(SRC_DIR)/,$(SRCS))
OBJS := $(patsubst $(SRC_DIR)/%.cc,$(BUILD_DIR)/%.o,$(SRCS))

all: $(CERT_FILES) $(TARGETS)

$(BIN_DIR)/client: $(BUILD_DIR)/Client.o $(BUILD_DIR)/Socket.o $(BUILD_DIR)/VSocket.o $(BUILD_DIR)/SSLSocket.o | $(BIN_DIR)
	$(CXX) -g $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/server: $(BUILD_DIR)/Server.o $(BUILD_DIR)/Socket.o $(BUILD_DIR)/VSocket.o $(BUILD_DIR)/SSLSocket.o | $(BIN_DIR)
	$(CXX) -g $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/fork: $(BUILD_DIR)/Fork.o $(BUILD_DIR)/SSLSocket.o $(BUILD_DIR)/VSocket.o $(BUILD_DIR)/Socket.o | $(BIN_DIR)
	$(CXX) -g $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/simulation: $(BUILD_DIR)/Simulation.o $(BUILD_DIR)/Socket.o $(BUILD_DIR)/VSocket.o $(BUILD_DIR)/SSLSocket.o | $(BIN_DIR)
	$(CXX) -g $^ -o $@ $(LDFLAGS) $(PTHREAD)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cc | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

cert.pem key.pem:
	@echo "[Makefile] Generando certificados autofirmados para SSL..."
	@openssl req -x509 -nodes -days 365 -newkey rsa:2048 -keyout key.pem -out cert.pem \
	    -subj "/C=CR/ST=SanJose/L=UCR/O=CI0123/OU=Redes/CN=localhost" > /dev/null 2>&1

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) cert.pem key.pem
