CC := cc
AR ?= ar
BEAR ?= bear
CFLAGS ?= -std=c23 -pedantic-errors -Wall -Wextra -Werror -Wshadow -Wconversion -Wunused -O2 -g
CPPFLAGS ?= -Iinclude
TEST_CPPFLAGS := $(CPPFLAGS) -Itests
SANITIZE_CFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer

BUILD_DIR := build
SANITIZE_BUILD_DIR := build-san

LIB_SRCS := $(wildcard src/*/*.c)
LIB_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(LIB_SRCS))
SAN_LIB_OBJS := $(patsubst src/%.c,$(SANITIZE_BUILD_DIR)/%.o,$(LIB_SRCS))

LIB := $(BUILD_DIR)/libdsa.a
SAN_LIB := $(SANITIZE_BUILD_DIR)/libdsa.a

TEST_SRCS := $(wildcard tests/*/*.c)
TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%,$(TEST_SRCS))
SAN_TEST_BINS := $(patsubst tests/%.c,$(SANITIZE_BUILD_DIR)/tests/%,$(TEST_SRCS))

BENCH_SRCS := $(wildcard benchmarks/*.c benchmarks/*/*.c)
BENCH_BINS := $(patsubst benchmarks/%.c,$(BUILD_DIR)/benchmarks/%,$(BENCH_SRCS))

EXAMPLE_SRCS := $(wildcard examples/*.c examples/*/*.c)
EXAMPLE_BINS := $(patsubst examples/%.c,$(BUILD_DIR)/examples/%,$(EXAMPLE_SRCS))

.PHONY: all lib test sanitize benchmarks examples clean compile-commands

all: lib

lib: $(LIB)

$(LIB): $(LIB_OBJS)
	mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $(LIB_OBJS)

$(BUILD_DIR)/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(SANITIZE_BUILD_DIR)/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANITIZE_CFLAGS) -MMD -MP -c $< -o $@

$(SAN_LIB): $(SAN_LIB_OBJS)
	mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $(SAN_LIB_OBJS)

test: $(TEST_BINS)
	./scripts/run.sh $(TEST_BINS)

$(BUILD_DIR)/tests/%: tests/%.c $(LIB)
	mkdir -p $(dir $@)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

sanitize: $(SAN_TEST_BINS)
	./scripts/run.sh $(SAN_TEST_BINS)

$(SANITIZE_BUILD_DIR)/tests/%: tests/%.c $(SAN_LIB)
	mkdir -p $(dir $@)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $(SANITIZE_CFLAGS) $< $(SAN_LIB) -o $@

$(BUILD_DIR)/benchmarks/%: benchmarks/%.c $(LIB)
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

benchmarks: $(BENCH_BINS)
	./scripts/run.sh $(BENCH_BINS)

$(BUILD_DIR)/examples/%: examples/%.c $(LIB)
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) -o $@

examples: $(EXAMPLE_BINS)
	./scripts/run.sh $(EXAMPLE_BINS)

clean:
	rm -rf $(BUILD_DIR) $(SANITIZE_BUILD_DIR)

compile-commands:
	$(MAKE) clean
	$(BEAR) --output compile_commands.json -- $(MAKE) $(LIB) $(TEST_BINS) $(BENCH_BINS) $(EXAMPLE_BINS)

-include $(LIB_OBJS:.o=.d)
-include $(SAN_LIB_OBJS:.o=.d)
