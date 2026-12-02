#pragma once

#include <cstddef>
#include <cstdint>
#include <forward_list>
#include <optional>
#include <vector>

namespace dz2 {

using Key = std::uint32_t;

struct Lookup {
    bool found;
    std::size_t probes;
};

class ChainedTable {
   public:
    // Creates bucket_count chains, optionally sorted by key.
    // Throws std::invalid_argument if bucket_count is zero or out of range.
    ChainedTable(std::size_t bucket_count, bool sorted);

    // Searches for key and returns its presence and how many nodes were checked.
    Lookup find_key(Key key) const;

    // Adds key and returns true. Returns false if key already exists.
    bool insert_key(Key key);

   private:
    std::vector<std::forward_list<Key>> buckets_;
    bool sorted_;
};

enum class Probing { Linear, Quadratic, Pseudorandom, DoubleHash };

class OpenTable {
   public:
    // Creates capacity slots with the specified probing rule and key priority.
    // Throws std::invalid_argument for a capacity outside [2, UINT32_MAX].
    OpenTable(std::size_t capacity, Probing probing, bool ordered = false);

    // Searches for key and returns its presence and how many slots were checked.
    Lookup find_key(Key key) const;

    // Adds key and returns true. Returns false if key already exists or the table is full.
    // Throws std::logic_error if a table invariant is violated.
    bool insert_key(Key key);

   private:
    struct Entry {
        Key key;
        std::uint64_t rank;
    };

    void shuffle_offsets();
    std::size_t compute_stride(Key key) const;
    std::size_t compute_address(Key key, std::uint64_t rank, std::size_t step) const;

    std::vector<std::optional<Entry>> slots_;
    Probing probing_;
    bool ordered_;
    std::uint64_t modulus_;
    std::vector<std::size_t> offsets_;
    std::size_t size_ = 0;
};

}  // namespace dz2
