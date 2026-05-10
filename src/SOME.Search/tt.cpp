// SOME.Search/tt.cpp
#include "tt.h"
#include <cstring>
#include <algorithm>

namespace SOME {

TranspositionTable::TranspositionTable(size_t sizeMB) {
    resize(sizeMB);
}

void TranspositionTable::resize(size_t sizeMB) {
    size_t numEntries = (sizeMB * 1024 * 1024) / sizeof(TTEntry);
    // Redondear a la potencia de 2 más cercana hacia abajo
    size_t pow2 = 1;
    while (pow2 * 2 <= numEntries) pow2 *= 2;
    m_table.assign(pow2, TTEntry{});
    m_mask = pow2 - 1;
}

void TranspositionTable::clear() {
    std::fill(m_table.begin(), m_table.end(), TTEntry{});
    m_age = 0;
}

void TranspositionTable::incrementAge() { ++m_age; }

bool TranspositionTable::probe(uint64_t key, int depth, Score alpha, Score beta,
                                Score& score, Move& bestMove) const {
    const TTEntry& entry = m_table[key & m_mask];
    if (entry.key != key) return false;

    bestMove = entry.bestMove;

    if (entry.depth >= depth) {
        Score s = entry.score;
        // Ajustar scores de mate por la distancia a la raíz
        if (s >= MATE_SCORE - 500) s -= 0; // simplificado
        if (s <= -MATE_SCORE + 500) s += 0;

        if (entry.flag == TT_EXACT) { score = s; return true; }
        if (entry.flag == TT_LOWER && s >= beta)  { score = s; return true; }
        if (entry.flag == TT_UPPER && s <= alpha) { score = s; return true; }
    }
    return false;
}

void TranspositionTable::store(uint64_t key, Move bestMove, Score score,
                                int depth, TTFlag flag) {
    TTEntry& entry = m_table[key & m_mask];
    // Reemplazar si es más profundo, o si es una entrada antigua, o si el key coincide
    if (entry.key == key || entry.depth <= depth || entry.age != m_age) {
        entry.key      = key;
        entry.bestMove = bestMove;
        entry.score    = score;
        entry.depth    = (int8_t)std::min(depth, 127);
        entry.flag     = flag;
        entry.age      = m_age;
    }
}

int TranspositionTable::hashfull() const {
    // Muestreo de los primeros 1000 entries
    int used = 0;
    size_t sample = std::min(m_table.size(), size_t(1000));
    for (size_t i = 0; i < sample; ++i)
        if (m_table[i].key != 0 && m_table[i].age == m_age) ++used;
    return (int)(used * 1000 / sample);
}

} // namespace SOME
