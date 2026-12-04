# Going Further: Replace a Character, in the Same File

Optional.

## Things to try

1. **Write back only what changed.**
   A block in which no character was replaced does not need to be written, and a file with nothing to replace should not be written at all.
   Use `strace` to check that `./tr q z notes.txt notes.txt` makes no `write` call, and compare the file's modification time before and after.
1. **Use a memory mapping**: `mmap()` the file with `MAP_SHARED`, for reading and writing, and change the bytes in memory.
   There is no file pointer to manage; find out what you have to manage instead.
1. **Do it the way `sed -i` does**: write the result to a new file in the same directory, then `rename()` the new file to the old name.
   Compare the inode numbers, and check what a hard link to the file shows afterwards.
1. **Delete a character in place.**
   The file gets shorter: the remaining bytes move towards the start, and the file has to be truncated at the end.

## Questions to answer

* Two programs have `notes.txt` open when `sed -i` replaces it.
  What does each of them read afterwards?
* Why do you have to call `same_file()` before opening the output, and not right after?
* Can you tell whether two names refer to the same file by reading both and comparing their contents?
* Between your `same_file()` and your `open()`, somebody replaces the output with a symbolic link to the input.
  What happens?

## Discussion points

* **A file name and a file are different things.**
  Programs receive names, but the kernel works with inodes.
* **Changing a file in place is cheap but unsafe if interrupted; writing a new file and renaming it is safe but costs a full copy.**
  Editors, package managers and databases use the second method for any data they cannot afford to lose.

## References

* `man 2 rename`
* `man 2 mmap`, `man 2 msync`
* `man 2 ftruncate`
* `man 7 inode`
