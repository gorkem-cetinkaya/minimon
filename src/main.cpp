// main.cpp: CLI dispatcher, live watch and report handling
#include <iostream>
#include <chrono>
#include <thread>
#include <algorithm>
#include <iomanip>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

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

static string orUnknown(const optional<unsigned long>& value, const char* unit) {
    return value ? to_string(*value) + unit : "unknown";
}

static void printTop(vector<ProcData> procs, int count, double ProcData::*share, const char* what) {
    sort(procs.begin(), procs.end(),
         [share](const ProcData &a, const ProcData &b) { return a.*share > b.*share; });
    cout << "==== Top " << count << " Processes by " << what << " ====" << '\n';
    for (int i = 0; i < count && i < (int)procs.size(); ++i) {
        const auto &p = procs[i];
        cout << i+1 << ". " << printable(p.name)
             << " (PID: " << p.pid << ") - "
             << p.*share << "% [" << p.state << "]\n";
    }
}

static void printOnce(const Options& opts) {
    // print everything that was asked for one time
    if (opts.cpu) {
        auto c = collectCPUUsage();
        cout << "==== CPU Usage ====" << '\n'
             << "user:       " << setw(5) << c.user << " %\n"
             << "nice:       " << setw(5) << c.nice << " %\n"
             << "system:     " << setw(5) << c.system << " %\n"
             << "idle:       " << setw(5) << c.idle << " %\n"
             << "iowait:     " << setw(5) << c.iowait << " %\n"
             << "irq:        " << setw(5) << c.irq << " %\n"
             << "softirq:    " << setw(5) << c.softirq << " %\n"
             << "steal:      " << setw(5) << c.steal << " %\n"
             << "guest:      " << setw(5) << c.guest << " %\n"
             << "guest_nice: " << setw(5) << c.guest_nice << " %\n\n";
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
             << "Total:       " << orUnknown(d.total, " bytes")          << '\n'
             << "Free:        " << orUnknown(d.free, " bytes")           << '\n'
             << "Available:   " << orUnknown(d.available, " bytes")      << '\n'
             << "Reads:       " << orUnknown(d.read_ios, " since boot")  << '\n'
             << "Writes:      " << orUnknown(d.write_ios, " since boot") << "\n\n";
    }
    if (opts.net) {
        auto netv = collectNet();
        cout << "==== Network Interfaces ====" << '\n';
        for (const auto &n : netv) {
            cout << printable(n.iface) << ": RX=" << n.rx_bytes << " (" << n.rx_packets << " pkts), "
                 << "TX=" << n.tx_bytes << " (" << n.tx_packets << " pkts)" << '\n';
        }
        cout << '\n';
        auto conns = collectNetConnections();
        cout << "==== Network Connections ====" << '\n'
             << "TCP4:  " << conns.tcp  << " established\n"
             << "TCP6:  " << conns.tcp6 << " established\n\n";
    }
    if (opts.top_cpu > 0 || opts.top_mem > 0) {
        // both lists come from the same look at the machine
        const auto procs = collectProcesses();
        if (opts.top_cpu > 0) printTop(procs, opts.top_cpu, &ProcData::cpu_percent, "CPU");
        if (opts.top_mem > 0) printTop(procs, opts.top_mem, &ProcData::mem_percent, "Memory");
    }
}

static int run(int argc, char* argv[]) {
    // parse opts, then dispatch to help/report/watch modes
    const Options opts = parseOptions(argc, argv);
    if (opts.help) {
        printHelp();
        return 0;
    }
    if (opts.invalid) {
        if (!opts.problem.empty()) cerr << argv[0] << ": " << opts.problem << '\n';
        cerr << "Try " << argv[0] << " --help\n";
        return 1;
    }
    if (opts.report) return writeReport(opts) ? 0 : 1;

    cout << fixed << setprecision(1);
    auto next = chrono::steady_clock::now();
    do {
        if (opts.interval > 0) clearScreen();
        printOnce(opts);
        cout << flush; // or a pipe would hold it back
        if (!cout) {
            cerr << "ERROR: cannot write the output\n";
            return 1;
        }
        // counted from the start of the last round, so measuring doesn't make the rounds longer
        next += chrono::seconds(opts.interval);
        this_thread::sleep_until(next);
    } while (opts.interval > 0);
    return 0;
}

int main(int argc, char* argv[]) {
    try {
        return run(argc, argv);
    } catch (const exception& problem) {
        cerr << "ERROR: " << problem.what() << '\n';
        return 1;
    }
}
