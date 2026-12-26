// test_collector.cpp: the parsers against known input, then the collectors against this machine
#include "../include/cli.hpp"
#include "../include/collector.hpp"
#include "../include/proccollector.hpp"
#include "../include/reporter.hpp"
#include <getopt.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/xattr.h>
#include <unistd.h>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <vector>

using namespace std;
using namespace minimon;

static int failures = 0;

// unlike assert, this also runs in a release build
#define CHECK(condition) \
    do { if (!(condition)) { cerr << __FILE__ << ":" << __LINE__ << ": " #condition "\n"; ++failures; } } while (0)

static bool near(double a, double b) { return fabs(a - b) < 0.001; }

static Options parse(vector<const char*> args) {
    args.insert(args.begin(), "minimon");
    optind = 0;
    opterr = 0;
    return parseOptions(static_cast<int>(args.size()), const_cast<char**>(args.data()));
}

static void processStat() {
    // from the state on, every number is its own field number in proc(5):
    // utime is 14, stime is 15, starttime is 22
    const string rest = " 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24";
    ProcStat s;
    CHECK(parseProcStat("4242 (bash) S" + rest, s));
    CHECK(s.name == "bash" && s.state == 'S' && s.utime == 14 && s.stime == 15 && s.start == 22);

    CHECK(parseProcStat("4242 (Web Content) S" + rest, s));
    CHECK(s.name == "Web Content" && s.utime == 14 && s.stime == 15);

    CHECK(parseProcStat("4242 (a) b) (c) R" + rest, s));
    CHECK(s.name == "a) b) (c" && s.state == 'R' && s.utime == 14 && s.stime == 15 && s.start == 22);

    CHECK(!parseProcStat("", s));
    CHECK(!parseProcStat("4242 (bash) S 4 5 6", s));
    CHECK(!parseProcStat("4242 (bash) S 4 5 6 7 8 9 10 11 12 13 14 15 16", s));

    // a program chooses its own name, and it shouldn't be able to clear somebody's screen with it
    CHECK(printable("a\nb\033[2J\x7f") == "a?b?[2J?" && printable("günlük (1)") == "günlük (1)");
}

static void cpu() {
    istringstream first("cpu  100 0 50 800 40 0 5 5 60 0\ncpu0 1 2 3\n");
    const auto a = parseCPU(first);
    CHECK(a.user == 100 && a.system == 50 && a.idle == 800 && a.steal == 5 && a.guest == 60);

    // 25 user, 15 system, 60 idle, and iowait went backwards
    const CPUData b{125, 0, 65, 860, 30, 0, 5, 5, 70, 0};
    const auto u = cpuUsage(a, b);
    CHECK(near(u.user, 25) && near(u.system, 15) && near(u.idle, 60) && near(u.iowait, 0));
    CHECK(near(u.guest, 10));

    const auto same = cpuUsage(a, a);
    CHECK(near(same.user, 0) && near(same.idle, 0));
}

static void memory() {
    istringstream in("MemTotal:       16384000 kB\nMemFree:         1000 kB\nMemAvailable:    2000 kB\n"
                     "Cached:          3000 kB\nSwapCached:         7 kB\n");
    const auto m = parseMem(in);
    CHECK(m.total == 16384000 && m.free == 1000 && m.available == 2000 && m.cached == 3000);
}

static void disk() {
    istringstream in("   8       0 sda 1000 1 2 3 500 4 5 6 0 7 8\n"
                     "   8       1 sda1 990 1 2 3 480 4 5 6 0 7 8\n"
                     "   7       0 loop0 70 1 2 3 0 4 5 6 0 7 8\n"
                     " 259       0 nvme0n1 20 1 2 3 10 4 5 6 0 7 8\n");
    DiskData d;
    parseDiskIO(in, [](const string& dev) { return dev == "sda" || dev == "nvme0n1"; }, d);
    CHECK(d.read_ios == 1020ul && d.write_ios == 510ul);

    // no drive to count on is not the same as no reads
    istringstream loops("   7       0 loop0 70 1 2 3 0 4 5 6 0 7 8\n");
    DiskData none;
    parseDiskIO(loops, [](const string&) { return false; }, none);
    CHECK(!none.read_ios && !none.write_ios);
}

static void network() {
    istringstream in("Inter-|   Receive                            |  Transmit\n"
                     " face |bytes    packets errs drop fifo frame compressed multicast|bytes packets\n"
                     "    lo:       0       0    0    0    0     0          0         0        0       0    0\n"
                     "  eth0: 1234567     800    1    2    3     4          5         6  7654321     900    0\n"
                     "  eth1:99999999     700    1    2    3     4          5         6      300     400    0\n");
    const auto n = parseNet(in);
    CHECK(n.size() == 3);
    CHECK(n[0].iface == "lo" && n[0].rx_bytes == 0 && n[0].tx_packets == 0);
    CHECK(n[1].iface == "eth0" && n[1].rx_bytes == 1234567 && n[1].rx_packets == 800);
    CHECK(n[1].tx_bytes == 7654321 && n[1].tx_packets == 900);
    CHECK(n[2].iface == "eth1" && n[2].rx_bytes == 99999999 && n[2].tx_bytes == 300);
}

static void connections() {
    istringstream in("  sl  local_address rem_address   st tx_queue rx_queue\n"
                     "   0: 0100007F:1F90 00000000:0000 0A 00000000:00000000\n"
                     "   1: 0100007F:1F90 0100007F:C350 01 00000000:00000000\n"
                     "   2: 0100007F:C351 0100007F:1F90 06 00000000:00000000\n");
    CHECK(countEstablished(in) == 1);
}

static void options() {
    CHECK(parse({"-t", "5"}).top_cpu == 5 && parse({"--top-cpu", "5"}).top_cpu == 5 && parse({"-p", "5"}).top_cpu == 5);
    CHECK(parse({"-T", "5"}).top_mem == 5 && parse({"--top-mem", "5"}).top_mem == 5 && parse({"-q", "5"}).top_mem == 5);
    CHECK(parse({"-i", "2"}).interval == 2 && parse({"--interval", "2"}).interval == 2 && parse({"--watch", "2"}).interval == 2);

    const auto some = parse({"-c", "-m"});
    CHECK(some.cpu && some.mem && !some.disk && !some.net && !some.invalid);

    // a report without a metric used to come out empty
    const auto report = parse({"-r", "-f", "json", "-o", "out"});
    CHECK(report.report && report.cpu && report.mem && report.disk && report.net && report.out_file == "out");

    CHECK(parse({"-i", "abc"}).invalid && parse({"-t", "0"}).invalid && parse({"-t", "-3"}).invalid);
    CHECK(parse({"-c", "-m", "2"}).invalid && parse({"-r", "-f", "xml"}).invalid && parse({"--nope"}).invalid);

    // these used to be accepted and one of the two was dropped without a word
    const auto both = parse({"-t", "2", "-T", "3"});
    CHECK(!both.invalid && both.top_cpu == 2 && both.top_mem == 3 && !both.cpu && !both.net);
    const auto mixed = parse({"-m", "-t", "2", "-i", "1"});
    CHECK(!mixed.invalid && mixed.mem && !mixed.cpu && mixed.top_cpu == 2 && mixed.interval == 1);
    CHECK(parse({"-t", "2", "-r", "-f", "json", "-o", "top"}).invalid && parse({"-r", "-T", "2"}).invalid);
    CHECK(parse({"-r", "-i", "1"}).invalid && parse({"-f", "json"}).invalid && parse({"-m", "-o", "out"}).invalid);
    CHECK(!parse({"-r", "-i", "1"}).problem.empty());

    // these used to write .csv and -n.csv
    CHECK(parse({"-r", "-o", ""}).invalid && parse({"-r", "-o", "reports/"}).invalid && parse({"-r", "-o", "-n"}).invalid);
    CHECK(!parse({"-r", "-o", "./-n"}).invalid && !parse({"-r", "-o", "reports/today"}).invalid);
}

static void csv() {
    CHECK(csvCell("eth0.rx_bytes") == "eth0.rx_bytes" && csvCell("") == "");
    CHECK(csvCell("a,\"b") == "\"a,\"\"b\"" && csvCell("a\nb") == "\"a\nb\"");
}

static string content(const filesystem::path& path) {
    ifstream f(path, ios::binary);
    return {istreambuf_iterator<char>(f), istreambuf_iterator<char>()};
}

static size_t filesIn(const filesystem::path& folder) {
    return static_cast<size_t>(distance(filesystem::directory_iterator(folder), filesystem::directory_iterator()));
}

static mode_t permissions(const filesystem::path& path) {
    struct stat s{};
    return stat(path.c_str(), &s) == 0 ? s.st_mode & 07777 : 0;
}

static string accessList(const filesystem::path& path) {
    char list[4096];
    const ssize_t size = getxattr(path.c_str(), "system.posix_acl_access", list, sizeof list);
    return size > 0 ? string(list, static_cast<size_t>(size)) : "";
}

// Whoever couldn't read the old report can't read the new one either.
static void keepingAccess(const filesystem::path& folder) {
    const mode_t before = umask(022);
    for (const char* name : {"private.csv", "private.json"}) {
        const auto report = folder / name;
        CHECK(saveFile(report, "old") && permissions(report) == 0644);
        for (const mode_t mode : {0600, 0640, 0666}) {
            CHECK(chmod(report.c_str(), mode) == 0);
            CHECK(saveFile(report, "new") && content(report) == "new" && permissions(report) == mode);
        }
    }
    umask(077);
    CHECK(saveFile(folder / "mine.csv", "new") && permissions(folder / "mine.csv") == 0600);
    umask(before);

    // One more person may read this one, and the group may not, although the permission bits look like it.
    const auto shared = folder / "shared.csv";
    CHECK(saveFile(shared, "old"));
    struct Entry { uint16_t tag, access; uint32_t id; };
    const uint32_t nobody = 0xffffffff;
    const Entry entries[] = {{1, 6, nobody}, {2, 4, 12345}, {4, 0, nobody}, {16, 4, nobody}, {32, 0, nobody}};
    string list("\2\0\0\0", 4);
    list.append(reinterpret_cast<const char*>(entries), sizeof entries);
    if (setxattr(shared.c_str(), "system.posix_acl_access", list.data(), list.size(), 0) == 0) {
        CHECK(saveFile(shared, "new") && content(shared) == "new" && accessList(shared) == list);
    } else {
        cout << "Access lists were not tested, this file system has none.\n";
    }

    const auto locked = folder / "locked.csv";
    CHECK(saveFile(locked, "old") && chmod(locked.c_str(), 0444) == 0);
    if (geteuid() == 0) {
        // root may write everywhere, but the report still belongs to somebody else afterwards
        CHECK(chown(locked.c_str(), 12345, 23456) == 0 && saveFile(locked, "new"));
        struct stat s{};
        CHECK(stat(locked.c_str(), &s) == 0 && s.st_uid == 12345 && s.st_gid == 23456 && permissions(locked) == 0444);
    } else {
        CHECK(!saveFile(locked, "new") && content(locked) == "old" && permissions(locked) == 0444);
    }
}

static void savingFiles() {
    char pattern[] = "/tmp/minimon-test-XXXXXX";
    if (!mkdtemp(pattern)) { CHECK(!"a folder for the test"); return; }
    const filesystem::path folder = pattern;
    const auto report = folder / "report.json";

    CHECK(saveFile(report, "yesterday"));
    CHECK(content(report) == "yesterday" && filesIn(folder) == 1);
    CHECK(saveFile(report, "today"));
    CHECK(content(report) == "today" && filesIn(folder) == 1);

    // a file that happens to stand where the text goes first stays as it is
    const auto someone = folder / ("report.json.part-" + to_string(getpid()));
    ofstream(someone) << "someone else's";
    CHECK(saveFile(report, "today") && content(someone) == "someone else's" && filesIn(folder) == 2);
    filesystem::remove(someone);

    // the disk is full before the first byte
    filesystem::create_symlink("/dev/full", folder / "full.csv");
    CHECK(!saveFile(folder / "full.csv", "metric,field,value,timestamp\n"));
    CHECK(filesystem::is_symlink(folder / "full.csv"));
    filesystem::remove(folder / "full.csv");

    // the disk is full halfway: the old report stays whole and nothing is left beside it
    struct rlimit before{};
    getrlimit(RLIMIT_FSIZE, &before);
    signal(SIGXFSZ, SIG_IGN);
    const struct rlimit small{4096, before.rlim_max};
    CHECK(setrlimit(RLIMIT_FSIZE, &small) == 0 && chmod(report.c_str(), 0600) == 0);
    const bool saved = saveFile(report, string(100000, 'x'));
    setrlimit(RLIMIT_FSIZE, &before);
    signal(SIGXFSZ, SIG_DFL);
    CHECK(!saved && content(report) == "today" && permissions(report) == 0600 && filesIn(folder) == 1);

    // a link is written through, not replaced
    filesystem::create_symlink("report.json", folder / "latest.json");
    CHECK(saveFile(folder / "latest.json", "tomorrow"));
    CHECK(content(report) == "tomorrow" && filesystem::is_symlink(folder / "latest.json"));

    CHECK(!saveFile(folder / "nowhere" / "report.json", "text"));
    keepingAccess(folder);
    filesystem::remove_all(folder);
}

// The share of a child that does nothing but burn user time, below zero if there was no child.
// fork and kill can be replaced, so the failing path is tested without running out of processes.
static double busyChildShare(pid_t (*start)() = fork, int (*stop)(pid_t, int) = kill) {
    const pid_t child = start();
    if (child < 0) return -1; // and no signal: kill(-1) would reach every process of this user
    if (child == 0) {
        alarm(10); // ends by itself, whatever happens to the test
        for (volatile unsigned long i = 0;; i = i + 1) {}
    }
    double share = -1;
    for (const auto& p : collectProcesses()) if (p.pid == child) share = p.cpu_percent;
    stop(child, SIGKILL);
    waitpid(child, nullptr, 0);
    return share;
}

static int signalsSent = 0;

static void failedFork() {
    const double share = busyChildShare([]() -> pid_t { return -1; },
                                        [](pid_t, int) { ++signalsSent; return 0; });
    CHECK(share < 0 && signalsSent == 0);
}

static void thisMachine() {
    const auto u = collectCPUUsage();
    CHECK(near(u.user + u.nice + u.system + u.idle + u.iowait + u.irq + u.softirq + u.steal, 100));
    CHECK(collectMem().total > 0);
    CHECK(collectDisk("/").total.value_or(0) > 0);
    CHECK(!collectDisk("/no/such/place").total);
    CHECK(!collectNet().empty());

    const double share = busyChildShare();
    CHECK(share > 50.0 / sysconf(_SC_NPROCESSORS_ONLN) && share <= 100);
}

int main() {
    processStat();
    cpu();
    memory();
    disk();
    network();
    connections();
    options();
    csv();
    savingFiles();
    failedFork();
    thisMachine();
    if (failures) {
        cerr << failures << " checks failed\n";
        return 1;
    }
    cout << "All tests passed.\n";
    return 0;
}
