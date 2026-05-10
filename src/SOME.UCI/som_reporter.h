#pragma once
// ============================================================
//  SOME.UCI/som_reporter.h
//  Módulo 5 SOM: Explicabilidad UCI
//
//  Genera strings info UCI con el tipo de jugada y el desglose
//  de los conceptos SOM que influyeron en la decisión.
//
//  Formato:
//  info string [SOM-CONCEPT] <Label> | [SCORE-BREAKDOWN] <detalles>
// ============================================================

#include "../SOME.Core/types.h"
#include "../SOME.Evaluation/evaluator.h"
#include "../SOME.Evaluation/som_scorer.h"
#include "../SOME.Evaluation/game_context.h"
#include <string>

namespace SOME {

class Board;

struct SOMReport {
    // Etiqueta del movimiento elegido
    SOMLabel    moveLabel{SOMLabel::NONE};
    std::string moveLabelStr;

    // Fase de partida
    std::string gamePhaseStr;

    // Desglose de evaluación
    std::string scoreBreakdown;

    // Score total
    Score totalScore{0};

    // String UCI completo
    std::string toUCIInfoString() const;
};

class SOMReporter {
public:
    // Genera el reporte completo para el movimiento bestMove en la posición board
    static SOMReport generate(const Board& board,
                               Move bestMove,
                               const EvalBreakdown& breakdown,
                               const GameContext& ctx);

    // Emite directamente al stdout como info string UCI
    static void emit(const Board& board,
                     Move bestMove,
                     const Evaluator& evaluator);
};

} // namespace SOME
