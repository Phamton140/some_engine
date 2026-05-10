// ============================================================
//  SOME.Evaluation/piece_square.cpp
//  Tablas PST clásicas (Tomadas de referencia Stockfish/CPW)
//  Indexadas a1=0..h8=63 desde perspectiva BLANCAS
// ============================================================

#include "piece_square.h"
#include "../SOME.Core/board.h"

namespace SOME {

PieceSquareConcept::PieceSquareConcept() {
    // ── Peón ──
    pawn = {{
         0,  0,  0,  0,  0,  0,  0,  0,
        50, 50, 50, 50, 50, 50, 50, 50,
        10, 10, 20, 30, 30, 20, 10, 10,
         5,  5, 10, 25, 25, 10,  5,  5,
         0,  0,  0, 20, 20,  0,  0,  0,
         5, -5,-10,  0,  0,-10, -5,  5,
         5, 10, 10,-20,-20, 10, 10,  5,
         0,  0,  0,  0,  0,  0,  0,  0
    }};

    // ── Caballo ──
    knight = {{
        -50,-40,-30,-30,-30,-30,-40,-50,
        -40,-20,  0,  0,  0,  0,-20,-40,
        -30,  0, 10, 15, 15, 10,  0,-30,
        -30,  5, 15, 20, 20, 15,  5,-30,
        -30,  0, 15, 20, 20, 15,  0,-30,
        -30,  5, 10, 15, 15, 10,  5,-30,
        -40,-20,  0,  5,  5,  0,-20,-40,
        -50,-40,-30,-30,-30,-30,-40,-50
    }};

    // ── Alfil ──
    bishop = {{
        -20,-10,-10,-10,-10,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5, 10, 10,  5,  0,-10,
        -10,  5,  5, 10, 10,  5,  5,-10,
        -10,  0, 10, 10, 10, 10,  0,-10,
        -10, 10, 10, 10, 10, 10, 10,-10,
        -10,  5,  0,  0,  0,  0,  5,-10,
        -20,-10,-10,-10,-10,-10,-10,-20
    }};

    // ── Torre ──
    rook = {{
         0,  0,  0,  0,  0,  0,  0,  0,
         5, 10, 10, 10, 10, 10, 10,  5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
         0,  0,  0,  5,  5,  0,  0,  0
    }};

    // ── Reina ──
    queen = {{
        -20,-10,-10, -5, -5,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5,  5,  5,  5,  0,-10,
         -5,  0,  5,  5,  5,  5,  0, -5,
          0,  0,  5,  5,  5,  5,  0, -5,
        -10,  5,  5,  5,  5,  5,  0,-10,
        -10,  0,  5,  0,  0,  0,  0,-10,
        -20,-10,-10, -5, -5,-10,-10,-20
    }};

    // ── Rey (apertura/mediojuego) ──
    king_mid = {{
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -20,-30,-30,-40,-40,-30,-30,-20,
        -10,-20,-20,-20,-20,-20,-20,-10,
         20, 20,  0,  0,  0,  0, 20, 20,
         20, 30, 10,  0,  0, 10, 30, 20
    }};

    // ── Rey (final) ──
    king_end = {{
        -50,-40,-30,-20,-20,-30,-40,-50,
        -30,-20,-10,  0,  0,-10,-20,-30,
        -30,-10, 20, 30, 30, 20,-10,-30,
        -30,-10, 30, 40, 40, 30,-10,-30,
        -30,-10, 30, 40, 40, 30,-10,-30,
        -30,-10, 20, 30, 30, 20,-10,-30,
        -30,-30,  0,  0,  0,  0,-30,-30,
        -50,-30,-30,-30,-30,-30,-30,-50
    }};
}

// Convierte casilla (a1=0..h8=63) a índice PST (perspectiva visual a8=0)
static int pstIndex(Square s, Color c) {
    // Para blancas: fila 8 = índice 0, fila 1 = índice 56 en la PST visual
    // PST está definida a8=idx0, a7=idx8 ... a1=idx56
    if (c == WHITE) return (7 - rankOf(s)) * 8 + fileOf(s);
    else            return rankOf(s)       * 8 + fileOf(s);
}

ConceptScore PieceSquareConcept::evaluate(const Board& board) const {
    ConceptScore cs;

    // Fase del juego para interpolar rey
    int phase = 0;
    phase += popcount(board.bitboard(WHITE, KNIGHT) | board.bitboard(BLACK, KNIGHT)) * 1;
    phase += popcount(board.bitboard(WHITE, BISHOP) | board.bitboard(BLACK, BISHOP)) * 1;
    phase += popcount(board.bitboard(WHITE, ROOK)   | board.bitboard(BLACK, ROOK))   * 2;
    phase += popcount(board.bitboard(WHITE, QUEEN)  | board.bitboard(BLACK, QUEEN))  * 4;
    // 0 = final, 24 = apertura máxima
    phase = std::min(phase, 24);

    auto scorePieces = [&](Color c, Score& s) {
        auto apply = [&](PieceType pt, const PST& table) {
            for (Bitboard b = board.bitboard(c, pt); b; ) {
                Square sq = popLsb(b);
                s += table[pstIndex(sq, c)];
            }
        };
        apply(PAWN,   pawn);
        apply(KNIGHT, knight);
        apply(BISHOP, bishop);
        apply(ROOK,   rook);
        apply(QUEEN,  queen);

        // Rey: interpolar entre mediojuego y final
        Square kingSq = board.kingSquare(c);
        int kMid = king_mid[pstIndex(kingSq, c)];
        int kEnd = king_end[pstIndex(kingSq, c)];
        s += (kMid * phase + kEnd * (24 - phase)) / 24;
    };

    scorePieces(WHITE, cs.white);
    scorePieces(BLACK, cs.black);
    return cs;
}

} // namespace SOME
