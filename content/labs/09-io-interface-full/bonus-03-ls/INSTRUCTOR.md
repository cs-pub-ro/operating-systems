# Instructor Notes: List a Directory

## Purpose

Metadata: what the kernel knows about a file that is not its content, and where the name of a file lives.
The task is independent of the other bonuses and can be done in any order with them.
It is also the easiest of the four to get visibly working, which makes it a good one to suggest to a student who has ten minutes left.

## Expected answers

* **TODO 1**: the seven types and the nine bits, by a shifted mask, a table or nine tests.
  The reference uses octal masks and not the `S_IRUSR` names because `checkpatch.pl` warns about the names (`SYMBOLIC_PERMS`); both are right.
* **TODO 2**: `opendir()`, a `readdir()` loop, `closedir()`.
* **TODO 3**: the path built from the directory and the name, `lstat()` on it, the line printed; the `lstat()` of the directory itself that the skeleton had is replaced.

## Things students get wrong

* **`lstat(entry->d_name, &st)`**: works for `./ls` and `./ls .`, fails for `./ls /etc` with *No such file or directory* on every name.
  The README warns twice; it happens anyway.
  `chdir(dirname)` before the loop is a legitimate fix, with consequences worth asking about.
* **`stat()`**: links show as their targets, and a broken link is an error.
* **Returning at the first `lstat()` failure**: `/proc` and `/run` hold entries that vanish or refuse, and the listing stops short.
* **Using `entry->d_type` for the letter**: quicker, not filled in by every file system, and the size still needs the `lstat()`.
* **Testing the type with `mode & S_IFDIR`**: true for a block device as well, because the type is a field of several bits, not a set of flags.
  `S_ISDIR()` or `(mode & S_IFMT) == S_IFDIR`.
* **Sorting**: not asked for.
  A student who wants `ls`'s order is in `FURTHER.md`.
* **Expecting `ls -la`'s sizes for directories and devices**: directories match; devices show two numbers in `ls` and 0 here.

## Verified reference values

| Fact | Value |
| --- | --- |
| The listing in the tutorial | on tmpfs; the sizes of `.`, `..` and `sub` depend on the file system, 4096 on ext4 |
| `./ls data` | `data: Not a directory`, exit status 255 |
| `./ls /dev`, first letters | `b`, `c`, `d`, `l` |
| `make test` | a directory with eleven entries of five types, with and without an argument, and two refusals, `PASSED` |

## Practical notes

* `test.sh` compares with `stat -c '%A %10s %n'`, sorted on both sides.
* The reference shows the nine permission bits only.
  A set-user-ID program (`/usr/bin/passwd`) or a sticky directory (`/tmp`) shows `s` or `t` in `ls` and `x` here; `FURTHER.md` adds them.
* `%jd` with a cast to `intmax_t` is the portable way to print an `off_t`.
