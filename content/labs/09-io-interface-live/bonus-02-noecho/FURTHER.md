# Going Further: Typing a Password Nobody Sees

Optional.

## Things to try

1. **Use the portable calls.**
   Rewrite `echo_off()` and `echo_restore()` with `tcgetattr()` and `tcsetattr()` from `<termios.h>`, and remove `<asm/termbits.h>`.
   Run both versions under `strace -e trace=ioctl` and compare the calls.
1. **Print a `*` for every character typed**, as many login screens do.
   With echo off and the terminal still in line mode, the program receives nothing until Enter is pressed.
   Turn off `ICANON` as well, so that `read()` returns each key as it is pressed, and handle Backspace in the program.
1. **Press Ctrl-Z at the prompt**, then `fg`.
   Is echo on or off while the program is stopped, and after it continues?
   Handle `SIGTSTP` and `SIGCONT` so that the terminal settings are correct in both states.
1. **Discard what was typed before the prompt.**
   Add a `sleep(3)` before the prompt, type some characters while the program waits, and find out where they go.
   `TCSETSF` instead of `TCSETS` discards the input that has not been read yet.
1. **Read from `/dev/tty`** instead of standard input, as `ssh` and `sudo` do, so that the password is read from the terminal even when standard input is a file or a pipe.

## Questions to answer

* Why does the kernel echo the input, and not the program that reads it?
* The handler calls `ioctl()`, then `signal()` and `raise()`, and not `printf()`.
  Why not `printf()`?
* After Ctrl-C, the program ends with the status 130 rather than 1.
  How does the shell tell the two apart, and why does it matter to a script that runs the program?
* `kill -9` leaves the terminal with echo off.
  Which other ways of ending the program can it not catch?

## References

* `man 2 ioctl`, `man 2 ioctl_tty`
* `man 3 termios`, the description of `ECHO`, `ICANON` and the second argument of `tcsetattr()`
* `man 1 stty`
* `man 7 signal-safety`
