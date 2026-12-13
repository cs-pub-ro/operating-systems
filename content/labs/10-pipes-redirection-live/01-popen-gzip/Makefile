CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: compress

compress: compress.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) compress
