# Going Further: The Database over TCP

With answers.

## Things to try

1. **Kill the server during a `COMMIT`**, with `kill -9`, and look at the files.

   `data.db` is the one of the last `COMMIT` that finished.
   At most, a `data.db.tmp` is left, which the next `COMMIT` empties and writes again.
   With the skeleton's `COMMIT`, which writes over `data.db`, the file can be found short, or empty.
1. **Time `COMMIT` without `fsync()`**, on a database of 50,000 records: `time (echo COMMIT | nc -N localhost 5000)`.
   Fill it with `seq 50000 | sed 's/.*/PUT & x/' | nc -N localhost 5000 > /dev/null`.

   On the NVMe disk of the machine the session was tested on, 8 to 16 ms with `fsync()`, 7 to 8 ms without.
   The difference depends on the disk.
   Without `fsync()`, `rename()` can reach the disk before the data does, and a power cut at the wrong moment leaves a file of the right name with the wrong content.
1. **Add `LIST`**, which sends every record.

   The reply has several lines, so the client needs to know where it ends.
   Either the first line gives the number of lines, `OK 3` and three lines, or a line that cannot be a record ends it, as the `.` alone on a line in SMTP.
   The records are copied under the lock, and sent after it is released, so that a slow client does not hold the database.
1. **Send commands that end in `\r\n`**, as some clients do: `nc -C localhost 5000`.

   They work: `connection()` removes the `\r` along with the `\n`.

## Questions to answer

* Why does `db_get()` copy the name, and not return a pointer to the record?

  **Answer:** Once the lock is released, another thread can change the array.
  A `PUT` can move it to a larger block with `realloc()`, and a `DELETE` moves the last record into the place of the one it removes.
  A pointer would point to freed memory, or to another record.

* Why `rename()`, and not writing over the file?

  **Answer:** `rename()` replaces the name in the directory in one step.
  Whoever opens `data.db`, at any moment, and whatever happens in the middle, finds the old file or the new one, never a mix.

* A client sends `GET 1` without the newline, and waits.
  What happens?

  **Answer:** `fgets()` waits for the newline, and the client waits for the reply.
  If the client closes its side, with `nc -N`, `fgets()` returns the line at the end of the file, and the command is answered: `printf 'GET 1' | nc -N localhost 5000` prints the reply.

* Why does the server listen on `127.0.0.1`, and not on every address?

  **Answer:** Anyone who can connect can change the database: there are no passwords.
  On `127.0.0.1`, only the processes of this machine can.

## Discussion points

* **A protocol over a stream needs a way to find the end of a message**: a separator, such as the newline, a length sent before the data, or a fixed size.
* **One lock for the whole database is simple, and correct.**
  Bonus 03 lets the readers in together.
* **`COMMIT` holds the lock while it writes to the disk**, and every other client waits for the disk.

## References

* `man 2 rename`, `man 2 fsync`
* `man 3 fdopen`, `man 3 fgets`
* `man 3 pthread_mutex_lock`
* Session 09, [`04-persistent-db`](../../09-io-interface-full/04-persistent-db): the file format
