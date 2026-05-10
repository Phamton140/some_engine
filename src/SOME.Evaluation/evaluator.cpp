// ============================================================
//  SOME.Evaluation/evaluator.cpp
//  Orquestador del sistema de evaluación
// ============================================================

#include "evaluator.h"
#include "material.h"
#include "center_control.h"
#include "piece_square.h"
// ── Fase 2: Módulos SOM ──
#include "threat_resolver.h"
#include "phase_manager.h"
#include "tactical_ordo.h"
#include "time_efficiency_filter.h"
#include "../SOME.Core/board.h"
#include <algorithm>
#include <iomanip>

namespace SOME {

Evaluator::Evaluator() {
    loadDefaultConcepts();
}

void Evaluator::loadDefaultConcepts() {
    m_concepts.clear();
    m_index.clear();
 
    // ── Fase 1: Orden Temático & Lógico ──
    addConcept(std::make_unique<CenterControlConcept>()); // 1. Centro
    addConcept(std::make_unique<OrdenLogicoConcept>());    // 2. Desarrollo
    addConcept(std::make_unique<PhaseManagerConcept>());   // 3. Espacio (Gestión de Enroque)
    addConcept(std::make_unique<TimeEfficiencyConcept>()); // 4. Tiempo (Filtro de Desalojo)
    addConcept(std::make_unique<MaterialConcept>());      // 5. Estructura (Valuación Económica)
    addConcept(std::make_unique<PieceSquareConcept>());   // PST Refinado
 
    // ── Fase 2: Protocolos de Propósito Mayor ──
    addConcept(std::make_unique<ThreatResolverConcept>()); // Resolución de Amenazas
    addConcept(std::make_unique<TacticalOrdoConcept>());   // Profilaxis
}

void Evaluator::addConcept(EvalConceptPtr evalConcept) {
    if (!evalConcept) return;
    std::string name = evalConcept->name();
    m_concepts.push_back(std::move(evalConcept));
    m_index[name] = m_concepts.size() - 1;
}

void Evaluator::enableConcept(const std::string& name, bool enabled) {
    if (auto it = m_index.find(name); it != m_index.end())
        m_concepts[it->second]->setEnabled(enabled);
}

void Evaluator::setConceptWeight(const std::string& name, float weight) {
    if (auto it = m_index.find(name); it != m_index.end())
        m_concepts[it->second]->setWeight(weight);
}

EvalConcept* Evaluator::getConcept(const std::string& name) const {
    auto it = m_index.find(name);
    if (it != m_index.end()) {
        return m_concepts[it->second].get();
    }
    return nullptr;
}

std::vector<std::string> Evaluator::conceptNames() const {
    std::vector<std::string> names;
    for (const auto& c : m_concepts) names.push_back(c->name());
    return names;
}

// ──────────────────────────────────────────────
// Evaluación rápida (hot path del buscador)
// ──────────────────────────────────────────────
Score Evaluator::evaluate(const Board& board) const {
    Score total = 0;
    for (const auto& evalConcept : m_concepts) {
        if (evalConcept->isEnabled())
            total += evalConcept->weightedDelta(board);
    }
    // Retornamos la evaluación desde la perspectiva del jugador que mueve
    return (board.sideToMove() == WHITE) ? total : -total;
}

// ──────────────────────────────────────────────
// Evaluación con desglose (para logging UCI)
// ──────────────────────────────────────────────
EvalBreakdown Evaluator::evaluateDetailed(const Board& board) const {
    EvalBreakdown breakdown;
    Score totalWhite = 0, totalBlack = 0;

    for (const auto& evalConcept : m_concepts) {
        EvalBreakdown::ConceptEntry entry;
        entry.name    = evalConcept->name();
        entry.enabled = evalConcept->isEnabled();
        entry.weight  = evalConcept->weight();

        if (evalConcept->isEnabled()) {
            ConceptScore cs = evalConcept->evaluate(board);
            entry.white = cs.white;
            entry.black = cs.black;
            entry.delta = Score(cs.delta() * evalConcept->weight());
            totalWhite += Score(cs.white * evalConcept->weight());
            totalBlack += Score(cs.black * evalConcept->weight());
        }
        breakdown.entries.push_back(entry);
    }

    breakdown.totalWhite = totalWhite;
    breakdown.totalBlack = totalBlack;
    Score raw = totalWhite - totalBlack;
    breakdown.total = (board.sideToMove() == WHITE) ? raw : -raw;

    return breakdown;
}

} // namespace SOME
