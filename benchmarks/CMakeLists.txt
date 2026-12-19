add_executable(chess_benchmarks
    benchmark_main.cpp
    bitboard_benchmark.cpp
    perft.cpp
    search_benchmark.cpp
)

target_link_libraries(chess_benchmarks PRIVATE chess_core)