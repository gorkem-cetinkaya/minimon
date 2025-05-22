#include "../include/collector.hpp"
#include <sys/statvfs.h>
#include <fstream>
#include <sstream>

using namespace std;

namespace minimon {

CPUData collectCPU() {
    ifstream file("/proc/stat");
    string line;
    CPUData d{};
    if (getline(file, line)) {
        istringstream ss(line);
        string cpu;
        ss >> cpu
           >> d.user >> d.nice >> d.system >> d.idle
           >> d.iowait >> d.irq >> d.softirq >> d.steal
           >> d.guest >> d.guest_nice;
    }
    return d;
}

MemData collectMem() {
    ifstream file("/proc/meminfo");
    string line;
    MemData m{};
    while (getline(file, line)) {
        istringstream ss(line);
        string key, unit;
        unsigned long val;
        ss >> key >> val >> unit;
        if      (key == "MemTotal:")     m.total      = val;
        else if (key == "MemFree:")      m.free       = val;
        else if (key == "MemAvailable:") m.available  = val;
        else if (key == "Buffers:")      m.buffers    = val;
        else if (key == "Cached:")       m.cached     = val;
        else if (key == "SwapTotal:")    m.swap_total = val;
        else if (key == "SwapFree:")     m.swap_free  = val;
    }
    return m;
}

DiskData collectDisk(const string &path) {
    DiskData d{0,0,0,0,0};
    // 1) filesystem capacity
    struct statvfs st;
    if (statvfs(path.c_str(), &st) == 0) {
        d.total     = st.f_blocks * st.f_frsize;
        d.free      = st.f_bfree  * st.f_frsize;
        d.available = st.f_bavail * st.f_frsize;
    }
    // 2) /proc/diskstats ile I/O sayacı (tüm cihazları dahil ediyoruz)
    ifstream f("/proc/diskstats");
    string line;
    while (getline(f, line)) {
        istringstream ss(line);
        long major, minor;
        string dev;
        long reads_done, reads_merged, sectors_read, ms_read;
        long writes_done, writes_merged, sectors_written, ms_written;
        ss >> major >> minor >> dev
           >> reads_done >> reads_merged >> sectors_read >> ms_read
           >> writes_done >> writes_merged >> sectors_written >> ms_written;
        d.read_ios  += reads_done;
        d.write_ios += writes_done;
    }
    return d;
}

vector<NetData> collectNet() {
    ifstream file("/proc/net/dev");
    string line;
    vector<NetData> v;
    getline(file, line);
    getline(file, line);
    while (getline(file, line)) {
        istringstream ss(line);
        NetData n{};
        char colon;
        ss >> n.iface >> colon
           >> n.rx_bytes >> n.rx_packets;
        for (int i = 0; i < 6; ++i) ss >> ws >> line;
        ss >> n.tx_bytes >> n.tx_packets;
        v.push_back(n);
    }
    return v;
}

ConnData collectNetConnections() {
    ConnData c{0,0};
    string line;
    // IPv4 bağlantıları
    ifstream f4("/proc/net/tcp");
    if (f4.is_open()) {
        getline(f4, line); // header
        while (getline(f4, line)) {
            if (!line.empty()) c.tcp++;
        }
    }
    // IPv6 bağlantıları
    ifstream f6("/proc/net/tcp6");
    if (f6.is_open()) {
        getline(f6, line);
        while (getline(f6, line)) {
            if (!line.empty()) c.tcp6++;
        }
    }
    return c;
}

} // namespace minimon
