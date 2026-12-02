# Going Further: List a Directory

With answers.

## Things to try

1. **Sort the entries by name.**

   `readdir()` returns a pointer into a buffer that belongs to the `DIR`, and the next call may overwrite it, so each name is copied with `strdup()` into an array that grows, and the array is sorted:

   ```C
   static int by_name(const void *a, const void *b)
   {
   	return strcmp(*(char *const *) a, *(char *const *) b);
   }

   qsort(names, count, sizeof(names[0]), by_name);
   ```

   `scandir()` does the collecting and the sorting in one call.
   `ls` does not use `strcmp()`: it compares by the rules of the user's language, which is why `ls` and `sort` can disagree with this order.
1. **Show where a symbolic link points.**

   ```C
   len = readlink(path, target, sizeof(target) - 1);
   if (len >= 0) {
   	target[len] = '\0';
   	printf(" -> %s", target);
   }
   ```

   The NUL is the caller's to add.
   The target is text, stored as it was given to `ln -s`, and is not checked: a link to a file that does not exist is a perfectly good link.
1. **Show the three special bits.**

   `S_ISUID` and `S_ISGID` replace the owner's and the group's `x` with `s`, or with `S` when the `x` is not set; `S_ISVTX`, the sticky bit, replaces the others' `x` with `t`, or `T`.
   `/usr/bin/passwd` is `-rwsr-xr-x`: it runs with the identity of its owner, root, whoever starts it.
   `/tmp` is `drwxrwxrwt`: everybody may create files in it, and only the owner of a file may delete it.
1. **Add the owner and the date.**

   `getpwuid(st.st_uid)->pw_name`, with a check for `NULL`, since a file may belong to a user who no longer exists, in which case `ls` prints the number.
   `strftime(buf, sizeof(buf), "%b %e %H:%M", localtime(&st.st_mtime))` gives the date as `ls` shows it for recent files.
1. **List a tree.**

   Call the listing function again for every entry that `S_ISDIR()` says is a directory, except `.` and `..`, which lead back to where the program already is and would never end.
   `lstat()` matters twice over here: with `stat()`, a symbolic link to a directory higher up is another way never to end.

## Questions to answer

* **The size of a symbolic link is 4.
  Four of what?**
  Bytes of the path it holds: `data` is four characters.
* **A file has two hard links in the directory.
  How many lines, and how to tell they are one file?**
  Two lines, with the same mode and size.
  `st_ino` is the same for both, and `st_nlink`, the count of names the inode has, is 2; `ls -li` shows both numbers.
* **Why does `stat()` on a file you cannot read succeed?**
  It reads the inode, not the content, and for that the kernel asks for search permission on the directories of the path only.
* **What is in `st_size` for a directory?**
  The space its list of names takes, in a form that depends on the file system: a multiple of 4,096 on ext4, something else on others.
  It says nothing about the sizes of the files in it.

## Discussion points

* **The name is in the directory, everything else is in the inode.**
  That is why a file can have two names, and why renaming a huge file is instant.
* **Looking is not opening.**
  `stat()` needs no permission on the file itself.
* **Permissions on a directory are about its list.**
  Read to see the names, write to add or remove one, search to use one.

## References

* `man 3 qsort`, `man 3 scandir`
* `man 2 readlink`
* `man 3 getpwuid`, `man 3 strftime`
* `man 7 inode`
