# Exercise 01: Copy a File

**Tools:** GCC, Make, cmp, strace

**Directory**: `01-copy-file/`

## Goal

Reference implementation of the file copy with `fopen()`, `fread()`, `fwrite()` and `fclose()`.
The program is twenty lines of loop and checks; the exercise is getting every one of the checks right, and finding out how little the size of the program's buffer has to do with what reaches the kernel.

## Background

A `FILE` is the C library's view of an open file: a file descriptor, a buffer of a few kilobytes, and a position in that buffer.
`fread()` takes bytes out of the buffer and refills it from the kernel when it is empty; `fwrite()` puts bytes in and sends the buffer to the kernel when it is full.

Both functions count in items and return the number of whole items handled.
With items of one byte, `fread(buffer, 1, BUFFER_SIZE, src)` returns between 0 and `BUFFER_SIZE` bytes, and less than `BUFFER_SIZE` exactly twice in the life of a file: for its last block, and at its end.

The copy has to work for any file, and a file is bytes, not text.
A function that stops at a newline or at a NUL, or adds one, cannot be part of it.

Files:

* `copy.c` - the solution.
* `test.sh` - copies of seven sizes compared with `cmp`, and the four ways the program has to fail.

## Build & Run

```console
make
./copy copy.c copy-of-copy.c
cmp copy.c copy-of-copy.c
```

```text
copied 1579 bytes
```

`cmp` prints nothing: the files are the same.

## Results and Explanations

### TODO 1 and 2 — the two files

```C
src = fopen(argv[1], "rb");
if (src == NULL) {
	perror(argv[1]);
	goto fail;
}

dst = fopen(argv[2], "wb");
if (dst == NULL) {
	perror(argv[2]);
	goto fail_src;
}
```

`perror()` is given the name of the file, so the message says which of the two could not be opened and why: `missing.txt: No such file or directory`.
The second failure leaves through a label that closes the first file; the labels at the end of `main()` are the ones of session 03, with files in the place of buffers.

`"w"` creates the destination or empties it.
The `b` does nothing on Linux, and is the habit to have for a file that is not text: on systems that tell the two apart, a text stream may change line endings.

### TODO 3 — the loop

```C
while ((n = fread(buffer, 1, BUFFER_SIZE, src)) > 0) {
	if (fwrite(buffer, 1, n, dst) != n) {
		perror("fwrite");
		goto fail_dst;
	}
	total += n;
}
```

`n` bytes were read, `n` bytes are written.
Writing `BUFFER_SIZE` instead is the classic mistake: every file comes out padded to a multiple of 4,096, with the previous block's bytes at the end.

The size and the count are in this order on purpose.
With `fread(buffer, BUFFER_SIZE, 1, src)` the item is a whole buffer, the return value is 0 or 1, and the last block of the file, which is not a whole item, is read and not reported.

### TODO 4 — why the loop ended

```C
if (ferror(src)) {
	perror("fread");
	goto fail_dst;
}
```

A return of 0 means the end of the file or an error, and a copy that stops halfway and reports success is worse than one that fails.

The other well-known wrong loop is `while (!feof(src))`.
`feof()` does not look ahead: it is true only after a read has run into the end.
That loop therefore goes round once more than it should, with an `fread()` that returns 0, and on a read error it never ends at all, because the error is not the end of the file.

### TODO 5 — closing

```C
if (fclose(dst) == EOF) {
	perror("fclose");
	goto fail_src;
}
fclose(src);
```

`fwrite()` returning `n` means the bytes are in the buffer of `dst`.
The kernel gets them when the buffer fills, and for the last ones at `fclose()`.
`/dev/full` is a device on which every write fails, and it shows which call notices:

```console
./copy copy.c /dev/full
./copy big.bin /dev/full
```

```text
fclose: No space left on device
fwrite: No space left on device
```

`copy.c` is smaller than the buffer, so no `fwrite()` ever touched the kernel and the failure surfaced at `fclose()`.
A program that does not check `fclose()` says `copied 1579 bytes` here, and has copied none.
With the 16 MiB file the buffer fills during the loop, and `fwrite()` reports the failure.

### The same bytes, not the same file

```console
./copy /usr/bin/ls my-ls
cmp /usr/bin/ls my-ls
./my-ls
```

```text
copied 162840 bytes
bash: ./my-ls: Permission denied
```

`cmp` is satisfied, and the copy does not run.
The content of a file is its bytes; its permissions, owner and dates are kept somewhere else, in the inode, and `fopen()` created the destination with the default permissions, which do not include execution.
`FURTHER.md` copies them as well.

### The buffer of the program and the buffer of the library

A 16 MiB file, with three values of `BUFFER_SIZE`:

| `BUFFER_SIZE` | Calls to `fread()` | `read` system calls | `write` system calls | Time |
| --- | --- | --- | --- | --- |
| 1 | 16,777,217 | 4,098 | 4,097 | 0.154 s |
| 4,096 | 4,097 | 4,098 | 4,097 | 0.006 s |
| 1,048,576 | 17 | 18 | 32 | 0.005 s |

With a buffer of one byte the program calls `fread()` sixteen million times, and the kernel is entered as often as with a buffer of 4,096: the library reads 4,096 bytes at a time whatever the program asks for, and hands them out from its own buffer.
The sixteen million function calls still cost, 25 times the time, and are nothing next to what sixteen million system calls would cost.

With a buffer of a megabyte the library steps aside: a request larger than its buffer is passed to the kernel directly, into the program's buffer.

## References

* `man 3 fopen`, `man 3 fread`, `man 3 ferror`, `man 3 fclose`
* `man 4 full`
* `man 1 cmp`
