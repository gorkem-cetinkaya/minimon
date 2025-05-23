# MiniMon

**MiniMon** is a lightweight command-line system monitoring tool for Linux, written in C++. It collects and displays system resource metrics in real-time and can generate periodic reports in CSV or JSON formats.

## Features

* **CPU Usage**: user, system, idle, iowait, irq, softirq, steal, guest, guest\_nice
* **Memory Usage**: total, free, available, buffers, cached, swap total/free
* **Disk Usage & I/O**: filesystem capacity, free, available, read/write IOPS
* **Network Interfaces**: RX/TX bytes and packets per interface
* **Top-N Processes**: list top processes by CPU or memory usage, showing PID, name, usage %, and state
* **Network Connections**: count of active TCP IPv4 and IPv6 connections
* **Reporting**: export snapshot to CSV or JSON, with ISO8601 timestamp
* **Live Watch**: refresh display at user-defined interval

## Prerequisites

* Linux (tested on Ubuntu 24.04)
* Docker (optional, for containerized build)
* CMake >= 3.15
* g++ with C++17 support
* **nlohmann/json** (provided via `nlohmann-json3-dev` on Ubuntu)

## Build Instructions

### Local Build

```bash
git clone <repo-url> minimon
cd minimon
mkdir build && cd build
cmake ..
make
# binary: build/minimon
```

### Docker Build

```bash
docker build -t minimon .
```

## Usage

```text
Usage: minimon [options]
  -c, --cpu            Show CPU usage
  -m, --mem            Show memory usage
  -d, --disk           Show disk usage and I/O stats
  -n, --net            Show network stats & connection counts
  -t, --top-cpu <N>    Top N processes by CPU
  -T, --top-mem <N>    Top N processes by memory
  -i, --interval <sec> Live update interval
  -r, --report         Generate report file
  -f, --format <fmt>   Report format: csv (default) or json
  -o, --output <path>  Report output prefix
  -h, --help           Show this help message
```

### Examples

* **Single snapshot of all metrics**

  ```bash
  ./build/minimon -c -m -d -n
  ```

* **Refresh every 2 seconds**

  ```bash
  ./build/minimon -c -m 2
  ```

* **Top 5 processes by CPU**

  ```bash
  ./build/minimon --top-cpu 5
  ```

* **Generate JSON report**

  ```bash
  ./build/minimon -r -f json -o reports/report
  ```

## Project Structure

```
minimon/
├── include/            # Public headers
│   ├── cli.hpp         # CLI options and help
│   ├── collector.hpp   # Data collection APIs
│   ├── proccollector.hpp # Process data API
│   ├── reporter.hpp    # Reporting APIs
├── src/                # Implementation
│   ├── main.cpp        # Entry point & UI logic
│   ├── collector.cpp   # collectCPU, collectMem, collectDisk, collectNet, collectNetConnections
│   ├── proccollector.cpp # collectProcesses
│   ├── reporter.cpp    # writeCSV, writeJSON
├── CMakeLists.txt      # Build configuration
├── Dockerfile          # Containerized build
├── README.md           # This file
└── reports/            # Sample reports output
```

## Screenshots

- **Overview:** screenshots/overview.png  
- **Top 5 CPU:** screenshots/top-cpu.png  
- **Top 5 Memory:** screenshots/top-mem.png  
- **Live Watch (2 s):** screenshots/watch.png  
- **Disk I/O Stats:** screenshots/disk.png  
- **Network + Connections:** screenshots/net.png  
- **CSV Report:** screenshots/report-csv.png  
- **JSON Report:** screenshots/report-json.png  
