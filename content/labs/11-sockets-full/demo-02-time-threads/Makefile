CC       := gcc
CPPFLAGS := -D_POSIX_C_SOURCE=200809L
CFLAGS   := -std=c11 -Wall -Wextra -g

.PHONY: all test clean

all: time_threads

time_threads: time_threads.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -o $@ $<

test: all
	./test.sh

clean:
	$(RM) time_threads
