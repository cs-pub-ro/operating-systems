# Going Further: A Minimal `cat`, Three Ways

With answers.

## Things to try

1. **Find the size of the stream's buffer** without reading the source of the C library.

   `strace -e trace=read ./cat_stdio big.txt > /dev/null | head` shows reads of 4096 bytes, and `stat -c %o big.txt` prints 4096.
   The C library sets the size of a stream's buffer from the `st_blksize` that `fstat()` reports, the block size the file system prefers.
   `setvbuf(f, NULL, _IOFBF, 1 << 20)` right after `fopen()` sets it to 1 MiB, and the reads become 1 MiB each.
1. **Make `stdout` unbuffered** with `setvbuf(stdout, NULL, _IONBF, 0)` at the start of `main()` in `cat_stdio.c`.

   The reads stay at 4 KiB, and the program makes one write per `fwrite()`, 64 bytes each, 1,232,640 in total.
   The program then takes 1.5 s, close to the 1.9 s of `cat_syscall`, which also makes as many reads.
   `stderr` is unbuffered by default, which is why a program that prints a lot to `stderr` is slow.
1. **Close the file right after `mmap()`** in `cat_mmap.c`, before the `write_all()`.

   The program still works.
   The mapping keeps its own reference to the file, as an open descriptor does, and the file stays readable through the mapping until `munmap()`.
   `ls -l /proc/<pid>/map_files/` lists the files a process has mapped, whether they are open or not.
1. **Time the first read of a file that is not in the page cache.**

   `sync; echo 3 | sudo tee /proc/sys/vm/drop_caches` empties the page cache.
   The next `cat_mmap big.txt > /dev/null` then shows major faults in `/usr/bin/time -v`, each of them a read from the disk, and takes longer, by an amount that depends on the disk.
   The second run has only minor faults again.
   Every number in the README was measured with the file already in the page cache, which is the case from the second run of any program on.
1. **Send the output to `/dev/null`** with each version and time them.

   `cat_mmap big.txt > /dev/null` takes no measurable time and has 66 minor faults, all from the start of the program.
   Writing to `/dev/null` does not read the buffer, so the program never accesses the mapped pages and the file is never read.
   A benchmark must use the data it reads.

## Questions to answer

* **`cat_stdio` and `cat_syscall` ask for the same 64 bytes at a time.
  Why does one make 64 times fewer calls than the other?**
  `fread()` serves the request from the stream's buffer, and refills that buffer with one `read()` of 4096 bytes when it is empty.
  The number of system calls depends on the size of the stream's buffer, not on the size of the program's buffer.
* **Does a stream still help with a 64 KiB buffer?**
  No: the program's buffer is already larger than the stream's, and the C library reads directly into it.
  Streams help programs that read and write in small pieces, one character or one line at a time, which most programs do.
* **Why must the system-call version check what `write()` returns?**
  Because `write()` can write fewer bytes than it was given, and the rest would be lost without any error.
  On a regular file on a local disk this almost never happens; on a pipe, a socket or a terminal, or when a signal arrives, it does.
* **Why does `cat_mmap` need the size of the file, when the other two do not?**
  A mapping is created once, with a length; a loop of reads stops when `read()` returns 0, and never needs to know when that will happen.
  For the same reason, only the loop works on a pipe and on the files in `/proc`, whose size is 0.
* **Is `cat_mmap` faster?**
  Here, on a file in the page cache, it is a little faster than a loop with a 64 KiB buffer: it copies the data once, from the page cache to the destination, instead of twice, from the page cache to the buffer and from the buffer to the destination.
  The difference is small, and for small files, creating and removing a mapping costs more than a `read()`.
  `mmap()` is useful when a program reads the same data many times, or reads only parts of it, in an order it chooses.

## Discussion points

* **There are three ways to read a file**: through a library buffer, through system calls, and through memory.
  The first is portable C and the default for reading text; the second is what the first is built on, and what a program uses when it needs to control every call; the third is for large files that the program uses in place.
* **The number of system calls is the cost to measure.**
  Copying 79 MB takes about 0.06 s; copying it in pieces of 64 bytes takes 30 times longer, and almost all of that time goes into entering and leaving the kernel.
* **A short read or write is not an error.**
  Both calls return the number of bytes they moved, and a correct program checks that number.

## References

* `man 3 setvbuf`
* `man 2 mmap`, the notes on `MAP_PRIVATE` and on closing the descriptor
* `man 5 proc`, `/proc/pid/map_files/`
* `man 1 time` (`/usr/bin/time`, not the shell keyword), `-v`
