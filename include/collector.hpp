#pragma once
#include <string>
#include <vector>

namespace minimon {

    struct CPUData {
        unsigned long user, nice, system, idle;
        unsigned long iowait, irq, softirq, steal;
        unsigned long guest, guest_nice;
    };

    struct MemData {
        unsigned long total;
        unsigned long free;
        unsigned long available;
        unsigned long buffers;
        unsigned long cached;
        unsigned long swap_total;
        unsigned long swap_free;
    };

    CPUData collectCPU();
    MemData  collectMem();

}
