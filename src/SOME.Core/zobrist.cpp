// ============================================================
//  SOME.Core/zobrist.cpp
// ============================================================

#include "zobrist.h"
#include <random>

namespace SOME {
namespace Zobrist {

uint64_t PIECE[13][64]{};
uint64_t CASTLING[16]{};
uint64_t EN_PASSANT[8]{};
uint64_t SIDE_TO_MOVE{};

void init() {
    // Generador con semilla fija para reproducibilidad
    std::mt19937_64 rng(0xDEADBEEFCAFEBABEULL);
    auto rand64 = [&]() { return rng(); };

    for (int p = 0; p < 13; ++p)
        for (int s = 0; s < 64; ++s)
            PIECE[p][s] = rand64();

    for (int c = 0; c < 16; ++c)
        CASTLING[c] = rand64();

    for (int f = 0; f < 8; ++f)
        EN_PASSANT[f] = rand64();

    SIDE_TO_MOVE = rand64();
}

} // namespace Zobrist
} // namespace SOME
