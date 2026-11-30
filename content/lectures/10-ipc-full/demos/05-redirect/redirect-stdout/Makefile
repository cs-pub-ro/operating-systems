CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: redirect_stdout redirect_child_stdout

redirect_stdout: redirect_stdout.o

redirect_stdout.o: redirect_stdout.c ../../utils/utils.h

redirect_child_stdout: redirect_child_stdout.o

redirect_child_stdout.o: redirect_child_stdout.c ../../utils/utils.h

clean:
	-rm -f *~ out.txt
	-rm -f redirect_stdout.o redirect_child_stdout.o
	-rm -f redirect_stdout redirect_child_stdout
