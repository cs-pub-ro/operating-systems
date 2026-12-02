# Bonus 03: List a Directory

**Tools:** GCC, Make, ls, stat

**Directory**: `bonus-03-ls/`

## Goal

Reference implementation of a small `ls -la`: read a directory entry by entry, ask the kernel about each entry with `lstat()`, and print its type, permissions, size and name.

## Background

A directory is a file whose content is a list of names, each with the number of an inode.
Programs do not read it with `read()`; they use `opendir()`, `readdir()` and `closedir()`, which return the entries one at a time as a `struct dirent`.
An entry is little more than its name, `d_name`.

What `ls -l` shows is not in the directory.
It is in the inode of each file, and `stat()` copies it out into a `struct stat` for a path, without opening the file:

| Field | Holds |
| --- | --- |
| `st_mode` | the type of the file and its permission bits |
| `st_size` | the size in bytes |
| `st_ino`, `st_dev` | which inode, on which device |
| `st_uid`, `st_gid` | the owner and the group |
| `st_mtime` | when the content last changed |

`lstat()` is `stat()` that does not follow a symbolic link: it describes the link.

Files:

* `ls.c` - the solution.
* `test.sh` - the listing of a directory with a file of every kind, against `stat -c '%A %s %n'`.

## Build & Run

```console
make
mkdir d && cd d
: > empty
head -c 12345 /dev/zero > data
ln -s data link
mkfifo fifo
mkdir sub
printf x > secret && chmod 600 secret
../ls
```

```text
drwxrwxr-x        160 .
drwxrwxr-x        100 ..
-rw-------          1 secret
drwxrwxr-x         40 sub
prw-rw-r--          0 fifo
lrwxrwxrwx          4 link
-rw-rw-r--      12345 data
-rw-rw-r--          0 empty
```

The order is the directory's own, which is not alphabetical and differs from one file system to another; `ls` sorts, and this program does not.

## Results and Explanations

### TODO 1 — `mode_string()`

```C
static char type_letter(mode_t mode)
{
	if (S_ISREG(mode))
		return '-';
	if (S_ISDIR(mode))
		return 'd';
	if (S_ISLNK(mode))
		return 'l';
	...
}

static void mode_string(mode_t mode, char *str)
{
	static const char letters[] = "rwxrwxrwx";
	int i;

	str[0] = type_letter(mode);
	for (i = 0; i < 9; i++)
		str[i + 1] = (mode & (0400 >> i)) ? letters[i] : '-';
	str[MODE_LEN - 1] = '\0';
}
```

`st_mode` is one integer with two things in it: the type in its upper bits, tested with the `S_IS...()` macros, and the nine permission bits at the bottom.
`0644`, the number given to `open()` in the other tasks, is those nine bits written in octal: `110 100 100`, `rw-r--r--`.

The nine tests could be nine `if` statements, on `S_IRUSR`, `S_IWUSR` and the other names that `<sys/stat.h>` gives the bits.
A bit that starts at `0400`, read for the owner, and moves one place to the right for each letter says the same in one loop.

### TODO 2 — the entries

```C
dir = opendir(dirname);
if (dir == NULL) {
	perror(dirname);
	return -1;
}

while ((entry = readdir(dir)) != NULL) {
	...
}

closedir(dir);
```

The shape of every loop in this session: open, get the next piece until there is none, close.
`.` and `..` are entries like the others, and are listed, as `ls -a` lists them.

`opendir()` on something that is not a directory fails, and says why:

```console
../ls data
```

```text
data: Not a directory
```

### TODO 3 — one line per entry

```C
snprintf(path, sizeof(path), "%s/%s", dirname, entry->d_name);

if (lstat(path, &st) < 0) {
	perror(path);
	rc = -1;
	continue;
}

mode_string(st.st_mode, mode);
printf("%s %10jd %s\n", mode, (intmax_t) st.st_size, entry->d_name);
```

`d_name` is a name inside the directory that was opened, not a path.
`lstat("passwd", ...)` looks for `passwd` in the directory the program was started in, so `./ls /etc` with the bare name prints *No such file or directory* for names it has just read, and works only when run inside the directory it lists.
The path given to `lstat()` is the directory, a slash, and the name.

`lstat()` and not `stat()`: in the listing above, `link` has type `l` and size 4, the length of the text `data` that the link holds.
With `stat()` it would be a second line saying `-rw-rw-r-- 12345`, and a link whose target is missing would be an error instead of an entry.

A failure on one entry is reported, and the loop goes on to the next: one unreadable entry should not hide the rest.

### What is needed to list a file

```console
../ls
```

lists `secret`, mode `-rw-------`, with its size, and would do so for a file of another user that the person running it cannot read.
Nothing of the file's content was touched.
The name came from the directory, which needs read permission on the **directory**; the size and the mode came from the inode, which needs search permission, the `x` bit, on the directory, and no permission at all on the file.

### Devices

```console
./ls /dev
```

shows types that a home directory does not have: `c` for character devices, such as the terminals and `/dev/null`, and `b` for block devices, the disks.
Their size is 0: a device has no content stored in the file system, and what `ls -l` prints in that column for them is a pair of numbers from another field, `st_rdev`, that says which driver and which device.

## References

* `man 3 opendir`, `man 3 readdir`
* `man 2 stat`, `man 7 inode`
* `man 1 ls`, `man 1 stat`
