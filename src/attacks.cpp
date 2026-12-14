#include "attacks.h"

#include <cstdint>

namespace chardonnay::attacks {

std::array<Magic, SQUARE_NB> bishop_magics;
std::array<Magic, SQUARE_NB> rook_magics;
std::array<std::array<Bitboard, SQUARE_NB>, SQUARE_NB> between_table;
std::array<std::array<Bitboard, SQUARE_NB>, SQUARE_NB> line_table;

namespace {

// Sum over squares of 2^popcount(mask): the exact table sizes for "plain" magics.
std::array<Bitboard, 0x19000> rook_table;   // 102,400 entries
std::array<Bitboard, 0x1480> bishop_table;  //   5,248 entries

using Directions = std::array<std::pair<int, int>, 4>;
constexpr Directions kBishopDirections{{{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}};
constexpr Directions kRookDirections{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

// Reference implementation: walk each ray until it hits a blocker (inclusive).
// Only used while building the tables.
Bitboard slow_slider_attacks(Square s, Bitboard occupied, const Directions& dirs) {
  Bitboard attacks = 0;
  for (const auto& [df, dr] : dirs) {
    int f = file_of(s) + df, r = rank_of(s) + dr;
    while (f >= 0 && f < 8 && r >= 0 && r < 8) {
      const Bitboard sq = square_bb(make_square(f, r));
      attacks |= sq;
      if (occupied & sq) break;
      f += df;
      r += dr;
    }
  }
  return attacks;
}

// xorshift64* generator. A fixed seed makes the magic search reproducible.
class Prng {
 public:
  explicit Prng(std::uint64_t seed) : state_(seed) {}
  std::uint64_t next() {
    state_ ^= state_ >> 12;
    state_ ^= state_ << 25;
    state_ ^= state_ >> 27;
    return state_ * 2685821657736338717ULL;
  }
  // Magics with few set bits are found much faster.
  std::uint64_t sparse() { return next() & next() & next(); }

 private:
  std::uint64_t state_;
};

void init_magics(std::array<Magic, SQUARE_NB>& magics, Bitboard* table, const Directions& dirs) {
  Prng rng(0x2545F4914F6CDD1DULL);
  std::array<Bitboard, 4096> occupancy{}, reference{};
  std::array<int, 4096> epoch{};  // avoids clearing the table between attempts
  int attempt = 0;

  for (int sq = 0; sq < SQUARE_NB; ++sq) {
    const Square s = Square(sq);
    Magic& m = magics[sq];

    // Edge squares never block anything beyond themselves, so they are not "relevant".
    const Bitboard edges = ((RANK_1_BB | RANK_8_BB) & ~rank_bb(rank_of(s))) |
                           ((FILE_A_BB | FILE_H_BB) & ~file_bb(file_of(s)));
    m.mask = slow_slider_attacks(s, 0, dirs) & ~edges;
    m.shift = 64 - popcount(m.mask);
    m.table = table;

    // Enumerate every subset of the mask (Carry-Rippler trick).
    int size = 0;
    Bitboard subset = 0;
    do {
      occupancy[size] = subset;
      reference[size] = slow_slider_attacks(s, subset, dirs);
      ++size;
      subset = (subset - m.mask) & m.mask;
    } while (subset);

    // Try random candidates until one maps every subset without a harmful collision.
    for (bool found = false; !found;) {
      do {
        m.magic = rng.sparse();
      } while (popcount((m.mask * m.magic) >> 56) < 6);

      ++attempt;
      found = true;
      for (int i = 0; i < size; ++i) {
        const unsigned idx = m.index(occupancy[i]);
        if (epoch[idx] < attempt) {
          epoch[idx] = attempt;
          table[idx] = reference[i];
        } else if (table[idx] != reference[i]) {
          found = false;
          break;
        }
      }
    }
    table += size;
  }
}

void init_lines() {
  for (int a = 0; a < SQUARE_NB; ++a) {
    for (int b = 0; b < SQUARE_NB; ++b) {
      between_table[a][b] = line_table[a][b] = 0;
      if (a == b) continue;
      const Square sa = Square(a), sb = Square(b);
      const Bitboard ends = square_bb(sa) | square_bb(sb);

      if (bishop(sa, 0) & square_bb(sb)) {
        line_table[a][b] = (bishop(sa, 0) & bishop(sb, 0)) | ends;
        between_table[a][b] = bishop(sa, square_bb(sb)) & bishop(sb, square_bb(sa));
      } else if (rook(sa, 0) & square_bb(sb)) {
        line_table[a][b] = (rook(sa, 0) & rook(sb, 0)) | ends;
        between_table[a][b] = rook(sa, square_bb(sb)) & rook(sb, square_bb(sa));
      }
    }
  }
}

// Runs during static initialization of this translation unit. Nothing may use the
// slider tables from another translation unit's static initializers.
struct Initializer {
  Initializer() {
    init_magics(bishop_magics, bishop_table.data(), kBishopDirections);
    init_magics(rook_magics, rook_table.data(), kRookDirections);
    init_lines();
  }
};
const Initializer kInitializer;

}  // namespace

}  // namespace chardonnay::attacks
