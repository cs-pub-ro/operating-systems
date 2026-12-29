#!/usr/bin/env bash
#
# Check the threaded echo server: ten clients connected at the same time,
# each answered while the others wait; twenty clients sending 1 MiB each at
# the same time, all of it back intact; the count of bytes echoed, kept by
# all the threads; and no thread or socket left once the clients have gone.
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
	./echo_threads 0 > "$dir/out" 2> "$dir/err" &
	server=$!
	for _ in $(seq 50); do
		port=$(sed -n 's/.*listening on port //p' "$dir/err")
		[[ -n $port ]] && return 0
		sleep 0.1
	done
	echo "the server did not start: $(cat "$dir/err")"
	exit 1
}

start_server

# Ten connections, all open; then each sends a line and waits for it.
for i in $(seq 10); do
	exec {fd}<> "/dev/tcp/127.0.0.1/$port"
	fds[i]=$fd
done
answered=0
for i in $(seq 10 -1 1); do
	printf 'client %d\n' "$i" >&"${fds[i]}"
	if IFS= read -r -t 2 line <&"${fds[i]}" && [[ $line == "client $i" ]]; then
		answered=$((answered + 1))
	fi
done
threads=$(find "/proc/$server/task" -mindepth 1 -maxdepth 1 | wc -l)
for i in $(seq 10); do
	fd=${fds[i]}
	exec {fd}>&-
done
if ((answered == 10)); then
	ok "ten clients connected together, each answered while the others wait"
else
	fail "$answered of ten clients connected together were answered"
fi
if ((threads == 11)); then
	ok "eleven threads for ten clients: one for each, and the main one"
else
	fail "$threads threads for ten clients, not 11"
fi

# Twenty clients, 1 MiB each, all at the same time.
clients=()
for i in $(seq 20); do
	head -c 1M /dev/urandom > "$dir/in$i"
	(
		exec 3<> "/dev/tcp/127.0.0.1/$port"
		cat "$dir/in$i" >&3 &
		timeout 20 head -c 1048576 <&3 > "$dir/back$i"
		wait
	) &
	clients+=($!)
done
wait "${clients[@]}"
intact=0
for i in $(seq 20); do
	cmp -s "$dir/in$i" "$dir/back$i" && intact=$((intact + 1))
done
if ((intact == 20)); then
	ok "twenty clients at once, 1 MiB each: all of it back, byte for byte"
else
	fail "$intact of twenty clients got their 1 MiB back intact"
fi

sleep 0.5
expected=$((10 * 9 + 1 + 20 * 1048576))
if (( $(stat -c %s "$dir/out") == expected )); then
	ok "the standard output has every byte echoed: $expected"
else
	fail "the standard output has $(stat -c %s "$dir/out") bytes, not $expected"
fi

kill -USR1 "$server"
sleep 0.5
reported=$(sed -n 's/.*\] \([0-9]*\) bytes echoed/\1/p' "$dir/err" | tail -1)
if [[ $reported == "$expected" ]]; then
	ok "SIGUSR1 reports every byte echoed, by all the threads: $reported"
else
	fail "SIGUSR1 reports '$reported' bytes echoed, not $expected"
fi

sleep 0.5
threads=$(find "/proc/$server/task" -mindepth 1 -maxdepth 1 | wc -l)
sockets=$(find "/proc/$server/fd" -lname 'socket:*' | wc -l)
if ((threads == 1 && sockets == 1)); then
	ok "one thread and one socket left once the clients have gone"
else
	fail "$threads threads and $sockets sockets left, not 1 and 1"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
