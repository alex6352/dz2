#include "random_utils.h"

#include <limits>
#include <stdexcept>

namespace dz2 {

std::uint32_t sample_below(std::mt19937& engine, std::uint32_t bound) {
    if (bound == 0) {
        throw std::invalid_argument("Random sample requires a positive bound");
    }

    constexpr std::uint64_t kRange =
        std::uint64_t{std::numeric_limits<std::uint32_t>::max()} + 1;
    const auto cutoff = kRange - kRange % bound;
    std::uint64_t value;
    do {
        value = engine();
    } while (value >= cutoff);
    return static_cast<std::uint32_t>(value % bound);
}

}  // namespace dz2
