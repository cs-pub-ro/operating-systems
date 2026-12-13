# Instructor Notes: Keep a Command Running After You Leave

## Purpose

This bonus applies exercise 03 to a tool that students have used, or will use the first time they leave a job running on a server.
It adds two things: `isatty()`, and a signal that stays ignored across `exec()`.
It is the first time a lab asks students to set a signal's disposition, so the README carries a paragraph of background.

## Expected answers

* **TODO 1**: `isatty(1)`, `open()` with `O_APPEND`, a message, `dup2()`, `close()`.
* **TODO 2**: `isatty(2)`, `dup2(1, 2)`.
* **TODO 3**: `signal(SIGHUP, SIG_IGN)`.
* **TODO 4**: `execvp(argv[1], argv + 1)`, `perror()`, `return 127`.

## Things students get wrong

* **`fork()` kept from exercise 03.**
  It works; the parent waits and passes the status on.
  Then `kill -HUP` on the ID that the shell printed reaches the launcher, which does not ignore the signal unless the call is before the `fork()`, and the command is left running with no parent to report to.
  This is worth discussing with the student.
* **The message printed after the standard error was redirected**: it lands in `nohup.out`.
* **`dup2(2, 1)`**: the output joins the terminal that is about to go away.
* **`O_TRUNC`** from habit.
* **The signal ignored after `execvp()`**: never reached.
* **Testing by closing the terminal they are working in.**
  The README asks for `kill -HUP`; closing a second terminal is in `FURTHER.md`.

## Verified reference values

| Fact | Value |
| --- | --- |
| `kill -HUP` on `./nohup sleep 300` | still running |
| `kill -HUP` on a plain `sleep 300` | `Hangup`, ended |
| `./nohup grep SigIgn /proc/self/status \| cat` | `SigIgn: 0000000000000001` |
| `./nohup ls > list.txt` | no `nohup.out` |
| On a terminal, a command that prints on both outputs | both in `nohup.out`, mode `-rw-------`, appended on the next run |
| `./nohup no-such-command` | exit status 127 |
| `make test` | six checks, two of them on a terminal made with `script`, `PASSED` |

## Practical notes

* A shell started by some terminal programs already ignores some signals, so the plain `grep SigIgn /proc/self/status` may not print zero; what matters is that bit 0 is added.
* `bash` does not send `SIGHUP` to background jobs when it exits normally (`exit`), unless `huponexit` is set; it does when the terminal window is closed.
  Students who test with `exit` see their plain `sleep` survive, and are confused.
* The system's `nohup` is a different program in the same directory search; `./nohup` is theirs.
