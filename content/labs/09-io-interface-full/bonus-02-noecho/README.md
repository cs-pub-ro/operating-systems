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
The same settings control whether the input is passed to the program one line at a time (`ICANON`), and whether Ctrl-C sends a signal (`ISIG`).

A program reads and writes them with `ioctl()`, the system call for the device operations that are not `read()` or `write()`:

```C
ioctl(fd, TCGETS, &settings);	/* read the settings into a struct termios */
ioctl(fd, TCSETS, &settings);	/* write them back                         */
```

The `struct termios` here is the kernel's, from `<asm/termbits.h>`.
The C library has its own `struct termios`, in `<termios.h>`, with the portable functions `tcgetattr()` and `tcsetattr()`, which make these same two calls.
The two structures are different, and the two headers cannot be included together.

The settings belong to the terminal, not to the program, so they remain after the program ends.
If a program ends with echo off, echo stays off for the shell, and the user cannot see what they type.

Files:

* `noecho.c` — the prompt, the reading and the signal handler are given; `echo_off()` and `echo_restore()` are the exercise.
* `test.sh` — runs the program on a terminal of its own, created with Python's `pty` module.
  It checks that nothing typed is shown, that both answers are correct, that `stty -a` shows echo on afterwards, and the same after Ctrl-C; then it runs the program with input from a pipe, and with input that ends early.

## Build & Run

```console
make
./noecho
```

```text
Password:
Again:
The two passwords match, 7 character(s).
```

```console
make test
```

`make test` needs `python3` to create the terminal, because a test cannot type into the terminal it runs in.

## Results and Explanations

### TODO 1 — `echo_off()`

```C
static int echo_off(int fd)
{
	struct termios settings;

	if (ioctl(fd, TCGETS, &saved_settings) < 0)
		return -1;
	saved = 1;

	settings = saved_settings;
	settings.c_lflag &= ~ECHO;

	return ioctl(fd, TCSETS, &settings);
}
```

The function reads the settings into `saved_settings`, a global variable, so that `echo_restore()` and the signal handler can restore them, and it makes the change on a copy.
`&= ~ECHO` clears that one bit and keeps every other setting the user had.
`saved` is set as soon as there is something to restore, before the change.
A signal that arrives between the two `ioctl()` calls therefore restores settings that were not changed yet, which does no harm.

### TODO 2 — `echo_restore()`

```C
static void echo_restore(int fd)
{
	if (!saved)
		return;
	ioctl(fd, TCSETS, &saved_settings);
	saved = 0;
}
```

The function writes back the settings that were read, not the same settings with echo on: a user who had echo off before starting the program gets echo off again.
Clearing `saved` makes a second call do nothing, so the handler can call the function whether or not `read_secret()` already did.

### The calls to the kernel

```console
strace -e trace=ioctl ./noecho
```

The `c_lflag` field of the three calls for the first prompt:

```text
ioctl(0, TCGETS, {... c_lflag=ISIG|ICANON|ECHO|ECHOE|ECHOK|IEXTEN|ECHOCTL|ECHOKE ...}) = 0
ioctl(0, TCSETS, {... c_lflag=ISIG|ICANON|ECHOE|ECHOK|IEXTEN|ECHOCTL|ECHOKE ...}) = 0
ioctl(0, TCSETS, {... c_lflag=ISIG|ICANON|ECHO|ECHOE|ECHOK|IEXTEN|ECHOCTL|ECHOKE ...}) = 0
```

The first call reads the settings, the second writes them without `ECHO`, and the third writes the original settings back.
`stty -echo` makes the same change with `TCSETSW`, which waits until the output already written to the terminal has been sent, and then reads the settings again to check them.
With glibc 2.39, a program that uses `tcgetattr()` and `tcsetattr(fd, TCSANOW, ...)` makes exactly the `TCGETS` and `TCSETS` calls of `noecho`; newer C libraries may use `TCGETS2`, which works with a larger structure.

With input from a pipe:

```console
printf 'abc\nabc\n' | strace -e trace=ioctl ./noecho
```

```text
Password: ioctl(0, TCGETS, 0x5cb3de634040)        = -1 ENOTTY (Inappropriate ioctl for device)
Again: ioctl(0, TCGETS, 0x5cb3de634040)        = -1 ENOTTY (Inappropriate ioctl for device)
The two passwords match, 3 character(s).
```

`ENOTTY` means that the descriptor is not a terminal and has no terminal settings.
`read_secret()` then knows that there is no echo to turn off, and reads the line anyway, which lets a script give the passwords to the program; `isatty()` checks for a terminal in the same way.

### Every exit path

| How the program ends | What restores echo |
| --- | --- |
| Both passwords read | `read_secret()`, after each line |
| The input ends early, with Ctrl-D | `read_secret()`, after the read that returned 0 |
| Ctrl-C, Ctrl-\\, `kill`, the terminal closed | the handler: `SIGINT`, `SIGQUIT`, `SIGTERM`, `SIGHUP` |
| `kill -9` | nothing |

The handler, which is given:

```C
static void on_signal(int sig)
{
	echo_restore(STDIN_FILENO);
	signal(sig, SIG_DFL);
	raise(sig);
}
```

It restores the settings, then ends the program with the same signal: it restores the default action and raises the signal again.
The shell then sees a program killed by `SIGINT`, with exit status 130 (128 + 2), and a script that runs it stops, as it does for any program interrupted by Ctrl-C; `exit(1)` would look like an ordinary failure.

A handler can run in the middle of any function of the program, including `printf()`, and may call only the functions listed as safe in `signal-safety(7)`: `tcsetattr()`, `signal()` and `raise()` are on the list, and `printf()` is not.
`ioctl()` is not on the list because POSIX does not define it, but on Linux it is only a system call, with no state in the C library, and it is as safe as `tcsetattr()`, which calls it.
`saved` is a `volatile sig_atomic_t` for the same reason: both the handler and the program use it.

`SIGKILL` cannot be caught, and leaves the terminal with echo off.
A crash, by `SIGSEGV` for instance, which the program does not catch, has the same result.
The user can fix the terminal with `stty sane` or `reset`, typed without seeing the characters.

### When the shell restores the terminal

An interactive `bash` keeps its own copy of the terminal settings.
When a program it started is killed by a signal, `bash` writes its copy back; when a program exits normally, `bash` keeps the settings the program left:

| Started from an interactive `bash` | Echo afterwards |
| --- | --- |
| `./noecho` without `catch_signals()`, Ctrl-C | on, restored by `bash` |
| `./noecho`, `kill -9` | on, restored by `bash` |
| `stty -echo` | off: the program exited normally |
| `bash -c 'trap : INT; ./noecho; stty -a \| ...'` without `catch_signals()`, Ctrl-C | off, inside the script and after it |
| `bash -c './noecho; stty -a \| ...'`, `kill -9` | off, inside the script and after it |

For this reason, the live README runs the signal checks through `bash -c`.
A script that continues after the program sees the settings the program left, and the interactive shell, which sees a script that exited normally, keeps them.
A program cannot rely on its shell for this: a script, `ssh`, another shell, or another program that starts it does not restore the settings.

## References

* `man 2 ioctl_tty`, `TCGETS` and `TCSETS`
* `man 3 termios`, `ECHO`, `ICANON`, `ISIG`, `tcsetattr()`
* `man 1 stty`
* `man 7 signal-safety`
* `man 3 isatty`
