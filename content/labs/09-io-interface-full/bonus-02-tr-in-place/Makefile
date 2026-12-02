CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: tr

tr: tr.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) tr
