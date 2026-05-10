#pragma once
// ============================================================
//  SOME.UCI/uci.h
//  Implementación completa del protocolo UCI
// ============================================================

#include "../SOME.Search/search.h"
#include <string>
#include <thread>
#include <atomic>

namespace SOME {

class UCIEngine {
public:
    UCIEngine();
    ~UCIEngine();

    // ── Loop principal UCI ──
    void run();

private:
    // ── Handlers de comandos UCI ──
    void handleUCI();
    void handleIsReady();
    void handleUCINewGame();
    void handlePosition(const std::string& line);
    void handleGo(const std::string& line);
    void handleStop();
    void handleQuit();
 
    void sendBestMove(Move best);
    void handleSetOption(const std::string& line);

    // ── Comandos de debug ──
    void handlePerft(const std::string& line);
    void handleDisplay();
    void handleEval();
    void handleEvalDetailed();

    // ── Envío de info ──
    void sendInfo(const SearchInfo& info);

    // ── Estado ──
    Board        m_board;
    SearchEngine m_engine;
    std::thread  m_searchThread;
    std::atomic<bool> m_searching{false};

    // ── Opciones UCI ──
    int  m_hashSizeMB{32};
    bool m_strategicLog{false};
};

} // namespace SOME
