#pragma once
// ============================================================
//  SOME.Core/bitboard.h
//  Operaciones sobre Bitboards de 64 bits
// ============================================================

#include "types.h"
#include <bit>

namespace SOME {

// ──────────────────────────────────────────────
// Operaciones básicas con Bitboards
// ──────────────────────────────────────────────

// Crea un BB con el bit de la casilla activado
constexpr Bitboard bb(Square s) { return Bitboard(1) << s; }

// Número de bits activos (popcount)
inline int popcount(Bitboard b) { return std::popcount(b); }

// Índice del bit menos significativo activo (LSB)
inline Square lsb(Bitboard b) {
    assert(b != 0);
    return Square(std::countr_zero(b));
}

// Índice del bit más significativo activo (MSB)
inline Square msb(Bitboard b) {
    assert(b != 0);
    return Square(63 - std::countl_zero(b));
}

// Elimina el LSB y lo retorna
inline Square popLsb(Bitboard& b) {
    Square s = lsb(b);
    b &= b - 1;
    return s;
}

// ──────────────────────────────────────────────
// Masks predefinidas (filas, columnas, etc.)
// ──────────────────────────────────────────────
namespace Masks {

constexpr Bitboard FILE_A = 0x0101010101010101ULL;
constexpr Bitboard FILE_B = 0x0202020202020202ULL;
constexpr Bitboard FILE_G = 0x4040404040404040ULL;
constexpr Bitboard FILE_H = 0x8080808080808080ULL;
constexpr Bitboard RANK_1 = 0x00000000000000FFULL;
constexpr Bitboard RANK_2 = 0x000000000000FF00ULL;
constexpr Bitboard RANK_3 = 0x0000000000FF0000ULL;
constexpr Bitboard RANK_6 = 0x0000FF0000000000ULL;
constexpr Bitboard RANK_7 = 0x00FF000000000000ULL;
constexpr Bitboard RANK_8 = 0xFF00000000000000ULL;

// Casillas centrales extendidas (d4,d5,e4,e5 + alrededores)
constexpr Bitboard CENTER_SQ    = 0x0000001818000000ULL; // d4,d5,e4,e5
constexpr Bitboard CENTER_EXT   = 0x00003C3C3C3C0000ULL; // 4x4 centro

constexpr Bitboard DARK_SQUARES  = 0xAA55AA55AA55AA55ULL;
constexpr Bitboard LIGHT_SQUARES = 0x55AA55AA55AA55AAULL;

// Inicializadas en attacks.cpp
extern Bitboard FILES[8];
extern Bitboard RANKS[8];
extern Bitboard SQUARE_BB[64];
extern Bitboard BETWEEN[64][64];  // Casillas entre dos casillas (alineadas)
extern Bitboard LINE[64][64];     // Línea completa entre dos casillas
extern Bitboard ADJACENT_FILES[8];
extern Bitboard PASSED_PAWN_MASK[2][64];
extern Bitboard ISOLATED_PAWN_MASK[8];

} // namespace Masks

// ──────────────────────────────────────────────
// Desplazamientos sobre el tablero (no cruzan bordes)
// ──────────────────────────────────────────────
constexpr Bitboard shiftN (Bitboard b) { return b << 8; }
constexpr Bitboard shiftS (Bitboard b) { return b >> 8; }
constexpr Bitboard shiftE (Bitboard b) { return (b & ~Masks::FILE_H) << 1; }
constexpr Bitboard shiftW (Bitboard b) { return (b & ~Masks::FILE_A) >> 1; }
constexpr Bitboard shiftNE(Bitboard b) { return (b & ~Masks::FILE_H) << 9; }
constexpr Bitboard shiftNW(Bitboard b) { return (b & ~Masks::FILE_A) << 7; }
constexpr Bitboard shiftSE(Bitboard b) { return (b & ~Masks::FILE_H) >> 7; }
constexpr Bitboard shiftSW(Bitboard b) { return (b & ~Masks::FILE_A) >> 9; }

// ──────────────────────────────────────────────
// Iterador de bits para range-based for
// ──────────────────────────────────────────────
struct BitboardIterator {
    Bitboard bb;
    Square operator*() const { return lsb(bb); }
    BitboardIterator& operator++() { bb &= bb - 1; return *this; }
    bool operator!=(const BitboardIterator&) const { return bb != 0; }
};

struct BitboardRange {
    Bitboard bb;
    BitboardIterator begin() const { return {bb}; }
    BitboardIterator end()   const { return {0}; }
};

inline BitboardRange iterate(Bitboard b) { return {b}; }

// ──────────────────────────────────────────────
// Debug: imprime un Bitboard en el tablero
// ──────────────────────────────────────────────
void printBitboard(Bitboard b);

} // namespace SOME
