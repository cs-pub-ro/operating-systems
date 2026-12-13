CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: largest

largest: largest.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) largest
