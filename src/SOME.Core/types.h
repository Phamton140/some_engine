#pragma once
// ============================================================
//  SOME.Core/types.h
//  Tipos fundamentales del motor SOME
//  Sistema Ordo Magnus Engine - Fase 1
// ============================================================

#include <cstdint>
#include <string>
#include <array>
#include <cassert>

namespace SOME {

// ──────────────────────────────────────────────
// Tipo base para Bitboard
// ──────────────────────────────────────────────
using Bitboard = uint64_t;
using Score    = int32_t;
using Depth    = int32_t;
using Ply      = int32_t;

// ──────────────────────────────────────────────
// Casillas (0 = a1 ... 63 = h8)
// ──────────────────────────────────────────────
enum Square : int {
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    SQ_NONE = 64
};

enum File : int { FILE_A, FILE_B, FILE_C, FILE_D, FILE_E, FILE_F, FILE_G, FILE_H };
enum Rank : int { RANK_1, RANK_2, RANK_3, RANK_4, RANK_5, RANK_6, RANK_7, RANK_8 };

constexpr Square makeSquare(File f, Rank r) { return Square(r * 8 + f); }
constexpr File   fileOf(Square s)           { return File(s & 7); }
constexpr Rank   rankOf(Square s)           { return Rank(s >> 3); }
constexpr Square flipRank(Square s)         { return Square(s ^ 56); }

// ──────────────────────────────────────────────
// Colores
// ──────────────────────────────────────────────
enum Color : int { WHITE = 0, BLACK = 1, COLOR_NONE = 2 };
constexpr Color operator~(Color c) { return Color(c ^ 1); }

// ──────────────────────────────────────────────
// Piezas
// ──────────────────────────────────────────────
enum PieceType : int {
    NO_PIECE_TYPE = 0,
    PAWN = 1, KNIGHT = 2, BISHOP = 3, ROOK = 4, QUEEN = 5, KING = 6
};

// Pieza con color: 0-5 Blancas, 6-11 Negras, 12 = vacío
enum Piece : int {
    W_PAWN=1, W_KNIGHT=2, W_BISHOP=3, W_ROOK=4, W_QUEEN=5, W_KING=6,
    B_PAWN=7, B_KNIGHT=8, B_BISHOP=9, B_ROOK=10, B_QUEEN=11, B_KING=12,
    NO_PIECE=0
};

constexpr PieceType typeOf(Piece p)  { return PieceType((p - 1) % 6 + 1); }
constexpr Color     colorOf(Piece p) { return p <= 6 ? WHITE : BLACK; }
constexpr Piece     makePiece(Color c, PieceType pt) {
    return Piece(c == WHITE ? pt : pt + 6);
}

// ──────────────────────────────────────────────
// Derechos de Enroque
// ──────────────────────────────────────────────
enum CastlingRights : uint8_t {
    NO_CASTLING   = 0,
    WHITE_OO      = 1,   // g1
    WHITE_OOO     = 2,   // c1
    BLACK_OO      = 4,   // g8
    BLACK_OOO     = 8,   // c8
    ANY_CASTLING  = 15
};

// ──────────────────────────────────────────────
// Flags de Movimiento
// ──────────────────────────────────────────────
enum MoveFlag : uint32_t {
    QUIET           = 0,
    DOUBLE_PUSH     = 1,
    KING_CASTLE     = 2,
    QUEEN_CASTLE    = 3,
    CAPTURE         = 4,
    EN_PASSANT      = 5,
    PROMO_KNIGHT    = 8,
    PROMO_BISHOP    = 9,
    PROMO_ROOK      = 10,
    PROMO_QUEEN     = 11,
    PROMO_KNIGHT_CAP= 12,
    PROMO_BISHOP_CAP= 13,
    PROMO_ROOK_CAP  = 14,
    PROMO_QUEEN_CAP = 15,
};

// ──────────────────────────────────────────────
// Movimiento empaquetado en 32 bits
//  bits  0- 5 : from square
//  bits  6-11 : to square
//  bits 12-15 : move flags
//  bits 16-31 : reserved (score para ordering)
// ──────────────────────────────────────────────
struct Move {
    uint32_t data{0};
    int32_t  m_score{0};

    constexpr Move() = default;
    constexpr Move(Square from, Square to, MoveFlag flags = QUIET)
        : data(uint32_t(from) | (uint32_t(to) << 6) | (uint32_t(flags) << 12)), m_score(0) {}

    constexpr Square   from()  const { return Square(data & 0x3F); }
    constexpr Square   to()    const { return Square((data >> 6) & 0x3F); }
    constexpr MoveFlag flags() const { return MoveFlag((data >> 12) & 0xF); }
    constexpr bool     isNull() const { return data == 0; }

    constexpr bool isCapture()   const { return (flags() & 4) != 0; }
    constexpr bool isPromotion() const { return (flags() & 8) != 0; }
    constexpr bool isCastle()    const { return flags() == KING_CASTLE || flags() == QUEEN_CASTLE; }
    constexpr bool isEnPassant() const { return flags() == EN_PASSANT; }

    constexpr PieceType promoType() const {
        if (!isPromotion()) return NO_PIECE_TYPE;
        return PieceType((flags() & 3) + 2); // 0=N,1=B,2=R,3=Q → +2 → 2=N,3=B,4=R,5=Q
    }

    bool operator==(const Move& o) const { return (data & 0xFFFF) == (o.data & 0xFFFF); }
    bool operator!=(const Move& o) const { return !(*this == o); }

    void  setScore(int s) { m_score = s; }
    int   score()   const { return m_score; }
};

constexpr Move NULL_MOVE{};

// ──────────────────────────────────────────────
// Constantes de Score
// ──────────────────────────────────────────────
constexpr Score INF        =  32000;
constexpr Score MATE_SCORE =  31000;
constexpr Score DRAW_SCORE =      0;

constexpr bool  isMateScore(Score s) { return std::abs(s) >= MATE_SCORE - 500; }
constexpr Score mateIn(int ply)      { return MATE_SCORE - ply; }

// ──────────────────────────────────────────────
// Nombres para debug/logging
// ──────────────────────────────────────────────
constexpr const char* SQUARE_NAMES[65] = {
    "a1","b1","c1","d1","e1","f1","g1","h1",
    "a2","b2","c2","d2","e2","f2","g2","h2",
    "a3","b3","c3","d3","e3","f3","g3","h3",
    "a4","b4","c4","d4","e4","f4","g4","h4",
    "a5","b5","c5","d5","e5","f5","g5","h5",
    "a6","b6","c6","d6","e6","f6","g6","h6",
    "a7","b7","c7","d7","e7","f7","g7","h7",
    "a8","b8","c8","d8","e8","f8","g8","h8",
    "none"
};

constexpr const char* PIECE_CHARS = " PNBRQKpnbrqk";

inline std::string moveToUCI(Move m) {
    if (m.isNull()) return "0000";
    std::string s;
    s += SQUARE_NAMES[m.from()];
    s += SQUARE_NAMES[m.to()];
    if (m.isPromotion()) {
        constexpr char promos[] = "nbrq";
        s += promos[m.flags() & 3];
    }
    return s;
}

} // namespace SOME
