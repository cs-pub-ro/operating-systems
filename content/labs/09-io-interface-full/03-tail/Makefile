CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: tail

tail: tail.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) tail
