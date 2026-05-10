// ============================================================
//  SOME.UCI/uci.cpp
//  Protocolo UCI completo para Arena y otras GUIs
// ============================================================

#include "uci.h"
#include "logger.h"
#include "som_reporter.h"
#include "../SOME.MoveGen/movegen.h"
#include "../SOME.MoveGen/perft.h"
#include "../SOME.MoveGen/attacks.h"
#include "../SOME.Evaluation/threat_resolver.h"
#include "../SOME.Evaluation/phase_manager.h"
#include "../SOME.Evaluation/tactical_ordo.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <cassert>
#include <thread>
#include <chrono>

namespace SOME {

std::mutex coutMutex;

// ──────────────────────────────────────────────
// Utilidades de parsing
// ──────────────────────────────────────────────
static Move parseMoveUCI(const Board& board, const std::string& str) {
    if (str.size() < 4) return NULL_MOVE;
 
    int f1 = str[0] - 'a';
    int r1 = str[1] - '1';
    int f2 = str[2] - 'a';
    int r2 = str[3] - '1';
 
    if (f1 < 0 || f1 > 7 || r1 < 0 || r1 > 7 || f2 < 0 || f2 > 7 || r2 < 0 || r2 > 7)
        return NULL_MOVE;
 
    Square from = makeSquare(File(f1), Rank(r1));
    Square to   = makeSquare(File(f2), Rank(r2));
 
    // Encontrar el movimiento correspondiente en la lista legal (incluyendo banderas de captura/enroque)
    MoveList moves = MoveGen::generateLegalMoves(board);
    for (int i = 0; i < moves.count; ++i) {
        Move m = moves.moves[i];
        if (m.from() == from && m.to() == to) {
            // Verificar promoción si existe
            if (str.size() >= 5 && m.isPromotion()) {
                char pc = str[4];
                PieceType pt = m.promoType();
                if ((pc == 'q' && pt == QUEEN)  ||
                    (pc == 'r' && pt == ROOK)   ||
                    (pc == 'b' && pt == BISHOP) ||
                    (pc == 'n' && pt == KNIGHT))
                    return m;
                continue;
            }
            if (!m.isPromotion()) return m;
        }
    }
 
    return NULL_MOVE;
}

// ──────────────────────────────────────────────
// Constructor
// ──────────────────────────────────────────────
UCIEngine::UCIEngine() {
    m_board.setStartPos();

    // Configurar callback de info
    m_engine.setInfoCallback([this](const SearchInfo& info) {
        sendInfo(info);
    });
}
 
UCIEngine::~UCIEngine() {
    handleStop();
}

// ──────────────────────────────────────────────
// Loop Principal UCI
// ──────────────────────────────────────────────
void UCIEngine::run() {
    std::string line;
    while (std::getline(std::cin, line)) {
        // Eliminar \r si viene de Windows
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        SOME_LOG_DEBUG("< " + line);

        std::istringstream iss(line);
        std::string token;
        iss >> token;

        if      (token == "uci")         handleUCI();
        else if (token == "isready")     handleIsReady();
        else if (token == "ucinewgame")  handleUCINewGame();
        else if (token == "position")    handlePosition(line);
        else if (token == "go")          handleGo(line);
        else if (token == "stop")        handleStop();
        else if (token == "quit")        { handleQuit(); return; }
        else if (token == "setoption")   handleSetOption(line);
        // Comandos de debug/diagnóstico (no estándar UCI)
        else if (token == "perft")       handlePerft(line);
        else if (token == "d")           handleDisplay();
        else if (token == "eval")        handleEval();
        else if (token == "evaldetail")  handleEvalDetailed();
    }
}

// ──────────────────────────────────────────────
// UCI Handlers
// ──────────────────────────────────────────────
void UCIEngine::handleUCI() {
    std::lock_guard<std::mutex> lock(coutMutex);
    std::cout << "id name SOME v1.0 (Ordo Magnus Engine)\n";
    std::cout << "id author Sistema Ordo Magnus\n";
    std::cout << "\n";

    // Opciones UCI
    std::cout << "option name Hash type spin default 32 min 1 max 4096\n";
    std::cout << "option name Threads type spin default 1 min 1 max 1\n";
    std::cout << "option name StrategicLog type check default false\n";
    std::cout << "option name LogFile type string default \"\"\n";

    // Pesos de conceptos Ordo Magnus (configurables desde Arena)
    std::cout << "option name Weight_Material type spin default 100 min 0 max 200\n";
    std::cout << "option name Weight_PieceSquare type spin default 100 min 0 max 200\n";
    std::cout << "option name Weight_ControlCentro type spin default 100 min 0 max 200\n";
    // ── Fase 2: Módulos SOM ──
    std::cout << "option name Weight_ThreatResolver type spin default 100 min 0 max 200\n";
    std::cout << "option name Weight_PhaseManager type spin default 100 min 0 max 200\n";
    std::cout << "option name Weight_OrdenLogico type spin default 100 min 0 max 200\n";
    std::cout << "option name Weight_TacticalOrdo type spin default 100 min 0 max 200\n";
    // Control individual de cada concepto
    std::cout << "option name Enable_ThreatResolver type check default true\n";
    std::cout << "option name Enable_PhaseManager type check default true\n";
    std::cout << "option name Enable_OrdenLogico type check default true\n";
    std::cout << "option name Enable_TacticalOrdo type check default true\n";
    // Parámetros SOM afinables
    std::cout << "option name SOM_HangingPenalty type spin default 400 min 0 max 1000\n";
    std::cout << "option name SOM_CastledBonus type spin default 60 min 0 max 150\n";
    std::cout << "option name SOM_PawnSafetyPenalty type spin default 120 min 0 max 200\n";

    std::cout << "uciok" << std::endl;
}

void UCIEngine::handleIsReady() {
    std::lock_guard<std::mutex> lock(coutMutex);
    std::cout << "readyok" << std::endl;
}

void UCIEngine::handleUCINewGame() {
    handleStop();
    m_board.setStartPos();
    m_engine.tt().clear();
}

void UCIEngine::handlePosition(const std::string& line) {
    std::istringstream iss(line);
    std::string token;
    iss >> token; // "position"

    iss >> token; // "startpos" or "fen"

    if (token == "startpos") {
        m_board.setStartPos();
        m_engine.tt().clear();
        // Do NOT consume the next token here - we read "moves" below
    } else if (token == "fen") {
        m_engine.tt().clear();
        std::string fenParts;
        while (iss >> token && token != "moves") {
            if (!fenParts.empty()) fenParts += ' ';
            fenParts += token;
        }
        m_board.setFen(fenParts);
        // token may now equal "moves"
    }

    // Advance to "moves" keyword if not already there
    if (token != "moves") {
        if (!(iss >> token) || token != "moves")
            return;
    }

    // Apply every move in the list
    while (iss >> token) {
        Move m = parseMoveUCI(m_board, token);
        if (!m.isNull()) {
            m_board.applyMove(m);
        } else {
            SOME_LOG_DEBUG("UCI ERROR: No se pudo parsear o jugada ilegal detectada: " + token);
            // CRÍTICO: Si falla una jugada en la cadena UCI, debemos abortar el procesamiento
            // del resto de la cadena. Si continuamos, aplicaremos movimientos posteriores sobre
            // un tablero desincronizado y el motor verá "fantasmas" que no están en la interfaz gráfica.
            break;
        }
    }
}

void UCIEngine::handleGo(const std::string& line) {
    m_engine.stop();
    if (m_searchThread.joinable()) {
        m_searchThread.join();
    }

    SearchParams params;
    std::istringstream iss(line);
    std::string token;
    iss >> token; // "go"

    while (iss >> token) {
        if      (token == "ponder")      params.ponder  = true;
        else if (token == "infinite")    params.infinite = true;
        else if (token == "wtime")       iss >> params.wtime;
        else if (token == "btime")       iss >> params.btime;
        else if (token == "winc")        iss >> params.winc;
        else if (token == "binc")        iss >> params.binc;
        else if (token == "movestogo")   iss >> params.movestogo;
        else if (token == "depth")       iss >> params.maxDepth;
        else if (token == "movetime")    iss >> params.movetime;
    }

    m_searching = true;
    m_searchThread = std::thread([this, params]() {
        Board boardCopy = m_board;
        Move best = m_engine.search(boardCopy, params);
        sendBestMove(best);
        m_searching = false;
    });
}

void UCIEngine::handleStop() {
    m_engine.stop();
    if (m_searchThread.joinable()) {
        m_searchThread.join();
    }
    m_searching = false;
}

void UCIEngine::handleQuit() {
    handleStop();
}

void UCIEngine::handleSetOption(const std::string& line) {
    std::istringstream iss(line);
    std::string token, name, value;

    iss >> token; // "setoption"
    iss >> token; // "name"
    iss >> name;

    // Nombre puede tener múltiples palabras
    while (iss >> token && token != "value") name += ' ' + token;
    iss >> value;

    if (name == "Hash") {
        int mb = std::stoi(value);
        m_engine.tt().resize(mb);
    } else if (name == "StrategicLog") {
        m_strategicLog = (value == "true");
        Logger::instance().setStrategicLog(m_strategicLog);
    } else if (name == "LogFile" && !value.empty() && value != "\"\"") {
        Logger::instance().setFile(value);
        Logger::instance().setEnabled(true);
    }
    // ── Pesos de conceptos (Fase 1 + Fase 2) ──
    else if (name == "Weight_Material") {
        m_engine.evaluator().setConceptWeight("Material",      std::stof(value) / 100.0f);
    } else if (name == "Weight_PieceSquare") {
        m_engine.evaluator().setConceptWeight("PieceSquare",   std::stof(value) / 100.0f);
    } else if (name == "Weight_ControlCentro") {
        m_engine.evaluator().setConceptWeight("ControlCentro", std::stof(value) / 100.0f);
    } else if (name == "Weight_ThreatResolver") {
        m_engine.evaluator().setConceptWeight("ThreatResolver",std::stof(value) / 100.0f);
    } else if (name == "Weight_PhaseManager") {
        m_engine.evaluator().setConceptWeight("PhaseManager",  std::stof(value) / 100.0f);
    } else if (name == "Weight_OrdenLogico") {
        m_engine.evaluator().setConceptWeight("OrdenLogico",   std::stof(value) / 100.0f);
    } else if (name == "Weight_TacticalOrdo") {
        m_engine.evaluator().setConceptWeight("TacticalOrdo",  std::stof(value) / 100.0f);
    }
    // ── Activación/desactivación de conceptos SOM ──
    else if (name == "Enable_ThreatResolver") {
        m_engine.evaluator().enableConcept("ThreatResolver", value == "true");
    } else if (name == "Enable_PhaseManager") {
        m_engine.evaluator().enableConcept("PhaseManager", value == "true");
    } else if (name == "Enable_OrdenLogico") {
        m_engine.evaluator().enableConcept("OrdenLogico", value == "true");
    } else if (name == "Enable_TacticalOrdo") {
        m_engine.evaluator().enableConcept("TacticalOrdo", value == "true");
    }
    // ── Parámetros SOM afinables directamente ──
    else if (name == "SOM_HangingPenalty") {
        if (auto* c = dynamic_cast<ThreatResolverConcept*>(
                m_engine.evaluator().getConcept("ThreatResolver")))
            c->hangingPiecePenalty = std::stoi(value);
    } else if (name == "SOM_CastledBonus") {
        if (auto* c = dynamic_cast<PhaseManagerConcept*>(
                m_engine.evaluator().getConcept("PhaseManager")))
            c->castledVsUncastledBonus = std::stoi(value);
    } else if (name == "SOM_PawnSafetyPenalty") {
        if (auto* c = dynamic_cast<TacticalOrdoConcept*>(
                m_engine.evaluator().getConcept("TacticalOrdo")))
            c->pawnSafetyPenalty = std::stoi(value);
    }
}


// ──────────────────────────────────────────────
// Envío de resultados
// ──────────────────────────────────────────────
void UCIEngine::sendInfo(const SearchInfo& info) {
    std::ostringstream oss;
    oss << "info";
    oss << " depth "    << info.depth;
    oss << " seldepth " << info.seldepth;

    if (info.scoreMate) oss << " score mate " << info.mateIn;
    else                oss << " score cp "   << info.score;

    double sec = info.timeMs / 1000.0;
    uint64_t nps = sec > 0 ? (uint64_t)(info.nodes / sec) : 0;
    oss << " nodes "    << info.nodes;
    oss << " nps "      << nps;
    oss << " hashfull " << info.hashfull;
    oss << " time "     << (int)info.timeMs;

    if (!info.pv.empty()) {
        oss << " pv " << info.pvString();
    }

    {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cout << oss.str() << std::endl;
    }
    SOME_LOG_DEBUG("> " + oss.str());
}

void UCIEngine::sendBestMove(Move m) {
    {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cout << "bestmove " << moveToUCI(m) << std::endl;
    }
    SOME_LOG_DEBUG("> bestmove " + moveToUCI(m));
}

// ──────────────────────────────────────────────
// Comandos de Debug (no-UCI, para desarrollo)
// ──────────────────────────────────────────────
void UCIEngine::handlePerft(const std::string& line) {
    std::istringstream iss(line);
    std::string token;
    iss >> token; // "perft"

    int depth = 5;
    if (iss >> token) depth = std::stoi(token);

    std::cout << "PERFT depth=" << depth << "\n";
    Perft::perftDivide(m_board, depth);
}

void UCIEngine::handleDisplay() {
    m_board.print();
}

void UCIEngine::handleEval() {
    Score s = m_engine.evaluator().evaluate(m_board);
    std::cout << "Evaluación: " << s << " cp\n";
    std::cout << "(Positivo = mejor para " << (m_board.sideToMove() == WHITE ? "Blancas" : "Negras") << ")\n";
}

void UCIEngine::handleEvalDetailed() {
    EvalBreakdown breakdown = m_engine.evaluator().evaluateDetailed(m_board);
    std::cout << breakdown.toString();
}

} // namespace SOME
