# Demo 01: One Hex Dump, Three Ways

**Tools:** GCC, Make, xxd, cmp, strace, time

**Directory**: `demo-01-xxd/`

## Goal

Reference version of the three hex dump programs: the same dump of the same file, written through the C library, through system calls, and through memory.
The point is what the three have in common, which is everything a user can see, and what they do not, which is how often they ask the kernel for something.

## Background

`xxd` shows a file sixteen bytes to a line: the offset of the first byte, the bytes in hex, two by two, and the same bytes as characters, with a dot for whatever does not print.

```text
00000000: 4865 6c6c 6f2c 2077 6f72 6c64 210a 6162  Hello, world!.ab
00000010: 63                                       c
```

A full line is 68 characters, newline included; a last line that is not full is padded with spaces in the hex part and is shorter by the characters that are missing.
`format_line()` in `hexline.c` builds one line in memory from up to sixteen bytes, and `dump_size()` says how long the whole dump of a file of a given size is.
Neither does any input or output, and both are the same for the three programs.

What is left is the I/O, and there are three interfaces to do it with.

| | Open | Get bytes | Put bytes | Close |
| --- | --- | --- | --- | --- |
| C library | `fopen()` | `fread()` | `fwrite()` | `fclose()` |
| System calls | `open()` | `read()` | `write()` | `close()` |
| Memory mapping | `open()`, `mmap()` | read memory | write memory | `munmap()`, `close()` |

The first is built on the second: a `FILE` is a file descriptor and a buffer.
The third is the second with the loop taken out: the kernel is asked once to make the file appear in the address space, and from then on a byte of the file is a byte of memory.

Files:

* `xxd_stdio.c`, `xxd_syscall.c`, `xxd_mmap.c` - the three programs.
* `hexline.c`, `hexline.h` - `format_line()` and `dump_size()`; not changed.
* `test.sh` - each program against `xxd`, for nine sizes.

## Build & Run

```console
make
./xxd_stdio hexline.h out.dump
head -n 3 out.dump
xxd hexline.h | cmp - out.dump
```

```text
00000000: 2f2a 2053 5044 582d 4c69 6365 6e73 652d  /* SPDX-License-
00000010: 4964 656e 7469 6669 6572 3a20 4253 442d  Identifier: BSD-
00000020: 332d 436c 6175 7365 202a 2f0a 0a23 6966  3-Clause */..#if
```

`cmp` prints nothing when the two are the same.
`./xxd_syscall` and `./xxd_mmap` take the same two arguments and write the same file.
`make test` runs the three against `xxd` on files of 0 to 100,000 bytes.

## Results and Explanations

### The C library

```C
in = fopen(argv[1], "rb");
out = fopen(argv[2], "wb");

while ((n = fread(data, 1, BYTES_PER_LINE, in)) > 0) {
	len = format_line(line, offset, data, n);
	if (fwrite(line, 1, len, out) != len) {
		perror("fwrite");
		goto fail_out;
	}
	offset += n;
}

if (ferror(in)) {
	perror("fread");
	goto fail_out;
}

if (fclose(out) == EOF) {
	perror("fclose");
	goto fail_in;
}
```

Four things in it come back in every exercise of the session.

* **`"w"` empties the file.**
  It creates the output if it is not there and truncates it to nothing if it is, at the `fopen()`, before a byte is written.
* **`fread()` counts items.**
  With an item size of 1 the return value is a number of bytes, and the last group of a file is short: the line is built from `n` bytes, not from sixteen.
* **The loop ends for two reasons.**
  `fread()` returns 0 at the end of the file and on an error; `ferror()` tells them apart.
* **`fclose()` writes.**
  `fwrite()` copies the line into a buffer inside the process and returns.
  The buffer goes to the kernel when it is full, and its last, partly filled content goes at `fclose()`, which is therefore a call that can fail and is checked.

### System calls

```C
in = open(argv[1], O_RDONLY);
out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);

while ((n = read(in, data, BYTES_PER_LINE)) > 0) {
	len = format_line(line, offset, data, n);
	if (write(out, line, len) != (ssize_t) len) {
		perror("write");
		goto fail_out;
	}
	offset += n;
}

if (n < 0) {
	perror("read");
	goto fail_out;
}
```

The loop has the same shape, and the handles are integers: 3 and 4, the lowest free entries of the file descriptor table.
`"w"` is spelled out as three flags, write only, create, truncate, and a file that is created needs permissions, the third argument.
`read()` separates what `fread()` merged: 0 is the end of the file, -1 is an error.
Nothing is kept in the process, so there is nothing to flush and `close()` is not checked.

