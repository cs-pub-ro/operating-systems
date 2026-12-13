CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: df_pipe

df_pipe: df_pipe.c usage.c usage.h
	$(CC) $(CFLAGS) -o $@ df_pipe.c usage.c

test: all
	./test.sh

clean:
	$(RM) df_pipe
