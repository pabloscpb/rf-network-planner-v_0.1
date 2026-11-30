#pragma once
#include "types.hpp"
#include <string>
namespace rf {
Scenario load_scenario(const std::string& path);
void write_coverage(const Scenario&, const std::string& output_dir);
}
