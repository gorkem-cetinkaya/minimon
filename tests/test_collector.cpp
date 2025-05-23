// test_collector.cpp — basic unit tests for collector and proccollector
#include "../include/collector.hpp"
#include "../include/proccollector.hpp"
#include <cassert>
#include <iostream>

using namespace std;

int main() {
    using namespace minimon;

    // CPU
    auto cpu = collectCPU();
    assert(cpu.user   >= 0);
    assert(cpu.system >= 0);

    // Memory
    auto mem = collectMem();
    assert(mem.total > 0);

    // Disk
    auto disk = collectDisk("/");
    assert(disk.total > 0);

    // Network
    auto net = collectNet();
    assert(!net.empty());

    // Connections
    auto conns = collectNetConnections();
    assert(conns.tcp  >= 0);
    assert(conns.tcp6 >= 0);

    cout << "✔ All collector tests passed.\n";
    return 0;
}
