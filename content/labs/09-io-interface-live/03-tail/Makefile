CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: tail

tail: tail.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) tail
