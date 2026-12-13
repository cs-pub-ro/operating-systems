CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: redirect noisy

redirect: redirect.c
	$(CC) $(CFLAGS) -o $@ $<

noisy: noisy.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) redirect noisy
