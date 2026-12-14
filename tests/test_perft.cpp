// Perft suite: compares node counts against published reference values
// (https://www.chessprogramming.org/Perft_Results). These six positions between
// them exercise castling, en passant, promotions, pins and discovered checks.
//
// While kMoveGenImplemented is false this exits with code 77, which CTest reports
// as "skipped". Once it passes, move generation is (very probably) correct.

#include <chrono>
#include <cstdint>
#include <iostream>

#include "movegen.h"
#include "perft.h"
#include "position.h"
#include "test.h"

using namespace chardonnay;

namespace {

struct PerftCase {
  const char* name;
  const char* fen;
  int depth;
  std::uint64_t expected;
};

// clang-format off
constexpr PerftCase kCases[] = {
  {"startpos d1", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 1, 20},
  {"startpos d2", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 2, 400},
  {"startpos d3", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 3, 8902},
  {"startpos d4", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281},
  {"startpos d5", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 5, 4865609},

  {"kiwipete d1", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 1, 48},
  {"kiwipete d2", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2, 2039},
  {"kiwipete d3", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862},
  {"kiwipete d4", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 4, 4085603},

  {"position3 d4", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4, 43238},
  {"position3 d5", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624},

  {"position4 d3", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 3, 9467},
  {"position4 d4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333},

  {"position5 d3", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3, 62379},
  {"position5 d4", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 4, 2103487},

  {"position6 d3", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", 3, 89890},
  {"position6 d4", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", 4, 3894594},
};
// clang-format on

constexpr int kSkipped = 77;

}  // namespace

int main() {
  if constexpr (!kMoveGenImplemented) {
    std::cout << "Move generation not implemented yet: skipping perft suite.\n";
    return kSkipped;
  }

  int failed = 0;
  std::uint64_t total_nodes = 0;
  const auto start = std::chrono::steady_clock::now();

  for (const auto& c : kCases) {
    Position pos;
    if (!pos.set_fen(c.fen)) {
      std::cout << "[ FAIL ] " << c.name << ": could not parse FEN\n";
      ++failed;
      continue;
    }
    const std::uint64_t nodes = perft(pos, c.depth);
    total_nodes += nodes;

    const bool ok = nodes == c.expected;
    if (!ok) ++failed;
    std::cout << (ok ? "[ PASS ] " : "[ FAIL ] ") << c.name << ": " << nodes;
    if (!ok) std::cout << " (expected " << c.expected << ')';
    std::cout << '\n';

    // The position must be unchanged after perft: catches make/unmake bugs.
    if (pos.fen() != c.fen) {
      std::cout << "[ FAIL ] " << c.name << ": position changed after perft: " << pos.fen()
                << '\n';
      ++failed;
    }
  }

  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now() - start)
                      .count();
  std::cout << "\n" << total_nodes << " nodes in " << ms << " ms";
  if (ms > 0) std::cout << " (" << total_nodes / static_cast<std::uint64_t>(ms) / 1000 << " Mnps)";
  std::cout << '\n';

  return failed == 0 ? 0 : 1;
}
