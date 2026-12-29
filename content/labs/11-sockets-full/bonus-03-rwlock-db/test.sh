#!/usr/bin/env bash
#
# Check the database server behind a read-write lock: the checks of
# exercise 03, then GET requests from several clients served in parallel,
# and PUT and COMMIT answered while readers keep the server busy.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
server=

cleanup() {
	[[ -n $server ]] && kill "$server" 2> /dev/null
	chmod -R u+w "$dir"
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

# Start the server on the database file $1.
start_server() {
	: > "$dir/err"
	./db_server 0 "$1" 2> "$dir/err" &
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

stop_server() {
	kill "$server"
	wait "$server" 2> /dev/null
	server=
}

# Send the commands in $1 on one connection, and print the replies.
session() {
	local n

	n=$(printf '%s' "$1" | grep -c '')
	exec 3<> "/dev/tcp/127.0.0.1/$port"
	printf '%s' "$1" >&3
	timeout 5 head -n "$n" <&3
	exec 3>&-
}

# Records in a database file, and the sum of their ids, with od.
file_summary() {
	od -A n -v -t d4 -w36 "$1" | awk '{ n++; sum += $1 } END { print n + 0, sum + 0 }'
}

db=$dir/data.db
if ! start_server "$db"; then
	echo "the server did not start: $(cat "$dir/err")"
	exit 1
fi

replies=$(session $'PUT 1 alice\nPUT 2 bob\nGET 1\nGET 3\nPUT 1 alicia\nGET 1\nDELETE 2\nDELETE 2\nGET 2\n')
if [[ $replies == $'OK\nOK\nOK alice\nNOT_FOUND\nOK\nOK alicia\nOK\nNOT_FOUND\nNOT_FOUND' ]]; then
	ok "PUT, GET and DELETE give the right replies"
else
	fail "the replies to PUT, GET and DELETE were: ${replies//$'\n'/ }"
fi

replies=$(session $'GET\nGET 1 2\nPUT 3\nPUT 3 a b\nPUT 3 a23456789012345678901234567890123\nget 1\nHELLO\n')
if [[ $(grep -c '^ERROR' <<< "$replies") == 7 ]]; then
	ok "seven malformed commands, seven ERROR replies"
else
	fail "the replies to malformed commands were: ${replies//$'\n'/ }"
fi

long=$(printf 'PUT 4 %0300d' 0)
replies=$(session "$long"$'\nGET 1\n')
if [[ $replies == $'ERROR line too long\nOK alicia' ]]; then
	ok "a line of 306 characters is refused, and the next command works"
else
	fail "after a line that is too long, the replies were: ${replies//$'\n'/ }"
fi

# One command in three pieces, then three commands in one piece.
exec 3<> "/dev/tcp/127.0.0.1/$port"
printf 'PU' >&3
sleep 0.2
printf 'T 5 ca' >&3
sleep 0.2
printf 'rol\n' >&3
printf 'GET 5\nGET 1\nGET 9\n' >&3
replies=$(timeout 5 head -n 4 <&3)
exec 3>&-
if [[ $replies == $'OK\nOK carol\nOK alicia\nNOT_FOUND' ]]; then
	ok "a command in three pieces, then three commands in one"
else
	fail "commands in pieces and together gave: ${replies//$'\n'/ }"
fi

exec 3<> "/dev/tcp/127.0.0.1/$port"
printf 'QUIT\nGET 1\n' >&3
replies=$(timeout 5 cat <&3)
exec 3>&-
if [[ $replies == 'OK bye' ]]; then
	ok "QUIT: one reply, then the server closes the connection"
else
	fail "after QUIT, the server sent: ${replies//$'\n'/ }"
fi

replies=$(session $'COMMIT\n')
if [[ $replies == 'OK 2 records' && $(file_summary "$db") == '2 6' ]]; then
	ok "COMMIT writes 2 records of 36 bytes, ids 1 and 5"
else
	fail "COMMIT replied '$replies', and the file holds $(file_summary "$db") (records, id sum)"
fi
if [[ ! -e $db.tmp ]]; then
	ok "no temporary file is left after COMMIT"
else
	fail "$db.tmp is left after COMMIT"
fi

session $'PUT 7 dave\n' > /dev/null
stop_server
start_server "$db"
replies=$(session $'GET 1\nGET 5\nGET 7\n')
if [[ $replies == $'OK alicia\nOK carol\nNOT_FOUND' ]]; then
	ok "after a restart: what was committed is there, what was not is gone"
else
	fail "after a restart, the replies were: ${replies//$'\n'/ }"
fi

# Eight clients at the same time, each adding 2000 records, then reading
# them back.
clients=()
for c in $(seq 0 7); do
	{
		for i in $(seq 0 1999); do
			printf 'PUT %d c%d\n' $((1000 + c * 2000 + i)) "$c"
		done
		for i in $(seq 0 1999); do
			printf 'GET %d\n' $((1000 + c * 2000 + i))
		done
	} > "$dir/cmd$c"
	(
		exec 3<> "/dev/tcp/127.0.0.1/$port"
		cat "$dir/cmd$c" >&3 &
		timeout 20 head -n 4000 <&3 > "$dir/rep$c"
		wait
	) &
	clients+=($!)
done
wait "${clients[@]}"
good=0
for c in $(seq 0 7); do
	if [[ $(grep -c '^OK$' "$dir/rep$c") == 2000 &&
	      $(grep -c "^OK c$c\$" "$dir/rep$c") == 2000 ]]; then
		good=$((good + 1))
	fi
done
replies=$(session $'COMMIT\n')
if ((good == 8)) && [[ $replies == 'OK 16002 records' ]]; then
	ok "eight clients at once, 16000 PUT and 16000 GET, all answered right"
else
	fail "$good of eight clients got every reply right; COMMIT replied '$replies'"
fi
expected=$((1 + 5 + (1000 + 16999) * 16000 / 2))
if [[ $(file_summary "$db") == "16002 $expected" ]]; then
	ok "the file holds the 16002 records, id sum $expected"
else
	fail "the file holds $(file_summary "$db") (records, id sum), not 16002 $expected"
fi

# Readers in parallel: 8 clients answered faster than 1, on a database
# large enough for a GET to take longer than its round trip.
stop_server
./db_bench fill "$dir/bench.db" 50000 > /dev/null
start_server "$dir/bench.db"
one=$(./db_bench run "$port" 1 1 50000)
eight=$(./db_bench run "$port" 8 1 50000)
rate1=$(awk '{ print $7 }' <<< "$one")
rate8=$(awk '{ print $7 }' <<< "$eight")
if (( $(nproc) < 4 )); then
	echo "skip: fewer than 4 processors, no point in timing parallel readers"
elif ((rate8 > 3 * rate1)); then
	ok "GET with 8 readers: $rate8 per second, against $rate1 with one"
else
	fail "GET with 8 readers: $rate8 per second, not much more than $rate1 with one"
fi

if out=$(./db_bench run "$port" 8 1 50000 put) &&
   out2=$(./db_bench run "$port" 8 1 50000 commit); then
	ok "PUT and COMMIT get answers while 8 readers keep the server busy"
	echo "info: $(tail -1 <<< "$out")"
	echo "info: $(tail -1 <<< "$out2")"
else
	fail "PUT or COMMIT failed under load: $out $out2"
fi
if [[ $(file_summary "$dir/bench.db") == "50000 1249975000" ]]; then
	ok "after COMMIT under load, the file holds the 50000 records"
else
	fail "after COMMIT under load, the file holds $(file_summary "$dir/bench.db") (records, id sum)"
fi
stop_server

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
