# Going Further: Read a Password

With answers.

## Things to try

1. **Survive Ctrl+C.**

   ```C
   static struct termios saved;
   static volatile sig_atomic_t echo_is_off;

   static void on_sigint(int sig)
   {
   	if (echo_is_off)
   		tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved);
   	signal(sig, SIG_DFL);
   	raise(sig);
   }
   ```

   Installed with `sigaction()` before the echo is turned off.
   The handler puts the terminal back, then gives the signal its default action again and sends it to itself, so that the program still dies of `SIGINT` and the shell sees that it did.
   `tcsetattr()` is on the list of functions that may be called from a signal handler; `printf()` is not.
   `SIGTERM` and `SIGQUIT` deserve the same handler, and nothing can be done about `SIGKILL`.
1. **Read from the terminal, whatever the standard input is.**

   `open("/dev/tty", O_RDWR)` gives a descriptor on the terminal the process belongs to, however its standard input and output were redirected.
   This is what `ssh`, `sudo` and `passwd` do: a password is asked of the person at the keyboard, not of whatever feeds the program its data.
   With no terminal at all, as under `cron`, the `open()` fails, and the program has to refuse.
1. **Print a star for every character typed.**

   Clear `ICANON` as well as `ECHO`, and set `c_cc[VMIN]` to 1 and `c_cc[VTIME]` to 0, so that `read()` returns after each key.
   The program then reads a byte at a time, prints `*`, and stops at `'\n'`.
   Backspace arrives as a byte, 127, and is the program's to handle: remove the last character and print `"\b \b"` to rub out a star.
   Showing stars tells an onlooker the length of the password, which is why `passwd` and `sudo` show nothing by default.
1. **Look at the terminal from outside.**

   `stty -a < /dev/pts/3` shows `-echo` while the program waits, and `echo` once it has finished.
   `stty` works on its standard input, so redirecting it from another terminal's device shows, or changes, that terminal.
   `stty -a` with no redirection shows the terminal it was typed in, which is another one.

## Questions to answer

* **Who prints the letters at a shell prompt, and in `cat`?**
  In `cat`, the terminal driver: `cat` has not read anything until Enter.
  At a `bash` prompt, the shell itself: it switches the terminal to a mode in which it gets every key, and draws the line, which is how the arrow keys and completion can work.
* **Why the newline after reading the password?**
  The Enter was typed, ended the line, and was not echoed.
  The cursor did not move.
* **Two programs on one terminal, one turns the echo off.
  What does the other see?**
  The same terminal, without echo.
  The setting is the device's, and there is one device.
* **Why does `tcgetattr()` fail on a pipe?**
  The request is passed to whatever is behind the descriptor, and a pipe has no such settings and does not know the request: `ENOTTY`.
  The name is historical; it means "this is not the kind of device that understands that".

## Discussion points

* **Read and write are not the whole interface.**
  Every kind of channel has its own controls, and `ioctl()` is the door to them.
* **State that outlives the program has to be restored by the program.**
  Memory and descriptors are cleaned up by the kernel at exit; the settings of a device are not.
* **A program cannot count on reaching its last line.**
  Whatever must be undone needs a path from every way the program can end.

## References

* `man 3 termios`
* `man 2 sigaction`, `man 7 signal-safety`
* `man 4 tty`: `/dev/tty`
* `man 3 getpass`
