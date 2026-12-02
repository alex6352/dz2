#pragma once

#include <filesystem>
#include <iosfwd>

namespace dz2 {

// Runs the reference measurements, prints a summary to log and saves CSVs under output.
// Throws on a failed invariant or when the output files cannot be written.
void run_experiment(const std::filesystem::path& output, std::ostream& log);

}  // namespace dz2
