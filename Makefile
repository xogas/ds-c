CC ?= cc
AR ?= ar
BEAR ?= bear

WARN_CFLAGS := -std=c23 -pedantic-errors -Wall -Wextra -Wconversion -Wshadow -Wunused -Wformat=2 -Wswitch-enum -Wundef -Wcast-qual
CI_CFLAGS := $(if $(filter 1,$(CI)),-Werror,)
DEBUG_CFLAGS := $(WARN_CFLAGS) -O0 -g $(CI_CFLAGS)
RELEASE_CFLAGS := $(WARN_CFLAGS) -O2 -DNDEBUG $(CI_CFLAGS)
SANITIZE_CFLAGS := $(WARN_CFLAGS) -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all $(CI_CFLAGS)

CFLAGS ?=
CPPFLAGS ?= -Iinclude
TEST_CPPFLAGS := $(CPPFLAGS) -Itests

BUILD_DIR := build
DEBUG_BUILD_DIR := build-debug
SANITIZE_BUILD_DIR := build-san

LIB_SRCS := $(wildcard src/*/*.c)
RELEASE_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(LIB_SRCS))
DEBUG_OBJS := $(patsubst src/%.c,$(DEBUG_BUILD_DIR)/%.o,$(LIB_SRCS))
SAN_LIB_OBJS := $(patsubst src/%.c,$(SANITIZE_BUILD_DIR)/%.o,$(LIB_SRCS))

LIB := $(BUILD_DIR)/libds.a
DEBUG_LIB := $(DEBUG_BUILD_DIR)/libds.a
SAN_LIB := $(SANITIZE_BUILD_DIR)/libds.a

TEST_SRCS := $(wildcard tests/*/*.c)
TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%,$(TEST_SRCS))
DEBUG_TEST_BINS := $(patsubst tests/%.c,$(DEBUG_BUILD_DIR)/tests/%,$(TEST_SRCS))
SAN_TEST_BINS := $(patsubst tests/%.c,$(SANITIZE_BUILD_DIR)/tests/%,$(TEST_SRCS))

EXAMPLE_SRCS := $(wildcard examples/*.c examples/*/*.c)
EXAMPLE_BINS := $(patsubst examples/%.c,$(BUILD_DIR)/examples/%,$(EXAMPLE_SRCS))

.PHONY: all lib test test-release test-debug sanitize examples clean compile-commands

all: lib

lib: $(LIB)

$(LIB): $(RELEASE_OBJS)
	mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $(RELEASE_OBJS)

$(DEBUG_LIB): $(DEBUG_OBJS)
	mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $(DEBUG_OBJS)

$(SAN_LIB): $(SAN_LIB_OBJS)
	mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $(SAN_LIB_OBJS)

$(BUILD_DIR)/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(RELEASE_CFLAGS) -MMD -MP -c $< -o $@

$(DEBUG_BUILD_DIR)/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEBUG_CFLAGS) -MMD -MP -c $< -o $@

$(SANITIZE_BUILD_DIR)/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANITIZE_CFLAGS) -MMD -MP -c $< -o $@

test: test-release test-debug

test-release: $(TEST_BINS)
	./scripts/run.sh $(TEST_BINS)

test-debug: $(DEBUG_TEST_BINS)
	./scripts/run.sh $(DEBUG_TEST_BINS)

$(BUILD_DIR)/tests/%: tests/%.c $(LIB)
	mkdir -p $(dir $@)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $(RELEASE_CFLAGS) -MMD -MP -MF $@.d $< $(LIB) -o $@

$(DEBUG_BUILD_DIR)/tests/%: tests/%.c $(DEBUG_LIB)
	mkdir -p $(dir $@)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $(DEBUG_CFLAGS) -MMD -MP -MF $@.d $< $(DEBUG_LIB) -o $@

sanitize: $(SAN_TEST_BINS)
	ASAN_OPTIONS=detect_leaks=1 ./scripts/run.sh $(SAN_TEST_BINS)

$(SANITIZE_BUILD_DIR)/tests/%: tests/%.c $(SAN_LIB)
	mkdir -p $(dir $@)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $(SANITIZE_CFLAGS) -MMD -MP -MF $@.d $< $(SAN_LIB) -o $@

$(BUILD_DIR)/examples/%: examples/%.c $(LIB)
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(RELEASE_CFLAGS) -MMD -MP -MF $@.d $< $(LIB) -o $@

examples: $(EXAMPLE_BINS)
	./scripts/run.sh $(EXAMPLE_BINS)

clean:
	rm -rf $(BUILD_DIR) $(DEBUG_BUILD_DIR) $(SANITIZE_BUILD_DIR)

compile-commands:
	$(MAKE) clean
	$(BEAR) --output compile_commands.json -- $(MAKE) $(LIB) $(TEST_BINS) $(EXAMPLE_BINS)

-include $(RELEASE_OBJS:.o=.d) $(DEBUG_OBJS:.o=.d) $(SAN_LIB_OBJS:.o=.d)
-include $(TEST_BINS:=.d) $(DEBUG_TEST_BINS:=.d) $(SAN_TEST_BINS:=.d) $(EXAMPLE_BINS:=.d)
