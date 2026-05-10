#pragma once
// ============================================================
//  SOME.Evaluation/threat_resolver.h
//  Módulo 1 SOM: Protocolo de Prioridad de Amenazas
//
//  La amenaza anula cualquier plan estratégico.
//  Detecta piezas en peligro y clasifica respuestas en
//  jerarquía: Contraataque > Defensa Activa > Bono Multitarea
// ============================================================

#include "eval_concept.h"
#include "game_context.h"
#include "../SOME.Core/board.h"
#include "../SOME.Core/bitboard.h"
#include "../SOME.MoveGen/attacks.h"
#include <vector>
#include <optional>

namespace SOME {

// ──────────────────────────────────────────────
// Descripción de una amenaza detectada
// ──────────────────────────────────────────────
struct ThreatInfo {
    Square attackedSq{SQ_NONE};   // Casilla de la pieza propia amenazada
    PieceType victimType{NO_PIECE_TYPE};
    Square aggressorSq{SQ_NONE};  // Pieza enemiga que ataca
    PieceType aggressorType{NO_PIECE_TYPE};
    bool    isHanging{false};      // Pieza indefensa (sin respaldo)
    Score   materialAtRisk{0};     // cp en riesgo
};

// ──────────────────────────────────────────────
// Resultado del análisis de amenaza para un movimiento
// ──────────────────────────────────────────────
struct ThreatResponse {
    bool  resolvesThreat{false};
    bool  isCounterattack{false};    // Ataca pieza enemiga de mayor valor
    bool  isMultitask{false};        // También desarrolla / gana espacio
    bool  isSymmetryPenalty{false};  // Prohibición de simetría (ataca pieza de igual valor sin defender)
    Score bonus{0};                  // Bonus SOM a añadir al score del movimiento
    SOMLabel label{SOMLabel::NONE};
};

// ──────────────────────────────────────────────
// Analizador de amenazas (estático, sin estado)
// ──────────────────────────────────────────────
class ThreatAnalyzer {
public:
    // Detecta la amenaza más grave para el bando `us`
    static std::optional<ThreatInfo> detectThreat(const Board& board, Color us);

    // Analiza cómo responde un movimiento concreto a una amenaza
    static ThreatResponse analyzeResponse(const Board& board,
                                          Move m,
                                          const ThreatInfo& threat,
                                          const GameContext& ctx);

    // Clasifica el bono a dar a un movimiento en el Move Ordering
    static Score moveBonus(const Board& board,
                           Move m,
                           const GameContext& ctx);

    // ¿Está la casilla `s` defendida por el color `c`?
    static bool isDefended(const Board& board, Square s, Color c);

    // ¿Tiene la pieza en `s` atacantes de menor valor del color `them`?
    static bool isAttackedByLesser(const Board& board, Square s,
                                   PieceType victimType, Color them);
};

// ──────────────────────────────────────────────
// EvalConcept: ThreatResolverConcept
// Evalúa la posición desde la perspectiva de amenazas
// ──────────────────────────────────────────────
class ThreatResolverConcept : public EvalConcept {
public:
    std::string name()        const override { return "ThreatResolver"; }
    std::string description() const override {
        return "Detecta piezas amenazadas y penaliza posiciones con piezas colgantes";
    }
    ConceptScore evaluate(const Board& board) const override;

    // Parámetros configurables
    int hangingPiecePenalty{400};     // Penalización masiva por ignorar amenaza (Interruptor)
    int attackedUnsafePenalty{200};   // Penalización masiva por pieza en desventaja táctica
};

} // namespace SOME
