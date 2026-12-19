#pragma once

#include "engine/core/bitboard.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <random>
#include <string>
#include <vector>

namespace chess::benchmarks {

    struct BenchmarkResult {
        std::string name;
        std::size_t operations = 0;
        double elapsedNs = 0.0;
        double nsPerOperation = 0.0;
        double operationsPerSecond = 0.0;
        std::uint64_t checksum = 0;
    };

    template<typename Function>
    BenchmarkResult benchmarkPopulationCount(
        const std::string& name,
        const std::vector<Bitboard>& boards,
        Function function,
        std::size_t repetitions
    ) {
        BenchmarkResult result;
        result.name = name;

        if (boards.empty() || repetitions == 0)
            return result;

        if (repetitions >
            std::numeric_limits<std::size_t>::max() / boards.size())
            throw std::overflow_error("Operation count overflow");

        result.operations = boards.size() * repetitions;

        if (result.operations >
            std::numeric_limits<std::uint64_t>::max() / BOARD_SIZE)
            throw std::overflow_error("Checksum may overflow");

        std::uint64_t checksum = 0;

        auto start = std::chrono::steady_clock::now();

        for (std::size_t i = 0; i < repetitions; ++i) {
            for (Bitboard board : boards) {
                checksum += function(board);
            }
        }

        auto end = std::chrono::steady_clock::now();

        result.elapsedNs =
            std::chrono::duration<double, std::nano>(
                end - start
            ).count();

        result.checksum = checksum;

        result.nsPerOperation =
            result.elapsedNs / result.operations;

        if (result.elapsedNs > 0.0) {
            result.operationsPerSecond =
                result.operations * 1e9 / result.elapsedNs;
        }

        return result;
    }

    Bitboard generateRandomBitboard(
        int numberOfBits,
        std::mt19937_64& generator
    );

    void printBenchmarkResult(
        const BenchmarkResult& result
    );

    void runBitboardBenchmarks(std::uint64_t seed = 42);

}