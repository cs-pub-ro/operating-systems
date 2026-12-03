# Demo 01: A Minimal `cat`, Three Ways

**Directory**: `demo-01-cat/`

`cat` reads files and writes their contents to standard output.
A C program can read a file in three ways, and this directory has one `cat` for each.
`cat_stdio.c` uses the C library's streams (`fopen()`, `fread()`, `fwrite()`), `cat_syscall.c` makes the system calls itself (`open()`, `read()`, `write()`), and `cat_mmap.c` maps the file into memory and writes it with one call, without any `read()`.

Together with the teaching assistant, you will complete the TODOs of the three files in order and compare each program with `cat` on a large file (`seq 1 10000000 > big.txt`).
You will then time the three programs with `time`, count their system calls with `strace -c`, rebuild with a larger buffer (`make -B BUF_SIZE=65536`), and count again.
The question to answer: the three programs print the same bytes with very different numbers of system calls; where does each of them keep its buffer, and what decides the size of that buffer?
