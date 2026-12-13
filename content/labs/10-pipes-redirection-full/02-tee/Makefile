CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: tee

tee: tee.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) tee
