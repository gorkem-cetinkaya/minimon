#pragma once

namespace minimon {

struct Options {
    bool cpu   = false;
    bool mem   = false;
    bool disk  = false;
    bool net   = false;
    bool help  = false;
};

Options parseOptions(int argc, char *argv[]);

void printHelp();

}