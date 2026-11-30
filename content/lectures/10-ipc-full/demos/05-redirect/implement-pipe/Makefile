CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

.PHONY: all clean

all: manager reader writer

manager: manager.o

manager.o: manager.c ../../utils/utils.h

reader: reader.o

reader.o: reader.c ../../utils/utils.h

writer: writer.o

writer.o: writer.c ../../utils/utils.h

clean:
	-rm -f *~
	-rm -f manager.o reader.o writer.o
	-rm -f manager reader writer
