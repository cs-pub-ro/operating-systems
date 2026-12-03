CC     := gcc
CFLAGS := -Wall -Wextra -std=c11 -g

.PHONY: all clean

all: db

db: db.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) db db.bin db.bin.tmp
