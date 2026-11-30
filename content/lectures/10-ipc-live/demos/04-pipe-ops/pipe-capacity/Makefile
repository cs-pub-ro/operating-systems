CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: pipe-capacity

pipe-capacity: pipe-capacity.o

pipe-capacity.o: pipe-capacity.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f pipe-capacity.o pipe-capacity
