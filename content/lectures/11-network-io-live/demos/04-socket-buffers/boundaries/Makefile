CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: boundaries

boundaries: boundaries.o

boundaries.o: boundaries.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f boundaries.o boundaries
