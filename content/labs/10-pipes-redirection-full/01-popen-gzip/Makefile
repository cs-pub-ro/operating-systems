CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: compress

compress: compress.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) compress
