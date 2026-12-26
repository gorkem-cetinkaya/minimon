// proccollector.hpp: process-level CPU/memory usage and state collection
#pragma once

#include <string>
#include <vector>

namespace minimon {

    struct ProcData {
        int pid;
        std::string name;
        double cpu_percent;   // share of the whole machine, so one busy core out of four is 25
        double mem_percent;
        char state;           // R running, S sleeping and so on, see proc(5)
    };

    // The fields of /proc/[pid]/stat that are needed here
    struct ProcStat {
        std::string name;
        char state;
        unsigned long utime, stime;
        unsigned long long start;   // since boot, tells a process from a later one with the same PID
    };

    // Snapshot all /proc/[pid]/stat + /proc/[pid]/status entries,
    // calculate cpu% and mem% for each process
    std::vector<ProcData> collectProcesses();

    // A name the way it can be shown: a program chooses its own, and a line break or
    // an escape sequence in it would write to the terminal instead of being read there
    std::string printable(std::string name);

    // Parse one line of /proc/[pid]/stat, false if it is cut short
    bool parseProcStat(const std::string& line, ProcStat& out);

}
