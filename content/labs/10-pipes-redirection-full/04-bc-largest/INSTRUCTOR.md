# Instructor Notes: Talk to a Calculator

## Purpose

This is the main exercise of the session.
It has two pipes with two ends each, in two processes, so students have eight descriptors to account for, and each one that is forgotten has a symptom.
A student who can say why the program hangs with one `close()` missing has understood what lecture 10 called "when an end closes".

## Expected answers

* **TODO 1**: two `pipe()` calls, checked.
* **TODO 2**: `fork()`, checked.
* **TODO 3**: two `dup2()` calls, four `close()` calls, `execlp()`, `perror()` and `_exit(127)`.
* **TODO 4**: two `close()` calls and two `fdopen()` calls.
* **TODO 5**: two `fclose()` calls, then `waitpid()`.

The formulas and `ask_all()` are given, so the exercise is the plumbing and nothing else.

## Before they start

Have each student or team draw the picture first: two processes, two pipes, and the eight descriptors after `fork()`, with a cross on each one that has to be closed and the name of the process that closes it.
The drawing takes a few minutes and prevents most of the mistakes listed below.

## Things students get wrong

* **One pipe for both directions.**
  The parent reads back its own formula.
* **The two pipes mixed up**: `bc` reading the pipe it should write.
  The program hangs at the first formula; `/proc/<pid>/fd` of both processes shows it.
* **Only the two "obvious" ends closed in the child.**
  With `to_bc[1]` left open, the hang at the end.
  With `from_bc[0]` left open, nothing visible.
* **The parent's two `close()` calls left out.**
  Nothing visible in this program, because the parent stops reading after eight lines and does not wait for the end of the results.
  Ask what would happen if it read until `fgets()` returned `NULL`.
* **`waitpid()` before `fclose(out)`.**
  The same hang.
* **`fdopen()` with the modes swapped**: the first `fprintf()` fails, or `fgets()` does.
* **`execlp("bc", "-l", NULL)`**: the first argument after the name is `argv[0]`, so `bc` runs without `-l`, and `a(1)` is an error.
  `bc` prints the error on its standard error and nothing on its output, and the parent waits for ever at the third formula.

## Verified reference values

| Fact | Value |
| --- | --- |
| The output | eight results; the largest is `1000000 / 13`, 76923.0769 |
| Without `fflush()` | no output, no end |
| Child keeps `to_bc[1]` | all the output, then no end; `bc` has the pipe of its descriptor 0 as descriptor 4 too |
| Parent keeps `from_bc[1]` | no visible effect |
| `"bcc"` | the child's message, then `no answer from bc`, exit status 255, on 30 runs of 30 |
| `strace -f -c -e trace=read,write` | 21 `read` and 17 `write` for the whole run |
| The same formula sent 20,000 times before any read | blocks: neither process moves |

## Practical notes

* `bc` has to be installed; it is not in every minimal installation.
  `check-prerequisites.sh` looks for it.
* GNU `bc` flushes its output after every line it evaluates, also when the output is a pipe, which is what makes one-at-a-time work.
  Most programs do not; `FURTHER.md` has students find out.
* A hung program is stopped with Ctrl+C, which also ends `bc`, since both are in the foreground.
  After a hang in the background, check for leftover `bc` processes with `pgrep bc`.
* An invalid formula makes `bc` print on its standard error and nothing on its standard output, and the program then waits for ever.
  The eight given formulas are valid; a student who adds one should know.
