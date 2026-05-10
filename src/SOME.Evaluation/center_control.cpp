// SOME.Evaluation/center_control.cpp
#include "center_control.h"
#include "../SOME.Core/board.h"
#include "../SOME.Core/bitboard.h"
#include "../SOME.MoveGen/attacks.h"

namespace SOME {

ConceptScore CenterControlConcept::evaluate(const Board& board) const {
    ConceptScore cs;

    constexpr Bitboard CENTER     = Masks::CENTER_SQ;   // d4,d5,e4,e5
    constexpr Bitboard CENTER_EXT = Masks::CENTER_EXT;  // c3-f6

    for (Color c : {WHITE, BLACK}) {
        Score& s = (c == WHITE) ? cs.white : cs.black;

        // 1. Ocupación del centro exacto (bonus por pieza propia)
        Bitboard centerPieces = board.allPieces(c) & CENTER;
        s += popcount(centerPieces) * centerOccupancyBonus;

        // 2. Ataques al centro (reducido para evitar suicidios tácticos)
        Bitboard atk = Attacks::allAttacks(board, c);
        s += popcount(atk & CENTER)     * 5;  // De 20 a 5
        s += popcount(atk & CENTER_EXT) * 2;  // De 5 a 2
    }
    return cs;
}

} // namespace SOME
