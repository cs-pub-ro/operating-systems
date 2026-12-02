CC     := gcc
CFLAGS := -Wall -Wextra -g

.PHONY: all clean

all: password

password: password.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(RM) password
