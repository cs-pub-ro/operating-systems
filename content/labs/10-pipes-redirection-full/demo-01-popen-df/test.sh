#!/usr/bin/env bash
#
# Check the program on the real `df -P`, against the same answer worked out
# with awk, then on an output that is made up, where the answer is known, and
# then on commands that fail.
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

cat > "$dir/fake.txt" <<'END'
Filesystem     1024-blocks      Used Available Capacity Mounted on
/dev/sda2        101590008   5104000  96469520       6% /
tmpfs              4096000         0   4096000       0% /dev/shm
/dev/sda1          1098632    988000    110632      90% /boot/efi
none                     0         0         0       - /sys/kernel/debug
/dev/sdb1        500000000 250000000 250000000      50% /home/student/my data
END

out=$(./df_popen "cat $dir/fake.txt")
if [[ $out == "4 file systems; the fullest is /dev/sda1, on /boot/efi: 90% used" ]]; then
	ok "a made-up output: four file systems, one line with no percentage skipped"
else
	fail "a made-up output: the program said: $out"
fi

expected=$(df -P | awk 'NR > 1 && $5 ~ /^[0-9]+%$/ { p = $5 + 0; if (p > max) max = p } END { print max + 0 }')
out=$(./df_popen)
if [[ $out == *": $expected% used" ]]; then
	ok "the real df: the fullest file system is $expected% used"
else
	fail "the real df: expected $expected%, the program said: $out"
fi

if timeout 10 ./df_popen "no-such-command -P" > /dev/null 2>&1; then
	fail "no error for a command that does not exist"
else
	ok "a command that does not exist is an error"
fi

if timeout 10 ./df_popen "df -P /no/such/directory" > /dev/null 2>&1; then
	fail "no error for a command that fails"
else
	ok "a command that fails is an error"
fi

if timeout 10 ./df_popen true > /dev/null 2>&1; then
	fail "no error for a command that prints nothing"
else
	ok "a command that prints nothing is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
