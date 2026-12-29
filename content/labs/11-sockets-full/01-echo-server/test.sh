#!/usr/bin/env bash
#
# Check the echo server with bash's own TCP connections (/dev/tcp): what is
# sent comes back and is printed, byte for byte; SIGUSR1 while the server
# waits in recv() or in send() loses nothing; a client that leaves in the
# middle does not end the server; one client at a time.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
server=

cleanup() {
	[[ -n $server ]] && kill "$server" 2> /dev/null
	rm -rf "$dir"
}
trap cleanup EXIT

ok() {
	echo "ok:   $1"
}

fail() {
	echo "FAIL: $1"
	failed=1
}

start_server() {
	./echo_server 0 > "$dir/out" 2> "$dir/err" &
	server=$!
	for _ in $(seq 50); do
		port=$(sed -n 's/.*listening on port //p' "$dir/err")
		[[ -n $port ]] && return 0
		sleep 0.1
	done
	echo "the server did not start: $(cat "$dir/err")"
	exit 1
}

# Send file $1 on a new connection, and keep what comes back in file $2.
# The sender runs alongside the receiver, as with nc.
round_trip() {
	local size

	size=$(stat -c %s "$1")
	exec 3<> "/dev/tcp/127.0.0.1/$port"
	cat "$1" >&3 &
	timeout 20 head -c "$size" <&3 > "$2"
	wait $!
	exec 3>&-
}

start_server

printf 'hello\nsecond line\n' > "$dir/text"
round_trip "$dir/text" "$dir/back"
if cmp -s "$dir/text" "$dir/back"; then
	ok "two lines of text come back"
else
	fail "the text that came back differs"
fi

head -c 5M /dev/urandom > "$dir/big"
round_trip "$dir/big" "$dir/back"
if cmp -s "$dir/big" "$dir/back"; then
	ok "5 MiB of random bytes come back, byte for byte"
else
	fail "the 5 MiB that came back differ ($(stat -c %s "$dir/back") bytes)"
fi
sleep 0.3
if cmp -s <(cat "$dir/text" "$dir/big") "$dir/out"; then
	ok "the standard output holds everything that was echoed"
else
	fail "the standard output differs from what was sent"
fi

# SIGUSR1 while the server waits in recv(): EINTR, and the client stays.
exec 3<> "/dev/tcp/127.0.0.1/$port"
printf 'before\n' >&3
IFS= read -r -t 2 line <&3
for _ in 1 2 3; do
	kill -USR1 "$server"
	sleep 0.2
done
printf 'after\n' >&3
if IFS= read -r -t 2 line <&3 && [[ $line == after ]]; then
	ok "the connection survives SIGUSR1 while the server waits in recv()"
else
	fail "after SIGUSR1 in recv(), the echo stopped"
fi
exec 3>&-
if grep -q 'bytes echoed' "$dir/err"; then
	ok "SIGUSR1 prints the report: $(grep 'bytes echoed' "$dir/err" | tail -1)"
else
	fail "SIGUSR1 printed no report"
fi

# SIGUSR1 while send() waits: the client sends 8 MiB and reads nothing
# yet, so the buffers fill up and the server stops in send().
head -c 8M /dev/urandom > "$dir/big"
exec 3<> "/dev/tcp/127.0.0.1/$port"
cat "$dir/big" >&3 &
sender=$!
sleep 1
for _ in 1 2 3 4 5; do
	kill -USR1 "$server"
	sleep 0.2
done
timeout 20 head -c 8388608 <&3 > "$dir/back"
wait "$sender"
exec 3>&-
if cmp -s "$dir/big" "$dir/back"; then
	ok "8 MiB come back intact with SIGUSR1 while the server waits in send()"
else
	fail "with SIGUSR1 in send(), what came back differs: $(stat -c %s "$dir/back") of 8388608 bytes"
fi

# A client that sends a lot, reads nothing and leaves.
exec 3<> "/dev/tcp/127.0.0.1/$port"
timeout 2 cat "$dir/big" >&3
exec 3>&-
sleep 0.5
if kill -0 "$server" 2> /dev/null; then
	ok "the server goes on after a client leaves without reading"
else
	fail "the server ended when a client left without reading"
	server=
	start_server
fi

# One client at a time: the second gets its echo after the first leaves.
exec 3<> "/dev/tcp/127.0.0.1/$port"
exec 4<> "/dev/tcp/127.0.0.1/$port"
printf 'second\n' >&4
if IFS= read -r -t 1 line <&4; then
	fail "the second client was answered while the first was connected"
else
	ok "the second client waits while the first is connected"
fi
exec 3>&-
if IFS= read -r -t 2 line <&4 && [[ $line == second ]]; then
	ok "the second client is answered once the first has left"
else
	fail "the second client got no echo after the first left"
fi
exec 4>&-
sleep 0.5

sockets=$(find "/proc/$server/fd" -lname 'socket:*' | wc -l)
if ((sockets == 1)); then
	ok "one socket left once the clients have gone: the listening one"
else
	fail "$sockets sockets left once the clients have gone, not 1"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
