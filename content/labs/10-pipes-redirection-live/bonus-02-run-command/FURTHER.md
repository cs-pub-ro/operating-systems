# Going Further: Run a Command Without a Shell

Optional.

## Things to try

1. **Redo exercise 01 without a shell.**
   Run `gzip -c` with `run_command()` in `"w"` mode, with the compressed data in a file.
   There is no shell to do the `>`, so add a parameter: a descriptor that becomes the standard output of the command.
1. **Return a `FILE *`**: wrap the descriptor with `fdopen()`, and write `run_command_close()` to go with it.
   You then have your own `popen()` and `pclose()`.
1. **Report a command that cannot be started** from `run_command()` itself, and not only through the exit status 127.
   One way: a second pipe, with the close-on-exec flag, on which the child writes `errno` if `execvp()` fails.
1. **Use `posix_spawnp()`** in place of `fork()` and `execvp()`.
   The `dup2()` and `close()` calls become "file actions" that you describe before the call.
1. **Both directions**: write a version that returns two descriptors, and use it for exercise 04.

## Questions to answer

* `lines_run.c` puts `"--"` before the file name.
  What happens without it for a file named `-n`?
* The child of `run_command()` has all the descriptors that the caller had open, and so does the command.
  Why can that be a problem, and what is `O_CLOEXEC` for?
* Why does `wait_command()` close the descriptor before it waits?
* `system("rm " + name)` and `execlp("rm", "rm", name, NULL)`: for which names do the two differ?

## Discussion points

* **The shell interprets the whole command line.**
  If a part of the line comes from data, the shell can run that part as a command.
* **An argument array has no quoting rules.**
  Each string arrives in the command's `argv` exactly as it is.
* **`popen()` is a shortcut for a few system calls.**
  You can make the same calls yourself: `pipe()`, `fork()`, `dup2()`, `exec()` and `waitpid()`.

## References

* `man 3 exec`
* `man 3 posix_spawn`
* `man 2 pipe2`: `O_CLOEXEC`
* `man 3 system`, the *Caveats* section
