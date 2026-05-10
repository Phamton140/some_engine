// ============================================================
//  tests/perft_tests.cpp
//  Runner standalone para la suite de pruebas PERFT
// ============================================================

#include "../src/SOME.MoveGen/attacks.h"
#include "../src/SOME.MoveGen/perft.h"
#include <iostream>

int main() {
    std::cout << "Inicializando tablas de ataque...\n";
    SOME::Attacks::init();

    bool passed = SOME::Perft::runSuite(true);

    return passed ? 0 : 1;
}
