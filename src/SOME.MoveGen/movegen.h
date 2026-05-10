#pragma once
// ============================================================
//  SOME.MoveGen/movegen.h
//  Generador de Movimientos Legales
// ============================================================

#include "../SOME.Core/types.h"
#include "../SOME.Core/board.h"
#include <array>

namespace SOME {

// Lista de movimientos con capacidad fija (máx 256 por posición)
struct MoveList {
    std::array<Move, 256> moves{};
    int count{0};

    void add(Move m)   { moves[count++] = m; }
    Move* begin()      { return moves.data(); }
    Move* end()        { return moves.data() + count; }
    const Move* begin()const { return moves.data(); }
    const Move* end()  const { return moves.data() + count; }
    bool  empty()      const { return count == 0; }
    int   size()       const { return count; }
};

namespace MoveGen {

// ──────────────────────────────────────────────
// Generación de movimientos
// ──────────────────────────────────────────────

// Genera TODOS los movimientos legales
MoveList generateLegalMoves(const Board& board);

// Genera solo capturas + promociones (para Quiescence Search)
MoveList generateCaptures(const Board& board);

// ──────────────────────────────────────────────
// Implementación interna (pseudo-legal → filtro de jaque)
// ──────────────────────────────────────────────
void generatePseudoLegalMoves(const Board& board, MoveList& list);
void generatePseudoLegalCaptures(const Board& board, MoveList& list);

} // namespace MoveGen
} // namespace SOME
