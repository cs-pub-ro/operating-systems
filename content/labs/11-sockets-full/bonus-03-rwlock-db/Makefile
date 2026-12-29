CC       := gcc
CPPFLAGS := -D_POSIX_C_SOURCE=200809L
CFLAGS   := -std=c11 -Wall -Wextra -g

.PHONY: all test clean

all: db_server db_bench

db_server: db_server.c db.c db.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -o $@ db_server.c db.c

db_bench: db_bench.c db.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread -o $@ db_bench.c

test: all
	./test.sh

clean:
	$(RM) db_server db_bench
