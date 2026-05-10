#pragma once
// ============================================================
//  SOME.Evaluation/eval_concept.h
//  Interfaz base para conceptos estratégicos Ordo Magnus
//
//  Cada regla estratégica del sistema "Ordo Magnus" implementa
//  esta interfaz. Pueden activarse/desactivarse independiente-
//  mente y proveen un desglose (breakdown) para logging.
// ============================================================

#include "../SOME.Core/types.h"
#include <string>
#include <memory>

namespace SOME {

// Forward declaration
class Board;

// ──────────────────────────────────────────────
// Resultado de evaluación de un concepto
// ──────────────────────────────────────────────
struct ConceptScore {
    Score white{0};       // Puntuación para blancas
    Score black{0};       // Puntuación para negras
    Score delta() const { return white - black; }  // Diferencial (>0 = mejor blancas)
};

// ──────────────────────────────────────────────
// Interfaz EvalConcept
// ──────────────────────────────────────────────
class EvalConcept {
public:
    virtual ~EvalConcept() = default;

    // ── Identificación ──
    virtual std::string name()        const = 0;
    virtual std::string description() const { return ""; }

    // ── Control de activación ──
    virtual bool isEnabled()          const { return m_enabled; }
    virtual void setEnabled(bool v)         { m_enabled = v; }

    // ── Peso del concepto (0.0 = desactivado, 1.0 = peso completo) ──
    virtual float weight()            const { return m_weight; }
    virtual void  setWeight(float w)        { m_weight = w; }

    // ── Evaluación principal ──
    // Retorna la puntuación BRUTA del concepto (antes de aplicar peso)
    // La puntuación está en centipeones desde la perspectiva del turno actual
    virtual ConceptScore evaluate(const Board& board) const = 0;

    // ── Evaluación ponderada final ──
    Score weightedDelta(const Board& board) const {
        if (!m_enabled || m_weight == 0.0f) return 0;
        ConceptScore cs = evaluate(board);
        return Score(cs.delta() * m_weight);
    }

protected:
    bool  m_enabled{true};
    float m_weight{1.0f};
};

using EvalConceptPtr = std::unique_ptr<EvalConcept>;

} // namespace SOME
