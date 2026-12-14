#include "perft.h"

#include <ostream>

#include "movegen.h"

namespace chardonnay {

std::uint64_t perft(Position& pos, int depth) {
  if (depth == 0) return 1;

  MoveList moves;
  generate_legal_moves(pos, moves);

  // Bulk counting: at depth 1 every legal move is exactly one leaf.
  if (depth == 1) return static_cast<std::uint64_t>(moves.size());

  std::uint64_t nodes = 0;
  for (const Move m : moves) {
    UndoInfo undo;
    pos.make_move(m, undo);
    nodes += perft(pos, depth - 1);
    pos.unmake_move(m, undo);
  }
  return nodes;
}

std::uint64_t perft_divide(Position& pos, int depth, std::ostream& out) {
  if (depth <= 0) return 1;

  MoveList moves;
  generate_legal_moves(pos, moves);

  std::uint64_t total = 0;
  for (const Move m : moves) {
    UndoInfo undo;
    pos.make_move(m, undo);
    const std::uint64_t nodes = perft(pos, depth - 1);
    pos.unmake_move(m, undo);

    out << m.to_uci() << ": " << nodes << '\n';
    total += nodes;
  }
  return total;
}

}  // namespace chardonnay
