#include "hash_tables.h"

#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

#include "random_utils.h"

namespace dz2 {
namespace {

constexpr auto kShuffleSeed = 73019u;
constexpr auto kMaxCapacity = std::numeric_limits<Key>::max();

std::size_t validate_capacity(std::size_t capacity, std::size_t minimum) {
    if (capacity < minimum || capacity > kMaxCapacity) {
        throw std::invalid_argument("Hash table capacity is out of range");
    }
    return capacity;
}

std::uint64_t compute_modulus(std::size_t capacity, Probing probing) {
    if (probing != Probing::Quadratic) {
        return capacity;
    }
    // Triangular offsets permute [0, modulus). Only [0, capacity) exists.
    std::uint64_t modulus = 1;
    while (modulus < capacity) {
        modulus *= 2;
    }
    return modulus;
}

}  // namespace

ChainedTable::ChainedTable(std::size_t bucket_count, bool sorted)
    : buckets_(validate_capacity(bucket_count, 1)), sorted_(sorted) {
}

Lookup ChainedTable::find_key(Key key) const {
    std::size_t probes = 0;
    for (Key current : buckets_[key % buckets_.size()]) {
        ++probes;
        if (current == key) {
            return {true, probes};
        }
        if (sorted_ && current > key) {
            break;
        }
    }
    return {false, probes};
}

bool ChainedTable::insert_key(Key key) {
    auto& chain = buckets_[key % buckets_.size()];
    if (!sorted_) {
        if (find_key(key).found) {
            return false;
        }
        chain.push_front(key);
        return true;
    }

    auto previous = chain.before_begin();
    for (auto current = chain.begin(); current != chain.end(); ++current) {
        if (*current == key) {
            return false;
        }
        if (*current > key) {
            break;
        }
        previous = current;
    }
    chain.insert_after(previous, key);
    return true;
}

OpenTable::OpenTable(std::size_t capacity, Probing probing, bool ordered)
    : slots_(validate_capacity(capacity, 2)),
      probing_(probing),
      ordered_(ordered),
      modulus_(compute_modulus(capacity, probing)) {
    if (probing_ == Probing::Pseudorandom) {
        shuffle_offsets();
    }
}

void OpenTable::shuffle_offsets() {
    offsets_.resize(slots_.size());
    std::iota(offsets_.begin(), offsets_.end(), std::size_t{0});
    std::mt19937 engine(kShuffleSeed);
    for (std::size_t i = slots_.size() - 1; i > 1; --i) {
        const auto j = 1 + sample_below(engine, static_cast<std::uint32_t>(i));
        std::swap(offsets_[i], offsets_[j]);
    }
}

Lookup OpenTable::find_key(Key key) const {
    std::size_t probes = 0;
    const auto step = compute_stride(key);
    for (std::uint64_t i = 0; i < modulus_; ++i) {
        const auto index = compute_address(key, i, step);
        if (index >= slots_.size()) {
            continue;
        }
        ++probes;
        const auto& slot = slots_[index];
        if (!slot) {
            return {false, probes};
        }
        if (slot->key == key) {
            return {true, probes};
        }
        if (ordered_ && slot->key > key) {
            return {false, probes};
        }
    }
    return {false, probes};
}

bool OpenTable::insert_key(Key key) {
    if (size_ == slots_.size()) {
        return false;
    }
    Entry pending{key, 0};
    auto step = compute_stride(key);
    while (pending.rank < modulus_) {
        const auto index = compute_address(pending.key, pending.rank, step);
        if (index < slots_.size()) {
            auto& slot = slots_[index];
            if (!slot) {
                slot = pending;
                ++size_;
                return true;
            }
            if (slot->key == pending.key) {
                return false;
            }
            if (ordered_ && pending.key < slot->key) {
                // The displaced key resumes after its own previous probe.
                std::swap(*slot, pending);
                step = compute_stride(pending.key);
            }
        }
        ++pending.rank;
    }
    throw std::logic_error("A non-full table exhausted its probe sequence");
}

std::size_t OpenTable::compute_stride(Key key) const {
    if (probing_ != Probing::DoubleHash) {
        return 1;
    }
    const auto capacity = slots_.size();
    auto step = 1 + key % (capacity - 1);
    while (std::gcd(step, capacity) != 1) {
        ++step;
    }
    return step;
}

std::size_t OpenTable::compute_address(Key key, std::uint64_t rank, std::size_t step) const {
    std::uint64_t offset = 0;
    switch (probing_) {
        case Probing::Linear:
            offset = rank;
            break;
        case Probing::Quadratic:
            offset = rank * (rank + 1) / 2;
            break;
        case Probing::Pseudorandom:
            offset = offsets_[static_cast<std::size_t>(rank)];
            break;
        case Probing::DoubleHash:
            offset = rank * step;
            break;
    }
    return static_cast<std::size_t>((key % slots_.size() + offset) % modulus_);
}

}  // namespace dz2
