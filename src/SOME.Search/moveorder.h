#pragma once
// ============================================================
//  SOME.Search/moveorder.h
//  Ordenamiento de movimientos para maximizar podas alfa-beta
//  Integra la jerarquía SOM de 8 niveles
// ============================================================
#include "../SOME.Core/types.h"
#include "../SOME.MoveGen/movegen.h"
#include "../SOME.Evaluation/som_scorer.h"
#include "../SOME.Evaluation/game_context.h"
#include <cstring>

namespace SOME {

class Board;

// ──────────────────────────────────────────────
// Scores de ordenamiento (de mayor a menor prioridad)
// ──────────────────────────────────────────────
enum MoveOrderScore : int {
    MO_TT_MOVE      = 10'000'000,
    MO_PROMO_QUEEN  =  9'000'000,
    MO_WINNING_CAP  =  8'000'000,  // Base para MVV-LVA ganador
    MO_EQUAL_CAP    =  5'000'000,
    // ── Zona SOM: amenaza + jerarquía 8 niveles (valores en 5M+)
    // Los valores exactos los calcula SOMScorer::orderingScore()
    MO_SOM_THREAT   =  5'500'000,  // Movimiento que resuelve amenaza (base)
    MO_KILLER_1     =  4'000'000,
    MO_KILLER_2     =  3'000'000,
    // MO_SOM_HIERARCHY: 200K–3M según SOMScorer::MO_BASE[]
    MO_HISTORY      =          0,  // Base, se suma history heuristic
    MO_LOSING_CAP   = -1'000'000,
    MO_LATERAL_PAWN = -2'000'000,  // Peón lateral sin tempo
};

// Valor de pieza para MVV-LVA
constexpr int MVV_VALUE[7] = {0, 100, 320, 330, 500, 900, 10000};

// ──────────────────────────────────────────────
// Killer Moves (2 por profundidad)
// ──────────────────────────────────────────────
constexpr int MAX_PLY = 128;

struct KillerMoves {
    Move killers[MAX_PLY][2]{};

    void store(Move m, int ply) {
        if (m != killers[ply][0]) {
            killers[ply][1] = killers[ply][0];
            killers[ply][0] = m;
        }
    }
    bool isKiller(Move m, int ply) const {
        return m == killers[ply][0] || m == killers[ply][1];
    }
};

// ──────────────────────────────────────────────
// History Heuristic
// ──────────────────────────────────────────────
struct HistoryTable {
    int table[2][64][64]{}; // [color][from][to]

    void update(Color c, Move m, int bonus) {
        int& h = table[c][m.from()][m.to()];
        h += bonus - h * std::abs(bonus) / 16384; // Gravity
    }
    int get(Color c, Move m) const {
        return table[c][m.from()][m.to()];
    }
    void clear() { std::memset(table, 0, sizeof(table)); }
};

// ──────────────────────────────────────────────
// Función principal de scoring y ordenamiento
// Incorpora la jerarquía SOM como capa de prioridad
// ──────────────────────────────────────────────
void scoreMoves(MoveList& moves, const Board& board,
                Move ttMove, int ply,
                const KillerMoves& killers,
                const HistoryTable& history);

// Selección parcial (pick best sin ordenar todo el array)
Move pickBest(MoveList& moves, int startIdx);

} // namespace SOME
