CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: redirect noisy

redirect: redirect.c
	$(CC) $(CFLAGS) -o $@ $<

noisy: noisy.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) redirect noisy
