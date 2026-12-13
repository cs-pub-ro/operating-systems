CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all test clean

all: lines_run lines_popen shout

lines_run: lines_run.c run_command.c run_command.h
	$(CC) $(CFLAGS) -o $@ lines_run.c run_command.c

lines_popen: lines_popen.c
	$(CC) $(CFLAGS) -o $@ $<

shout: shout.c run_command.c run_command.h
	$(CC) $(CFLAGS) -o $@ shout.c run_command.c

test: all
	./test.sh

clean:
	$(RM) lines_run lines_popen shout
