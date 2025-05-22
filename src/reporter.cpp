// src/reporter.cpp
#include "../include/reporter.hpp"
#include "../include/collector.hpp"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <ctime>
#include <sstream>

using json = nlohmann::json;
using namespace std;

namespace minimon {

// Şu anki zamanı ISO8601 formatında alır
static string nowISO8601() {
    time_t t = time(nullptr);
    char buf[64];
    if (gmtime(&t)) {
        strftime(buf, sizeof(buf), "%FT%TZ", gmtime(&t));
        return buf;
    }
    return {};
}

void writeCSV(const Options& opts) {
    string ts = nowISO8601();
    string fn = opts.out_file + ".csv";
    ofstream f(fn);
    if (!f) {
        cerr << "ERROR: cannot open " << fn << "\n";
        return;
    }

    // Başlık satırları
    f << "timestamp," << ts << "\n";
    f << "metric,field,value,timestamp\n";

    // CPU
    if (opts.cpu) {
        auto c = collectCPU();
        f << "cpu,user,"       << c.user        << "," << ts << "\n"
          << "cpu,nice,"       << c.nice        << "," << ts << "\n"
          << "cpu,system,"     << c.system      << "," << ts << "\n"
          << "cpu,idle,"       << c.idle        << "," << ts << "\n"
          << "cpu,iowait,"     << c.iowait      << "," << ts << "\n"
          << "cpu,irq,"        << c.irq         << "," << ts << "\n"
          << "cpu,softirq,"    << c.softirq     << "," << ts << "\n"
          << "cpu,steal,"      << c.steal       << "," << ts << "\n"
          << "cpu,guest,"      << c.guest       << "," << ts << "\n"
          << "cpu,guest_nice," << c.guest_nice  << "," << ts << "\n";
    }

    // Memory
    if (opts.mem) {
        auto m = collectMem();
        f << "mem,total,"      << m.total       << "," << ts << "\n"
          << "mem,free,"       << m.free        << "," << ts << "\n"
          << "mem,available,"  << m.available   << "," << ts << "\n"
          << "mem,buffers,"    << m.buffers     << "," << ts << "\n"
          << "mem,cached,"     << m.cached      << "," << ts << "\n"
          << "mem,swap_total," << m.swap_total  << "," << ts << "\n"
          << "mem,swap_free,"  << m.swap_free   << "," << ts << "\n";
    }

    // Disk + I/O
    if (opts.disk) {
        auto d = collectDisk("/");
        f << "disk,total,"      << d.total       << "," << ts << "\n"
          << "disk,free,"       << d.free        << "," << ts << "\n"
          << "disk,available,"  << d.available   << "," << ts << "\n"
          << "disk,read_ios,"   << d.read_ios    << "," << ts << "\n"
          << "disk,write_ios,"  << d.write_ios   << "," << ts << "\n";
    }

    // Network arayüzleri
    if (opts.net) {
        auto netv = collectNet();
        for (auto &n : netv) {
            f << "net," << n.iface << ",rx_bytes,"   << n.rx_bytes   << "," << ts << "\n"
              << "net," << n.iface << ",tx_bytes,"   << n.tx_bytes   << "," << ts << "\n"
              << "net," << n.iface << ",rx_packets," << n.rx_packets << "," << ts << "\n"
              << "net," << n.iface << ",tx_packets," << n.tx_packets << "," << ts << "\n";
        }
        // TCP bağlantı sayıları
        auto conns = collectNetConnections();
        f << "net,connections_tcp4," << conns.tcp  << "," << ts << "\n"
          << "net,connections_tcp6," << conns.tcp6 << "," << ts << "\n";
    }

    cout << "CSV report written to " << fn << "\n";
}

void writeJSON(const Options& opts) {
    string ts = nowISO8601();
    json j;
    j["timestamp"] = ts;

    // CPU
    if (opts.cpu) {
        auto c = collectCPU();
        j["cpu"] = {
            {"user",       c.user},
            {"nice",       c.nice},
            {"system",     c.system},
            {"idle",       c.idle},
            {"iowait",     c.iowait},
            {"irq",        c.irq},
            {"softirq",    c.softirq},
            {"steal",      c.steal},
            {"guest",      c.guest},
            {"guest_nice", c.guest_nice}
        };
    }

    // Memory
    if (opts.mem) {
        auto m = collectMem();
        j["memory"] = {
            {"total",      m.total},
            {"free",       m.free},
            {"available",  m.available},
            {"buffers",    m.buffers},
            {"cached",     m.cached},
            {"swap_total", m.swap_total},
            {"swap_free",  m.swap_free}
        };
    }

    // Disk + I/O
    if (opts.disk) {
        auto d = collectDisk("/");
        j["disk"] = {
            {"total",      d.total},
            {"free",       d.free},
            {"available",  d.available},
            {"read_ios",   d.read_ios},
            {"write_ios",  d.write_ios}
        };
    }

    // Network arayüzleri
    if (opts.net) {
        json arr = json::array();
        for (auto &n : collectNet()) {
            arr.push_back({
                {"iface",      n.iface},
                {"rx_bytes",   n.rx_bytes},
                {"tx_bytes",   n.tx_bytes},
                {"rx_packets", n.rx_packets},
                {"tx_packets", n.tx_packets}
            });
        }
        j["network"] = arr;

        // TCP bağlantı sayıları
        auto conns = collectNetConnections();
        j["connections"] = {
            {"tcp4", conns.tcp},
            {"tcp6", conns.tcp6}
        };
    }

    string fn = opts.out_file + ".json";
    ofstream f(fn);
    if (!f) {
        cerr << "ERROR: cannot open " << fn << "\n";
        return;
    }
    f << j.dump(2);
    cout << "JSON report written to " << fn << "\n";
}

} // namespace minimon
