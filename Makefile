CC := gcc
SANITIZE := 
CFLAGS := -Wall -Wextra -Werror -Isrc -MMD -MP -g
LDFLAGS :=

APP_SRC := src/main.c
LIB_SRCS := src/dict.c src/cmd.c src/net.c src/resp.c

APP_OBJ := $(patsubst src/%.c,build/%.o,$(APP_SRC))
LIB_OBJS := $(patsubst src/%.c,build/%.o,$(LIB_SRCS))

TEST_SRCS := tests/leak_demo.c tests/test_dict.c tests/asan_demo.c tests/chain_len.c tests/outcap_demo.c tests/test_cmd.c tests/test_resp.c tests/test_conn.c
TEST_OBJS := $(patsubst tests/%.c,build/tests/%.o,$(TEST_SRCS))
TEST_BINS := $(patsubst tests/%.c,build/tests/%,$(TEST_SRCS))

DEPS = $(APP_OBJ:.o=.d) $(LIB_OBJS:.o=.d) $(TEST_OBJS:.o=.d)
TARGET = build/redis-lite

.PHONY: all test asan accept clean

all: $(TARGET)

$(TARGET): $(APP_OBJ) $(LIB_OBJS) | build
	$(CC) $(CFLAGS) $(SANITIZE) -o $@ $^ $(LDFLAGS) $(SANITIZE)

build/tests/%: build/tests/%.o $(LIB_OBJS) | build/tests
	$(CC) $(CFLAGS) $(SANITIZE) -o $@ $^ $(LDFLAGS) $(SANITIZE)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(SANITIZE) -c $< -o $@

build/tests/%.o: tests/%.c | build/tests
	$(CC) $(CFLAGS) $(SANITIZE) -c $< -o $@

build build/tests:
	mkdir -p $@

test: $(TEST_BINS)
	@for bin in $(TEST_BINS); do \
		./"$$bin" || exit 1; \
	done

asan:
	$(MAKE) clean
	$(MAKE) SANITIZE="-fsanitize=address,undefined" all $(TEST_BINS)
	@for bin in $(TEST_BINS); do \
		./"$$bin" || exit 1; \
	done

accept: build/redis-lite
	bash tests/accept.sh

clean:
	rm -rf build

-include $(DEPS)
