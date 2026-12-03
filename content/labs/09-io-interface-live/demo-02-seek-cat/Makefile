CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all clean

all: seek_cat

seek_cat: seek_cat.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) seek_cat
