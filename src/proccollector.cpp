#include "../include/proccollector.hpp"
#include <dirent.h>
#include <unistd.h>
#include <sys/types.h>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>

using namespace std;

namespace minimon {

// Helper: total CPU jiffies from /proc/stat
static long getTotalJiffies() {
    ifstream f("/proc/stat");
    string cpu;
    long user=0, nice=0, system=0, idle=0, iowait=0, irq=0, softirq=0, steal=0;
    if (f.is_open()) {
        f >> cpu >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;
    }
    return user + nice + system + idle + iowait + irq + softirq + steal;
}

// Not used directly for CPU%, but could be extended
static long getUptimeSeconds() {
    ifstream f("/proc/uptime");
    double up = 0.0;
    if (f.is_open()) {
        f >> up;
    }
    return static_cast<long>(up);
}

vector<ProcData> collectProcesses() {
    struct Tmp { int pid; string name; long jiffies1; long rss_kb; };
    vector<Tmp> tmp;
    long total1 = getTotalJiffies();
    long hz = sysconf(_SC_CLK_TCK);

    // First snapshot: collect pid, name, proc jiffies, rss_kb
    DIR* dp = opendir("/proc");
    if (!dp) return {};
    dirent* entry;
    while ((entry = readdir(dp)) != nullptr) {
        if (!isdigit(entry->d_name[0])) continue;
        int pid = atoi(entry->d_name);
        string statf = string("/proc/") + entry->d_name + "/stat";
        ifstream fs(statf);
        if (!fs.is_open()) continue;
        string line;
        getline(fs, line);
        istringstream ss(line);

        int pid_read; string comm; char state;
        long utime, stime;
        ss >> pid_read >> comm >> state;
        // Skip to utime & stime (fields 14 & 15)
        for (int i = 0; i < 11; ++i) ss >> ws >> line;
        ss >> utime >> stime;
        long jiffies1 = utime + stime;

        // Clean process name
        if (!comm.empty() && comm.front() == '(' && comm.back() == ')') {
            comm = comm.substr(1, comm.size() - 2);
        }

        // RSS memory in kB
        string statusf = string("/proc/") + entry->d_name + "/status";
        ifstream f2(statusf);
        long rss = 0;
        while (getline(f2, line)) {
            if (line.rfind("VmRSS:", 0) == 0) {
                istringstream ss2(line);
                string key, unit;
                ss2 >> key >> rss >> unit;
                break;
            }
        }
        tmp.push_back({pid, comm, jiffies1, rss});
    }
    closedir(dp);

    // Short delay for CPU delta sampling
    this_thread::sleep_for(chrono::milliseconds(100));
    long total2 = getTotalJiffies();

    // Total memory for mem %
    long total_mem_kb = 0;
    ifstream fm("/proc/meminfo");
    string line;
    while (getline(fm, line)) {
        if (line.rfind("MemTotal:", 0) == 0) {
            istringstream ss(line);
            string key, unit;
            ss >> key >> total_mem_kb >> unit;
            break;
        }
    }

    // Second snapshot & compute
    vector<ProcData> procs;
    for (auto &t : tmp) {
        string statf = "/proc/" + to_string(t.pid) + "/stat";
        ifstream fs2(statf);
        if (!fs2.is_open()) continue;
        getline(fs2, line);
        istringstream ss2(line);
        int pid_read; string comm; char state;
        long utime2, stime2;
        ss2 >> pid_read >> comm >> state;
        for (int i = 0; i < 11; ++i) ss2 >> ws >> line;
        ss2 >> utime2 >> stime2;
        long jiffies2 = utime2 + stime2;

        double cpu_pct = 0.0;
        long tot_diff = total2 - total1;
        if (tot_diff > 0) {
            cpu_pct = 100.0 * (jiffies2 - t.jiffies1) / tot_diff;
        }
        double mem_pct = 0.0;
        if (total_mem_kb > 0) {
            mem_pct = 100.0 * t.rss_kb / total_mem_kb;
        }
        procs.push_back({t.pid, t.name, cpu_pct, mem_pct});
    }
    return procs;
}

} // namespace minimon
