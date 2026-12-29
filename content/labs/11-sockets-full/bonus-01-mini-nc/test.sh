#!/usr/bin/env bash
#
# Check the client against `nc -l` (OpenBSD netcat) as the server: data in
# both directions, the end of the input passed on to the server, IPv4 and
# IPv6, a name with several addresses, and the errors for a name that does
# not exist and a port with no server.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

ok() {
	echo "ok:   $1"
}

fail() {
	echo "FAIL: $1"
	failed=1
}

skip() {
	echo "skip: $1"
}

if ! nc -h 2>&1 | grep -q OpenBSD; then
	echo "the test needs OpenBSD netcat as nc (package netcat-openbsd)"
	exit 1
fi

# Every `nc -l` below runs under `timeout`, so that a client that never
# connects does not leave the test waiting for it.

# A port that no TCP socket uses.
free_port() {
	local port

	while :; do
		port=$((20000 + RANDOM % 20000))
		ss -Htan "sport = :$port" | grep -q . || break
	done
	echo "$port"
}

# Wait until something listens on TCP port $1.
wait_listen() {
	for _ in $(seq 50); do
		ss -Htln "sport = :$1" | grep -q . && return 0
		sleep 0.1
	done
	return 1
}

head -c 3M /dev/urandom > "$dir/data"

# Client to server.  nc -l ends when it reads the end of the connection,
# so it ends only if the client passes on the end of its input.
port=$(free_port)
timeout 15 nc -l 127.0.0.1 "$port" > "$dir/got" &
server=$!
wait_listen "$port"
if timeout 10 ./mini_nc 127.0.0.1 "$port" < "$dir/data" &&
   timeout 5 tail --pid="$server" -f /dev/null &&
   cmp -s "$dir/data" "$dir/got"; then
	ok "3 MiB from the standard input to the server, and the end of it"
else
	fail "the server did not get the 3 MiB, or not their end"
	kill "$server" 2> /dev/null
fi

# Server to client: the client ends when the server closes.  Its input
# stays open, so that only the server's close can end it.
port=$(free_port)
timeout 15 nc -N -l 127.0.0.1 "$port" < "$dir/data" &
server=$!
wait_listen "$port"
if sleep 3 | timeout 10 ./mini_nc 127.0.0.1 "$port" > "$dir/got" &&
   cmp -s "$dir/data" "$dir/got"; then
	ok "3 MiB from the server to the standard output, then the end"
else
	fail "the client did not print the 3 MiB, or did not end"
fi
wait "$server" 2> /dev/null

# Both directions in one connection: a line each way.
port=$(free_port)
(printf 'from server\n'; sleep 1) | timeout 15 nc -l 127.0.0.1 "$port" > "$dir/got" &
server=$!
wait_listen "$port"
reply=$( (printf 'from client\n'; sleep 1.5) | timeout 5 ./mini_nc 127.0.0.1 "$port")
wait "$server" 2> /dev/null
if [[ $reply == 'from server' && $(cat "$dir/got") == 'from client' ]]; then
	ok "one line each way on the same connection"
else
	fail "both directions: the client printed '$reply', the server got '$(cat "$dir/got")'"
fi

# IPv6.
port=$(free_port)
if timeout 15 nc -6 -l ::1 "$port" > "$dir/got" 2> /dev/null & server=$! && wait_listen "$port"; then
	printf 'over IPv6\n' | timeout 5 ./mini_nc ::1 "$port"
	wait "$server" 2> /dev/null
	if [[ $(cat "$dir/got") == 'over IPv6' ]]; then
		ok "an IPv6 address: ::1"
	else
		fail "nothing arrived over IPv6"
	fi
else
	skip "no IPv6 on this machine"
fi

# A name: the server listens on 127.0.0.1 only, and where localhost also
# stands for ::1, that address is refused and the next one is tried.
port=$(free_port)
timeout 15 nc -4 -l 127.0.0.1 "$port" > "$dir/got" &
server=$!
wait_listen "$port"
printf 'by name\n' | timeout 5 ./mini_nc localhost "$port"
wait "$server" 2> /dev/null
if [[ $(cat "$dir/got") == 'by name' ]]; then
	ok "a name: localhost"
else
	fail "nothing arrived when connecting to localhost"
fi

if timeout 10 ./mini_nc no-such-host.invalid 80 < /dev/null 2> "$dir/err"; then
	fail "a name that does not exist: exit status 0"
elif [[ -s $dir/err ]]; then
	ok "a name that does not exist: $(cat "$dir/err")"
else
	fail "a name that does not exist: no message"
fi

port=$(free_port)
if timeout 5 ./mini_nc 127.0.0.1 "$port" < /dev/null 2> "$dir/err"; then
	fail "a port with no server: exit status 0"
elif grep -q 'refused' "$dir/err"; then
	ok "a port with no server: $(cat "$dir/err")"
else
	fail "a port with no server: '$(cat "$dir/err")'"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
