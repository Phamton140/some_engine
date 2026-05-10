// ============================================================
//  SOME.Core/board.cpp
//  Implementación del estado del tablero
// ============================================================

#include "board.h"
#include "../SOME.MoveGen/attacks.h"
#include <sstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>

namespace SOME {

// ──────────────────────────────────────────────
// Constructor
// ──────────────────────────────────────────────
Board::Board() {
    setStartPos();
}

void Board::setStartPos() {
    setFen(STARTPOS_FEN);
}

// ──────────────────────────────────────────────
// FEN Parser
// ──────────────────────────────────────────────
bool Board::setFen(const std::string& fen) {
    // Limpiar
    for (auto& row : m_bb) for (auto& b : row) b = 0;
    m_colors[WHITE] = m_colors[BLACK] = 0;
    for (auto& p : m_pieces) p = NO_PIECE;
    m_history.clear();
    m_hashHistory.clear();
    m_state = StateInfo{};

    std::istringstream ss(fen);
    std::string piecePart, sidePart, castlePart, epPart;
    int halfmove = 0, fullmove = 1;

    ss >> piecePart >> sidePart >> castlePart >> epPart >> halfmove >> fullmove;

    // Parsear piezas
    int sq = 56; // Empieza en a8
    for (char c : piecePart) {
        if (c == '/') { sq -= 16; continue; }
        if (c >= '1' && c <= '8') { sq += c - '0'; continue; }

        static const std::string fenChars = "PNBRQKpnbrqk";
        int idx = (int)fenChars.find(c);
        if (idx == (int)std::string::npos) return false;

        Piece p = Piece(idx + 1);
        putPiece(p, Square(sq));
        ++sq;
    }

    m_stm = (sidePart == "b") ? BLACK : WHITE;
    m_fullmove = fullmove;

    // Enroque
    m_state.castlingRights = NO_CASTLING;
    if (castlePart != "-") {
        for (char c : castlePart) {
            switch(c) {
                case 'K': m_state.castlingRights |= WHITE_OO;  break;
                case 'Q': m_state.castlingRights |= WHITE_OOO; break;
                case 'k': m_state.castlingRights |= BLACK_OO;  break;
                case 'q': m_state.castlingRights |= BLACK_OOO; break;
            }
        }
    }

    // En passant
    m_state.enPassantSq = SQ_NONE;
    if (epPart != "-" && epPart.size() >= 2) {
        int f = epPart[0] - 'a';
        int r = epPart[1] - '1';
        m_state.enPassantSq = makeSquare(File(f), Rank(r));
    }

    m_state.halfmoveClock = (uint8_t)halfmove;
    recomputeHash();
    m_hashHistory.push_back(m_state.hash);
    return true;
}

// ──────────────────────────────────────────────
// FEN Writer
// ──────────────────────────────────────────────
std::string Board::getFen() const {
    std::string fen;

    // Piezas
    static const std::string fenChars = " PNBRQKpnbrqk";
    for (int r = 7; r >= 0; --r) {
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            Piece p = m_pieces[makeSquare(File(f), Rank(r))];
            if (p == NO_PIECE) { ++empty; continue; }
            if (empty) { fen += char('0' + empty); empty = 0; }
            fen += fenChars[p];
        }
        if (empty) fen += char('0' + empty);
        if (r > 0) fen += '/';
    }

    fen += (m_stm == WHITE) ? " w " : " b ";

    // Enroque
    std::string castle;
    if (m_state.castlingRights & WHITE_OO)  castle += 'K';
    if (m_state.castlingRights & WHITE_OOO) castle += 'Q';
    if (m_state.castlingRights & BLACK_OO)  castle += 'k';
    if (m_state.castlingRights & BLACK_OOO) castle += 'q';
    fen += castle.empty() ? "-" : castle;

    // En passant
    fen += ' ';
    if (m_state.enPassantSq == SQ_NONE) fen += '-';
    else fen += SQUARE_NAMES[m_state.enPassantSq];

    fen += ' ';
    fen += std::to_string(m_state.halfmoveClock);
    fen += ' ';
    fen += std::to_string(m_fullmove);

    return fen;
}

