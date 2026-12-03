# Exercise 02: The Last Lines of a File

**Tools:** GCC, Make, strace

**Directory**: `02-tail/`

## Goal

Write `my_tail`, which prints the last lines of a file as `tail -n` does, by reading the file backwards from its end.
You will learn to use `lseek()` to read a file in any order, and what a program can do with an input that has no offset.

## Background

A simple `tail` reads the whole file and keeps the last lines it has seen: to print 10 lines of a log of several gigabytes, it reads several gigabytes.
A file on disk can be read in any order.
`lseek(fd, 0, SEEK_END)` returns the size of the file; the program can then read the last block, then the block before it, count the newlines from the end, and stop when it has found enough.
The cost then depends on the length of the lines printed, not on the size of the file.

Two details decide where the count stops:

* The newline at the end of the file ends the last line; it does not start a new one.
  `one\ntwo\n` has two lines, and the last one is `two\n`.
* A file can end without a newline, as in `one\ntwo`, and its last line is then `two`.

A pipe cannot be read backwards: `lseek()` fails with `ESPIPE`.
`tail_stream()`, which is given, reads such an input to its end, into a buffer that doubles in size when it is full, and counts the lines there.

Files:

* `my_tail.c` — `./my_tail [-n lines] [file]`.
* `test.sh` — compares the output with `tail -n` on eight files built to make a backward scan fail, for eleven values of N each, in three ways: as a file name, through a redirection and through a pipe.
  It also counts the reads that `strace` reports for the last 10 lines of a large file, and checks the arguments the program must refuse.

## Build & Run

```console
make
seq 1 1000000 > big.txt
./my_tail -n 3 big.txt
```

```text
999998
999999
1000000
```

## Results and Explanations

### TODO 1 — `find_start()`, reading backwards in blocks

```C
static off_t find_start(int fd, off_t size, long lines)
{
	char block[BLOCK_SIZE];
	off_t pos = size;
	long found = 0;
	size_t len;
	ssize_t i;

	if (lines == 0)
		return size;

	while (pos > 0) {
		len = pos < BLOCK_SIZE ? (size_t)pos : BLOCK_SIZE;
		pos -= len;

		if (lseek(fd, pos, SEEK_SET) < 0)
			return -1;
		if (read_full(fd, block, len) != (ssize_t)len)
			return -1;

		for (i = len - 1; i >= 0; i--) {
			if (block[i] != '\n')
				continue;
			if (pos + i == size - 1)
				continue;	/* the end of the last line */
			found++;
			if (found == lines)
				return pos + i + 1;
		}
	}

	return 0;
}
```

`pos` is the offset at which the last block read starts.
It decreases by one block at each step; the first block of the file, which is read last, holds the bytes that are left and is shorter than the others.
Inside a block, the scan goes from the end of the block to its start, and `pos + i` is the offset in the file of the current byte.
The N-th newline from the end, not counting the newline at the end of the file, ends the line before the last N lines, so the last N lines start one byte after it.
A file with N lines or fewer has no such newline, and the program prints it from offset 0.

Two lines of this function are the most common sources of errors:

* **The final newline.**
  If it is counted as a line, the program prints N - 1 lines: `printf '1\n2\n3\n' | ...` with `-n 2` prints only `3`, and with `-n 1` prints nothing.
  Not every file ends with a newline, so the check compares the offset with `size - 1` instead of skipping the first newline found.
* **`i` must be signed.**
  With `size_t i`, the condition `i >= 0` is always true, and the loop reads before the start of the block.

### TODO 2 — `tail_seekable()`, from the start offset to the end

```C
start = find_start(fd, size, lines);
if (start < 0)
	return -1;

if (lseek(fd, start, SEEK_SET) < 0)
	return -1;

/* ... the copy loop of demo 01 ... */
```

This is demo 02, with an offset computed by the program instead of given on the command line.

### The cost

```console
strace -e trace=openat,lseek,read ./my_tail big.txt
```

```text
openat(AT_FDCWD, "big.txt", O_RDONLY)   = 3
lseek(3, 0, SEEK_END)                   = 6888896
lseek(3, 6884800, SEEK_SET)             = 6884800
read(3, "999416\n999417\n999418\n999419\n9994"..., 4096) = 4096
lseek(3, 6888825, SEEK_SET)             = 6888825
read(3, "999991\n999992\n999993\n999994\n9999"..., 4096) = 71
read(3, "", 4096)                       = 0
```

The program reads one block from the end, which contains the ten lines, then the 71 bytes from the start of the first of those lines to the end of the file.
On a file ten times larger, `seq 1 10000000`, 79 MB, the program makes the same three reads at larger offsets, and takes no measurable time.
`-n 1000000` on that file reads 1,954 blocks backwards, 8 MB, and takes 0.02 s, about as long as GNU `tail`.

### Three kinds of standard input

| Command | `lseek(0, 0, SEEK_END)` | What `my_tail` does |
| --- | --- | --- |
| `./my_tail < big.txt` | 6888896 | reads backwards, three reads |
| `cat big.txt \| ./my_tail` | `ESPIPE` | reads everything, 108 reads, then counts |
| `./my_tail`, input typed at the terminal | `ESPIPE` | reads until Ctrl-D, then counts |

`< big.txt` is not a pipe: the shell opens the file and makes it descriptor 0 before it starts the program, so the program has the file itself, with its size and its offset.
`|` connects two programs with a pipe; the bytes are the same, but descriptor 0 is the read end of a pipe, which has neither a size nor an offset.
A terminal also returns `ESPIPE`: the characters typed so far are removed when they are read, and the ones that will be typed do not exist yet.

`tail_stream()` keeps the whole input in memory.
For the 79 MB file read through `cat`, it takes 0.13 s and 78 MB of memory; for `seq 1 100000000`, 889 MB, it takes 1.5 s and 868 MB.
GNU `tail` uses 1.8 MB for the same pipe, because it keeps only the data that can still be part of the last lines; `FURTHER.md` describes how.

### The test files

| File | What it checks |
| --- | --- |
| `empty` | `size - 1` is -1, and the loop must not run at all |
| `newlines`, `\n\n\n` | every line is empty; only the final newline is skipped |
| `no-final-newline` | the skip must not remove the end of a real line |
| `one-line`, `five` | fewer lines than requested: the file is printed from offset 0 |
| `long-lines` | lines longer than a block, and newlines found several blocks apart |
| `block-edges` | newlines at offsets 4095, 4096, 8191 and 8192: the last byte of a block, and the first byte of the next one |
| `numbers` | a file of many blocks, the common case |

Each file is checked for N in 0, 1, 2, 3, 4, 5, 6, 10, 99999, 100000 and 100001, in three ways, so that the fallback is tested on the same files.

## References

* `man 2 lseek`
* `man 1 tail`
* `man 7 pipe`
* `man 3 getopt`
