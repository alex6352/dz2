#include "experiment.h"

#include <array>
#include <fstream>
#include <iomanip>
#include <locale>
#include <random>
#include <stdexcept>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "hash_tables.h"
#include "random_utils.h"

namespace dz2 {
namespace {

constexpr std::size_t kTrials = 200;
constexpr std::size_t kMisses = 250;
constexpr std::size_t kChainCapacity = 10;
constexpr std::size_t kOpenCapacity = 101;
constexpr std::array<std::size_t, 5> kChainLoads{50, 100, 150, 200, 250};
constexpr std::array<std::size_t, 5> kOpenLoads{50, 60, 70, 80, 90};
constexpr std::array<const char*, 2> kChainNames{"chain", "sorted_chain"};
constexpr auto kSeed = 20260202u;
constexpr auto kKeyLimit = 1'000'000'000u;
constexpr auto kCsvPrecision = 6;
constexpr auto kCsvHeader = "n,capacity,method,successful,unsuccessful\n";

struct OpenMethod {
    const char* name;
    Probing probing;
    bool ordered;
};

constexpr std::array<OpenMethod, 6> kMethods{{
    {"linear", Probing::Linear, false},
    {"quadratic", Probing::Quadratic, false},
    {"pseudorandom", Probing::Pseudorandom, false},
    {"double", Probing::DoubleHash, false},
    {"ordered_quadratic", Probing::Quadratic, true},
    {"ordered_double", Probing::DoubleHash, true},
}};

struct Totals {
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;
};

struct Results {
    std::array<std::array<Totals, kChainNames.size()>, kChainLoads.size()> chains{};
    std::array<std::array<Totals, kMethods.size()>, kOpenLoads.size()> open{};
};

std::vector<Key> generate_keys(std::mt19937& engine) {
    std::vector<Key> keys;
    std::unordered_set<Key> observed;
    while (keys.size() < kChainLoads.back() + kMisses) {
        const Key key = 1 + sample_below(engine, kKeyLimit);
        if (observed.insert(key).second) {
            keys.push_back(key);
        }
    }
    return keys;
}

template <typename Table>
void fill_table(Table& table, const std::vector<Key>& keys, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        if (!table.insert_key(keys[i])) {
            throw std::logic_error("Unique key was rejected");
        }
    }
}

template <typename Table>
void count_probes(const Table& table, const std::vector<Key>& keys, std::size_t n,
                  Totals& totals) {
    for (std::size_t i = 0; i < n; ++i) {
        const auto hit = table.find_key(keys[i]);
        if (!hit.found) {
            throw std::logic_error("Inserted key was not found");
        }
        totals.hits += hit.probes;
    }
    for (std::size_t i = kChainLoads.back(); i < keys.size(); ++i) {
        const auto miss = table.find_key(keys[i]);
        if (miss.found) {
            throw std::logic_error("Unexpected key found");
        }
        totals.misses += miss.probes;
    }
}

void measure_chains(const std::vector<Key>& keys, Results& results) {
    for (std::size_t i = 0; i < kChainLoads.size(); ++i) {
        for (std::size_t j = 0; j < kChainNames.size(); ++j) {
            ChainedTable table(kChainCapacity, j != 0);
            fill_table(table, keys, kChainLoads[i]);
            count_probes(table, keys, kChainLoads[i], results.chains[i][j]);
        }
    }
}

void measure_open_tables(const std::vector<Key>& keys, Results& results) {
    for (std::size_t i = 0; i < kOpenLoads.size(); ++i) {
        for (std::size_t j = 0; j < kMethods.size(); ++j) {
            OpenTable table(kOpenCapacity, kMethods[j].probing, kMethods[j].ordered);
            fill_table(table, keys, kOpenLoads[i]);
            count_probes(table, keys, kOpenLoads[i], results.open[i][j]);
        }
    }
}

Results collect_results() {
    Results results;
    std::mt19937 engine(kSeed);
    for (std::size_t trial = 0; trial < kTrials; ++trial) {
        const auto keys = generate_keys(engine);
        measure_chains(keys, results);
        measure_open_tables(keys, results);
    }
    return results;
}

void write_row(std::ostream& out, std::size_t n, std::size_t capacity, std::string_view method,
               const Totals& total) {
    const double hit = static_cast<double>(total.hits) / (kTrials * n);
    const double miss = static_cast<double>(total.misses) / (kTrials * kMisses);
    out << n << ',' << capacity << ',' << method << ',' << std::fixed
        << std::setprecision(kCsvPrecision) << hit << ',' << miss << '\n';
}

void write_chain_results(std::ostream& out, const Results& results) {
    out << kCsvHeader;
    for (std::size_t i = 0; i < kChainLoads.size(); ++i) {
        for (std::size_t j = 0; j < kChainNames.size(); ++j) {
            write_row(out, kChainLoads[i], kChainCapacity, kChainNames[j],
                      results.chains[i][j]);
        }
    }
}

void write_open_results(std::ostream& out, const Results& results) {
    out << kCsvHeader;
    for (std::size_t i = 0; i < kOpenLoads.size(); ++i) {
        for (std::size_t j = 0; j < kMethods.size(); ++j) {
            write_row(out, kOpenLoads[i], kOpenCapacity, kMethods[j].name, results.open[i][j]);
        }
    }
}

void save_results(const std::filesystem::path& output, const Results& results) {
    std::filesystem::create_directories(output);
    std::ofstream chain_csv(output / "chaining.csv", std::ios::binary);
    std::ofstream open_csv(output / "open_addressing.csv", std::ios::binary);
    chain_csv.exceptions(std::ios::failbit | std::ios::badbit);
    open_csv.exceptions(std::ios::failbit | std::ios::badbit);
    chain_csv.imbue(std::locale::classic());
    open_csv.imbue(std::locale::classic());
    write_chain_results(chain_csv, results);
    write_open_results(open_csv, results);
    chain_csv.close();
    open_csv.close();
}

}  // namespace

void run_experiment(const std::filesystem::path& output, std::ostream& log) {
    const auto results = collect_results();
    save_results(output, results);
    log << "\nChaining (" << kChainCapacity << " buckets)\n";
    write_chain_results(log, results);
    log << "\nOpen addressing (" << kOpenCapacity << " slots)\n";
    write_open_results(log, results);
    log << "\nCSV files saved\n";
}

}  // namespace dz2
