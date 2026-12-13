# Bonus 01: Keep a Command Running After You Leave

**Tools:** GCC, Make, kill, ps

**Directory**: `bonus-01-nohup/`

## Goal

Write `nohup`: run a command that goes on running when its terminal is closed, with its output kept in `nohup.out`.
After this exercise you will be able to check what a descriptor is connected to, and to make a command ignore a signal.

## Background

You start a long computation on a server over SSH, and the connection drops.
The computation stops as well, for two reasons.

* When a terminal goes away, the kernel sends the signal `SIGHUP` ("hang up") to the programs that were started from it.
  A **signal** is a notification that the kernel delivers to a process.
  A process that does nothing about `SIGHUP` is ended by it.
* The output of the command was the terminal, and it has nowhere to go.

`nohup command` solves both, and then becomes the command.

* A process can ask to ignore a signal:

  ```c
  signal(SIGHUP, SIG_IGN);
  ```

  A signal that is ignored stays ignored after `exec()`.
* `isatty(fd)` returns 1 if the descriptor leads to a terminal.
  If the standard output is a terminal, `nohup` redirects it to the file `nohup.out`, opened for appending.
  If it is already a file or a pipe, `nohup` leaves it alone.

This program is exercise 03 with three changes: the redirection depends on `isatty()`, the file is opened with `O_APPEND`, and there is no `fork()`.
Start from your `redirect.c`.

## Your Task

Open `nohup.c` and complete the four TODOs.

1. **Redirect the standard output** to `nohup.out`, only if it is a terminal.
1. **Redirect the standard error** to the standard output, only if it is a terminal.
1. **Ignore** `SIGHUP`.
1. **Run** the command, in the same process.

## Build & Run

```console
make
./nohup sleep 300 &
```

## Check Your Work

* Send the signal by hand with `kill -HUP <pid>`, and check with `ps` that `sleep` is still running.
  Do the same for a `sleep 300 &` started without your program.
* `ps` shows `sleep`, not `nohup`, and the process ID is the one that the shell printed for `./nohup`.
* Run `./nohup ls -l /etc/passwd /no/such/file`.
  Nothing of `ls` appears on the terminal, and both of its lines are in `nohup.out`.
  Run it again: the file has the lines of both runs.
* Run `./nohup ls > list.txt`.
  No `nohup.out` is created or changed.
* Run `./nohup grep SigIgn /proc/self/status > status.txt`, and compare the number in the file with the one from `grep SigIgn /proc/self/status`.
* Discuss with the teaching assistant: the call to `signal()` is in your program, and your program is replaced by the command.
  Why is the signal still ignored?
