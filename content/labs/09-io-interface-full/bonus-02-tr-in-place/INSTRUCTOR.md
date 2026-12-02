# Instructor Notes: Replace a Character, in the Same File

## Purpose

Two ideas that the core exercises did not reach: a file is an inode and a name is only a way to it, and one descriptor can be read and written, with a single pointer between the two.
The comparison with `sed -i` at the end is the part worth a conversation: in-place against replace, and what each leaves after a crash.

## Expected answers

* **TODO 1**: the loop of `bonus-01-tr`, in a function.
* **TODO 2**: `stat()` on both paths, `st_dev` and `st_ino` compared; `ENOENT` on the second path answered with 0.
* **TODO 3**: `open(path, O_RDWR)`; `read()`, change, `lseek(fd, -n, SEEK_CUR)`, write.
  Equally good: keeping the offset in a variable and using `pread()` and `pwrite()`, or mapping the file `MAP_SHARED` and changing it in memory.

## Things students get wrong

* **`realpath()` or string clean-up to compare the names.**
  Handles `./notes.txt`, and a symbolic link if `realpath()` is used, and never a hard link.
  Ask for `ln notes.txt other.txt`.
* **`st_ino` compared without `st_dev`**: right on one file system, and wrong in principle; inode numbers repeat across file systems.
* **`lstat()`**: the symbolic link and its target are then two files, and the target is emptied through the link.
* **A missing output treated as a failure**: the program can no longer create a file.
* **The check done after the output is opened**: too late by one call.
* **`O_RDWR | O_TRUNC`**, from habit.
* **No seek back**: every block is written over the next one.
  With a file of one block the content is doubled: the block is written after itself, the file grows, and the next read finds nothing.
  The inode check in `test.sh` passes and the size check does not.
* **`lseek(fd, -BLOCK_SIZE, SEEK_CUR)`**: wrong on the last, short block, where it goes back too far.
* **Two descriptors on the one file**, one `O_RDONLY` and one `O_WRONLY` without `O_TRUNC`: works, with two file pointers that advance in step, and is a fair alternative; make sure the author can say why it needs no seek.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./tr a o notes.txt ./notes.txt` | `bonono bondono`; inode and size unchanged |
| System calls on a 15-byte file | `openat` with `O_RDWR`, `read` 15, `lseek(-15, SEEK_CUR)` = 0, `write` 15, `read` 0 |
| `sed -i` on the same file | a new inode number, the same size |
| `make test` | five sizes for two files, 24 in-place cases, `PASSED` |

## Practical notes

* `test.sh` reaches the file through the same name, `sub/../file`, a hard link and a symbolic link, and checks content, size and inode number each time.
* A hard link cannot be made across file systems, and some shared folders of virtual machines refuse them altogether; work in the home directory of the VM.
* Inode numbers in the README are from one run and mean nothing by themselves; what matters is whether the two are equal.
