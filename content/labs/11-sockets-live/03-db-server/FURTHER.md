# Going Further: The Database over TCP

Optional.

## Things to try

1. **Kill the server during a `COMMIT`**, with `kill -9`, and look at the files.
1. **Time `COMMIT` without `fsync()`**, on a database of 50,000 records: `time (echo COMMIT | nc -N localhost 5000)`.
   Fill it with `seq 50000 | sed 's/.*/PUT & x/' | nc -N localhost 5000 > /dev/null`.
1. **Add `LIST`**, which sends every record.
1. **Send commands that end in `\r\n`**, as some clients do: `nc -C localhost 5000`.

## Questions to answer

* Why does `db_get()` copy the name, and not return a pointer to the record?
* Why `rename()`, and not writing over the file?
* A client sends `GET 1` without the newline, and waits.
  What happens?
* Why does the server listen on `127.0.0.1`, and not on every address?

## Discussion points

* **A protocol over a stream needs a way to find the end of a message**: a separator, such as the newline, a length sent before the data, or a fixed size.
* **One lock for the whole database is simple, and correct.**
  Bonus 03 lets the readers in together.
* **`COMMIT` holds the lock while it writes to the disk**, and every other client waits for the disk.

## References

* `man 2 rename`, `man 2 fsync`
* `man 3 fdopen`, `man 3 fgets`
* `man 3 pthread_mutex_lock`
* Session 09, [`04-persistent-db`](../../09-io-interface-live/04-persistent-db): the file format
