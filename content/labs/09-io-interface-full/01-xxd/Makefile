CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all test clean

all: my_xxd

my_xxd: my_xxd.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) my_xxd
