CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: pipe-ends

pipe-ends: pipe-ends.o

pipe-ends.o: pipe-ends.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f pipe-ends.o pipe-ends
