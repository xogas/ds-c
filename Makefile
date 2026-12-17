CC ?= gcc
AR ?= ar
BEAR ?= bear
CFLAGS ?= -std=c23 -pedantic-errors -Wall -Wextra -Werror -Wshadow -Wconversion -O2 -g
CPPFLAGS ?= -Iinclude

BUILD_DIR := build
LIB := $(BUILD_DIR)/libds-c.a
LIB_SRCS := $(wildcard src/*.c)
LIB_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(LIB_SRCS))
TEST_SRCS := $(wildcard tests/*.c)
TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%,$(TEST_SRCS))
EXAMPLE_SRCS := $(wildcard examples/*.c)
EXAMPLE_BINS := $(patsubst examples/%.c,$(BUILD_DIR)/examples/%,$(EXAMPLE_SRCS))

.PHONY: all lib test run-examples clean compile-commands

all: lib

lib: $(LIB)

$(LIB): $(LIB_OBJS) | $(BUILD_DIR)
	$(AR) rcs $@ $(LIB_OBJS)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

test: $(TEST_BINS)
	@set -e; \
	for t in $(TEST_BINS); do \
		echo "RUN $$t"; \
		./$$t; \
	done

$(BUILD_DIR)/tests/%: tests/%.c $(LIB) | $(BUILD_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

$(BUILD_DIR)/examples/%: examples/%.c $(LIB) | $(BUILD_DIR)/examples
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

run-examples: $(EXAMPLE_BINS)
	@set -e; \
	for e in $(EXAMPLE_BINS); do \
		echo "RUN $$e"; \
		./$$e; \
	done

$(BUILD_DIR)/tests $(BUILD_DIR)/examples: | $(BUILD_DIR)
	mkdir -p $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)

compile-commands:
	$(BEAR) --output compile_commands.json -- $(MAKE) clean all test run-examples

-include $(LIB_OBJS:.o=.d)
