// collector.cpp: definitions of system-metric collection functions
#include "../include/collector.hpp"
#include "../utils/config.hpp"
#include <sys/statvfs.h>
#include <unistd.h>
#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace std;

namespace minimon {

static ifstream openOrThrow(const char* path) {
    // an unreadable file would otherwise look like a row of zeros
    ifstream file(path);
    if (!file) throw runtime_error(string("cannot read ") + path);
    return file;
}

CPUData parseCPU(istream& in) {
    // read and parse first line of /proc/stat into CPUData
    string line;
    CPUData d{};
    if (getline(in, line)) {
        istringstream ss(line);
        string cpu;
        ss >> cpu
           >> d.user >> d.nice >> d.system >> d.idle
           >> d.iowait >> d.irq >> d.softirq >> d.steal
           >> d.guest >> d.guest_nice;
    }
    return d;
}

CPUData collectCPU() {
    auto file = openOrThrow("/proc/stat");
    return parseCPU(file);
}

CPUUsage cpuUsage(const CPUData& before, const CPUData& after) {
    // share of each state in the jiffies that passed between two samples
    auto grown = [](unsigned long a, unsigned long b) {
        // iowait can go backwards, see proc(5)
        return b > a ? static_cast<double>(b - a) : 0.0;
    };
    CPUUsage u{
        grown(before.user, after.user),       grown(before.nice, after.nice),
        grown(before.system, after.system),   grown(before.idle, after.idle),
        grown(before.iowait, after.iowait),   grown(before.irq, after.irq),
        grown(before.softirq, after.softirq), grown(before.steal, after.steal),
        grown(before.guest, after.guest),     grown(before.guest_nice, after.guest_nice)
    };
    // guest time is already part of user and nice, so it stays out of the total
    const double total = u.user + u.nice + u.system + u.idle + u.iowait + u.irq + u.softirq + u.steal;
    if (total <= 0) return CPUUsage{};
    for (double* v : {&u.user, &u.nice, &u.system, &u.idle, &u.iowait,
                      &u.irq, &u.softirq, &u.steal, &u.guest, &u.guest_nice}) {
        *v = 100.0 * *v / total;
    }
    return u;
}

CPUUsage collectCPUUsage() {
    const auto before = collectCPU();
    this_thread::sleep_for(chrono::milliseconds(DEFAULT_SAMPLE_DELAY_MS));
    return cpuUsage(before, collectCPU());
}

MemData parseMem(istream& in) {
    // iterate /proc/meminfo lines to fill MemData
    string line;
    MemData m{};
    while (getline(in, line)) {
        istringstream ss(line);
        string key, unit;
        unsigned long val = 0;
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

MemData collectMem() {
    auto file = openOrThrow("/proc/meminfo");
    return parseMem(file);
}

void parseDiskIO(istream& in, const function<bool(const string&)>& isDisk, DiskData& d) {
    // add up completed reads and writes of the devices isDisk accepts
    string line;
    while (getline(in, line)) {
        istringstream ss(line);
        long major, minor;
        string dev;
        unsigned long reads_done, reads_merged, sectors_read, ms_read, writes_done;
        ss >> major >> minor >> dev
           >> reads_done >> reads_merged >> sectors_read >> ms_read
           >> writes_done;
        if (!ss || !isDisk(dev)) continue;
        d.read_ios  = d.read_ios.value_or(0) + reads_done;
        d.write_ios = d.write_ios.value_or(0) + writes_done;
    }
}

static bool isWholeDisk(const string& dev) {
    // /proc/diskstats lists sda and its partition sda1, and a read from sda1 is counted in both.
    // only a drive has a "device" link here: partitions, loop, RAM and device-mapper devices don't.
    return access(("/sys/block/" + dev + "/device").c_str(), F_OK) == 0;
}

DiskData collectDisk(const string &path) {
    // use statvfs for capacity, /proc/diskstats for I/O counts
    DiskData d;
    struct statvfs st;
    if (statvfs(path.c_str(), &st) == 0) {
        d.total     = st.f_blocks * st.f_frsize;
        d.free      = st.f_bfree  * st.f_frsize;
        d.available = st.f_bavail * st.f_frsize;
    }
    ifstream f("/proc/diskstats");
    parseDiskIO(f, isWholeDisk, d);
    return d;
}

vector<NetData> parseNet(istream& in) {
    // parse /proc/net/dev for each interface’s bytes/packets
    string line;
    vector<NetData> v;
    getline(in, line);
    getline(in, line);
    while (getline(in, line)) {
        // "  eth0: 1234 ..." and, for long numbers on older kernels, "  eth0:1234 ..."
        const auto colon = line.find(':');
        if (colon == string::npos) continue;
        NetData n{};
        istringstream name(line.substr(0, colon));
        name >> n.iface;
        istringstream ss(line.substr(colon + 1));
        unsigned long skip;
        ss >> n.rx_bytes >> n.rx_packets;
        for (int i = 0; i < 6; ++i) ss >> skip; // errs drop fifo frame compressed multicast
        ss >> n.tx_bytes >> n.tx_packets;
        v.push_back(n);
    }
    return v;
}

vector<NetData> collectNet() {
    auto file = openOrThrow("/proc/net/dev");
    return parseNet(file);
}

int countEstablished(istream& in) {
    // count lines in state 01, so listening and closing sockets stay out
    string line;
    int count = 0;
    getline(in, line); // header
    while (getline(in, line)) {
        istringstream ss(line);
        string slot, local, remote, state;
        if (ss >> slot >> local >> remote >> state && state == "01") ++count;
    }
    return count;
}

ConnData collectNetConnections() {
    auto f4 = openOrThrow("/proc/net/tcp");
    ifstream none;
    // missing where IPv6 is switched off, and then there are none
    auto f6 = access("/proc/net/tcp6", F_OK) == 0 ? openOrThrow("/proc/net/tcp6") : move(none);
    return {countEstablished(f4), countEstablished(f6)};
}

}
