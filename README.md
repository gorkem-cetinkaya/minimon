# MiniMon

**MiniMon** is a command-line system monitor for Linux, written in C++17. It reads `/proc`, `/sys` and the file system statistics directly, shows CPU, memory, disk, network and processes, and can write them to a CSV or JSON report. A report that can't be written completely is an error, not a success.

## Features

* **CPU Usage**: user, nice, system, idle, iowait, irq, softirq, steal, guest and guest\_nice, as percentages of the 100 ms between two samples. The first eight add up to 100 %, because guest time is already part of user and nice
* **Memory Usage**: total, free, available, buffers, cached, swap total/free, in kB
* **Disk Usage & I/O**: filesystem capacity, free, available, and the reads and writes completed since boot, counted per drive so that partitions are not added twice
* **Network Interfaces**: RX/TX bytes and packets per interface
* **Top-N Processes**: list top processes by CPU or memory usage, showing PID, name, usage %, and state. CPU is the share of the whole machine: one busy core out of four is 25 %
* **Network Connections**: count of established TCP IPv4 and IPv6 connections
* **Reporting**: export snapshot to CSV or JSON, with ISO8601 timestamp. The file is written beside its place and moved there when it is complete, so a full disk doesn't destroy the previous report. A new report keeps the owner, the group, the permissions and the access list of the one it replaces. If that isn't possible, MiniMon stops and leaves the old one as it is
* **Live Watch**: refresh display at user-defined interval

### What the numbers can't tell

* CPU and process shares are the average of one sample of 100 ms. A process that starts and ends in between is not seen, and two runs right after each other can differ a lot.
* With `-i 2` a round starts every 2 seconds, but the sample still covers only 100 ms of them.
* Reads and writes are counted for devices that `/sys/block` shows as real drives. This was tested on virtual machines with a simple disk, not on RAID, LVM or network storage. Without such a drive the output says `unknown` and a report leaves the value empty, because zero would be a claim.
* How much CPU time and memory MiniMon itself needs was not measured.

## Prerequisites

* Linux (tested on Ubuntu 24.04)
* Docker (optional, for containerized build)
* CMake >= 3.15
* g++ with C++17 support
* **nlohmann/json** (provided via `nlohmann-json3-dev` on Ubuntu)

## Build Instructions

### Local Build

```bash
git clone https://github.com/gorkem-cetinkaya/minimon.git
cd minimon
cmake -S . -B build
cmake --build build
# binary: build/minimon
```

### Docker Build

```bash
docker build -t minimon .
docker run --rm minimon -c -m
docker run --rm --pid host minimon --top-cpu 5
```

A container only sees its own processes and network interfaces. `--pid host` shows the processes of the host, `--net host` its interfaces.

### Tests

```bash
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

The parsers run against known input, for example a process with spaces in its name. The collectors run on the machine itself, where a child process that only burns CPU time has to show up in the list. Reports are also written to `/dev/full`, a device that behaves like a full disk, to a file that may not grow any further halfway through, and over reports that only some people may read. `tests/program.sh` then tries the finished program from the outside. GitHub runs all of this on every push.

## Usage

```text
Usage: minimon [options]
  -c, --cpu              Show CPU usage
  -m, --mem              Show memory usage
  -d, --disk             Show disk usage and I/O counts
  -n, --net              Show network stats and connection counts
  -t, --top-cpu <N>      Show top N processes by CPU
  -T, --top-mem <N>      Show top N processes by memory
  -i, --interval <sec>   Refresh every <sec> seconds
  -r, --report           Write a report file instead of printing
  -f, --format <fmt>     Report format: csv (default) or json
  -o, --output <path>    Report path without extension (default: report)
  -h, --help             Show this help message
