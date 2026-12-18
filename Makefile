CC ?= gcc
CFLAGS := -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -Iinclude
SANFLAGS := -fsanitize=address,undefined

BUILD_DIR := build
SRC_DIR := src
TEST_DIR := tests

CORE_SRCS := $(SRC_DIR)/lexer.c $(SRC_DIR)/parser.c $(SRC_DIR)/executor.c $(SRC_DIR)/builtin.c
SHELL_SRCS := $(SRC_DIR)/main.c $(SRC_DIR)/shell.c $(CORE_SRCS)

SHELL_BIN := $(BUILD_DIR)/mysh
TEST_LEXER_BIN := $(BUILD_DIR)/test_lexer
TEST_PARSER_BIN := $(BUILD_DIR)/test_parser

.PHONY: all test run clean

all: $(SHELL_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(SHELL_BIN): $(SHELL_SRCS) include/lexer.h include/parser.h include/executor.h include/shell.h include/builtin.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) $(SHELL_SRCS) -o $(SHELL_BIN) -lreadline

$(TEST_LEXER_BIN): $(TEST_DIR)/test_lexer.c $(SRC_DIR)/lexer.c include/lexer.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) $(TEST_DIR)/test_lexer.c $(SRC_DIR)/lexer.c -o $(TEST_LEXER_BIN)

$(TEST_PARSER_BIN): $(TEST_DIR)/test_parser.c $(SRC_DIR)/lexer.c $(SRC_DIR)/parser.c include/lexer.h include/parser.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SANFLAGS) $(TEST_DIR)/test_parser.c $(SRC_DIR)/lexer.c $(SRC_DIR)/parser.c -o $(TEST_PARSER_BIN)

test: $(TEST_LEXER_BIN) $(TEST_PARSER_BIN)
	./$(TEST_LEXER_BIN)
	./$(TEST_PARSER_BIN)

run: $(SHELL_BIN)
	./$(SHELL_BIN)

clean:
	rm -rf $(BUILD_DIR)
