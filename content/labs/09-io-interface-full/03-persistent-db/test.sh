#!/usr/bin/env bash
#
# Check the commit: the bytes of the file against the format, written out by
# hand; the records coming back on the next run; changes that were not
# committed being lost; an empty database; damaged files being refused and
# left as they are; no temporary file left behind; the order of the system
# calls, fsync() before rename(); and a commit that cannot be written
# leaving the previous one in place.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'chmod -R u+w "$dir"; rm -rf "$dir"' EXIT

db=$PWD/db

pass() {
	echo "ok:   $*"
}

fail() {
	echo "FAIL: $*"
	failed=1
}

cd "$dir" || exit 1

"$db" < "$OLDPWD/input.txt" > /dev/null 2>&1
# "SODB", version 1, 3 records: 1 alice, 3 carol, 4 dave.
expected='534f4442010000000300000001000000'
expected+='05000000616c69636503000000050000'
expected+='006361726f6c04000000040000006461'
expected+='7665'
if [[ $(xxd -p db.bin | tr -d '\n') == "$expected" ]]; then
	pass "input.txt: the bytes of db.bin are the format, written out by hand"
else
	fail "input.txt: db.bin is not what the format says"
	xxd db.bin
fi

printf '%s\n' "Database holds 3 record(s) (capacity 4):" "  [1] alice" "  [3] carol" "  [4] dave" > want
if echo print | "$db" 2> /dev/null | cmp -s - want; then
	pass "the next run loads the three records"
else
	fail "the next run does not print the committed records"
fi

printf 'add 5 erin\ndel 1\n' | "$db" > /dev/null 2>&1
if echo print | "$db" 2> /dev/null | cmp -s - want; then
	pass "changes that were not committed are lost"
else
	fail "changes that were not committed reached the file"
fi

printf 'add 5 erin\ndel 1\ncommit\nadd 6 frank\n' | "$db" > /dev/null 2>&1
printf '%s\n' "Database holds 3 record(s) (capacity 4):" "  [3] carol" "  [4] dave" "  [5] erin" > want
if echo print | "$db" 2> /dev/null | cmp -s - want; then
	pass "a second commit replaces the first, and what came after it is lost"
else
	fail "a second commit"
fi

printf 'del 3\ndel 4\ndel 5\ncommit\n' | "$db" > /dev/null 2>&1
if [[ $(xxd -p db.bin) == 534f44420100000000000000 ]]; then
	pass "an empty database is a header with a count of 0"
else
	fail "an empty database: $(xxd -p db.bin)"
fi

name=abcdefghijklmnopqrstuvwxyz01234
printf 'add -7 %s\ncommit\n' "$name" | "$db" > /dev/null 2>&1
if echo print | "$db" 2> /dev/null | grep -q "^  \[-7\] $name$"; then
	pass "a negative id and a name of 31 characters, the longest there is"
else
	fail "a negative id and a name of 31 characters"
fi

if [[ ! -e db.bin.tmp ]]; then
	pass "no temporary file left behind"
else
	fail "db.bin.tmp is still there"
fi

cp db.bin good.bin
for damage in "truncate -s -1" "truncate -s 2" "truncate -s 11"; do
	cp good.bin bad.bin
	$damage bad.bin
	before=$(md5sum < bad.bin)
	if echo print | "$db" bad.bin > /dev/null 2>&1; then
		fail "a damaged file was loaded: $damage"
	elif [[ $(md5sum < bad.bin) != "$before" ]]; then
		fail "a damaged file was changed: $damage"
	fi
done
cp good.bin bad.bin
echo x >> bad.bin
if echo print | "$db" bad.bin > /dev/null 2>&1; then
	fail "a file with bytes after the last record was loaded"
fi
printf 'SODB\2\0\0\0\0\0\0\0' > bad.bin
if echo print | "$db" bad.bin > /dev/null 2>&1; then
	fail "a file of another version was loaded"
fi
echo "hello" > bad.bin
if echo print | "$db" bad.bin > /dev/null 2>&1; then
	fail "a text file was loaded"
fi
((failed)) || pass "damaged files: refused, with a non-zero exit status, and left as they were"

if command -v strace > /dev/null; then
	echo commit | strace -e trace=openat,write,fsync,close,rename -o trace "$db" > /dev/null 2>&1
	order=$(grep -oE '^(fsync|rename)' trace | tr '\n' ' ')
	if [[ $order == "fsync rename " ]] && grep -q 'O_WRONLY|O_CREAT|O_TRUNC' trace; then
		pass "the temporary file is fsync()ed, then renamed over db.bin"
	else
		fail "the order of the system calls: $order"
	fi
fi

if ((EUID != 0)); then
	mkdir ro
	cp good.bin ro/db.bin
	chmod a-w ro
	printf 'add 8 grace\ncommit\n' | "$db" ro/db.bin > /dev/null 2> err
	chmod u+w ro
	if cmp -s good.bin ro/db.bin && grep -q 'commit failed' err; then
		pass "a commit that cannot be written fails, and the previous commit is untouched"
	else
		fail "a commit into a directory that cannot be written: $(cat err)"
	fi
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
