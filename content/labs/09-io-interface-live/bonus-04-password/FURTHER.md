# Going Further: Read a Password

Optional.

## Things to try

1. **Survive Ctrl+C**: restore the terminal from a handler for `SIGINT`, set up with `sigaction()`, and then let the program end.
   Test it from `sh`, where nobody repairs the terminal for you.
1. **Read from the terminal, whatever the standard input is**: open `/dev/tty` and use that descriptor for the prompt, the settings and the read.
   Then `echo something | ./password` still asks at the keyboard.
1. **Print a star for every character typed.**
   The driver hands over whole lines; to see each key as it is pressed, the line mode, `ICANON`, has to go too, and with it Backspace: the program now does the editing.
1. **Look at the terminal from outside**: while the program waits at its prompt, run `stty -a < /dev/pts/N` in another terminal, with the number that `tty` prints in the first.

## Questions to answer

* Who prints the letters when you type at a shell prompt, and when you type into `cat`?
* Why does the program print a newline after reading the password?
* Two programs have the same terminal as their standard input.
  One turns the echo off.
  What does the other see?
* Why does `tcgetattr()` fail on a pipe?

## Discussion points

* **Read and write are not the whole interface.**
  Every kind of channel has its own controls, and `ioctl()` is the door to them.
* **State that outlives the program has to be restored by the program.**
  Memory and descriptors are cleaned up by the kernel at exit; the settings of a device are not.

## References

* `man 3 termios`
* `man 2 sigaction`
* `man 4 tty`: `/dev/tty`
* `man 3 getpass`
