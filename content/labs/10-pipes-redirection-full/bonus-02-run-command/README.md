# Bonus 02: Run a Command Without a Shell

**Tools:** GCC, Make, wc, strace

**Directory**: `bonus-02-run-command/`

## Goal

Reference implementation of `run_command()` and `wait_command()`: what `popen()` and `pclose()` do, with the command given as an array of arguments and no shell in between.

## Background

`popen()` hands its command line to `sh -c`.
That is why `"df -P /home /tmp"` and `"gzip -c > log.gz"` worked in this session with no parsing code.
It is also why a command line built from data is dangerous: the shell gives meaning to spaces, quotes, `;`, `|`, `>`, `$` and more, wherever in the line they come from.

`execvp()` takes the arguments already separated.
No program looks inside them on the way.

Files:

* `run_command.c`, `run_command.h` - the solution.
* `lines_run.c` - counts the lines of a file with `wc -l`, through `run_command()`; given.
* `lines_popen.c` - the same through `popen()`; given.
* `shout.c` - writes its arguments to `tr a-z A-Z`, through `run_command()` in `"w"` mode; given.
* `test.sh` - file names that a shell would take apart, a command that fails, and the write mode.

## Build & Run

```console
make
./lines_run run_command.c
./shout hello pipes
```

```text
87 lines (wc printed: 87 run_command.c)
HELLO PIPES
```

## Results and Explanations

### TODO 1: which end is whose

```C
if (reading) {
	ours = fds[0];
	theirs = fds[1];
	target = STDOUT_FILENO;
} else {
	ours = fds[1];
	theirs = fds[0];
	target = STDIN_FILENO;
}
```

The two modes are one piece of code with three names swapped.
To read from the command, the caller keeps the read end and the command gets the write end as its descriptor 1.
To write to it, the caller keeps the write end and the command gets the read end as its descriptor 0.

### TODO 2, 3 and 4: the second demo, in a function

```C
*pid = fork();
if (*pid < 0) {
	close(fds[0]);
	close(fds[1]);
	return -1;
}

if (*pid == 0) {
	close(ours);
	if (dup2(theirs, target) < 0)
		_exit(127);
	close(theirs);

	execvp(argv[0], argv);

	perror(argv[0]);
	_exit(127);
}

close(theirs);

return ours;
```

Each process closes the other's end.
In `"r"` mode the parent's `close(theirs)` is the one that lets the caller's `read()` see the end of the output.
In `"w"` mode the child's `close(ours)` is the one that lets the command see the end of its input; without it `./shout` never ends, for the reason `bc` did not in exercise 04.

The function reports a failed `fork()` or `pipe()` with -1.
A command that cannot be started is reported later, by the status 127 from `wait_command()`: by the time `execvp()` fails, the function has already returned in the parent.

### TODO 5: `wait_command()`

```C
close(fd);

if (waitpid(pid, &status, 0) < 0)
	return -1;

if (WIFEXITED(status))
	return WEXITSTATUS(status);

return 128 + WTERMSIG(status);
```

The function closes the descriptor first and waits afterwards.
`tr` prints when its input ends, and its input ends at this `close()`.

The process ID is why the function has three parameters where `popen()` has two.
`popen()` keeps the ID in the `FILE` it returns; a bare descriptor has no room for it, so the caller holds it.

### A name with a space

```console
seq 1 7 > "my notes.txt"
./lines_run "my notes.txt"
./lines_popen "my notes.txt"
```

```text
7 lines (wc printed: 7 my notes.txt)
wc: my: No such file or directory
wc: notes.txt: No such file or directory
the command failed: wc -l my notes.txt
```

`lines_popen` built the line `wc -l my notes.txt`, and the shell cut it into four words.
`lines_run` gave `wc` an array of four strings, of which the last is `my notes.txt`.

### A name with a command in it

```console
seq 1 3 > "x; echo hacked"
./lines_run "x; echo hacked"
./lines_popen "x; echo hacked"
```

```text
3 lines (wc printed: 3 x; echo hacked)
wc: x: No such file or directory
0 lines (wc printed: hacked)
```

The shell ran two commands: `wc -l x`, which failed, and `echo hacked`.
The second one succeeded, so the status was 0 and the program saw no error.
The file name was data, and a part of it was executed.

Here the command is `echo`.
With a name chosen by somebody else, such as an uploaded file or a field in a form, it is whatever that person wants to run, with the rights of the program.
This is **command injection**, and the standard fix is the one in this exercise: do not build a shell line from data.
`lines_popen.c` could add quotes, as `compress.c` did, and would then need to handle names that contain quotes; an argument array has no such cases.

`lines_run.c` also puts `--` before the name, which tells `wc` that no options follow.
The array protects from the shell and not from the command itself: a file named `-n` would be taken by `wc` as an option.

### How many programs

```console
strace -f -e trace=execve ./lines_run run_command.c
```

shows two `execve` calls, the program and `wc`.
For `./lines_popen` there are three, with `/bin/sh` between them.

## References

* `man 3 exec`
* `man 3 popen`: the command is passed to `/bin/sh`
* `man 3 system`: the same caveat
* `man 3 posix_spawn`
