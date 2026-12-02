# Bonus 03: List a Directory

**Tools:** GCC, Make, ls, stat

**Directory**: `bonus-03-ls/`

## Goal

List the entries of a directory, with the type, the permissions and the size of each, like a short `ls -la`.
Afterwards you will be able to read a directory, and to ask the kernel what it knows about a file without opening it.

## Background

A directory is a list of names.
It is read with calls of its own:

```c
DIR *opendir(const char *name);
struct dirent *readdir(DIR *dirp);
int closedir(DIR *dirp);
```

`readdir()` returns one entry per call, in no particular order, and `NULL` after the last.
The entry has a name, `d_name`, and almost nothing else: `.` and `..` are among them.

Everything else about a file is in its inode, and `stat()` or `lstat()` copies it into a `struct stat`: `st_size` is the size, and `st_mode` holds both the type of the file and its permission bits.
The two differ for a symbolic link: `stat()` describes the file the link points to, `lstat()` the link itself.

| Type | Test | Letter |
| --- | --- | --- |
| regular file | `S_ISREG(mode)` | `-` |
| directory | `S_ISDIR(mode)` | `d` |
| symbolic link | `S_ISLNK(mode)` | `l` |
| character, block device | `S_ISCHR(mode)`, `S_ISBLK(mode)` | `c`, `b` |
| FIFO, socket | `S_ISFIFO(mode)`, `S_ISSOCK(mode)` | `p`, `s` |

The permissions are the lowest nine bits, from `0400`, read for the owner, down to `0001`, execute for the others.
`<sys/stat.h>` names them too: `S_IRUSR`, `S_IWUSR`, `S_IXUSR`, then the same with `GRP` and with `OTH`.

## Your Task

`ls.c` prints one line, about the directory itself, with a string of question marks for its mode.
Complete the three TODOs.

1. **`mode_string()`** — the letter of the type, and `r`, `w`, `x` or `-` for each of the nine bits.
1. **Read the directory** and print every name in it.
1. **One line per entry**, like the one the program prints now.
   `lstat()` takes a path, and the name in an entry is not one, unless the program happens to run inside that directory.

## Build & Run

```console
make
./ls
./ls /etc
```

## Check Your Work

* `./ls` and `ls -la` show the same entries, with the same first column and the same sizes.
  The order differs; decide how to compare the two lists without reading them side by side.
* `./ls /etc`, run from this directory, shows sizes and no errors.
  If it prints *No such file or directory* for names it has just read, look at what you gave `lstat()`.
* Make one of each and list them: `mkdir d`, `ln -s ls.c link`, `mkfifo fifo`, `chmod 000 secret.txt`.
  `stat -c '%A %s %n' *` is a second opinion.
* `./ls /dev` shows letters you have not seen in your home directory.
* `./ls ls.c` fails with a message that says why.
* Bring to the teaching assistant: `./ls` lists a file you cannot read, with its size.
  Which permission, on what, did that need?
