CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: xxd_range

xxd_range: xxd_range.c hexline.c hexline.h
	$(CC) $(CFLAGS) -o $@ $< hexline.c

test: all
	./test.sh

clean:
	$(RM) xxd_range
