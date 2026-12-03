# Going Further: Typing a Password Nobody Sees

With answers.

## Things to try

1. **Use the portable calls.**

   Include `<termios.h>` instead of `<asm/termbits.h>` and `<sys/ioctl.h>`, and call `tcgetattr(fd, &saved_settings)` and `tcsetattr(fd, TCSANOW, &settings)`.
   Under `strace -e trace=ioctl`, the two versions make the same calls, `TCGETS` and `TCSETS`, with glibc 2.39.
   `tcsetattr()` is on the list of `signal-safety(7)`, so this is the version to keep.
1. **Print a `*` for every character typed.**

   With `ICANON` on, the driver keeps the line until Enter is pressed, and the program receives nothing before that.
   Clear `ICANON` as well as `ECHO`, and set `c_cc[VMIN] = 1` and `c_cc[VTIME] = 0`: every `read()` then returns one key as soon as it is pressed.
   Write a `*` to the terminal for each key.
   Backspace arrives as `0x7f`, and the program must now handle it, by removing the last character and writing `"\b \b"`.
   With `ICANON` off, Ctrl-D no longer ends the input either; it arrives as the byte `0x04`.
1. **Press Ctrl-Z at the prompt, then `fg`.**

   The program stops with echo off; `bash`, which sees it stop, restores its own settings, so echo is on while the program is stopped.
   After `fg`, nothing turns echo off again: the program is still in its `read()`, and what is typed now is shown, including the password.
   To fix this, add a handler for `SIGCONT` that turns echo off again.
   To make the settings correct while the program is stopped, whatever the shell does, also add a handler for `SIGTSTP` that restores them and stops the program with `signal(SIGTSTP, SIG_DFL); raise(SIGTSTP)`, and installs itself again when the program continues.
1. **Discard what was typed before the prompt.**

   With a `sleep(3)` before the prompt, the characters typed during the sleep are echoed (echo is still on) and wait in the driver's buffer, and the first `read()` returns them as the start of the password.
   `TCSETSF`, or `tcsetattr(fd, TCSAFLUSH, ...)`, discards the input that has not been read yet when it changes the settings, which is what `getpass()` does.
1. **Read from `/dev/tty`.**

   `open("/dev/tty", O_RDWR)` opens the controlling terminal of the process, whatever its standard input and output are.
   `ssh` and `sudo` read passwords from it, so that `cat file | ssh host cmd` still asks for the password at the keyboard while the file goes to the command.
   A process without a controlling terminal, such as a job started by `cron`, gets `ENXIO` from the `open()`.

## Questions to answer

* **Why does the kernel echo the input, and not the program that reads it?**
  Because the characters must appear as they are typed, and the program may not be reading yet, or may never read them: it may be busy, or the line may be meant for the next program.
  The driver also handles line editing, Backspace and Ctrl-U, before any program reads the line; the echo shows the result of that editing.
* **The handler calls `ioctl()`, `signal()` and `raise()`, and not `printf()`. Why not `printf()`?**
  The signal can arrive while the program is inside its own call to `printf()`, holding the lock of `stdout` or with its buffer partly updated.
  A `printf()` from the handler then waits forever for the lock, or corrupts the buffer.
  `signal-safety(7)` lists the functions that are safe in a handler; `write()` is one of them, for printing a message.
* **After Ctrl-C, the program ends with status 130 rather than 1. How does the shell tell the two apart, and why does it matter?**
  `waitpid()` reports either an exit status or the signal that killed the process; the shell reports a signal N as status 128 + N.
  A script that runs a program killed by `SIGINT` knows that the user pressed Ctrl-C, and `bash` stops the script itself.
  A program that turns Ctrl-C into `exit(1)` makes the script continue with its next command, as if the program had only failed.
* **`kill -9` leaves the terminal with echo off. Which other ways of ending the program can it not catch?**
  `SIGKILL` and `SIGSTOP`, which cannot be caught at all; a crash by a signal the program does not handle, such as `SIGSEGV` or `SIGABRT`; and the machine stopping, which also stops the terminal.
  An interactive `bash` restores the terminal after a foreground program killed by any signal, but a program cannot rely on being started from one.

## References

* `man 3 termios`, non-canonical mode, `VMIN` and `VTIME`
* `man 3 getpass`, `man 4 tty`
* `man 7 signal-safety`
* `man 2 waitpid`, `WIFSIGNALED`
* `man 1 bash`, the section on job control
