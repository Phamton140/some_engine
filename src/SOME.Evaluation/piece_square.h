#pragma once
// ============================================================
//  SOME.Evaluation/piece_square.h
//  Concepto: Tablas Pieza-Casilla (Piece-Square Tables)
//  Bonus positional básico por posición de cada pieza
// ============================================================
#include "eval_concept.h"
#include <array>

namespace SOME {
class PieceSquareConcept : public EvalConcept {
public:
    std::string name()        const override { return "PieceSquare"; }
    std::string description() const override {
        return "Bonuses posicionales por casilla ocupada (PST)";
    }
    ConceptScore evaluate(const Board& board) const override;

    // Tablas para cada tipo de pieza (perspectiva blancas, a8=0 para fácil visualización)
    // Formato: [64] indexado por casilla (a1=0 ... h8=63) con flip para negras
    using PST = std::array<int, 64>;

    PST pawn, knight, bishop, rook, queen, king_mid, king_end;

    PieceSquareConcept(); // Constructor carga tablas por defecto
};
} // namespace SOME
