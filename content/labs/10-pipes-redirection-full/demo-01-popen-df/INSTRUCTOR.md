# Instructor Notes: Read the Output of a Command

## Purpose

This demo takes students from a pipe made by the shell to a pipe made by their own program.
They already use pipes on the command line; here the program creates the same pipe.
The point to leave them with is the status of `pclose()`: it is the only way the program learns that the command failed.

## Sequencing

About eight minutes.

1. `make`, then `df -P | ./df_popen`: the given program works behind a shell pipe.
   Ask who made the pipe.
1. TODO 1: `popen()`.
   Run it; it already works, with `pclose()` missing.
1. `./df_popen "dff -P"` at this point: the message of the shell, and then the program's own "no file system in the output".
   Ask how the program could know that the command was not found.
1. TODO 2 and 3, and the same command again.
1. `strace -f -e trace=execve ./df_popen`: two programs started.

Do not spend time on `usage.c`; say that it reads lines from a `FILE *` and move on.

## Points to make

* **A command's output is read like a file.**
  `read_usage()` did not change between the shell pipe and `popen()`.
* **`popen()` succeeding says nothing about the command.**
* **The status is not the exit status**: 768 for `exit 3`.
* **`popen()` runs a shell.**
  Two `execve` lines; keep it for demo 02 and for the last bonus.

## Things students get wrong

* **`fclose()` on the result of `popen()`**: the program works and leaves a zombie; the status is lost.
* **Comparing the return value of `pclose()` with the exit status** without `WEXITSTATUS()`.
* **Expecting the error message of the command in the `FILE *`**: only the standard output is in the pipe; the standard error still goes to the terminal.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./df_popen "dff -P"` | `sh: 1: dff: not found`, then exit status 127 reported; the program exits with 255 |
| `./df_popen "df -P /no/such/directory"` | exit status 1 reported |
| `pclose()` for `exit 3` | 768 |
| `strace -f -e trace=execve` | three `execve`: the program, `/bin/sh -c -- "df -P"`, `/usr/bin/df` |
| `make test` | five checks, `PASSED` |

## Practical notes

* The fullest file system on a student VM is usually `/` or `/boot/efi`; pseudo file systems such as `efivarfs` can win on real hardware.
* `/bin/sh` is `dash` on Ubuntu, and the wording of the *not found* message is `dash`'s.
