# Demo 01: One Hex Dump, Three Ways

**Directory**: `demo-01-xxd/`

`xxd` prints a file as a hex dump: sixteen bytes on a line, with their offset in front and the same bytes as characters after.
The three programs here write that dump of one file into another file, and differ only in how the bytes get in and out: `xxd_stdio.c` uses `fopen()`, `fread()` and `fwrite()`, `xxd_syscall.c` uses `open()`, `read()` and `write()`, and `xxd_mmap.c` maps both files in memory and uses `memcpy()`.
Turning sixteen bytes into a line of text is the same for all three, and is written: `format_line()`, in `hexline.c`.

Together with the teaching assistant you will fill in the TODOs of the three programs, one program at a time, and check each against the real tool:

```console
make
./xxd_stdio hexline.h out.dump
xxd hexline.h | cmp - out.dump
```

Then you will run all three on a large file under `strace -c`, and under `time`.
The question to leave with: the three programs read the same bytes and write the same dump, so why does one of them ask the kernel a million times, one a few thousand times, and one not at all?
