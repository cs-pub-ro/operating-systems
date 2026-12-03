CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all clean

all: my_tr

my_tr: my_tr.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) my_tr
