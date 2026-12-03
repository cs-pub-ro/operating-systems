# Going Further: Translating Characters

With answers.

## Things to try

1. **Add `-d SET`**, which deletes the characters of the set.

   A second table, `delete[256]`, marks the bytes to delete.
   The output is now shorter than the input, so the translation in place becomes a copy within the buffer: one index `j` reads, another index `k` writes, and only the bytes that are kept advance `k`; `write_all()` then writes `k` bytes.
   `./my_tr -d '\n' < file` joins the lines into one.
1. **Add `-s`**, which replaces a run of the same character with a single one.

   The last byte written must be kept in a variable outside the loop over buffers: a run of spaces can start at the end of one `read()` and continue at the start of the next one.
   Test it on a file with a run that crosses byte 65,536, or with a buffer of 4 bytes, which makes every run cross a buffer boundary.
1. **Add octal escapes**, `\NNN`.

   Read one to three octal digits after the backslash, in `next_char()`: `'\000'` is the byte 0.
   `find . -print0 | ./my_tr '\000' '\n'` turns the separators that `find` uses for names that may contain any character, newlines included, into newlines.
1. **Time it.**

   On 100 MB of random bytes, `my_tr` takes 0.17 s, and 0.08 s with `-O2`, the same as `tr`.
   With a 1-byte buffer, 10 MB take 5.1 s: two system calls per byte.
   With a small buffer, most of the time of a filter goes into entering and leaving the kernel, as in demo 01.
1. **Run `tr a-z A-Z` on a UTF-8 text with accented letters.**

   `ăâîșț` is `c4 83 c3 a2 c3 ae c8 99 c8 9b`: two bytes per letter, all of them from `0x80` up, none of them in `a-z`.
   Neither program changes them, because both translate bytes, and these letters are not single bytes.

## Questions to answer

* **Why does `tr` take no file names, when `cat`, `tail` and `xxd` do?**
  Because it does not need them: a program that reads standard input can read any file through `<`, and the output of any program through `|`.
  `tr` was written as a filter, and POSIX still specifies it with no file operands.
* **The table has 256 entries. Why exactly 256, and why can it map several characters to one, but not one character to two?**
  A byte has 8 bits, so 256 values, and each value needs an entry.
  Several entries can hold the same value, which maps several characters to one; each entry holds one byte, so no byte can be replaced with two.
* **What would `tr` have to do differently to work on characters rather than on bytes?**
  It would have to decode the input into characters (`mbrtowc()` in the user's locale), including a character split between two `read()` calls.
  It would have to translate through a map instead of an array of 256 entries, because there are over a million code points.
  It would have to encode the result again, which can have a different number of bytes than the input, so it could no longer translate in place.
  GNU `tr` does none of this: its manual says that it fully supports only single-byte characters.

## References

* `man 1 tr`, `-d`, `-s` and the escapes
* `man 1 find`, `-print0`
* `man 3 mbrtowc`
