CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all test clean

all: db

db: db.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) db db.bin db.bin.tmp
