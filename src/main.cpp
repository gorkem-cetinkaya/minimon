#include <iostream>
#include "../include/cli.hpp"
#include "../include/collector.hpp"

using namespace minimon;

int main(int argc, char *argv[]) {
    // 1) Seçenekleri al
    auto opts = parseOptions(argc, argv);
    if (opts.help) {
        printHelp();
        return 0;
    }

    // 2) CPU bilgisi
    if (opts.cpu) {
        auto cpu = collectCPU();
        std::cout << "==== CPU Usage ====\n";
        std::cout << "user:       " << cpu.user       << '\n';
        std::cout << "nice:       " << cpu.nice       << '\n';
        std::cout << "system:     " << cpu.system     << '\n';
        std::cout << "idle:       " << cpu.idle       << '\n';
        std::cout << "iowait:     " << cpu.iowait     << '\n';
        std::cout << "irq:        " << cpu.irq        << '\n';
        std::cout << "softirq:    " << cpu.softirq    << '\n';
        std::cout << "steal:      " << cpu.steal      << '\n';
        std::cout << "guest:      " << cpu.guest      << '\n';
        std::cout << "guest_nice: " << cpu.guest_nice << "\n\n";
    }

    // 3) Bellek bilgisi
    if (opts.mem) {
        auto mem = collectMem();
        std::cout << "==== Memory Usage (kB) ====\n";
        std::cout << "Total:      " << mem.total      << '\n';
        std::cout << "Free:       " << mem.free       << '\n';
        std::cout << "Available:  " << mem.available  << '\n';
        std::cout << "Buffers:    " << mem.buffers    << '\n';
        std::cout << "Cached:     " << mem.cached     << '\n';
        std::cout << "Swap Total: " << mem.swap_total << '\n';
        std::cout << "Swap Free:  " << mem.swap_free  << "\n\n";
    }

    // 4) Disk bilgisi
    if (opts.disk) {
        auto disk = collectDisk("/");
        std::cout << "==== Disk Usage (bytes) ====\n";
        std::cout << "Total:     " << disk.total     << '\n';
        std::cout << "Free:      " << disk.free      << '\n';
        std::cout << "Available: " << disk.available << "\n\n";
    }

    // 5) Ağ bilgisi
    if (opts.net) {
        auto net = collectNet();
        std::cout << "==== Network Interfaces ====\n";
        for (const auto &n : net) {
            std::cout
                << n.iface
                << ": RX=" << n.rx_bytes
                << " (" << n.rx_packets << " pkts), "
                << "TX=" << n.tx_bytes
                << " (" << n.tx_packets << " pkts)"
                << '\n';
        }
        std::cout << '\n';
    }

    return 0;
}
