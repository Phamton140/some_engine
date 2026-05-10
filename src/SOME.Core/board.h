#pragma once
// ============================================================
//  SOME.Core/board.h
//  Estado completo del tablero con Bitboards
// ============================================================

#include "types.h"
#include "bitboard.h"
#include "zobrist.h"
#include <string>
#include <vector>
#include <array>
#include <optional>

namespace SOME {

// ──────────────────────────────────────────────
// Estado irreversible (por movimiento) para historial
// ──────────────────────────────────────────────
struct StateInfo {
    uint64_t       hash{0};
    Square         enPassantSq{SQ_NONE};
    uint8_t        castlingRights{ANY_CASTLING};
    uint8_t        halfmoveClock{0};   // Regla de 50 movimientos
    Piece          capturedPiece{NO_PIECE};
    Score          staticEval{0};
};

// ──────────────────────────────────────────────
// Tablero Principal
// ──────────────────────────────────────────────
class Board {
public:
    // ── Posición inicial y FEN ──
    Board();
    void  setStartPos();
    bool  setFen(const std::string& fen);
    std::string getFen() const;

    // ── Piezas ──
    Piece       pieceAt(Square s) const { 
        assert(s >= 0 && s < 64);
        return m_pieces[s]; 
    }
    Bitboard    bitboard(Color c, PieceType pt) const { return m_bb[c][pt]; }
    Bitboard    allPieces(Color c) const { return m_colors[c]; }
    Bitboard    allPieces()        const { return m_colors[WHITE] | m_colors[BLACK]; }
    Bitboard    emptySquares()     const { return ~allPieces(); }

    // ── Estado ──
    Color    sideToMove()    const { return m_stm; }
    Square   enPassantSq()   const { return m_state.enPassantSq; }
    uint8_t  castlingRights()const { return m_state.castlingRights; }
    int      halfmoveClock() const { return m_state.halfmoveClock; }
    int      fullmoveNumber()const { return m_fullmove; }
    uint64_t hash()          const { return m_state.hash; }

    // ── Movimientos ──
    void  applyMove(Move m);
    void  undoMove(Move m);
    void  applyNullMove();
    void  undoNullMove();

    // ── Consultas ──
    bool  isInCheck()                    const;
    bool  isAttackedBy(Square s, Color c)const;
    bool  isLegal(Move m)                const;
    bool  isPseudoLegal(Move m)          const;
    bool  isDraw()                       const;
    bool  isRepetition(int count = 2)    const;
    Square kingSquare(Color c)           const;

    // ── Debug ──
    void  print() const;
    bool  verifyIntegrity() const;

private:
    // 12 Bitboards: [color][tipo_pieza], índice 0 sin uso, 1=P..6=K
    Bitboard m_bb[2][7]{};
    Bitboard m_colors[2]{};
    Piece    m_pieces[64]{};    // Pieza en cada casilla

    Color   m_stm{WHITE};
    int     m_fullmove{1};

    StateInfo m_state{};
    std::vector<StateInfo> m_history;
    std::vector<uint64_t>  m_hashHistory; // Para detección de repetición

    // ── Helpers internos ──
    void putPiece(Piece p, Square s);
    void removePiece(Square s);
    void movePiece(Square from, Square to);
    void updateCastlingRights(Square from, Square to);
    void recomputeHash();
};

// FEN posición inicial
constexpr const char* STARTPOS_FEN =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

} // namespace SOME
