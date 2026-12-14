#include "position.h"

#include <charconv>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace chardonnay {

namespace {

constexpr std::string_view kPieceChars = "PNBRQKpnbrqk";

std::vector<std::string_view> split(std::string_view s) {
  std::vector<std::string_view> parts;
  std::size_t i = 0;
  while (i < s.size()) {
    while (i < s.size() && s[i] == ' ') ++i;
    const std::size_t start = i;
    while (i < s.size() && s[i] != ' ') ++i;
    if (i > start) parts.push_back(s.substr(start, i - start));
  }
  return parts;
}

bool parse_int(std::string_view s, int& out) {
  const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
  return ec == std::errc{} && ptr == s.data() + s.size() && out >= 0;
}

}  // namespace

void Position::clear() {
  by_piece_.fill(0);
  by_color_.fill(0);
  board_.fill(NO_PIECE);
  side_to_move_ = WHITE;
  castling_ = NO_CASTLING;
  ep_square_ = NO_SQUARE;
  halfmove_clock_ = 0;
  fullmove_number_ = 1;
}

void Position::put_piece(Piece p, Square s) {
  board_[s] = p;
  by_piece_[p] |= square_bb(s);
  by_color_[color_of(p)] |= square_bb(s);
}

void Position::remove_piece(Square s) {
  const Piece p = board_[s];
  if (p == NO_PIECE) return;
  by_piece_[p] &= ~square_bb(s);
  by_color_[color_of(p)] &= ~square_bb(s);
  board_[s] = NO_PIECE;
}

bool Position::set_fen(std::string_view fen) {
  clear();
  const auto fields = split(fen);
  if (fields.size() < 4 || fields.size() > 6) return false;

  // 1. Piece placement, from rank 8 down to rank 1.
  int rank = 7, file = 0;
  for (const char c : fields[0]) {
    if (c == '/') {
      if (file != 8 || rank == 0) return clear(), false;
      --rank;
      file = 0;
    } else if (c >= '1' && c <= '8') {
      file += c - '0';
      if (file > 8) return clear(), false;
    } else if (const auto idx = kPieceChars.find(c); idx != std::string_view::npos) {
      if (file > 7) return clear(), false;
      put_piece(Piece(idx), make_square(file++, rank));
    } else {
      return clear(), false;
    }
  }
  if (rank != 0 || file != 8) return clear(), false;
  if (popcount(pieces(W_KING)) != 1 || popcount(pieces(B_KING)) != 1) return clear(), false;

  // 2. Side to move.
  if (fields[1] == "w") side_to_move_ = WHITE;
  else if (fields[1] == "b") side_to_move_ = BLACK;
  else return clear(), false;

  // 3. Castling rights.
  if (fields[2] != "-") {
    for (const char c : fields[2]) {
      switch (c) {
        case 'K': castling_ |= WHITE_OO; break;
        case 'Q': castling_ |= WHITE_OOO; break;
        case 'k': castling_ |= BLACK_OO; break;
        case 'q': castling_ |= BLACK_OOO; break;
        default: return clear(), false;
      }
    }
  }

  // 4. En passant target square (only ever on rank 3 or rank 6).
  if (fields[3] != "-") {
    const auto& ep = fields[3];
    if (ep.size() != 2 || ep[0] < 'a' || ep[0] > 'h' || (ep[1] != '3' && ep[1] != '6')) {
      return clear(), false;
    }
    ep_square_ = make_square(ep[0] - 'a', ep[1] - '1');
  }

  // 5-6. Move counters are optional; many tools omit them.
  if (fields.size() >= 5 && !parse_int(fields[4], halfmove_clock_)) return clear(), false;
  if (fields.size() == 6 && !parse_int(fields[5], fullmove_number_)) return clear(), false;

  return true;
}

std::string Position::fen() const {
  std::string out;
  for (int rank = 7; rank >= 0; --rank) {
    int empty = 0;
    for (int file = 0; file < 8; ++file) {
      const Piece p = board_[make_square(file, rank)];
      if (p == NO_PIECE) {
        ++empty;
        continue;
      }
      if (empty) out += char('0' + empty);
      empty = 0;
      out += kPieceChars[p];
    }
    if (empty) out += char('0' + empty);
    if (rank) out += '/';
  }

  out += side_to_move_ == WHITE ? " w " : " b ";

  if (castling_ == NO_CASTLING) out += '-';
  if (castling_ & WHITE_OO) out += 'K';
  if (castling_ & WHITE_OOO) out += 'Q';
  if (castling_ & BLACK_OO) out += 'k';
  if (castling_ & BLACK_OOO) out += 'q';

  out += ' ' + square_to_string(ep_square_);
  out += ' ' + std::to_string(halfmove_clock_) + ' ' + std::to_string(fullmove_number_);
  return out;
}

std::string Position::pretty() const {
  std::ostringstream os;
  os << " +---+---+---+---+---+---+---+---+\n";
  for (int rank = 7; rank >= 0; --rank) {
    for (int file = 0; file < 8; ++file) {
      const Piece p = board_[make_square(file, rank)];
      os << " | " << (p == NO_PIECE ? ' ' : kPieceChars[p]);
    }
    os << " | " << rank + 1 << "\n +---+---+---+---+---+---+---+---+\n";
  }
  os << "   a   b   c   d   e   f   g   h\n\nFen: " << fen() << '\n';
  return os.str();
}

// ---------------------------------------------------------------------------
// TODO(Chardonnay): make_move / unmake_move
//
// Checklist of things make_move must handle:
//   [ ] move the piece (remove from `from`, put on `to`)
//   [ ] captures: remember the captured piece in `undo`
//   [ ] en passant: the captured pawn is NOT on the `to` square
//   [ ] promotions: replace the pawn with the promoted piece
//   [ ] castling: also move the rook
//   [ ] update castling rights (king moves, rook moves, rook captured!)
//   [ ] set the new en passant square after a double push
//   [ ] halfmove clock (reset on pawn move or capture), fullmove number
//   [ ] flip side to move
// unmake_move restores everything from `undo` in reverse order.
// ---------------------------------------------------------------------------
void Position::make_move(Move /*m*/, UndoInfo& /*undo*/) {
  throw std::logic_error("Position::make_move is not implemented yet");
}

void Position::unmake_move(Move /*m*/, const UndoInfo& /*undo*/) {
  throw std::logic_error("Position::unmake_move is not implemented yet");
}

}  // namespace chardonnay
