# Bonus 02: Replace a Character, in the Same File

**Tools:** GCC, Make, tr, cmp, stat

**Directory**: `bonus-02-tr-in-place/`

## Goal

Make the program of the previous task work when its input and its output are the same file: change the file where it lies.
Afterwards you will be able to tell whether two names are one file, and to read and write a file through one descriptor.

## Background

`./tr a o notes.txt notes.txt` with the previous program leaves an empty file: the output was opened with `O_TRUNC`, which emptied it before the first `read()`.
Nothing can be done about it afterwards, so the program has to know **before it opens anything for writing**.

Comparing the two names is not enough.
`notes.txt` and `./notes.txt` are one file; so are two hard links to it, and so is a symbolic link and what it points to.
What makes a file that file is its **inode**: `stat()` fills a `struct stat`, and two paths lead to one file when both `st_dev`, the device, and `st_ino`, the number of the inode on it, are equal.

```c
int stat(const char *pathname, struct stat *statbuf);
```

To change a file in place, open it once with `O_RDWR` and no `O_TRUNC`.
There is then **one file pointer** for reading and for writing, and a `read()` has just moved it past the block that is to be written back.
`lseek()` with `SEEK_CUR` moves it relative to where it is.

## Your Task

Open `tr.c` and complete the three TODOs.
`main()` is written: it asks `same_file()`, and calls one of the other two functions.

1. **`translate_copy()`** — the two-file case; bring your loop from the previous task.
1. **`same_file()`** — as given, it compares the names.
   Compare the files.
   An output that does not exist yet is not an error: it is a different file.
1. **`translate_in_place()`** — a block in, changed, and written over the bytes it came from.

## Build & Run

```console
make
printf 'banana bandana\n' > notes.txt
./tr a o notes.txt notes.txt
cat notes.txt
```

## Check Your Work

* Two different files still work as in the previous task.
* In place, the file holds what `tr` makes of its old content: keep a copy first, and compare `tr a o < copy.txt` with the file.
* It works under every name the file has: `./tr a o notes.txt ./notes.txt`, a hard link (`ln notes.txt other.txt`), a symbolic link (`ln -s notes.txt link.txt`).
* It works for a file larger than a block, and for one whose size is not a multiple of a block.
* `stat -c '%i %s' notes.txt` prints the inode number and the size: both are the same before and after.
  Do the same around `sed -i 's/a/o/g' notes.txt`, and say what `sed` must be doing instead.
* Bring to the teaching assistant: the power fails in the middle of your program, and in the middle of `sed -i`.
  What is in the file afterwards, in each case?
