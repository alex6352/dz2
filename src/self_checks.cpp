#include "self_checks.h"

#include <array>
#include <limits>
#include <stdexcept>

#include "hash_tables.h"
#include "random_utils.h"

namespace dz2 {
namespace {

constexpr std::array kProbingMethods{Probing::Linear, Probing::Quadratic, Probing::Pseudorandom,
                                     Probing::DoubleHash};
constexpr std::array<std::size_t, 4> kTestCapacities{2, 12, 16, 101};
constexpr std::array<Key, 3> kChainKeys{60, 50, 30};
constexpr std::size_t kChainBuckets = 10;

void require_condition(bool condition, const char* message) {
    if (!condition) {
        throw std::logic_error(message);
    }
}

template <typename Operation>
void require_invalid_argument(Operation operation, const char* message) {
    try {
        operation();
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::logic_error(message);
}

void check_chain_lookup() {
    for (bool sorted : {false, true}) {
        ChainedTable table(kChainBuckets, sorted);
        require_condition(table.find_key(50).probes == 0, "Empty chain must have zero probes");
        for (Key key : kChainKeys) {
            require_condition(table.insert_key(key), "Unique chain key was rejected");
        }
        require_condition(!table.insert_key(50), "Duplicate chain key was accepted");
        const auto hit = table.find_key(60);
        require_condition(hit.found && hit.probes == 3, "Incorrect successful chain lookup");
        const auto miss = table.find_key(20);
        require_condition(!miss.found && miss.probes == (sorted ? 1u : 3u),
                          "Incorrect unsuccessful chain lookup");
    }
}

void check_open_lookup(std::size_t capacity, Probing probing, bool ordered) {
    OpenTable table(capacity, probing, ordered);
    const auto empty = table.find_key(0);
    require_condition(!empty.found && empty.probes == 1, "Incorrect empty open table lookup");

    // Every inserted key shares a home address. Decreasing order forces evictions.
    const auto stride = static_cast<Key>(capacity);
    for (Key i = stride; i > 0; --i) {
        require_condition(table.insert_key(i * stride), "False full-table result");
        require_condition(!table.insert_key(i * stride), "Open table accepted a duplicate");
    }
    require_condition(!table.insert_key(0), "Full table accepted a new key");
    for (Key i = 1; i <= stride; ++i) {
        require_condition(table.find_key(i * stride).found, "Key lost during insertion");
    }
    const auto miss = table.find_key(0);
    require_condition(!miss.found && miss.probes == (ordered ? 1u : capacity),
                      "Invalid full-table probe count");
}

void check_invalid_sizes() {
    require_invalid_argument([] { ChainedTable table(0, false); }, "Zero buckets accepted");
    require_invalid_argument([] { OpenTable table(0, Probing::Linear); },
                             "Zero slots accepted");
    require_invalid_argument([] { OpenTable table(1, Probing::Linear); }, "One slot accepted");
    if constexpr (std::numeric_limits<std::size_t>::max() > std::numeric_limits<Key>::max()) {
        require_invalid_argument(
            [] {
                OpenTable table(std::numeric_limits<std::size_t>::max(), Probing::Quadratic);
            },
            "Capacity over the key range accepted");
    }
    require_invalid_argument(
        [] {
            std::mt19937 engine;
            sample_below(engine, 0);
        },
        "Zero sampling bound accepted");
}

}  // namespace

void run_self_checks() {
    check_invalid_sizes();
    check_chain_lookup();
    for (const auto capacity : kTestCapacities) {
        for (const auto probing : kProbingMethods) {
            check_open_lookup(capacity, probing, false);
        }
        check_open_lookup(capacity, Probing::Quadratic, true);
        check_open_lookup(capacity, Probing::DoubleHash, true);
    }
}

}  // namespace dz2
