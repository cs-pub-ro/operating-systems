# Demo: The Channels of a Chat Application

The descriptor table of a large program that is running on this machine: a chat client, or a browser.
The `TYPE` column says what is at the other end of each channel.

## Run

```console
lsof -p $(pidof -s Discord) -a -d 0-1023
lsof -p $(pidof -s Discord) -a -d 0-1023 | awk 'NR > 1 { print $5 }' | sort | uniq -c
```

## Ask

* How many entries lead to regular files, `REG`?
* How many lead to other processes: `unix`, `FIFO`, `IPv4`, `IPv6`?
* What do entries 1 and 2 lead to? Where does this program's output go?
* Two `FIFO` entries have the same `NODE`. What are they?
