#!/bin/bash
# Usage: ./run.sh <workload> <ipc> [role]
#   workload: market-data | cpu-intensive | io-intensive
#   ipc:      shm | unix | net
#   role:     consumer (default) | producer
# Output:     results/<workload>-<ipc>-<role>.json (one JSON object per line)

set -euo pipefail

usage() {
	echo "Usage: $0 <market-data|cpu-intensive|io-intensive> <shm|unix|net> [consumer|producer]" >&2
	exit 1
}

[ $# -ge 2 ] || usage
workload=$1
ipc=$2
role=${3:-consumer}

case $workload in
market-data) prefix=md ;;
cpu-intensive) prefix=cpuint ;;
io-intensive) prefix=io ;;
*) usage ;;
esac

case $ipc in
shm) dir=shm ;;
unix) dir=unix-sock ;;
net) dir=net-sock ;;
*) usage ;;
esac

case $role in
consumer | producer) ;;
*) usage ;;
esac

sudo=sudo
[ "$(id -u)" -eq 0 ] && sudo=

root=$(cd "$(dirname "$0")" && pwd)
cd "$root"
bazel build //... >/dev/null

bin=$root/bazel-bin
out=$root/results/$workload-$ipc-$role.json
mkdir -p "$root/results"

pids=()
cleanup() {
	kill "${pids[@]}" 2>/dev/null || true
	wait 2>/dev/null || true
}
trap cleanup EXIT

# Workloads open their input files relative to the variant directory.
cd "$root/$workload/$dir"

"$bin/$workload/$prefix-$ipc-producer" >/dev/null &
producer=$!
pids+=("$producer")
sleep 0.5

"$bin/$workload/$prefix-$ipc-consumer" >/dev/null &
consumer=$!
pids+=("$consumer")

target=$producer
[ "$role" = consumer ] && target=$consumer

$sudo "$bin/observer/observer" "$target" >"$out" &
pids+=("$!")

wait "$consumer" "$producer" || true
# Let the observer emit the last interval.
sleep 1.5

echo "Observer output: $out ($(wc -l <"$out") samples)"
