#!/usr/bin/env bash
#
# Check the threaded time server: several clients at once, one line a
# second for each, a client that leaves without ending the server, the
# threads and the sockets released, and the socket number handed to each
# thread intact when connections arrive together.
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
	: > "$dir/err"
	./time_threads 0 > /dev/null 2> "$dir/err" &
	server=$!
	for _ in $(seq 50); do
		port=$(sed -n 's/.*listening on port //p' "$dir/err")
		[[ -n $port ]] && return 0
		sleep 0.1
	done
	echo "the server did not start: $(cat "$dir/err")"
	exit 1
}

# The threads of the server.
count_threads() {
	find "/proc/$server/task" -mindepth 1 -maxdepth 1 | wc -l
}

# Connect, and keep what the server sends for $2 seconds in file $1.
listen_for() {
	(exec 3<> "/dev/tcp/127.0.0.1/$port" && timeout "$2" cat <&3 > "$1") &
	clients+=($!)
}

# A file of lines, one second apart, every line a time, none repeated.
one_a_second() {
	local file=$1 min=$2 prev='' t n=0

	while IFS= read -r line; do
		t=$(date -d "$line" +%s 2> /dev/null) || return 1
		[[ -n $prev ]] && ((t - prev != 1)) && return 1
		prev=$t
		n=$((n + 1))
	done < "$file"
	((n >= min))
}

start_server

clients=()
for i in 1 2 3; do
	listen_for "$dir/c$i" 3.5
done
sleep 1
threads=$(count_threads)
wait "${clients[@]}" 2> /dev/null

if one_a_second "$dir/c1" 3 && one_a_second "$dir/c2" 3 &&
   one_a_second "$dir/c3" 3; then
	ok "three clients at once, each with one line a second"
else
	fail "a client did not get one line a second: $(wc -l "$dir"/c? | tail -1)"
fi

if ((threads == 4)); then
	ok "four threads while three clients are connected"
else
	fail "$threads threads while three clients are connected, not 4"
fi

sleep 2.5
if kill -0 "$server" 2> /dev/null; then
	ok "the server goes on after its clients leave"
else
	fail "the server ended when a client left"
	server=
fi
if grep -q 'Broken pipe\|Connection reset' "$dir/err"; then
	ok "the threads saw the clients leave: $(grep -c 'Broken pipe\|Connection reset' "$dir/err") times"
else
	fail "no thread reported a client that left"
fi

if [[ -n $server ]]; then
	threads=$(count_threads)
	sockets=$(find "/proc/$server/fd" -lname 'socket:*' | wc -l)
	if ((threads == 1 && sockets == 1)); then
		ok "one thread and one socket left: the listening one"
	else
		fail "$threads threads and $sockets sockets left, not 1 and 1"
	fi
fi

# Three connections accepted one after the other, with no pause between:
# the server is stopped while they arrive, and they wait in its queue.
[[ -n $server ]] || start_server
kill -STOP "$server"
clients=()
for i in 1 2 3; do
	listen_for "$dir/r$i" 2.5
done
sleep 0.5
kill -CONT "$server"
wait "${clients[@]}" 2> /dev/null
if one_a_second "$dir/r1" 2 && one_a_second "$dir/r2" 2 &&
   one_a_second "$dir/r3" 2; then
	ok "three connections accepted together: each its own thread"
else
	fail "connections accepted together were mixed up: $(cat "$dir"/r? | wc -l) lines in all"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
