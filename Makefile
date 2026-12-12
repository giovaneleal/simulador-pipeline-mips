CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude
BUILD_DIR := build
SOURCES := src/main.c src/parser.c src/simulador.c src/relatorio.c
OBJECTS := $(SOURCES:src/%.c=$(BUILD_DIR)/%.o)
TESTS := test_parser test_simulador test_relatorio

.PHONY: all clean test $(TESTS)

all: $(BUILD_DIR)/simulador-mips

$(BUILD_DIR)/simulador-mips: $(OBJECTS)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

$(TESTS): %: tests/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< -o $(BUILD_DIR)/$@
	$(BUILD_DIR)/$@

test: $(TESTS)

clean:
	rm -rf $(BUILD_DIR)
