# Going Further: The Lines of a File, Last to First

With answers.

## Things to try

1. **Map the file instead of reading it.**

   ```C
   fd = open(argv[1], O_RDONLY);
   fstat(fd, &st);
   size = st.st_size;
   text = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
   ```

   With the checks, and with `munmap()` in the place of `free()`.
   The one large `read` is gone from the trace, and nothing was copied: the pages of the file are the buffer.
   The time is about the same; the file is read from the disk either way, and the walk dominates.
   An empty file has to be handled before the `mmap()`, which refuses a length of 0.
1. **Make it work on a pipe.**

   ```C
   size_t cap = 0, len = 0, n;
   char *text = NULL, *tmp;

   do {
   	if (len == cap) {
   		cap = cap ? 2 * cap : 4096;
   		tmp = realloc(text, cap);
   		if (tmp == NULL)
   			goto fail_text;
   		text = tmp;
   	}
   	n = fread(text + len, 1, cap - len, in);
   	len += n;
   } while (n > 0);
   ```

   The size is known when the input ends, and not before.
   Doubling the buffer keeps the number of `realloc()` calls small: 14 of them take it from 4 KiB to 64 MiB.
   This loop works for a file too, so a program could use it for everything; asking for the size first saves the copying that `realloc()` does when it has to move the buffer.
1. **Look at the writes on a terminal and on a file.**

   For ten lines: ten writes to the terminal, one to the file.
   `stdout` is line buffered when it is a terminal, so that a person sees each line as it is printed, and fully buffered otherwise.
   The library asks, with `fstat()` on descriptor 1, the first time `stdout` is used.
1. **Reverse a file that does not fit in memory.**

   Read it backwards, a block at a time, with `fseek()` or `lseek()` to the start of each block: print the lines that are complete in the block, and carry the piece of a line that is cut at the start of the block over to the next read.
   The memory needed is one block and the longest line.
   `03-tail` reads backwards in exactly this way, and stops early.

## Questions to answer

* **After `fread()` has read the whole file, where is the file pointer, and what does one more `fread()` return?**
  At the end, at offset `size`.
  The next `fread()` returns 0, and `feof()` is true after it.
* **Why does the program need the size before it reads, when the copy did not?**
  The copy handles each block and forgets it.
  This program needs all of the file at once, in one buffer, and has to ask for the buffer first.
* **The file grows between `ftell()` and `fread()`.
  What is printed?**
  The file as it was: `fread()` is asked for the old size and gets it, and the new line is never read.
  If the file shrinks instead, `fread()` returns less and the program reports it.
* **Why can a file on a disk be seeked and a pipe not?**
  The bytes of a file stay where they are, and a position names one of them.
  The bytes of a pipe exist only between the write and the read; once read they are nowhere, and what will be written does not exist yet.

## Discussion points

* **The size of a file is a position.**
  The C library has no other way to say it.
* **Whole-file-in-memory is a decision.**
  It is the simplest program, and it has a limit that the input sets, not the programmer.
* **Seekable and not seekable are two kinds of input**, and a program that takes a file name will be given both.
* **A check between two calls can be out of date by the second.**
  The size was true when it was read; session 08 called this a TOCTOU.

## References

* `man 3 fseek`: the error `ESPIPE`
* `man 2 mmap`, `man 2 fstat`
* `man 3 setvbuf`: when `stdout` is line buffered
