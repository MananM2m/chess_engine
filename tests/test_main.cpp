#include "engine/constants.hpp"
#include "engine/types.hpp"

#include <cstdint>
#include <limits>

void runBoardTests();
void runBitboardOutputTests();

int main() {
    static_assert(std::numeric_limits<std::uint64_t>::digits == 64);

    runBoardTests();
    runBitboardOutputTests();

    return 0;
}