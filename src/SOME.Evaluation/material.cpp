// ============================================================
//  SOME.Evaluation/material.cpp  [FASE 2 - Valuación Económica]
//  Valor dinámico de peones según columna (Sistema Ordo Magnus)
//
//  Columnas e/d → 100 cp (base)
//  Columnas c/f →  75 cp (-25%)
//  Columnas b/g →  50 cp (-50%)
//  Columnas a/h →  25 cp (-75%)
// ============================================================

#include "material.h"
#include "../SOME.Core/board.h"

namespace SOME {

// ──────────────────────────────────────────────
// Valor de peón por columna (Valuación Económica SOM)
// ──────────────────────────────────────────────
static constexpr int PAWN_COLUMN_VALUE[8] = {
    25,   // a - Nivel 4 (borde)
    50,   // b - Nivel 3
    75,   // c - Nivel 2
    100,  // d - Nivel 1 (central)
    100,  // e - Nivel 1 (central)
    75,   // f - Nivel 2
    50,   // g - Nivel 3
    25,   // h - Nivel 4 (borde)
};

ConceptScore MaterialConcept::evaluate(const Board& board) const {
    ConceptScore cs;

    auto countPieces = [&](Color c, PieceType pt) {
        return popcount(board.bitboard(c, pt));
    };

    auto scoreSide = [&](Color c) -> Score {
        Score s = 0;

        // ── Peones con Valuación Económica por columna ──
        Bitboard pawns = board.bitboard(c, PAWN);
        while (pawns) {
            Square sq = popLsb(pawns);
            s += PAWN_COLUMN_VALUE[fileOf(sq)];
        }

        // ── Piezas con valores fijos ──
        s += countPieces(c, KNIGHT) * knightValue;
        s += countPieces(c, BISHOP) * bishopValue;
        s += countPieces(c, ROOK)   * rookValue;
        s += countPieces(c, QUEEN)  * queenValue;

        // ── Bonus por par de alfiles ──
        if (countPieces(c, BISHOP) >= 2) s += bishopPairBonus;

        return s;
    };

    cs.white = scoreSide(WHITE);
    cs.black = scoreSide(BLACK);
    return cs;
}

} // namespace SOME
