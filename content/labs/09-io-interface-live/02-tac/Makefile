CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: tac

tac: tac.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) tac
