// ============================================================
//  SOME.Core/bitboard.cpp
// ============================================================

#include "bitboard.h"
#include <iostream>
#include <iomanip>

namespace SOME {

namespace Masks {
    Bitboard FILES[8]{};
    Bitboard RANKS[8]{};
    Bitboard SQUARE_BB[64]{};
    Bitboard BETWEEN[64][64]{};
    Bitboard LINE[64][64]{};
    Bitboard ADJACENT_FILES[8]{};
    Bitboard PASSED_PAWN_MASK[2][64]{};
    Bitboard ISOLATED_PAWN_MASK[8]{};
} // namespace Masks

void printBitboard(Bitboard b) {
    std::cout << "\n  +---+---+---+---+---+---+---+---+\n";
    for (int r = 7; r >= 0; --r) {
        std::cout << (r + 1) << " |";
        for (int f = 0; f < 8; ++f) {
            Square s = makeSquare(File(f), Rank(r));
            std::cout << (b & bb(s) ? " X " : "   ") << "|";
        }
        std::cout << "\n  +---+---+---+---+---+---+---+---+\n";
    }
    std::cout << "    a   b   c   d   e   f   g   h\n\n";
}

} // namespace SOME