// ──────────────────────────────────────────────
// Piezas helpers
// ──────────────────────────────────────────────
void Board::putPiece(Piece p, Square s) {
    assert(s >= 0 && s < 64);
    Color c    = colorOf(p);
    PieceType t = typeOf(p);
    m_bb[c][t]   |= bb(s);
    m_colors[c]  |= bb(s);
    m_pieces[s]   = p;
}

void Board::removePiece(Square s) {
    assert(s >= 0 && s < 64);
    Piece p = m_pieces[s];
    if (p == NO_PIECE) return;
    Color c    = colorOf(p);
    PieceType t = typeOf(p);
    m_bb[c][t]   &= ~bb(s);
    m_colors[c]  &= ~bb(s);
    m_pieces[s]   = NO_PIECE;
}

void Board::movePiece(Square from, Square to) {
    Piece p = m_pieces[from];
    removePiece(from);
    putPiece(p, to);
}

// ──────────────────────────────────────────────
// Derechos de Enroque (tabla estándar)
// ──────────────────────────────────────────────
static constexpr uint8_t CASTLING_RIGHTS_UPDATE[64] = {
    uint8_t(~WHITE_OOO),15,15,15,uint8_t(~(WHITE_OO|WHITE_OOO)),15,15,uint8_t(~WHITE_OO),
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    uint8_t(~BLACK_OOO),15,15,15,uint8_t(~(BLACK_OO|BLACK_OOO)),15,15,uint8_t(~BLACK_OO)
};

void Board::updateCastlingRights(Square from, Square to) {
    m_state.castlingRights &= CASTLING_RIGHTS_UPDATE[from];
    m_state.castlingRights &= CASTLING_RIGHTS_UPDATE[to];
}

// ──────────────────────────────────────────────
// Aplicar Movimiento
// ──────────────────────────────────────────────
void Board::applyMove(Move move) {
    // Guardar estado anterior
    m_history.push_back(m_state);

    Square from  = move.from();
    Square to    = move.to();
    Piece  piece = m_pieces[from];
    Color  us    = m_stm;
    Color  them  = ~us;

    // Actualizar hash: quitar turno, casilla ep, derechos de enroque previos
    m_state.hash ^= Zobrist::SIDE_TO_MOVE;
    if (m_state.enPassantSq != SQ_NONE)
        m_state.hash ^= Zobrist::EN_PASSANT[fileOf(m_state.enPassantSq)];
    m_state.hash ^= Zobrist::CASTLING[m_state.castlingRights];

    m_state.halfmoveClock++;
    m_state.capturedPiece = NO_PIECE;
    m_state.enPassantSq   = SQ_NONE;

    // Captura normal
    if (move.isCapture() && !move.isEnPassant()) {
        m_state.capturedPiece = m_pieces[to];
        m_state.hash ^= Zobrist::PIECE[m_state.capturedPiece][to];
        removePiece(to);
        m_state.halfmoveClock = 0;
    }

    // Mover la pieza (update hash)
    m_state.hash ^= Zobrist::PIECE[piece][from];
    movePiece(from, to);
    m_state.hash ^= Zobrist::PIECE[piece][to];

    // Doble empuje de peón → actualizar en passant
    if (move.flags() == DOUBLE_PUSH) {
        Square epSq = Square(to + (us == WHITE ? -8 : 8));
        m_state.enPassantSq = epSq;
        m_state.hash ^= Zobrist::EN_PASSANT[fileOf(epSq)];
        m_state.halfmoveClock = 0;
    }

    // En passant
    if (move.isEnPassant()) {
        Square capSq = Square(to + (us == WHITE ? -8 : 8));
        m_state.capturedPiece = m_pieces[capSq];
        m_state.hash ^= Zobrist::PIECE[m_state.capturedPiece][capSq];
        removePiece(capSq);
        m_state.halfmoveClock = 0;
    }

    // Enroque: mover la torre también
    if (move.flags() == KING_CASTLE) {
        Square rookFrom = makeSquare(FILE_H, rankOf(from));
        Square rookTo   = makeSquare(FILE_F, rankOf(from));
        Piece  rook     = m_pieces[rookFrom];
        m_state.hash ^= Zobrist::PIECE[rook][rookFrom];
        movePiece(rookFrom, rookTo);
        m_state.hash ^= Zobrist::PIECE[rook][rookTo];
    }
    if (move.flags() == QUEEN_CASTLE) {
        Square rookFrom = makeSquare(FILE_A, rankOf(from));
        Square rookTo   = makeSquare(FILE_D, rankOf(from));
        Piece  rook     = m_pieces[rookFrom];
        m_state.hash ^= Zobrist::PIECE[rook][rookFrom];
        movePiece(rookFrom, rookTo);
        m_state.hash ^= Zobrist::PIECE[rook][rookTo];
    }

    // Promoción
    if (move.isPromotion()) {
        Piece promoPiece = makePiece(us, move.promoType());
        m_state.hash ^= Zobrist::PIECE[piece][to];
        removePiece(to);
        putPiece(promoPiece, to);
        m_state.hash ^= Zobrist::PIECE[promoPiece][to];
        m_state.halfmoveClock = 0;
    }

    // Reset halfmove si fue peón
    if (typeOf(piece) == PAWN) m_state.halfmoveClock = 0;

    // Actualizar derechos de enroque
    updateCastlingRights(from, to);
    m_state.hash ^= Zobrist::CASTLING[m_state.castlingRights];

    // Cambiar turno
    m_stm = them;
    if (m_stm == WHITE) ++m_fullmove;

    m_hashHistory.push_back(m_state.hash);
}

