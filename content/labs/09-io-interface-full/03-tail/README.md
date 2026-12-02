# Exercise 03: The Last Lines of a File

**Tools:** GCC, Make, tail, cmp, strace

**Directory**: `03-tail/`

## Goal

Reference implementation of `tail -n`: find where the last lines start by reading the file backwards from its end, a block at a time, and print from there.
The program reads a few kilobytes of a file of any size, and that is the point of it.

## Background

With system calls, an open file is a file descriptor, and its file pointer is set with `lseek()`:

```C
off_t lseek(int fd, off_t offset, int whence);
```

It returns the new position, counted from the start, so `lseek(fd, 0, SEEK_END)` is both "go to the end" and "how large is the file".

`read()` only goes forward.
Reading backwards is done a block at a time: the block that ends at `pos` starts at `pos - len`, so the program moves the pointer there, reads `len` bytes forward, and looks through them from the last byte to the first.

```text
 0                                                   size
 |--------------------------|--------|--------|--------|
                                 3        2        1       the order the blocks are read in
```

The last `lines` lines start one byte after a newline: the `lines`-th newline counted from the end, not counting a newline that is the very last byte of the file.
If the file has fewer newlines than that, the lines start at offset 0.

Files:

* `tail.c` - the solution.
* `test.sh` - the program against `tail -n`, for seven files and seven counts, and the number of reads on a large file.

## Build & Run

```console
make
seq 1 100 > numbers.txt
./tail 3 numbers.txt
```

```text
98
99
100
```

## Results and Explanations

### TODO 2 — `find_start()`

```C
static off_t find_start(int fd, long lines)
{
	char block[BLOCK_SIZE];
	long newlines = 0;
	off_t size, pos;
	ssize_t len, i;

	size = lseek(fd, 0, SEEK_END);
	if (size < 0) {
		perror("lseek");
		return -1;
	}

	if (lines == 0)
		return size;

	pos = size;
	while (pos > 0) {
		len = pos < BLOCK_SIZE ? pos : BLOCK_SIZE;
		pos -= len;

		if (lseek(fd, pos, SEEK_SET) < 0) {
			perror("lseek");
			return -1;
		}
		if (read(fd, block, len) != len) {
			perror("read");
			return -1;
		}

		for (i = len - 1; i >= 0; i--) {
			if (block[i] != '\n')
				continue;
			if (pos + i == size - 1)
				continue;
			newlines++;
			if (newlines == lines)
				return pos + i + 1;
		}
	}

	return 0;
}
```

`pos` is where the part already examined starts; it begins at the end of the file and moves towards 0.
Each turn of the loop takes the `len` bytes before it, where `len` is a whole block except for the last turn, at the start of the file, which gets what is left.

Byte `i` of the block is byte `pos + i` of the file, and that sum is what the function works with:

* `pos + i == size - 1` is the last byte of the file.
  A newline there ends the last line; skipping it is what makes `tail 1` print the last line and not an empty one.
* `pos + i + 1` is the byte after a newline: where a line starts, and what is returned.

When the loop runs out of file, the file has fewer lines than were asked for, and all of it is wanted: 0.
With `lines` at 0 nothing is wanted, and the answer is the end of the file, without reading anything.

`read()` is compared with `len`, and anything else is treated as an error.
On a regular file a read that lies wholly inside the file returns all of it; a short one would mean the file shrank under the program.

### TODO 4 — from there to the end

```C
if (lseek(fd, start, SEEK_SET) < 0) {
	perror("lseek");
	goto fail_fd;
}

while ((n = read(fd, block, BLOCK_SIZE)) > 0) {
	if (write_all(STDOUT_FILENO, block, n) < 0) {
		perror("write");
		goto fail_fd;
	}
}
if (n < 0) {
	perror("read");
	goto fail_fd;
}
```

The `lseek()` is not optional.
`find_start()` left the file pointer wherever its last `read()` ended, which is at the end of the earliest block it looked at, somewhere after `start` or before it, and only by accident on it.
The file pointer is one number, shared by everything that uses the descriptor; a function that moves it has moved it for its caller.

`write_all()` calls `write()` until the whole block is out.
The standard output may be a pipe or a terminal, where `write()` is allowed to take a part of what it was given and return how much; `bonus-01-tr` is about that loop.

### What the kernel is asked

```console
seq 1 5000000 > big.txt
strace -e trace=openat,lseek,read,write ./tail 3 big.txt
```

```text
openat(AT_FDCWD, "big.txt", O_RDONLY)   = 3
lseek(3, 0, SEEK_END)                   = 38888896
lseek(3, 38884800, SEEK_SET)            = 38884800
read(3, "4999489\n4999490\n4999491\n4999492\n"..., 4096) = 4096
lseek(3, 38888872, SEEK_SET)            = 38888872
read(3, "4999998\n4999999\n5000000\n", 4096) = 24
write(1, "4999998\n4999999\n5000000\n", 24) = 24
read(3, "", 4096)                       = 0
```

Every line can be read against the source: the size; the start of the last block; that block; the start of the last three lines, 24 bytes before the end; those 24 bytes; their way out; and the read that returns 0, which is how the copy loop learns it is done.

One block was read to find the lines, out of 9,495.
The run takes a millisecond, and takes a millisecond for a file a thousand times larger.

### What cannot be read backwards

```console
seq 1 10 | ./tail 3 /dev/stdin
```

```text
lseek: Illegal seek
```

A pipe has no end to go to until it is closed, and no way back.
`tail` handles it the only way there is: it reads everything, forward, and keeps the last lines it has seen in memory, dropping the oldest as new ones arrive.
For a file it does what this program does, which is why `tail` on a log of gigabytes answers at once.

## References

* `man 2 lseek`, `man 2 read`, `man 2 write`
* `man 1 tail`
* Lecture 09, part 06: the file pointer belongs to the channel.
