#!/usr/bin/env bash
#
# Check the echo server on a UNIX socket: the socket file, round trips
# through it, its removal at the end, a restart over a file left by a
# server that was killed, the permissions of the file, and the same server
# on TCP.  The times of the round trips are printed, not checked.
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

info() {
	echo "info: $1"
}

sock=$dir/echo.sock

# Start the server with arguments "$@"; return when it says it listens.
start_server() {
	: > "$dir/err"
	./echo_server "$@" 2> "$dir/err" &
	server=$!
	for _ in $(seq 50); do
		grep -q 'listening' "$dir/err" && return 0
		kill -0 "$server" 2> /dev/null || break
		sleep 0.1
	done
	server=
	return 1
}

stop_server() {
	kill "-$1" "$server"
	wait "$server" 2> /dev/null
	server=
}

if ! start_server unix "$sock"; then
	echo "the server did not start: $(cat "$dir/err")"
	exit 1
fi

if [[ -S $sock ]]; then
	ok "the server makes a socket file: $(stat -c '%A' "$sock")"
else
	fail "there is no socket file at $sock"
fi

if unix=$(./pingpong unix "$sock" 20000); then
	ok "20000 round trips of 64 bytes through the UNIX socket"
else
	fail "the round trips through the UNIX socket failed"
fi
if ./pingpong unix "$sock" 2000 65536 > /dev/null; then
	ok "2000 round trips of 64 KiB"
else
	fail "round trips of 64 KiB failed"
fi

if ((EUID != 0)); then
	chmod 0 "$sock"
	if ./pingpong unix "$sock" 1 2> "$dir/perm"; then
		fail "connect() worked on a socket file with no permissions"
	elif grep -q 'Permission denied' "$dir/perm"; then
		ok "no write permission on the file, no connection: Permission denied"
	else
		fail "on a socket file with no permissions: $(cat "$dir/perm")"
	fi
	chmod 755 "$sock"
fi

stop_server INT
if [[ ! -e $sock ]]; then
	ok "after SIGINT, the socket file is gone"
else
	fail "after SIGINT, the socket file is still there"
fi

start_server unix "$sock"
stop_server TERM
if [[ ! -e $sock ]]; then
	ok "after SIGTERM, the socket file is gone"
else
	fail "after SIGTERM, the socket file is still there"
fi

# SIGKILL cannot be handled: the file stays, and the next server has to
# remove it before bind().
start_server unix "$sock"
stop_server KILL
if [[ -S $sock ]] && start_server unix "$sock" &&
   ./pingpong unix "$sock" 10 > /dev/null; then
	ok "a server starts over the socket file left by one that was killed"
else
	fail "no server over a stale socket file: $(cat "$dir/err")"
fi
[[ -n $server ]] && stop_server TERM

long=$dir/$(printf 'x%.0s' $(seq 120)).sock
if start_server unix "$long"; then
	fail "a socket path of more than 107 characters was accepted"
	stop_server TERM
else
	ok "a path too long for sun_path is refused: $(cat "$dir/err")"
fi

if start_server tcp 0; then
	port=$(sed -n 's/.*listening on port //p' "$dir/err")
	if tcp=$(./pingpong tcp "$port" 20000); then
		ok "the same server on TCP: 20000 round trips"
		info "$unix"
		info "$tcp"
	else
		fail "the round trips over TCP failed"
	fi
	stop_server TERM
else
	fail "the server did not start on TCP: $(cat "$dir/err")"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
