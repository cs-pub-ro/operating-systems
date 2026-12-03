CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all test clean

all: seek_cat

seek_cat: seek_cat.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) seek_cat
