#pragma once

namespace dz2 {

// Checks valid inputs, duplicates, empty and full tables, and invalid sizes.
// Throws std::logic_error if any scenario fails.
void run_self_checks();

}  // namespace dz2
