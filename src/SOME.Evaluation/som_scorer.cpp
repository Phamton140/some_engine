// ============================================================
//  SOME.Evaluation/som_scorer.cpp
//  Clasificador SOM: Jerarquía de 8 niveles + tempo
// ============================================================

#include "som_scorer.h"
#include "../SOME.Core/board.h"
#include "../SOME.Core/bitboard.h"
#include "../SOME.MoveGen/attacks.h"
#include "threat_resolver.h"

namespace SOME {

// ──────────────────────────────────────────────
// Casillas iniciales de cada tipo de pieza
// ──────────────────────────────────────────────
static const Bitboard KNIGHT_HOME[2] = { bb(B1)|bb(G1), bb(B8)|bb(G8) };
static const Bitboard BISHOP_HOME[2] = { bb(C1)|bb(F1), bb(C8)|bb(F8) };
static const Bitboard ROOK_HOME[2]   = { bb(A1)|bb(H1), bb(A8)|bb(H8) };
static const Bitboard QUEEN_HOME[2]  = { bb(D1),        bb(D8)         };

// ──────────────────────────────────────────────
// isCenterOccupation: peón ocupa e4,d4,e5,d5
// ──────────────────────────────────────────────
bool SOMScorer::isCenterOccupation(Move m, Color us) {
    Square to = m.to();
    // Centro Nivel 1 exacto: d4,e4,d5,e5
    return (to == D4 || to == E4 || to == D5 || to == E5);
}

// ──────────────────────────────────────────────
// isDevelopment: pieza (no peón) sale de casilla inicial
// ──────────────────────────────────────────────
bool SOMScorer::isDevelopment(const Board& board, Move m, Color us) {
    Square from = m.from();
    Piece piece = board.pieceAt(from);
    if (piece == NO_PIECE) return false;
    PieceType pt = typeOf(piece);

    if (pt == PAWN || pt == KING) return false; // Peones y reyes no cuentan

    switch (pt) {
        case KNIGHT: return (KNIGHT_HOME[us] & bb(from)) != 0;
        case BISHOP: return (BISHOP_HOME[us] & bb(from)) != 0;
        case ROOK:   return (ROOK_HOME[us]   & bb(from)) != 0;
        case QUEEN:  return (QUEEN_HOME[us]  & bb(from)) != 0;
        default:     return false;
    }
}

// ──────────────────────────────────────────────
// isSpaceGain: peón que YA está en el centro avanza
//   Blancas: peón en e4/d4 avanza a e5/d5
//   Negras:  peón en e5/d5 avanza a e4/d4
// ──────────────────────────────────────────────
bool SOMScorer::isSpaceGain(Move m, Color us) {
    Square to = m.to();
    Rank r = rankOf(to);
    // Para Ordo Magnus, entrar en las filas centrales (4/5) es ganar espacio
    if (us == WHITE) return (r >= RANK_4); 
    else             return (r <= RANK_5);
}

// ──────────────────────────────────────────────
// gainsTempoAgainst: el movimiento ataca alguna pieza rival
// ──────────────────────────────────────────────
bool SOMScorer::gainsTempoAgainst(const Board& board, Move m, Color us) {
    Color them = ~us;
    Square to  = m.to();
    Square from = m.from();
    Piece  piece = board.pieceAt(from);
    PieceType pt = typeOf(piece);
    Bitboard occ = board.allPieces() & ~bb(from);

    // ¿El destino ataca alguna pieza enemiga?
    Bitboard reach = 0;
    switch (pt) {
        case PAWN:   reach = Attacks::PAWN_ATTACKS[us][to]; break;
        case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[to]; break;
        case BISHOP: reach = Attacks::bishopAttacks(to, occ); break;
        case ROOK:   reach = Attacks::rookAttacks(to, occ); break;
        case QUEEN:  reach = Attacks::queenAttacks(to, occ); break;
        default: return false;
    }

    // Ataca alguna pieza enemiga (cualquier valor)
    return (reach & board.allPieces(them)) != 0;
}

// ──────────────────────────────────────────────
// lateralPawnGainsTempo: peón a/b/g/h es válido si
//   · ataca una pieza rival (tempo ofensivo)
//   · defiende una pieza propia (tempo defensivo)
// ──────────────────────────────────────────────
bool SOMScorer::lateralPawnGainsTempo(const Board& board, Move m) {
    Color us   = board.sideToMove();
    Color them = ~us;
    Square to  = m.to();

    // ¿Ataca alguna pieza rival?
    Bitboard pawnAtk = Attacks::PAWN_ATTACKS[us][to];
    if (pawnAtk & board.allPieces(them)) return true;

    // ¿Defiende alguna pieza propia adyacente?
    if (pawnAtk & board.allPieces(us)) return true;

    return false;
}

// ──────────────────────────────────────────────
// Regla de Inmunidad por Obstrucción (Economy of Times)
// ──────────────────────────────────────────────
static bool isExpelledByKnightTempo(const Board& board, Square queenSq, Color us) {
    Color them = ~us;
    Bitboard theirKnights = board.bitboard(them, KNIGHT);
    Bitboard undevelopedRank = (them == WHITE) ? Masks::RANK_1 : Masks::RANK_8;
    theirKnights &= undevelopedRank;

    while (theirKnights) {
        Square knightSq = popLsb(theirKnights);
        Bitboard knightMoves = Attacks::knightAttacks(knightSq);
        Bitboard themPieces = board.bitboard(them, PAWN) | board.bitboard(them, KNIGHT) | 
                              board.bitboard(them, BISHOP) | board.bitboard(them, ROOK) | 
                              board.bitboard(them, QUEEN) | board.bitboard(them, KING);
        knightMoves &= ~themPieces;
        Bitboard attacksToQueen = Attacks::knightAttacks(queenSq);
        if (knightMoves & attacksToQueen) return true;
    }
    return false;
}

// ──────────────────────────────────────────────
// classify: clasificación completa en 8 niveles
// ──────────────────────────────────────────────
SOMClassification SOMScorer::classify(const Board& board,
                                       Move m,
                                       const GameContext& ctx) {
    SOMClassification result;
    Color    us    = board.sideToMove();
    Square   from  = m.from();
    Square   to    = m.to();
    Piece    piece = board.pieceAt(from);
    PieceType pt   = (piece != NO_PIECE) ? typeOf(piece) : NO_PIECE_TYPE;
    File     f     = fileOf(from); // columna de origen

    // ── Enroque (Misión 2: Enrocar lo antes posible) ─────────
    if (m.isCastle()) {
        result.label        = SOMLabel::CASTLING;
        result.hierarchy    = 1;
        result.orderingBonus = MO_BASE[1] + 1'000'000; // Prioridad casi absoluta
        result.evalBonus    = 90; // Súper incentivo posicional
        return result;
    }

    // ── Lógica por tipo de pieza ────────────────────────────────────
    switch (pt) {

    case PAWN: {
        File fromFile = fileOf(from);
        File toFile = fileOf(to);
        bool isCentral  = (toFile == FILE_D || toFile == FILE_E);
        bool isSemiCent = (toFile == FILE_C || toFile == FILE_F);
        bool isLateral  = (toFile == FILE_A || toFile == FILE_B ||
                           toFile == FILE_G || toFile == FILE_H);

        // --- Regla: Defensa Armónica (d3/Cc6 según Alfil) ---
        int bishopBlockPenalty = 0;
        int piezaFueraBonus = 0;
        bool blocksBishop = false;
        bool piezaFuera = false;
        bool isHarmonicPawn = false;
 
        if (us == WHITE) {
            if (from == D2 && to == D3) {
                if (board.pieceAt(F1) == W_BISHOP) blocksBishop = true;
                else if (board.bitboard(WHITE, BISHOP) & ~(Masks::RANK_1 | Masks::RANK_2)) piezaFuera = true;
                
                // Defensa Armónica: d3 si el alfil ya salió
                if (board.pieceAt(F1) != W_BISHOP && board.pieceAt(C1) != W_BISHOP) isHarmonicPawn = true;
            } else if (from == E2 && to == E3) {
                if (board.pieceAt(C1) == W_BISHOP) blocksBishop = true;
            }
        } else {
            if (from == D7 && to == D6) {
                if (board.pieceAt(F8) == B_BISHOP) blocksBishop = true;
                else if (board.bitboard(BLACK, BISHOP) & ~(Masks::RANK_7 | Masks::RANK_8)) piezaFuera = true;
 
                if (board.pieceAt(F8) != B_BISHOP && board.pieceAt(C8) != B_BISHOP) isHarmonicPawn = true;
            } else if (from == E7 && to == E6) {
                if (board.pieceAt(C8) == B_BISHOP) blocksBishop = true;
            }
        }
 
        if (blocksBishop) bishopBlockPenalty = -1'000'000;
        if (piezaFuera || isHarmonicPawn) piezaFueraBonus = 15;
 
        // --- Regla: Prioridad de Amenazas (Protocolo Prio 0) ---
        auto threat = ThreatAnalyzer::detectThreat(board, us);
        if (threat.has_value()) {
            if (from == threat->attackedSq || to == threat->aggressorSq) {
                result.label = SOMLabel::THREAT_DEFENSE;
                result.hierarchy = 0; 
                result.orderingBonus = MO_BASE[0] + 10'000'000;
                result.evalBonus = 1000; 
                return result;
            }
        }

        int structPenalty = 0;
        // Estructura (Prio 5): Penalización si un peón se aleja de las columnas centrales
        if (m.isCapture() && fromFile != toFile) {
            int distFromCenter = std::min(std::abs(fromFile - FILE_D), std::abs(fromFile - FILE_E));
            int distToCenter = std::min(std::abs(toFile - FILE_D), std::abs(toFile - FILE_E));
            if (distToCenter > distFromCenter) {
                structPenalty = -15; // Se aleja del centro
            }
        }

        // Centro exacto (e4/d4/e5/d5) → Nivel 1
        if (isCenterOccupation(m, us)) {
            // Regla: No romper el centro prematuramente contra el peón rival (evitar Apertura del Centro / Escandinava temprana)
            bool isEarlyBreak = false;
            if (us == WHITE && to == D4 && board.pieceAt(E5) == B_PAWN) isEarlyBreak = true;
            if (us == BLACK && to == D5 && board.pieceAt(E4) == W_PAWN) isEarlyBreak = true;

            if (isEarlyBreak && ctx.phase == GamePhase::OPENING && ctx.devCount(us) < 2) {
                // Penalizar la ruptura si tenemos menos de 2 piezas desarrolladas
                result.label        = SOMLabel::GENERAL;
                result.hierarchy    = 5;
                result.orderingBonus = MO_BASE[5];
                result.evalBonus    = -10; 
                return result;
            }

            result.label        = SOMLabel::CENTRAL_PAWN;
            result.hierarchy    = 1;
            result.orderingBonus = MO_BASE[1];
            result.evalBonus    = 35 + structPenalty; // Balanceado para priorizar caballos después del primer peón
            return result;
        }

        // --- Regla: Muro de Apertura (No incursión si no hay enroque) ---
        if (isSpaceGain(m, us) && !ctx.isCastled(us)) {
            // Penalización extrema para f5/f4 antes de enrocar (Debilidad real)
            int kingWeakness = (fromFile == FILE_F) ? 2'000'000 : 0;
 
            result.label        = SOMLabel::SPACE;
            result.hierarchy    = 8; 
            result.orderingBonus = -7'000'000 - kingWeakness; 
            result.evalBonus    = -150 - (kingWeakness / 10000); 
            return result;
        }
 
        // Espacio: peón central avanzando desde fila 4→5
        if (isSpaceGain(m, us)) {
            result.label        = SOMLabel::SPACE;
            result.hierarchy    = 1; 
            result.orderingBonus = MO_BASE[1] - 200'000; 
            result.evalBonus    = 15 + structPenalty;
            return result;
        }

        // Peón c/f → Nivel 5 (siempre válido, solo menor prioridad)
        if (isSemiCent) {
            result.label        = SOMLabel::GENERAL;
            result.hierarchy    = 5;
            result.orderingBonus = MO_BASE[5];
            result.evalBonus    = 5 + structPenalty;
            return result;
        }

        // Peón lateral a/b/g/h → Nivel 8 SOLO si gana tempo
        if (isLateral) {
            bool gainsTempo = lateralPawnGainsTempo(board, m);
            result.label        = SOMLabel::GENERAL;
            result.hierarchy    = 8;
            result.isLegalByTempo = gainsTempo;
            result.orderingBonus = gainsTempo ? MO_BASE[8] : MO_LATERAL_NO_TEMPO;
            result.evalBonus    = (gainsTempo ? 5 : -10) + structPenalty;
            return result;
        }

        // Peones centrales que no alcanzan el centro exacto aún (e2→e3, etc.)
        if (isCentral) {
            result.label        = SOMLabel::CENTRAL_PAWN;
            result.hierarchy    = piezaFuera ? 5 : 1;
            result.orderingBonus = piezaFuera ? MO_BASE[5] : (MO_BASE[1] - 400'000);
            result.orderingBonus += bishopBlockPenalty;
            
            // 3. Ejecución Rápida en Apertura: dar prioridad altísima si aplica Pieza Fuera
            if (piezaFuera) {
                result.orderingBonus += 2'000'000; // Para que search() lo explore instantáneamente
            }
            
            result.evalBonus    = 10 + structPenalty + piezaFueraBonus;
            return result;
        }

        break;
    }

    case KNIGHT: {
        bool isDev = isDevelopment(board, m, us);
        bool isHarmonicKnight = false;
        if (us == WHITE && to == C3 && (board.pieceAt(C1) == W_BISHOP || board.pieceAt(F1) == W_BISHOP)) isHarmonicKnight = true;
        if (us == BLACK && to == C6 && (board.pieceAt(C8) == B_BISHOP || board.pieceAt(F8) == B_BISHOP)) isHarmonicKnight = true;
 
        // Misión 3: Ocupar centro con piezas DESPUÉS del enroque
        bool inCenter = (bb(to) & (Masks::CENTER_SQ | Masks::CENTER_EXT)) != 0;
        int centerPieceBonus = 0;
        int centerOrderBonus = 0;
        if (inCenter) {
            if (ctx.isCastled(us)) {
                centerPieceBonus = 35;
                centerOrderBonus = 250'000;
            } else if (ctx.phase == GamePhase::OPENING) {
                // Penalizar si salta al centro antes de enrocar (excepto desarrollo a c3/f3)
                if (to == D4 || to == E4 || to == D5 || to == E5) {
                    centerPieceBonus = -20;
                    centerOrderBonus = -100'000;
                }
            }
        }

        result.label        = isDev ? SOMLabel::KNIGHT_DEV : SOMLabel::GENERAL;
        result.hierarchy    = 2;
        result.orderingBonus = MO_BASE[2] + (isHarmonicKnight ? 500'000 : 0) + centerOrderBonus;
        result.evalBonus    = (isDev ? 30 : 0) + (isHarmonicKnight ? 10 : 0) + centerPieceBonus;
        return result;
    }

    case BISHOP: {
        bool isDev = isDevelopment(board, m, us);
        
        // Misión 3: Ocupar centro con piezas DESPUÉS del enroque
        bool inCenter = (bb(to) & (Masks::CENTER_SQ | Masks::CENTER_EXT)) != 0;
        int centerPieceBonus = 0;
        int centerOrderBonus = 0;
        if (inCenter) {
            if (ctx.isCastled(us)) {
                centerPieceBonus = 30;
                centerOrderBonus = 200'000;
            } else if (ctx.phase == GamePhase::OPENING) {
                if (to == D4 || to == E4 || to == D5 || to == E5) {
                    centerPieceBonus = -15;
                    centerOrderBonus = -80'000;
                }
            }
        }

        result.label        = isDev ? SOMLabel::BISHOP_DEV : SOMLabel::GENERAL;
        result.hierarchy    = 3;
        result.orderingBonus = MO_BASE[3] + centerOrderBonus;
        result.evalBonus    = (isDev ? 25 : 0) + centerPieceBonus;
        return result;
    }

    case QUEEN:
        // Nivel 6 en apertura (con penalización si desarrollo incompleto)
        // Regla: Inmunidad por Obstrucción (Economía de Tiempos)
        if (ctx.phase == GamePhase::OPENING) {
            int undeveloped = 4 - ctx.devCount(us);
            int queenPenalty = undeveloped * 10;
            int orderBonus = MO_BASE[6] - undeveloped * 100'000;
            
            // Si la Dama captura y se centraliza tempranamente
            if (m.isCapture() || isCenterOccupation(m, us)) {
                // Verificar si el rival puede expulsarla ganando un tiempo con un caballo
                if (isExpelledByKnightTempo(board, to, us)) {
                    queenPenalty += 30; // Penalización severa por regalar tiempos (-1 tempo)
                    orderBonus -= 200'000; 
                } else {
                    // Bono de centralización (Inmunidad por Obstrucción / Casilla segura)
                    queenPenalty -= 20; 
                    orderBonus += 150'000;
                }
            }
            
            result.label        = SOMLabel::HEAVY_PIECE;
            result.hierarchy    = 6;
            result.orderingBonus = orderBonus;
            result.evalBonus    = -queenPenalty;
        } else {
            result.label        = SOMLabel::GENERAL;
            result.hierarchy    = 6;
            result.orderingBonus = MO_BASE[6];
        }
        return result;

    case ROOK:
        if (ctx.phase == GamePhase::OPENING && !ctx.isCastled(us)) {
            result.label        = SOMLabel::HEAVY_PIECE;
            result.hierarchy    = 7;
            result.orderingBonus = MO_BASE[7] - 200'000;
            result.evalBonus    = -5;
        } else {
            result.label        = SOMLabel::GENERAL;
            result.hierarchy    = 7;
            result.orderingBonus = MO_BASE[7];
        }
        return result;

    default:
        break;
    }

    // Caso general
    result.label        = SOMLabel::GENERAL;
    result.hierarchy    = 8;
    result.orderingBonus = 0;
    return result;
}

// ──────────────────────────────────────────────
// orderingScore: score total SOM para Move Ordering
//
// Prioridad absoluta de amenazas: si hay amenaza y el movimiento
// la resuelve, ese bonus se superpone a la jerarquía.
// Si no hay amenaza → se usa la jerarquía de 8 niveles.
// ──────────────────────────────────────────────
int SOMScorer::orderingScore(const Board& board, Move m, const GameContext& ctx) {
    Color us = board.sideToMove();

    // ── HARD CLAMP: Muro de Apertura (Turno 1 Blancas en StartPos) ──
    if (us == WHITE && board.fullmoveNumber() == 1) {
        // Verificación rápida de la estructura de la posición inicial
        bool isStartpos = (board.pieceAt(D2) == W_PAWN && board.pieceAt(E2) == W_PAWN &&
                           board.pieceAt(D4) == NO_PIECE && board.pieceAt(E4) == NO_PIECE &&
                           board.pieceAt(B1) == W_KNIGHT && board.pieceAt(G1) == W_KNIGHT);
        if (isStartpos) {
            Square from = m.from();
            Square to   = m.to();
            // Solo se permite e2e4 o d2d4
            if ((from == E2 && to == E4) || (from == D2 && to == D4)) {
                return 5'000'000; // Bono de Prioridad Masivo
            } else {
                return -5'000'000; // Penalización Crítica
            }
        }
    }

    // 2. INTERRUPTOR DE AMENAZA (Threat Resolver)
    auto threat = ThreatAnalyzer::detectThreat(board, us);
    if (threat) {
        ThreatResponse resp = ThreatAnalyzer::analyzeResponse(board, m, *threat, ctx);
        if (resp.resolvesThreat) {
            // El bonus de amenaza se SUMA a la base de jerarquía para no perder el orden relativo
            SOMClassification cls = classify(board, m, ctx);
            return 5'000'000 + resp.bonus * 10'000 + cls.orderingBonus;
        } else if (resp.isSymmetryPenalty) {
            // Prohibición de simetría
            return -1'500'000;
        } else {
            // Si la jugada no resuelve la amenaza de una pieza de igual/mayor valor,
            // ANULAMOS el bono posicional y la enviamos al fondo (desplazando a d5, etc.)
            return -3'000'000;
        }
    }

    // 3. Sin amenaza: jerarquía pura de 8 niveles
    SOMClassification cls = classify(board, m, ctx);
    return cls.orderingBonus;
}

} // namespace SOME
