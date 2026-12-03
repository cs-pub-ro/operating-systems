# Demo 01: A Minimal `cat`, Three Ways

**Tools:** GCC, Make, strace, time

**Directory**: `demo-01-cat/`

## Goal

Write `cat` three times: with the C library's buffered streams, with system calls, and with a memory mapping.
You will learn to use both sets of file calls, where each keeps its buffer and what decides the buffer's size, and how to read an `strace -c` summary to see which calls a program makes to the kernel.

## Background

A C program on Linux can read and write a file through two sets of calls, the second built on the first.

* **System calls**: `open()` returns a file descriptor, a small integer that is an index in the process's file descriptor table in the kernel.
  `read()` and `write()` move bytes between a buffer of the program and the file, and `close()` releases the descriptor.
  Each call enters the kernel.
* **Streams**: `fopen()` returns a `FILE *`, a structure of the C library that holds a descriptor and a buffer.
  `fread()` and `fwrite()` copy bytes between the program's buffer and the stream's buffer, and call `read()` or `write()` only when the stream's buffer is empty or full.

`mmap()` is a third way, without any reading.
It maps the file into the address space of the process: the bytes of the file appear at an address, and reading memory at that address reads the file.
The kernel keeps the contents of the file in memory, in the page cache, and maps those pages into the process when they are first accessed.

The three programs make different numbers of calls into the kernel to move the same bytes, and `strace -c` counts those calls.

Files:

* `cat_stdio.c` — `fopen()`, `fread()`, `fwrite()`, `fclose()`.
* `cat_syscall.c` — `open()`, `read()`, `write_all()` around `write()`, `close()`.
* `cat_mmap.c` — `open()`, `fstat()` for the size, `mmap()`, one `write_all()`, `munmap()`, `close()`.
* `Makefile` — builds the three programs; `BUF_SIZE` is the buffer size of the first two, 64 bytes unless you run `make -B BUF_SIZE=65536`.
* `test.sh` — compares each program with `cat` on an empty file, a text file, a binary file and a large file, through a pipe, and with a missing file.

## Build & Run

```console
make
seq 1 10000000 > big.txt
./cat_syscall big.txt > copy.txt
cmp big.txt copy.txt
```

`big.txt` is 78,888,897 bytes.
`cmp` prints nothing, which means that the copy is identical to the file.

## Results and Explanations

### The stream version

```C
f = fopen(path, "rb");
if (f == NULL) {
	perror(path);
	return -1;
}

while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0) {
	if (fwrite(buffer, 1, n, stdout) != n) {
		perror("fwrite");
		ret = -1;
		break;
	}
}
if (ferror(f)) {
	perror(path);
	ret = -1;
}

fclose(f);
```

`fread()` returns fewer bytes than requested both at the end of the file and on an error; `ferror()` tells the two cases apart.
`fwrite()` returns fewer bytes than it was given when the disk is full.
`main()` ends with `fflush(stdout)`: the last bytes are still in the buffer of `stdout` when the loop ends, and an error in writing them is reported only by that call.

### The system-call version

```C
static int write_all(int fd, const void *buf, size_t count)
{
	const char *p = buf;
	ssize_t n;

	while (count > 0) {
		n = write(fd, p, count);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		p += n;
		count -= n;
	}

	return 0;
}
```

`write()` returns the number of bytes it wrote, which can be fewer than it was given: a signal can interrupt it after it wrote part of the buffer, a disk can become full, a non-blocking pipe can be full.
`write_all()` calls `write()` again for the rest.
A call interrupted before it wrote anything fails with `EINTR`, and `write_all()` repeats it.

```C
fd = open(path, O_RDONLY);
if (fd < 0) {
	perror(path);
	return -1;
}

for (;;) {
	n = read(fd, buffer, sizeof(buffer));
	if (n == 0)
		break;		/* the end of the file */
	if (n < 0) {
		if (errno == EINTR)
			continue;
		perror(path);
		ret = -1;
		break;
	}
	if (write_all(STDOUT_FILENO, buffer, n) < 0) {
		perror("write");
		ret = -1;
		break;
	}
}

close(fd);
```

`read()` returns 0 at the end of the file, and only there; a positive number is the count of bytes now in the buffer, and the program writes only those bytes.
The loop does not use the size of the file, so it also works on a pipe.

### The mapped version

```C
if (fstat(fd, &st) < 0) {
	perror(path);
	ret = -1;
	goto out_close;
}
if (!S_ISREG(st.st_mode)) {
	fprintf(stderr, "%s: not a regular file\n", path);
	ret = -1;
	goto out_close;
}
size = st.st_size;
if (size == 0)
	goto out_close;

map = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
if (map == MAP_FAILED) {
	perror(path);
	ret = -1;
	goto out_close;
}

if (write_all(STDOUT_FILENO, map, size) < 0) {
	perror("write");
	ret = -1;
}

munmap(map, size);
out_close:
close(fd);
```

