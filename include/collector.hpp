#pragma once
#include <string>
#include <vector>

namespace minimon {

    struct CPUData {
        unsigned long user, nice, system, idle;
        unsigned long iowait, irq, softirq, steal;
        unsigned long guest, guest_nice;
    };

    struct MemData {
        unsigned long total;
        unsigned long free;
        unsigned long available;
        unsigned long buffers;
        unsigned long cached;
        unsigned long swap_total;
        unsigned long swap_free;
    };

    struct DiskData {
        unsigned long total;      
        unsigned long free;       
        unsigned long available; 
    };

    struct NetData {
        std::string iface;
        unsigned long rx_bytes;
        unsigned long tx_bytes;
        unsigned long rx_packets;
        unsigned long tx_packets;
    };

    CPUData collectCPU();
    MemData  collectMem();
    DiskData collectDisk(const std::string &path = "/");     
    std::vector<NetData> collectNet();        
}
