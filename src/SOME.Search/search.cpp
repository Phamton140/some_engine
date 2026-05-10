// ============================================================
//  SOME.Search/search.cpp
//  Negamax + Alfa-Beta + Iterative Deepening
// ============================================================

#include "search.h"
#include "../SOME.MoveGen/movegen.h"
#include "../SOME.UCI/logger.h"
#include "../SOME.UCI/som_reporter.h"
#include "../SOME.Evaluation/game_context.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <thread>
 
namespace SOME {

// ──────────────────────────────────────────────
// Constructor
// ──────────────────────────────────────────────
SearchEngine::SearchEngine()
    : m_tt(32) {
}

// ──────────────────────────────────────────────
// Gestión de Tiempo
// ──────────────────────────────────────────────
void SearchEngine::calcTimeLimit(const Board& board, const SearchParams& params) {
    if (params.movetime > 0) {
        m_timeLimitMs = params.movetime - 50; // Margen de seguridad
        return;
    }
    if (params.infinite) {
        m_timeLimitMs = 0; // Sin límite
        return;
    }

    int myTime = (board.sideToMove() == WHITE) ? params.wtime : params.btime;
    int myInc  = (board.sideToMove() == WHITE) ? params.winc  : params.binc;

    if (myTime <= 0) {
        m_timeLimitMs = 1000; // Fallback
        return;
    }

    int moves = params.movestogo > 0 ? params.movestogo : 30; // Más agresivo si no hay movestogo
    
    // Modo Pánico Blitz (Menos de 15 segundos)
    if (myTime < 15000) {
        if (myTime < 2000) {
            m_timeLimitMs = std::max(10, myTime / 20); // Extremo pánico
        } else {
            m_timeLimitMs = std::max(50, myTime / 25); // Muy rápido
        }
        return;
    }

    // Tiempo base + incremento, con margen de seguridad
    m_timeLimitMs = (myTime / moves) + (myInc * 3 / 4);
    
    // Nunca usar más del 50% del tiempo restante en un solo movimiento
    m_timeLimitMs = std::min(m_timeLimitMs, myTime / 2);
    
    // Margen de seguridad de 50ms
    if (m_timeLimitMs > 100) m_timeLimitMs -= 50;
}

double SearchEngine::elapsedMs() const {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(now - m_startTime).count();
}

bool SearchEngine::shouldStop() {
    // Verificación atómica del flag de parada de Arena
    if (m_stop.load()) throw SearchAbortedException();
    
    // Polling cada 2048 nodos como solicitó el usuario
    if ((m_nodes % 2048) == 0) {
        if (m_timeLimitMs > 0 && elapsedMs() >= m_timeLimitMs) {
            m_stop.store(true);
            throw SearchAbortedException();
        }
    }
    return false;
}

// ──────────────────────────────────────────────
// Búsqueda Principal con Iterative Deepening
// ──────────────────────────────────────────────
Move SearchEngine::search(Board& board, const SearchParams& params) {
    m_stop.store(false);
    m_nodes = 0;
    m_seldepth = 0;

    // Preservar una copia limpia de la raíz.
    // Esto es CRÍTICO: Si se lanza SearchAbortedException durante negamax, 
    // el stack se desenrolla sin llamar a board.undoMove(), dejando 'board' en un estado corrupto.
    Board rootBoard = board;
    m_startTime = std::chrono::steady_clock::now();
    m_killers   = KillerMoves{};
    m_history.clear();
    m_tt.incrementAge();

    Move lastCompletedBestMove = NULL_MOVE;

    calcTimeLimit(board, params);
  
    // Fallback: primera jugada legal por si acaso
    MoveList rootMoves = MoveGen::generateLegalMoves(rootBoard);
    if (rootMoves.count > 0) lastCompletedBestMove = rootMoves.moves[0];
    // Reset PV table for a fresh search
    std::fill(&m_pvTable[0][0], &m_pvTable[0][0] + MAX_PLY * MAX_PLY, NULL_MOVE);
    m_pvLength[0] = 0;

    try {
        for (int depth = 1; depth <= params.maxDepth; ++depth) {
            // Verificación del 50% ANTES de empezar una nueva profundidad
            if (m_timeLimitMs > 0 && elapsedMs() > (m_timeLimitMs * 0.50)) {
                break; 
            }
 
            m_pvLength[0] = 0;
            Score score = negamax(board, depth, 0, -INF, INF, true);
            
            // Si llegamos aquí, la profundidad se completó al 100%
            // Si la PV está disponible, actualizar la mejor jugada
            if (m_pvLength[0] > 0) {
                lastCompletedBestMove = m_pvTable[0][0];
            }
 
            // Construir PV String para info
            std::string pvStr;
            for (int i = 0; i < m_pvLength[0]; ++i) pvStr += moveToUCI(m_pvTable[0][i]) + " ";
 
            std::cout << "info depth " << depth << " score cp " << score << " nodes " << m_nodes << " pv " << pvStr << std::endl << std::flush;
            
            if (isMateScore(score)) break;
        }
    } catch (const SearchAbortedException&) {
        // La búsqueda fue abortada por stop o tiempo agotado
    }
 
    // Si la jugada encontrada no es pseudo‑legal (usando el tablero raíz no corrupto),
    // usar la primera jugada legal del tablero raíz.
    if (!rootBoard.isPseudoLegal(lastCompletedBestMove)) {
        MoveList finalRootMoves = MoveGen::generateLegalMoves(rootBoard);
        if (!finalRootMoves.empty())
            lastCompletedBestMove = finalRootMoves.moves[0];
    }

    return lastCompletedBestMove;
}

// ──────────────────────────────────────────────
// Negamax con Poda Alfa-Beta
// ──────────────────────────────────────────────
Score SearchEngine::negamax(Board& board, int depth, int ply, Score alpha, Score beta, bool isPvNode) {
    ++m_nodes;
    if (ply > m_seldepth) m_seldepth = ply;
    m_pvLength[ply] = 0;

    // ── Polling de nodos: Cada 512 nodos revisamos stop y tiempo ──
    if ((m_nodes & 511) == 0) {
        shouldStop();
        std::this_thread::yield();
    }

    // ── Detección de tablas (repetición y 50 movimientos) ──
    if (ply > 0 && board.isDraw()) return DRAW_SCORE;

    // Pre-detectar amenaza (DESACTIVADO PARA DIAGNÓSTICO)
    // auto threat = ThreatAnalyzer::detectThreat(board, us);
 
    // Pre-detectar V2 del Oponente (DESACTIVADO PARA DIAGNÓSTICO)
    // OpponentV2 oppV2;

    // ── Quiescence Search en las hojas ──
    if (depth <= 0) return quiescence(board, ply, alpha, beta);

    // ── Consulta a la Tabla de Transposición ──
    Score ttScore{};
    Move ttMove = NULL_MOVE;
    if (m_tt.probe(board.hash(), depth, alpha, beta, ttScore, ttMove)) {
        if (!isPvNode) return ttScore;
    }
 
    // Seguridad: solo usar ttMove si es pseudo-legal
    if (ttMove != NULL_MOVE && !board.isPseudoLegal(ttMove)) {
        ttMove = NULL_MOVE;
    } // ── Detección de jaque mate / tablas sin movimientos ──
    MoveList moves = MoveGen::generateLegalMoves(board);
    if (moves.empty()) {
        if (board.isInCheck()) return -mateIn(ply); // Jaque mate
        return DRAW_SCORE;                           // Ahogado
    }

    // ── Null Move Pruning ──
    if (!isPvNode && !board.isInCheck() && depth >= 3) {
        board.applyNullMove();
        Score nullScore = -negamax(board, depth - 3, ply + 1, -beta, -beta + 1, false);
        board.undoNullMove();
        if (nullScore >= beta) return beta;
    }

    // ── Ordenar movimientos ──
    scoreMoves(moves, board, ttMove, ply, m_killers, m_history);

    Move  bestMove{};
    Score bestScore = -INF;
    TTFlag ttFlag   = TT_UPPER;
    int    moveCount = 0;

    for (int i = 0; i < moves.count; ++i) {
        if ((m_nodes & 1023) == 0) {
            shouldStop();
            std::this_thread::yield();
        }
        
        Move m = pickBest(moves, i);

        // ── HARD CLAMP: Podar movimientos con penalización crítica (Turno 1) ──
        if (m.score() <= -4'000'000) continue;

        ++moveCount;

        board.applyMove(m);

        Score score;
        // PVS: búsqueda completa para el primer movimiento, ventana nula para el resto
        if (moveCount == 1 || !isPvNode) {
            score = -negamax(board, depth - 1, ply + 1, -beta, -alpha, isPvNode);
        } else {
            score = -negamax(board, depth - 1, ply + 1, -alpha - 1, -alpha, false);
            if (score > alpha && score < beta) {
                score = -negamax(board, depth - 1, ply + 1, -beta, -alpha, true);
            }
        }

        board.undoMove(m);

        // Eliminado: La excepción ya maneja la parada instantánea
        // if (shouldStop()) return 0;

        if (score > bestScore) {
            bestScore = score;
            bestMove  = m;

            if (score > alpha) {
                alpha   = score;
                ttFlag  = TT_EXACT;

                // Actualizar PV Table de forma ultra-rápida y SEGURA
                if (ply < MAX_PLY - 1) {
                    m_pvTable[ply][0] = m;
                    int copyLen = std::min(m_pvLength[ply + 1], MAX_PLY - 1);
                    if (copyLen > 0) {
                        std::memcpy(&m_pvTable[ply][1], &m_pvTable[ply + 1][0], copyLen * sizeof(Move));
                    }
                    m_pvLength[ply] = std::min(1 + copyLen, MAX_PLY - 1);
                }

                if (score >= beta) {
                    // Poda Beta (corte)
                    ttFlag = TT_LOWER;

                    // Actualizar heurísticas para movimientos silenciosos
                    if (!m.isCapture() && !m.isPromotion()) {
                        m_killers.store(m, ply);
                        int bonus = depth * depth;
                        m_history.update(board.sideToMove(), m, bonus);
                        // Reducir historial de movimientos que no causaron corte
                        for (int j = 0; j < i; ++j) {
                            Move prev = moves.moves[j];
                            if (!prev.isCapture() && !prev.isPromotion())
                                m_history.update(board.sideToMove(), prev, -bonus);
                        }
                    }
                    break;
                }
            }
        }
    }

    // ── Guardar en TT ──
    m_tt.store(board.hash(), bestMove, bestScore, depth, ttFlag);

    return bestScore;
}

// ──────────────────────────────────────────────
// Quiescence Search
// ──────────────────────────────────────────────
Score SearchEngine::quiescence(Board& board, int ply, Score alpha, Score beta) {
    ++m_nodes;
    if ((m_nodes & 1023) == 0) {
        shouldStop();
        std::this_thread::yield();
    }

    // Stand-pat: evaluación estática
    Score standPat = m_evaluator.evaluate(board);
    if (standPat >= beta) return beta;
    if (standPat > alpha) alpha = standPat;

    if (ply >= MAX_PLY - 1) return standPat;

    // Solo capturas y promociones
    MoveList captures = MoveGen::generateCaptures(board);
    scoreMoves(captures, board, Move{}, ply, m_killers, m_history);

    for (int i = 0; i < captures.count; ++i) {
        Move m = pickBest(captures, i);

        // Delta pruning: si incluso la mejor captura posible no puede mejorar alpha
        // (simplificado, sin SEE)
        if (standPat + 900 + 50 < alpha) break;

        board.applyMove(m);
        std::vector<Move> dummy;
        Score score = -quiescence(board, ply + 1, -beta, -alpha);
        board.undoMove(m);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    return alpha;
}

} // namespace SOME
