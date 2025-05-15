#include "../include/cli.hpp"
#include <getopt.h>
#include <iostream>

namespace minimon {

Options parseOptions(int argc, char *argv[]) {
    Options opts;
    static struct option long_opts[] = {
        {"cpu",   no_argument, nullptr, 'c'},
        {"mem",   no_argument, nullptr, 'm'},
        {"disk",  no_argument, nullptr, 'd'},
        {"net",   no_argument, nullptr, 'n'},
        {"help",  no_argument, nullptr, 'h'},
        {nullptr, 0,           nullptr,  0 }
    };

    int c;
    while ((c = getopt_long(argc, argv, "cmdnh", long_opts, nullptr)) != -1) {
        switch (c) {
            case 'c': opts.cpu  = true; break;
            case 'm': opts.mem  = true; break;
            case 'd': opts.disk = true; break;
            case 'n': opts.net  = true; break;
            case 'h': opts.help = true; break;
            default:  opts.help = true; break;
        }
    }
    if (!opts.cpu && !opts.mem && !opts.disk && !opts.net && !opts.help) {
        opts.cpu = opts.mem = opts.disk = opts.net = true;
    }
    return opts;
}

void printHelp() {
    std::cout
        << "Usage: minimon [options]\n"
        << "  -c, --cpu      Show CPU usage\n"
        << "  -m, --mem      Show memory usage\n"
        << "  -d, --disk     Show disk usage\n"
        << "  -n, --net      Show network stats\n"
        << "  -h, --help     Show this help message\n";
}

}
