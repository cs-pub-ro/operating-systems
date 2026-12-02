CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: ls

ls: ls.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) ls
