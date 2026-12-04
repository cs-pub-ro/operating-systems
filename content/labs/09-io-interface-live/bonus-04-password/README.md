# Bonus 04: Read a Password

**Tools:** GCC, Make, stty, strace

**Directory**: `bonus-04-password/`

## Goal

Read a password from the terminal without showing it as it is typed.
After this exercise you will be able to change a terminal's settings from a program, and restore them afterwards.

## Background

When you type in a terminal, the characters you see are not printed by the program that reads them.
The terminal is a device, and the kernel's driver for it **echoes** every key back to the screen before any program has read it.
`read()` and `write()` cannot change this, because echo is a setting of the device.
Device settings are changed through the *control* operation of the I/O interface.

For a terminal, the settings are stored in a `struct termios`, which you read and write with two calls:

```c
int tcgetattr(int fd, struct termios *termios_p);
int tcsetattr(int fd, int optional_actions, const struct termios *termios_p);
```

Echo is controlled by one bit, `ECHO`, in the `c_lflag` field.
To change one bit, get the whole structure, change the bit in a copy, and set the copy.
Passing `TCSAFLUSH` as the second argument of `tcsetattr()` also discards any input typed before the change.

The settings belong to the **terminal**, not to your program.
They stay as your program leaves them, for the shell and for every program started afterwards.

## Your Task

`password.c` asks for a password twice and says whether the two are the same.
It works, but it shows what you type.
Complete the three TODOs in `read_password()`.

1. **Get** the settings of the terminal connected to the standard input, and save them.
1. **Set** them again with echo turned off.
1. **Restore** the saved settings on every exit path from the function, and print a newline, because the Enter key was not echoed either.

## Build & Run

```console
make
./password
```

## Check Your Work

* Nothing you type at the two prompts appears on the screen, and the answer is correct both for two equal passwords and for two different ones.
* After the program ends, the shell shows what you type again.
  If it does not, type `stty echo` (you will not see it as you type) to fix the terminal, then find the exit path in your function that skipped the restore.
* Run `strace -e trace=ioctl ./password`.
  Find the calls that get and set the settings, and the one flag that differs between them.
* Press Ctrl+C at a prompt, then check the terminal settings with `stty -a`.
  Your restore code did not run; explain why.
  If echo is still on, something else restored it: start `sh` and try again from there.
* Run `echo secret | ./password`.
  The standard input is now not a terminal.
  Decide what your program should do when `tcgetattr()` reports this, and implement it.
* Discuss with the teaching assistant: while your program waits at its prompt in this terminal window, `stty -a` in another window shows `echo`.
  Why?
