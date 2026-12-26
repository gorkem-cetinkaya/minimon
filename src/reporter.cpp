// reporter.cpp: write collected metrics out as CSV or JSON
#include "../include/reporter.hpp"
#include "../include/collector.hpp"
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <nlohmann/json.hpp>
#include <optional>
#include <sstream>

using json = nlohmann::json;
using namespace std;
namespace fs = std::filesystem;

namespace minimon {

static string nowISO8601() {
    // return current UTC timestamp in ISO 8601 format
    time_t t = time(nullptr);
    char buf[64];
    if (gmtime(&t)) {
        strftime(buf, sizeof(buf), "%FT%TZ", gmtime(&t));
        return buf;
    }
    return {};
}

static double oneDecimal(double value) {
    return round(value * 10) / 10;
}

// What the system didn't tell stays empty in a CSV and null in a JSON file. A zero would be a claim.
static string cell(const optional<unsigned long>& value) {
    return value ? to_string(*value) : "";
}

static json field(const optional<unsigned long>& value) {
    return value ? json(*value) : json(nullptr);
}

string csvCell(const string& text) {
    // Linux allows commas and quotes in the name of an interface. This is how RFC 4180 writes them.
    if (text.find_first_of(",\"\r\n") == string::npos) return text;
    string quoted = "\"";
    for (const char c : text) quoted += c == '"' ? "\"\"" : string(1, c);
    return quoted + "\"";
}

string csvReport(const Options& opts) {
    // one header, then a timestamp in every row
    const string ts = nowISO8601();
    ostringstream f;
    f << "metric,field,value,timestamp\n";

    if (opts.cpu) {
        auto c = collectCPUUsage();
        f << "cpu,user,"       << oneDecimal(c.user)        << "," << ts << "\n"
          << "cpu,nice,"       << oneDecimal(c.nice)        << "," << ts << "\n"
          << "cpu,system,"     << oneDecimal(c.system)      << "," << ts << "\n"
          << "cpu,idle,"       << oneDecimal(c.idle)        << "," << ts << "\n"
          << "cpu,iowait,"     << oneDecimal(c.iowait)      << "," << ts << "\n"
          << "cpu,irq,"        << oneDecimal(c.irq)         << "," << ts << "\n"
          << "cpu,softirq,"    << oneDecimal(c.softirq)     << "," << ts << "\n"
          << "cpu,steal,"      << oneDecimal(c.steal)       << "," << ts << "\n"
          << "cpu,guest,"      << oneDecimal(c.guest)       << "," << ts << "\n"
          << "cpu,guest_nice," << oneDecimal(c.guest_nice)  << "," << ts << "\n";
    }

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

    if (opts.disk) {
        auto d = collectDisk("/");
        f << "disk,total,"      << cell(d.total)       << "," << ts << "\n"
          << "disk,free,"       << cell(d.free)        << "," << ts << "\n"
          << "disk,available,"  << cell(d.available)   << "," << ts << "\n"
          << "disk,read_ios,"   << cell(d.read_ios)    << "," << ts << "\n"
          << "disk,write_ios,"  << cell(d.write_ios)   << "," << ts << "\n";
    }

    if (opts.net) {
        auto netv = collectNet();
        for (auto &n : netv) {
            f << "net," << csvCell(n.iface + ".rx_bytes")   << "," << n.rx_bytes   << "," << ts << "\n"
              << "net," << csvCell(n.iface + ".tx_bytes")   << "," << n.tx_bytes   << "," << ts << "\n"
              << "net," << csvCell(n.iface + ".rx_packets") << "," << n.rx_packets << "," << ts << "\n"
              << "net," << csvCell(n.iface + ".tx_packets") << "," << n.tx_packets << "," << ts << "\n";
        }
        auto conns = collectNetConnections();
        f << "net,connections_tcp4," << conns.tcp  << "," << ts << "\n"
          << "net,connections_tcp6," << conns.tcp6 << "," << ts << "\n";
    }
    return f.str();
}

string jsonReport(const Options& opts) {
    // one object with the timestamp and an object for each metric
    json j;
    j["timestamp"] = nowISO8601();

    if (opts.cpu) {
        auto c = collectCPUUsage();
        j["cpu"] = {
            {"user",       oneDecimal(c.user)},
            {"nice",       oneDecimal(c.nice)},
            {"system",     oneDecimal(c.system)},
            {"idle",       oneDecimal(c.idle)},
            {"iowait",     oneDecimal(c.iowait)},
            {"irq",        oneDecimal(c.irq)},
            {"softirq",    oneDecimal(c.softirq)},
            {"steal",      oneDecimal(c.steal)},
            {"guest",      oneDecimal(c.guest)},
            {"guest_nice", oneDecimal(c.guest_nice)}
        };
    }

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

    if (opts.disk) {
        auto d = collectDisk("/");
        j["disk"] = {
            {"total",      field(d.total)},
            {"free",       field(d.free)},
            {"available",  field(d.available)},
            {"read_ios",   field(d.read_ios)},
            {"write_ios",  field(d.write_ios)}
        };
    }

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

        auto conns = collectNetConnections();
        j["connections"] = {
            {"tcp4", conns.tcp},
            {"tcp6", conns.tcp6}
        };
    }
    // a name can hold bytes that aren't UTF-8, and they shouldn't cost the whole report
    return j.dump(2, ' ', false, json::error_handler_t::replace) + "\n";
}

