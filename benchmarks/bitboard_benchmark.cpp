#include "benchmark.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <bit>
#include <stdexcept>
#include <vector>

namespace chess::benchmarks {

    Bitboard generateRandomBitboard(
        int numberOfBits,
        std::mt19937_64& generator
    ) {
        if (numberOfBits < 0 || numberOfBits > BOARD_SIZE)
            throw std::invalid_argument("Invalid population count");

        if (numberOfBits > BOARD_SIZE / 2) {
            return ~generateRandomBitboard(
                BOARD_SIZE - numberOfBits,
                generator
            );
        }

        Bitboard board = EMPTY_BOARD;

        std::uniform_int_distribution<int> distribution(
            0, BOARD_SIZE - 1
        );

        int bitsSet = 0;

        while (bitsSet < numberOfBits) {
            Square square =
                static_cast<Square>(distribution(generator));

            if (!getBit(board, square)) {
                setBit(board, square);
                ++bitsSet;
            }
        }

        return board;
    }

    void printBenchmarkResult(const BenchmarkResult& result) {
        std::ostringstream output;

        output << std::left
               << std::setw(20) << result.name
               << std::right
               << std::setw(16) << result.operations
               << std::fixed
               << std::setprecision(3)
               << std::setw(16) << result.elapsedNs / 1e6
               << std::setw(14) << result.nsPerOperation
               << std::setprecision(2)
               << std::setw(18) << result.operationsPerSecond / 1e6
               << std::setw(18) << result.checksum
               << '\n';

        std::cout << output.str();
    }

