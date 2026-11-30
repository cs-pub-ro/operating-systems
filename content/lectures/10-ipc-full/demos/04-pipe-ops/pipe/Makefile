CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: client_server

client_server: client_server.o

client_server.o: client_server.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f client_server.o client_server
