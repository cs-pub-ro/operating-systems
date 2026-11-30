CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g
LDLIBS = -lpthread

.PHONY: all clean

all: ring-buffer

ring-buffer: ring-buffer.o

ring-buffer.o: ring-buffer.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f ring-buffer.o ring-buffer
