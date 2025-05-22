#pragma once

#include <string>
#include <vector>

namespace minimon {

    struct ProcData {
        int pid;
        std::string name;
        double cpu_percent;
        double mem_percent;
        std::string state;  // process state (R,S,D,Z,...)
    };

    // Collects PID, name, CPU%, mem%, and state for all processes
    std::vector<ProcData> collectProcesses();

} // namespace minimon