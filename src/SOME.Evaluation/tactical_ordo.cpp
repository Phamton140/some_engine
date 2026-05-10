// ============================================================
//  SOME.Evaluation/tactical_ordo.cpp
//  Implementación de la Fase 2.2: Táctica Medio Juego
// ============================================================

#include "tactical_ordo.h"
#include "../SOME.Core/bitboard.h"
#include "../SOME.MoveGen/movegen.h"
#include "../SOME.MoveGen/attacks.h"

namespace SOME {

// Valores para comparación táctica (repetido para consistencia local)
static constexpr Score PIECE_VAL[7] = {0, 100, 320, 330, 500, 900, 10000};

// ──────────────────────────────────────────────
// 1. Profilaxis: Detectar V2 del Oponente
// ──────────────────────────────────────────────
OpponentV2 TacticalAnalyzer::detectOpponentV2(const Board& board) {
    OpponentV2 oppV2;
    if (board.isInCheck()) return oppV2; // Si estamos en jaque, hay amenazas mayores

    // Simulamos que el rival mueve (Null Move)
    Board b = board;
    b.applyNullMove();
    Color them = b.sideToMove(); // el rival
    Color us   = ~them;          // nosotros

    MoveList moves;
    MoveGen::generatePseudoLegalMoves(b, moves);
    for (int i = 0; i < moves.count; ++i) {
        Move m = moves.moves[i];
        Square to = m.to();
        PieceType pt = typeOf(b.pieceAt(m.from()));

        // a) V2 Material: Captura segura o favorable
        if (m.isCapture()) {
            PieceType victimType = typeOf(board.pieceAt(to)); // board original
            if (victimType != NO_PIECE_TYPE) {
                // Si gana calidad (ej: Caballo come Torre)
                if (PIECE_VAL[victimType] > PIECE_VAL[pt]) {
                    oppV2.hasV2 = true;
                    oppV2.victimSquare = to;
                    break;
                }
                // Si la pieza está indefensa
                if (!Attacks::isAttackedBy(board, to, us)) {
                    oppV2.hasV2 = true;
                    oppV2.victimSquare = to;
                    break;
                }
            }
        }
        // b) V2 Posicional: Ocupación central segura
        else if (to == E4 || to == D4 || to == E5 || to == D5) {
            // Solo cuenta como V2 si la casilla central es segura para ellos
            if (!Attacks::isAttackedBy(board, to, us)) {
                oppV2.hasV2 = true;
                oppV2.targetSquare = to;
                break;
            }
        }
    }

    return oppV2;
}

bool TacticalAnalyzer::preventsOpponentV2(const Board& board, Move m, const OpponentV2& oppV2) {
    if (!oppV2.hasV2) return false;
    Square from = m.from();
    Square to   = m.to();

    // 1. Si salva la pieza víctima (la mueve a otro lado)
    if (oppV2.victimSquare != SQ_NONE && from == oppV2.victimSquare) return true;

    // 2. Si ataca o defiende la casilla objetivo/víctima
    Color us = board.sideToMove();
    PieceType pt = typeOf(board.pieceAt(from));
    Bitboard occ = board.allPieces() & ~bb(from);
    Bitboard reach = 0;

    switch (pt) {
        case PAWN:   reach = Attacks::PAWN_ATTACKS[us][to]; break;
        case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[to]; break;
        case BISHOP: reach = Attacks::bishopAttacks(to, occ); break;
        case ROOK:   reach = Attacks::rookAttacks(to, occ); break;
        case QUEEN:  reach = Attacks::queenAttacks(to, occ); break;
        case KING:   reach = Attacks::KING_ATTACKS[to]; break;
        default:     break;
    }

    if (oppV2.targetSquare != SQ_NONE && (reach & bb(oppV2.targetSquare))) return true;
    if (oppV2.victimSquare != SQ_NONE && (reach & bb(oppV2.victimSquare))) return true;

    return false;
}

// ──────────────────────────────────────────────
// 2. Seguridad de Peón
// ──────────────────────────────────────────────
bool TacticalAnalyzer::violatesPawnSafety(const Board& board, Move m) {
    Square from = m.from();
    PieceType pt = typeOf(board.pieceAt(from));

    // Excepción de Peones: "Los peones propios ignoran las reglas"
    if (pt == PAWN) return false;

    Color them = ~board.sideToMove();
    Square to = m.to();

    // ¿La casilla destino está atacada por un peón enemigo?
    Bitboard pawnAttackers = Attacks::PAWN_ATTACKS[~them][to] & board.bitboard(them, PAWN);
    return pawnAttackers != 0;
}

// ──────────────────────────────────────────────
// 3. V2-Prep
// ──────────────────────────────────────────────
bool TacticalAnalyzer::isV2Preparation(const Board& board, Move m) {
    if (m.isCapture()) return false; // V2-prep es preparación, no la captura en sí
    Square from = m.from();
    Square to   = m.to();
    Color us    = board.sideToMove();
    Color them  = ~us;
    PieceType pt = typeOf(board.pieceAt(from));

    // Tras mover, calculamos qué atacamos
    Bitboard occ = (board.allPieces() & ~bb(from)) | bb(to);
    Bitboard reach = 0;
    switch (pt) {
        case PAWN:   reach = Attacks::PAWN_ATTACKS[us][to]; break;
        case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[to]; break;
        case BISHOP: reach = Attacks::bishopAttacks(to, occ); break;
        case ROOK:   reach = Attacks::rookAttacks(to, occ); break;
        case QUEEN:  reach = Attacks::queenAttacks(to, occ); break;
    }

    // Comprobamos si atacamos algo valioso
    Score myVal = PIECE_VAL[pt];
    for (int ept = PAWN; ept <= QUEEN; ++ept) {
        Bitboard targets = reach & board.bitboard(them, PieceType(ept));
        while (targets) {
            Square tsq = popLsb(targets);
            // Amenaza válida si: atacamos pieza de mayor valor, o pieza indefensa
            if (PIECE_VAL[ept] > myVal || !Attacks::isAttackedBy(board, tsq, them)) {
                // Además, nuestra casilla debe ser segura
                if (!Attacks::isAttackedBy(board, to, them)) {
                    return true;
                }
            }
        }
    }
    return false;
}

// ──────────────────────────────────────────────
// 4. Plan a 3 (Mejora)
// ──────────────────────────────────────────────
bool TacticalAnalyzer::isPlan3Maneuver(const Board& board, Move m, const GameContext& ctx) {
    if (m.isCapture() || typeOf(board.pieceAt(m.from())) == PAWN) return false;

    // Solo en medio juego (tras enrocar)
    if (ctx.phase != GamePhase::MIDDLEGAME) return false;

    Square from = m.from();
    Square to   = m.to();

    // Mejora geométrica: acercarse al centro
    auto distCenter = [](Square s) {
        int f = fileOf(s);
        int r = rankOf(s);
        int df = std::abs(f - 3) < std::abs(f - 4) ? std::abs(f - 3) : std::abs(f - 4);
        int dr = std::abs(r - 3) < std::abs(r - 4) ? std::abs(r - 3) : std::abs(r - 4);
        return df + dr;
    };

    if (distCenter(to) < distCenter(from)) {
        // La casilla debe ser segura
        if (!Attacks::isAttackedBy(board, to, ~board.sideToMove())) {
            return true;
        }
    }
    return false;
}

// ──────────────────────────────────────────────
// Integradora Táctica
// ──────────────────────────────────────────────
TacticalAnalyzer::TacticalResult TacticalAnalyzer::analyzeTactic(const Board& board, Move m, const GameContext& ctx, const OpponentV2& oppV2) {
    TacticalResult res;

    // Filtro 1: Profilaxis (Máxima prioridad táctica)
    if (oppV2.hasV2 && preventsOpponentV2(board, m, oppV2)) {
        res.isValid = true;
        res.label = SOMLabel::PROPHYLAXIS;
        res.orderingBonus = 4'000'000; // Prioridad por debajo de Amenaza directa, pero encima de jerarquía
        return res;
    }

    // Filtro 2: Seguridad de Peón (Regla restrictiva)
    if (violatesPawnSafety(board, m)) {
        res.isValid = true;
        // Si no es un sacrificio ganador comprobado por búsqueda, lo penalizamos en Move Ordering
        res.orderingBonus = -3'000'000;
        return res;
    }

    // Filtro 3: V2-Prep
    if (isV2Preparation(board, m)) {
        res.isValid = true;
        res.label = SOMLabel::V2_PREP;
        res.orderingBonus = 3'500'000;
        return res;
    }

    // Filtro 4: Plan a 3
    if (isPlan3Maneuver(board, m, ctx)) {
        res.isValid = true;
        res.label = SOMLabel::PLAN_3;
        res.orderingBonus = 3'200'000;
        return res;
    }

    return res;
}

// ──────────────────────────────────────────────
// EvalConcept: Penalización estática
// ──────────────────────────────────────────────
ConceptScore TacticalOrdoConcept::evaluate(const Board& board) const {
    ConceptScore cs;

    for (Color c : {WHITE, BLACK}) {
        Score& s = (c == WHITE) ? cs.white : cs.black;
        Color them = ~c;

        // Penalizar piezas (excepto peones) amenazadas por peones rivales
        Bitboard pawnsThem = board.bitboard(them, PAWN);
        for (int pt = KNIGHT; pt <= QUEEN; ++pt) {
            Bitboard pieces = board.bitboard(c, PieceType(pt));
            while (pieces) {
                Square sq = popLsb(pieces);
                Bitboard attackers = Attacks::PAWN_ATTACKS[c][sq] & pawnsThem; // Si c fuera el rival
                if (attackers) {
                    s -= pawnSafetyPenalty;
                }
            }
        }
    }
    return cs;
}

} // namespace SOME
