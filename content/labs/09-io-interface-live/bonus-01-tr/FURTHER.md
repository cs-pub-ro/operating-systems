# Going Further: Translating Characters

Optional.

## Things to try

1. **Add `-d SET`**, which deletes the characters of the set instead of translating them: `./my_tr -d '\n'` joins all the lines into one.
   The output is now shorter than the input; what changes in the copy loop?
1. **Add `-s`**, which replaces a run of the same translated character with a single one: `./my_tr -s ' ' ' '` replaces several spaces with one.
   A run can start at the end of one buffer and continue at the start of the next one; test that case.
1. **Add octal escapes**, `\NNN`, so that any byte can be named: `./my_tr '\000' '\n'` turns the separators written by `find -print0` into newlines.
1. **Time it** against `tr` on a large file, and with a buffer of 1 byte instead of 64 KiB.
1. **Run `tr a-z A-Z` on a UTF-8 text** with accented letters, such as `ăâîșț`.
   Look at the bytes with `xxd`, and explain why neither `tr` nor `my_tr` changes them.

## Questions to answer

* Why does `tr` take no file names, when `cat`, `tail` and `xxd` do?
* The table has 256 entries.
  Why exactly 256, and why can it map several characters to one, but not one character to two?
* What would `tr` have to do differently to work on characters rather than on bytes?

## References

* `man 1 tr`
* `man 7 ascii`
