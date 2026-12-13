CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: nohup

nohup: nohup.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) nohup
