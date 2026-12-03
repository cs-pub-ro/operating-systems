# Going Further: A Hex Dump

Optional.

## Things to try

1. **Make it faster.**
   Time `./my_xxd` and `xxd` on a file of about 80 MB (`seq 1 10000000 > big.txt`), with the output sent to `/dev/null`.
   Use `time` to split the cost into `user` and `sys` time, and find out which part comes from reading and which from printing.
   Then reduce both: read a large block at a time (a multiple of 16) and print the lines from it, and build each line in a `char` array that is written with one call.
1. **Read through a stream.**
   Replace `read_full()` with `fread()` on a stream created from the descriptor with `fdopen()`.
   Count the `read()` calls again, and explain why `fread()` needs no loop around it.
1. **Add `-s offset`**, which starts the dump at a byte other than 0, like `xxd -s`.
   The printed offsets must still be the offsets in the file.
   What does the option do on a pipe?
1. **Add `-r`**, which reads a dump and writes the original bytes back.
   `./my_xxd f | ./my_xxd -r > g; cmp f g` should print nothing.
1. **Dump an executable.**
   Find the four bytes at the start of every ELF file, and the strings the program prints.

## Questions to answer

* A file on disk almost never makes `read()` return fewer bytes than requested before the end of the file.
  Why can a pipe do it, and when exactly does it happen?
* Why does the dump print the characters in a separate column, instead of printing the bytes as they are?
  What would a terminal do with the bytes of an executable?
* The offset is printed with at least 8 hex digits.
  How large can a file be before 8 digits are not enough, and what does `xxd` do then?
* In a UTF-8 text that contains `’`, the byte `0xe2` is printed as `.`, and so are the two bytes after it.
  Why three?

## References

* `man 1 xxd`
* `man 2 read`, the section on the return value
* `man 7 pipe`, I/O on pipes
