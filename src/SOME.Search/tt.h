#pragma once
// ============================================================
//  SOME.Search/tt.h
//  Tabla de Transposición
// ============================================================
#include "../SOME.Core/types.h"
#include <vector>
#include <atomic>

namespace SOME {

enum TTFlag : uint8_t { TT_NONE=0, TT_EXACT=1, TT_LOWER=2, TT_UPPER=3 };

struct TTEntry {
    uint64_t key{0};
    Move     bestMove{};
    Score    score{0};
    int8_t   depth{0};
    TTFlag   flag{TT_NONE};
    uint8_t  age{0};
};

class TranspositionTable {
public:
    explicit TranspositionTable(size_t sizeMB = 32);

    void resize(size_t sizeMB);
    void clear();
    void incrementAge();

    bool  probe(uint64_t key, int depth, Score alpha, Score beta,
                Score& score, Move& bestMove) const;
    void  store(uint64_t key, Move bestMove, Score score,
                int depth, TTFlag flag);

    // Estadísticas
    int hashfull() const; // Promedio de relleno en permil (‰)

private:
    std::vector<TTEntry> m_table;
    size_t               m_mask{0};
    uint8_t              m_age{0};
};

} // namespace SOME
