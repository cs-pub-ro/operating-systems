CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: tr

tr: tr.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) tr
