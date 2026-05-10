#pragma once
#include "../SOME.Core/types.h"
#include "../SOME.Core/board.h"
#include "../SOME.Evaluation/evaluator.h"
#include "tt.h"
#include "moveorder.h"
#include <atomic>
#include <chrono>
#include <vector>
#include <functional>
#include <stdexcept>
 
namespace SOME {
 
class SearchAbortedException : public std::runtime_error {
public:
    SearchAbortedException() : std::runtime_error("Search aborted") {}
};

// ──────────────────────────────────────────────
// Parámetros de búsqueda (recibidos del UCI)
// ──────────────────────────────────────────────
struct SearchParams {
    int maxDepth{64};
    int movetime{0};      // ms
    int wtime{0}, btime{0};
    int winc{0}, binc{0};
    int movestogo{0};
    bool infinite{false};
    bool ponder{false};
    std::vector<Move> searchMoves;
};

// ──────────────────────────────────────────────
// Información de búsqueda (enviada al UCI)
// ──────────────────────────────────────────────
struct SearchInfo {
    int   depth{0};
    int   seldepth{0};
    Score score{0};
    bool  scoreMate{false};
    int   mateIn{0};
    uint64_t nodes{0};
    int   hashfull{0};
    double timeMs{0.0};
    std::vector<Move> pv;

    std::string pvString() const {
        std::string s;
        for (const Move& m : pv) s += moveToUCI(m) + ' ';
        return s;
    }
};

// ──────────────────────────────────────────────
// Motor de Búsqueda
// ──────────────────────────────────────────────
class SearchEngine {
public:
    SearchEngine();

    // ── Callback para enviar info al UCI ──
    using InfoCallback = std::function<void(const SearchInfo&)>;
    void setInfoCallback(InfoCallback cb) { m_infoCallback = cb; }

    // ── Búsqueda principal ──
    Move search(Board& board, const SearchParams& params);

    // ── Control de tiempo ──
    void stop() { m_stop.store(true); }
    bool shouldStop();
    bool isStopped() const { return m_stop.load(); }

    // ── Acceso al evaluador (para configurar Ordo Magnus) ──
    Evaluator& evaluator() { return m_evaluator; }

    // ── Tabla de transposición ──
    TranspositionTable& tt() { return m_tt; }

private:
    Evaluator           m_evaluator;
    TranspositionTable  m_tt;
    KillerMoves         m_killers;
    HistoryTable        m_history;
    InfoCallback        m_infoCallback;

    mutable std::atomic<bool>   m_stop{false};
    uint64_t            m_nodes{0};
    int                 m_seldepth{0};
    std::chrono::steady_clock::time_point m_startTime;
    int                 m_timeLimitMs{0};
 
    static constexpr int MAX_PLY = 128;
    Move m_pvTable[MAX_PLY][MAX_PLY];
    int  m_pvLength[MAX_PLY];

    // ── Algoritmos ──
    Score negamax(Board& board, int depth, int ply, Score alpha, Score beta, bool isPvNode);
    Score quiescence(Board& board, int ply, Score alpha, Score beta);

    // ── Gestión de tiempo ──
    void  calcTimeLimit(const Board& board, const SearchParams& params);
    double elapsedMs() const;
};

} // namespace SOME
