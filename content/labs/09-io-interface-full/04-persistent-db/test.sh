#!/usr/bin/env bash
#
# Check the database file against what the command files say should be in
# it, from outside the program: the file holds one record of 36 bytes for
# every `add` line, the sum of the ids in it is the sum of the ids in those
# lines, and every `find` finds its record.  Then the same again on the file
# the first run left, which is the point of the exercise: the records of the
# first run have to be there, and be found.  A race does not show on every
# run, so all of it is repeated.
#
# This recreates the commands-*.txt files, and uses a database file of its
# own.
#
#     ./test.sh

set -u

runs=5
failed=0
db=$(mktemp --suffix=.db)
trap 'rm -f "$db"' EXIT

./gen_commands.sh 8 500 > /dev/null

adds=$(cat commands-*.txt | grep -c '^add ')
finds=$(cat commands-*.txt | grep -c '^find ')
sum=$(cat commands-*.txt | awk '$1 == "add" { sum += $2 } END { printf "%d\n", sum }')

expect() {
	local what=$1 pattern=$2 out=$3

	if ! grep -q "$pattern" <<< "$out"; then
		echo "FAIL: $what: expected '$pattern', got:"
		printf '%s\n' "$out" | sed 's/^/    /'
		failed=1
	fi
}

for ((run = 1; run <= runs; run++)); do
	rm -f "$db"

	for ((pass = 1; pass <= 2; pass++)); do
		out=$(./db "$db" commands-*.txt 2>&1)
		status=$?
		if [[ $status -ne 0 ]]; then
			echo "FAIL: run $run, pass $pass: exit status $status"
			failed=1
			continue
		fi
		expect "run $run, pass $pass" "^records: $(((pass - 1) * adds)) at the start, $((pass * adds)) now\$" "$out"
		expect "run $run, pass $pass" "^finds:   $finds, found $finds\$" "$out"
		expect "run $run, pass $pass" "^errors:  0\$" "$out"

		check=$(./check_db.sh "$db")
		expect "run $run, pass $pass" "^file:     $((pass * adds * 36)) bytes, $((pass * adds)) records of 36 bytes and 0 bytes over\$" "$check"
		expect "run $run, pass $pass" "^in file:  $((pass * adds)) records, id sum $((pass * sum))\$" "$check"
	done
done
echo "ok:   $runs runs of two passes, 8 threads: $adds records and then $((2 * adds)), all finds found"

# With no command files the program only reports what the file holds.
out=$(./db "$db" 2>&1)
expect "no command files" "^records: $((2 * adds)) at the start, $((2 * adds)) now\$" "$out"
echo "ok:   no command files: the records are still there"

# A file that is not a whole number of records is not a database.
printf 'x' >> "$db"
if ./db "$db" > /dev/null 2>&1; then
	echo "FAIL: no error for a file that is not a whole number of records"
	failed=1
else
	echo "ok:   a file with a byte too many is refused"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
