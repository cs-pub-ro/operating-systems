# Bonus 01: Replace a Character

**Tools:** GCC, Make, tr, cmp

**Directory**: `bonus-01-tr/`

## Goal

Reference implementation of the character replacement: a copy loop with `open()`, `read()`, `write()` and `close()`, a change to each block on its way through, and a `write()` that is not trusted to write everything.

## Background

The program is `./tr <from> <to> <input> <output>`: `tr <from> <to>` with its two files named as arguments.

It is the copy of the first exercise one level down.
There is no `FILE` and no buffer in between: each `read()` and each `write()` in the source is a system call, so the block is 4,096 bytes and not one.

`write()` returns the number of bytes it wrote, and that number may be smaller than the one it was given.
On a regular file it is practically always all or nothing.
On a pipe, a socket or a terminal, or when a signal arrives in the middle, a part is taken and the rest is left with the caller.
The C library's `fwrite()` hides this by calling `write()` again; a program that uses `write()` directly does the same itself.

Files:

* `tr.c` - the solution.
* `test.sh` - the program against `tr`, on text and on random bytes.

## Build & Run

```console
make
printf 'banana bandana\n' > input.txt
./tr a o input.txt output.txt
cat output.txt
```

```text
bonono bondono
```

## Results and Explanations

### TODO 1 — the two files

```C
in = open(argv[3], O_RDONLY);
out = open(argv[4], O_WRONLY | O_CREAT | O_TRUNC, 0644);
```

Each checked, the second failure closing the first descriptor.
The flags of the output are `fopen()`'s `"w"` taken apart: write only, create if missing, empty if present.

`0644` is what the program asks for when the file is created: read and write for the owner, read for everybody else.
What the file gets is that with the bits of the process's `umask` removed.
Asked for `0666` under a `umask` of `0002`, the file comes out `-rw-rw-r--`: the mask took the write permission of the others away.
The program proposes, and the user's mask has the last word.

### TODO 2 — the loop

```C
while ((n = read(in, block, BLOCK_SIZE)) > 0) {
	translate(block, n, from, to);
	if (write_all(out, block, n) < 0) {
		perror("write");
		goto fail_out;
	}
}
if (n < 0) {
	perror("read");
	goto fail_out;
}
```

`translate()` changes the `n` bytes that were read, in the block, and the same `n` bytes go out.
The block is not a string: it is compared byte by byte up to `n`, and a zero byte in it is a byte like any other.

`n` is an `ssize_t`, signed, because -1 is one of the answers.
Declared `size_t`, the -1 becomes the largest number there is, the loop goes on, and `translate()` walks off the end of the block.

### TODO 3 — `write_all()`

```C
static int write_all(int fd, const char *buf, size_t len)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		n = write(fd, buf + done, len - done);
		if (n < 0)
			return -1;
		done += n;
	}

	return 0;
}
```

Each call is given what is left, starting where the previous one stopped.
On the files of this exercise the loop runs once; it is written for the day the output is something else.

### The same file twice

```console
cp input.txt copy.txt
./tr a o copy.txt copy.txt
stat -c '%s bytes' copy.txt
```

```text
0 bytes
```

The file is empty, and the program reported nothing.
In order: `open()` for reading succeeded; `open()` with `O_TRUNC`, on the same file, emptied it; the first `read()` found a file of no bytes and returned 0; the loop never ran.
Every call did what it was asked.

The damage is done by the second `open()`, before any data is read, so no change to the loop can prevent it.
The next task does: it finds out that the two names are one file before it opens anything for writing.

## References

* `man 2 open`, `man 2 read`, `man 2 write`
* `man 2 umask`
* `man 1 tr`
