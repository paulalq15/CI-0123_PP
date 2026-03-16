# Linux Makefile

# Compiler settings
CC       := gcc
CXX      := g++
CFLAGS   := -g -c
CXXFLAGS := -g -c -std=c++11
PTHREAD  := -pthread

# Directory structure
SRC_DIR  := src
OBJ_DIR  := obj
BIN_DIR  := bin

# Detect all .cc files and derive corresponding object files
SRCS     := $(wildcard $(SRC_DIR)/*.cc)
OBJS     := $(patsubst $(SRC_DIR)/%.cc, $(OBJ_DIR)/%.o, $(SRCS))

# Targets
CLIENT   := $(BIN_DIR)/Client.out
BK       := $(BIN_DIR)/BookKeeper.out
FORK     := $(BIN_DIR)/Tenedor.out
SERVER   := $(BIN_DIR)/Server.out
TARGETS  := $(CLIENT) $(SERVER) $(FORK) $(BK)

# Default rule
all: $(TARGETS)

# Ensure obj and bin directories exist
$(OBJ_DIR) $(BIN_DIR):
	mkdir -p $@

# Compile .cc to .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cc | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

# Link Client (excluding Server, BookKeeper, Tenedor)
$(CLIENT): $(OBJ_DIR)/Client.o $(filter-out $(OBJ_DIR)/Client.o $(OBJ_DIR)/Server.o $(OBJ_DIR)/BookKeeper.o $(OBJ_DIR)/Tenedor.o, $(OBJS)) | $(BIN_DIR)
	$(CXX) $^ -o $@

# Link Tenedor (excluding Client, Server, BookKeeper)
$(FORK): $(OBJ_DIR)/Tenedor.o $(filter-out $(OBJ_DIR)/Client.o $(OBJ_DIR)/Server.o $(OBJ_DIR)/BookKeeper.o $(OBJ_DIR)/Tenedor.o, $(OBJS)) | $(BIN_DIR)
	$(CXX) $^ -o $@

# Link BookKeeper (excluding Client, Server, Tenedor)
$(BK): $(OBJ_DIR)/BookKeeper.o $(filter-out $(OBJ_DIR)/Client.o $(OBJ_DIR)/Server.o $(OBJ_DIR)/BookKeeper.o $(OBJ_DIR)/Tenedor.o, $(OBJS)) | $(BIN_DIR)
	$(CXX) $^ -o $@

# Link Server (excluding Client, BookKeeper, Tenedor)
$(SERVER): $(OBJ_DIR)/Server.o $(filter-out $(OBJ_DIR)/Client.o $(OBJ_DIR)/Server.o $(OBJ_DIR)/BookKeeper.o $(OBJ_DIR)/Tenedor.o, $(OBJS)) | $(BIN_DIR)
	$(CXX) $^ $(PTHREAD) -o $@

# Cleanup
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
