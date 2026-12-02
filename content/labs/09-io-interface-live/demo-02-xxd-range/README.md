# Demo 02: A Hex Dump of a Part of a File

**Directory**: `demo-02-xxd-range/`

`xxd -s 4096 -l 64 file` dumps 64 bytes of a file, starting 4096 bytes in, and `xxd -s -32 file` dumps its last 32 bytes.
`xxd_range.c` is to do the same: `./xxd_range <file> <offset> [length]`.
It is the first program of the previous demo, writing to the standard output, and for now it ignores the offset and the length and dumps everything.

Together with the teaching assistant you will fill in the three TODOs: move the file pointer with `fseek()`, from the start of the file or from its end, ask where it got to with `ftell()`, and stop the loop after `length` bytes.

```console
make
./xxd_range /usr/bin/ls 4096 64
xxd -s 4096 -l 64 /usr/bin/ls
```

Then you will run the program under `strace -e trace=lseek,read` on a large file, with an offset far into it.
Two things to look at: how much of the file before the offset was read, and whether the offset and the sizes in the system calls are the ones the program asked for.
