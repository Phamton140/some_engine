// ============================================================
//  SOME.MoveGen/movegen.cpp
//  Generación completa de movimientos legales
// ============================================================

#include "movegen.h"
#include "attacks.h"
#include "../SOME.Core/board.h"
#include "../SOME.Core/bitboard.h"

namespace SOME {
namespace MoveGen {

// ──────────────────────────────────────────────
// Helpers para añadir promociones
// ──────────────────────────────────────────────
static void addPromotions(MoveList& list, Square from, Square to, bool isCapture) {
    MoveFlag base = isCapture ? PROMO_QUEEN_CAP : PROMO_QUEEN;
    list.add(Move(from, to, base));
    list.add(Move(from, to, isCapture ? PROMO_ROOK_CAP   : PROMO_ROOK));
    list.add(Move(from, to, isCapture ? PROMO_BISHOP_CAP : PROMO_BISHOP));
    list.add(Move(from, to, isCapture ? PROMO_KNIGHT_CAP : PROMO_KNIGHT));
}

// ──────────────────────────────────────────────
// Generación pseudo-legal (no filtra jaques propios)
// ──────────────────────────────────────────────
void generatePseudoLegalMoves(const Board& board, MoveList& list) {
    Color us   = board.sideToMove();
    Color them = ~us;
    Bitboard occ   = board.allPieces();
    Bitboard ours  = board.allPieces(us);
    Bitboard theirs = board.allPieces(them);

    // ── Peones ──
    {
        Bitboard pawns = board.bitboard(us, PAWN);
        Bitboard rank7 = (us == WHITE) ? Masks::RANK_7 : Masks::RANK_2;
        Bitboard rank3 = (us == WHITE) ? Masks::RANK_3 : Masks::RANK_6;

        // Empuje simple
        Bitboard push1 = (us == WHITE ? shiftN(pawns) : shiftS(pawns)) & ~occ;
        // Empuje doble
        Bitboard push2 = (us == WHITE ? shiftN(push1 & rank3) : shiftS(push1 & rank3)) & ~occ;

        // Singles sin promoción
        Bitboard noPromo = push1 & ~(us == WHITE ? Masks::RANK_8 : Masks::RANK_1);
        for (Bitboard b = noPromo; b; ) {
            Square to = popLsb(b);
            Square from = Square(to + (us == WHITE ? -8 : 8));
            list.add(Move(from, to, QUIET));
        }
        // Singles con promoción
        Bitboard withPromo = push1 & (us == WHITE ? Masks::RANK_8 : Masks::RANK_1);
        for (Bitboard b = withPromo; b; ) {
            Square to = popLsb(b);
            Square from = Square(to + (us == WHITE ? -8 : 8));
            addPromotions(list, from, to, false);
        }
        // Doble empuje
        for (Bitboard b = push2; b; ) {
            Square to = popLsb(b);
            Square from = Square(to + (us == WHITE ? -16 : 16));
            list.add(Move(from, to, DOUBLE_PUSH));
        }
        // Capturas de peón
        for (Bitboard p = pawns; p; ) {
            Square from = popLsb(p);
            Bitboard caps = Attacks::PAWN_ATTACKS[us][from] & theirs;
            for (Bitboard c = caps; c; ) {
                Square to = popLsb(c);
                bool isPromo = (us == WHITE) ? (rankOf(to) == RANK_8) : (rankOf(to) == RANK_1);
                if (isPromo) addPromotions(list, from, to, true);
                else         list.add(Move(from, to, CAPTURE));
            }
        }
        // En passant
        if (board.enPassantSq() != SQ_NONE) {
            Square ep = board.enPassantSq();
            Bitboard epAttackers = Attacks::PAWN_ATTACKS[them][ep] & pawns;
            for (Bitboard b = epAttackers; b; ) {
                Square from = popLsb(b);
                list.add(Move(from, ep, EN_PASSANT));
            }
        }
    }

    // ── Caballos ──
    for (Bitboard b = board.bitboard(us, KNIGHT); b; ) {
        Square from = popLsb(b);
        assert(from >= 0 && from < 64);
        Bitboard targets = Attacks::KNIGHT_ATTACKS[from] & ~ours;
        for (Bitboard t = targets; t; ) {
            Square to = popLsb(t);
            list.add(Move(from, to, (theirs & bb(to)) ? CAPTURE : QUIET));
        }
    }

    // ── Alfiles ──
    for (Bitboard b = board.bitboard(us, BISHOP); b; ) {
        Square from = popLsb(b);
        assert(from >= 0 && from < 64);
        Bitboard targets = Attacks::bishopAttacks(from, occ) & ~ours;
        for (Bitboard t = targets; t; ) {
            Square to = popLsb(t);
            list.add(Move(from, to, (theirs & bb(to)) ? CAPTURE : QUIET));
        }
    }

    // ── Torres ──
    for (Bitboard b = board.bitboard(us, ROOK); b; ) {
        Square from = popLsb(b);
        assert(from >= 0 && from < 64);
        Bitboard targets = Attacks::rookAttacks(from, occ) & ~ours;
        for (Bitboard t = targets; t; ) {
            Square to = popLsb(t);
            list.add(Move(from, to, (theirs & bb(to)) ? CAPTURE : QUIET));
        }
    }

    // ── Reinas ──
    for (Bitboard b = board.bitboard(us, QUEEN); b; ) {
        Square from = popLsb(b);
        Bitboard targets = Attacks::queenAttacks(from, occ) & ~ours;
        for (Bitboard t = targets; t; ) {
            Square to = popLsb(t);
            list.add(Move(from, to, (theirs & bb(to)) ? CAPTURE : QUIET));
        }
    }

    // ── Rey ──
    {
        Square from = board.kingSquare(us);
        Bitboard targets = Attacks::KING_ATTACKS[from] & ~ours;
        for (Bitboard t = targets; t; ) {
            Square to = popLsb(t);
            list.add(Move(from, to, (theirs & bb(to)) ? CAPTURE : QUIET));
        }
    }

    // ── Enroque ──
    {
        uint8_t cr = board.castlingRights();
        // Blancas rey-lado
        if ((cr & WHITE_OO) && us == WHITE) {
            if (!(occ & 0x60ULL) &&                         // f1,g1 vacías
                !Attacks::isAttackedBy(board, E1, BLACK) &&
                !Attacks::isAttackedBy(board, F1, BLACK) &&
                !Attacks::isAttackedBy(board, G1, BLACK))
                list.add(Move(E1, G1, KING_CASTLE));
        }
        // Blancas reina-lado
        if ((cr & WHITE_OOO) && us == WHITE) {
            if (!(occ & 0x0EULL) &&
                !Attacks::isAttackedBy(board, E1, BLACK) &&
                !Attacks::isAttackedBy(board, D1, BLACK) &&
                !Attacks::isAttackedBy(board, C1, BLACK))
                list.add(Move(E1, C1, QUEEN_CASTLE));
        }
        // Negras rey-lado
        if ((cr & BLACK_OO) && us == BLACK) {
            if (!(occ & 0x6000000000000000ULL) &&
                !Attacks::isAttackedBy(board, E8, WHITE) &&
                !Attacks::isAttackedBy(board, F8, WHITE) &&
                !Attacks::isAttackedBy(board, G8, WHITE))
                list.add(Move(E8, G8, KING_CASTLE));
        }
        // Negras reina-lado
        if ((cr & BLACK_OOO) && us == BLACK) {
            if (!(occ & 0x0E00000000000000ULL) &&
                !Attacks::isAttackedBy(board, E8, WHITE) &&
                !Attacks::isAttackedBy(board, D8, WHITE) &&
                !Attacks::isAttackedBy(board, C8, WHITE))
                list.add(Move(E8, C8, QUEEN_CASTLE));
        }
    }
}

// ──────────────────────────────────────────────
// Solo capturas + promociones a dama (Quiescence)
// ──────────────────────────────────────────────
void generatePseudoLegalCaptures(const Board& board, MoveList& list) {
    Color us    = board.sideToMove();
    Color them  = ~us;
    Bitboard occ    = board.allPieces();
    Bitboard theirs = board.allPieces(them);

    // Peones: capturas + promociones con captura
    for (Bitboard p = board.bitboard(us, PAWN); p; ) {
        Square from = popLsb(p);
        Bitboard caps = Attacks::PAWN_ATTACKS[us][from] & theirs;
        for (Bitboard c = caps; c; ) {
            Square to = popLsb(c);
            bool isPromo = (us == WHITE) ? (rankOf(to) == RANK_8) : (rankOf(to) == RANK_1);
            if (isPromo) addPromotions(list, from, to, true);
            else         list.add(Move(from, to, CAPTURE));
        }
        // Promoción silenciosa también es táctica
        Bitboard push1 = (us == WHITE ? shiftN(bb(from)) : shiftS(bb(from))) & ~occ;
        Bitboard promo = push1 & (us == WHITE ? Masks::RANK_8 : Masks::RANK_1);
        for (Bitboard b = promo; b; ) {
            Square to = popLsb(b);
            list.add(Move(from, to, PROMO_QUEEN));
        }
    }
    // En passant
    if (board.enPassantSq() != SQ_NONE) {
        Square ep = board.enPassantSq();
        Bitboard epAttackers = Attacks::PAWN_ATTACKS[them][ep] & board.bitboard(us, PAWN);
        for (Bitboard b = epAttackers; b; )
            list.add(Move(popLsb(b), ep, EN_PASSANT));
    }

    // Caballos, alfiles, torres, reinas, rey → solo capturas
    auto genCaps = [&](Bitboard pieces, auto attackFn) {
        while (pieces) {
            Square from = popLsb(pieces);
            Bitboard caps = attackFn(from, occ) & theirs;
            while (caps) list.add(Move(from, popLsb(caps), CAPTURE));
        }
    };

    genCaps(board.bitboard(us, KNIGHT), [](Square s, Bitboard){ return Attacks::KNIGHT_ATTACKS[s]; });
    genCaps(board.bitboard(us, BISHOP), Attacks::bishopAttacks);
    genCaps(board.bitboard(us, ROOK),   Attacks::rookAttacks);
    genCaps(board.bitboard(us, QUEEN),  Attacks::queenAttacks);

    Bitboard kingCaps = Attacks::KING_ATTACKS[board.kingSquare(us)] & theirs;
    while (kingCaps) list.add(Move(board.kingSquare(us), popLsb(kingCaps), CAPTURE));
}

// ──────────────────────────────────────────────
// Filtrar pseudo-legales por legalidad (no deja el rey en jaque)
// ──────────────────────────────────────────────
MoveList generateLegalMoves(const Board& board) {
    MoveList pseudo, legal;
    generatePseudoLegalMoves(board, pseudo);

    Board copy = board;
    for (int i = 0; i < pseudo.count; ++i) {
        Move m = pseudo.moves[i];
        copy.applyMove(m);
        if (!copy.isAttackedBy(copy.kingSquare(~copy.sideToMove()), copy.sideToMove()))
            legal.add(m);
        copy.undoMove(m);
    }
    return legal;
}

MoveList generateCaptures(const Board& board) {
    MoveList pseudo, legal;
    generatePseudoLegalCaptures(board, pseudo);

    Board copy = board;
    for (int i = 0; i < pseudo.count; ++i) {
        Move m = pseudo.moves[i];
        copy.applyMove(m);
        if (!copy.isAttackedBy(copy.kingSquare(~copy.sideToMove()), copy.sideToMove()))
            legal.add(m);
        copy.undoMove(m);
    }
    return legal;
}

} // namespace MoveGen
} // namespace SOME
