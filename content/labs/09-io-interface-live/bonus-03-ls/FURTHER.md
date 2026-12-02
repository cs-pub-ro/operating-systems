# Going Further: List a Directory

Optional.

## Things to try

1. **Sort the entries by name**, as `ls` does: collect them first, then `qsort()`.
   The names have to be copied; find out why keeping the pointers that `readdir()` returned is not enough.
1. **Show where a symbolic link points**, as `ls -l` does: `link -> data`.
   `readlink()` reads the text of a link, and does not end it with a NUL.
1. **Show the three special bits**: set-user-ID, set-group-ID and sticky.
   Look at `ls -l /usr/bin/passwd` and `ls -ld /tmp` for where they appear.
1. **Add the owner and the date**: `getpwuid()` turns `st_uid` into a name, and `strftime()` turns `st_mtime` into text.
1. **List a tree**: for every entry that is a directory, list it too.
   Two entries of every directory must not be followed.

## Questions to answer

* The size of a symbolic link is 4.
  Four of what?
* A file has two hard links in the directory you list.
  How many lines does your program print for it, and how could you tell they are one file?
* Why does `stat()` on a file you cannot read succeed?
* What is in `st_size` for a directory?

## Discussion points

* **The name is in the directory, everything else is in the inode.**
  That is why a file can have two names, and why renaming a huge file is instant.
* **Looking is not opening.**
  `stat()` needs no permission on the file itself.

## References

* `man 3 qsort`, `man 3 scandir`
* `man 2 readlink`
* `man 3 getpwuid`, `man 3 strftime`
* `man 7 inode`
