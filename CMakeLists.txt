cmake_minimum_required(VERSION 3.21)
project(ChessEngine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

function(chess_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(chess_core STATIC
    src/core/board.cpp
    src/core/bitboard.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/search/search.cpp
    src/search/move_ordering.cpp
    src/search/quiescence.cpp
    src/search/transposition.cpp
    src/evaluation/evaluation.cpp
    src/evaluation/piece_square_tables.cpp
    src/protocol/uci.cpp
    src/utils/zobrist.cpp
    src/utils/timer.cpp
)
target_include_directories(chess_core PUBLIC include)
target_compile_features(chess_core PUBLIC cxx_std_20)
chess_enable_warnings(chess_core)
add_subdirectory(include/tools)

add_executable(chess_engine src/main.cpp)
target_link_libraries(chess_engine PRIVATE chess_core)
target_compile_definitions(chess_engine PRIVATE CHESS_VERSION="${PROJECT_VERSION}")
chess_enable_warnings(chess_engine)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
add_subdirectory(benchmarks)
