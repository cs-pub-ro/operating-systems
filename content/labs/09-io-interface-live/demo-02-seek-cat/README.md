# Demo 02: A `cat` That Starts in the Middle

**Directory**: `demo-02-seek-cat/`

`read()` and `write()` take a file descriptor, a buffer and a count, but no position.
They work at the offset of the open file, which the kernel keeps and advances by the number of bytes each call moves.
`lseek()` changes the offset directly.
`seek_cat.c` is the system-call `cat` of the previous demo with one change: it takes an offset as well as a file name, as in `./seek_cat big.txt 1000`, and prints the file from that byte to the end.

Together with the teaching assistant, you will complete the three TODOs in `seek_cat.c`: check that the offset is a number, find the size of the file with `lseek()`, and move to the offset before the copy loop.
You will then try an offset at the end of the file and one past it, a file given through a pipe (`cat big.txt | ./seek_cat /dev/stdin 10`), and `strace -e trace=lseek,read` on a normal run.
The questions to answer: the reads take no offset, so where does the kernel keep it, and does it belong to the file, to the descriptor, or to something between the two?
