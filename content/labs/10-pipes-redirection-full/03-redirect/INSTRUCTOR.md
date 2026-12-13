# Instructor Notes: Keep Everything a Command Prints

## Purpose

This exercise uses `dup2()` on a file, with no pipe involved.
It is the simplest case of "set the descriptors up, then call `exec()`".
It also carries the idea that connects this session to the previous one: a descriptor is not an open file, and two descriptors may or may not share a file pointer.

## Expected answers

* **TODO 1**: `open()` with `O_WRONLY | O_CREAT | O_TRUNC`, 0644, in the child; `_exit(127)` on failure.
* **TODO 2**: `dup2(fd, 1)`, `dup2(fd, 2)`, `close(fd)`.
* **TODO 3**: `execvp(argv[2], argv + 2)`, then `perror()` and `_exit(127)`.
* **TODO 4**: `WEXITSTATUS()`, or 128 plus the signal.

`fork()` and `waitpid()` are given, on purpose: students wrote them in session 06 and saw them in the second demo, and the time is better spent on the two checks at the end.

## Things students get wrong

* **The redirection in the parent**, before the `fork()`: the file is right, and the launcher's own messages go into it too.
* **`dup2(1, fd)`**: reversed; the file descriptor is replaced by the terminal.
* **No `close(fd)`**: nothing visible; the `/proc/<pid>/fd` check shows descriptor 3.
* **`execvp(argv[2], argv)`**: the command gets `./redirect` and the file name as its arguments.
* **`return` after a failed `exec()`** in the child: the child then runs the parent's `waitpid()`, which fails with *No child processes*.
* **`return status;`**: the raw status of `waitpid()`; for exit status 2 the shell shows 0, because 512 is cut to its low eight bits.
* **"The order is wrong, so my redirection is wrong."**
  The most common question of the exercise; send them to session 09's buffer.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./redirect out.log ./noisy` | 216 bytes; lines 2, 4, 6, then 1, 3, 5 |
| `./noisy` on a terminal | lines 1 to 6 in order |
| The file opened twice | 108 bytes; lines 1, 3, 5 only |
| `./redirect out.log ls /no/such/file` | exit status 2 |
| `./redirect out.log no-such-command` | exit status 127, the message in the file |
| A command ended by `SIGTERM` | exit status 143 |
| `make test` | seven checks, `PASSED` |

## Practical notes

* The two-`open()` result is clean only because the lines of `noisy` have the same length; change one message and the file shows pieces of lines, which is also worth seeing.
* `&>` is `bash`; in `sh` the same is `> file 2>&1`.
