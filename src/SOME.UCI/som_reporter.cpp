// ============================================================
//  SOME.UCI/som_reporter.cpp
//  Explicabilidad UCI - Reporte SOM
// ============================================================

#include "som_reporter.h"
#include "../SOME.Core/board.h"
#include "../SOME.Evaluation/game_context.h"
#include "../SOME.Evaluation/threat_resolver.h"
#include "../SOME.Evaluation/tactical_ordo.h"
#include <iostream>
#include <sstream>
#include <iomanip>

namespace SOME {

// ──────────────────────────────────────────────
// Convierte la fase a string legible
// ──────────────────────────────────────────────
static std::string phaseToStr(GamePhase p) {
    switch (p) {
        case GamePhase::OPENING:    return "Apertura";
        case GamePhase::MIDDLEGAME: return "MedioJuego";
        case GamePhase::ENDGAME:    return "Final";
    }
    return "?";
}

// ──────────────────────────────────────────────
// SOMReport::toUCIInfoString
// Formato: info string [SOM-CONCEPT] X | [SCORE-BREAKDOWN] ...
// ──────────────────────────────────────────────
std::string SOMReport::toUCIInfoString() const {
    std::ostringstream oss;
    oss << "info string"
        << " [FASE:" << gamePhaseStr << "]"
        << " [SOM-CONCEPT:" << moveLabelStr << "]"
        << " [SCORE-BREAKDOWN] " << scoreBreakdown;
    return oss.str();
}

// ──────────────────────────────────────────────
// SOMReporter::generate
// ──────────────────────────────────────────────
SOMReport SOMReporter::generate(const Board& board,
                                 Move bestMove,
                                 const EvalBreakdown& breakdown,
                                 const GameContext& ctx) {
    SOMReport report;

    // ── Fase de partida ──
    report.gamePhaseStr = phaseToStr(ctx.phase);

    // ── Clasificar el movimiento ──
    Color us = board.sideToMove();
    auto threat = ThreatAnalyzer::detectThreat(board, us);
    bool labelSet = false;

    // Prioridad 1: Amenaza
    if (threat) {
        auto resp = ThreatAnalyzer::analyzeResponse(board, bestMove, *threat, ctx);
        if (resp.resolvesThreat) {
            report.moveLabel = resp.label;
            report.moveLabelStr = somLabelName(resp.label);
            labelSet = true;
        }
    }

    // Prioridad 2: Táctica Medio Juego (Profilaxis, V2, Plan3)
    if (!labelSet) {
        OpponentV2 oppV2 = TacticalAnalyzer::detectOpponentV2(board);
        auto tactRes = TacticalAnalyzer::analyzeTactic(board, bestMove, ctx, oppV2);
        if (tactRes.isValid && tactRes.orderingBonus > 0) {
            report.moveLabel = tactRes.label;
            report.moveLabelStr = somLabelName(tactRes.label);
            labelSet = true;
        }
    }

    // Prioridad 3: Jerarquía SOM 8 niveles
    if (!labelSet) {
        SOMClassification cls = SOMScorer::classify(board, bestMove, ctx);
        report.moveLabel    = cls.label;
        report.moveLabelStr = somLabelName(cls.label);
    }

    report.totalScore   = breakdown.total;

    // ── Construir el score breakdown ──
    std::ostringstream bk;
    for (const auto& entry : breakdown.entries) {
        if (!entry.enabled || entry.delta == 0) continue;
        bk << entry.name << ":" << entry.delta << " ";
    }
    bk << "| Total:" << breakdown.total << "cp";
    report.scoreBreakdown = bk.str();

    return report;
}

// ──────────────────────────────────────────────
// SOMReporter::emit  (envía directamente al UCI)
// ──────────────────────────────────────────────
void SOMReporter::emit(const Board& board,
                       Move bestMove,
                       const Evaluator& evaluator) {
    if (bestMove.isNull()) return;

    GameContext ctx      = GameContext::build(board);
    EvalBreakdown bd     = evaluator.evaluateDetailed(board);
    SOMReport report     = generate(board, bestMove, bd, ctx);

    std::cout << report.toUCIInfoString() << "\n" << std::flush;
}

} // namespace SOME
