# Exercise 03: Keep Everything a Command Prints

**Tools:** GCC, Make, cmp, strace

**Directory**: `03-redirect/`

## Goal

Run a command with its standard output and its standard error in one file, as the shell does for `command &> file`.
After this exercise you will be able to redirect the output of a program that you start.

## Background

A program that runs at night, from `cron` or from a build server, has no terminal.
Whatever it prints, results and errors, has to go to a log file.

A program writes its results to descriptor 1 and its errors to descriptor 2.
It does not open them: it gets them from the program that started it.
To redirect, you change what the two descriptors lead to **before** the command starts:

```c
int dup2(int oldfd, int newfd);
```

After `dup2(fd, 1)`, descriptor 1 leads to the same open file as `fd`.
What descriptor 1 led to before is closed.

The order of the calls is: `fork()`, then `open()` and `dup2()` in the child, then `exec()`.
The descriptors of a process stay as they are across `exec()`, so the command starts with the file already in place.
You do this in the child, so the output of the parent is not changed.

`fd`, 1 and 2 are then three descriptors of **one** open file.
They share one file pointer.

`noisy.c` is the command to test with.
It prints numbered lines, the odd ones on the standard output and the even ones on the standard error.

## Your Task

Open `redirect.c` and complete the four TODOs.
`fork()` and `waitpid()` are given.

1. **Open** the file, in the child.
1. **Redirect** descriptors 1 and 2 to it.
1. **Run** the command, and handle the case when it cannot be started.
1. **Return** the exit status of the command, in the parent.

## Build & Run

```console
make
./noisy
./redirect out.log ./noisy
cat out.log
```

## Check Your Work

* `out.log` has all the lines of `./noisy`, and nothing is printed on the terminal.
* Compare the order of the lines in `out.log` with their order on the terminal.
  Explain the difference (session 09: the buffer of the C library).
* The file is identical to the one the shell makes: `./noisy &> expected.log; cmp out.log expected.log`.
* The exit status is the one of the command: try `./redirect out.log ls /no/such/file; echo $?` and `./redirect out.log no-such-command; echo $?`.
  Find where the error message of the second command went.
* Run `./redirect out.log sleep 30 &`, then `ls -l /proc/$(pgrep -n sleep)/fd`.
  Descriptors 1 and 2 should lead to your file, and there should be no descriptor 3.
* Open the file twice, once for descriptor 1 and once for descriptor 2, in place of one `open()` and two `dup2()` calls.
  Run `./redirect out.log ./noisy` and look at the file, then put your code back.
* Discuss with the teaching assistant: why is half of the output missing when the file is opened twice?
