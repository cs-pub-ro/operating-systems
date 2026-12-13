# Instructor Notes: Run a Command Without a Shell

## Purpose

This bonus is the second demo written as a reusable function.
It also gives a reason to prefer that function over `popen()`: `popen()` puts a shell between the program and the command.
Make sure that every student who reaches this bonus runs the injection check.

## Expected answers

* **TODO 1**: the mode checked, `pipe()`, and the choice of ends.
* **TODO 2**: `fork()` with the result in `*pid`.
* **TODO 3**: `close()`, `dup2()`, `close()`, `execvp()`, `perror()`, `_exit(127)`.
* **TODO 4**: `close()` of the child's end, the other one returned.
* **TODO 5**: `close()`, `waitpid()`, the exit status.

Two `if` branches with the code written twice are as good as the three variables of the reference.

## Things students get wrong

* **The same end kept for both modes.**
  `./lines_run` works and `./shout` fails with *Bad file descriptor*, or the other way round.
* **`dup2()` onto descriptor 1 in `"w"` mode.**
* **The caller's end not closed in the child**, in `"w"` mode: `./shout` hangs.
* **`waitpid()` before `close()`** in `wait_command()`: `./shout` hangs; `./lines_run` does not, which makes the bug look like it is in `shout.c`.
* **`pid` as a local variable** and `*pid` never set: `wait_command()` waits for a random process ID and returns -1.
* **Reading the `lines_popen` output as "it failed safely".**
  It printed `0 lines`, exit status 0, and ran a command from a file name.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./lines_run "my notes.txt"` | `7 lines (wc printed: 7 my notes.txt)` |
| `./lines_popen "my notes.txt"` | two errors from `wc`, `the command failed`, exit status 255 |
| `./lines_run "x; echo hacked"` | `3 lines (wc printed: 3 x; echo hacked)` |
| `./lines_popen "x; echo hacked"` | `wc: x: No such file or directory`, then `0 lines (wc printed: hacked)`, exit status 0 |
| `./shout hello pipes` | `HELLO PIPES`, exit status 0 |
| `execve` calls, `lines_run` / `lines_popen` | 2 / 3 |
| `make test` | seven checks, `PASSED` |

## Practical notes

* The skeleton's two functions return -1, so the given programs print `run_command: Success` until TODO 1 to 4 are done: `perror()` on a failure that set no `errno`.
* File names with `;` and spaces are awkward to remove: `rm "x; echo hacked"`, with the quotes.
* Keep the injection example harmless.
  `echo` is enough to make the point.
