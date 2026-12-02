#!/usr/bin/env bash
#
# Look at a database file from outside the program that wrote it: how many
# records it holds, and the sum of their ids.  With command files after it,
# the same two numbers are also worked out from the `add` lines in them, to
# compare with.
#
#     ./check_db.sh data.db
#     ./check_db.sh data.db commands-*.txt

set -eu

record=36

if [[ $# -lt 1 ]]; then
	echo "Usage: $0 <database-file> [commands-file]..." >&2
	exit 1
fi

db=$1
shift

size=$(stat -c %s "$db")
echo "file:     $size bytes, $((size / record)) records of $record bytes and $((size % record)) bytes over"

# One record per line, as nine 4-byte integers: the id, and the 32 bytes of
# the name read as if they were numbers.  Only the first column is used.
od -An -v -t d4 -w"$record" "$db" |
	awk '{ sum += $1 } END { printf "in file:  %d records, id sum %d\n", NR, sum }'

if [[ $# -gt 0 ]]; then
	cat "$@" |
		awk '$1 == "add" { n++; sum += $2 } END { printf "commands: %d adds, id sum %d\n", n, sum }'
fi
