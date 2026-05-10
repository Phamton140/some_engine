#include "time_efficiency_filter.h"
#include "../SOME.Core/board.h"
#include "../SOME.MoveGen/attacks.h"
#include "threat_resolver.h" // For PIECE_VAL if needed

namespace SOME {

// Valores para comparación táctica (repetido aquí o expuesto en otro lado)
static constexpr Score PIECE_VAL[7] = {0, 100, 320, 330, 500, 900, 10000};

ConceptScore TimeEfficiencyConcept::evaluate(const Board& board) const {
    ConceptScore cs;
    
    // Penalización por desalojo: -200 centipeones
    const int evictionPenalty = 200;

    for (Color us : {WHITE, BLACK}) {
        Score& s = (us == WHITE) ? cs.white : cs.black;
        Color them = ~us;
        Bitboard occ = board.allPieces();

        // Check pieces from KNIGHT to QUEEN
        for (int pt = KNIGHT; pt <= QUEEN; ++pt) {
            Bitboard pieces = board.bitboard(us, PieceType(pt));
            while (pieces) {
                Square sq = popLsb(pieces);
                
                // Detección de Desalojo: atacada por pieza de MENOR valor que la propia.
                // Excepción de Peones: El atacante NO puede ser un peón.
                bool isEvicted = false;
                
                // Check enemy pieces from KNIGHT up to (pt - 1)
                // If our piece is KNIGHT (2), pt-1 is PAWN. Since we exclude pawns, loop doesn't run.
                // If our piece is BISHOP (3), pt-1 is KNIGHT.
                // If our piece is ROOK (4), pt-1 is BISHOP.
                // If our piece is QUEEN (5), pt-1 is ROOK.
                for (int enemyPt = KNIGHT; enemyPt < pt; ++enemyPt) {
                    if (PIECE_VAL[enemyPt] >= PIECE_VAL[pt]) continue; // Double check value
                    
                    Bitboard enemies = board.bitboard(them, PieceType(enemyPt));
                    if (!enemies) continue;
                    
                    // Does any of these enemies attack sq?
                    Bitboard reach = 0;
                    switch (enemyPt) {
                        case KNIGHT: reach = Attacks::KNIGHT_ATTACKS[sq]; break;
                        case BISHOP: reach = Attacks::bishopAttacks(sq, occ); break;
                        case ROOK:   reach = Attacks::rookAttacks(sq, occ); break;
                        case QUEEN:  reach = Attacks::queenAttacks(sq, occ); break;
                    }
                    
                    if (reach & enemies) {
                        isEvicted = true;
                        break;
                    }
                }
                
                if (isEvicted) {
                    s -= evictionPenalty;
                }
            }
        }
    }

    return cs;
}

} // namespace SOME