static bool writeAll(int file, const string& text) {
    for (size_t done = 0; done < text.size();) {
        const ssize_t n = write(file, text.data() + done, text.size() - done);
        if (n > 0) done += static_cast<size_t>(n);
        else if (n == 0 || errno != EINTR) return false;
    }
    return true;
}

// Give a new file the owner, the group and the permissions of the one it will replace.
static bool takeAccessFrom(const char* old_path, const struct stat& old, int file) {
    if (fchown(file, old.st_uid, old.st_gid) != 0) return false;
    // An access list names more people than the permission bits can show, so it moves as a whole.
    char list[4096];
    const ssize_t size = getxattr(old_path, "system.posix_acl_access", list, sizeof list);
    if (size > 0) return fsetxattr(file, "system.posix_acl_access", list, static_cast<size_t>(size), 0) == 0;
    if (size < 0 && errno != ENODATA && errno != ENOTSUP) return false;
    return fchmod(file, old.st_mode & 0777) == 0;
}

bool saveFile(const string& path, const string& text) {
    const auto failed = [&path](const char* reason) {
        cerr << "ERROR: cannot write " << path << ": " << reason << "\n";
        return false;
    };
    error_code error;
    fs::path place = path;
    if (fs::exists(place, error)) place = fs::canonical(place, error); // a link stays a link

    struct stat old{};
    const bool replaces = stat(place.c_str(), &old) == 0;
    if (replaces && !S_ISREG(old.st_mode)) {
        // A device or a pipe can't be replaced, it is written to directly.
        const int file = open(place.c_str(), O_WRONLY | O_CLOEXEC);
        const bool written = file >= 0 && writeAll(file, text);
        const int reason = errno;
        if (file >= 0) close(file);
        return written || failed(strerror(reason));
    }
    // Moving a file over another one asks nobody, so a report that is protected has to be respected here.
    if (replaces && access(place.c_str(), W_OK) != 0) return failed(strerror(errno));

    // The whole text goes beside its place first and moves there at the end, so a full disk
    // never leaves half a report, or destroys the one from yesterday. mkstemp picks a name
    // that nobody uses, and until the end only this user can open the file.
    string beside = place.string() + ".part-XXXXXX";
    const int file = mkstemp(beside.data());
    if (file < 0) return failed(strerror(errno));

    const char* reason = nullptr;
    // Only fsync makes the disk say that it is full. EINVAL is a file system that doesn't know it.
    if (!writeAll(file, text) || (fsync(file) != 0 && errno != EINVAL)) {
        reason = strerror(errno);
    } else if (replaces) {
        if (!takeAccessFrom(place.c_str(), old, file)) reason = "a new file can't be given its owner and permissions";
    } else {
        const mode_t mask = umask(0); // there is no way to ask for it without changing it
        umask(mask);
        if (fchmod(file, 0666 & ~mask) != 0) reason = strerror(errno);
    }
    if (close(file) != 0 && !reason) reason = strerror(errno);
    if (!reason && rename(beside.c_str(), place.c_str()) != 0) reason = strerror(errno);
    if (reason) {
        failed(reason);
        unlink(beside.c_str());
        return false;
    }
    return true;
}

bool writeReport(const Options& opts) {
    const bool asJSON = opts.format == "json";
    const string path = opts.out_file + (asJSON ? ".json" : ".csv");
    if (!saveFile(path, asJSON ? jsonReport(opts) : csvReport(opts))) return false;
    // The report is complete by now, so it is a success even if nobody can read this line.
    cout << (asJSON ? "JSON" : "CSV") << " report written to " << path << "\n";
    return true;
}

}
