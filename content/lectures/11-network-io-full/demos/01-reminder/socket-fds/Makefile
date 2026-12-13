CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: socket-fds

socket-fds: socket-fds.o

socket-fds.o: socket-fds.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f socket-fds.o socket-fds
