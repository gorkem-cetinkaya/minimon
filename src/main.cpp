#include <iostream>
#include <chrono>
#include <thread>
#include <cstdlib>

#include "../include/cli.hpp"
#include "../include/collector.hpp"
#include "../include/reporter.hpp"

using namespace std;
using namespace minimon;

static void clearScreen() {
    cout << "\033[2J\033[H";
}

static void printOnce(const Options& opts) {

        // CPU
    if (opts.cpu) {
        auto cpu = collectCPU();
        cout << "==== CPU Usage ====\n";
        cout << "user:       " << cpu.user       << '\n';
        cout << "nice:       " << cpu.nice       << '\n';
        cout << "system:     " << cpu.system     << '\n';
        cout << "idle:       " << cpu.idle       << '\n';
        cout << "iowait:     " << cpu.iowait     << '\n';
        cout << "irq:        " << cpu.irq        << '\n';
        cout << "softirq:    " << cpu.softirq    << '\n';
        cout << "steal:      " << cpu.steal      << '\n';
        cout << "guest:      " << cpu.guest      << '\n';
        cout << "guest_nice: " << cpu.guest_nice << "\n\n";
    }

        // Memory
    if (opts.mem) {
        auto mem = collectMem();
        cout << "==== Memory Usage (kB) ====\n";
        cout << "Total:      " << mem.total      << '\n';
        cout << "Free:       " << mem.free       << '\n';
        cout << "Available:  " << mem.available  << '\n';
        cout << "Buffers:    " << mem.buffers    << '\n';
        cout << "Cached:     " << mem.cached     << '\n';
        cout << "Swap Total: " << mem.swap_total << '\n';
        cout << "Swap Free:  " << mem.swap_free  << "\n\n";
    }

        // Disk
    if (opts.disk) {
        auto disk = collectDisk("/");
        cout << "==== Disk Usage (bytes) ====\n";
        cout << "Total:     " << disk.total     << '\n';
        cout << "Free:      " << disk.free      << '\n';
        cout << "Available: " << disk.available << "\n\n";
    }

        // Network
    if (opts.net) {
        auto netv = collectNet();
        cout << "==== Network Interfaces ====\n";
        for (const auto &n : netv) {
            cout << n.iface
                 << ": RX=" << n.rx_bytes
                 << " (" << n.rx_packets << " pkts), "
                 << "TX=" << n.tx_bytes
                 << " (" << n.tx_packets << " pkts)"
                 << '\n';
        }
        cout << '\n';
    }
}

int main(int argc, char *argv[]) {
    Options opts = parseOptions(argc, argv);

    if (opts.help) {
        printHelp();
        return 0;
    }

    if (opts.report) {
        if (opts.format == "json")
            writeJSON(opts);
        else
            writeCSV(opts);
        return 0;
    }

    if (opts.interval > 0) {
        while (true) {
            clearScreen();
            printOnce(opts);
            this_thread::sleep_for(chrono::seconds(opts.interval));
        }
    }

    printOnce(opts);
    return 0;
}
