// include/collector.hpp
#pragma once

#include <string>
#include <vector>

namespace minimon {

    struct CPUData {
        unsigned long user, nice, system, idle, iowait, irq, softirq, steal, guest, guest_nice;
    };

    struct MemData {
        unsigned long total, free, available, buffers, cached, swap_total, swap_free;
    };

    struct DiskData {
        unsigned long total;       // filesystem capacity (bytes)
        unsigned long free;        // free bytes
        unsigned long available;   // available to non-root
        unsigned long read_ios;    // completed read I/O operations
        unsigned long write_ios;   // completed write I/O operations
    };

    struct NetData {
        std::string iface;
        unsigned long rx_bytes, rx_packets, tx_bytes, tx_packets;
    };

    struct ConnData {
        int tcp;    // IPv4 bağlantı sayısı
        int tcp6;   // IPv6 bağlantı sayısı
    };

    CPUData collectCPU();
    MemData collectMem();
    DiskData collectDisk(const std::string& path);
    std::vector<NetData> collectNet();
    ConnData collectNetConnections();  // Yeni fonksiyon

} // namespace minimon
