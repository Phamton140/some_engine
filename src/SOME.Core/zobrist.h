#pragma once
// ============================================================
//  SOME.Core/zobrist.h
//  Hashing Zobrist para la Tabla de Transposición
// ============================================================

#include "types.h"

namespace SOME {

namespace Zobrist {
    // Tablas de valores aleatorios
    extern uint64_t PIECE[13][64];    // [pieza][casilla]
    extern uint64_t CASTLING[16];     // derechos de enroque
    extern uint64_t EN_PASSANT[8];    // columna del peón al paso
    extern uint64_t SIDE_TO_MOVE;     // turno de negras

    void init();
} // namespace Zobrist

} // namespace SOME
