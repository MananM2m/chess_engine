#include "benchmark.hpp"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    try {
        std::uint64_t seed = 42;

        if (argc > 1)
            seed = std::stoull(argv[1]);

        chess::benchmarks::runBitboardBenchmarks(seed);

        return 0;

    } catch (const std::exception& error) {
        std::cerr << "Benchmark error: "
                  << error.what()
                  << '\n';

        return 1;
    }
}