CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all clean

all: noecho

noecho: noecho.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) noecho
