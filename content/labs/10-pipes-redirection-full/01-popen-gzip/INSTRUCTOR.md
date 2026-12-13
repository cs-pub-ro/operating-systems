# Instructor Notes: Write a Compressed Log

## Purpose

This is a warm-up: four TODOs, about ten lines, and `popen()` in the direction that the demo did not show.
Everybody should finish it.
The learning is in the checks: where the data is before `pclose()`, who opened the file, and what kills the program when the command fails.

## Expected answers

* **TODO 1**: `snprintf()` of `gzip -c > <name>` into a buffer; quotes around the name are a bonus.
* **TODO 2**: `popen(command, "w")`, checked.
* **TODO 3**: `write_log(out)`, checked.
* **TODO 4**: `pclose()`, with the status checked as in the first demo.

## Things students get wrong

* **`"r"` in the place of `"w"`**: `gzip` then reads the terminal, and the program waits; Ctrl+D ends it with an empty archive.
* **`fclose()` in the place of `pclose()`**: works on a fast machine, with the size printed too early.
* **`sprintf()` into a small buffer.**
* **The log written to `stdout`** and the command opened and closed around nothing: `log.gz` is a valid gzip file of 20 bytes, and the log is on the screen.
* **Checking `pclose() != 0` only**: fine here; ask what the number means.
* **Looking for the bug in their code when the program dies of `SIGPIPE`**: there is no message to go by.
  `echo $?` and 141 are the way in.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./compress > plain.log` | 200,000 lines, 13,343,963 bytes |
| `./compress log.gz` | 2,109,344 bytes, in 0.15 s |
| Size printed before `pclose()` | 1,835,008 bytes, on every run on the reference machine |
| `./compress /no/such/directory/log.gz` | the message of `sh`, exit status 141 |
| No quotes, `./compress "my log.gz"` | an empty file `my`, `gzip: log.gz: No such file or directory`, exit status 141 |
| `strace -f -e trace=execve` | three programs: `compress`, `sh`, `gzip -c` |

## Practical notes

* The size before `pclose()` depends on the buffer sizes of the C library, the pipe and `gzip`; it is smaller than the final size everywhere, and not the same number.
* The exact size of `log.gz` depends on the version of `gzip`.
* `zcat` is part of the `gzip` package.
