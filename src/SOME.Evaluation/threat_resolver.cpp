// ============================================================
//  SOME.Evaluation/threat_resolver.cpp
//  Protocolo de Prioridad ante Amenazas SOM (Spec. Definitiva)
//
//  Jerarquía de respuesta:
//   ► Contraataque (pieza enemiga de MAYOR valor)         → P1
//   ► Defensa Triple (mismo nivel):
//       · Capturar al agresor
//       · Mover la pieza amenazada
//       · Defender la casilla                              → P2
//   ► Contraataque + Defensa simultáneos                  → MÁXIMO
// ============================================================

#include "threat_resolver.h"
#include "../SOME.Core/board.h"
#include "../SOME.MoveGen/attacks.h"
#include "../SOME.MoveGen/movegen.h"

namespace SOME {

// Valores para comparación táctica
static constexpr Score PIECE_VAL[7] = {0, 100, 320, 330, 500, 900, 10000};

// ──────────────────────────────────────────────
// Helpers
// ──────────────────────────────────────────────
bool ThreatAnalyzer::isDefended(const Board& board, Square s, Color c) {
    return Attacks::isAttackedBy(board, s, c);
}

bool ThreatAnalyzer::isAttackedByLesser(const Board& board, Square s,
                                         PieceType victimType, Color them) {
    Score victimVal = PIECE_VAL[victimType];
    Bitboard occ = board.allPieces();

    for (int pt = PAWN; pt < KING; ++pt) {
        if (PIECE_VAL[pt] > victimVal) continue; // atacada por pieza de MENOR o IGUAL valor
        Bitboard aggressors = board.bitboard(them, PieceType(pt));
        if (!aggressors) continue;

        Bitboard reach = 0;
        switch (pt) {
            case PAWN:   reach = Attacks::PAWN_ATTACKS[~them][s]; break;
            case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[s]; break;
            case BISHOP: reach = Attacks::bishopAttacks(s, occ); break;
            case ROOK:   reach = Attacks::rookAttacks(s, occ); break;
            case QUEEN:  reach = Attacks::queenAttacks(s, occ); break;
        }
        if (reach & aggressors) return true;
    }
    return false;
}

// ──────────────────────────────────────────────
// detectThreat: pieza más valiosa en peligro para `us`
// ──────────────────────────────────────────────
std::optional<ThreatInfo> ThreatAnalyzer::detectThreat(const Board& board, Color us) {
    Color them = ~us;
    Bitboard occ = board.allPieces();

    ThreatInfo best;
    Score bestRisk = 0;
    bool  found    = false;

    for (int pt = PAWN; pt <= QUEEN; ++pt) {
        Bitboard pieces = board.bitboard(us, PieceType(pt));
        while (pieces) {
            Square sq  = popLsb(pieces);
            bool attacked  = Attacks::isAttackedBy(board, sq, them);
            if (!attacked) continue;

            bool defended  = Attacks::isAttackedBy(board, sq, us);
            bool byLesser  = isAttackedByLesser(board, sq, PieceType(pt), them);
            bool isHanging = attacked && !defended;

            // Solo nos interesa si está colgante o atacada por pieza menor
            if (!isHanging && !byLesser) continue;

            // Encontrar el agresor de menor valor
            Square aggressorSq = SQ_NONE;
            PieceType aggressorType = NO_PIECE_TYPE;
            Score minAggVal = 10001;

            for (int apt = PAWN; apt <= KING; ++apt) {
                Bitboard aggressors = board.bitboard(them, PieceType(apt));
                if (!aggressors) continue;

                Bitboard reach = 0;
                switch (apt) {
                    case PAWN:   reach = Attacks::PAWN_ATTACKS[~them][sq]; break;
                    case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[sq]; break;
                    case BISHOP: reach = Attacks::bishopAttacks(sq, occ); break;
                    case ROOK:   reach = Attacks::rookAttacks(sq, occ); break;
                    case QUEEN:  reach = Attacks::queenAttacks(sq, occ); break;
                    case KING:   reach = Attacks::KING_ATTACKS[sq]; break;
                }
                Bitboard hits = reach & aggressors;
                while (hits) {
                    Square aSq = popLsb(hits);
                    if (PIECE_VAL[apt] < minAggVal) {
                        minAggVal      = PIECE_VAL[apt];
                        aggressorSq    = aSq;
                        aggressorType  = PieceType(apt);
                    }
                }
            }

            Score risk = PIECE_VAL[pt];
            if (risk > bestRisk) {
                bestRisk = risk;
                best = { sq, PieceType(pt), aggressorSq, aggressorType, isHanging, risk };
                found = true;
            }
        }
    }

    if (found) return best;
    return std::nullopt;
}

// ──────────────────────────────────────────────
// analyzeResponse: evalúa cómo responde `m` a la amenaza
//
// Spec definitiva:
//  · P1 solo:          Contraataque     → bonus 80
//  · P2 (cualquiera): Defensa Triple   → bonus 60
//    (capturar agresor | mover víctima | defender casilla)
//  · P1 + P2 juntos:  Combinación      → bonus MÁXIMO 160
//  · P1/P2 + develop: Multitarea       → +50 adicional
// ──────────────────────────────────────────────
ThreatResponse ThreatAnalyzer::analyzeResponse(const Board& board,
                                                Move m,
                                                const ThreatInfo& threat,
                                                const GameContext& ctx) {
    ThreatResponse resp;
    Color us    = board.sideToMove();
    Color them  = ~us;
    Square from = m.from();
    Square to   = m.to();
    Piece  piece = board.pieceAt(from);
    PieceType pt = typeOf(piece);

    // ─── P2: Defensa Triple (tres vías al mismo nivel) ───────────

    // Vía A: Captura al agresor
    bool capturesAggressor = (m.isCapture() && to == threat.aggressorSq);

    // Vía B: Mueve la pieza amenazada
    bool escapesVictim = (from == threat.attackedSq);

    // Vía C: Defiende la casilla (el movimiento permite cubrir a la víctima)
    bool defendsVictim = false;
    if (!escapesVictim && !capturesAggressor && threat.attackedSq != SQ_NONE) {
        // Tras mover, ¿cubre la casilla de la víctima?
        Bitboard occ = board.allPieces() & ~bb(from);
        Bitboard reach = 0;
        switch (pt) {
            case PAWN:   reach = Attacks::PAWN_ATTACKS[us][to]; break;
            case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[to]; break;
            case BISHOP: reach = Attacks::bishopAttacks(to, occ); break;
            case ROOK:   reach = Attacks::rookAttacks(to, occ); break;
            case QUEEN:  reach = Attacks::queenAttacks(to, occ); break;
            case KING:   reach = Attacks::KING_ATTACKS[to]; break;
            default: break;
        }
        // Defender = interponerse entre agresor y víctima, o atacar al agresor desde lejos
        defendsVictim = (reach & bb(threat.attackedSq)) || (reach & bb(threat.aggressorSq));
    }

    bool isDefense = capturesAggressor || escapesVictim || defendsVictim;

    // ─── P1: Contraataque (pieza enemiga de MAYOR valor) ──────────
    bool isCounterattack = false;
    {
        Bitboard occ = board.allPieces() & ~bb(from);
        Bitboard reach = 0;
        switch (pt) {
            case PAWN:   reach = Attacks::PAWN_ATTACKS[us][to]; break;
            case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[to]; break;
            case BISHOP: reach = Attacks::bishopAttacks(to, occ); break;
            case ROOK:   reach = Attacks::rookAttacks(to, occ); break;
            case QUEEN:  reach = Attacks::queenAttacks(to, occ); break;
            case KING:   reach = Attacks::KING_ATTACKS[to]; break;
            default: break;
        }
        Score myVal = PIECE_VAL[pt];
        for (int ept = PAWN + 1; ept <= QUEEN; ++ept) {
            if (PIECE_VAL[ept] <= myVal) continue; // Solo piezas de MAYOR valor
            if (board.bitboard(them, PieceType(ept)) & reach) {
                isCounterattack = true;
                break;
            }
        }
    }

    resp.resolvesThreat = isDefense || isCounterattack;
    if (!resp.resolvesThreat) {
        // ─── Prohibición de Simetría en Amenaza (Regla "Captura Primero") ───
        bool isSymmetry = false;
        Bitboard occ = board.allPieces() & ~bb(from);
        Bitboard reach = 0;
        switch (pt) {
            case PAWN:   reach = Attacks::PAWN_ATTACKS[us][to]; break;
            case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[to]; break;
            case BISHOP: reach = Attacks::bishopAttacks(to, occ); break;
            case ROOK:   reach = Attacks::rookAttacks(to, occ); break;
            case QUEEN:  reach = Attacks::queenAttacks(to, occ); break;
            case KING:   reach = Attacks::KING_ATTACKS[to]; break;
            default: break;
        }
        for (int ept = PAWN; ept <= QUEEN; ++ept) {
            if (board.bitboard(them, PieceType(ept)) & reach) {
                // Ataca a una pieza del mismo valor que la agresora O del mismo valor que la víctima
                if (PIECE_VAL[ept] == PIECE_VAL[pt] || PIECE_VAL[ept] == PIECE_VAL[threat.victimType]) {
                    isSymmetry = true;
                    break;
                }
            }
        }

        if (isSymmetry) {
            resp.isSymmetryPenalty = true;
            resp.label = SOMLabel::THREAT_NO_SYMMETRY;
            resp.bonus = -1'500'000;
        }
        return resp;
    }

    // ─── Asignar bonus según jerarquía ───────────────────────────
    if (isCounterattack && isDefense) {
        // Combinación P1+P2 → puntuación MÁXIMA
        resp.isCounterattack = true;
        resp.label  = SOMLabel::MULTITASK; // Máxima prioridad
        resp.bonus  = 160;
    } else if (isCounterattack) {
        // Solo P1
        resp.isCounterattack = true;
        resp.label  = SOMLabel::THREAT_COUNTER;
        resp.bonus  = 80;
    } else {
        // Solo P2 (cualquiera de las tres vías, mismo nivel)
        resp.label  = SOMLabel::THREAT_DEFENSE;
        resp.bonus  = 60;
    }

    // ─── Bono Multitarea extra: también desarrolla o gana espacio ─
    // (aplicable además de la clasificación de arriba)
    static const Bitboard WHITE_MINOR_HOME = bb(B1)|bb(G1)|bb(C1)|bb(F1);
    static const Bitboard BLACK_MINOR_HOME = bb(B8)|bb(G8)|bb(C8)|bb(F8);
    Bitboard minorHome = (us == WHITE) ? WHITE_MINOR_HOME : BLACK_MINOR_HOME;

    bool developsMinor = (pt == KNIGHT || pt == BISHOP) && (minorHome & bb(from));
    bool gainsSpace    = (pt == PAWN)
        && ((us == WHITE) ? (rankOf(to) >= RANK_5) : (rankOf(to) <= RANK_4));

    if ((developsMinor || gainsSpace) && resp.label != SOMLabel::MULTITASK) {
        resp.isMultitask = true;
        resp.label  = SOMLabel::MULTITASK;
        resp.bonus += 50;
    }

    return resp;
}

// ──────────────────────────────────────────────
// moveBonus: bonus de ordering para un movimiento dado
// ──────────────────────────────────────────────
Score ThreatAnalyzer::moveBonus(const Board& board, Move m, const GameContext& ctx) {
    Color us = board.sideToMove();
    auto threat = detectThreat(board, us);
    if (!threat) return 0;
    ThreatResponse resp = analyzeResponse(board, m, *threat, ctx);
    return resp.resolvesThreat ? resp.bonus : 0;
}

// ──────────────────────────────────────────────
// EvalConcept: Penalización posicional por piezas amenazadas
// ──────────────────────────────────────────────
ConceptScore ThreatResolverConcept::evaluate(const Board& board) const {
    ConceptScore cs;
 
    Bitboard whiteAttacks = Attacks::allAttacks(board, WHITE);
    Bitboard blackAttacks = Attacks::allAttacks(board, BLACK);
 
    for (Color c : {WHITE, BLACK}) {
        Score& s = (c == WHITE) ? cs.white : cs.black;
        Color them = ~c;
        Bitboard themAttacks = (c == WHITE) ? blackAttacks : whiteAttacks;
        Bitboard usAttacks   = (c == WHITE) ? whiteAttacks : blackAttacks;
        
        // Solo nos interesan las piezas propias que están atacadas por el enemigo
        Bitboard inDanger = themAttacks & board.allPieces(c);
        
        while (inDanger) {
            Square sq = popLsb(inDanger);
            PieceType pt = typeOf(board.pieceAt(sq));
            
            bool defended = usAttacks & bb(sq);
 
            if (!defended) {
                s -= hangingPiecePenalty;
            } else if (ThreatAnalyzer::isAttackedByLesser(board, sq, pt, them)) {
                s -= attackedUnsafePenalty;
            }
        }
    }
 
    return cs;
}

} // namespace SOME
