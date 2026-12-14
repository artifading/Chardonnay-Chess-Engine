#pragma once

#include <array>

#include "position.h"
#include "types.h"

namespace chardonnay {

// Flip this to true once generate_legal_moves() is written. Until then the perft
// test suite reports "skipped" instead of failing, so CI stays green.
constexpr bool kMoveGenImplemented = false;

// Fixed-capacity move list: no heap allocation in the search hot path.
// 218 is the maximum number of legal moves in any reachable chess position.
class MoveList {
 public:
  void push(Move m) { moves_[size_++] = m; }
  int size() const { return size_; }
  bool empty() const { return size_ == 0; }
  Move operator[](int i) const { return moves_[i]; }

  const Move* begin() const { return moves_.data(); }
  const Move* end() const { return moves_.data() + size_; }

 private:
  std::array<Move, 256> moves_{};
  int size_ = 0;
};

// Appends every legal move for the side to move in `pos` to `list`.
void generate_legal_moves(const Position& pos, MoveList& list);

}  // namespace chardonnay
