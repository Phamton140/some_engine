// ============================================================
//  SOME.MoveGen/perft.cpp
//  Implementación de PERFT
// ============================================================

#include "perft.h"
#include "movegen.h"
#include "../SOME.UCI/logger.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>

namespace SOME {
namespace Perft {

// ──────────────────────────────────────────────
// PERFT recursivo simple
// ──────────────────────────────────────────────
uint64_t perft(Board& board, int depth) {
    if (depth == 0) return 1;
    if (depth == 1) {
        // Optimización: en profundidad 1, contar directamente
        return (uint64_t)MoveGen::generateLegalMoves(board).count;
    }

    MoveList moves = MoveGen::generateLegalMoves(board);
    uint64_t nodes = 0;

    for (int i = 0; i < moves.count; ++i) {
        board.applyMove(moves.moves[i]);
        nodes += perft(board, depth - 1);
        board.undoMove(moves.moves[i]);
    }
    return nodes;
}

// ──────────────────────────────────────────────
// PERFT Dividido (split por movimiento raíz)
// ──────────────────────────────────────────────
void perftDivide(Board& board, int depth) {
    MoveList moves = MoveGen::generateLegalMoves(board);
    uint64_t total = 0;

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < moves.count; ++i) {
        Move m = moves.moves[i];
        board.applyMove(m);
        uint64_t nodes = perft(board, depth - 1);
        board.undoMove(m);

        std::cout << moveToUCI(m) << ": " << nodes << "\n";
        total += nodes;
    }

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();

    std::cout << "\nTotal nodes: " << total << "\n";
    std::cout << "Time: " << std::fixed << std::setprecision(1) << ms << " ms";
    if (ms > 0)
        std::cout << " (" << (uint64_t)(total / (ms / 1000.0)) << " nps)";
    std::cout << "\n";
}

// ──────────────────────────────────────────────
// Suite de Pruebas PERFT estándar
// ──────────────────────────────────────────────
// Valores de referencia tomados de chessprogramming.org
static const std::vector<PerftSuite> SUITE = {
    // Posición inicial
    { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 1, 20,        "Inicial D1" },
    { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 2, 400,       "Inicial D2" },
    { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 3, 8902,      "Inicial D3" },
    { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281,    "Inicial D4" },
    { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 5, 4865609,   "Inicial D5" },

    // Pos 2: Kiwipete (muchos casos especiales)
    { "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 1, 48,      "Kiwipete D1" },
    { "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2, 2039,    "Kiwipete D2" },
    { "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862,   "Kiwipete D3" },
    { "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 4, 4085603, "Kiwipete D4" },

    // Pos 3: Fin de partida con peones
    { "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 1, 14,    "Pos3 D1" },
    { "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 2, 191,   "Pos3 D2" },
    { "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 3, 2812,  "Pos3 D3" },
    { "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4, 43238, "Pos3 D4" },

    // Pos 4: Posición con muchos enroques y en passant
    { "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 1, 6,      "Pos4 D1" },
    { "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 2, 264,    "Pos4 D2" },
    { "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 3, 9467,   "Pos4 D3" },

    // Pos 5: Posición compleja
    { "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 1, 44,      "Pos5 D1" },
    { "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 2, 1486,    "Pos5 D2" },
    { "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3, 62379,   "Pos5 D3" },
};

bool runSuite(bool verbose) {
    int passed = 0, failed = 0;

    std::cout << "\n╔══════════════════════════════════════════════╗\n";
    std::cout << "║       SOME - Suite de Pruebas PERFT          ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";

    for (const auto& test : SUITE) {
        Board board;
        board.setFen(test.fen);

        auto start = std::chrono::high_resolution_clock::now();
        uint64_t got = perft(board, test.depth);
        auto end = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();

        bool ok = (got == test.expected);
        if (ok) ++passed; else ++failed;

        if (verbose || !ok) {
            std::cout << (ok ? "  ✓" : "  ✗")
                      << " [" << test.name << "]"
                      << "  got=" << got
                      << "  expected=" << test.expected;
            if (!ok) std::cout << "  <-- FALLO";
            std::cout << "  (" << std::fixed << std::setprecision(1) << ms << "ms)\n";
        }
    }

    std::cout << "\nResultados: " << passed << " / " << (passed + failed)
              << " pruebas superadas.\n\n";

    return failed == 0;
}

} // namespace Perft
} // namespace SOME
