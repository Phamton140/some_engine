#pragma once
// ============================================================
//  SOME.Evaluation/time_efficiency_filter.h
//  Módulo TimeEfficiencyFilter: Detección de Desalojo
// ============================================================
#include "eval_concept.h"

namespace SOME {

class TimeEfficiencyConcept : public EvalConcept {
public:
    TimeEfficiencyConcept() = default;

    std::string name() const override { return "TimeEfficiencyFilter"; }
    ConceptScore evaluate(const Board& board) const override;
};

} // namespace SOME
