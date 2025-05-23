// proccollector.hpp: process-level CPU/memory usage and state collection
#pragma once

#include <string>
#include <vector>

using namespace std;

namespace minimon {

    struct ProcData {
        int pid;
        string name;
        double cpu_percent;
        double mem_percent;
        string state;
    };

    // Snapshot all /proc/[pid]/stat + /proc/[pid]/status entries,
    // calculate cpu% and mem% for each process
    vector<ProcData> collectProcesses();

} 