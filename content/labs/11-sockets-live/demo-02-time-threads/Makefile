CC       := gcc
CPPFLAGS := -D_POSIX_C_SOURCE=200809L
CFLAGS   := -std=c11 -Wall -Wextra -g

.PHONY: all clean

all: time_threads

time_threads: time_threads.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -o $@ $<

clean:
	$(RM) time_threads
