#include "movegen.h"

namespace chardonnay {

// ---------------------------------------------------------------------------
// TODO(Chardonnay): legal move generation
//
// Suggested order of work (run `ctest` / perft after each step):
//   1. Pawn pushes and captures (incl. double push, promotion, en passant)
//   2. Knight and king moves via precomputed attack tables
//   3. Sliding pieces: start with simple ray loops, move to magic bitboards later
//   4. Castling (squares empty AND not attacked, rights still available)
//   5. Legality: generate pseudo-legal moves, then reject any that leave the
//      king in check (easiest), or compute pins/checkers up front (fastest)
//
// Then set kMoveGenImplemented = true in movegen.h and make tests/perft pass.
// ---------------------------------------------------------------------------
void generate_legal_moves(const Position& /*pos*/, MoveList& /*list*/) {}

}  // namespace chardonnay
