#include "engine/constants.hpp"
#include "engine/types.hpp"

#include <cstdint>
#include <limits>

int main() {
    static_assert(std::numeric_limits<std::uint64_t>::digits == 64);
    return 0;
}
