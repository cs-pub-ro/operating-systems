# Going Further: Read a Password

Optional.

## Things to try

1. **Handle Ctrl+C**: restore the terminal in a `SIGINT` handler installed with `sigaction()`, then let the program exit.
   Test it from `sh`, which does not restore the terminal for you.
1. **Read from the terminal even when the standard input is something else**: open `/dev/tty` and use that descriptor for the prompt, the settings and the read.
   Then `echo something | ./password` still reads the password from the keyboard.
1. **Print a star for every character typed.**
   The driver passes input to the program one line at a time.
   To get each key as it is pressed, you also have to turn off line mode (`ICANON`).
   This also disables Backspace, so the program has to handle editing itself.
1. **Inspect the terminal from another terminal**: while the program waits at its prompt, run `stty -a < /dev/pts/N` in a second terminal, where `N` is the number that `tty` prints in the first one.

## Questions to answer

* Who prints the characters when you type at a shell prompt, and when you type into `cat`?
* Why does the program print a newline after reading the password?
* Two programs have the same terminal as their standard input.
  One turns echo off.
  What does the other see?
* Why does `tcgetattr()` fail on a pipe?

## Discussion points

* **The I/O interface has more operations than read and write.**
  Each kind of channel has its own settings, and `ioctl()` is the call that accesses them.
* **If a program changes state that lasts after it exits, the program has to restore that state.**
  The kernel frees memory and closes descriptors when a program exits, but it does not reset device settings.

## References

* `man 3 termios`
* `man 2 sigaction`
* `man 4 tty`: `/dev/tty`
* `man 3 getpass`
