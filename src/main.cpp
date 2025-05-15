#include <iostream>
#include "../include/collector.hpp"

int main() {
    // CPU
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
    std::cout << "guest_nice: " << cpu.guest_nice << "\n\n";

    // Memory
    auto mem = minimon::collectMem();
    std::cout << "==== Memory Usage (kB) ====\n";
    std::cout << "Total:      " << mem.total      << "\n";
    std::cout << "Free:       " << mem.free       << "\n";
    std::cout << "Available:  " << mem.available  << "\n";
    std::cout << "Buffers:    " << mem.buffers    << "\n";
    std::cout << "Cached:     " << mem.cached     << "\n";
    std::cout << "Swap Total: " << mem.swap_total << "\n";
    std::cout << "Swap Free:  " << mem.swap_free  << "\n";

    // Disk
    auto disk = minimon::collectDisk("/");
    std::cout << "\n==== Disk Usage (bytes) ====\n";
    std::cout << "Total:     " << disk.total     << "\n";
    std::cout << "Free:      " << disk.free      << "\n";
    std::cout << "Available: " << disk.available << "\n";

    // Network
    auto net = minimon::collectNet();
    std::cout << "\n==== Network Interfaces ====\n";
    for (const auto &n : net) {
        std::cout << n.iface << ": RX=" << n.rx_bytes 
                  << " (" << n.rx_packets << " pkts), "
                  << "TX=" << n.tx_bytes 
                  << " (" << n.tx_packets << " pkts)\n";
    }
    
    return 0;
}
