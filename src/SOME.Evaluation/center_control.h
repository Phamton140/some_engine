#pragma once
// ============================================================
//  SOME.Evaluation/center_control.h
//  Concepto Ordo Magnus: Control del Centro
//  Pondera el dominio de las casillas centrales y semientrales
// ============================================================
#include "eval_concept.h"

namespace SOME {
class CenterControlConcept : public EvalConcept {
public:
    std::string name()        const override { return "ControlCentro"; }
    std::string description() const override {
        return "Ataques y ocupación de casillas centrales (d4,d5,e4,e5)";
    }
    ConceptScore evaluate(const Board& board) const override;

    int centerOccupancyBonus  {15};  // Bonus por pieza en el centro exacto
    int centerAttackBonus     { 5};  // Bonus por ataque a casilla central
    int extendedCenterBonus   { 3};  // Bonus por control del centro extendido
};
} // namespace SOME