A mapping has a length, so the program first gets the size of the file with `fstat()`.
`mmap()` refuses a length of 0 with `EINVAL`, so the program checks for an empty file.
On failure, `mmap()` returns `MAP_FAILED`, which is `(void *) -1`, not `NULL`.
The program passes the mapping to `write()` as a buffer that holds the whole file, so one call is enough for any size.

Only a regular file can be mapped.
A pipe has no size (`fstat()` reports 0) and cannot be mapped: without the `S_ISREG()` check, `echo hi | ./cat_mmap /dev/stdin` would print nothing and report success.

### Counting the calls

```console
strace -c ./cat_syscall big.txt > copy.txt
strace -c ./cat_stdio big.txt > copy.txt
strace -c ./cat_mmap big.txt > copy.txt
```

With the default 64-byte buffer:

| Program | `read()` | `write()` | Time |
| --- | --- | --- | --- |
| `cat_syscall` | 1,232,642 | 1,232,640 | 1.86 s |
| `cat_stdio` | 19,262 | 19,260 | 0.16 s |
| `cat_mmap` | 1 | 1 | 0.06 to 0.11 s |

The `read()` counts include one or two reads made by the dynamic loader when it loads the C library.

`cat_syscall` makes the calls the program asks for: 78,888,897 / 64 = 1,232,639 reads, plus the read that returns 0, and the same number of writes.
Almost all of its time goes into entering and leaving the kernel, 64 bytes at a time.

`cat_stdio` asks for the same 64 bytes and makes 64 times fewer calls.
The stream has its own buffer of 4 KiB (the `st_blksize` that `fstat()` reports for the file); `fread()` fills it with one `read()` of 4096 bytes, then copies 64 bytes from it at each call.
`stdout`, which writes to a file, is buffered the same way.
78,888,897 / 4096 is 19,260 and a fraction.

`cat_mmap` makes one `write()` of 78,888,897 bytes from the mapping, and its one `read()` is the dynamic loader's.
The file is still read, through page faults: as `write()` copies from the mapping, the kernel maps the pages of the file from the page cache.

```console
/usr/bin/time -f '%e s, %R minor faults, %M KiB' ./cat_mmap big.txt > copy.txt
```

```text
0.06 s, 1271 minor faults, 77968 KiB
```

A minor fault maps a page that is already in memory, in the page cache, so nothing is read from the disk.
The kernel maps 16 pages around each fault, so the 19,260 pages of the file took about 1,200 faults.
The other 68 faults come from the start of the program, the same number that `cat_syscall` has in total.
While the file is mapped, all of it counts towards the memory of the process: 78 MB.

### A larger buffer

```console
make -B BUF_SIZE=65536
```

| Program | `read()` | `write()` | Time |
| --- | --- | --- | --- |
| `cat_syscall` | 1,206 | 1,204 | 0.08 s |
| `cat_stdio` | 1,207 | 2,408 | 0.09 s |
| `cat` (GNU) | 1 | 0 | 0.05 s |

With a 64 KiB buffer, the system-call version is as fast as the others.
The stream's buffer helps only a program whose own buffer is small, which is common for programs that read and write one character or one line at a time.
`cat_stdio` now makes two writes for each `fwrite()`: one of 4,096 bytes, then one of 61,440.
`fwrite()` of 64 KiB fills the 4 KiB buffer of the stream, writes it, and writes the rest directly instead of copying it through a buffer that is too small for it.
For the same reason, `fread()` of 64 KiB reads directly into the program's buffer.

GNU `cat` makes no `write()` when its output is a file on the same file system.
It makes two calls to `copy_file_range()`, the second of which finds the end of the file, and the kernel copies from one file to the other without the bytes passing through the process.

### Where each version fails

| Input | `cat_stdio` | `cat_syscall` | `cat_mmap` |
| --- | --- | --- | --- |
| An empty file | nothing | nothing | nothing |
| `/proc/self/stat` | 320 bytes | 326 bytes | nothing |
| A pipe, `/dev/stdin` | the bytes | the bytes | `not a regular file` |
| A directory | `Is a directory` | `Is a directory` | `not a regular file` |
| A missing file | `No such file or directory`, the next file printed, exit status 1 | the same | the same |

`/proc/self/stat` is a regular file with a size of 0: the kernel generates its contents when it is read, and does not know their length in advance.
`cat_mmap` uses the reported size and maps nothing.
The other two programs read until `read()` returns 0, never use the size, and print the file; the two lengths differ because each run prints the file of a different process.

## References

* `man 2 open`, `man 2 read`, `man 2 write`, `man 2 close`
* `man 3 fopen`, `man 3 fread`, `man 3 ferror`, `man 3 setvbuf`
* `man 2 mmap`, `man 2 fstat`
* `man 2 copy_file_range`
* `man 1 strace`, the `-c` option
