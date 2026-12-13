CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: tee

tee: tee.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) tee
