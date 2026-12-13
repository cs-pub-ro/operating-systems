# Going Further: Keep Everything a Command Prints

Optional.

## Things to try

1. **Append**: add an option that keeps what is in the file, as `&>>` does.
   Then run the two-`open()` version from the checks with `O_APPEND` on both, and look at the file.
1. **Two files**: `./redirect2 out.log err.log command`, as `> out.log 2> err.log` does.
1. **Redirect the input as well**: take the standard input of the command from a file, as `<` does.
   Which descriptor do you replace, and with which `open()` flags?
1. **Add a line of your own to the log** before the command starts, with the name of the command and the time.
   Write it in the child, after the `dup2()` calls, and see where it lands in the file compared with the output of the command.
1. **Do it without `fork()`**: call `open()`, `dup2()` and `execvp()` in the same process.
   What can the program no longer do?

## Questions to answer

* The shell accepts `command > file 2>&1` and `command 2>&1 > file`.
  Write the `dup2()` calls for each, in order, and say where the errors go in each case.
* After `dup2(fd, 1)` and `close(fd)`, is the file closed?
* Why is the redirection done between `fork()` and `exec()`, and not before `fork()`?
* The message of `perror()` for a command that does not exist went to the file.
  Is that what you want?

## Discussion points

* **The command does not know it was redirected.**
  It writes to 1 and 2 as always, so redirection works for every program, with no change in the program.
* **A descriptor and an open file are two things.**
  `dup2()` makes a second descriptor for the same open file; `open()` makes a new open file.

## References

* `man 2 dup2`
* `man 2 open`: `O_APPEND`
* `man 1 bash`, the section *REDIRECTION*
