# Demo 02: A Hex Dump of a Part of a File

**Directory**: `demo-02-xxd-range/`

`xxd -s 4096 -l 64 file` dumps 64 bytes of a file, starting at offset 4096, and `xxd -s -32 file` dumps its last 32 bytes.
`xxd_range.c` should do the same: `./xxd_range <file> <offset> [length]`.
It starts as the first program from the previous demo, changed to write to the standard output.
For now it ignores the offset and the length and dumps the whole file.

With the teaching assistant, you will fill in the three TODOs: move the file pointer with `fseek()`, relative to the start or the end of the file; get its new position with `ftell()`; and stop the loop after `length` bytes.

```console
make
./xxd_range /usr/bin/ls 4096 64
xxd -s 4096 -l 64 /usr/bin/ls
```

Then you will run the program under `strace -e trace=lseek,read` on a large file, with an offset far into the file.
Check two things: how much of the file before the offset was read, and whether the offset and the sizes in the system calls are the ones the program asked for.
