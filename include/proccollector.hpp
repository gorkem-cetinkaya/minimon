#pragma once

#include <string>
#include <vector>

using namespace std;
namespace minimon {

    struct ProcData {
        int     pid;
        string name;
        double  cpu_percent;
        double  mem_percent;
    };

    vector<ProcData> collectProcesses();

}
