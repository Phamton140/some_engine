#pragma once
// ============================================================
//  SOME.Evaluation/game_context.h
//  Estado compartido de fase de partida (Singleton por búsqueda)
//
//  Centraliza la detección de APERTURA / MEDIO JUEGO / FINAL
//  y el estado del enroque para que todos los EvalConcept
//  puedan consultarlo sin recalcularlo.
// ============================================================

#include "../SOME.Core/types.h"
#include "../SOME.Core/board.h"
#include "../SOME.Core/bitboard.h"

namespace SOME {

// ──────────────────────────────────────────────
// Fase de partida SOM
// ──────────────────────────────────────────────
enum class GamePhase {
    OPENING,    // Rey sin enrocar, desarrollo incompleto
    MIDDLEGAME, // Rey enrocado (o perdido), juego creativo
    ENDGAME     // Material reducido
};

// ──────────────────────────────────────────────
// Tipo de movimiento SOM (para logging explicativo)
// ──────────────────────────────────────────────
enum class SOMLabel {
    NONE,
    CENTRAL_PAWN,   // e/d peon empuje
    SPACE,          // peon fila 4→5 (expansión)
    KNIGHT_DEV,     // desarrollo de caballo
    BISHOP_DEV,     // desarrollo de alfil
    CASTLING,       // enroque
    THREAT_COUNTER, // contraataque a pieza mayor
    THREAT_DEFENSE, // defensa/huida/captura agresora
    THREAT_NO_SYMMETRY, // No-Simetría: ataca pieza de mismo valor
    MULTITASK,      // resuelve amenaza Y desarrolla
    HEAVY_PIECE,    // movimiento de dama/torre (penalizado en apertura)
    ENDGAME_KING,   // activación del rey en el final
    // ── Táctica Medio Juego (Fase 2.2) ──
    PROPHYLAXIS,    // Anula la V2 del rival
    V2_PREP,        // Prepara una captura según reglas SOM (Seguridad Peón)
    PLAN_3,         // Maniobra de mejora (Plan a 3)
    GENERAL,        // movimiento general sin etiqueta especial
};

constexpr const char* somLabelName(SOMLabel l) {
    switch (l) {
        case SOMLabel::CENTRAL_PAWN:   return "CentroP";
        case SOMLabel::SPACE:          return "Espacio";
        case SOMLabel::KNIGHT_DEV:     return "DesarrolloN";
        case SOMLabel::BISHOP_DEV:     return "DesarrolloA";
        case SOMLabel::CASTLING:       return "Enroque";
        case SOMLabel::THREAT_COUNTER: return "Contraataque";
        case SOMLabel::THREAT_DEFENSE: return "Defensa";
        case SOMLabel::THREAT_NO_SYMMETRY: return "No-Simetría";
        case SOMLabel::MULTITASK:      return "Multitarea";
        case SOMLabel::HEAVY_PIECE:    return "PiezaPesada";
        case SOMLabel::ENDGAME_KING:   return "ReyFinal";
        case SOMLabel::PROPHYLAXIS:    return "Tact-Profilaxis";
        case SOMLabel::V2_PREP:        return "Tact-V2Prep";
        case SOMLabel::PLAN_3:         return "Tact-Plan3";
        default:                       return "General";
    }
}

// ──────────────────────────────────────────────
// Contexto de Partida - Se calcula una vez por evaluación
// ──────────────────────────────────────────────
struct GameContext {
    GamePhase phase{GamePhase::OPENING};

    bool whiteCastled{false};   // El rey blanco ya enrocó
    bool blackCastled{false};   // El rey negro ya enrocó

    int  materialPhase{0};      // 0=final, 24=apertura completa
    int  minorDevWhite{0};      // Caballos+alfiles blancos desarrollados
    int  minorDevBlack{0};      // Caballos+alfiles negros desarrollados
    bool minorDevComplete[2]{false, false}; // Desarrollo menor completo [color]

    // Casillas del centro atacadas por cada bando
    Bitboard centerAttacks[2]{0, 0};

    // ──────────────────────────────────────────────
    // Construcción desde el tablero
    // ──────────────────────────────────────────────
    static GameContext build(const Board& board) {
        GameContext ctx;

        // ── Fase por material ──
        int phase = 0;
        phase += popcount(board.bitboard(WHITE, KNIGHT) | board.bitboard(BLACK, KNIGHT));
        phase += popcount(board.bitboard(WHITE, BISHOP) | board.bitboard(BLACK, BISHOP));
        phase += popcount(board.bitboard(WHITE, ROOK)   | board.bitboard(BLACK, ROOK))   * 2;
        phase += popcount(board.bitboard(WHITE, QUEEN)  | board.bitboard(BLACK, QUEEN))  * 4;
        ctx.materialPhase = std::min(phase, 24);

        // ── Estado del enroque ──
        // Inferir si enrocó: el rey ya no tiene derechos Y está en columna g/c
        Square wKing = board.kingSquare(WHITE);
        Square bKing = board.kingSquare(BLACK);
        uint8_t cr   = board.castlingRights();

        // Si el rey está en g1/c1 y no tiene derechos → enrocó
        // Si no tiene derechos de ambos lados también asumimos que ya lo hizo
        bool wHasRights = (cr & WHITE_OO) || (cr & WHITE_OOO);
        bool bHasRights = (cr & BLACK_OO) || (cr & BLACK_OOO);

        ctx.whiteCastled = !wHasRights || (wKing == G1 || wKing == C1);
        ctx.blackCastled = !bHasRights || (bKing == G8 || bKing == C8);

        // Desarrollo de piezas menores (no en casillas iniciales)
        // Blancas: caballos en b1/g1, alfiles en c1/f1 = no desarrollados
        Bitboard wKnightsHome = bb(B1) | bb(G1);
        Bitboard wBishopsHome = bb(C1) | bb(F1);
        Bitboard bKnightsHome = bb(B8) | bb(G8);
        Bitboard bBishopsHome = bb(C8) | bb(F8);

        int wMinorUndeveloped = popcount(board.bitboard(WHITE, KNIGHT) & wKnightsHome)
                              + popcount(board.bitboard(WHITE, BISHOP) & wBishopsHome);
        int bMinorUndeveloped = popcount(board.bitboard(BLACK, KNIGHT) & bKnightsHome)
                              + popcount(board.bitboard(BLACK, BISHOP) & bBishopsHome);

        ctx.minorDevWhite = 4 - wMinorUndeveloped; // 0-4 piezas desarrolladas
        ctx.minorDevBlack = 4 - bMinorUndeveloped;
        ctx.minorDevComplete[WHITE] = (wMinorUndeveloped == 0);
        ctx.minorDevComplete[BLACK] = (bMinorUndeveloped == 0);

        // ── Fase SOM ──
        if (ctx.materialPhase <= 8) {
            ctx.phase = GamePhase::ENDGAME;
        } else {
            // Es APERTURA si el rey NO enrocó, MEDIO JUEGO si lo hizo
            Color stm = board.sideToMove();
            bool myCastled = (stm == WHITE) ? ctx.whiteCastled : ctx.blackCastled;
            ctx.phase = myCastled ? GamePhase::MIDDLEGAME : GamePhase::OPENING;
        }

        return ctx;
    }

    bool isCastled(Color c) const {
        return c == WHITE ? whiteCastled : blackCastled;
    }

    int  devCount(Color c) const {
        return c == WHITE ? minorDevWhite : minorDevBlack;
    }
};

} // namespace SOME
