# Bonus 02: Replace a Character, in the Same File

**Tools:** GCC, Make, tr, cmp, stat

**Directory**: `bonus-02-tr-in-place/`

## Goal

Make the program from the previous task work when the input and the output are the same file, by changing the file in place.
After this exercise you will be able to tell whether two names refer to the same file, and to read and write a file through a single descriptor.

## Background

With the previous program, `./tr a o notes.txt notes.txt` leaves an empty file: the output was opened with `O_TRUNC`, which emptied the file before the first `read()`.
The data cannot be recovered after that, so the program has to detect this case **before it opens anything for writing**.

Comparing the two names is not enough.
`notes.txt` and `./notes.txt` are the same file, and so are two hard links to it, or a symbolic link and its target.
A file is identified by its **inode**.
`stat()` fills in a `struct stat`, and two paths refer to the same file when both `st_dev` (the device) and `st_ino` (the inode number on that device) are equal.

```c
int stat(const char *pathname, struct stat *statbuf);
```

To change a file in place, open it once with `O_RDWR` and without `O_TRUNC`.
Reading and writing then share **one file pointer**, and after a `read()` the pointer is already past the block you want to write back.
`lseek()` with `SEEK_CUR` moves the pointer relative to its current position.

## Your Task

Open `tr.c` and complete the three TODOs.
`main()` is already written: it calls `same_file()`, then calls one of the other two functions.

1. **`translate_copy()`**: the case with two different files; reuse your loop from the previous task.
1. **`same_file()`**: the given version compares the names.
   Change it to compare the files.
   If the output does not exist yet, that is not an error: it is a different file.
1. **`translate_in_place()`**: read a block, change it, and write it back over the bytes it came from.

## Build & Run

```console
make
printf 'banana bandana\n' > notes.txt
./tr a o notes.txt notes.txt
cat notes.txt
```

## Check Your Work

* The program still works with two different files, as in the previous task.
* In place, the file ends up with what `tr` produces from its old content: keep a copy first, then compare the output of `tr a o < copy.txt` with the file.
* It works with every name of the file: `./tr a o notes.txt ./notes.txt`, a hard link (`ln notes.txt other.txt`), and a symbolic link (`ln -s notes.txt link.txt`).
* It works for a file larger than a block, and for a file whose size is not a multiple of the block size.
* `stat -c '%i %s' notes.txt` prints the inode number and the size; both are the same before and after the program runs.
  Run the same check before and after `sed -i 's/a/o/g' notes.txt`, and explain what `sed` does differently.
* Discuss with the teaching assistant: the power fails in the middle of your program, and in another case in the middle of `sed -i`.
  What does the file contain afterwards in each case?
