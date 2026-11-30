CC = gcc
CPPFLAGS = -I../../utils
CFLAGS = -Wall -Wextra -g

PROGRAMS = via_file via_shared_memory via_pipe

.PHONY: all run clean

all: $(PROGRAMS)

via_file: via_file.c three-ways.h ../../utils/utils.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $<

via_shared_memory: via_shared_memory.c three-ways.h ../../utils/utils.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $<

via_pipe: via_pipe.c three-ways.h ../../utils/utils.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $<

# All three, in order.
run: all
	@for p in $(PROGRAMS); do ./$$p; done

clean:
	-rm -f *~ *.o channel.dat
	-rm -f $(PROGRAMS)
