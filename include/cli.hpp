#pragma once
#include <string>

using namespace std;
namespace minimon {

struct Options {
    bool cpu   = false;
    bool mem   = false;
    bool disk  = false;
    bool net   = false;
    bool help  = false;
    bool report = false;
    int interval = 0;                  
    string format = "csv";        
    string out_file = "report";
    int  top_cpu = 0;    
    int  top_mem = 0;    
};

Options parseOptions(int argc, char *argv[]);
void printHelp();

}
