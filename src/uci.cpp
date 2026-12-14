#include "uci.h"

#include <chrono>
#include <iostream>
#include <sstream>

#include "movegen.h"
#include "perft.h"

namespace chardonnay {

namespace {

// Finds the legal move matching a UCI string such as "e2e4" or "e7e8q".
Move parse_uci_move(const Position& pos, const std::string& text) {
  MoveList moves;
  generate_legal_moves(pos, moves);
  for (const Move m : moves) {
    if (m.to_uci() == text) return m;
  }
  return Move{};
}

}  // namespace

void Uci::loop() {
  std::string line;
  while (std::getline(in_, line)) {
    if (!handle(line)) break;
  }
}

bool Uci::handle(const std::string& line) {
  std::istringstream args(line);
  std::string cmd;
  args >> cmd;

  if (cmd == "uci") {
    out_ << "id name Chardonnay " << CHARDONNAY_VERSION << '\n'
         << "id author artifading\n"
         << "uciok" << std::endl;
  } else if (cmd == "isready") {
    out_ << "readyok" << std::endl;
  } else if (cmd == "ucinewgame") {
    pos_.set_fen(Position::kStartFen);
  } else if (cmd == "position") {
    cmd_position(args);
  } else if (cmd == "go") {
    cmd_go(args);
  } else if (cmd == "d") {
    out_ << pos_.pretty() << std::flush;
  } else if (cmd == "quit") {
    return false;
  } else if (!cmd.empty()) {
    out_ << "info string unknown command: " << cmd << std::endl;
  }
  return true;
}

// position [startpos | fen <fen>] [moves <m1> <m2> ...]
void Uci::cmd_position(std::istringstream& args) {
  std::string token, fen;
  args >> token;

  if (token == "startpos") {
    fen = std::string(Position::kStartFen);
    args >> token;  // consume "moves", if present
  } else if (token == "fen") {
    while (args >> token && token != "moves") fen += token + ' ';
  } else {
    out_ << "info string expected 'startpos' or 'fen'" << std::endl;
    return;
  }

  if (!pos_.set_fen(fen)) {
    out_ << "info string invalid fen: " << fen << std::endl;
    pos_.set_fen(Position::kStartFen);
    return;
  }

  while (args >> token) {
    const Move m = parse_uci_move(pos_, token);
    if (m.is_null()) {
      out_ << "info string illegal move: " << token << std::endl;
      return;
    }
    UndoInfo undo;
    pos_.make_move(m, undo);
  }
}

// go perft <depth>   -> perft divide
// go ...             -> search (not implemented yet: plays the first legal move)
void Uci::cmd_go(std::istringstream& args) {
  std::string token;
  if (args >> token && token == "perft") {
    int depth = 1;
    args >> depth;

    const auto start = std::chrono::steady_clock::now();
    const std::uint64_t nodes = perft_divide(pos_, depth, out_);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

    out_ << "\nNodes searched: " << nodes << '\n'
         << "Time (ms):      " << ms << '\n'
         << "Nodes/second:   " << (ms > 0 ? nodes * 1000 / static_cast<std::uint64_t>(ms) : nodes)
         << std::endl;
    return;
  }

  MoveList moves;
  generate_legal_moves(pos_, moves);
  const Move best = moves.empty() ? Move{} : moves[0];
  out_ << "bestmove " << best.to_uci() << std::endl;
}

}  // namespace chardonnay
