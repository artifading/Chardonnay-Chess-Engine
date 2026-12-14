#pragma once

#include <array>
#include <utility>

#include "bitboard.h"
#include "types.h"

// Attack tables.
//
// * Knight, king and pawn attacks are computed at compile time (constexpr).
// * Bishop and rook attacks use "magic bitboards": the relevant blockers on a
//   piece's rays are multiplied by a magic number, and the top bits of the product
//   index a precomputed table, so a slider lookup costs one AND, one multiply, one
//   shift and one load. The magic numbers are found at program start-up by a short
//   random search with a fixed seed (deterministic, takes a few milliseconds).
namespace chardonnay::attacks {

namespace detail {

template <std::size_t N>
constexpr Bitboard leaper_attacks(int sq, const std::array<std::pair<int, int>, N>& deltas) {
  Bitboard b = 0;
  for (const auto& [df, dr] : deltas) {
    const int f = file_of(Square(sq)) + df;
    const int r = rank_of(Square(sq)) + dr;
    if (f >= 0 && f < 8 && r >= 0 && r < 8) b |= square_bb(make_square(f, r));
  }
  return b;
}

template <std::size_t N>
constexpr std::array<Bitboard, SQUARE_NB> leaper_table(
    const std::array<std::pair<int, int>, N>& deltas) {
  std::array<Bitboard, SQUARE_NB> table{};
  for (int sq = 0; sq < SQUARE_NB; ++sq) table[sq] = leaper_attacks(sq, deltas);
  return table;
}

constexpr std::array<std::pair<int, int>, 8> kKnightDeltas{
    {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}}};
constexpr std::array<std::pair<int, int>, 8> kKingDeltas{
    {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}}};
constexpr std::array<std::pair<int, int>, 2> kWhitePawnDeltas{{{-1, 1}, {1, 1}}};
constexpr std::array<std::pair<int, int>, 2> kBlackPawnDeltas{{{-1, -1}, {1, -1}}};

}  // namespace detail

inline constexpr auto kKnightAttacks = detail::leaper_table(detail::kKnightDeltas);
inline constexpr auto kKingAttacks = detail::leaper_table(detail::kKingDeltas);
inline constexpr std::array<std::array<Bitboard, SQUARE_NB>, COLOR_NB> kPawnAttacks{
    detail::leaper_table(detail::kWhitePawnDeltas),
    detail::leaper_table(detail::kBlackPawnDeltas)};

struct Magic {
  Bitboard mask = 0;            // relevant blocker squares (rays minus board edges)
  Bitboard magic = 0;           // multiplier that hashes blocker sets without collisions
  const Bitboard* table = nullptr;
  int shift = 0;                // 64 - popcount(mask)

  unsigned index(Bitboard occupied) const {
    return static_cast<unsigned>(((occupied & mask) * magic) >> shift);
  }
};

extern std::array<Magic, SQUARE_NB> bishop_magics;
extern std::array<Magic, SQUARE_NB> rook_magics;
extern std::array<std::array<Bitboard, SQUARE_NB>, SQUARE_NB> between_table;
extern std::array<std::array<Bitboard, SQUARE_NB>, SQUARE_NB> line_table;

inline Bitboard knight(Square s) { return kKnightAttacks[s]; }
inline Bitboard king(Square s) { return kKingAttacks[s]; }
inline Bitboard pawn(Color c, Square s) { return kPawnAttacks[c][s]; }

inline Bitboard bishop(Square s, Bitboard occupied) {
  const Magic& m = bishop_magics[s];
  return m.table[m.index(occupied)];
}

inline Bitboard rook(Square s, Bitboard occupied) {
  const Magic& m = rook_magics[s];
  return m.table[m.index(occupied)];
}

inline Bitboard queen(Square s, Bitboard occupied) { return bishop(s, occupied) | rook(s, occupied); }

// Squares strictly between a and b if they share a rank, file or diagonal; else 0.
inline Bitboard between(Square a, Square b) { return between_table[a][b]; }

// The whole line through a and b (edge to edge) if they are aligned; else 0.
inline Bitboard line(Square a, Square b) { return line_table[a][b]; }

inline bool aligned(Square a, Square b, Square c) { return line(a, b) & square_bb(c); }

}  // namespace chardonnay::attacks
