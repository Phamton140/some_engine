#pragma once
// ============================================================
//  SOME.Evaluation/som_scorer.h
//  Clasificador SOM + Jerarquía de Ordenamiento de 8 Niveles
//
//  En ausencia de amenazas, el motor prioriza:
//   1. Peones e/d  (Centro - Nivel 1)
//   2. Caballos
//   3. Alfiles
//   4. Rey         (Enroque - cambio de fase)
//   5. Peones c/f  (solo si son legítimos)
//   6. Dama
//   7. Torres
//   8. Peones a/b/g/h (solo si ganan tempo: defienden o atacan pieza)
// ============================================================

#include "eval_concept.h"
#include "game_context.h"
#include "../SOME.Core/types.h"
#include <string>

namespace SOME {

// ──────────────────────────────────────────────
// Resultado de clasificación SOM de un movimiento
// ──────────────────────────────────────────────
struct SOMClassification {
    SOMLabel label{SOMLabel::GENERAL};
    int      hierarchy{8};       // Nivel en la jerarquía (1=máximo, 8=mínimo)
    int      orderingBonus{0};   // Bonus de Move Ordering (se suma al score)
    Score    evalBonus{0};       // Bonus de evaluación estática
    bool     isLegalByTempo{true}; // Para peones laterales: false = movimiento descartable
};

// ──────────────────────────────────────────────
// Scorer SOM (estático - sin estado)
// ──────────────────────────────────────────────
class SOMScorer {
public:
    // Clasifica un movimiento según la jerarquía SOM completa
    static SOMClassification classify(const Board& board,
                                       Move m,
                                       const GameContext& ctx);

    // Score de Move Ordering integrado (amenaza + jerarquía SOM)
    // Devuelve bonus total a añadir al score base del movimiento
    static int orderingScore(const Board& board,
                              Move m,
                              const GameContext& ctx);

    // ── Detección de tempo para peones laterales ──
    // Un peón lateral gana tempo si ataca o defiende una pieza
    static bool lateralPawnGainsTempo(const Board& board, Move m);

    // ── Etiquetas de concepto SOM ──
    // Centro: e4,d4,e5,d5
    static bool isCenterOccupation(Move m, Color us);

    // Desarrollo: pieza (no peón) que sale de casilla inicial por primera vez
    static bool isDevelopment(const Board& board, Move m, Color us);

    // Espacio: peón ya en el centro que avanza (e4→e5, d4→d5)
    static bool isSpaceGain(Move m, Color us);

    // Tiempo: mueve atacando pieza rival o ganando un tempo concreto
    static bool gainsTempoAgainst(const Board& board, Move m, Color us);

    // ── Bases de Move Ordering por nivel ──
    static constexpr int MO_BASE[9] = {
        0,              // índice 0 no usado
        3'000'000,      // Nivel 1: Peones e/d
        2'600'000,      // Nivel 2: Caballos
        2'400'000,      // Nivel 3: Alfiles
        2'200'000,      // Nivel 4: Rey (enroque)
        1'800'000,      // Nivel 5: Peones c/f
        1'400'000,      // Nivel 6: Dama
        1'000'000,      // Nivel 7: Torres
          200'000,      // Nivel 8: Peones a/b/g/h (con tempo)
    };

    // Penalización para peones laterales SIN tempo
    static constexpr int MO_LATERAL_NO_TEMPO = -2'000'000;
};

} // namespace SOME
