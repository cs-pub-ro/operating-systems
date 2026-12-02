# Bonus 02: Replace a Character, in the Same File

**Tools:** GCC, Make, tr, cmp, stat, strace

**Directory**: `bonus-02-tr-in-place/`

## Goal

Reference implementation of the replacement that survives being given one file twice: it recognizes the file under any of its names, and changes it where it lies, through one descriptor opened for reading and writing.

## Background

The previous program, given the same file as input and output, empties it with `O_TRUNC` before reading a byte.
Two things are needed to do better.

**Knowing that two names are one file.**
A name is a path through directories to an inode, and several paths can end at the same one: `notes.txt` and `./notes.txt`, two hard links, a symbolic link and its target.
`stat()` follows a path and reports on the inode at its end.
The inode has a number, `st_ino`, unique on its file system, and the file system is identified by `st_dev`; two paths lead to the same file when both are equal.

**Reading and writing through one descriptor.**
Opened with `O_RDWR`, a file has one file pointer, used by `read()` and by `write()` alike.
After a `read()` of `n` bytes the pointer is `n` bytes further, and a `write()` there would land on the next block.
`lseek(fd, -n, SEEK_CUR)` takes it back: `SEEK_CUR` counts from where the pointer is.

Files:

* `tr.c` - the solution.
* `test.sh` - two files as before, then one file under four names and six sizes.

## Build & Run

```console
make
printf 'banana bandana\n' > notes.txt
stat -c '%i %s' notes.txt
./tr a o notes.txt ./notes.txt
cat notes.txt
stat -c '%i %s' notes.txt
```

```text
9994 15
bonono bondono
9994 15
```

The same inode, the same size, a different content.

## Results and Explanations

### TODO 2 — `same_file()`

```C
static int same_file(const char *path_a, const char *path_b)
{
	struct stat a, b;

	if (stat(path_a, &a) < 0) {
		perror(path_a);
		return -1;
	}
	if (stat(path_b, &b) < 0) {
		if (errno == ENOENT)
			return 0;
		perror(path_b);
		return -1;
	}

	return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}
```

Neither file is opened.
`stat()` and not `lstat()`, so that a symbolic link is followed to the file it points to, which is the file an `open()` would reach.

An output that does not exist is the ordinary case, a new file to be created, and not an error: `ENOENT` means "different".
Any other failure, such as a directory on the way that may not be entered, is reported.

`main()` calls this before anything else, and that order is the whole fix for the emptied file.

### TODO 3 — `translate_in_place()`

```C
fd = open(path, O_RDWR);

while ((n = read(fd, block, BLOCK_SIZE)) > 0) {
	translate(block, n, from, to);

	if (lseek(fd, -n, SEEK_CUR) < 0) {
		perror("lseek");
		goto fail_fd;
	}
	if (write_all(fd, block, n) < 0) {
		perror("write");
		goto fail_fd;
	}
}
```

No `O_CREAT`, because the file exists, and no `O_TRUNC`, because its content is the input.

```console
strace -e trace=openat,read,lseek,write ./tr a o notes.txt notes.txt
```

```text
openat(AT_FDCWD, "notes.txt", O_RDWR)   = 3
read(3, "banana bandana\n", 4096)       = 15
lseek(3, -15, SEEK_CUR)                 = 0
write(3, "bonono bondono\n", 15)        = 15
read(3, "", 4096)                       = 0
```

The pointer goes 0, 15, 0, 15: forward with the read, back with the seek, forward again with the write, and the next read continues from there.
For a longer file the three calls repeat for each block, and the pointer advances by one block per turn.

The file cannot get longer or shorter this way: every byte is replaced by one byte, in its place.
That is what makes in-place possible here, and it stops being true the moment the output differs in length from the input.

### The same file, or a new file with the same name

```console
stat -c '%i %s' notes.txt
sed -i 's/o/a/g' notes.txt
stat -c '%i %s' notes.txt
```

```text
9994 15
9996 15
```

`sed -i` is called "in place" and is not: the inode number changed.
It writes the result to a new, temporary file in the same directory and then renames that file over the old name.
The old file is not modified at all; it loses its name, and is freed when nobody has it open.

The two ways differ in what a failure leaves behind.

* A crash in the middle of this program leaves one file, half translated.
  There is no copy of the original anywhere.
* A crash in the middle of `sed -i` leaves the original untouched, and a stray temporary file.
  The rename at the end is a single step: at every moment the name leads either to the complete old file or to the complete new one.

And in what they do to the other names of the file: a hard link still shows the old content after `sed -i`, because it is a name of the old inode, while after this program all the names show the change, because there is only one file.

## References

* `man 2 stat`, `man 7 inode`
* `man 2 lseek`: `SEEK_CUR`
* `man 2 rename`
* `man 1 sed`: `-i`
