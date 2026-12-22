#include "engine/constants.hpp"
#include "engine/types.hpp"

#include <cstdint>
#include <limits>

void runBoardTests();
void runBitboardOutputTests();
void runBoardVisualizationTests();
void runSquareStringTests();
void runFENTests();
void runMoveTests();
void runPositionValidityTests();

int main() {
    static_assert(
        std::numeric_limits<std::uint64_t>::digits == 64
    );

    runBoardTests();
    runBitboardOutputTests();
    runBoardVisualizationTests();
    runSquareStringTests();
    runFENTests();
    runMoveTests();
    runPositionValidityTests();

    return 0;
}