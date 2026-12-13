# Going Further: Keep a Command Running After You Leave

With answers.

## Things to try

1. **Take care of the standard input.**
   A command that reads from a terminal that is gone gets an error.
   If the standard input is a terminal, the real `nohup` replaces it with `/dev/null`.

   `if (isatty(STDIN_FILENO))`, then `open("/dev/null", O_WRONLY)` and `dup2()` onto 0.
   Opened for writing on purpose: a command that tries to read gets an error at once and does not sit waiting on a terminal that is gone.
1. **Fall back to the home directory.**
   If `nohup.out` cannot be created in the current directory, the real `nohup` uses `$HOME/nohup.out`.

   If the first `open()` fails, build the path from `getenv("HOME")` and try again; only then give up, with status 127.
   The message printed says which file was used.
1. **Test it for real.**
   Open a second terminal, run `./nohup sleep 300 &` in it, close the window, and look for `sleep` with `ps -e` from the first terminal.
   Do the same without your program.

   With the terminal window closed, `ps -e` from the other terminal shows the `sleep` started through `./nohup`, with `?` in the TTY column, and does not show the plain one.
1. **Look at the session.**
   Run `ps -o pid,ppid,sid,tty,cmd` before and after the terminal is closed, and see what changes for the command.
   Then read about `setsid`.

   The command keeps its process ID and its session ID, and the TTY column changes to `?`: the session has lost its controlling terminal.
   `setsid command` starts the command in a new session with no controlling terminal from the beginning, so no `SIGHUP` is ever sent to it; `nohup` leaves it in the session and makes it deaf to the signal.

## Questions to answer

* Why does `nohup` not use `fork()`?

  **Answer:** It has nothing to do after the command starts.
  Without `fork()` the command has the process ID that the shell knows, so `kill %1`, `wait` and the exit status all refer to the command itself.

* A handler function set with `signal(SIGHUP, handler)` does not survive `exec()`, and `SIG_IGN` does.
  Why can a handler not survive?

  **Answer:** A handler is an address in the code of the program, and `exec()` replaces the code.
  The address would point into another program.
  `SIG_IGN` and `SIG_DFL` are not addresses of code, so they can be kept; `exec()` keeps `SIG_IGN` and resets handlers to `SIG_DFL`.

* What happens to the output of the command if `nohup.out` is opened without `O_APPEND` and two commands are started with your program?

  **Answer:** Each open file has its own pointer, starting at 0, so the two commands write over each other, as in the two-`open()` check of exercise 03.
  With `O_APPEND` each `write()` goes to the end.

* A program started with your `nohup` calls `signal(SIGHUP, SIG_DFL)`.
  What happens when the terminal closes?

  **Answer:** It is ended.
  Ignoring was a setting, and the program changed it back.
  `nohup` can only set the starting state.

## Discussion points

* **Some programs only prepare the process for another program.**
  `nohup`, `nice`, `env`, `sudo` and `time` change something about the process, then call `exec()`.
* **A program should behave differently for a terminal and for a file.**
  `ls` prints in columns and in colour only on a terminal, and `isatty()` is how it knows.
* **What survives `exec()`**: the process ID, the descriptor table, the current directory, the ignored signals, the environment.
  That list is what a wrapper program can set up for another.

## References

* `man 1 nohup`
* `man 2 signal`, `man 7 signal`
* `man 3 isatty`
