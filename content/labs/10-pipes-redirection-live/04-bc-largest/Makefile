CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: largest

largest: largest.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) largest
