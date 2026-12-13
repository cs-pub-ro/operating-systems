# Going Further: Run a Command Without a Shell

With answers.

## Things to try

1. **Redo exercise 01 without a shell.**
   Run `gzip -c` with `run_command()` in `"w"` mode, with the compressed data in a file.
   There is no shell to do the `>`, so add a parameter: a descriptor that becomes the standard output of the command.

   `int run_command_to(char *const argv[], int out_fd, pid_t *pid)`: in the child, after the pipe is put on descriptor 0, `dup2(out_fd, STDOUT_FILENO)`.
   The caller opens `log.gz` with `open()`, as in exercise 03, passes the descriptor, and closes its own copy afterwards.
   The name of the file is never seen by a shell, so any name works.
1. **Return a `FILE *`**: wrap the descriptor with `fdopen()`, and write `run_command_close()` to go with it.
   You then have your own `popen()` and `pclose()`.

   `fdopen(fd, mode)` on the descriptor that `run_command()` returned.
   The closing function calls `fclose()`, which flushes, and then `waitpid()`.
   The process ID has to be kept somewhere: in a small structure that holds the `FILE *` and the `pid_t`, which is what the C library does inside `popen()`.
1. **Report a command that cannot be started** from `run_command()` itself, and not only through the exit status 127.
   One way: a second pipe, with the close-on-exec flag, on which the child writes `errno` if `execvp()` fails.

   A second pipe, created with `pipe2(fds, O_CLOEXEC)`.
   The child writes `errno` to it if `execvp()` fails.
   The parent reads from it before returning: if `exec()` worked, the write end was closed by the kernel at that moment and `read()` returns 0; if it failed, `read()` returns the error number, and the parent collects the child and returns -1 with `errno` set.
   This is how `posix_spawn()` and Python's `subprocess` report a command that does not exist.
1. **Use `posix_spawnp()`** in place of `fork()` and `execvp()`.
   The `dup2()` and `close()` calls become "file actions" that you describe before the call.

   `posix_spawn_file_actions_adddup2()` and `posix_spawn_file_actions_addclose()` describe the child's side, and `posix_spawnp()` starts the command.
   There is no code that runs in the child, so there is no failed-`exec()` branch to get wrong, and the call reports a command that could not be started.
1. **Both directions**: write a version that returns two descriptors, and use it for exercise 04.

   Two pipes and two descriptors returned through pointers; the body is TODO 3 of exercise 04.
   Each descriptor needs its own closing order: the write end first, then the read end, then the wait.

## Questions to answer

* `lines_run.c` puts `"--"` before the file name.
  What happens without it for a file named `-n`?

  **Answer:** `wc` takes `-n` as an option and not as a file name, and reports an invalid option.
  The array protects the name from the shell; `--` protects it from the command.

* The child of `run_command()` has all the descriptors that the caller had open, and so does the command.
  Why can that be a problem, and what is `O_CLOEXEC` for?

  **Answer:** The command can read or write files that it was never meant to see, and a pipe end that leaks into a long-running command keeps a reader waiting, as in exercise 04.
  `O_CLOEXEC`, set when a descriptor is created, makes the kernel close it at `exec()`; the three standard descriptors are left without it on purpose.

* Why does `wait_command()` close the descriptor before it waits?

  **Answer:** In `"w"` mode the command reads until its input ends, and the input ends at the `close()`.
  Waiting first would wait for ever.

* `system("rm " + name)` and `execlp("rm", "rm", name, NULL)`: for which names do the two differ?

  **Answer:** For every name with a character that the shell gives meaning to: a space, `*`, `;`, `$`, a quote, a newline.
  `rm` with the name `a b` removes one file through `execlp()` and tries to remove two through `system()`; with `; rm -rf ~` in the name, the difference is larger.

## Discussion points

* **The shell interprets the whole command line.**
  If a part of the line comes from data, the shell can run that part as a command.
* **An argument array has no quoting rules.**
  Each string arrives in the command's `argv` exactly as it is.
* **`popen()` is a shortcut for a few system calls.**
  You can make the same calls yourself: `pipe()`, `fork()`, `dup2()`, `exec()` and `waitpid()`.
* **The string is easier to write, and the array is safer.**
  Use the array whenever a part of the command comes from data.

## References

* `man 3 exec`
* `man 3 posix_spawn`
* `man 2 pipe2`: `O_CLOEXEC`
* `man 3 system`, the *Caveats* section
