CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: copy

copy: copy.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) copy
