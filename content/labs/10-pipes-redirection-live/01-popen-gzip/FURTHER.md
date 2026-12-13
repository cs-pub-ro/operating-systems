# Going Further: Write a Compressed Log

Optional.

## Things to try

1. **Make the name safe for the shell.**
   Put the name between single quotes in the command line, and test with `"my log.gz"`.
   Then find a name that still breaks it.
1. **Use another filter.**
   Change the command to `sort -k 10 -n | tail -5 > slowest.txt`, to keep the five slowest requests.
   Your C code does not change, only the string does.
1. **Show the log one page at a time.**
   Use `less` as the command, with no `>`.
   This is what `git log` and `man` do when their output is a terminal.
1. **Survive a command that fails.**
   Call `signal(SIGPIPE, SIG_IGN)` at the start of `main()`, and run `./compress /no/such/directory/log.gz` again.
   Find which of your calls reports the error now.
1. **Read the file back.**
   Write a second program that prints the first three lines of `log.gz`, with `popen("zcat log.gz", "r")`.

## Questions to answer

* After `fprintf()` returns, where can the bytes of a line be?
  Name every place between your program and the file.
* Your program ends without calling `pclose()`.
  Is `log.gz` complete when the program has ended?
* Why does `pclose()` have to wait for the command?
* Could you open the command for reading and for writing at the same time with `popen()`?

## Discussion points

* **Another program can do part of your program's work.**
  You can send your output to any tool that reads its standard input.
* **A shell runs the command line as code.**
  A file name that you paste into the line can change what runs.
* **The status of `pclose()` is the only report you get.**
  The command prints its own messages, and your program does not see them.

## References

* `man 3 popen`
* `man 1 gzip`
* `man 7 pipe`: what happens when you write to a pipe that has no reader
