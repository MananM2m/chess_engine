add_executable(chess_benchmarks
    benchmark_main.cpp
    perft.cpp
    search_benchmark.cpp
)
target_link_libraries(chess_benchmarks PRIVATE chess_core)
chess_enable_warnings(chess_benchmarks)
