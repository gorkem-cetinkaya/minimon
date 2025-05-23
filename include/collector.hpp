// collector.hpp: declarations of functions that gather raw system metrics
#pragma once

#include <string>
#include <vector>

using namespace std;

namespace minimon {

    struct CPUData {
        unsigned long user, nice, system, idle, iowait, irq, softirq, steal, guest, guest_nice;
    };

    struct MemData {
        unsigned long total, free, available, buffers, cached, swap_total, swap_free;
    };

    struct DiskData {
        unsigned long total;      
        unsigned long free;       
        unsigned long available;  
        unsigned long read_ios;   
        unsigned long write_ios; 
    };

    struct NetData {
        string iface;
        unsigned long rx_bytes, rx_packets, tx_bytes, tx_packets;
    };

    struct ConnData {
        int tcp;   
        int tcp6;   
    };

    // Read /proc/stat and return summed CPU jiffies
    CPUData collectCPU();

    // Read /proc/meminfo and parse memory fields
    MemData collectMem();

    // Use statvfs and /proc/diskstats to get filesystem and I/O totals
    DiskData collectDisk(const string& path);

    // Read /proc/net/dev to get per-interface byte/packet counts
    vector<NetData> collectNet();

    // Count active IPv4 and IPv6 TCP connections by reading /proc/net/tcp and /proc/net/tcp6
    ConnData collectNetConnections(); 

}
