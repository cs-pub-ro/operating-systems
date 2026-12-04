# Bonus 03: List a Directory

**Tools:** GCC, Make, ls, stat

**Directory**: `bonus-03-ls/`

## Goal

List the entries of a directory with the type, permissions and size of each one, like a simplified `ls -la`.
After this exercise you will be able to read a directory, and to get information about a file from the kernel without opening the file.

## Background

A directory is a list of names.
It has its own calls for reading it:

```c
DIR *opendir(const char *name);
struct dirent *readdir(DIR *dirp);
int closedir(DIR *dirp);
```

`readdir()` returns one entry per call, in no particular order, and `NULL` after the last entry.
An entry holds a name, `d_name`, and almost nothing else.
The entries include `.` and `..`.

The rest of the information about a file is in its inode, and `stat()` or `lstat()` copies it into a `struct stat`: `st_size` is the size, and `st_mode` holds both the file type and the permission bits.
The two calls differ for symbolic links: `stat()` describes the file the link points to, and `lstat()` describes the link itself.

| Type | Test | Letter |
| --- | --- | --- |
| regular file | `S_ISREG(mode)` | `-` |
| directory | `S_ISDIR(mode)` | `d` |
| symbolic link | `S_ISLNK(mode)` | `l` |
| character, block device | `S_ISCHR(mode)`, `S_ISBLK(mode)` | `c`, `b` |
| FIFO, socket | `S_ISFIFO(mode)`, `S_ISSOCK(mode)` | `p`, `s` |

The permissions are the lowest nine bits, from `0400` (read for the owner) down to `0001` (execute for others).
`<sys/stat.h>` also defines names for them: `S_IRUSR`, `S_IWUSR`, `S_IXUSR`, and the same with `GRP` and `OTH`.

## Your Task

`ls.c` currently prints one line about the directory itself, with a string of question marks in place of its mode.
Complete the three TODOs.

1. **`mode_string()`**: build the type letter, followed by `r`, `w`, `x` or `-` for each of the nine permission bits.
1. **Read the directory** and print every name in it.
1. **Print one line per entry**, in the same format as the line the program prints now.
   `lstat()` takes a path.
   The name in an entry works as a path only if the program runs inside that directory.

## Build & Run

```console
make
./ls
./ls /etc
```

## Check Your Work

* `./ls` and `ls -la` show the same entries, with the same first column and the same sizes.
  The order is different; find a way to compare the two lists without reading them side by side.
* When run from this directory, `./ls /etc` shows sizes and no errors.
  If it prints *No such file or directory* for names it has just read, check what you passed to `lstat()`.
* Create one file of each kind and list them: `mkdir d`, `ln -s ls.c link`, `mkfifo fifo`, `chmod 000 secret.txt`.
  Use `stat -c '%A %s %n' *` to check the result.
* `./ls /dev` shows type letters that do not appear in your home directory.
* `./ls ls.c` fails with an error message that explains why.
* Discuss with the teaching assistant: `./ls` lists a file you cannot read, including its size.
  Which permission did that need, and on what?
