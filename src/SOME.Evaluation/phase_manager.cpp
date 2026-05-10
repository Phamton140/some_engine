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
            // Penalizar a medida que se desarrolla el juego y el rey sigue en el centro
            s -= 20; // Penalización base por rey en el centro
            
            // Penalizar más si se desarrollan piezas pero no se enroca (Carrera al Enroque)
            // "Hacerlo pieza es secundario a enrocar lo antes posible"
            if (myDev >= 2) s -= 30; // Si desarrollaste 2 o más y sigues sin enrocar
            if (myDev == 4) s -= 50; // Peor si desarrollaste todo y no enrocaste

            // Penalizar movimientos prematuros de piezas pesadas
            Bitboard queenBB = board.bitboard(c, QUEEN);
            Square queenHome = (c == WHITE) ? D1 : D8;
            bool queenMoved = !(queenBB & bb(queenHome));
            if (queenMoved && undeveloped >= 2) {
                s -= heavyPiecePenaltyPerUndeveloped * undeveloped;
            }

            Bitboard rookBB = board.bitboard(c, ROOK);
            Bitboard rookHome = (c == WHITE)
                ? (bb(A1) | bb(H1)) : (bb(A8) | bb(H8));
            int rooksHome = popcount(rookBB & rookHome);
            if (rooksHome < 2 && undeveloped >= 1) {
                s -= heavyPiecePenaltyPerUndeveloped * (2 - rooksHome);
            }

            // Compensación menor si al menos tienes derechos de enroque listos
            bool kingside = (board.castlingRights() & (c == WHITE ? WHITE_OO  : BLACK_OO))  != 0;
            bool queenside= (board.castlingRights() & (c == WHITE ? WHITE_OOO : BLACK_OOO)) != 0;
            if (kingside || queenside) {
                s += 15; // Un pequeño bono para no destruir la evaluación
            }

        } else {
            // ── MODO MEDIO JUEGO (rey enrocado) ──
            s += 80; // BONO MASIVO POR ESTAR ENROCADO (Premio absoluto de la apertura)

            // Bonus extra por haber enrocado mientras el rival no lo ha hecho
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
            // Ya no premiamos el desarrollo excesivo antes de enrocar.
            // Misión 1 (Centro con peones) ya está cubierta por CenterControlConcept.
            // Misión 2 es Enrocar. 
        } else if (ctx.isCastled(c)) {
            // Misión 3: Luego de estar enrocado, ocupar el centro con piezas es muy buena idea
            Bitboard myKnights = board.bitboard(c, KNIGHT);
            Bitboard myBishops = board.bitboard(c, BISHOP);
            Bitboard centralMinor = (myKnights | myBishops) & (Masks::CENTER_SQ | Masks::CENTER_EXT);
            
            // Bono MASIVO estático por cada pieza menor dominando el centro después del enroque
            s += popcount(centralMinor) * 35; 
        }
    }

    return cs;
}

} // namespace SOME
