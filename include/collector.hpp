#pragma once

#include <string>
#include <vector>

namespace minimon {

    struct CPUData {
        unsigned long user;
        unsigned long nice;
        unsigned long system;
        unsigned long idle;
        unsigned long iowait;
        unsigned long irq;
        unsigned long softirq;
        unsigned long steal;
        unsigned long guest;
        unsigned long guest_nice;
    };

    CPUData collectCPU();

}
