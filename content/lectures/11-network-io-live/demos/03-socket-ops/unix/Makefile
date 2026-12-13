CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: server client

server: server.o

server.o: server.c ../../utils/utils.h

client: client.o

client.o: client.c ../../utils/utils.h

clean:
	-rm -f *~ socket_channel
	-rm -f server.o client.o server client
