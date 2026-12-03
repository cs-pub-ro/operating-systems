CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all test clean

all: noecho

noecho: noecho.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) noecho
