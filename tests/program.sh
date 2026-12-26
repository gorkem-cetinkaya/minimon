#!/bin/sh
# The finished program from the outside: what it prints, what it refuses, and what it says when a disk is full.
# usage: program.sh path/to/minimon
minimon=$1
folder=$(mktemp -d) || exit 1
trap 'rm -rf "$folder"' EXIT
cd "$folder" || exit 1
failures=0

# run <expected exit code> <arguments>, output in out and err
run() {
    expected=$1; shift
    timeout 20 "$minimon" "$@" > out 2> err
    code=$?
    if [ "$code" -ne "$expected" ]; then
        echo "minimon $*: exit code $code, expected $expected"; cat err; failures=$((failures + 1))
    fi
}
has()  { grep -q -- "$2" "$1" || { echo "\"$2\" is missing in $1"; cat "$1"; failures=$((failures + 1)); }; }
lacks() { if grep -q -- "$2" "$1"; then echo "\"$2\" should not be in $1"; failures=$((failures + 1)); fi; }
absent() { if [ -e "$1" ]; then echo "$1 should not exist"; failures=$((failures + 1)); fi; }

run 0 --help;          has out "Usage: minimon"
run 0 -m;              has out "Memory Usage"; lacks out "CPU Usage"
run 0 -t 2 -T 2;       has out "Top 2 Processes by CPU"; has out "Top 2 Processes by Memory"; lacks out "Memory Usage"
run 0 -m -t 1;         has out "Memory Usage"; has out "Top 1 Processes by CPU"

# together with something they can't do, options are refused and nothing is written
run 1 -t 2 -r -f json -o top;  has err "report"; absent top.json
run 1 -i 1 -r -o watch;        has err "interval"; absent watch.csv
run 1 -f json;                 has err "--report"
run 1 -i zero;                 has err "zero"
run 1 -m -r -o "";             has err "output"; absent .csv
run 1 -m -r -o -n;             has err "./-n"; absent ./-n.csv

# a list can be watched as well
timeout 3 "$minimon" -i 1 -T 1 > out 2> err
[ "$(grep -c 'by Memory' out)" -ge 2 ] || { echo "-i 1 -T 1 was not repeated"; failures=$((failures + 1)); }

run 0 -m -r -o report;         has report.csv "^mem,total,"; has out "CSV report written to report.csv"
run 0 -m -r -f json -o report; has report.json '"memory"'; has out "JSON report written to report.json"

# A program has to be able to read both files, not only grep.
if command -v python3 > /dev/null; then
    python3 - <<'END' || { echo "a report can't be parsed"; failures=$((failures + 1)); }
import csv, json
assert json.load(open("report.json"))["memory"]["total"] > 0
rows = list(csv.DictReader(open("report.csv")))
assert len(rows) == 7 and all(row["metric"] == "mem" and int(row["value"]) >= 0 and row["timestamp"].endswith("Z") for row in rows)
END
fi

# A report that only its owner could read stays that way when a new one takes its place.
umask 022
for format in csv json; do
    chmod 600 report.$format
    run 0 -m -r -f $format -o report
    [ "$(stat -c %a report.$format)" = 600 ] || { echo "report.$format is open to others now"; failures=$((failures + 1)); }
done

# A program can have a line break in its name, but not in this list.
odd=$(printf 'odd\nname')
cp "$(command -v sh)" "$odd"
timeout 10 "./$odd" -c 'while :; do :; done' &
run 0 -t 3;                    has out "odd?name (PID"
kill $! 2> /dev/null

# With -r the exit code speaks of the report, not of the line that says where it is.
timeout 20 "$minimon" -m -r -o quiet > /dev/full || { echo "a complete report was called a failure"; failures=$((failures + 1)); }
has quiet.csv "^mem,swap_free,"

# /dev/full takes nothing, like a disk without space. Both formats used to call this a success.
ln -s /dev/full full.csv
ln -s /dev/full full.json
run 1 -m -r -o full;           lacks out "written"; has err "full.csv"
run 1 -m -r -f json -o full;   lacks out "written"; has err "full.json"
timeout 20 "$minimon" -m > /dev/full 2> err && { echo "lost output was called a success"; failures=$((failures + 1)); }

[ "$failures" -eq 0 ] && echo "All tests passed."
exit "$failures"
