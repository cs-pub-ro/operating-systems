# Instructor Notes: Typing a Password Nobody Sees

## Purpose

The bonus uses a descriptor that is not a file: the terminal, which has settings of its own that `ioctl()` changes and that remain after the program ends.
Students should leave knowing that the kernel does the echo, that a change to the terminal must be undone on every exit path, including a signal, and that `ENOTTY` tells a program that its input is not a terminal.

## How the task usually goes

1. The two TODOs are short, and most students who reach this bonus finish them quickly.
   Most of the time goes into the checks.
1. **The shell hides the problem that the signal checks look for.**
   An interactive `bash` writes back its own terminal settings after a foreground program is killed by a signal.
   Run at the prompt, the version without `catch_signals()` therefore leaves echo on after Ctrl-C, and so does `kill -9`.
   The live README runs both checks through `bash -c '...'`, where a script reads the settings before the interactive shell restores them.
   A student who runs `./noecho` directly and reports that echo is on after Ctrl-C has run into this; explain it to them.
1. Students whose terminal is left with echo off need to type `stty sane` without seeing it, then press Enter; `reset` also works, and clears the screen.

## Points to stress

* **The kernel does the echo**: it is a bit in the terminal's settings, not something the program does.
* **The settings belong to the device**, and stay as the last program left them.
* **Restore the settings on every exit path**: a normal end, an early end, and every signal that can be caught.
* **A handler may call only async-signal-safe functions**: it restores the settings, resets the action and raises the signal again.
* **`ENOTTY`** tells the program that the descriptor is not a terminal.

## Things students get wrong

* **The change made on `saved_settings` itself**, not on a copy: the restore then writes back the settings with echo off.
  The first check of the README finds the error, and so does `make test`.
* **`settings.c_lflag = ~ECHO`** instead of `&= ~ECHO`: every other bit is set, and the terminal behaves unpredictably until `stty sane`.
* **`<termios.h>` included with `<asm/termbits.h>`**: redefinition errors; the comment at the top of `noecho.c` explains why.
* **No restore after the second password**: the program ends normally with echo off, and an interactive `bash` keeps it off, because it restores its settings only after a signal.
  Students then do not see their next command as they type it.
* **`exit(1)` in the handler** instead of raising the signal again: echo is restored, but the exit status is 1 instead of 130; `make test` checks for 130.
* **Testing the Ctrl-C case at the interactive prompt** and concluding that the handler is not needed: see above.
* **Ctrl-Z at the prompt, then `fg`**: echo is on after `fg`, and the password is shown as it is typed; `FURTHER.md` explains why and gives the fix.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, bash 5.2, kernel 7.0, x86-64.

| Fact | Value |
| --- | --- |
| `strace -e trace=ioctl ./noecho` on a terminal | per prompt: `TCGETS` with `ECHO`, `TCSETS` without, `TCSETS` with |
| The same from a pipe | `TCGETS` fails with `ENOTTY`; the passwords are read anyway |
| `strace -e trace=ioctl stty -echo` | `TCGETS`, `TCSETSW` without `ECHO`, `TCGETS` to check |
| `tcgetattr()` / `tcsetattr(TCSANOW)` | `TCGETS` / `TCSETS` |
| Ctrl-C at the prompt | exit status 130, echo on |
| No `catch_signals()`, Ctrl-C, directly at an interactive `bash` | echo on: `bash` restores it |
| No `catch_signals()`, Ctrl-C, through `bash -c 'trap : INT; ...'` | echo off inside the script and after it |
| `kill -9`, through `bash -c '...'` | echo off, with or without the handler |
| Ctrl-Z, then `fg` | echo on while stopped, and still on after `fg`: the password is shown |
| `make test` | match and mismatch with nothing shown, echo on afterwards, Ctrl-C with status 130 and echo on, a pipe, an early end |

## Practical notes

* `make test` needs `python3`, for the `pty` module; `check-prerequisites.sh` does not check for it, because the live half does not need it.
* The skeleton builds, with a warning that `saved_settings` is unused, and runs: from a pipe it works, because it turns nothing off, and on a terminal it shows the passwords.
* The kernel's `struct termios` from `<asm/termbits.h>` is what `TCGETS` fills in: 36 bytes on x86-64, with 19 control characters.
  The glibc structure, from `<termios.h>`, is 60 bytes, with 32 control characters and two speed fields, and `tcgetattr()` converts between the two.
  On x86-64, the flags and the control characters start at the same offsets in both, so a program that mixes them can work there by accident; the two headers cannot be included together anyway.
