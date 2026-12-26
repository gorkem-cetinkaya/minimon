// reporter.hpp: generate CSV or JSON output from collected metrics
#pragma once
#include <string>
#include "cli.hpp"

namespace minimon {

// The metrics selected in opts as text
std::string csvReport(const Options& opts);
std::string jsonReport(const Options& opts);

// One value of a CSV row, in quotes if it holds a comma or a quote itself
std::string csvCell(const std::string& text);

// Write a text to a file, all of it or nothing. A file that is replaced passes its owner and
// permissions on. False if that didn't work, and the reason goes to stderr.
bool saveFile(const std::string& path, const std::string& text);

// Write the report that opts asks for and say where it is, false if it can't be written
bool writeReport(const Options& opts);

}
