// cli.hpp: parse command-line options and print help
#pragma once
#include <string>

namespace minimon {

struct Options {
    bool cpu   = false;
    bool mem   = false;
    bool disk  = false;
    bool net   = false;
    bool help  = false;
    bool invalid = false;   // unknown option, wrong value, or options that don't go together
    std::string problem;    // why, where getopt hasn't said it already
    bool report = false;
    int interval = 0;
    std::string format = "csv";
    std::string out_file = "report";
    int  top_cpu = 0;
    int  top_mem = 0;
};

// Parse argc/argv into an Options struct
Options parseOptions(int argc, char *argv[]);

// Print usage message to stdout
void printHelp();

}
