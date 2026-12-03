# Demo 02: A `cat` That Starts in the Middle

**Tools:** GCC, Make, strace

**Directory**: `demo-02-seek-cat/`

## Goal

Print a file from a given byte to its end, by moving the offset of the open file with `lseek()` before reading.
You will learn to use `lseek()` to find the size of a file, to move to any byte of it, and to get the current offset, and where the kernel keeps the offset and which descriptors share it.

## Background

`read(fd, buf, count)` specifies the file and the number of bytes, but no position.
For every open file, the kernel keeps an offset: the position of the next byte to be read or written, called the file pointer in lecture 09.
`open()` sets the offset to 0, and every `read()` and `write()` advances it by the number of bytes it moved.
A loop of `read()` calls therefore reads a file from start to end without the program giving any position.

`lseek()` changes the offset directly:

```C
off_t lseek(int fd, off_t offset, int whence);
```

`whence` says what `offset` is counted from: `SEEK_SET` the start of the file, `SEEK_CUR` the current offset, `SEEK_END` the end of the file.
`lseek()` returns the new offset, counted from the start of the file, or -1.
The demo uses it in three ways:

* `lseek(fd, 0, SEEK_END)` moves to the end and returns the size of the file.
* `lseek(fd, offset, SEEK_SET)` moves to a given byte.
* `lseek(fd, 0, SEEK_CUR)` does not move the offset, and returns its current value.

Files:

* `seek_cat.c` — `./seek_cat <file> <offset>`: checks the offset, finds the size, moves to the offset, copies to the end, and reports on standard error where the offset started and ended.
* `test.sh` — compares the output with `tail -c +N` for offsets from 0 to past the end, and checks the arguments the program must refuse.

## Build & Run

```console
make
printf 'Hello, world!\n' > hello.txt
./seek_cat hello.txt 7
```

```text
world!
printed 7 bytes; the offset went from 7 to 14
```

## Results and Explanations

### TODO 1 — checking that the offset is a number

```C
if (!isdigit((unsigned char)arg[0]))
	return -1;

errno = 0;
value = strtoll(arg, &end, 10);
if (end == arg || *end != '\0')
	return -1;
if (errno == ERANGE)
	return -1;
```

`strtoll()` accepts leading blanks and a sign, and stops at the first character that is not a digit; `end` points to where it stopped, and `errno` is `ERANGE` if the number does not fit.
`atoi()` would convert `abc` to 0 and `12abc` to 12, without reporting an error.

| Argument | Result |
| --- | --- |
| `7` | 7 |
| `-1`, `+5`, `' 5'` | refused: does not start with a digit |
| `abc`, `''` | refused: no digits |
| `12abc` | refused: characters after the digits |
| `99999999999999999999` | refused: `ERANGE` |

### TODO 2 — the size

```C
size = lseek(fd, 0, SEEK_END);
if (size < 0) {
	perror(argv[1]);
	goto fail;
}
```

The offset of the end of the file is the size of the file.
`fstat()` returns the same value for a file, but `lseek()` also fails when the input has no offset at all:

```console
cat hello.txt | ./seek_cat /dev/stdin 3
```

```text
/dev/stdin: Illegal seek
```

The error is `ESPIPE`: a pipe passes bytes once, in order, and has no position to move to.
A terminal returns the same error.
Some files under `/proc` return `EINVAL` instead (`./seek_cat /proc/self/status 10`): the kernel generates their contents when they are read, so they have no end to move to.

### TODO 3 — the seek, the copy, and the final offset

```C
if (lseek(fd, offset, SEEK_SET) < 0) {
	perror("lseek");
	goto fail;
}

for (;;) {
	n = read(fd, buffer, sizeof(buffer));
	if (n == 0)
		break;
	/* ... EINTR, errors, write_all(), as in demo 01 ... */
	printed += n;
}

end = lseek(fd, 0, SEEK_CUR);
```

The loop is the same as in demo 01.
It starts at byte 7 instead of byte 0 because the program moved the offset before the loop, and `read()` reads at the current offset.

```console
strace -e trace=lseek,read ./seek_cat hello.txt 7
```

```text
lseek(3, 0, SEEK_END)                   = 14
lseek(3, 7, SEEK_SET)                   = 7
read(3, "world!\n", 4096)               = 7
read(3, "", 4096)                       = 0
lseek(3, 0, SEEK_CUR)                   = 14
```

The two reads take no position.
At the end, the offset is 14, the size of the file: the first read advanced it by 7 bytes, and the program did not move it.

### At the end of the file, and past it

```console
./seek_cat hello.txt 14
./seek_cat hello.txt 1000
```

```text
offset 14 is not before the end of the file (14 bytes): nothing to print
printed 0 bytes; the offset went from 14 to 14
offset 1000 is not before the end of the file (14 bytes): nothing to print
printed 0 bytes; the offset went from 1000 to 1000
```

Both runs succeed.
`lseek()` past the end of the file is allowed, and the offset is then 1000; a `read()` at that offset returns 0, the end of the file.
The message on standard error comes from the program and is not an error; the exit status is 0.
A `write()` at offset 1000 would make the file 1,001 bytes long, with a hole between byte 14 and byte 1000: bytes that were never written, which read as zeros.
Lecture 09 showed a hole of 20 GiB that takes 4 KiB of disk.

The program refuses a negative offset.
`lseek()` itself refuses a position before the start of the file with `EINVAL`: `lseek(fd, -1, SEEK_SET)` fails, while `lseek(fd, -1, SEEK_END)` moves to the last byte.

### Where the offset is kept

The offset is not stored in the file or in the descriptor.
It is stored in the open file description, the structure that `open()` creates in the kernel and that the descriptor points to (lecture 09, part 05):

* Two `open()` calls of the same file create two open file descriptions, with two offsets.
* `dup()` and `fork()` create a second descriptor for the same open file description: there is one offset, and a read through either descriptor advances it for both.

The shell shows the second case, because a command inherits its standard input from the shell:

```console
seq 1 10 > ten.txt
{ read -r line; echo "the shell read: $line"; cat; } < ten.txt | head -n 4
```

```text
the shell read: 1
2
3
4
```

The shell opened `ten.txt` once, as descriptor 0, and read its first line with the builtin `read`.
`cat`, started next with the same descriptor 0, continued from line 2.
`strace -e trace=read,lseek bash -c '{ read -r line; } < ten.txt'` shows how the shell does this: it reads 21 bytes, then calls `lseek(0, -19, SEEK_CUR)` to move the offset back to the byte after the first newline, for the next program that reads the descriptor.
`seek_cat` opens its file itself, so it has its own open file description, and no other process sees its offset.

## References

* `man 2 lseek`
* `man 3 strtoll`
* `man 2 open`, the description of an open file description
* `man 2 dup`, `man 2 fork`, the sections on what is shared
