#pragma once
// ============================================================
//  SOME.Evaluation/tactical_ordo.h
//  Módulo Fase 2.2: Táctica de Medio Juego (SOM)
//
//  1. Profilaxis: Previene Ventaja a 2 (V2) del oponente.
//  2. V2-Prep: Preparación táctica con seguridad de peón.
//  3. Plan a 3: Maniobras de mejora logística.
// ============================================================

#include "eval_concept.h"
#include "game_context.h"
#include "threat_resolver.h"
#include "../SOME.Core/board.h"
#include <optional>

namespace SOME {

// ──────────────────────────────────────────────
// Información de la Ventaja a 2 (V2) del rival
// ──────────────────────────────────────────────
struct OpponentV2 {
    bool hasV2{false};
    Square targetSquare{SQ_NONE}; // Casilla central que el rival quiere ocupar
    Square victimSquare{SQ_NONE}; // Pieza nuestra que el rival ganaría
};

// ──────────────────────────────────────────────
// Analizador Táctico SOM (Medio Juego)
// ──────────────────────────────────────────────
class TacticalAnalyzer {
public:
    // 1. Profilaxis: Detectar si el rival tiene una V2 si pasamos el turno
    static OpponentV2 detectOpponentV2(const Board& board);

    // Evalúa si un movimiento nuestro impide la V2 del rival
    static bool preventsOpponentV2(const Board& board, Move m, const OpponentV2& oppV2);

    // 2. Seguridad de Peón (Regla Estricta para piezas)
    // ¿El movimiento coloca una pieza (no peón) donde un peón rival puede comerla?
    static bool violatesPawnSafety(const Board& board, Move m);

    // 3. V2-Prep: Preparación de ventaja
    // Movimiento que no captura, pero amenaza ganar material de forma segura
    static bool isV2Preparation(const Board& board, Move m);

    // 4. Plan a 3: Movimiento de mejora sin capturas
    static bool isPlan3Maneuver(const Board& board, Move m, const GameContext& ctx);

    // Analiza la táctica general y devuelve etiqueta + bonus
    struct TacticalResult {
        bool isValid{false};
        SOMLabel label{SOMLabel::GENERAL};
        int orderingBonus{0};
    };

    static TacticalResult analyzeTactic(const Board& board, Move m, const GameContext& ctx, const OpponentV2& oppV2);
};

// ──────────────────────────────────────────────
// EvalConcept: TacticalOrdoConcept
// Penaliza posiciones donde las piezas propias no respetan la seguridad de peón
// ──────────────────────────────────────────────
class TacticalOrdoConcept : public EvalConcept {
public:
    std::string name()        const override { return "TacticalOrdo"; }
    std::string description() const override {
        return "Filtros tácticos SOM: Profilaxis y Seguridad de Peón";
    }

    ConceptScore evaluate(const Board& board) const override;

    // Penalización por pieza mayor/menor amenazada por peón
    int pawnSafetyPenalty{120};
};

} // namespace SOME
