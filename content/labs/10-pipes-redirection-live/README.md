# Session 10: Pipes and Redirection

In session 09 your programs read and wrote files that they opened themselves.
In this session they work with other programs: they start a command, read what it prints, write what it reads, and decide where its output goes.

* Running a command and reading its output, or writing its input, with `popen()` and `pclose()`.
* Doing the same without `popen()`: `pipe()`, `fork()`, `dup2()`, `exec()`.
* Redirecting the standard output and the standard error of a command to a file.
* Talking to another program in both directions, through two pipes.
* Looking at what a process has open, in `/proc/<pid>/fd`.

## Learning objectives

By the end of this session you should be able to:

* Run a command from a C program and read its output or write its input, with `popen()` and `pclose()`, and tell whether the command failed.
* Do the same without `popen()`: create a pipe, create a child, connect the pipe to the child's standard input or output with `dup2()`, and run the command with `exec()`.
* Close every pipe end that a process does not use, and explain what happens when one is left open.
* Redirect the standard output and the standard error of a command to a file, and explain why one open file with two descriptors is not the same as the file opened twice.
* Hold a conversation with another program through two pipes, and say where it can block.
* Find out what a process has open by looking at `/proc/<pid>/fd`.
* Say what going through a shell (`sh -c`) adds to running a command, and what it costs.

## Prerequisites and required tools

* Lecture 10, for the vocabulary: pipe, read end and write end, redirection, `dup2()`.
* Session 06: `fork()`, `exec()` and `waitpid()`.
* Session 09: `open()`, `read()`, `write()`, the file pointer, and the buffer of the C library.
* A Linux environment with `gcc`, `make`, `strace`, `bc`, `gzip`, `df`, `cmp`, `tee`, `ps` and `pgrep` installed.

Check that your system has all it needs for the lab, by downloading and running the [`check-prerequisites.sh` script](https://github.com/cs-pub-ro/operating-systems/blob/main/scripts/check-prerequisites.sh):

```console
wget http://raw.githubusercontent.com/cs-pub-ro/operating-systems/refs/heads/main/scripts/check-prerequisites.sh
chmod a+x check-prerequisites.sh
./check-prerequisites.sh
```

The script installs nothing.
It reports what is missing and prints the command that installs it on your distribution.

If something is missing, be sure to install and configure it.

## Getting the lab archive

Download [`10-pipes-redirection.zip`](https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/10-pipes-redirection.zip), then unzip it and change into the directory it creates:

```console
wget https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/10-pipes-redirection.zip
unzip 10-pipes-redirection.zip
cd 10-pipes-redirection/
```

Work inside that directory for the rest of the session.

## Task order

The two demos come first, solved together with the teaching assistant.
The core exercises are then solved individually or in teams, in the numeric order shown.
The bonus exercises are optional: start them if you finish the core exercises, or take them home.

| Order | Task | Type | Objective |
| --- | --- | --- | --- |
| 1 | [`demo-01-popen-df`](demo-01-popen-df) | Demo | Run `df` with `popen()`, read its output, and find out whether it worked. |
| 2 | [`demo-02-pipe-df`](demo-02-pipe-df) | Demo | The same with `pipe()`, `fork()`, `dup2()` and `exec()`, and no shell. |
| 3 | [`01-popen-gzip`](01-popen-gzip) | Core | Write a log through `gzip`, with `popen()` in write mode. |
| 4 | [`02-tee`](02-tee) | Core | Write `tee`: a program in the middle of a pipeline. |
| 5 | [`03-redirect`](03-redirect) | Core | Run a command with its output and its errors in one file, like `&>`. |
| 6 | [`04-bc-largest`](04-bc-largest) | Core | Send formulas to `bc` and read the results: two pipes, a conversation. |
| 7 | [`bonus-01-nohup`](bonus-01-nohup) | Bonus | Write `nohup`: a command that goes on after its terminal is closed. |
| 8 | [`bonus-02-run-command`](bonus-02-run-command) | Bonus | Write your own `popen()` that takes an argument array and starts no shell. |

A program reads descriptor 0 and writes descriptors 1 and 2, and it does not know what they are connected to.
The program that starts it decides, before `exec()`.
Each task in this session either sets up those descriptors, or is the program they were set up for.

Three things to do in every task, once your program works:

* **Look at the descriptors.**
  `ls -l /proc/<pid>/fd` shows what a running process has open, and `pgrep <name>` gives you the process ID.
* **Look at the calls.**
  `strace -f` follows the children too, and `-e trace=...` keeps the output short.
* **Make it fail.**
  Give it a command that does not exist, and check what your program prints and what `echo $?` says.
  A child whose `exec()` failed has to end, with `_exit(127)`.

When a program does not end, do not kill it at once.
Find out first which pipe end is still open, and in which process.

Each exercise directory has a `README.md` with the task itself.
Where there is also a `FURTHER.md`, it holds optional extensions and questions to dig into once the task is done.
