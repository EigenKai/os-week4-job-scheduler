CC      := gcc
CFLAGS  := -Wall -Wextra -O2 -pthread -Isrc
LDFLAGS := -pthread

TARGET  := scheduler
SRCS    := src/main.c src/csv_parser.c src/worker_pool.c src/scheduler.c src/metrics.c
OBJS    := $(SRCS:.c=.o)

TEST_BIN  := tests/test_scheduler
TEST_SRCS := tests/test_scheduler.c src/scheduler.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

src/%.o: src/%.c src/common.h
	$(CC) $(CFLAGS) -c -o $@ $<

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRCS) src/common.h
	$(CC) $(CFLAGS) -o $@ $(TEST_SRCS) $(LDFLAGS)

clean:
	rm -f $(TARGET) scheduler_tsan $(TEST_BIN) $(OBJS) tests/*.o *.o
