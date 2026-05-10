// ============================================================
//  SOME.Evaluation/phase_manager.cpp
//  Gestión de Fases SOM + Orden Lógico de Desarrollo
// ============================================================

#include "phase_manager.h"
#include "../SOME.Core/board.h"
#include "../SOME.Core/bitboard.h"
#include "../SOME.MoveGen/attacks.h"

namespace SOME {

// ──────────────────────────────────────────────
// PhaseManagerConcept::evaluate
// ──────────────────────────────────────────────
ConceptScore PhaseManagerConcept::evaluate(const Board& board) const {
    ConceptScore cs;
    GameContext ctx = GameContext::build(board);

    for (Color c : {WHITE, BLACK}) {
        Score& s = (c == WHITE) ? cs.white : cs.black;
        Color them = ~c;

        if (ctx.phase == GamePhase::ENDGAME) continue; // No aplica en final

        bool myCastled    = ctx.isCastled(c);
        bool theirCastled = ctx.isCastled(them);
        int  myDev        = ctx.devCount(c);        // 0-4 piezas desarrolladas
        int  undeveloped  = 4 - myDev;              // Piezas menores en casillas iniciales

        // ── MODO APERTURA (rey no enrocado) ──
        if (!myCastled) {

            // Penalizar movimientos prematuros de piezas pesadas
            // (dama y torres que salieron antes del desarrollo completo)
            Bitboard queenBB = board.bitboard(c, QUEEN);
            // Casillas iniciales de la dama
            Square queenHome = (c == WHITE) ? D1 : D8;
            bool queenMoved = !(queenBB & bb(queenHome));
            if (queenMoved && undeveloped >= 2) {
                // Dama salió con ≥2 piezas menores sin desarrollar
                s -= heavyPiecePenaltyPerUndeveloped * undeveloped;
            }

            // Penalizar torres que se movieron antes del enroque
            Bitboard rookBB = board.bitboard(c, ROOK);
            Bitboard rookHome = (c == WHITE)
                ? (bb(A1) | bb(H1)) : (bb(A8) | bb(H8));
            int rooksHome = popcount(rookBB & rookHome);
            if (rooksHome < 2 && undeveloped >= 1) {
                s -= heavyPiecePenaltyPerUndeveloped * (2 - rooksHome);
            }

            // Bonus si el camino al enroque está despejado
            bool kingside = (board.castlingRights() & (c == WHITE ? WHITE_OO  : BLACK_OO))  != 0;
            bool queenside= (board.castlingRights() & (c == WHITE ? WHITE_OOO : BLACK_OOO)) != 0;
            if (kingside || queenside) {
                s += castlingReadyBonus;
            }

        } else {
            // ── MODO MEDIO JUEGO (rey enrocado) ──

            // Bonus por haber enrocado mientras el rival no lo ha hecho
            if (!theirCastled) {
                s += castledVsUncastledBonus;
            }
        }
    }

    return cs;
}

// ──────────────────────────────────────────────
// OrdenLogicoConcept::classifyMove
// Clasifica un movimiento según la Matriz de Pesos SOM
// ──────────────────────────────────────────────
OrdenLogicoConcept::MoveClassification
OrdenLogicoConcept::classifyMove(const Board& board,
                                  Move m,
                                  const GameContext& ctx) const {
    MoveClassification result;
    Color  us   = board.sideToMove();
    Square from = m.from();
    Square to   = m.to();
    Piece  piece = board.pieceAt(from);
    PieceType pt = typeOf(piece);

    // ── Casillas iniciales de piezas menores ──
    static const Bitboard WHITE_KNIGHT_HOME = bb(B1) | bb(G1);
    static const Bitboard WHITE_BISHOP_HOME = bb(C1) | bb(F1);
    static const Bitboard BLACK_KNIGHT_HOME = bb(B8) | bb(G8);
    static const Bitboard BLACK_BISHOP_HOME = bb(C8) | bb(F8);

    bool fromKnightHome = (us == WHITE)
        ? (WHITE_KNIGHT_HOME & bb(from)) != 0
        : (BLACK_KNIGHT_HOME & bb(from)) != 0;
    bool fromBishopHome = (us == WHITE)
        ? (WHITE_BISHOP_HOME & bb(from)) != 0
        : (BLACK_BISHOP_HOME & bb(from)) != 0;

    // ── Enroque ──
    if (m.isCastle()) {
        result.label        = SOMLabel::CASTLING;
        result.orderingBonus = MO_CASTLING;
        result.evalBonus    = castlingBonus;
        return result;
    }

    // ── Peón central (columnas d/e) ──
    if (pt == PAWN) {
        File f = fileOf(to);
        bool isCentralFile = (f == FILE_D || f == FILE_E);
        Rank toRank = rankOf(to);

        // Etiqueta "Espacio": peón de fila 4 → fila 5
        bool isSpaceGain = (us == WHITE)
            ? (rankOf(from) == RANK_4 && toRank == RANK_5)
            : (rankOf(from) == RANK_5 && toRank == RANK_4);

        if (isSpaceGain) {
            result.label        = SOMLabel::SPACE;
            result.orderingBonus = MO_SPACE_GAIN;
            result.evalBonus    = pawnCentralBonus / 2; // Espacio vale menos que centro
            return result;
        }

        if (isCentralFile) {
            result.label        = SOMLabel::CENTRAL_PAWN;
            result.orderingBonus = MO_CENTRAL_PAWN;
            result.evalBonus    = pawnCentralBonus;
            return result;
        }
    }

    // ── Desarrollo de Caballo ──
    if (pt == KNIGHT && fromKnightHome) {
        result.label        = SOMLabel::KNIGHT_DEV;
        result.orderingBonus = MO_KNIGHT_DEV;
        result.evalBonus    = knightDevBonus;
        return result;
    }

    // ── Desarrollo de Alfil ──
    if (pt == BISHOP && fromBishopHome) {
        result.label        = SOMLabel::BISHOP_DEV;
        result.orderingBonus = MO_BISHOP_DEV;
        result.evalBonus    = bishopDevBonus;
        return result;
    }

    // ── Piezas pesadas en apertura (penalizar) ──
    if (ctx.phase == GamePhase::OPENING && !ctx.isCastled(us)) {
        if (pt == QUEEN || pt == ROOK) {
            result.label        = SOMLabel::HEAVY_PIECE;
            result.orderingBonus = MO_HEAVY_PENALTY;
            result.evalBonus    = -20;
            return result;
        }
    }

    result.label = SOMLabel::GENERAL;
    return result;
}

// ──────────────────────────────────────────────
// OrdenLogicoConcept::evaluate
// Evalúa la posición desde la perspectiva del Orden Lógico
// ──────────────────────────────────────────────
ConceptScore OrdenLogicoConcept::evaluate(const Board& board) const {
    ConceptScore cs;
    GameContext ctx = GameContext::build(board);

    // Solo aplica en apertura/mediojuego
    if (ctx.phase == GamePhase::ENDGAME) return cs;

    for (Color c : {WHITE, BLACK}) {
        Score& s = (c == WHITE) ? cs.white : cs.black;

        if (ctx.phase == GamePhase::OPENING && !ctx.isCastled(c)) {
            // Bonus por cada pieza menor desarrollada
            s += ctx.devCount(c) * knightDevBonus / 2;

            // Bonus adicional si el centro está ocupado
            Bitboard myPawns = board.bitboard(c, PAWN);
            Bitboard centerPawns = myPawns & Masks::CENTER_SQ;
            s += popcount(centerPawns) * pawnCentralBonus;
        }
    }

    return cs;
}

} // namespace SOME
