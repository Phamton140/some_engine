// ============================================================
//  SOME.MoveGen/attacks.cpp
//  Pre-computación de tablas de ataque y Magic Bitboards
// ============================================================

#include "attacks.h"
#include "../SOME.Core/board.h"
#include <functional>
#include "../SOME.Core/bitboard.h"
#include "../SOME.Core/zobrist.h"

namespace SOME {
namespace Attacks {

// ──────────────────────────────────────────────
// Tablas de ataque
// ──────────────────────────────────────────────
Bitboard PAWN_ATTACKS[2][64]{};
Bitboard KNIGHT_ATTACKS[64]{};
Bitboard KING_ATTACKS[64]{};

MagicEntry BISHOP_MAGIC[64]{};
MagicEntry ROOK_MAGIC[64]{};
Bitboard BISHOP_ATTACK_TABLE[64 * 512]{};
Bitboard ROOK_ATTACK_TABLE[64 * 4096]{};

// ──────────────────────────────────────────────
// Números Mágicos pre-calculados (estándar)
// ──────────────────────────────────────────────
static const uint64_t ROOK_MAGICS[64] = {
    0x8a80104000800020ULL, 0x140002000100040ULL, 0x2801880a0017001ULL,  0x100081001000420ULL,
    0x200020010080420ULL,  0x3001c0002010008ULL, 0x8480008002000100ULL, 0x2080088004402900ULL,
    0x800098204000ULL,     0x2024401000200040ULL,0x100802000801000ULL,  0x120800800801000ULL,
    0x208808088000400ULL,  0x2802200800400ULL,   0x2200800100020080ULL, 0x801000060821100ULL,
    0x80044006422000ULL,   0x100808020004000ULL, 0x12108a0010204200ULL, 0x140848010000802ULL,
    0x481828014002800ULL,  0x8094004002004100ULL,0x4010040010010802ULL, 0x20008806104ULL,
    0x100400080208000ULL,  0x2040002120081000ULL,0x21200680100081ULL,   0x20100080080080ULL,
    0x2000a00200410ULL,    0x20080800400ULL,     0x80088400100102ULL,   0x80004600042881ULL,
    0x4040008040800020ULL, 0x440003000200801ULL, 0x4200011004500ULL,    0x188020010100100ULL,
    0x14800401802800ULL,   0x2080040080800200ULL,0x124080204001001ULL,  0x200046502000484ULL,
    0x480400080088020ULL,  0x1000422010034000ULL,0x30200100110040ULL,   0x100021010009ULL,
    0x2002080100110004ULL, 0x202008004008002ULL, 0x20020004010100ULL,   0x2048440040820001ULL,
    0x101002200408200ULL,  0x40802000401080ULL,  0x4008142004410100ULL, 0x2060820c0120200ULL,
    0x1001004080100ULL,    0x20c020080040080ULL, 0x2935610830022400ULL, 0x44440041009200ULL,
    0x280001040802101ULL,  0x2100190040002085ULL,0x80c0084100102001ULL, 0x4024081001000421ULL,
    0x20030a0244872ULL,    0x12001008414402ULL,  0x2006104900a0804ULL,  0x1004081002402ULL
};

static const uint64_t BISHOP_MAGICS[64] = {
    0x40040844404084ULL,   0x2004208a004208ULL,  0x10190041080202ULL,   0x108060845042010ULL,
    0x581104180800210ULL,  0x2112080446200010ULL,0x1080820820060210ULL, 0x3c0808410220200ULL,
    0x4050404440404ULL,    0x21001420088ULL,      0x24d0080801082102ULL, 0x1020a0a020400ULL,
    0x40308200402ULL,      0x4011002100800ULL,    0x401484104104005ULL,  0x801010402020200ULL,
    0x400210c3880100ULL,   0x404022024108200ULL,  0x810018200204102ULL,  0x4002801a02003ULL,
    0x85040820080400ULL,   0x810102c808880400ULL, 0xe900410884800ULL,    0x8002020480840102ULL,
    0x220200865090201ULL,  0x2010100a02021202ULL, 0x152048408022401ULL,  0x20080002170201ULL,
    0x264038060100ULL,     0x2008001000808026ULL, 0x1250200040202ULL,    0x9004141002004000ULL,
    0x3002008806000040ULL, 0x2010080083044ULL,    0x4011111100408200ULL, 0x8000808081800ULL,
    0x460806204810ULL,     0x1a40a0400420040ULL,  0x4000810850400082ULL, 0x40600010801024ULL,
    0x1802004808200100ULL, 0x1000211020040202ULL, 0x1400008810080402ULL, 0x40040200800804ULL,
    0x20200308220200ULL,   0x400208882020100ULL,  0x4011008010804040ULL, 0x2440102120014080ULL,
    0x91009014603800ULL,   0x4060804800400ULL,    0x40100041208200ULL,   0x20104010004002ULL,
    0x200410012002ULL,     0x402004002003ULL,      0x20002003004808ULL,   0x1200082020202ULL,
    0x410002011080800ULL,  0x80910808020c00ULL,   0x8020088008240400ULL, 0x448040008041100ULL,
    0x100820804048044ULL,  0x308410040040842ULL,  0x8048400008021808ULL, 0x2048060805012421ULL
};

// ──────────────────────────────────────────────
// Generadores de máscara de ocupación relevante
// ──────────────────────────────────────────────
static Bitboard rookMask(Square s) {
    Bitboard mask = 0;
    int r = rankOf(s), f = fileOf(s);
    for (int i = r + 1; i < 7; ++i) mask |= bb(makeSquare(File(f), Rank(i)));
    for (int i = r - 1; i > 0; --i) mask |= bb(makeSquare(File(f), Rank(i)));
    for (int i = f + 1; i < 7; ++i) mask |= bb(makeSquare(File(i), Rank(r)));
    for (int i = f - 1; i > 0; --i) mask |= bb(makeSquare(File(i), Rank(r)));
    return mask;
}

static Bitboard bishopMask(Square s) {
    Bitboard mask = 0;
    int r = rankOf(s), f = fileOf(s);
    for (int i = r+1, j = f+1; i < 7 && j < 7; ++i,++j) mask |= bb(makeSquare(File(j), Rank(i)));
    for (int i = r+1, j = f-1; i < 7 && j > 0; ++i,--j) mask |= bb(makeSquare(File(j), Rank(i)));
    for (int i = r-1, j = f+1; i > 0 && j < 7; --i,++j) mask |= bb(makeSquare(File(j), Rank(i)));
    for (int i = r-1, j = f-1; i > 0 && j > 0; --i,--j) mask |= bb(makeSquare(File(j), Rank(i)));
    return mask;
}

// ──────────────────────────────────────────────
// Generadores de ataques para un bloqueador dado
// ──────────────────────────────────────────────
static Bitboard rookAttacksForOcc(Square s, Bitboard occ) {
    Bitboard atk = 0;
    int r = rankOf(s), f = fileOf(s);
    for (int i = r+1; i < 8; ++i) { Square t = makeSquare(File(f),Rank(i)); atk|=bb(t); if(occ&bb(t)) break; }
    for (int i = r-1; i >= 0; --i){ Square t = makeSquare(File(f),Rank(i)); atk|=bb(t); if(occ&bb(t)) break; }
    for (int i = f+1; i < 8; ++i) { Square t = makeSquare(File(i),Rank(r)); atk|=bb(t); if(occ&bb(t)) break; }
    for (int i = f-1; i >= 0; --i){ Square t = makeSquare(File(i),Rank(r)); atk|=bb(t); if(occ&bb(t)) break; }
    return atk;
}

static Bitboard bishopAttacksForOcc(Square s, Bitboard occ) {
    Bitboard atk = 0;
    int r = rankOf(s), f = fileOf(s);
    for (int i=r+1,j=f+1; i<8&&j<8; ++i,++j) { Square t=makeSquare(File(j),Rank(i)); atk|=bb(t); if(occ&bb(t)) break; }
    for (int i=r+1,j=f-1; i<8&&j>=0;++i,--j) { Square t=makeSquare(File(j),Rank(i)); atk|=bb(t); if(occ&bb(t)) break; }
    for (int i=r-1,j=f+1; i>=0&&j<8;--i,++j) { Square t=makeSquare(File(j),Rank(i)); atk|=bb(t); if(occ&bb(t)) break; }
    for (int i=r-1,j=f-1; i>=0&&j>=0;--i,--j){ Square t=makeSquare(File(j),Rank(i)); atk|=bb(t); if(occ&bb(t)) break; }
    return atk;
}

// Enumera todos los subconjuntos de una máscara (Carry-Rippler)
static void forEachSubset(Bitboard mask, const std::function<void(Bitboard)>& fn) {
    Bitboard sub = 0;
    do { fn(sub); sub = (sub - mask) & mask; } while (sub);
}

// ──────────────────────────────────────────────
// Inicialización
// ──────────────────────────────────────────────
void init() {
    using namespace Masks;

    // Inicializar Zobrist
    Zobrist::init();

    // Inicializar masks de filas/columnas
    for (int i = 0; i < 8; ++i) {
        FILES[i]  = Masks::FILE_A << i;
        RANKS[i]  = Masks::RANK_1 << (i * 8);
    }
    for (int s = 0; s < 64; ++s) SQUARE_BB[s] = bb(Square(s));

    // Columnas adyacentes para peones aislados/pasados
    for (int f = 0; f < 8; ++f) {
        ADJACENT_FILES[f] = 0;
        if (f > 0) ADJACENT_FILES[f] |= FILES[f-1];
        if (f < 7) ADJACENT_FILES[f] |= FILES[f+1];
        ISOLATED_PAWN_MASK[f] = ADJACENT_FILES[f];
    }

    // Pawn attacks
    for (int s = 0; s < 64; ++s) {
        Bitboard sqBB = bb(Square(s));
        PAWN_ATTACKS[WHITE][s] = shiftNE(sqBB) | shiftNW(sqBB);
        PAWN_ATTACKS[BLACK][s] = shiftSE(sqBB) | shiftSW(sqBB);
    }

    // Knight attacks
    for (int s = 0; s < 64; ++s) {
        Bitboard b = bb(Square(s));
        Bitboard l1 = (b >> 1) & ~Masks::FILE_H;
        Bitboard l2 = (b >> 2) & ~(Masks::FILE_G | Masks::FILE_H);
        Bitboard r1 = (b << 1) & ~Masks::FILE_A;
        Bitboard r2 = (b << 2) & ~(Masks::FILE_A | Masks::FILE_B);
        KNIGHT_ATTACKS[s] = (l1|r1) << 16 | (l1|r1) >> 16 | (l2|r2) << 8 | (l2|r2) >> 8;
    }

    // King attacks
    for (int s = 0; s < 64; ++s) {
        Bitboard b = bb(Square(s));
        Bitboard ring = shiftE(b) | shiftW(b) | b;
        ring |= shiftN(ring) | shiftS(ring);
        KING_ATTACKS[s] = ring & ~b;
    }

    // Passed pawn masks
    for (int s = 0; s < 64; ++s) {
        int f = fileOf(Square(s)), r = rankOf(Square(s));
        Bitboard fileMask = FILES[f] | ADJACENT_FILES[f];
        // Blancas: casillas delante del peón
        Bitboard ahead = 0;
        for (int rr = r+1; rr < 8; ++rr) ahead |= RANKS[rr];
        PASSED_PAWN_MASK[WHITE][s] = fileMask & ahead;
        // Negras: casillas detrás del peón (desde perspectiva negra = delante)
        Bitboard behind = 0;
        for (int rr = r-1; rr >= 0; --rr) behind |= RANKS[rr];
        PASSED_PAWN_MASK[BLACK][s] = fileMask & behind;
    }

    // Between / Line arrays
    for (int s1 = 0; s1 < 64; ++s1) {
        for (int s2 = 0; s2 < 64; ++s2) {
            Bitboard attacks = rookAttacksForOcc(Square(s1), bb(Square(s2)));
            if (attacks & bb(Square(s2))) {
                BETWEEN[s1][s2] = attacks & rookAttacksForOcc(Square(s2), bb(Square(s1)));
                LINE[s1][s2]    = (attacks | rookAttacksForOcc(Square(s2), 0)) & ~(bb(Square(s1)) | bb(Square(s2)));
            }
            attacks = bishopAttacksForOcc(Square(s1), bb(Square(s2)));
            if (attacks & bb(Square(s2))) {
                BETWEEN[s1][s2] = attacks & bishopAttacksForOcc(Square(s2), bb(Square(s1)));
                LINE[s1][s2]    = (attacks | bishopAttacksForOcc(Square(s2), 0)) & ~(bb(Square(s1)) | bb(Square(s2)));
            }
        }
    }

    // Magic Bitboards - Rook (indexed via PEXT)
    Bitboard* rookPtr = ROOK_ATTACK_TABLE;
    for (int s = 0; s < 64; ++s) {
        MagicEntry& entry = ROOK_MAGIC[s];
        entry.magic   = ROOK_MAGICS[s]; // kept for compatibility
        entry.mask    = rookMask(Square(s));
        entry.shift   = 64 - popcount(entry.mask);
        entry.attacks = rookPtr;

        forEachSubset(entry.mask, [&entry, s](Bitboard occ) {
            int idx = (int)_pext_u64(occ, entry.mask);
            entry.attacks[idx] = rookAttacksForOcc(Square(s), occ);
        });

        rookPtr += (1 << popcount(entry.mask));
    }


    // PEXT Bitboards - Bishop (indexed via PEXT, collision-free)
    Bitboard* bishopPtr = BISHOP_ATTACK_TABLE;
    for (int s = 0; s < 64; ++s) {
        MagicEntry& entry = BISHOP_MAGIC[s];
        entry.magic   = BISHOP_MAGICS[s]; // kept for compatibility
        entry.mask    = bishopMask(Square(s));
        entry.shift   = 64 - popcount(entry.mask);
        entry.attacks = bishopPtr;

        forEachSubset(entry.mask, [&entry, s](Bitboard occ) {
            int idx = (int)_pext_u64(occ, entry.mask);
            entry.attacks[idx] = bishopAttacksForOcc(Square(s), occ);
        });

        bishopPtr += (1 << popcount(entry.mask));
    }

}

// ──────────────────────────────────────────────
// ¿Está la casilla s atacada por el color c?
// ──────────────────────────────────────────────
bool isAttackedBy(const Board& board, Square s, Color c) {
    Bitboard occ = board.allPieces();

    if (PAWN_ATTACKS[~c][s]  & board.bitboard(c, PAWN))   return true;
    if (KNIGHT_ATTACKS[s]    & board.bitboard(c, KNIGHT)) return true;
    if (KING_ATTACKS[s]      & board.bitboard(c, KING))   return true;
    if (bishopAttacks(s, occ)& (board.bitboard(c, BISHOP) | board.bitboard(c, QUEEN))) return true;
    if (rookAttacks(s, occ)  & (board.bitboard(c, ROOK)   | board.bitboard(c, QUEEN))) return true;

    return false;
}

// ──────────────────────────────────────────────
// Todos los atacantes de una casilla
// ──────────────────────────────────────────────
Bitboard attackersTo(const Board& board, Square s, Bitboard occ) {
    return (PAWN_ATTACKS[BLACK][s] & board.bitboard(WHITE, PAWN))
         | (PAWN_ATTACKS[WHITE][s] & board.bitboard(BLACK, PAWN))
         | (KNIGHT_ATTACKS[s]      & (board.bitboard(WHITE, KNIGHT) | board.bitboard(BLACK, KNIGHT)))
         | (KING_ATTACKS[s]        & (board.bitboard(WHITE, KING)   | board.bitboard(BLACK, KING)))
         | (bishopAttacks(s, occ)  & (board.bitboard(WHITE, BISHOP) | board.bitboard(BLACK, BISHOP) |
                                      board.bitboard(WHITE, QUEEN)  | board.bitboard(BLACK, QUEEN)))
         | (rookAttacks(s, occ)    & (board.bitboard(WHITE, ROOK)   | board.bitboard(BLACK, ROOK) |
                                      board.bitboard(WHITE, QUEEN)  | board.bitboard(BLACK, QUEEN)));
}

// ──────────────────────────────────────────────
// Todos los ataques de un color
// ──────────────────────────────────────────────
Bitboard allAttacks(const Board& board, Color c) {
    Bitboard atk = 0;
    Bitboard occ = board.allPieces();

    // Peones
    Bitboard pawns = board.bitboard(c, PAWN);
    while (pawns) {
        Square s = popLsb(pawns);
        atk |= PAWN_ATTACKS[c][s];
    }
    // Caballos
    Bitboard knights = board.bitboard(c, KNIGHT);
    while (knights) atk |= KNIGHT_ATTACKS[popLsb(knights)];
    // Alfiles
    Bitboard bishops = board.bitboard(c, BISHOP);
    while (bishops) atk |= bishopAttacks(popLsb(bishops), occ);
    // Torres
    Bitboard rooks = board.bitboard(c, ROOK);
    while (rooks) atk |= rookAttacks(popLsb(rooks), occ);
    // Reinas
    Bitboard queens = board.bitboard(c, QUEEN);
    while (queens) { Square s = popLsb(queens); atk |= bishopAttacks(s,occ) | rookAttacks(s,occ); }
    // Rey
    atk |= KING_ATTACKS[board.kingSquare(c)];

    return atk;
}

} // namespace Attacks
} // namespace SOME
