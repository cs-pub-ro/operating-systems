# Bonus 04: Read a Password

**Tools:** GCC, Make, stty, strace

**Directory**: `bonus-04-password/`

## Goal

Read a password from the terminal without showing it as it is typed.
Afterwards you will be able to change how a terminal behaves from a program, and put it back the way it was.

## Background

When you type in a terminal, the letters you see are not printed by the program that reads them.
The terminal is a device, and the kernel's driver for it **echoes** every key back to the screen before any program has read it.
`read()` and `write()` cannot change that: it is a setting of the device, and settings go through the *control* operation of the I/O interface.

For a terminal the settings are a `struct termios`, read and written with two calls:

```c
int tcgetattr(int fd, struct termios *termios_p);
int tcsetattr(int fd, int optional_actions, const struct termios *termios_p);
```

The echo is one bit, `ECHO`, in the field `c_lflag`.
The way to change one bit is to get the whole structure, change the bit in a copy, and set the copy; `TCSAFLUSH` as the second argument of `tcsetattr()` also throws away what was typed before the change.

The settings belong to the **terminal**, not to your program.
They stay as your program leaves them, for the shell and for everything started after it.

## Your Task

`password.c` asks for a password twice and says whether the two are the same.
It works, and shows what is typed.
Complete the three TODOs in `read_password()`.

1. **Get** the settings of the terminal behind the standard input, and keep them.
1. **Set** them again with the echo off.
1. **Restore** the settings you kept, on every way out of the function, and end the line: the Enter was not shown either.

## Build & Run

```console
make
./password
```

## Check Your Work

* Nothing you type at the two prompts is shown, and the answer is right for two equal passwords and for two different ones.
* After the program ends, the shell shows what you type again.
  If it does not, `stty echo` puts it right, typed blind; then find the way out of your function that skipped the restore.
* Run `strace -e trace=ioctl ./password`.
  Find the calls that get and set the settings, and the one flag that differs between them.
* Press Ctrl+C at a prompt, and look at the terminal with `stty -a`.
  Your restore did not run; say why.
  If the echo is on all the same, somebody else put it back: start `sh`, and try again from there.
* Run `echo secret | ./password`.
  The standard input is not a terminal now; decide what your program should do when `tcgetattr()` says so, and make it do that.
* Bring to the teaching assistant: `stty -a` in another terminal window shows `echo` while your program waits at its prompt in this one.
  Why?
