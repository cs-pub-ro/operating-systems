# Going Further: Keep Everything a Command Prints

With answers.

## Things to try

1. **Append**: add an option that keeps what is in the file, as `&>>` does.
   Then run the two-`open()` version from the checks with `O_APPEND` on both, and look at the file.

   `O_APPEND` in the place of `O_TRUNC`.
   With the file opened twice and `O_APPEND` on both, the file is whole: each `write()` goes to the end of the file as it is at that moment, whatever the file pointer of that descriptor says.
   That is how several processes write to one log file without sharing a descriptor.
1. **Two files**: `./redirect2 out.log err.log command`, as `> out.log 2> err.log` does.

   Two `open()` calls, on two different files, and one `dup2()` for each.
   Here two open files is right: they are two files.
1. **Redirect the input as well**: take the standard input of the command from a file, as `<` does.
   Which descriptor do you replace, and with which `open()` flags?

   Descriptor 0, with `open(path, O_RDONLY)` and `dup2(fd, STDIN_FILENO)`.
   The command reads the file when it reads its standard input.
1. **Add a line of your own to the log** before the command starts, with the name of the command and the time.
   Write it in the child, after the `dup2()` calls, and see where it lands in the file compared with the output of the command.

   The line written with `fprintf(stdout, ...)` in the child, after the `dup2()` calls, never reaches the file: it is in the buffer of the C library, and `execvp()` replaces the memory of the process, buffer included.
   It needs `fflush(stdout)` before `execvp()`, or `dprintf(STDOUT_FILENO, ...)`, which writes at once.
1. **Do it without `fork()`**: call `open()`, `dup2()` and `execvp()` in the same process.
   What can the program no longer do?

   It works: the process redirects its own descriptors and becomes the command.
   What is lost is everything after the command: the launcher cannot wait for it, report how it ended or how long it took, or clean up.
   The `nohup` bonus is this shape.

## Questions to answer

* The shell accepts `command > file 2>&1` and `command 2>&1 > file`.
  Write the `dup2()` calls for each, in order, and say where the errors go in each case.

  **Answer:** `> file 2>&1` is `dup2(fd, 1)` then `dup2(1, 2)`: both go to the file.
  `2>&1 > file` is `dup2(1, 2)` then `dup2(fd, 1)`: descriptor 2 becomes a copy of what 1 was at that moment, the terminal, and only then does 1 move to the file.
  The errors stay on the terminal.
  Redirections are done left to right, and `dup2()` copies where a descriptor leads now, not a link to the descriptor.

* After `dup2(fd, 1)` and `close(fd)`, is the file closed?

  **Answer:** No.
  The open file is closed when its last descriptor is closed, and descriptor 1 still leads to it.

* Why is the redirection done between `fork()` and `exec()`, and not before `fork()`?

  **Answer:** Before `fork()`, the parent would be redirected too, and would have to undo it afterwards.
  After `exec()` is too late: the code running is the command's.
  Between the two, the code is still ours and the process is already the command's.

* The message of `perror()` for a command that does not exist went to the file.
  Is that what you want?

  **Answer:** It is what the shell does, and it is what a log is for: the reason a job did not start is in the job's log.
  The cost is that somebody watching the terminal sees nothing; a launcher can keep a copy of the original descriptor 2, with `dup()`, to report its own errors there.

## Discussion points

* **The command does not know it was redirected.**
  It writes to 1 and 2 as always, so redirection works for every program, with no change in the program.
* **A descriptor and an open file are two things.**
  `dup2()` makes a second descriptor for the same open file; `open()` makes a new open file.
* **The file pointer belongs to the open file.**
  Session 09 met it with threads that share a descriptor; here two descriptors, or two processes, share one.

## References

* `man 2 dup2`
* `man 2 open`: `O_APPEND`
* `man 1 bash`, the section *REDIRECTION*
