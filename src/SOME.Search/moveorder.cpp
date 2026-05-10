// ============================================================
//  SOME.Search/moveorder.cpp
//  Ordenamiento de movimientos con jerarquía SOM integrada
// ============================================================

#include "moveorder.h"
#include "../SOME.Core/board.h"
#include "../SOME.MoveGen/attacks.h"
#include "../SOME.Evaluation/som_scorer.h"
#include "../SOME.Evaluation/game_context.h"
#include "../SOME.Evaluation/tactical_ordo.h"
#include "../SOME.UCI/logger.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <cmath>

namespace SOME {

// ──────────────────────────────────────────────
// Score MVV-LVA para capturas
// ──────────────────────────────────────────────
static int mvvLva(const Board& board, Move m) {
    Square from = m.from();
    Square to   = m.to();
    if (from >= 64 || to >= 64) return 0;
    Piece pFrom = board.pieceAt(from);
    if (pFrom == NO_PIECE) return 0;
    PieceType attacker = typeOf(pFrom);
    PieceType victim   = NO_PIECE_TYPE;

    if (m.isEnPassant())    victim = PAWN;
    else if (m.isCapture()) victim = typeOf(board.pieceAt(to));

    if (victim == NO_PIECE_TYPE) return 0;
    return MVV_VALUE[victim] * 10 - MVV_VALUE[attacker];
}

// ──────────────────────────────────────────────
// scoreMoves: asigna score a cada movimiento
//
// Capas de prioridad (de mayor a menor):
//  1. Movimiento de la TT
//  2. Promoción a dama
//  3. Capturas ganadoras/iguales (MVV-LVA)
//  4. [SOM] Movimientos que resuelven amenaza (5M+)
//  5. Killers
//  6. [SOM] Jerarquía de 8 niveles (en apertura/inicio MJ)
//  7. Capturas perdedoras
//  8. History Heuristic
// ──────────────────────────────────────────────
void scoreMoves(MoveList& moves, const Board& board,
                Move ttMove, int ply,
                const KillerMoves& killers,
                const HistoryTable& history) {

    Color us = board.sideToMove();

    GameContext ctx = GameContext::build(board);

    for (int i = 0; i < moves.count; ++i) {
        Move& m = moves.moves[i];
        int score = 0;
 
        if (m == ttMove) {
            score = MO_TT_MOVE;
        } else if (m.isPromotion() && m.promoType() == QUEEN) {
            score = MO_PROMO_QUEEN;
        } else if (m.isCapture() || m.isEnPassant()) {
            score = MO_WINNING_CAP + mvvLva(board, m);
            // Aplicar castigos/bonos directos de SOM a capturas peligrosas en apertura
            SOMClassification cls = SOMScorer::classify(board, m, ctx);
            score += cls.orderingBonus / 1000; // Escalar para encajar con el MovePicker
        } else {
            // Killers y History básico
            if (killers.isKiller(m, ply)) score = MO_KILLER_1;
            else score = MO_HISTORY + history.get(us, m);
            
            // Integración Total de Ordo Magnus
            SOMClassification cls = SOMScorer::classify(board, m, ctx);
            score += cls.orderingBonus / 1000;
        }
        m.setScore(score);
    }
}

// ──────────────────────────────────────────────
// Selección parcial: swap del mejor al frente
// ──────────────────────────────────────────────
Move pickBest(MoveList& moves, int startIdx) {
    int bestIdx = startIdx;
    for (int i = startIdx + 1; i < moves.count; ++i)
        if (moves.moves[i].score() > moves.moves[bestIdx].score())
            bestIdx = i;
    std::swap(moves.moves[startIdx], moves.moves[bestIdx]);
    return moves.moves[startIdx];
}

} // namespace SOME
