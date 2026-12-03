# Going Further: The Last Lines of a File

With answers.

## Things to try

1. **Use `pread()` instead of `lseek()` and `read()`.**

   `pread(fd, block, len, pos)` reads `len` bytes at `pos` and does not change the offset of the file: one call per block instead of two.
   For 10 lines it saves one call; for `-n 1000000` on a 79 MB file, which reads 1,954 blocks, it saves 1,954 of the 5,866 calls to `read()` and `lseek()`.
   `pread()` can return fewer bytes than requested, as `read()` can, so it still needs a loop.
1. **Use less memory for a pipe.**

   `seq 1 100000000 | ./my_tail` keeps all 889 MB, and uses 868 MB of memory for it.
   The data before the N-th newline from the end of what has been read so far can never be printed, and can be removed.
   After each `read()`, count the newlines in the buffer from its end, and if there are more than N, move the end of the buffer to its start with `memmove()`.
   The buffer then stays at the size of N lines plus one read; GNU `tail` uses 1.8 MB for this input.
1. **Add `-c N`**, which prints the last N bytes.

   On a file: `lseek(fd, -N, SEEK_END)`, or offset 0 if the file is shorter, which `lseek()` reports with `EINVAL`; then the copy.
   On a pipe: a ring buffer of N bytes, overwritten as the input is read, and printed from its oldest byte at the end.
1. **Add `-f`**, which follows a file that another program appends to.

   After the copy, `read()` returns 0: the end of the file at that moment.
   When another process appends to the file, its size increases, and the next `read()` at the same offset returns the new bytes.
   The simplest `-f` is therefore a loop of `read()` calls, with `sleep(1)` whenever `read()` returns 0.
   GNU `tail -f` waits with `inotify` instead, and the kernel wakes it up when the file is written.
   On a pipe, `-f` has no use: `read()` already waits for more data, and returns 0 only when the writer has closed the pipe.
1. **Time it.**

   On a file that can be seeked, `my_tail` and `tail` both take no measurable time for `-n 10`, whatever the size of the file, and 0.01 to 0.02 s for `-n 1000000` on 79 MB.
   Through `cat`, both read everything: 0.12 to 0.13 s for 79 MB, the time it takes to pass the data through the pipe.

## Questions to answer

* **Why is the newline at the end of the file not counted, and what goes wrong if it is?**
  It ends the last line; there is no line after it.
  If it is counted, the count is off by one: `-n 2` on `1\n2\n3\n` prints only `3`, and `-n 1` prints nothing.
* **`./my_tail < big.txt` can be seeked, and `cat big.txt | ./my_tail` cannot. What is different about descriptor 0?**
  With `<`, the shell opens `big.txt` and makes it descriptor 0 of the program: descriptor 0 refers to the file, with its size and its offset.
  With `|`, descriptor 0 is the read end of a pipe, and the file is open in `cat`, not in `my_tail`.
  `ls -l /proc/self/fd/0` shows the file in the first case and `pipe:[...]` in the second.
* **What does `lseek()` return on `/dev/null`, and on a terminal?**
  0 on `/dev/null`, which accepts any offset and is always empty, and `ESPIPE` on a terminal.
  Files have a size; a device can report a size, as `/dev/null` does, or refuse to, as a terminal does, and `my_tail` acts on the result it gets.
* **Why does the kernel not know the size of `/proc/self/status`?**
  The file has no stored contents: the kernel generates them when the file is read, from the current state of the process, and their length depends on that state.
  `stat` reports 0, and `lseek()` to the end fails with `EINVAL`, which is why `my_tail` handles `EINVAL` like `ESPIPE` and reads the file to its end.

## References

* `man 2 pread`, `man 2 lseek`
* `man 3 memmove`
* `man 7 inotify`
* `man 5 proc`
