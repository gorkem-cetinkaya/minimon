#pragma once
#include <string>
#include "collector.hpp"
#include "cli.hpp"

namespace minimon {

void writeCSV(const Options& opts);
void writeJSON(const Options& opts);

}
