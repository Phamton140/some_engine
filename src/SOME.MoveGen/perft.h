#pragma once
// ============================================================
//  SOME.MoveGen/perft.h
//  Sistema PERFT para validación de correctitud legal
// ============================================================

#include "../SOME.Core/types.h"
#include "../SOME.Core/board.h"
#include <cstdint>
#include <string>

namespace SOME {
namespace Perft {

// ──────────────────────────────────────────────
// Resultado de un nodo PERFT
// ──────────────────────────────────────────────
struct PerftResult {
    uint64_t nodes{0};
    uint64_t captures{0};
    uint64_t enPassants{0};
    uint64_t castles{0};
    uint64_t promotions{0};
    uint64_t checks{0};
};

// ──────────────────────────────────────────────
// Nodo PERFT simple (solo cuenta nodos hoja)
// ──────────────────────────────────────────────
uint64_t perft(Board& board, int depth);

// PERFT con desglose completo (movimiento raíz)
PerftResult perftDetailed(Board& board, int depth);

// PERFT dividido por movimiento desde la raíz (para debug)
void perftDivide(Board& board, int depth);

// ──────────────────────────────────────────────
// Suite de pruebas conocidas (posiciones estándar)
// ──────────────────────────────────────────────
struct PerftSuite {
    std::string fen;
    int depth;
    uint64_t expected;
    std::string name;
};

bool runSuite(bool verbose = true);

} // namespace Perft
} // namespace SOME
