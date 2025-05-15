#include "../include/reporter.hpp"
#include "../include/collector.hpp"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

using namespace std;
namespace minimon {

void writeCSV(const Options& opts) {
    string fname = opts.out_file + ".csv";
    ofstream f(fname);
    if (!f.is_open()) {
        cerr << "ERROR: Cannot open " << fname << "\n";
        return;
    }

    f << "metric,field,value\n";

    // CPU Data
    if (opts.cpu) {
        auto c = collectCPU();
        f << "cpu,user,"       << c.user       << "\n";
        f << "cpu,nice,"       << c.nice       << "\n";
        f << "cpu,system,"     << c.system     << "\n";
        f << "cpu,idle,"       << c.idle       << "\n";
        f << "cpu,iowait,"     << c.iowait     << "\n";
        f << "cpu,irq,"        << c.irq        << "\n";
        f << "cpu,softirq,"    << c.softirq    << "\n";
        f << "cpu,steal,"      << c.steal      << "\n";
        f << "cpu,guest,"      << c.guest      << "\n";
        f << "cpu,guest_nice," << c.guest_nice << "\n";
    }

    // Memory Data
    if (opts.mem) {
        auto m = collectMem();
        f << "mem,total,"       << m.total      << "\n";
        f << "mem,free,"        << m.free       << "\n";
        f << "mem,available,"   << m.available  << "\n";
        f << "mem,buffers,"     << m.buffers    << "\n";
        f << "mem,cached,"      << m.cached     << "\n";
        f << "mem,swap_total,"  << m.swap_total << "\n";
        f << "mem,swap_free,"   << m.swap_free  << "\n";
    }

    // Disk Data
    if (opts.disk) {
        auto d = collectDisk("/");
        f << "disk,total,"      << d.total      << "\n";
        f << "disk,free,"       << d.free       << "\n";
        f << "disk,available,"  << d.available  << "\n";
    }

    // Network Data
    if (opts.net) {
        auto netv = collectNet();
        for (const auto &n : netv) {
            f << "net," << n.iface << ",rx_bytes,"   << n.rx_bytes   << "\n";
            f << "net," << n.iface << ",tx_bytes,"   << n.tx_bytes   << "\n";
            f << "net," << n.iface << ",rx_packets," << n.rx_packets << "\n";
            f << "net," << n.iface << ",tx_packets," << n.tx_packets << "\n";
        }
    }

    std::cout << "CSV report written to " << fname << "\n";
}

void writeJSON(const Options& opts) {
    json j;

    // CPU Verisi
    if (opts.cpu) {
        auto c = collectCPU();
        j["cpu"] = {
            {"user", c.user},       {"nice", c.nice},
            {"system", c.system},   {"idle", c.idle},
            {"iowait", c.iowait},   {"irq", c.irq},
            {"softirq", c.softirq}, {"steal", c.steal},
            {"guest", c.guest},     {"guest_nice", c.guest_nice}
        };
    }

    // Bellek Verisi
    if (opts.mem) {
        auto m = collectMem();
        j["memory"] = {
            {"total", m.total},         {"free", m.free},
            {"available", m.available}, {"buffers", m.buffers},
            {"cached", m.cached},       {"swap_total", m.swap_total},
            {"swap_free", m.swap_free}
        };
    }

    // Disk Verisi
    if (opts.disk) {
        auto d = collectDisk("/");
        j["disk"] = {
            {"total", d.total},
            {"free", d.free},
            {"available", d.available}
        };
    }

    // Ağ Verisi
    if (opts.net) {
        json jnet = json::array();
        for (const auto &n : collectNet()) {
            jnet.push_back({
                {"iface", n.iface},
                {"rx_bytes", n.rx_bytes},
                {"tx_bytes", n.tx_bytes},
                {"rx_packets", n.rx_packets},
                {"tx_packets", n.tx_packets}
            });
        }
        j["network"] = jnet;
    }

    std::string fname = opts.out_file + ".json";
    std::ofstream f(fname);
    if (!f.is_open()) {
        std::cerr << "ERROR: Cannot open " << fname << "\n";
        return;
    }
    f << j.dump(2);
    std::cout << "JSON report written to " << fname << "\n";
}

} // namespace minimon
