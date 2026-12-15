add_executable(chess_tests
    test_main.cpp
    test_board.cpp
    test_bitboard.cpp
    test_movegen.cpp
    test_search.cpp
    test_evaluation.cpp
    test_perft.cpp
)
target_link_libraries(chess_tests PRIVATE chess_core)
chess_enable_warnings(chess_tests)

add_test(NAME headers_smoke COMMAND chess_tests)
add_test(NAME startup COMMAND chess_engine)
set_tests_properties(startup PROPERTIES PASS_REGULAR_EXPRESSION "Chess Engine ${PROJECT_VERSION}")