// ──────────────────────────────────────────────
// Deshacer Movimiento
// ──────────────────────────────────────────────
bool Board::verifyIntegrity() const {
    Bitboard w = 0, b = 0;
    for (int s = 0; s < 64; ++s) {
        if (m_pieces[s] != NO_PIECE) {
            if (colorOf(m_pieces[s]) == WHITE) w |= bb(Square(s));
            else b |= bb(Square(s));
        }
    }
    if (w != m_colors[WHITE] || b != m_colors[BLACK]) return false;
    return true;
}
 
void Board::undoMove(Move move) {
    m_hashHistory.pop_back();
    m_stm = ~m_stm;
    if (m_stm == BLACK) --m_fullmove;

    Square from  = move.from();
    Square to    = move.to();
    Color  us    = m_stm;

    // 1. Mover la pieza de vuelta
    movePiece(to, from);
 
    // 2. Deshacer promoción (convertir dama/etc de vuelta a peón en la casilla de origen)
    if (move.isPromotion()) {
        removePiece(from);
        putPiece(makePiece(us, PAWN), from);
    }
 
    // 3. Restaurar pieza capturada
    if (m_state.capturedPiece != NO_PIECE) {
        if (move.isEnPassant()) {
            Square capSq = Square(to + (us == WHITE ? -8 : 8));
            putPiece(m_state.capturedPiece, capSq);
        } else {
            putPiece(m_state.capturedPiece, to);
        }
    }
 
    // 4. Enroque: restaurar torre
    if (move.flags() == KING_CASTLE) {
        Square rookTo   = makeSquare(FILE_F, rankOf(from));
        Square rookFrom = makeSquare(FILE_H, rankOf(from));
        movePiece(rookTo, rookFrom);
    } else if (move.flags() == QUEEN_CASTLE) {
        Square rookTo   = makeSquare(FILE_D, rankOf(from));
        Square rookFrom = makeSquare(FILE_A, rankOf(from));
        movePiece(rookTo, rookFrom);
    }
 
    // 5. Restaurar estado anterior (Zobrist, Castling, EP, etc)
    m_state = m_history.back();
    m_history.pop_back();
 
    assert(verifyIntegrity());
}

// ──────────────────────────────────────────────
// Null Move (para Null Move Pruning en el buscador)
// ──────────────────────────────────────────────
void Board::applyNullMove() {
    m_history.push_back(m_state);
    m_hashHistory.push_back(m_state.hash);

    m_state.hash ^= Zobrist::SIDE_TO_MOVE;
    if (m_state.enPassantSq != SQ_NONE) {
        m_state.hash ^= Zobrist::EN_PASSANT[fileOf(m_state.enPassantSq)];
        m_state.enPassantSq = SQ_NONE;
    }
    m_state.capturedPiece = NO_PIECE;
    m_stm = ~m_stm;
}

