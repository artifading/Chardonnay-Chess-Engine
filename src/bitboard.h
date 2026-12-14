#pragma once

#include <bit>
#include <string>

#include "types.h"

namespace chardonnay {

constexpr Bitboard FILE_A_BB = 0x0101010101010101ULL;
constexpr Bitboard FILE_H_BB = FILE_A_BB << 7;
constexpr Bitboard RANK_1_BB = 0xFFULL;
constexpr Bitboard RANK_8_BB = RANK_1_BB << 56;

constexpr Bitboard square_bb(Square s) { return 1ULL << s; }
constexpr Bitboard file_bb(int file) { return FILE_A_BB << file; }
constexpr Bitboard rank_bb(int rank) { return RANK_1_BB << (8 * rank); }

constexpr int popcount(Bitboard b) { return std::popcount(b); }

// Least significant set bit. Undefined for b == 0.
constexpr Square lsb(Bitboard b) { return Square(std::countr_zero(b)); }

// Returns the least significant set bit and clears it from b. Undefined for b == 0.
constexpr Square pop_lsb(Bitboard& b) {
  const Square s = lsb(b);
  b &= b - 1;
  return s;
}

// 8x8 ASCII picture of a bitboard, rank 8 at the top. Handy when debugging.
std::string bitboard_to_string(Bitboard b);

}  // namespace chardonnay
