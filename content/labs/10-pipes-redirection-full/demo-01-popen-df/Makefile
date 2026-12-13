CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: df_popen

df_popen: df_popen.c usage.c usage.h
	$(CC) $(CFLAGS) -o $@ df_popen.c usage.c

test: all
	./test.sh

clean:
	$(RM) df_popen
