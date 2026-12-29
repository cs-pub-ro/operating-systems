CC       := gcc
CPPFLAGS := -D_POSIX_C_SOURCE=200809L
CFLAGS   := -std=c11 -Wall -Wextra -g

.PHONY: all test clean

all: time_server

time_server: time_server.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) time_server
