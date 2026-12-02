#include <exception>
#include <filesystem>
#include <iostream>
#include <string_view>

#include "experiment.h"
#include "self_checks.h"

int main(int argc, char** argv) {
    try {
        const std::string_view command = argc == 2 ? argv[1] : "";
        if (argc > 2 || (command.substr(0, 1) == "-" && command != "--self-test")) {
            std::cerr << "Usage: hash_lab [output_directory | --self-test]\n";
            return 2;
        }
        dz2::run_self_checks();
        std::cout << "Hash table self-checks passed\n";
        if (command == "--self-test") {
            return 0;
        }
        dz2::run_experiment(argc == 2 ? std::filesystem::path(argv[1]) : "results", std::cout);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
