# Going Further: Replace a Character, in the Same File

With answers.

## Things to try

1. **Write back only what changed.**

   Have `translate()` return the number of characters it replaced, and skip the `lseek()` and the write when it is 0.
   The file pointer is already at the next block after the `read()`, so skipping both is all it takes.
   With nothing to replace, the trace shows reads only, and the modification time of the file stays as it was: `write()` is what updates it.
   For a large file with few matches most blocks are never written, which also spares the disk.
1. **Do it with a mapping.**

   ```C
   fd = open(path, O_RDWR);
   fstat(fd, &st);
   text = mmap(NULL, st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
   translate(text, st.st_size, from, to);
   munmap(text, st.st_size);
   ```

   The loop over blocks is gone; `translate()` is called once on the whole file.
   What is left to manage is the length, which must not be 0, and the moment the changes reach the disk: `msync()` asks for it, and otherwise the kernel writes the changed pages when it chooses.
   Only pages that were written to are written back, so the first item comes for free, a page at a time.
1. **Do it the way `sed -i` does.**

   Open a new file, `notes.txt.tmp`, write the result there with the two-file function, and `rename("notes.txt.tmp", "notes.txt")`.
   The inode number changes; a hard link made before still shows the old content, because it still names the old inode.
   The permissions of the new file have to be copied from the old one, or they silently become the defaults.
1. **Delete a character in place.**

   Two positions in one file, a read position and a write position that falls behind it; `pread()` and `pwrite()` with two offsets kept in variables are clearer than one file pointer moved back and forth.
   At the end, `ftruncate(fd, write_position)` cuts off what is left of the old content.
   Writing never overtakes reading, because the output is never longer than the input, and that is the condition for doing this in place at all.

## Questions to answer

* **Two programs have `notes.txt` open when `sed -i` replaces it.
  What does each read afterwards?**
  The old content.
  Their descriptors lead to the old inode, which exists as long as somebody has it open, although no name leads to it any more.
  A program that opens the name again gets the new file.
* **Why must `same_file()` be asked before the output is opened?**
  Opening the output with `O_TRUNC` is the destructive step.
  After it, the answer can only explain the loss.
* **Can a file be compared with itself by reading both and comparing the content?**
  No: two different files can hold the same bytes, and should then be treated as two files.
  Identity is the inode, not the content.
* **Between `same_file()` and `open()`, the output is replaced by a symbolic link to the input.**
  The check said "different", the open follows the link and empties the input.
  A check on a path and a later use of the path are two steps, and the path can change in between: a TOCTOU, as in session 08.
  Checking the descriptors after opening, with `fstat()`, and opening without `O_TRUNC` until the check has passed, closes the gap.

## Discussion points

* **A name is not a file.**
  Programs are given names, and the kernel works with inodes.
* **In place is cheap and fragile; replace is safe and costs a copy.**
  Editors, package managers and databases choose replace for anything they cannot afford to lose.
* **`rename()` is the one step that is all or nothing.**
  Everything before it can be redone.

## References

* `man 2 rename`
* `man 2 mmap`, `man 2 msync`
* `man 2 ftruncate`
* `man 7 inode`
