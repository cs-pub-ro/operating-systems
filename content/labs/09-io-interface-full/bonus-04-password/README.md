# Bonus 04: Read a Password

**Tools:** GCC, Make, stty, strace

**Directory**: `bonus-04-password/`

## Goal

Reference implementation of the password prompt: turn the echo of the terminal off, read a line, and put the terminal back as it was, on every way out.
It is the one task of the session that uses the *control* operation of the I/O interface: neither reading nor writing, but changing how the channel behaves.

## Background

A terminal is a device, and the kernel has a driver for it that does more than pass bytes along.
By default it collects what is typed into a line, lets Backspace edit that line, hands the line to the program at Enter, and **echoes** each key to the screen as it is pressed.
A program that calls `read()` on a terminal gets the finished line and has no part in any of this.

The behaviour is a set of flags kept with the terminal, in a `struct termios`.
`tcgetattr()` copies them out and `tcsetattr()` sets them; underneath, both are `ioctl()` calls on the descriptor, the general "control" system call.
`ECHO`, in the field `c_lflag`, is the flag for the echo.

The settings belong to the terminal and not to the process.
A program that turns the echo off and ends leaves it off for the shell that started it.

Files:

* `password.c` - the solution.
* `test.sh` - the program fed through a pipe, and on a terminal of its own made with `script`.

## Build & Run

```console
make
./password
```

```text
New password:
Retype new password:
The passwords match: 7 characters.
```

Nothing typed at the two prompts appears.

## Results and Explanations

### TODO 1 and 2 — the echo off

```C
static int echo_off(int fd, struct termios *saved)
{
	struct termios quiet;

	if (tcgetattr(fd, saved) < 0) {
		if (errno == ENOTTY)
			return 0;
		perror("tcgetattr");
		return -1;
	}

	quiet = *saved;
	quiet.c_lflag &= ~ECHO;

	if (tcsetattr(fd, TCSAFLUSH, &quiet) < 0) {
		perror("tcsetattr");
		return -1;
	}

	return 1;
}
```

Get, change a copy, set.
The structure holds several dozen settings, and the program has an opinion about one; filling in a `struct termios` from nothing would reset all the others.
The original is kept untouched in `*saved`, for the way back.

`TCSAFLUSH` applies the change after everything written so far has gone out, so the prompt is on the screen, and discards input that has not been read, so keys pressed before the prompt do not become part of the password.

Everything else is left as it was: the driver still builds a line and still handles Backspace.
Only the display is off, which is why the password can be corrected while typing it blind.

### TODO 3 — and on again

```C
quiet = echo_off(STDIN_FILENO, &saved);
if (quiet < 0)
	return -1;

if (fgets(password, size, stdin) == NULL)
	rc = -1;
else
	password[strcspn(password, "\n")] = '\0';

if (quiet) {
	echo_restore(STDIN_FILENO, &saved);
	fputc('\n', stdout);
}

return rc;
```

There is one `return` after the read, and the restore is before it: a failed `fgets()` sets `rc` and still passes through.
The pattern is the one of the lock in session 07, a single way out so that what was taken is always given back.

The Enter that ended the password was not echoed, so the cursor is still on the line of the prompt, and the program prints the newline itself.

### What the kernel is asked

```console
strace -e trace=ioctl ./password
```

```text
ioctl(0, TCGETS, {... c_lflag=ISIG|ICANON|ECHO|ECHOE|ECHOK|IEXTEN|ECHOCTL|ECHOKE, ...}) = 0
ioctl(0, TCSETSF, {... c_lflag=ISIG|ICANON|ECHOE|ECHOK|IEXTEN|ECHOCTL|ECHOKE, ...}) = 0
ioctl(0, TCSETSF, {... c_lflag=ISIG|ICANON|ECHO|ECHOE|ECHOK|IEXTEN|ECHOCTL|ECHOKE, ...}) = 0
```

(Shortened: the other fields are the same on every line, and the C library adds a few `TCGETS` of its own, to check what it set.)

`tcgetattr()` is `ioctl(TCGETS)`, and `tcsetattr()` with `TCSAFLUSH` is `ioctl(TCSETSF)`.
Between the first and the second line one word is gone from `c_lflag`, and on the third it is back.

### When the input is not a terminal

```console
printf 'hunter2\nhunter2\n' | ./password
```

```text
New password: Retype new password: The passwords match: 7 characters.
```

The standard input is a pipe.
A pipe has no echo, no line editing and no settings, and `tcgetattr()` on it fails with `ENOTTY`, *Inappropriate ioctl for device*: the control operations of a channel depend on what the channel leads to.
The reference takes that as "nothing to turn off", reads the line, and leaves the descriptor alone; the newline after the prompt is skipped as well, since no Enter went unshown.

### When the program is interrupted

Ctrl+C at a prompt kills the program between the two `tcsetattr()` calls, and the restore never runs.
What happens next depends on the shell.
`bash` saves the settings of the terminal when it starts a command and puts them back when the command is killed by a signal, so the echo returns.
A plainer shell does not:

```console
sh
./password
```

and Ctrl+C at the prompt leaves `stty -a` showing `-echo`, and a terminal that shows nothing that is typed.
`stty echo`, typed blind, or `reset`, repairs it.

A program that changes the terminal and may be interrupted has to restore it from a signal handler; that is in `FURTHER.md`.

## References

* `man 3 termios`: `tcgetattr()`, `tcsetattr()`, and every flag
* `man 1 stty`
* `man 2 ioctl`, `man 4 tty_ioctl`
* Lecture 09, part 02: the *control* operation of the I/O interface.
