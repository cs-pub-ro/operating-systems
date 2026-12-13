#!/usr/bin/env bash
#
# Check that what the program writes through gzip is, once uncompressed, what
# it writes with no argument, and that the file is a whole gzip file.  Then a
# name with a space in it, and an output that cannot be created.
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

program=$PWD/compress
cd "$dir" || exit 1

"$program" > plain.log
if [[ $(wc -l < plain.log) -eq 200000 ]]; then
	ok "no argument: 200000 lines on the standard output"
else
	fail "no argument: $(wc -l < plain.log) lines"
fi

if ! "$program" log.gz; then
	fail "log.gz: exit status $?"
elif ! gzip -t log.gz 2> /dev/null; then
	fail "log.gz: not a whole gzip file"
elif ! zcat log.gz | cmp -s - plain.log; then
	fail "log.gz: the content is not the log"
else
	ok "log.gz: a gzip file of $(stat -c %s log.gz) bytes that holds the log"
fi

if "$program" "my log.gz" && [[ -f "my log.gz" ]] && zcat "my log.gz" | cmp -s - plain.log; then
	ok "a name with a space in it"
else
	fail "a name with a space in it"
fi

"$program" "$dir/no-such-directory/log.gz" > /dev/null 2>&1
status=$?
if [[ $status -eq 0 ]]; then
	fail "no error for an output that cannot be created"
else
	ok "an output that cannot be created is an error (status $status)"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
