#include "../include/collector.hpp"
#include <fstream>
#include <sstream>
#include <iostream>

namespace minimon {

CPUData collectCPU() {
    std::ifstream file("/proc/stat");
    std::string line;
    CPUData data{};

    if (file.is_open()) {
        std::getline(file, line);
        std::istringstream ss(line);
        std::string cpu_label;
        ss >> cpu_label
           >> data.user
           >> data.nice
           >> data.system
           >> data.idle
           >> data.iowait
           >> data.irq
           >> data.softirq
           >> data.steal
           >> data.guest
           >> data.guest_nice;
    } else {
        std::cerr << "ERROR: Could not open /proc/stat.\n";
    }
    return data;
}

MemData collectMem() {
    std::ifstream file("/proc/meminfo");
    std::string line;
    MemData m{}; 

    if (!file.is_open()) {
        std::cerr << "ERROR: Could not open /proc/meminfo.\n";
        return m;
    }

    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string key;
        unsigned long value;
        std::string unit;
        ss >> key >> value >> unit;

        if (key == "MemTotal:")     m.total      = value;
        else if (key == "MemFree:") m.free       = value;
        else if (key == "MemAvailable:") m.available = value;
        else if (key == "Buffers:")     m.buffers   = value;
        else if (key == "Cached:")      m.cached    = value;
        else if (key == "SwapTotal:")   m.swap_total = value;
        else if (key == "SwapFree:")    m.swap_free  = value;
    }
    return m;
}

DiskData collectDisk(const std::string &path) {
    struct statvfs stat;
    DiskData d{};
    if (statvfs(path.c_str(), &stat) != 0) {
        std::cerr << "ERROR: statvfs failed on " << path << "\n";
        return d;
    }
    d.total     = stat.f_blocks * stat.f_frsize;
    d.free      = stat.f_bfree  * stat.f_frsize;
    d.available = stat.f_bavail * stat.f_frsize;
    return d;
}

std::vector<NetData> collectNet() {
    std::ifstream file("/proc/net/dev");
    std::string line;
    std::vector<NetData> netv;

    std::getline(file, line);
    std::getline(file, line);

    while (std::getline(file, line)) {
        std::istringstream ss(line);
        NetData n{};
        char colon;
        ss >> n.iface >> colon
           >> n.rx_bytes >> n.rx_packets;
        for (int i = 0; i < 6; ++i) ss >> std::ws >> line;
        ss >> n.tx_bytes >> n.tx_packets;
        netv.push_back(n);
    }
    return netv;
}

} 
