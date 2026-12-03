# Going Further: A Hex Dump

With answers.

## Things to try

1. **Make it faster.**

   On a file of 79 MB, `my_xxd` takes 8.2 s, of which 6.7 s are `user` time and 1.5 s `sys` time; `xxd` takes 1.24 s.
   The `sys` time comes from reading: 4.9 million `read()` calls of 16 bytes.
   The `user` time comes from printing: about forty calls to `printf()` and `putchar()` per line, each of which locks `stdout`, and each `printf()` parses its format string.
   Building with `-O2` changes little, 7.1 s, because the time is spent in the C library, which is already optimised.

   To reduce both costs, read 64 KiB at a time (4,096 lines), and build the lines of each block in a `char` array with a table of the 16 hex digits, `"0123456789abcdef"[byte >> 4]` and `[byte & 15]`, then write the array with one `write()` per block.
   That version takes 0.26 s, with 1,206 reads and 1,204 writes, which is faster than `xxd`.
   The 64 KiB read must still use `read_full()`, otherwise a pipe returns short blocks, and the lines must be cut from the block, not from each `read()`.
1. **Read through a stream.**

   Use `FILE *f = fdopen(fd, "rb");` and `n = fread(buf, 1, 16, f)` instead of `read_full()`.
   The output is the same, also through a pipe, and the program makes 19,262 reads of 4,096 bytes: the stream fills its buffer with one read and returns 16 bytes from it at each call.
   `fread()` needs no loop around it because it already loops: it returns fewer bytes than requested only at the end of the input or on an error, not when a pipe has fewer bytes available.
   The time drops to 6.0 s; the cost of printing stays the same.
1. **Add `-s offset`**, which starts the dump at another byte.

   Call `lseek(fd, offset, SEEK_SET)` once, and start the printed offset at `offset` instead of 0.
   On a pipe, `lseek()` fails with `ESPIPE`, and the only way to skip the first bytes is to read and discard them; `strace` shows `xxd -s 10` doing this, with an `lseek()` that fails followed by a `read()`.
   A negative offset, counted from the end, is impossible on a pipe: `xxd -s -10` prints `Sorry, cannot seek.`
1. **Add `-r`**, which reads a dump and writes the original bytes back.

   For every line, parse the offset up to the colon, then the hex digits of the 16 groups, in columns 10 to 49, and ignore the characters column, which can contain any character, including hex digits.
   Call `lseek()` to the offset of the line before writing its bytes, as `xxd -r` does; the dump of a file with a hole then recreates the hole.
1. **Dump an executable.**

   The first line of every ELF file is `7f45 4c46`, `.ELF`.
   The strings the program prints are stored in the file unchanged: `Usage: %s [file]` is in the characters column at byte 8,212 (`grep -abo 'Usage' my_xxd` gives the position), and `strings my_xxd` prints all of them without the rest of the dump.

## Questions to answer

* **A file on disk almost never makes `read()` return fewer bytes than requested before its end.
  Why can a pipe, and when exactly does it?**
  All the bytes of a file exist when `read()` is called, and the kernel copies as many as were requested.
  A pipe holds only the bytes written so far: `read()` waits while the pipe is empty, and returns as soon as the pipe holds any bytes, however many there are.
  A read is short whenever the reader has consumed all the bytes the writer has written so far.
* **Why does the dump print the characters in a separate column, instead of printing the bytes as they are?**
  Because most bytes do not print, and some of them are commands to the terminal: `0x07` rings the bell, and `0x1b` starts an escape sequence that moves the cursor, changes colours or clears the screen.
  Running `cat` on an executable in a terminal can leave the terminal unusable until `reset`; the dump prints only characters that are displayed as themselves.
* **The offset has at least 8 hex digits. How large can a file be before that is not enough?**
  8 hex digits are 32 bits, which covers 4 GiB.
  Past that, `%08llx` prints more digits, as `xxd` does: `xxd` shows `140000000:` for the byte at 5 GiB, and the lines are one column wider.
* **In a UTF-8 text, `’` is printed as three dots. Why three?**
  It is the character U+2019, which UTF-8 encodes in three bytes, `e2 80 99`.
  None of the three is printable ASCII, so each is printed as a dot.
  Every character outside ASCII takes two to four bytes in UTF-8.

## References

* `man 1 xxd`, the options `-s` and `-r`
* `man 3 fdopen`, `man 3 fread`
* `man 7 utf-8`
* `man 1 strings`
* `man 4 console_codes`, what the bytes below `0x20` do to a terminal
