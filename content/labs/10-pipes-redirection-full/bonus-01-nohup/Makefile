CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: nohup

nohup: nohup.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) nohup
