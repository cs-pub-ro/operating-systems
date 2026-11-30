# Demo: A Ring Buffer, Built by Hand

A buffer of eight bytes between two threads.
The sender is fast and the receiver is slow; the message has 14 bytes.
Each line shows the buffer, slot by slot, with a dot for an empty slot.

## Run

```console
make
./ring-buffer
```

## Ask

* Who sleeps first, and why?
* What does the sender do after its eighth byte?
* Where does the ninth byte, `t`, go? What is in the array at that moment?
* In what order does the receiver get the bytes, and how, if the array reads `tello, s`?
* How did 14 bytes pass through 8 slots?
