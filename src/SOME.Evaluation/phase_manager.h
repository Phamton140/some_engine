#pragma once
// ============================================================
//  SOME.Evaluation/phase_manager.h
//  Módulo 2 SOM: Gestión de Fases y Disparador del Enroque
//
//  APERTURA: Rey sin enrocar → penaliza piezas pesadas,
//            bonus a desarrollo menor y peones centrales.
//  MEDIO JUEGO: Tras enrocar → libera restricciones,
//               habilita lógica de planes.
// ============================================================

#include "eval_concept.h"
#include "game_context.h"

namespace SOME {

class PhaseManagerConcept : public EvalConcept {
public:
    std::string name()        const override { return "PhaseManager"; }
    std::string description() const override {
        return "Restricciones de apertura (desarrollo antes que piezas pesadas) "
               "y liberación tras el enroque";
    }

    ConceptScore evaluate(const Board& board) const override;

    // ── Parámetros ajustables ──

    // Apertura: penalización por mover dama/torre antes de completar desarrollo
    int heavyPiecePenaltyPerUndeveloped{20}; // Por cada pieza menor sin desarrollar

    // Apertura: bonus por estar en modo "enroque en camino"
    int castlingReadyBonus{25};

    // Apertura: bonus por tener rey enrocado vs. rival no enrocado
    int castledVsUncastledBonus{60};

    // Penalización por dama desarrollada prematuramente (en cols centrales con peones rivales)
    int queenEarlyDevelopmentPenalty{15};
};

// ──────────────────────────────────────────────
// Concepto: Orden Lógico de Desarrollo (Move Scoring)
// Implementa la Matriz de Pesos SOM para el Move Ordering
// ──────────────────────────────────────────────
class OrdenLogicoConcept : public EvalConcept {
public:
    std::string name()        const override { return "OrdenLogico"; }
    std::string description() const override {
        return "Prioridad SOM: PeonesED > Caballos > Alfiles > Enroque";
    }

    ConceptScore evaluate(const Board& board) const override;

    // Bonus de Move Ordering (no afecta eval estática directamente,
    // pero sí el PST y los bonuses posicionales)
    int pawnCentralBonus{80};    // Peones e/d en filas 4/5 (Precedencia Absoluta SOM)
    int knightDevBonus{15};      // Caballo desde casilla inicial
    int bishopDevBonus{15};      // Alfil desde casilla inicial
    int castlingBonus{25};       // Enroque disponible y seguro

    // Puntuación de Move Ordering SOM para cada tipo
    // (Se usan en somScoreMove para boosting)
    int MO_CENTRAL_PAWN  = 2'500'000;
    int MO_KNIGHT_DEV    = 2'000'000;
    int MO_BISHOP_DEV    = 1'800'000;
    int MO_CASTLING      = 1'600'000;
    int MO_SPACE_GAIN    = 1'400'000;
    int MO_HEAVY_PENALTY =-500'000; // Dama/torre en apertura

    // Clasifica un movimiento y retorna su etiqueta SOM + bonus de ordering
    struct MoveClassification {
        SOMLabel label{SOMLabel::GENERAL};
        int      orderingBonus{0};
        Score    evalBonus{0};    // Bonus a añadir a la evaluación estática
    };

    MoveClassification classifyMove(const Board& board,
                                    Move m,
                                    const GameContext& ctx) const;
};

} // namespace SOME
