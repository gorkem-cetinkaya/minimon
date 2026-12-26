// proccollector.cpp: collect per-process CPU%, mem% and state
#include "../include/proccollector.hpp"
#include "../include/collector.hpp"
#include "../utils/config.hpp"
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <cctype>

using namespace std;

namespace minimon {

static unsigned long getTotalJiffies() {
    // sum all jiffy fields from the cpu line of /proc/stat
    const auto c = collectCPU();
    return c.user + c.nice + c.system + c.idle + c.iowait + c.irq + c.softirq + c.steal;
}

bool parseProcStat(const string& line, ProcStat& out) {
    // the name is in parentheses and may contain spaces or parentheses itself,
    // so the other fields are counted from the last ')'
    const auto open = line.find('('), close = line.rfind(')');
    if (open == string::npos || close == string::npos || close < open) return false;
    out.name = line.substr(open + 1, close - open - 1);

    istringstream ss(line.substr(close + 1));
    string skip;
    ss >> out.state;
    for (int i = 0; i < 10; ++i) ss >> skip; // ppid ... cmajflt
    ss >> out.utime >> out.stime;
    for (int i = 0; i < 6; ++i) ss >> skip;  // cutime ... itrealvalue
    return static_cast<bool>(ss >> out.start);
}

string printable(string name) {
    for (char& c : name) if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) c = '?';
    return name;
}

static bool readProcStat(int pid, ProcStat& out) {
    ifstream f("/proc/" + to_string(pid) + "/stat");
    // read to the end, a process may even have a line break in its name
    const string line((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
    return parseProcStat(line, out);
}

vector<ProcData> collectProcesses() {
    // snapshot process stats, wait, snapshot again, compute percentages
    struct Tmp { int pid; ProcStat stat; unsigned long rss; };
    vector<Tmp> tmp;
    const unsigned long t1 = getTotalJiffies();
    const unsigned long memTotal = collectMem().total;

    DIR* dp = opendir("/proc");
    if (!dp) throw runtime_error("cannot read /proc");
    struct dirent* entry;
    while ((entry = readdir(dp)) != nullptr) {
        if (!isdigit(static_cast<unsigned char>(entry->d_name[0]))) continue;
        const int pid = stoi(entry->d_name);

        ProcStat stat;
        if (!readProcStat(pid, stat)) continue;

        ifstream sf("/proc/" + string(entry->d_name) + "/status");
        if (!sf) continue; // gone since the line above
        string statline;
        unsigned long rss = 0; // stays zero for kernel threads, which have no memory of their own
        while (getline(sf, statline)) {
            if (statline.rfind("VmRSS:", 0)==0) {
                istringstream s2(statline);
                string k,u;
                s2 >> k >> rss >> u;
            }
        }
        tmp.push_back({pid, stat, rss});
    }
    closedir(dp);

    this_thread::sleep_for(chrono::milliseconds(DEFAULT_SAMPLE_DELAY_MS));
    const unsigned long t2 = getTotalJiffies();

    vector<ProcData> procs;
    for (auto &t: tmp) {
        ProcStat stat;
        // gone, or its number already belongs to another process
        if (!readProcStat(t.pid, stat) || stat.start != t.stat.start) continue;
        const unsigned long j1 = t.stat.utime + t.stat.stime, j2 = stat.utime + stat.stime;

        double cpu_pct = 0.0, mem_pct = 0.0;
        if (t2 > t1 && j2 > j1) cpu_pct = 100.0*(j2 - j1)/(t2 - t1);
        if (memTotal>0) mem_pct = 100.0*t.rss/memTotal;
        procs.push_back({t.pid, stat.name, cpu_pct, mem_pct, stat.state});
    }
    return procs;
}

}
