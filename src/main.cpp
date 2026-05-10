// ============================================================
//  main.cpp
//  Sistema Ordo Magnus Engine (SOME) - Punto de entrada
// ============================================================
#include "SOME.MoveGen/attacks.h"
#include "SOME.Core/board.h"
#include "SOME.MoveGen/movegen.h"
#include "SOME.MoveGen/perft.h"
#include "SOME.UCI/uci.h"
#include "SOME.UCI/logger.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    // ── Prevenir cuelgues en Arena/GUI (Desactivar buffering) ──
    setvbuf(stdin, NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IONBF, 0);

    // ── Inicialización del sistema ──
    SOME::Attacks::init();

    // ── Parsear argumentos de línea de comandos ──
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--log" && i + 1 < argc) {
            SOME::Logger::instance().setFile(argv[++i]);
            SOME::Logger::instance().setEnabled(true);
            SOME::Logger::instance().setLevel(SOME::LogLevel::DEBUG);
        }
        else if (arg == "--perft" && i + 2 < argc) {
            // Modo standalone PERFT
            std::string fen = argv[++i];
            int depth       = std::stoi(argv[++i]);
            SOME::Board board;
            if (fen == "startpos") board.setStartPos();
            else board.setFen(fen);
            SOME::Perft::perftDivide(board, depth);
            return 0;
        }
        else if (arg == "--suite") {
            // Ejecutar suite de pruebas PERFT
            bool ok = SOME::Perft::runSuite(true);
            return ok ? 0 : 1;
        }
        else if (arg == "--help") {
            std::cout << "SOME - Sistema Ordo Magnus Engine v1.0\n\n";
            std::cout << "Uso:\n";
            std::cout << "  SOME                          # Modo UCI (para Arena/GUI)\n";
            std::cout << "  SOME --suite                  # Ejecutar pruebas PERFT\n";
            std::cout << "  SOME --perft <fen|startpos> <depth>  # PERFT dividido\n";
            std::cout << "  SOME --log <archivo>          # Activar logging\n\n";
            std::cout << "Comandos UCI adicionales (debug):\n";
            std::cout << "  d             # Mostrar tablero actual\n";
            std::cout << "  eval          # Evaluación rápida\n";
            std::cout << "  evaldetail    # Desglose Ordo Magnus completo\n";
            std::cout << "  perft <n>     # PERFT dividido desde posición actual\n";
            return 0;
        }
    }

    // ── Modo UCI estándar ──
    SOME::UCIEngine engine;
    engine.run();

    return 0;
}
