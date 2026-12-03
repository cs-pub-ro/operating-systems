# Exercise 01: A Hex Dump

**Tools:** GCC, Make, xxd, strace

**Directory**: `01-xxd/`

## Goal

Write `my_xxd`, a hex dump that prints any file, text or binary, in the same format as `xxd`.
You will learn to read a file in blocks of a fixed size whatever `read()` returns, and you will have a tool for looking at the bytes of files for the rest of the course.

## Background

Most bytes in a file are not printable characters.
`xxd` shows every byte as two hex digits, 16 bytes per line:

```text
00000000: 4865 6c6c 6f2c 2077 6f72 6c64 210a       Hello, world!.
```

* The offset of the first byte of the line, in hex, with at least 8 digits, and a colon.
* The 16 bytes, in groups of two, with a space before each group.
* Two spaces, then the bytes as characters, with a `.` for every byte outside printable ASCII, `0x20` (space) to `0x7e` (`~`); the `0a` at the end is the newline.

The last line of a file is usually shorter.
Its missing bytes still take their columns, so that its characters start in the same column as on the other lines.

`my_xxd.c` opens the file, or uses standard input if no file is given, and contains the main loop: read 16 bytes, print a line, add the number of bytes read to the offset.
The exercise is to write the two functions the loop calls, `read_full()` and `print_line()`.

Files:

* `my_xxd.c` — the dump.
* `test.sh` — compares the output with that of `xxd`, byte for byte, on files of every size from 0 to 33 bytes, on all 256 byte values, on a binary file and a text file, and on standard input from a file and from a pipe that delivers the bytes in parts.

## Build & Run

```console
make
echo 'Hello, world!' | ./my_xxd
```

```text
00000000: 4865 6c6c 6f2c 2077 6f72 6c64 210a       Hello, world!.
```

```console
make test
```

## Results and Explanations

### TODO 1 — `read_full()`: reading the number of bytes requested

```C
static ssize_t read_full(int fd, void *buf, size_t count)
{
	char *p = buf;
	size_t total = 0;
	ssize_t n;

	while (total < count) {
		n = read(fd, p + total, count - total);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (n == 0)
			break;		/* the end of the input */
		total += n;
	}

	return total;
}
```

The function works like `write_all()` from demo 01, for reading: it calls `read()` again for the missing bytes, and stops at the end of the input instead of at an error.
It returns fewer than `count` bytes only at the end of the input, which gives the loop in `main()` the short last line, and it returns 0 when nothing is left, which ends the loop.

`read()` returns the bytes that are available, up to the count.
For a file on disk, all the bytes are available, in the page cache or one disk read away, and `read()` returns the full count until the end of the file.
A pipe holds only the bytes the writer has written so far, and `read()` returns as soon as there are any, without waiting for the full count:

```console
(printf abc; sleep 1; printf def) | ./my_xxd
```

```text
00000000: 6162 6364 6566                           abcdef
```

The same program with a single `read()` instead of `read_full()`:

```text
00000000: 6162 63                                  abc
00000003: 6465 66                                  def
```

It prints two short lines, one per `read()`, and the dump no longer matches the input: `xxd` prints a short line only at the end.
On a file, the single `read()` passes every test; the pipe test in `make test` is the one that fails.
A terminal behaves like the pipe: `read()` returns one line at a time, as the user types it.

### TODO 2 — `print_line()`: the format

```C
printf("%08llx:", offset);

for (i = 0; i < BYTES_PER_LINE; i++) {
	if (i % 2 == 0)
		putchar(' ');
	if (i < n)
		printf("%02x", buf[i]);
	else
		printf("  ");
}

printf("  ");
for (i = 0; i < n; i++)
	putchar(buf[i] >= 0x20 && buf[i] <= 0x7e ? buf[i] : '.');
putchar('\n');
```

The loop runs over all 16 columns, not over the `n` bytes of the line: a missing byte prints two spaces, and its group still gets its space, so the hex part is always 40 characters wide.
`%02x` prints a byte of 10 as `0a`, not `a`, and `%08llx` prints the offset with leading zeros, and with more digits when needed.
The buffer is `unsigned char`: a plain `char` is signed on x86, and `%02x` would print a byte of `0xe2` as `ffffffe2`.

The check for printable characters is written out instead of using `isprint()`, which gives the same result only in the `C` locale; `xxd` prints a `.` for every byte from `0x80` up, whatever the locale.

### Reading the bytes of a file

```console
./my_xxd Makefile | head -n 9 | tail -n 1
```

```text
00000080: 243c 0a0a 7465 7374 3a20 616c 6c0a 092e  $<..test: all...
```

`0a` is the newline at the end of every line, `0a0a` is an empty line, and `09` is the tab that a `Makefile` requires before every command.
A file with Windows line endings:

```console
printf 'one\r\ntwo\r\n' > crlf.txt
./my_xxd crlf.txt
```

```text
00000000: 6f6e 650d 0a74 776f 0d0a                 one..two..
```

Every line ends with `0d 0a`, a carriage return and a newline.
A shell script saved with these line endings fails with `$'\r': command not found`, and a hex dump shows the reason.

```console
./my_xxd my_xxd | head -n 1
printf "it\xe2\x80\x99s\n" | ./my_xxd
```

```text
00000000: 7f45 4c46 0201 0100 0000 0000 0000 0000  .ELF............
00000000: 6974 e280 9973 0a                        it...s.
```

Every ELF file starts with the same four bytes, `7f` and `ELF`, followed by its class (`02`, 64-bit) and its byte order (`01`, little-endian).
A UTF-8 text written only with English letters is also ASCII; the apostrophe `’` takes three bytes, `e2 80 99`, none of which is printable ASCII, so the dump shows three dots.

### The cost of reading 16 bytes at a time

```console
seq 1 1000000 > big.txt
strace -c ./my_xxd big.txt > /dev/null
```

`big.txt` is 6,888,896 bytes, and `my_xxd` makes 430,558 `read()` calls: 6,888,896 / 16 = 430,556 lines, one more read that returns 0, and one by the dynamic loader.
The number of reads depends only on the 16 bytes requested each time: on a file, each `read()` returns the bytes of a whole line.
The program makes 7,148 writes of 4,096 bytes: the lines go through the buffer of `stdout`, which is written 4 KiB at a time.

On a file ten times larger, `seq 1 10000000`, 79 MB:

| Program | Time | `user` | `sys` | `read()` |
| --- | --- | --- | --- | --- |
| `my_xxd` | 8.2 s | 6.7 s | 1.5 s | 4,930,560 |
| `xxd` | 1.24 s | 1.20 s | 0.04 s | 19,262 |

The `sys` time comes from the 4.9 million reads.
The `user` time comes from printing: about forty calls to `printf()` and `putchar()` per line, each of which locks the stream, and each `printf()` parses its format string.
`FURTHER.md` measures each of the two costs.

## References

* `man 1 xxd`
* `man 2 read`, the section on the return value
* `man 7 pipe`, the section on I/O on pipes and FIFOs
* `man 3 printf`, the `0` flag and the field width
* `man 5 elf`, `e_ident`
