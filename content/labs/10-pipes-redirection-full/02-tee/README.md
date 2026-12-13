# Exercise 02: See the Output and Keep It

**Tools:** GCC, Make, tee, cmp

**Directory**: `02-tee/`

## Goal

Reference implementation of `tee`: the standard input copied to the standard output and to a file.
The program makes no pipe; it is what a program looks like from the inside when the shell has put it in the middle of one.

## Background

```console
make 2>&1 | tee build.log
```

shows the output of a build as it runs and keeps it in a file.
The shell creates the pipe, starts `make` with the write end as its descriptors 1 and 2, and starts `tee` with the read end as its descriptor 0.

Files:

* `tee.c` - the solution.
* `test.sh` - the program against the input, for several sizes, between two pipes, and with a reader that leaves early.

## Build & Run

```console
make
seq 1 3 | ./tee numbers.txt
```

```text
1
2
3
```

and the same three lines in `numbers.txt`.

## Results and Explanations

### TODO 1: the file

```C
fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
if (fd < 0) {
	perror(argv[1]);
	return -1;
}
```

These are the flags that the shell uses for `>`: write, create, empty.

### TODO 2: `write_all()`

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

`write()` returns the number of bytes it took, which may be fewer than it was given.
On a file on disk that hardly ever happens, and code that ignores the return value appears to work for years.
On a pipe or a socket it does happen: when the buffer of the pipe is nearly full, a `write()` can take what fits and return.
The standard output of `tee` is usually a pipe or a terminal.

### TODO 3: the loop

```C
while ((n = read(STDIN_FILENO, block, sizeof(block))) > 0) {
	if (write_all(STDOUT_FILENO, block, n) < 0) {
		perror("standard output");
		rc = -1;
		break;
	}
	if (write_all(fd, block, n) < 0) {
		perror(argv[1]);
		rc = -1;
		break;
	}
}
```

This is the copy loop of session 09, with two destinations.

What is different is what `read()` returns.
On a file it fills the buffer, except at the end.
On a pipe it returns **what there is**, as soon as there is something:

```console
(echo one; sleep 2; echo two) | ./tee out.txt
```

`one` appears at once, and `two` two seconds later.
The first `read()` returned 4 bytes of the 4,096 asked for, and that was not the end of the input; only 0 is the end.
A program that waited to fill its buffer would show nothing until the command finished, which is the opposite of what `tee` is for.
This is also why the program uses `read()` and `write()` and not `fread()` and `fwrite()`: the C library would hold the lines in its buffer.

### At a terminal

```console
./tee out.txt
```

Each line typed appears twice: once as the terminal echoes the keys, and once when `tee` writes it, after Enter.
The terminal hands over a line at a time, so `read()` returns at each Enter, with one line.
Ctrl+D makes `read()` return 0.

### When the reader leaves

```console
yes | ./tee out.txt | head -1
echo "${PIPESTATUS[@]}"
```

```text
y
141 141 0
```

`yes` prints `y` for ever.
`head -1` reads one line, prints it and exits, and the read end of the second pipe is closed.
The next `write()` of `tee` to its standard output gets the signal `SIGPIPE`, which ends `tee`: 141 is 128 + 13.
The read end of the first pipe is closed with it, so `yes` gets the same signal at its next `write()`.

No program told `yes` to stop.
A pipeline shuts down from its end backwards, and without this `yes | head -1` would never return.

`out.txt` has a few tens of kilobytes of `y` lines in it, 45,056 bytes on one run: what `tee` had copied before the signal came.

### Who made the pipes

`tee.c` has no `pipe()`, no `fork()` and no `dup2()` in it.
The shell made two pipes, forked three times, and in each child put the right ends on descriptors 0 and 1 before `exec()`: the calls of the second demo.
`tee` reads 0 and writes 1.

## References

* `man 1 tee`
* `man 2 read`, `man 2 write`: the return values
* `man 7 pipe`
