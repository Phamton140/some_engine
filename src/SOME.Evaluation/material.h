#pragma once
// ============================================================
//  SOME.Evaluation/material.h
//  Valuación Económica SOM: valor de peón por columna
//    e/d=100, c/f=75, b/g=50, a/h=25
// ============================================================
#include "eval_concept.h"

namespace SOME {
class MaterialConcept : public EvalConcept {
public:
    std::string name()        const override { return "Material"; }
    std::string description() const override {
        return "Valuación económica SOM: peones por columna + valor de piezas";
    }
    ConceptScore evaluate(const Board& board) const override;

    // Valores de piezas (cp). Los peones usan tabla por columna (ver .cpp)
    int knightValue   {320};
    int bishopValue   {330};
    int rookValue     {500};
    int queenValue    {900};
    int bishopPairBonus{30};  // Bonus por par de alfiles
};
} // namespace SOME
