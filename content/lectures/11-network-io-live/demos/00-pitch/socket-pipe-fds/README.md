# Demo: The Sockets of a Chat Application

The descriptor table of a large program that is running on this machine: a chat client, or a browser.
The `TYPE` column says what kind of channel each descriptor leads to.

## Run

```console
pidof Discord
lsof -p <PID> -a -d 0-9999 | awk 'NR > 1 { print $5 }' | sort | uniq -c | sort -rn
lsof -c Discord -a -i
```

## Ask

* How many descriptors are sockets: `unix`, `IPv4`, `IPv6`, `netlink`?
* Which of them lead to processes on this machine, and which to another machine?
* What does the `NAME` column show for a network socket?
* Which process of the application holds the connection to the Internet?
