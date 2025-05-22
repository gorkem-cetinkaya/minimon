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
#include <cctype>

namespace minimon {

static long getTotalJiffies() {
    std::ifstream f("/proc/stat");
    std::string cpu;
    long user, nice, system, idle, iowait, irq, softirq, steal;
    f >> cpu >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;
    return user + nice + system + idle + iowait + irq + softirq + steal;
}

static long getTotalMemKB() {
    std::ifstream f("/proc/meminfo");
    std::string line, key, unit;
    long total = 0;
    while (std::getline(f, line)) {
        if (line.rfind("MemTotal:", 0) == 0) {
            std::istringstream ss(line);
            ss >> key >> total >> unit;
            break;
        }
    }
    return total;
}

std::vector<ProcData> collectProcesses() {
    struct Tmp { int pid; std::string name; long j1; long rss; std::string state; };
    std::vector<Tmp> tmp;
    long t1 = getTotalJiffies();
    long memTotal = getTotalMemKB();

    DIR* dp = opendir("/proc");
    struct dirent* entry;
    std::string line;
    while (dp && (entry = readdir(dp)) != nullptr) {
        if (!std::isdigit(entry->d_name[0])) continue;
        int pid = std::stoi(entry->d_name);

        // read stat
        std::ifstream fs("/proc/" + std::string(entry->d_name) + "/stat");
        if (!fs) continue;
        std::getline(fs, line);
        std::istringstream ss(line);
        int pid_r; std::string comm; char st;
        long ut, stt;
        ss >> pid_r >> comm >> st;
        for (int i = 0; i < 11; ++i) ss >> ut;
        ss >> ut >> stt;
        long j1 = ut + stt;
        if (comm.front()=='(' && comm.back()==')') comm = comm.substr(1, comm.size()-2);

        // read status
        std::ifstream sf("/proc/" + std::string(entry->d_name) + "/status");
        std::string state_str, statline;
        long rss = 0;
        while (std::getline(sf, statline)) {
            if (statline.rfind("State:", 0)==0) {
                auto pos = statline.find(':');
                state_str = statline.substr(pos+1);
                while (!state_str.empty() && std::isspace(state_str.front())) state_str.erase(0,1);
            } else if (statline.rfind("VmRSS:", 0)==0) {
                std::istringstream s2(statline);
                std::string k,u;
                s2 >> k >> rss >> u;
            }
        }
        tmp.push_back({pid, comm, j1, rss, state_str});
    }
    if (dp) closedir(dp);

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    long t2 = getTotalJiffies();

    std::vector<ProcData> procs;
    for (auto &t: tmp) {
        std::ifstream fs2("/proc/" + std::to_string(t.pid) + "/stat");
        if (!fs2) continue;
        std::getline(fs2, line);
        std::istringstream ss2(line);
        int pid_r2; std::string comm2; char st2;
        long ut2, stt2;
        ss2 >> pid_r2 >> comm2 >> st2;
        for (int i = 0; i < 11; ++i) ss2 >> ut2;
        ss2 >> ut2 >> stt2;
        long j2 = ut2 + stt2;

        double cpu_pct = 0.0, mem_pct = 0.0;
        long diff = t2 - t1;
        if (diff>0) cpu_pct = 100.0*(j2 - t.j1)/diff;
        if (memTotal>0) mem_pct = 100.0*t.rss/memTotal;
        procs.push_back({t.pid, t.name, cpu_pct, mem_pct, t.state});
    }
    return procs;
}

} // namespace minimon