Two simplifications are worth saying out loud.
A `write()` that takes fewer bytes than it was given is treated here as a failure; on a regular file it does not happen short of a full disk, and `bonus-01-tr` writes the loop that handles it.
And a `read()` of sixteen bytes from a regular file returns sixteen until the file ends, which is what keeps the lines aligned; from a pipe or a terminal it may return fewer at any time.

### Memory mapping

```C
in = open(argv[1], O_RDONLY);
out = open(argv[2], O_RDWR | O_CREAT | O_TRUNC, 0644);

fstat(in, &st);
in_size = st.st_size;
out_size = dump_size(in_size);

ftruncate(out, out_size);

src = mmap(NULL, in_size, PROT_READ, MAP_PRIVATE, in, 0);
dst = mmap(NULL, out_size, PROT_READ | PROT_WRITE, MAP_SHARED, out, 0);

pos = 0;
for (offset = 0; offset < in_size; offset += n) {
	n = in_size - offset;
	if (n > BYTES_PER_LINE)
		n = BYTES_PER_LINE;

	len = format_line(line, offset, src + offset, n);
	memcpy(dst + pos, line, len);
	pos += len;
}
```

(The checks after each call are left out here; they are in the source.)

The loop has no I/O call in it.
`src + offset` is the address of byte `offset` of the input, and `memcpy()` to `dst + pos` is a write to the output.
Everything that is different from the other two programs is before the loop.

* **The size comes first.**
  A mapping has a length, so the program asks for the size of the input with `fstat()`; the other two never needed to know it.
* **The output gets its size before its first byte.**
  `write()` makes a file longer; a store to memory cannot.
  The file is given its final size with `ftruncate()`, and that size has to be computed, which is what `dump_size()` is for.
  Touching a page of the mapping that lies beyond the end of the file kills the program with `SIGBUS`.
* **`MAP_SHARED`, and `O_RDWR`.**
  A private mapping keeps its changes to itself; a shared one carries them to the file.
  A shared mapping that is written needs a descriptor opened for reading as well as writing: with `O_WRONLY`, `mmap()` fails with *Permission denied*.
* **An empty file cannot be mapped.**
  `mmap()` refuses a length of 0, so the program checks for it and leaves the empty output as it is.

### What it costs

A file of 16 MiB of random bytes, whose dump is 68 MiB, on a desktop with an NVMe disk:

```console
head -c 16M /dev/urandom > big.bin
strace -c ./xxd_stdio big.bin out.dump
time ./xxd_stdio big.bin out.dump
```

| Program | `read` calls | `write` calls | Time |
| --- | --- | --- | --- |
| `xxd_stdio` | 4,098 | 17,408 | 0.13 s |
| `xxd_syscall` | 1,048,578 | 1,048,576 | 0.39 s |
| `xxd_mmap` | 1 | 0 | 0.13 s |

The times are without `strace`, which slows every system call down many times over.

All three programs ask for sixteen bytes at a time in their source.
`xxd_syscall` asks the kernel: a million lines, a million `read` calls and a million `write` calls.
`xxd_stdio` asks the C library, which asks the kernel for 4,096 bytes at a time and hands them out sixteen at a time from its buffer: 16 MiB / 4,096 is 4,096 reads, and the 68 MiB of output leave in 17,408 writes of 4,096 bytes.
The two extra reads are the one that returns 0 at the end of the file, and one the loader makes on the C library before `main()` starts; that one is the single `read` of `xxd_mmap`.

`xxd_mmap` makes no call in its loop, and is no faster than `xxd_stdio`.
The kernel still brings the file into memory, a page at a time, when the program first touches each page: page faults instead of system calls, 4,096 bytes for each.
What all three spend most of their time on, once the million system calls are out of the way, is turning bytes into text.

The lesson is not that one interface is the right one.
The C library is the default: it is portable, and it makes small reads and writes cheap.
System calls are for when the program needs to control exactly what reaches the kernel and when, and then it reads and writes in large blocks, not sixteen bytes at a time.
A mapping is for a file that is used as a data structure, at positions the program computes, when its size is known.

## References

* `man 3 fopen`, `man 3 fread`, `man 3 fclose`
* `man 2 open`, `man 2 read`, `man 2 write`
* `man 2 mmap`, `man 2 ftruncate`, `man 2 fstat`
* `man 1 xxd`, `man 1 strace`
* Lecture 09, parts 02 and 06: the I/O interface, and what each call does to a file.
