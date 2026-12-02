CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: copy

copy: copy.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) copy
