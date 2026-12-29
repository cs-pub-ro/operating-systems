CC       := gcc
CPPFLAGS := -D_POSIX_C_SOURCE=200809L
CFLAGS   := -std=c11 -Wall -Wextra -g

.PHONY: all test clean

all: echo_server pingpong

echo_server: echo_server.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $<

pingpong: pingpong.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) echo_server pingpong
