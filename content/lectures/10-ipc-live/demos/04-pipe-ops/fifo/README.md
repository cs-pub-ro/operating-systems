# Demo: A Request and a Reply, through FIFOs

The exchange of the pipe demo, between two programs started separately.
Two terminals, in this directory.

## Run

```console
make
./server            # first terminal
ls -l *.fifo        # second terminal
./client            # second terminal
```

## Ask

* Where does the server stop before the client is started?
* What do the two programs have in common?
* What does `ls -l` show for a FIFO, and what size?
* After the two `open()` calls, which calls differ from those of the pipe demo?