Without -c, -m, -d, -n, -t or -T the first four are shown.
-i works with everything that is shown, -r only with -c, -m, -d and -n.
```

| Together | What happens |
|---|---|
| `-m -t 5`, `-t 5 -T 5` | Both are shown |
| `-t 5 -i 2` | The list is refreshed |
| `-r` with `-t`, `-T` or `-i` | Refused, with exit code 1 |
| `-f` or `-o` without `-r` | Refused, with exit code 1 |
| `-o -n` | Refused, because `-n` looks like an option. Write `-o ./-n` for a file with that name |

The exit code is 1 if an option is refused, the system can't be read or the output can't be written. With `-r` it speaks of the report: 0 means that the file is complete, even if the line saying where it is was lost.

### Examples

* **Single snapshot of all metrics**

  ```bash
  ./build/minimon
  ```

* **Refresh every 2 seconds**

  ```bash
  ./build/minimon -c -m -i 2
  ```

* **Top 5 processes by CPU**

  ```bash
  ./build/minimon --top-cpu 5
  ```

* **Top 5 by CPU and by memory, every 2 seconds**

  ```bash
  ./build/minimon -t 5 -T 5 -i 2
  ```

* **Generate JSON report**

  ```bash
  ./build/minimon -r -f json -o reports/report
  ```

## Example Output

From a run on Ubuntu 24.04 with six cores, while MiniMon itself was being compiled:

```text
==== CPU Usage ====
user:        15.6 %
nice:         0.0 %
system:       1.6 %
idle:        82.8 %
iowait:       0.0 %
irq:          0.0 %
softirq:      0.0 %
steal:        0.0 %
guest:        0.0 %
guest_nice:   0.0 %

==== Memory Usage (kB) ====
Total:      8114092
Free:       5717032
Available:  7336892
Buffers:    98768
Cached:     1605856
Swap Total: 0
Swap Free:  0

==== Disk Usage ====
Total:       30083776512 bytes
Free:        27933614080 bytes
Available:   27916836864 bytes
Reads:       6998 since boot
Writes:      88946 since boot

==== Network Interfaces ====
lo: RX=0 (0 pkts), TX=0 (0 pkts)
eth0: RX=176 (2 pkts), TX=0 (0 pkts)

==== Network Connections ====
TCP4:  0 established
TCP6:  0 established
```

`--top-cpu 3` and `--top-mem 3` right after it:

```text
==== Top 3 Processes by CPU ====
1. cc1plus (PID: 25011) - 17.7% [R]
2. dbus-daemon (PID: 540) - 0.0% [S]
3. psimon (PID: 213) - 0.0% [S]
==== Top 3 Processes by Memory ====
1. cc1plus (PID: 25011) - 1.8% [R]
2. dockerd (PID: 1328) - 1.1% [S]
3. containerd (PID: 562) - 0.5% [S]
```

The first lines of the CSV report. The full files are in `reports/`.

```text
metric,field,value,timestamp
cpu,user,14.8,2026-12-24T23:04:25Z
cpu,nice,0,2026-12-24T23:04:25Z
cpu,system,1.6,2026-12-24T23:04:25Z
cpu,idle,83.6,2026-12-24T23:04:25Z
```

## Project Structure

```
minimon/
├── include/                # Public headers
│   ├── cli.hpp             # CLI options and help
│   ├── collector.hpp       # System metrics and their parsers
│   ├── proccollector.hpp   # Process data API
│   └── reporter.hpp        # Reporting APIs
├── src/                    # Implementation
│   ├── main.cpp            # Entry point & UI logic
│   ├── cli.cpp             # parseOptions, printHelp
│   ├── collector.cpp       # CPU, memory, disk, network, connections
│   ├── proccollector.cpp   # collectProcesses
│   └── reporter.cpp        # The reports, and writing a file completely or not at all
├── tests/
│   ├── test_collector.cpp  # Parsers, collectors, options, writing files
│   └── program.sh          # The finished program from the outside
├── utils/config.hpp        # Sample length
├── reports/                # Sample reports
├── CMakeLists.txt          # Build configuration
├── Dockerfile              # Containerized build
└── technical_report.pdf    # Design of the first version, May 2025
```

## License

The code is available under the [MIT License](./LICENSE). The course report, `technical_report.pdf`, is not part of it.
