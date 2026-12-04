# Going Further: List a Directory

Optional.

## Things to try

1. **Sort the entries by name**, as `ls` does: collect them first, then sort them with `qsort()`.
   You have to copy the names; find out why keeping the pointers returned by `readdir()` is not enough.
1. **Show where a symbolic link points**, as `ls -l` does: `link -> data`.
   `readlink()` reads the contents of a link, and does not end them with a NUL.
1. **Show the three special bits**: set-user-ID, set-group-ID and sticky.
   Look at `ls -l /usr/bin/passwd` and `ls -ld /tmp` to see where `ls` shows them.
1. **Add the owner and the date**: `getpwuid()` converts `st_uid` into a name, and `strftime()` converts `st_mtime` into text.
1. **List a directory tree**: for every entry that is a directory, list its contents too.
   Every directory has two entries that you must not follow.

## Questions to answer

* The size of a symbolic link is 4.
  What does the 4 count?
* A file has two hard links in the directory you list.
  How many lines does your program print for it, and how could you tell that they are the same file?
* Why does `stat()` succeed on a file you cannot read?
* What is in `st_size` for a directory?

## Discussion points

* **The name is stored in the directory; everything else is stored in the inode.**
  This is why a file can have two names, and why renaming a huge file is instant.
* **Getting information about a file does not require opening it.**
  `stat()` needs no permission on the file itself.

## References

* `man 3 qsort`, `man 3 scandir`
* `man 2 readlink`
* `man 3 getpwuid`, `man 3 strftime`
* `man 7 inode`
