# Going Further: Keep a Command Running After You Leave

Optional.

## Things to try

1. **Take care of the standard input.**
   A command that reads from a terminal that is gone gets an error.
   If the standard input is a terminal, the real `nohup` replaces it with `/dev/null`.
1. **Fall back to the home directory.**
   If `nohup.out` cannot be created in the current directory, the real `nohup` uses `$HOME/nohup.out`.
1. **Test it for real.**
   Open a second terminal, run `./nohup sleep 300 &` in it, close the window, and look for `sleep` with `ps -e` from the first terminal.
   Do the same without your program.
1. **Look at the session.**
   Run `ps -o pid,ppid,sid,tty,cmd` before and after the terminal is closed, and see what changes for the command.
   Then read about `setsid`.

## Questions to answer

* Why does `nohup` not use `fork()`?
* A handler function set with `signal(SIGHUP, handler)` does not survive `exec()`, and `SIG_IGN` does.
  Why can a handler not survive?
* What happens to the output of the command if `nohup.out` is opened without `O_APPEND` and two commands are started with your program?
* A program started with your `nohup` calls `signal(SIGHUP, SIG_DFL)`.
  What happens when the terminal closes?

## Discussion points

* **Some programs only prepare the process for another program.**
  `nohup`, `nice`, `env`, `sudo` and `time` change something about the process, then call `exec()`.
* **A program should behave differently for a terminal and for a file.**
  `ls` prints in columns and in colour only on a terminal, and `isatty()` is how it knows.

## References

* `man 1 nohup`
* `man 2 signal`, `man 7 signal`
* `man 3 isatty`
