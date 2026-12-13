# Exercise 01: Write a Compressed Log

**Tools:** GCC, Make, gzip, zcat, cmp

**Directory**: `01-popen-gzip/`

## Goal

Reference implementation of a program that stores its output compressed by writing it to `gzip`, started with `popen()` in write mode.
It is the first demo in the other direction: the program writes and the command reads.

## Background

Logs and backups are stored compressed.
A program can link a compression library for that, or it can do what the shell does in `program | gzip -c > log.gz`, and let `gzip` do the work.

`popen(command, "w")` returns a `FILE *` whose other end is the standard input of the command.
The command line is run by a shell, so the `> log.gz` in it is the shell's redirection.

Files:

* `compress.c` - the solution.
* `test.sh` - the compressed file against the plain log, a name with a space, and an output that cannot be created.

## Build & Run

```console
make
./compress > plain.log
./compress log.gz
```

```text
log.gz: 2109344 bytes
```

`plain.log` is 13,343,963 bytes, 200,000 lines.

## Results and Explanations

### TODO 1 and 2: the command line and `popen()`

```C
if (snprintf(command, sizeof(command), "gzip -c > '%s'", argv[1])
    >= (int) sizeof(command)) {
	fprintf(stderr, "the name of the output is too long\n");
	return -1;
}

out = popen(command, "w");
if (out == NULL) {
	perror("popen");
	return -1;
}
```

The line is text for a shell.
The reference puts the name between single quotes; the reason is in the section on names below.

`snprintf()` returns the length the text would have had, so a result that does not fit is detected and not silently cut: a command cut in the middle is another command.

### TODO 3 and 4: writing and closing

```C
if (write_log(out) < 0) {
	perror("write_log");
	rc = -1;
}

status = pclose(out);
if (status < 0) {
	perror("pclose");
	return -1;
}
if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
	fprintf(stderr, "the command failed: %s\n", command);
	return -1;
}
```

`write_log()` is the same function that printed to `stdout` when the program had no argument.
It writes to a `FILE *`, and what is behind it is not its concern.

`pclose()` does three things, in an order that matters.
It flushes what is still in the buffer of `out`.
It closes the pipe, which is how `gzip` learns that the input has ended: its `read()` returns 0.
It waits for `gzip`, which still has the last of the data to compress and write.

### Where the bytes are, before `pclose()`

Move `print_size()` before the `pclose()`:

```text
log.gz: 1835008 bytes
```

The file is 274,336 bytes short of its final size, and it is not a valid gzip file at that moment.
No data is lost: the remaining bytes have not reached the file yet.
Some are in the buffer of `out`, in the program.
Some are in the pipe, in the kernel.
Some are inside `gzip`, which compresses in blocks and has not written the last one, and cannot until it knows that the input is over.

A program that uses the file before `pclose()` returns reads a file that is not finished.

### A command that fails

```console
./compress /no/such/directory/log.gz
echo $?
```

```text
sh: 1: cannot create /no/such/directory/log.gz: Directory nonexistent
141
```

The message is the shell's: it could not open the file for `>`, and it ended without starting `gzip`.
The program printed nothing, not even its own error messages.

It was writing into a pipe that nobody reads any more.
The kernel's answer to that is a signal, `SIGPIPE`, sent to the writer, and a process that does nothing about `SIGPIPE` is ended by it.
141 is 128 + 13, the shell's way of saying "ended by signal 13".
This is the mechanism that stops `yes` in `yes | head -1`, and it is at work here in a place where a message would have been better.
`FURTHER.md` makes the program survive and report.

### Names

With the line built as `gzip -c > %s`, with no quotes:

```console
./compress "my log.gz"
```

```text
gzip: log.gz: No such file or directory
```

The shell cut the line at the spaces: the output went to a file named `my`, which is there and empty, and `log.gz` became an argument of `gzip`, a file to compress.
The single quotes of the reference keep the name in one piece.
They stop working for a name that has a single quote in it.
A command line built from data is never quite safe; the last bonus of the session does without the shell for this reason.

### How many programs

```console
strace -f -e trace=execve ./compress log.gz
```

```text
execve("./compress", ["./compress", "log.gz"], ...) = 0
[pid 6102] execve("/bin/sh", ["sh", "-c", "--", "gzip -c > 'log.gz'"], ...) = 0
[pid 6103] execve("/usr/bin/gzip", ["gzip", "-c"], ...) = 0
```

`gzip` was started with `-c` and nothing else.
It has no idea that a file is involved: the shell opened `log.gz` and made it descriptor 1 before starting `gzip`, which is exercise 03.

## References

* `man 3 popen`
* `man 1 gzip`
* `man 7 pipe`: *If all file descriptors referring to the read end of a pipe have been closed...*
* `man 7 signal`: `SIGPIPE`
