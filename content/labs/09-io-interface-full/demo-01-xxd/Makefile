CC     := gcc
CFLAGS := -Wall -Wextra -g

PROGRAMS := xxd_stdio xxd_syscall xxd_mmap

.PHONY: all test clean

all: $(PROGRAMS)

$(PROGRAMS): %: %.c hexline.c hexline.h
	$(CC) $(CFLAGS) -o $@ $< hexline.c

test: all
	./test.sh

clean:
	$(RM) $(PROGRAMS)
