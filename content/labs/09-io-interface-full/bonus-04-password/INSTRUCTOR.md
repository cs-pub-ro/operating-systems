# Instructor Notes: Read a Password

## Purpose

The terminal as a device with state, and `ioctl()` as the operation that is neither read nor write.
Three lines of code and one idea: the settings outlive the program, so what is changed is restored.
Most students have never thought about who prints the letters they type, and the first paragraph of the README is the lesson.

## Expected answers

* **TODO 1**: `tcgetattr(STDIN_FILENO, &saved)`.
* **TODO 2**: a copy, `c_lflag &= ~ECHO`, `tcsetattr(STDIN_FILENO, TCSAFLUSH, &copy)`.
* **TODO 3**: `tcsetattr()` with the saved structure after the `fgets()`, on both of its outcomes, and a newline printed.

The reference splits this into `echo_off()` and `echo_restore()`, and treats `ENOTTY` as "not a terminal, nothing to do".
Inline code in `read_password()` is as good.

## Things students get wrong

* **The terminal left without echo**, the first time, by everybody who tests the echo off before writing the restore.
  Say `stty echo` at the start, and write it on the board.
* **Changing `saved` itself** and restoring from it: the restore then sets the echo off again.
* **`c_lflag = ~ECHO`** in the place of `&=`: every other flag in the field is turned on, including some that make the terminal very strange.
  `reset` repairs it.
* **Filling a `struct termios` from zero**: no line mode, no signals, no echo; Ctrl+C no longer works, and the program has to be killed from another terminal.
* **Restore only on the success path** of `fgets()`.
  Ctrl+D at the prompt is the test: `fgets()` returns `NULL`.
* **No newline after the read**: the second prompt starts on the line of the first.
* **Turning the echo off before printing the prompt** is fine; forgetting `fflush()` when rearranging is not, and the prompt then appears after the password was typed.
* **`tcgetattr()` failing treated as fatal**: `echo secret | ./password` then fails.
  Refusing to read a password from anything but a terminal is a defensible choice; it has to be a choice.

## Verified reference values

| Fact | Value |
| --- | --- |
| `strace -e trace=ioctl` | `TCGETS`, then `TCSETSF` without `ECHO`, then `TCSETSF` with it, per prompt |
| `printf 'hunter2\nhunter2\n' \| ./password` | both prompts and the answer on one line; exit status 0 |
| Two different passwords | `Sorry, the passwords do not match.`, exit status 1 |
| No input at all | `no password was given`, exit status 255 |
| Ctrl+C at a prompt, from `bash` 5.2 | `stty -a` shows `echo`: the shell restored it |
| Ctrl+C at a prompt, from `sh` (dash) | `stty -a` shows `-echo` |
| A normal exit without the restore, from `bash` | `stty -a` shows `-echo` |
| `make test` | four runs through a pipe, three checks on a terminal, `PASSED` |

## Practical notes

* `test.sh` uses `script` to give the program a terminal; where `script` is missing or cannot make one, that half is skipped with a note.
* With the echo off at a `bash` prompt, the commands typed are not shown either: `bash` follows the terminal's setting.
  `stty echo` and Enter still work.
* The program compares the two passwords and stores nothing.
  It is a prompt, not a password checker.
* `getpass()` does this in the C library and is marked obsolete; say so if asked, and that it reads from `/dev/tty` rather than from the standard input.
