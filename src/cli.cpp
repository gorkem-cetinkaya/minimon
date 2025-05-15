#include "../include/cli.hpp"
#include <getopt.h>
#include <iostream>
#include <cstdlib>

using namespace std;
namespace minimon {

Options parseOptions(int argc, char *argv[]) {
    Options opts;
    static struct option long_opts[] = {
        {"cpu",   no_argument, nullptr, 'c'},
        {"mem",   no_argument, nullptr, 'm'},
        {"disk",  no_argument, nullptr, 'd'},
        {"net",   no_argument, nullptr, 'n'},
        {"report", no_argument,       nullptr, 'r'},     
        {"format", required_argument, nullptr, 'f'},     
        {"output", required_argument, nullptr, 'o'},     
        {"help",  no_argument, nullptr, 'h'},
        {nullptr, 0,           nullptr,  0 }
    };

    int c;
    while ((c = getopt_long(argc, argv, "cmdnr:f:o:h", long_opts, nullptr)) != -1) {
        switch (c) {
            case 'c': opts.cpu  = true; break;
            case 'm': opts.mem  = true; break;
            case 'd': opts.disk = true; break;
            case 'n': opts.net  = true; break;
            case 'h': opts.help = true; break;
            case 'r': opts.report = true; break;
            case 'f': opts.format = string(optarg); break;
            case 'o': opts.out_file = string(optarg); break;
            default:  opts.help = true; break;
        }
    }
    if (!opts.cpu && !opts.mem && !opts.disk && !opts.net && !opts.help) {
        opts.cpu = opts.mem = opts.disk = opts.net = true;
    }
    return opts;
}

void printHelp() {
    cout
        << "Usage: minimon [options]\n"
        << "  -c, --cpu                Show CPU usage\n"
        << "  -m, --mem                Show memory usage\n"
        << "  -d, --disk               Show disk usage\n"
        << "  -n, --net                Show network stats\n"
        << "  -r, --report             Write report to file\n"
        << "  -f, --format <csv|json>  Report format (default: csv)\n"
        << "  -o, --output <file>      Output filename prefix (default: report)\n"
        << "  -h, --help               Show this help message\n";
}

}
