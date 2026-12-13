# Bonus 01: Keep a Command Running After You Leave

**Tools:** GCC, Make, kill, ps

**Directory**: `bonus-01-nohup/`

## Goal

Reference implementation of `nohup`: the command is made to ignore `SIGHUP`, its output goes to `nohup.out` when it would have gone to a terminal, and the launcher becomes the command.

## Background

A command started from a terminal is tied to it in two ways.
Its descriptors 0, 1 and 2 lead to the terminal, and when the terminal goes away the kernel sends it `SIGHUP`, which ends a process that has made no arrangement for it.
A dropped SSH connection is a terminal going away.

A **signal** is a notification from the kernel to a process.
For each signal a process has one of three arrangements: the default action, which for most signals is to end the process; a function of its own to run; or to ignore it.
`signal(SIGHUP, SIG_IGN)` chooses the third for `SIGHUP`.

Files:

* `nohup.c` - the solution.
* `test.sh` - a `SIGHUP` sent by hand, an output that is not a terminal, and a terminal made with `script`.

## Build & Run

```console
make
./nohup sleep 300 &
```

```text
[1] 8123
./nohup: appending output to 'nohup.out'
```

## Results and Explanations

### TODO 1: the standard output, if it is a terminal

```C
if (isatty(STDOUT_FILENO)) {
	fd = open(OUTPUT, O_WRONLY | O_CREAT | O_APPEND, 0600);
	if (fd < 0) {
		perror(OUTPUT);
		return 127;
	}

	fprintf(stderr, "%s: appending output to '%s'\n", argv[0],
		OUTPUT);

	if (dup2(fd, STDOUT_FILENO) < 0) {
		perror("dup2");
		return 127;
	}
	close(fd);
}
```

This is the code of exercise 03, with a condition in front.
`./nohup ls > list.txt` already has a file as its output, and it will be there after the terminal closes; replacing it with `nohup.out` would be wrong.

`O_APPEND` and not `O_TRUNC`: `nohup.out` is one name for every command run in the directory, and the output of yesterday's run is not to be lost to today's.
With `O_APPEND` every `write()` goes to the end of the file as it is at that moment, so two commands running at once do not overwrite each other either.

The mode is 0600: the output of a command may hold things that others should not read, and the file was not asked for by name.

### TODO 2: the standard error

```C
if (isatty(STDERR_FILENO)) {
	if (dup2(STDOUT_FILENO, STDERR_FILENO) < 0)
		return 127;
}
```

Descriptor 2 becomes a second descriptor for whatever 1 is by now: `nohup.out`, or the file that the user gave.
One open file, one file pointer, as in exercise 03.

```console
./nohup ls -l /etc/passwd /no/such/file
cat nohup.out
```

```text
ls: cannot access '/no/such/file': No such file or directory
-rw-r--r-- 1 root root 3523 Sep 25 12:29 /etc/passwd
```

### TODO 3: the signal

```C
signal(SIGHUP, SIG_IGN);
```

```console
./nohup sleep 300 &
kill -HUP %1
jobs
```

The job is still `Running`.
For a plain `sleep 300 &`, the same `kill` gives `Hangup`, and the job is gone.

The call is made by `nohup`, and the process is `sleep` a moment later, with all its memory replaced.
The arrangement survives because it is not kept in the memory of the program.
It is in the kernel, in the entry of the process, next to the descriptor table, and `exec()` keeps both.

```console
./nohup grep SigIgn /proc/self/status | cat
```

```text
SigIgn:	0000000000000001
```

Bit 0 is signal 1, `SIGHUP`: the kernel's record that `grep`, which knows nothing of all this, ignores it.

A function set as a handler cannot survive in the same way: it is code of the old program, and after `exec()` that code is gone.
`exec()` puts such signals back to their default action, and keeps the ignored ones ignored.

### TODO 4: no `fork()`

```C
execvp(argv[1], argv + 1);

perror(argv[1]);
return 127;
```

`nohup` has nothing to do after the command starts, so it does not stay.
The process that the shell started as `./nohup` is the command: same process ID, which is the one the shell printed and the one that `kill` and `wait` in the shell will use.

```console
ps -o pid,cmd
```

shows `sleep 300` with the ID 8123, and no `nohup`.

The same shape is behind `nice`, `env`, `time`, `sudo` and `strace`: change something about the process, then `exec()`.

## References

* `man 1 nohup`
* `man 2 signal`, `man 7 signal`: the section on `execve()`
* `man 3 isatty`
* `man 2 open`: `O_APPEND`
