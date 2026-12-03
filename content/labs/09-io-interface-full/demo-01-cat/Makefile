CC       := gcc
CFLAGS   := -Wall -Wextra -std=c11 -g

# The buffer of cat_stdio and cat_syscall: `make -B BUF_SIZE=65536`.
BUF_SIZE ?= 64

.PHONY: all test clean

all: cat_stdio cat_syscall cat_mmap

cat_stdio: cat_stdio.c
	$(CC) $(CFLAGS) -DBUF_SIZE=$(BUF_SIZE) -o $@ $<

cat_syscall: cat_syscall.c
	$(CC) $(CFLAGS) -DBUF_SIZE=$(BUF_SIZE) -o $@ $<

cat_mmap: cat_mmap.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./test.sh

clean:
	$(RM) cat_stdio cat_syscall cat_mmap big.txt copy.txt
