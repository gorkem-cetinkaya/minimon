// main.cpp — CLI dispatcher, live watch and report handling
#include <iostream>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <algorithm>

#include "../include/cli.hpp"
#include "../include/collector.hpp"
#include "../include/reporter.hpp"
#include "../include/proccollector.hpp"

using namespace std;
using namespace minimon;

static void clearScreen() {
    // ANSI codes to clear terminal and move cursor home
    cout << "\033[2J\033[H";
}

static void printOnce(const Options& opts) {
    // print all enabled metrics one time
    if (opts.cpu) {
        auto c = collectCPU();
        cout << "==== CPU Usage ====" << '\n'
             << "user:       " << c.user       << '\n'
             << "nice:       " << c.nice       << '\n'
             << "system:     " << c.system     << '\n'
             << "idle:       " << c.idle       << '\n'
             << "iowait:     " << c.iowait     << '\n'
             << "irq:        " << c.irq        << '\n'
             << "softirq:    " << c.softirq    << '\n'
             << "steal:      " << c.steal      << '\n'
             << "guest:      " << c.guest      << '\n'
             << "guest_nice: " << c.guest_nice << "\n\n";
    }
    if (opts.mem) {
        auto m = collectMem();
        cout << "==== Memory Usage (kB) ====" << '\n'
             << "Total:      " << m.total      << '\n'
             << "Free:       " << m.free       << '\n'
             << "Available:  " << m.available  << '\n'
             << "Buffers:    " << m.buffers    << '\n'
             << "Cached:     " << m.cached     << '\n'
             << "Swap Total: " << m.swap_total << '\n'
             << "Swap Free:  " << m.swap_free  << "\n\n";
    }
    if (opts.disk) {
        auto d = collectDisk("/");
        cout << "==== Disk Usage ====" << '\n'
             << "Total:       " << d.total     << " bytes\n"
             << "Free:        " << d.free      << " bytes\n"
             << "Available:   " << d.available << " bytes\n"
             << "Read IOPS:   " << d.read_ios  << " ops\n"
             << "Write IOPS:  " << d.write_ios << " ops\n\n";
    }
    if (opts.net) {
        auto netv = collectNet();
        cout << "==== Network Interfaces ====" << '\n';
        for (const auto &n : netv) {
            cout << n.iface << ": RX=" << n.rx_bytes << " (" << n.rx_packets << " pkts), "
                 << "TX=" << n.tx_bytes << " (" << n.tx_packets << " pkts)" << '\n';
        }
        cout << '\n';
        auto conns = collectNetConnections();
        cout << "==== Network Connections ====" << '\n'
             << "TCP4:  " << conns.tcp  << " connections\n"
             << "TCP6:  " << conns.tcp6 << " connections\n\n";
    }

}

int main(int argc, char* argv[]) {
    // entry point: parse opts, then dispatch to help/top/report/watch modes
    Options opts = parseOptions(argc, argv);
    if (opts.help) {
        printHelp();
        return 0;
    }

    if (opts.top_cpu > 0 || opts.top_mem > 0) {
        auto procs = collectProcesses();
        if (opts.top_cpu > 0) {
            sort(procs.begin(), procs.end(),
                 [](const ProcData &a, const ProcData &b) { return a.cpu_percent > b.cpu_percent; });
            cout << "==== Top " << opts.top_cpu << " Processes by CPU ====" << '\n';
            for (int i = 0; i < opts.top_cpu && i < (int)procs.size(); ++i) {
                const auto &p = procs[i];
                cout << i+1 << ". " << p.name
                     << " (PID: " << p.pid << ") - "
                     << p.cpu_percent << "% [" << p.state[0] << "]\n";
            }
            return 0;
        }
        if (opts.top_mem > 0) {
            sort(procs.begin(), procs.end(),
                 [](const ProcData &a, const ProcData &b) { return a.mem_percent > b.mem_percent; });
            cout << "==== Top " << opts.top_mem << " Processes by Memory ====" << '\n';
            for (int i = 0; i < opts.top_mem && i < (int)procs.size(); ++i) {
                const auto &p = procs[i];
                cout << i+1 << ". " << p.name
                     << " (PID: " << p.pid << ") - "
                     << p.mem_percent << "%\n";
            }
            return 0;
        }
    }

    if (opts.report) {
        if (opts.format == "json") writeJSON(opts);
        else                        writeCSV(opts);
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
