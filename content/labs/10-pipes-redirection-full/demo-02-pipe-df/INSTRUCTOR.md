# Instructor Notes: The Same, Without popen()

## Purpose

This demo shows, once and slowly, the four calls that the rest of the session is built from.
Every exercise after this one writes a variation of the child block; what students need from the demo is the picture of the two descriptor tables and the reason for each `close()`.

## Sequencing

About fifteen minutes.
Draw the two descriptor tables on the board before writing code, and update the drawing at each call.

1. `df -P | ./df_pipe`: the given program, as in the first demo.
1. TODO 1: `pipe()`, then `fork()`.
   On the board: two tables, four arrows into one pipe.
1. TODO 2: the child.
   Erase an arrow for each `close()`, move one for `dup2()`.
1. TODO 3: skip it on purpose and run the program.
   It hangs.
   Let it hang, ask why, then show `ls -l /proc/$(pgrep -n df_pipe)/fd`: descriptor 4 is the pipe.
   Add the `close()`.
1. `./df_pipe dff`: the failed `exec()`.
1. `./df_pipe sleep 30 &` and the listing of `/proc/<pid>/fd`.
1. If there is time, the `strace` of both demos.

Running the hang live is worth more than explaining it; students will produce it themselves in exercise 04.

## Points to make

* **A pipe is inherited, never opened.**
  It has to exist before `fork()`.
* **Each process closes what it does not use**, and the read end reports the end of the data only when all the write ends are closed.
* **`dup2()` then `close()`**: the command needs one descriptor for the pipe, not two.
* **After a failed `exec()`, the child must end.**
* **`/proc/<pid>/fd`** shows what a process has open.

## Things students get wrong

* **`pipe()` after `fork()`**: two pipes, one in each process, connected to nothing.
* **The ends swapped**: writing to `fds[0]` fails with *Bad file descriptor*.
* **`dup2(STDOUT_FILENO, fds[1])`**: the arguments reversed; the pipe end is replaced by the terminal, and the output appears on the screen.
* **`exit()` or `return` in the child after a failed `exec()`**, or nothing at all.
* **`wait()` before reading**: works for `df`, and blocks for a command that prints more than 64 KiB, because the command waits for room in the pipe and the parent waits for the command.

## Verified reference values

| Fact | Value |
| --- | --- |
| Without the `close()` in the parent | no output, no end; `timeout 3` kills it |
| `./df_pipe dff` | `dff: No such file or directory`, exit status 127 reported |
| `/proc/<pid>/fd` of the command | 0 and 2 as inherited, 1 is `pipe:[...]`, nothing else |
| `strace`, this demo | `pipe2`, `clone`, `dup2(4, 1)`, `execve` of `df` |
| `strace`, first demo | `pipe2` with `O_CLOEXEC`, `clone3`, `dup2(4, 1)`, `execve` of `/bin/sh`, then `vfork` and `execve` of `df` in the shell |
| 200 runs, `df_popen` / `df_pipe` | 0.27 s / 0.22 s |

## Practical notes

* `pgrep -n sleep` finds the newest `sleep`; if students have other `sleep` processes, the listing may be of another one.
* glibc's `popen()` uses `posix_spawn()`, which shows as `clone3` with `CLONE_VFORK`; the difference from `fork()` is not for this session.
