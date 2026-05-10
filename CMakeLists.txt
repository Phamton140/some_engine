cmake_minimum_required(VERSION 3.20)
project(SOME VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ──────────────────────────────────────────────
# Compiler Flags
# ──────────────────────────────────────────────
if(MSVC)
    add_compile_options(/W4 /O2 /arch:AVX2)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -O3 -march=native -mbmi2)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++ -lpthread")
endif()

# ──────────────────────────────────────────────
# Source Files
# ──────────────────────────────────────────────
set(SOME_SOURCES
    src/main.cpp

    # Core
    src/SOME.Core/bitboard.cpp
    src/SOME.Core/board.cpp
    src/SOME.Core/zobrist.cpp

    # MoveGen
    src/SOME.MoveGen/attacks.cpp
    src/SOME.MoveGen/movegen.cpp
    src/SOME.MoveGen/perft.cpp

    # Search
    src/SOME.Search/search.cpp
    src/SOME.Search/moveorder.cpp
    src/SOME.Search/tt.cpp

    # Evaluation - Fase 1
    src/SOME.Evaluation/evaluator.cpp
    src/SOME.Evaluation/material.cpp
    src/SOME.Evaluation/center_control.cpp
    src/SOME.Evaluation/piece_square.cpp

    # Evaluation - Fase 2 (Sistema Ordo Magnus)
    src/SOME.Evaluation/threat_resolver.cpp
    src/SOME.Evaluation/phase_manager.cpp
    src/SOME.Evaluation/som_scorer.cpp
    src/SOME.Evaluation/tactical_ordo.cpp
    src/SOME.Evaluation/time_efficiency_filter.cpp

    # UCI
    src/SOME.UCI/uci.cpp
    src/SOME.UCI/logger.cpp
    src/SOME.UCI/som_reporter.cpp
)

# ──────────────────────────────────────────────
# Executable
# ──────────────────────────────────────────────
add_executable(SOME ${SOME_SOURCES})

target_include_directories(SOME PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# ──────────────────────────────────────────────
# PERFT Tests (optional target)
# ──────────────────────────────────────────────
add_executable(SOME_perft
    tests/perft_tests.cpp
    src/SOME.Core/bitboard.cpp
    src/SOME.Core/board.cpp
    src/SOME.Core/zobrist.cpp
    src/SOME.MoveGen/attacks.cpp
    src/SOME.MoveGen/movegen.cpp
    src/SOME.MoveGen/perft.cpp
    src/SOME.Evaluation/evaluator.cpp
    src/SOME.Evaluation/material.cpp
    src/SOME.Evaluation/center_control.cpp
    src/SOME.Evaluation/piece_square.cpp
    src/SOME.Evaluation/threat_resolver.cpp
    src/SOME.Evaluation/phase_manager.cpp
    src/SOME.Evaluation/som_scorer.cpp
    src/SOME.Evaluation/tactical_ordo.cpp
    src/SOME.UCI/logger.cpp
    src/SOME.UCI/som_reporter.cpp
)

target_include_directories(SOME_perft PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# ──────────────────────────────────────────────
# Install
# ──────────────────────────────────────────────
install(TARGETS SOME DESTINATION bin)
