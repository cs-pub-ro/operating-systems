CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all clean

all: my_tail

my_tail: my_tail.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) my_tail
