# Demo 01: Read the Output of a Command

**Tools:** GCC, Make, df, strace

**Directory**: `demo-01-popen-df/`

## Goal

Reference implementation of a program that runs `df -P`, reads what it prints, and reports the fullest file system.
It shows `popen()` and `pclose()`, and the one place where a program learns whether the command it ran has worked: the status that `pclose()` returns.

## Background

A program often needs an answer that another program already knows how to give.
`df` knows how full each file system is, and it knows it for every kind of file system; a monitoring script runs `df` and reads its output rather than working it out again.

```c
FILE *popen(const char *command, const char *type);
int pclose(FILE *stream);
```

`popen(command, "r")` starts the command and returns a `FILE *`.
Reading from it gives what the command writes to its standard output.
Between the two there is a pipe: a buffer in the kernel with a write end, which the command has as its descriptor 1, and a read end, which is inside the `FILE *`.

`pclose()` closes the read end and waits for the command to end.
It returns the status of the command in the form that `waitpid()` gives, to be taken apart with `WIFEXITED()` and `WEXITSTATUS()`.

Files:

* `df_popen.c` - the solution.
* `usage.c`, `usage.h` - `read_usage()`, which reads the lines of `df -P` from a `FILE *`; given.
* `test.sh` - the program on the real `df`, on a made-up output, and on commands that fail.

## Build & Run

```console
make
./df_popen
```

```text
12 file systems; the fullest is efivarfs, on /sys/firmware/efi/efivars: 55% used
```

The numbers and the names are those of the machine it runs on.

## Results and Explanations

### The given program reads its standard input

Before the TODOs are done, the program gives `stdin` to `read_usage()`:

```console
df -P | ./df_popen
```

It prints the same answer.
`read_usage()` takes a `FILE *` and calls `fgets()` on it; whether the bytes come from a file, from a pipe that the shell made or from a pipe that `popen()` made is not its business.
The three TODOs move the work of the shell, which is making the pipe and starting `df`, into the program.

### TODO 1 — `popen()`

```C
in = popen(command, "r");
if (in == NULL) {
	perror("popen");
	return -1;
}
```

`popen()` fails only if the pipe or the new process cannot be created, which is rare.
It does not fail when the command is wrong, as the next section shows.

### TODO 2 and 3 — `pclose()` and the status

```C
status = pclose(in);
if (status < 0) {
	perror("pclose");
	return -1;
}
if (!WIFEXITED(status)) {
	fprintf(stderr, "the command did not end by itself\n");
	return -1;
}
if (WEXITSTATUS(status) != 0) {
	fprintf(stderr, "the command failed, with exit status %d\n",
		WEXITSTATUS(status));
	return -1;
}
```

A `FILE *` from `popen()` is closed with `pclose()` and not with `fclose()`: `fclose()` would close the pipe and leave the command unwaited for, a zombie for as long as the program runs.

The value that `pclose()` returns is not the exit status.
A command that ends with `exit 3` gives 768, which is 3 shifted left by eight bits; the low bits say whether a signal ended it.
`WEXITSTATUS()` takes the 3 out.

### A command that does not exist

```console
./df_popen "dff -P"
```

```text
sh: 1: dff: not found
the command failed, with exit status 127
```

`popen()` succeeded.
What it started is a shell, and the shell did start.
The shell then looked for `dff`, did not find it, printed the first line on its standard error, which is still the terminal, and exited with status 127, the convention for "command not found".
The program read an empty output, and learned of the failure from `pclose()` alone.

A program that does not check that status goes on with no data, or with half of it, and says nothing.

```console
./df_popen "df -P /no/such/directory"
```

```text
df: /no/such/directory: No such file or directory
the command failed, with exit status 1
```

Here the command exists and fails by itself; the report comes the same way.

### What `popen()` runs

```console
strace -f -e trace=execve ./df_popen
```

```text
execve("./df_popen", ["./df_popen"], ...) = 0
[pid 5021] execve("/bin/sh", ["sh", "-c", "--", "df -P"], ...) = 0
[pid 5022] execve("/usr/bin/df", ["df", "-P"], ...) = 0
```

Two programs were started to run one: a shell, and then `df`, by the shell.
The command given to `popen()` is a line of shell, which is why `"df -P /home /tmp"` works with no code to split it into words, and why `|`, `>` and `*` work in it.
The second demo does the same without the shell, and the last bonus says when that matters.

## References

* `man 3 popen`
* `man 2 waitpid`: `WIFEXITED()`, `WEXITSTATUS()`
* `man 1 df`: `-P`, the output format that does not change
* Lecture 10, part 00: the same idea in Python, with `subprocess`.
