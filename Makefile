CC := cc
AR ?= ar
BEAR ?= bear
CFLAGS ?= -std=c23 -pedantic-errors -Wall -Wextra -Werror -Wshadow -Wconversion -Wunused -O2 -g
CPPFLAGS ?= -Iinclude
SANITIZE_CFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer

BUILD_DIR := build
SANITIZE_BUILD_DIR := build-san

LIB_SRCS := $(wildcard src/*.c)
LIB_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(LIB_SRCS))
SAN_LIB_OBJS := $(patsubst src/%.c,$(SANITIZE_BUILD_DIR)/%.o,$(LIB_SRCS))

LIB := $(BUILD_DIR)/libds-c.a
SAN_LIB := $(SANITIZE_BUILD_DIR)/libds-c.a

TEST_SRCS := $(wildcard tests/*.c)
TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%,$(TEST_SRCS))
SAN_TEST_BINS := $(patsubst tests/%.c,$(SANITIZE_BUILD_DIR)/tests/%,$(TEST_SRCS))

EXAMPLE_SRCS := $(wildcard examples/*.c)
EXAMPLE_BINS := $(patsubst examples/%.c,$(BUILD_DIR)/examples/%,$(EXAMPLE_SRCS))
SAN_EXAMPLE_BINS := $(patsubst examples/%.c,$(SANITIZE_BUILD_DIR)/examples/%,$(EXAMPLE_SRCS))

.PHONY: all lib test run-examples clean compile-commands

all: lib

lib: $(LIB)

$(LIB): $(LIB_OBJS) | $(BUILD_DIR)
	$(AR) rcs $@ $(LIB_OBJS)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

test: $(TEST_BINS) $(SAN_TEST_BINS)
	./scripts/run.sh $(TEST_BINS) $(SAN_TEST_BINS)

$(BUILD_DIR)/tests/%: tests/%.c $(LIB) | $(BUILD_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

$(SAN_LIB): $(SAN_LIB_OBJS) | $(SANITIZE_BUILD_DIR)
	$(AR) rcs $@ $(SAN_LIB_OBJS)

$(SANITIZE_BUILD_DIR)/%.o: src/%.c | $(SANITIZE_BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANITIZE_CFLAGS) -MMD -MP -c $< -o $@

$(SANITIZE_BUILD_DIR)/tests/%: tests/%.c $(SAN_LIB) | $(SANITIZE_BUILD_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANITIZE_CFLAGS) $< $(SAN_LIB) -o $@

$(BUILD_DIR)/examples/%: examples/%.c $(LIB) | $(BUILD_DIR)/examples
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

$(SANITIZE_BUILD_DIR)/examples/%: examples/%.c $(SAN_LIB) | $(SANITIZE_BUILD_DIR)/examples
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANITIZE_CFLAGS) $< $(SAN_LIB) -o $@

run-examples: $(EXAMPLE_BINS) $(SAN_EXAMPLE_BINS)
	./scripts/run.sh $(EXAMPLE_BINS) $(SAN_EXAMPLE_BINS)

$(BUILD_DIR)/tests $(BUILD_DIR)/examples: | $(BUILD_DIR)
	mkdir -p $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(SANITIZE_BUILD_DIR)/tests $(SANITIZE_BUILD_DIR)/examples: | $(SANITIZE_BUILD_DIR)
	mkdir -p $@

$(SANITIZE_BUILD_DIR):
	mkdir -p $(SANITIZE_BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR) $(SANITIZE_BUILD_DIR)

compile-commands:
	$(MAKE) clean
	$(BEAR) --output compile_commands.json -- $(MAKE) $(LIB) $(TEST_BINS) $(EXAMPLE_BINS)

-include $(LIB_OBJS:.o=.d)
-include $(SAN_LIB_OBJS:.o=.d)
