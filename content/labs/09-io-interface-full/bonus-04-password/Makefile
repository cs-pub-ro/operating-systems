CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: password

password: password.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) password
