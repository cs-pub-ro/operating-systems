CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all test clean

all: my_tr

my_tr: my_tr.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) my_tr
