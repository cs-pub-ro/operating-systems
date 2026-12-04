# Demo 01: One Hex Dump, Three Ways

**Directory**: `demo-01-xxd/`

`xxd` prints a file as a hex dump: sixteen bytes per line, with their offset at the start of the line and the same bytes shown as characters at the end.
The three programs in this directory write the hex dump of one file to another file.
They differ only in how they read and write the bytes: `xxd_stdio.c` uses `fopen()`, `fread()` and `fwrite()`, `xxd_syscall.c` uses `open()`, `read()` and `write()`, and `xxd_mmap.c` maps both files in memory and uses `memcpy()`.
The code that turns sixteen bytes into a line of text is the same for all three and is already written: `format_line()`, in `hexline.c`.

With the teaching assistant, you will fill in the TODOs of the three programs, one program at a time, and check each one against the real tool:

```console
make
./xxd_stdio hexline.h out.dump
xxd hexline.h | cmp - out.dump
```

Then you will run all three on a large file under `strace -c` and under `time`.
The question to think about afterwards: the three programs read the same bytes and write the same dump, so why does one of them make a million system calls to move the bytes, one a few thousand, and one none?
