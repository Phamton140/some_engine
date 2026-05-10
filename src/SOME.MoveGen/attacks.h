#pragma once
// ============================================================
//  SOME.MoveGen/attacks.h
//  Tablas de ataque pre-computadas + PEXT Bitboards (BMI2)
// ============================================================

#include "../SOME.Core/types.h"
#include "../SOME.Core/bitboard.h"
#include <immintrin.h>  // _pext_u64 (BMI2)

namespace SOME {

// Forward declaration
class Board;

namespace Attacks {

// ──────────────────────────────────────────────
// Tablas de ataque para piezas no deslizantes
// ──────────────────────────────────────────────
extern Bitboard PAWN_ATTACKS[2][64];   // [color][sq]
extern Bitboard KNIGHT_ATTACKS[64];
extern Bitboard KING_ATTACKS[64];

// ──────────────────────────────────────────────
// Magic Bitboards para piezas deslizantes
// ──────────────────────────────────────────────
// ──────────────────────────────────────────────
// PEXT Bitboards para piezas deslizantes (BMI2)
// Libre de colisiones: usa _pext_u64 para indexar
// ──────────────────────────────────────────────
struct MagicEntry {
    Bitboard  mask;      // Máscara de ocupación relevante
    uint64_t  magic;     // Reservado (no usado con PEXT)
    int       shift;     // Reservado (no usado con PEXT)
    Bitboard* attacks;   // Puntero a tabla de ataques
};

extern MagicEntry BISHOP_MAGIC[64];
extern MagicEntry ROOK_MAGIC[64];

// Storage para las tablas de ataque
// PEXT produce índices perfectos: 2^popcount(mask) entradas por casilla
// Bishop: max 9 bits → 512 por casilla; Rook: max 12 bits → 4096
extern Bitboard BISHOP_ATTACK_TABLE[64 * 512];
extern Bitboard ROOK_ATTACK_TABLE  [64 * 4096];


// ──────────────────────────────────────────────
// Inicialización (llamar al inicio del programa)
// ──────────────────────────────────────────────
void init();

// ──────────────────────────────────────────────
// Consultas de ataque (inline para velocidad)
// ──────────────────────────────────────────────
inline Bitboard pawnAttacks(Color c, Square s) {
    return PAWN_ATTACKS[c][s];
}

inline Bitboard knightAttacks(Square s) {
    return KNIGHT_ATTACKS[s];
}

inline Bitboard kingAttacks(Square s) {
    return KING_ATTACKS[s];
}

inline Bitboard bishopAttacks(Square s, Bitboard occ) {
    const MagicEntry& m = BISHOP_MAGIC[s];
    return m.attacks[_pext_u64(occ, m.mask)];
}

inline Bitboard rookAttacks(Square s, Bitboard occ) {
    const MagicEntry& m = ROOK_MAGIC[s];
    return m.attacks[_pext_u64(occ, m.mask)];
}


inline Bitboard queenAttacks(Square s, Bitboard occ) {
    return bishopAttacks(s, occ) | rookAttacks(s, occ);
}

// ──────────────────────────────────────────────
// Ataques de todas las piezas de un color
// ──────────────────────────────────────────────
Bitboard allAttacks(const Board& board, Color c);

// ──────────────────────────────────────────────
// ¿Está la casilla atacada por el color c?
// ──────────────────────────────────────────────
bool isAttackedBy(const Board& board, Square s, Color c);

// ──────────────────────────────────────────────
// Rayos para generación de clavadas y descubiertas
// ──────────────────────────────────────────────
Bitboard attackersTo(const Board& board, Square s, Bitboard occ);

} // namespace Attacks
} // namespace SOME
