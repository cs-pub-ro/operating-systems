#!/usr/bin/env bash
#
# Check the listing against stat, which prints the same three things about a
# file when asked: the type and permissions, the size and the name.  The
# directory listed holds one file of every type that can be made without
# being root, with permissions of several kinds.  The order of the entries
# is whatever the directory gives, so both lists are sorted first.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'chmod -R u+rwx "$dir"; rm -rf "$dir"' EXIT

mkdir "$dir/d"
(
	cd "$dir/d" || exit 1
	: > empty
	head -c 12345 /dev/zero > data
	printf '#!/bin/sh\n' > script
	chmod 755 script
	head -c 10 /dev/zero > secret
	chmod 600 secret
	head -c 10 /dev/zero > read-only
	chmod 444 read-only
	head -c 10 /dev/zero > nothing
	chmod 000 nothing
	: > .hidden
	mkdir subdirectory
	ln -s data link-to-data
	ln -s no-such-file broken-link
	mkfifo fifo
)

expected() {
	(cd "$1" && find . -maxdepth 1 -printf '%f\n' | sed 's/^\.$/./' |
		while read -r name; do stat -c '%A %10s %n' "$name"; done
	stat -c '%A %10s ..' "$1/..") | sort
}

if cmp -s <(expected "$dir/d") <(./ls "$dir/d" | sort); then
	echo "ok:   a directory with a file of every type"
else
	echo "FAIL: a directory with a file of every type"
	diff <(expected "$dir/d") <(./ls "$dir/d" | sort) | sed 's/^/    /'
	failed=1
fi

# With no argument, the current directory.
if cmp -s <(expected "$dir/d") <(here=$PWD; cd "$dir/d" && "$here/ls" | sort); then
	echo "ok:   no argument: the current directory"
else
	echo "FAIL: no argument: the current directory"
	failed=1
fi

if ./ls "$dir/missing" > /dev/null 2>&1; then
	echo "FAIL: no error for a directory that does not exist"
	failed=1
else
	echo "ok:   a directory that does not exist is an error"
fi

if ./ls "$dir/d/data" > /dev/null 2>&1; then
	echo "FAIL: no error for a file that is not a directory"
	failed=1
else
	echo "ok:   a file that is not a directory is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
