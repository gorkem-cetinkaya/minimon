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

} 
