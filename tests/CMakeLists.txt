add_executable(chess_tests
    test_main.cpp
    test_types.cpp
    test_constants.cpp
    test_bitboard.cpp
    test_board.cpp
    test_movegen.cpp
    test_search.cpp
    test_evaluation.cpp
    test_perft.cpp
    test_position.cpp
    test_attacks.cpp
    test_move.cpp
)
target_link_libraries(chess_tests PRIVATE chess_core)
chess_enable_warnings(chess_tests)

add_test(NAME headers_smoke COMMAND chess_tests)
add_test(NAME startup COMMAND chess_engine)
set_tests_properties(startup PROPERTIES PASS_REGULAR_EXPRESSION "Chess Engine ${PROJECT_VERSION}")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)