# 🍷 Chardonnay

[![CI](https://github.com/artifading/Chardonnay-Chess-Engine/actions/workflows/ci.yml/badge.svg)](https://github.com/artifading/Chardonnay-Chess-Engine/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

**Chardonnay** is a UCI chess engine written from scratch in modern C++, built around
performance engineering and statistically rigorous testing: every change to the engine
is accepted or rejected by sequential probability ratio tests (SPRT), not by gut feeling.

> **Status:** early development. Board representation, FEN, UCI and the test
> infrastructure are in place; legal move generation is next.

## Roadmap

| Version | Milestone | Status |
|---|---|---|
| v0.1 | Bitboard board representation, legal move generation, perft-verified | 🚧 in progress |
| v0.2 | Alpha-beta search, iterative deepening, quiescence, material + PST eval | ⏳ |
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
id name Chardonnay 0.0.1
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

## Testing methodology

**Correctness — perft.** Move generation is verified by counting every leaf of the legal
move tree and comparing against published reference counts for positions that stress
castling, en passant, promotions, pins and discovered checks
([tests/test_perft.cpp](tests/test_perft.cpp)). CI runs the suite on Linux and macOS,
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
  position.*     board state, FEN parsing, make/unmake
  movegen.*      legal move generation
  perft.*        perft and perft divide
  uci.*          UCI protocol front end
  main.cpp
tests/           unit tests and the perft suite (run via ctest)
```

## License

[MIT](LICENSE)