void Board::undoNullMove() {
    m_hashHistory.pop_back();
    m_state = m_history.back();
    m_history.pop_back();
    m_stm = ~m_stm;
}

// ──────────────────────────────────────────────
// Consultas
// ──────────────────────────────────────────────
Square Board::kingSquare(Color c) const {
    return lsb(m_bb[c][KING]);
}

bool Board::isAttackedBy(Square s, Color c) const {
    return Attacks::isAttackedBy(*this, s, c);
}

bool Board::isInCheck() const {
    return isAttackedBy(kingSquare(m_stm), ~m_stm);
}
 
bool Board::isLegal(Move m) const {
    if (m.isNull()) return false;
    Square from = m.from();
    Square to   = m.to();
    if (from >= 64 || to >= 64) return false;
 
    // Clonar para no corromper el historial durante la verificación
    Board temp = *this;
    temp.applyMove(m);
    return !temp.isAttackedBy(temp.kingSquare(~temp.sideToMove()), temp.sideToMove());
}
 
bool Board::isPseudoLegal(Move m) const {
    if (m.isNull() || m.from() >= 64 || m.to() >= 64) return false;
    Piece p = m_pieces[m.from()];
    if (p == NO_PIECE || colorOf(p) != m_stm) return false;
    return true;
}

bool Board::isRepetition(int count) const {
    int reps = 0;
    uint64_t cur = m_state.hash;
    int size = (int)m_hashHistory.size();
    // Buscar hacia atrás saltando de 2 en 2 (mismo turno)
    for (int i = size - 3; i >= 0; i -= 2) {
        if (m_hashHistory[i] == cur) {
            if (++reps >= count - 1) return true;
        }
        if (m_history.size() > (size_t)(size - 1 - i) &&
            m_history[size - 1 - i].halfmoveClock == 0)
            break;
    }
    return false;
}

bool Board::isDraw() const {
    if (m_state.halfmoveClock >= 100) return true;
    if (isRepetition(3))              return true;
    // Insuficiencia de material (simplificado)
    Bitboard all = allPieces();
    if (popcount(all) <= 3) {
        // Solo reyes → empate
        if (popcount(all) == 2) return true;
        // Rey + pieza menor → empate
        Bitboard minors = m_bb[WHITE][KNIGHT] | m_bb[WHITE][BISHOP] |
                          m_bb[BLACK][KNIGHT] | m_bb[BLACK][BISHOP];
        if (popcount(minors) == 1) return true;
    }
    return false;
}

// ──────────────────────────────────────────────
// Recalcular Hash desde cero
// ──────────────────────────────────────────────
void Board::recomputeHash() {
    m_state.hash = 0;
    for (int s = 0; s < 64; ++s)
        if (m_pieces[s] != NO_PIECE)
            m_state.hash ^= Zobrist::PIECE[m_pieces[s]][s];

    m_state.hash ^= Zobrist::CASTLING[m_state.castlingRights];

    if (m_state.enPassantSq != SQ_NONE)
        m_state.hash ^= Zobrist::EN_PASSANT[fileOf(m_state.enPassantSq)];

    if (m_stm == BLACK)
        m_state.hash ^= Zobrist::SIDE_TO_MOVE;
}

// ──────────────────────────────────────────────
// Debug Print
// ──────────────────────────────────────────────
void Board::print() const {
    static const std::string fenChars = " PNBRQKpnbrqk";
    std::cout << "\n  +---+---+---+---+---+---+---+---+\n";
    for (int r = 7; r >= 0; --r) {
        std::cout << (r + 1) << " |";
        for (int f = 0; f < 8; ++f) {
            Piece p = m_pieces[makeSquare(File(f), Rank(r))];
            std::cout << ' ' << fenChars[p] << " |";
        }
        std::cout << "\n  +---+---+---+---+---+---+---+---+\n";
    }
    std::cout << "    a   b   c   d   e   f   g   h\n";
    std::cout << "FEN: " << getFen() << "\n\n";
}

} // namespace SOME
