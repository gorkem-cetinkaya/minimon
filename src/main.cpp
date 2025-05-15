#include <iostream>
#include "../include/collector.hpp"

int main() {
    auto cpu = minimon::collectCPU();
    std::cout << "==== CPU Usage ====\n";
    std::cout << "user:       " << cpu.user       << "\n";
    std::cout << "nice:       " << cpu.nice       << "\n";
    std::cout << "system:     " << cpu.system     << "\n";
    std::cout << "idle:       " << cpu.idle       << "\n";
    std::cout << "iowait:     " << cpu.iowait     << "\n";
    std::cout << "irq:        " << cpu.irq        << "\n";
    std::cout << "softirq:    " << cpu.softirq    << "\n";
    std::cout << "steal:      " << cpu.steal      << "\n";
    std::cout << "guest:      " << cpu.guest      << "\n";
    std::cout << "guest_nice: " << cpu.guest_nice << "\n";
    return 0;
}
