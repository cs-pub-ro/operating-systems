CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: server client

server: server.o

server.o: server.c fifo.h ../../utils/utils.h

client: client.o

client.o: client.c fifo.h ../../utils/utils.h

clean:
	-rm -f *~ to_server.fifo from_server.fifo
	-rm -f server.o client.o server client
