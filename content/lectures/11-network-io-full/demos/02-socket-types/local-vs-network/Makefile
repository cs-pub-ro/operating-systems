CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: ping-pong

ping-pong: ping-pong.o

ping-pong.o: ping-pong.c ../../utils/utils.h

clean:
	-rm -f *~ ping-pong.socket
	-rm -f ping-pong.o ping-pong
