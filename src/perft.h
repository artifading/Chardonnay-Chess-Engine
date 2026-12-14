#pragma once

#include <cstdint>
#include <iosfwd>

#include "position.h"

namespace chardonnay {

// Counts the leaf nodes of the legal move tree to `depth`. Comparing the result
// with published numbers is the standard way to prove move generation correct.
std::uint64_t perft(Position& pos, int depth);

// Like perft, but prints the node count below each root move ("divide").
// Diffing this output against another engine pinpoints the buggy move.
std::uint64_t perft_divide(Position& pos, int depth, std::ostream& out);

}  // namespace chardonnay