    void runBitboardBenchmarks(std::uint64_t seed) {

        constexpr std::size_t DATASET_SIZE = 100000;
        constexpr std::size_t REPETITIONS = 10;
        constexpr std::size_t TRIALS = 5;
        constexpr std::size_t NUM_ALGORITHMS = 4;

        std::mt19937_64 generator(seed);

        struct DatasetConfig {
            std::string name;
            int minBits;
            int maxBits;
            bool fullyRandom;
        };

        const std::array<DatasetConfig, 6> configurations = {{
            {"Empty",          0,  0, false},
            {"Sparse",         1,  4, false},
            {"Pawn-like",      5,  8, false},
            {"Medium density", 16, 24, false},
            {"Random",         0, 64, true},
            {"Dense",          56, 64, false}
        }};

        const std::array<std::string, NUM_ALGORITHMS> names = {
            "Naive",
            "Kernighan",
            "SWAR",
            "std::popcount"
        };

        auto runAlgorithm = [&](
            std::size_t algorithm,
            const std::vector<Bitboard>& boards,
            std::size_t repetitions
        ) -> BenchmarkResult {

            switch (algorithm) {
                case 0:
                    return benchmarkPopulationCount(
                        names[0],
                        boards,
                        [](Bitboard board) {
                            return countBitsNaive(board);
                        },
                        repetitions
                    );

                case 1:
                    return benchmarkPopulationCount(
                        names[1],
                        boards,
                        [](Bitboard board) {
                            return countBitsKernighan(board);
                        },
                        repetitions
                    );

                case 2:
                    return benchmarkPopulationCount(
                        names[2],
                        boards,
                        [](Bitboard board) {
                            return countBitsSWAR(board);
                        },
                        repetitions
                    );

                case 3:
                    return benchmarkPopulationCount(
                        names[3],
                        boards,
                        [](Bitboard board) {
                            return countBits(board);
                        },
                        repetitions
                    );

                default:
                    throw std::invalid_argument(
                        "Invalid benchmark algorithm"
                    );
            }
        };

        std::cout << "Chess Engine - Bitboard Benchmark\n";
        std::cout << "=================================\n";

#ifdef NDEBUG
        std::cout << "Assertions: Disabled\n";
#else
        std::cout << "Assertions: Enabled\n";
#endif

        std::cout << "Random seed: " << seed << '\n';
        std::cout << "Dataset size: " << DATASET_SIZE << '\n';
        std::cout << "Repetitions: " << REPETITIONS << '\n';
        std::cout << "Trials: " << TRIALS << '\n';
        std::cout << "Reported result: Median trial\n";

        for (const DatasetConfig& config : configurations) {

            std::vector<Bitboard> boards;
            boards.reserve(DATASET_SIZE);

            std::uniform_int_distribution<int> populationDistribution(
                config.minBits,
                config.maxBits
            );

            std::uint64_t expectedChecksum = 0;

            for (std::size_t i = 0; i < DATASET_SIZE; ++i) {

                Bitboard board;

                if (config.fullyRandom) {
                    board = generator();
                } else {
                    int numberOfBits =
                        populationDistribution(generator);

                    board = generateRandomBitboard(
                        numberOfBits,
                        generator
                    );
                }

                boards.push_back(board);

                expectedChecksum += std::popcount(board);
            }

            double averagePopulation =
                static_cast<double>(expectedChecksum) / boards.size();

            // Warm-up runs

            for (std::size_t i = 0; i < NUM_ALGORITHMS; ++i) {
                BenchmarkResult warmup = runAlgorithm(i, boards, 1);

                if (warmup.checksum != expectedChecksum)
                    throw std::runtime_error(
                        "Warm-up checksum validation failed"
                    );
            }

            // Measured trials

            std::array<
                std::vector<BenchmarkResult>,
                NUM_ALGORITHMS
            > results;

            for (auto& algorithmResults : results)
                algorithmResults.reserve(TRIALS);

            for (std::size_t trial = 0; trial < TRIALS; ++trial) {

                for (std::size_t i = 0; i < NUM_ALGORITHMS; ++i) {

                    std::size_t algorithm =
                        (i + trial) % NUM_ALGORITHMS;

                    BenchmarkResult result = runAlgorithm(
                        algorithm,
                        boards,
                        REPETITIONS
                    );

                    if (result.checksum !=
                        expectedChecksum * REPETITIONS) {
                        throw std::runtime_error(
                            "Benchmark checksum validation failed"
                        );
                    }

                    results[algorithm].push_back(result);
                }
            }

            // Calculate median results

            std::array<BenchmarkResult, NUM_ALGORITHMS> medians;

            for (std::size_t i = 0; i < NUM_ALGORITHMS; ++i) {

                auto& algorithmResults = results[i];

                std::sort(
                    algorithmResults.begin(),
                    algorithmResults.end(),
                    [](const BenchmarkResult& a,
                       const BenchmarkResult& b) {
                        return a.elapsedNs < b.elapsedNs;
                    }
                );

                medians[i] = algorithmResults[TRIALS / 2];
            }

            // Display results

            std::cout << "\nDataset: " << config.name << '\n';

            std::cout << "Average set bits: "
                      << averagePopulation << '\n';

            std::cout << std::string(102, '-') << '\n';

            std::cout << std::left
                      << std::setw(20) << "Algorithm"
                      << std::right
                      << std::setw(16) << "Operations"
                      << std::setw(16) << "Time (ms)"
                      << std::setw(14) << "ns/op"
                      << std::setw(18) << "Mops/sec"
                      << std::setw(18) << "Checksum"
                      << '\n';

            std::cout << std::string(102, '-') << '\n';

            for (const BenchmarkResult& result : medians)
                printBenchmarkResult(result);

            // Relative speedup compared to naive counting

            std::cout << "\nSpeedup relative to Naive:\n";

            for (std::size_t i = 0; i < NUM_ALGORITHMS; ++i) {

                std::cout << std::left
                          << std::setw(20)
                          << medians[i].name;

                if (medians[i].nsPerOperation > 0.0 &&
                    medians[0].nsPerOperation > 0.0) {

                    double speedup =
                        medians[0].nsPerOperation /
                        medians[i].nsPerOperation;

                    std::cout << speedup << "x\n";
                } else {
                    std::cout << "N/A\n";
                }
            }

            std::cout << "Checksum validation: PASS\n";
        }
    }

}