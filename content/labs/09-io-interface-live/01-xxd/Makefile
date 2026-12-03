CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all clean

all: my_xxd

my_xxd: my_xxd.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) my_xxd
