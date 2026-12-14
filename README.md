# 🍷 Chardonnay

[![CI](https://github.com/artifading/Chardonnay-Chess-Engine/actions/workflows/ci.yml/badge.svg)](https://github.com/artifading/Chardonnay-Chess-Engine/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

**Chardonnay** is a UCI chess engine written from scratch in modern C++, built around
performance engineering and statistically rigorous testing: every change to the engine
is accepted or rejected by sequential probability ratio tests (SPRT), not by gut feeling.

> **Status:** v0.1. Legal move generation is complete and perft-verified on
> 20 reference positions (31 position/depth checks); search comes next.

## Roadmap

| Version | Milestone | Status |
|---|---|---|
| v0.1 | Bitboard board representation, legal move generation, perft-verified | ✅ done |
| v0.2 | Alpha-beta search, iterative deepening, quiescence, material + PST eval | 🚧 next |
| v0.3 | Transposition table (Zobrist hashing), move ordering, SPRT testing pipeline | ⏳ |
| v0.4 | Pruning & reductions (null move, LMR, futility), time management | ⏳ |
| v0.5 | Texel-tuned evaluation (logistic regression over labeled positions) | ⏳ |
| v0.6 | Lichess bot | ⏳ |
| v1.0 | NNUE evaluation with hand-written SIMD (NEON / AVX2), Lazy SMP | ⏳ |

## Building

Requires CMake ≥ 3.25 and a C++20 compiler (Clang or GCC).

```bash
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Other presets: `debug`, and `asan` (Address + UndefinedBehavior sanitizers).

## Usage

Chardonnay speaks the [Universal Chess Interface](https://www.wbec-ridderkerk.nl/html/UCIProtocol.html),
so it works with any UCI GUI (Cute Chess, Arena, En Croissant, …) or from the terminal:

```
$ ./build/release/chardonnay
uci
id name Chardonnay 0.1.0
id author artifading
uciok
position startpos
d
go perft 5
```

Extra commands beyond standard UCI:

| Command | Description |
|---|---|
| `d` | Print the board and its FEN |
| `go perft <depth>` | Count leaf nodes to `depth`, broken down per root move |

## Move generation

* **Bitboards** — one 64-bit integer per piece type and colour, plus a square-indexed
  mailbox for constant-time "what is on this square" lookups.
* **Magic bitboards** for bishops, rooks and queens: a slider's attack set is one
  mask-multiply-shift-load. The magic numbers are found at start-up by a seeded random
  search (deterministic, a few milliseconds) rather than pasted in from elsewhere.
* **Compile-time tables** (`constexpr`) for knight, king and pawn attacks.
* **Strictly legal generation without make/unmake:** checkers and pinned pieces are
  computed once per position, so a move is accepted with a couple of bitwise tests;
  only king moves and en passant need a fresh attack lookup.
* **No heap allocation** in the hot path: fixed-capacity move lists, 16-bit moves.

### Perft results

Apple M-series laptop, single thread, bulk counting at the leaves:

| Position | Depth | Nodes | Time | Speed |
|---|---|---|---|---|
| Start position | 6 | 119,060,324 | 0.44 s | ~270 M nodes/s |

The test suite checks 20 positions (31 position/depth pairs): the six standard positions from the
[Chess Programming Wiki](https://www.chessprogramming.org/Perft_Results) plus 14 targeted
edge cases (en passant discovered checks, castling through or out of check, under-promotion
with check, double check, stalemate).

## Testing methodology

**Correctness — perft.** Move generation is verified by counting every leaf of the legal
move tree and comparing against published reference counts for positions that stress
castling, en passant, promotions, pins and discovered checks
([tests/test_perft.cpp](tests/test_perft.cpp)), and the position must be byte-for-byte
identical after every make/unmake sequence. CI runs the suite on Linux and macOS,
including a build under AddressSanitizer and UBSan.

**Strength — SPRT.** *(from v0.3)* Each patch plays thousands of games against the
previous version and is merged only if an SPRT rejects "no improvement" at the chosen
error rates. Results will be logged in the table below.

| Patch | Elo gain (± 95% CI) | Games | SPRT bounds |
|---|---|---|---|
| — | — | — | — |

## Project layout

```
src/
  types.h        squares, pieces, 16-bit move encoding
  bitboard.*     bitboard helpers
  attacks.*      attack tables: constexpr leapers, magic bitboards for sliders
  position.*     board state, FEN parsing, make/unmake
  movegen.*      legal move generation
  perft.*        perft and perft divide
  uci.*          UCI protocol front end
  main.cpp
tests/           unit tests and the perft suite (run via ctest)
```

## License

[MIT](LICENSE)
