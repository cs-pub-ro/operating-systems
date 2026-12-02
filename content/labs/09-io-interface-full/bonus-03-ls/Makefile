CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: ls

ls: ls.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) ls
