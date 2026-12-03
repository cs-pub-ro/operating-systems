# Bonus 02: Typing a Password Nobody Sees

**Tools:** GCC, Make, stty, strace

**Directory**: `bonus-02-noecho/`

## Goal

Complete `noecho`, which asks for a password twice, as `passwd` does, without showing what is typed.
However the program ends, it must leave the terminal settings as it found them.
You will learn to change how the terminal handles a program's input with `ioctl()`, and why such a change must always be undone.

## Background

The characters you type are not printed by the program that reads them: the kernel's terminal driver echoes each character as it arrives, before any program reads it.
One bit, `ECHO`, in the settings that the driver keeps for each terminal, controls this.
`stty -a` prints those settings; `echo` in the list means that the bit is set, and `-echo` that it is clear.

A program reads and writes the settings of a terminal with `ioctl()`, the system call for the device operations that are not `read()` or `write()`:

```C
int ioctl(int fd, unsigned long request, ...);

ioctl(fd, TCGETS, &settings);	/* read the settings into a struct termios */
ioctl(fd, TCSETS, &settings);	/* write them back                         */
```

The `struct termios` here is the kernel's, from `<asm/termbits.h>`; the echo bit is in its `c_lflag` field.

The settings belong to the terminal, not to the program.
If a program ends with echo off, echo stays off for the shell and for the programs after it, and the user cannot see what they type.
For this reason, `noecho.c` saves the settings it finds and restores them after reading.
If Ctrl-C ends the program at the prompt, a signal handler, which is already written, restores them before the program ends.

## Your Task

Open `noecho.c` and complete the two TODOs.

1. **`echo_off()`** — read the settings of the terminal, save them, and write them back with echo off.
1. **`echo_restore()`** — write back the saved settings.

## Build & Run

```console
make
./noecho
```

If the terminal stops showing what you type, type `stty sane` and press Enter; the command works even though you cannot see it.

## Check Your Work

* Run it, type the same password twice, then two different ones: nothing you type may appear, and the message and the exit status (`echo $?`) must be correct.
* After every run, check with `stty -a | grep -o -- '-*echo '` that echo is on.
* Press Ctrl-C at the prompt, and check echo again.
  An interactive `bash` restores its own settings after a program killed by a signal, which hides the settings the program left.
  To see them, run the program from a script that checks the settings before the shell restores them, `bash -c 'trap : INT; ./noecho; stty -a | grep -o -- "-*echo "'`, and press Ctrl-C there.
  Then comment out the call to `catch_signals()`, rebuild, repeat the test, and explain the result.
* Start it the same way, without `trap : INT;`, and while it waits for the password, `kill -9` it from a second terminal; then type in the first terminal.
  Explain why no program can protect itself against this, and what the user can do.
* Give it input from a pipe, `printf 'abc\nabc\n' | ./noecho`, under `strace -e trace=ioctl`, then do the same on the terminal.
  Describe what `ioctl()` returns when the descriptor is not a terminal, and how the program uses that result.
* Run `strace -e trace=ioctl stty -echo` and then `stty echo`, and compare the calls that `stty` makes with the calls that your program makes.
