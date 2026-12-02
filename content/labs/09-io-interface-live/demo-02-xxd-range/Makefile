CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: xxd_range

xxd_range: xxd_range.c hexline.c hexline.h
	$(CC) $(CFLAGS) -o $@ $< hexline.c

clean:
	$(RM) xxd_range
