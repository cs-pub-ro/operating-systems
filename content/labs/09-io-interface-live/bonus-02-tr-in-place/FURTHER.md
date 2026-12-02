# Going Further: Replace a Character, in the Same File

Optional.

## Things to try

1. **Write back only what changed.**
   A block in which no character was replaced does not have to be written, and a file with nothing to replace should not be written to at all.
   Check with `strace` that `./tr q z notes.txt notes.txt` makes no `write` call, and look at the modification time of the file before and after.
1. **Do it with a mapping**: `mmap()` the file with `MAP_SHARED`, for reading and writing, and change the bytes in memory.
   There is no file pointer to manage; find out what there is to manage instead.
1. **Do it the way `sed -i` does**: write the result to a new file next to the old one, then `rename()` the new file over the old name.
   Compare inode numbers, and what a hard link to the file shows afterwards.
1. **Delete a character in place.**
   The file gets shorter: the bytes that stay move towards the start, and the file has to be cut at the end.

## Questions to answer

* Two programs have `notes.txt` open when `sed -i` replaces it.
  What does each of them read afterwards?
* Why does `same_file()` have to be asked before the output is opened, and not right after?
* Can a file be compared with itself by reading both and comparing the content?
* Between your `same_file()` and your `open()`, somebody replaces the output with a symbolic link to the input.
  What happens?

## Discussion points

* **A name is not a file.**
  Programs are given names, and the kernel works with inodes.
* **In place is cheap and fragile; replace is safe and costs a copy.**
  Editors, package managers and databases choose replace for anything they cannot afford to lose.

## References

* `man 2 rename`
* `man 2 mmap`, `man 2 msync`
* `man 2 ftruncate`
* `man 7 inode`
