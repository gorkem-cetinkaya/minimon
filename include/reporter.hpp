// reporter.hpp: generate CSV or JSON output from collected metrics
#pragma once
#include <string>
#include "collector.hpp"
#include "cli.hpp"

namespace minimon {

// Write metrics selected in opts to a .csv file
void writeCSV(const Options& opts);

// Write metrics selected in opts to a .json file
void writeJSON(const Options& opts);

}
