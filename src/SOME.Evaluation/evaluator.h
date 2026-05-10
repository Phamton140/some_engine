#pragma once
// ============================================================
//  SOME.Evaluation/evaluator.h
//  Orquestador del sistema de evaluación Ordo Magnus
// ============================================================

#include "eval_concept.h"
#include "../SOME.Core/types.h"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <sstream>
#include <iomanip>

namespace SOME {

class Board;

// ──────────────────────────────────────────────
// Desglose estratégico (para logging UCI info)
// ──────────────────────────────────────────────
struct EvalBreakdown {
    struct ConceptEntry {
        std::string name;
        Score white{0};
        Score black{0};
        Score delta{0};
        float weight{1.0f};
        bool  enabled{true};
    };

    std::vector<ConceptEntry> entries;
    Score totalWhite{0};
    Score totalBlack{0};
    Score total{0};           // Desde perspectiva del lado a mover

    std::string toString(int indent = 2) const {
        std::ostringstream oss;
        std::string pad(indent, ' ');
        oss << pad << "╔═ EVALUACIÓN ORDO MAGNUS ═══════════════\n";
        for (const auto& e : entries) {
            if (!e.enabled) continue;
            oss << pad << "║ " << std::setw(22) << std::left << e.name
                << " W:" << std::setw(5) << e.white
                << " B:" << std::setw(5) << e.black
                << " Δ:" << std::setw(5) << e.delta
                << " (x" << e.weight << ")\n";
        }
        oss << pad << "╠═══════════════════════════════════════\n";
        oss << pad << "║ TOTAL: W=" << totalWhite
            << " B=" << totalBlack
            << " Δ=" << total << " cp\n";
        oss << pad << "╚═══════════════════════════════════════\n";
        return oss.str();
    }
};

// ──────────────────────────────────────────────
// Evaluador Principal
// ──────────────────────────────────────────────
class Evaluator {
public:
    Evaluator();

    // ── Inicialización con conceptos por defecto ──
    void loadDefaultConcepts();

    // ── Registro dinámico de conceptos ──
    void setConceptWeight(const std::string& name, float weight);
    void enableConcept(const std::string& name, bool enabled);
    EvalConcept* getConcept(const std::string& name) const;
    void addConcept(EvalConceptPtr evalConcept);
    std::vector<std::string> conceptNames() const;

    // ── Evaluación rápida (sin desglose) ──
    Score evaluate(const Board& board) const;

    // ── Evaluación con desglose completo ──
    EvalBreakdown evaluateDetailed(const Board& board) const;

    // ── Ajuste por fase de partida ──
    Score gamePhase(const Board& board) const;

private:
    std::vector<EvalConceptPtr> m_concepts;

    // Índice por nombre para acceso rápido
    std::unordered_map<std::string, size_t> m_index;
};

} // namespace SOME
