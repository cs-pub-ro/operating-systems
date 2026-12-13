# Exercise 03: Keep Everything a Command Prints

**Tools:** GCC, Make, cmp, strace

**Directory**: `03-redirect/`

## Goal

Reference implementation of a launcher that runs a command with its standard output and its standard error in one file, as `command &> file` does in the shell, and that passes on the exit status of the command.

## Background

A job that runs from `cron` or on a build server has no terminal, and everything it prints has to be kept.
The command is not changed for that.
It writes to descriptors 1 and 2, and the program that starts it decides, between `fork()` and `exec()`, what those two descriptors lead to.

Files:

* `redirect.c` - the solution.
* `noisy.c` - a command that prints on both outputs; given.
* `test.sh` - the file against the one the shell makes, and the exit statuses.

## Build & Run

```console
make
./noisy
```

```text
1: a result, on the standard output
2: a warning, on the standard error
3: a result, on the standard output
4: a warning, on the standard error
5: a result, on the standard output
6: a warning, on the standard error
```

```console
./redirect out.log ./noisy
cat out.log
```

```text
2: a warning, on the standard error
4: a warning, on the standard error
6: a warning, on the standard error
1: a result, on the standard output
3: a result, on the standard output
5: a result, on the standard output
```

## Results and Explanations

### TODO 1 and 2: the file, on descriptors 1 and 2

```C
fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
if (fd < 0) {
	perror(argv[1]);
	_exit(127);
}

if (dup2(fd, STDOUT_FILENO) < 0 ||
    dup2(fd, STDERR_FILENO) < 0) {
	perror("dup2");
	_exit(127);
}
close(fd);
```

All of this code runs in the child.
Done in the parent, before `fork()`, it would redirect the launcher's own output as well, and for good.

After the two `dup2()` calls the file has three descriptors: `fd`, 1 and 2.
`close(fd)` removes one; the file stays open through the other two.
The command expects 0, 1 and 2 and nothing more, and a stray descriptor 3 is at best a slot wasted and at worst a file that another program keeps open without knowing.

```console
./redirect out.log sleep 30 &
ls -l /proc/$(pgrep -n sleep)/fd
```

```text
lrwx------ 1 student student 64 Dec 14 10:20 0 -> /dev/pts/0
l-wx------ 1 student student 64 Dec 14 10:20 1 -> /home/student/03-redirect/out.log
l-wx------ 1 student student 64 Dec 14 10:20 2 -> /home/student/03-redirect/out.log
```

### TODO 3: the command

```C
execvp(argv[2], argv + 2);

perror(argv[2]);
_exit(127);
```

`argv + 2` is the array `{ command, arguments..., NULL }` that `execvp()` wants: the end of `argv` is already a `NULL` pointer.

```console
./redirect out.log no-such-command
echo $?
cat out.log
```

```text
127
no-such-command: No such file or directory
```

The message of `perror()` is in the file.
It was written to descriptor 2, after the `dup2()`, so it went where the command's errors were meant to go.
The shell does the same with `no-such-command &> out.log`.

### TODO 4: the exit status

```C
if (WIFEXITED(status))
	return WEXITSTATUS(status);

return 128 + WTERMSIG(status);
```

A launcher that always returns 0 breaks every script that uses it: `./redirect build.log make && ./deploy` would deploy a build that failed.
The status of the command is the status of the launcher.

```console
./redirect out.log ls /no/such/file; echo $?
```

prints 2, the status of `ls`.

### The order of the lines

On the terminal the lines alternate, and in the file the three warnings come first.
`noisy` did the same six `fprintf()` calls both times.

The standard error has no buffer in the C library: each warning is a `write()` at once.
The standard output is buffered, by line when it is a terminal and by block when it is anything else.
In the file, the three results stayed in the buffer of `noisy` until it ended, and were written in one `write()`, after the warnings.

The redirection is right; the order in which the bytes reach the file is the order of the `write()` calls, and the library chose those.
A program whose log has to be in order flushes its output, or turns the buffering off; `stdbuf -oL ./noisy` does it from outside.

### One open file, or two

With the file opened twice, once for each descriptor:

```C
fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
fd2 = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
dup2(fd, STDOUT_FILENO);
dup2(fd2, STDERR_FILENO);
```

```text
1: a result, on the standard output
3: a result, on the standard output
5: a result, on the standard output
```

The file is 108 bytes, half of the 216 it should be, and the warnings are gone.

Each `open()` creates a new open file, with **its own file pointer**, starting at 0.
The warnings were written through descriptor 2 at offsets 0 to 107.
The results were then written through descriptor 1, whose pointer was still at 0, over them.
Here the lines happen to have the same length, so the damage is clean; with lines of different lengths the file is a mix of pieces.

`dup2()` does not open anything.
It makes a second descriptor for the **same** open file, and the two share the pointer: what one writes moves the position for the other.
This is the difference between `> file 2>&1`, which is right, and `> file 2> file`, which has the bug above.

## References

* `man 2 dup2`
* `man 2 open`: *open file description*
* `man 3 setvbuf`, `man 1 stdbuf`
* Lecture 10, part 05: the descriptor table rewired.
