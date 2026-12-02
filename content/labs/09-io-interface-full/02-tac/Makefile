CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: tac

tac: tac.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) tac
