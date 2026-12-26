// collector.hpp: declarations of functions that gather raw system metrics
#pragma once

#include <functional>
#include <istream>
#include <optional>
#include <string>
#include <vector>

namespace minimon {

    // Jiffies per state since boot, in the order /proc/stat lists them
    struct CPUData {
        unsigned long user, nice, system, idle, iowait, irq, softirq, steal, guest, guest_nice;
    };

    // The same states as percentages of the time between two samples
    struct CPUUsage {
        double user, nice, system, idle, iowait, irq, softirq, steal, guest, guest_nice;
    };

    struct MemData {
        unsigned long total, free, available, buffers, cached, swap_total, swap_free;
    };

    // Empty where the system gave no answer, which is not the same as zero
    struct DiskData {
        std::optional<unsigned long> total;
        std::optional<unsigned long> free;
        std::optional<unsigned long> available;
        std::optional<unsigned long> read_ios;   // completed reads since boot
        std::optional<unsigned long> write_ios;  // completed writes since boot
    };

    struct NetData {
        std::string iface;
        unsigned long rx_bytes, rx_packets, tx_bytes, tx_packets;
    };

    struct ConnData {
        int tcp;
        int tcp6;
    };

    // Read /proc/stat and return summed CPU jiffies
    CPUData collectCPU();

    // Compare two samples taken DEFAULT_SAMPLE_DELAY_MS apart
    CPUUsage collectCPUUsage();

    // Read /proc/meminfo and parse memory fields
    MemData collectMem();

    // Use statvfs and /proc/diskstats to get filesystem and I/O totals
    DiskData collectDisk(const std::string& path);

    // Read /proc/net/dev to get per-interface byte/packet counts
    std::vector<NetData> collectNet();

    // Count established IPv4 and IPv6 TCP connections by reading /proc/net/tcp and /proc/net/tcp6
    ConnData collectNetConnections();

    // The parsing behind the functions above, separate so it can be tested without a live /proc
    CPUData parseCPU(std::istream& in);
    CPUUsage cpuUsage(const CPUData& before, const CPUData& after);
    MemData parseMem(std::istream& in);
    void parseDiskIO(std::istream& in, const std::function<bool(const std::string&)>& isDisk, DiskData& d);
    std::vector<NetData> parseNet(std::istream& in);
    int countEstablished(std::istream& in);

}
