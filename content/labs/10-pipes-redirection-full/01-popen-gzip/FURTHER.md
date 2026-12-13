# Going Further: Write a Compressed Log

With answers.

## Things to try

1. **Make the name safe for the shell.**
   Put the name between single quotes in the command line, and test with `"my log.gz"`.
   Then find a name that still breaks it.

   `"gzip -c > '%s'"` keeps a name with spaces, `;` or `$` in one piece: between single quotes the shell gives no character a meaning.
   The name that breaks it has a single quote in it, such as `it's.gz`: the quote ends the quoted part.
   A correct version replaces every `'` in the name with `'\''` before building the line, and code that does this is easy to get wrong.
   The last bonus avoids the problem by not using a shell.
1. **Use another filter.**
   Change the command to `sort -k 10 -n | tail -5 > slowest.txt`, to keep the five slowest requests.
   Your C code does not change, only the string does.

   Only the string changes, to `sort -k 10 -n | tail -5 > slowest.txt`.
   The shell that `popen()` starts builds the whole pipeline: two more processes and a second pipe, none of them in the C code.
   `sort` prints nothing until its input ends, so all the output appears at `pclose()`.
1. **Show the log one page at a time.**
   Use `less` as the command, with no `>`.
   This is what `git log` and `man` do when their output is a terminal.

   `popen("less", "w")`.
   `less` reads the text from its standard input, which is the pipe, and the keys from the terminal, which it opens by itself as `/dev/tty`.
   `pclose()` returns when the user quits `less`.
   If the user quits before the end of the log, the program gets `SIGPIPE`, which is what happens to `git log` too.
1. **Survive a command that fails.**
   Call `signal(SIGPIPE, SIG_IGN)` at the start of `main()`, and run `./compress /no/such/directory/log.gz` again.
   Find which of your calls reports the error now.

   With `SIGPIPE` ignored, a `write()` to a pipe with no reader fails with the error `EPIPE` and the program is not ended.
   The failure shows up in `write_log()`, when `fprintf()` flushes a full buffer: the program prints `write_log: Broken pipe`, then `pclose()` returns the status of the shell and the program prints `the command failed`.
   The exit status is 255 and not 141.
1. **Read the file back.**
   Write a second program that prints the first three lines of `log.gz`, with `popen("zcat log.gz", "r")`.

   ```C
   in = popen("zcat log.gz", "r");
   for (i = 0; i < 3 && fgets(line, sizeof(line), in) != NULL; i++)
   	fputs(line, stdout);
   pclose(in);
   ```

   `zcat` is still writing when the program stops reading; `pclose()` closes the pipe, and `zcat` is ended by `SIGPIPE`.
   The status that `pclose()` returns says so, and here that is not an error.

## Questions to answer

* After `fprintf()` returns, where can the bytes of a line be?
  Name every place between your program and the file.

  **Answer:** In the buffer of the `FILE`, in the memory of the program; in the pipe, in the kernel; in the input buffer of `gzip`; inside the compressor, waiting for the block to be complete; in the kernel's cache of the file; on the disk.

* Your program ends without calling `pclose()`.
  Is `log.gz` complete when the program has ended?

  **Answer:** Not necessarily.
  `exit()` flushes the buffer of the `FILE` and closes the pipe, so `gzip` gets all the data and the end of it, but the program does not wait: `gzip` finishes a moment after the program has ended.
  A script that runs `./compress log.gz && cp log.gz backup/` can copy a file that is not finished.

* Why does `pclose()` have to wait for the command?

  **Answer:** So that, when it returns, the output of the command is complete and its status is known.
  It also collects the child; without the wait, the child stays as a zombie until the program ends.

* Could you open the command for reading and for writing at the same time with `popen()`?

  **Answer:** No.
  A pipe carries data one way, and `popen()` gives one pipe: `"r"` or `"w"`.
  Two directions take two pipes, which is exercise 04.

## Discussion points

* **Another program can do part of your program's work.**
  You can send your output to any tool that reads its standard input.
* **A shell runs the command line as code.**
  A file name that you paste into the line can change what runs.
* **The status of `pclose()` is the only report you get.**
  The command prints its own messages, and your program does not see them.
* **Compression is a filter, like any other.**
  The same code writes to `sort`, to a pager or to `ssh host 'cat > file'` with only the string changed.

## References

* `man 3 popen`
* `man 1 gzip`
* `man 7 pipe`: what happens when you write to a pipe that has no reader
