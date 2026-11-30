CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: seek

seek: seek.o

seek.o: seek.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f seek.o seek
