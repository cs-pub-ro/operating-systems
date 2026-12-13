CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: server

server: server.o

server.o: server.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f server.o server
