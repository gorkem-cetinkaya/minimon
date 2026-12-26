// cli.cpp: parse command-line options and display help
#include "../include/cli.hpp"
#include <getopt.h>
#include <iostream>
#include <string>

using namespace std;
namespace minimon {

static bool readNumber(const char *text, int &value) {
    // accept whole numbers above zero and nothing else
    string s(text);
    if (s.empty() || s.size() > 6 || s.find_first_not_of("0123456789") != string::npos) return false;
    value = stoi(s);
    return value > 0;
}

Options parseOptions(int argc, char *argv[]) {
    // build Options struct from argv flags
    Options opts;
    bool format_or_place = false;
    const auto refuse = [&opts](const string& why) {
        opts.invalid = true;
        if (opts.problem.empty()) opts.problem = why;
    };
    const auto number = [&refuse](const char *name, int &value) {
        if (!readNumber(optarg, value)) refuse(string(name) + " takes a whole number above zero, not " + optarg);
    };
    static struct option long_opts[] = {
        {"cpu",      no_argument,       nullptr, 'c'},
        {"mem",      no_argument,       nullptr, 'm'},
        {"disk",     no_argument,       nullptr, 'd'},
        {"net",      no_argument,       nullptr, 'n'},
        {"top-cpu",  required_argument, nullptr, 't'},
        {"top-mem",  required_argument, nullptr, 'T'},
        {"interval", required_argument, nullptr, 'i'},
        {"watch",    required_argument, nullptr, 'i'},
        {"report",   no_argument,       nullptr, 'r'},
        {"format",   required_argument, nullptr, 'f'},
        {"output",   required_argument, nullptr, 'o'},
        {"help",     no_argument,       nullptr, 'h'},
        {nullptr, 0, nullptr, 0}
    };

    int c;
    // -p, -q and -w are the earlier names of -t, -T and -i
    while ((c = getopt_long(argc, argv, "cmdnt:T:i:rf:o:hp:q:w:", long_opts, nullptr)) != -1) {
        switch (c) {
            case 'c': opts.cpu  = true; break;
            case 'm': opts.mem  = true; break;
            case 'd': opts.disk = true; break;
            case 'n': opts.net  = true; break;
            case 'p':
            case 't': number("--top-cpu", opts.top_cpu); break;
            case 'q':
            case 'T': number("--top-mem", opts.top_mem); break;
            case 'w':
            case 'i': number("--interval", opts.interval); break;
            case 'r': opts.report = true; break;
            case 'f': opts.format = optarg; format_or_place = true; break;
            case 'o': opts.out_file = optarg; format_or_place = true; break;
            case 'h': opts.help = true; break;
            default:  opts.invalid = true; break;
        }
    }
    if (optind < argc) refuse(string("unexpected argument ") + argv[optind]);
    if (opts.format != "csv" && opts.format != "json") refuse("--format is csv or json, not " + opts.format);
    // "-o -n" is more likely a forgotten name than a file called -n.csv
    const string file = opts.out_file.substr(opts.out_file.rfind('/') + 1);
    if (file.empty() || file == "." || file == "..") refuse("--output needs the name of a file");
    else if (opts.out_file[0] == '-') refuse("--output got " + opts.out_file + ", for a file with that name write ./" + opts.out_file);

    // nothing is ignored in silence: what can't be done together is refused
    const bool list = opts.top_cpu > 0 || opts.top_mem > 0;
    if (opts.report && list) refuse("a report holds the four metrics, not --top-cpu or --top-mem");
    if (opts.report && opts.interval > 0) refuse("a report is written once, not with --interval");
    if (!opts.report && format_or_place) refuse("--format and --output belong to --report");

    // no metric chosen means all of them, unless only a list of processes was asked for
    if (!opts.cpu && !opts.mem && !opts.disk && !opts.net && !list) {
        opts.cpu = opts.mem = opts.disk = opts.net = true;
    }
    return opts;
}

void printHelp() {
    cout
        << "Usage: minimon [options]\n"
        << "  -c, --cpu              Show CPU usage\n"
        << "  -m, --mem              Show memory usage\n"
        << "  -d, --disk             Show disk usage and I/O counts\n"
        << "  -n, --net              Show network stats and connection counts\n"
        << "  -t, --top-cpu <N>      Show top N processes by CPU\n"
        << "  -T, --top-mem <N>      Show top N processes by memory\n"
        << "  -i, --interval <sec>   Refresh every <sec> seconds\n"
        << "  -r, --report           Write a report file instead of printing\n"
        << "  -f, --format <fmt>     Report format: csv (default) or json\n"
        << "  -o, --output <path>    Report path without extension (default: report)\n"
        << "  -h, --help             Show this help message\n"
        << "Without -c, -m, -d, -n, -t or -T the first four are shown.\n"
        << "-i works with everything that is shown, -r only with -c, -m, -d and -n.\n";
}

}
