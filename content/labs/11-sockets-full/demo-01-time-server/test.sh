#!/usr/bin/env bash
#
# Check the time server with bash's own TCP connections (/dev/tcp): the line
# with the time, what the client sends printed on the server's standard
# output, one client at a time, and a restart on the same port.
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

# Start the server on port $1 (0: any free port); set $server and $port.
start_server() {
	: > "$dir/err"
	./time_server "$1" > "$dir/out" 2> "$dir/err" &
	server=$!
	for _ in $(seq 50); do
		port=$(sed -n 's/.*listening on port //p' "$dir/err")
		[[ -n $port ]] && return 0
		kill -0 "$server" 2> /dev/null || break
		sleep 0.1
	done
	server=
	return 1
}

# Read one line from descriptor $1, waiting at most $2 seconds.
read_line() {
	local line
	IFS= read -r -t "$2" line <&"$1" && printf '%s\n' "$line"
}

if ! start_server 0; then
	echo "the server did not start: $(cat "$dir/err")"
	exit 1
fi

exec 3<> "/dev/tcp/127.0.0.1/$port"
line=$(read_line 3 2)
if [[ $line =~ ^[0-9]{4}-[0-9]{2}-[0-9]{2}\ [0-9]{2}:[0-9]{2}:[0-9]{2}$ ]] &&
   (( $(date +%s) - $(date -d "$line" +%s) < 5 )); then
	ok "the first line is the time: $line"
else
	fail "the first line is not the current time: '$line'"
fi

printf 'one line\nanother line\n' >&3
head -c 100000 /dev/urandom > "$dir/data"
cat "$dir/data" >&3
exec 3>&-
sleep 0.5
if cmp -s <(printf 'one line\nanother line\n'; cat "$dir/data") "$dir/out"; then
	ok "what the client sent is on the standard output, byte for byte"
else
	fail "the standard output differs from what the client sent"
fi

if grep -q 'closed the connection' "$dir/err"; then
	ok "the end of the connection is reported"
else
	fail "nothing says that the client closed the connection"
fi

# One client at a time: the second waits until the first leaves.
exec 3<> "/dev/tcp/127.0.0.1/$port"
read_line 3 2 > /dev/null
exec 4<> "/dev/tcp/127.0.0.1/$port"
if line=$(read_line 4 1); then
	fail "the second client got '$line' while the first was connected"
else
	ok "the second client waits while the first is connected"
fi
exec 3>&-
if line=$(read_line 4 2) && [[ -n $line ]]; then
	ok "the second client gets the time once the first has left"
else
	fail "the second client got nothing after the first left"
fi

# Stop the server while a client is connected, and start it again at once.
kill "$server"
wait "$server" 2> /dev/null
exec 4>&-
old=$port
if start_server "$old"; then
	ok "restarted at once on port $old"
else
	fail "could not restart on port $old: $(cat "$dir/err")"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
