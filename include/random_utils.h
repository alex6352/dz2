#pragma once

#include <cstdint>
#include <random>

namespace dz2 {

// Draws uniformly in [0, bound) using engine. Throws std::invalid_argument for bound == 0.
std::uint32_t sample_below(std::mt19937& engine, std::uint32_t bound);

}  // namespace dz2
