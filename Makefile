CC      ?= gcc
CSTD    ?= -std=c11
WARN    := -Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes
CFLAGS  ?= -O2 $(CSTD) $(WARN) -Iinclude
LDFLAGS ?=

SRC_DIR := src
INC_DIR := include
OBJ_DIR := build
BIN_DIR := bin

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

TARGET := $(BIN_DIR)/nonogram

TEST_SRC := tests/test_basic.c
TEST_BIN := $(BIN_DIR)/test_basic
TEST_OBJS := $(filter-out $(OBJ_DIR)/main.o,$(OBJS))

.PHONY: all clean test run

all: $(TARGET)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_DIR):
	mkdir -p $@

$(BIN_DIR):
	mkdir -p $@

test: $(TEST_BIN)
	$(TEST_BIN)

$(TEST_BIN): $(TEST_SRC) $(TEST_OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(TEST_SRC) $(TEST_OBJS) -o $@ $(LDFLAGS)

run: $(TARGET)
	$(TARGET) examples/jad.nono

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

-include $(DEPS)
