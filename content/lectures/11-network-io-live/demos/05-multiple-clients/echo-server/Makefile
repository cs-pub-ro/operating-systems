CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g -pthread
LDFLAGS = -pthread

.PHONY: all clean

all: server clients

server: server.o

server.o: server.c ../../utils/utils.h

clients: clients.o

clients.o: clients.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f server.o clients.o server clients
