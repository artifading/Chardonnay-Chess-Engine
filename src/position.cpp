#include "position.h"

#include <charconv>
#include <sstream>
#include <vector>

#include "attacks.h"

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

Bitboard Position::attackers_to(Square s, Bitboard occupied) const {
  const Bitboard bishops_queens =
      pieces(W_BISHOP) | pieces(B_BISHOP) | pieces(W_QUEEN) | pieces(B_QUEEN);
  const Bitboard rooks_queens = pieces(W_ROOK) | pieces(B_ROOK) | pieces(W_QUEEN) | pieces(B_QUEEN);

  // A white pawn attacks s exactly when a black pawn on s would attack the white pawn.
  return (attacks::pawn(BLACK, s) & pieces(W_PAWN)) |
         (attacks::pawn(WHITE, s) & pieces(B_PAWN)) |
         (attacks::knight(s) & (pieces(W_KNIGHT) | pieces(B_KNIGHT))) |
         (attacks::king(s) & (pieces(W_KING) | pieces(B_KING))) |
         (attacks::bishop(s, occupied) & bishops_queens) |
         (attacks::rook(s, occupied) & rooks_queens);
}

namespace {

// castling_ &= mask[from] & mask[to]: moving the king or a rook, or capturing a
// rook on its home square, removes the corresponding rights.
constexpr std::array<std::uint8_t, SQUARE_NB> kCastlingMask = [] {
  std::array<std::uint8_t, SQUARE_NB> mask{};
  mask.fill(ALL_CASTLING);
  mask[A1] = ALL_CASTLING & ~WHITE_OOO;
  mask[H1] = ALL_CASTLING & ~WHITE_OO;
  mask[E1] = ALL_CASTLING & ~(WHITE_OO | WHITE_OOO);
  mask[A8] = ALL_CASTLING & ~BLACK_OOO;
  mask[H8] = ALL_CASTLING & ~BLACK_OO;
  mask[E8] = ALL_CASTLING & ~(BLACK_OO | BLACK_OOO);
  return mask;
}();

constexpr int pawn_push(Color c) { return c == WHITE ? 8 : -8; }

// Rook squares for a castling move, derived from the king's destination.
constexpr Square castle_rook_from(Move m) {
  return Square(m.flag() == KING_CASTLE ? m.to() + 1 : m.to() - 2);
}
constexpr Square castle_rook_to(Move m) {
  return Square(m.flag() == KING_CASTLE ? m.to() - 1 : m.to() + 1);
}

}  // namespace

void Position::make_move(Move m, UndoInfo& undo) {
  const Color us = side_to_move_;
  const Square from = m.from(), to = m.to();
  const Piece moved = board_[from];

  undo.captured = NO_PIECE;
  undo.ep_square = ep_square_;
  undo.castling = castling_;
  undo.halfmove_clock = halfmove_clock_;

  ++halfmove_clock_;
  ep_square_ = NO_SQUARE;

  if (m.flag() == EN_PASSANT) {
    // The captured pawn sits behind the destination square, not on it.
    const Square captured_sq = Square(to - pawn_push(us));
    undo.captured = board_[captured_sq];
    remove_piece(captured_sq);
  } else if (m.is_capture()) {
    undo.captured = board_[to];
    remove_piece(to);
  }

  remove_piece(from);
  put_piece(m.is_promotion() ? make_piece(us, m.promotion_type()) : moved, to);

  if (m.is_castle()) {
    const Square rook_from = castle_rook_from(m);
    remove_piece(rook_from);
    put_piece(make_piece(us, ROOK), castle_rook_to(m));
  }

  if (type_of(moved) == PAWN || undo.captured != NO_PIECE) halfmove_clock_ = 0;
  if (m.flag() == DOUBLE_PUSH) ep_square_ = Square((from + to) / 2);

  castling_ &= kCastlingMask[from] & kCastlingMask[to];

  if (us == BLACK) ++fullmove_number_;
  side_to_move_ = ~us;
}

void Position::unmake_move(Move m, const UndoInfo& undo) {
  side_to_move_ = ~side_to_move_;
  const Color us = side_to_move_;
  const Square from = m.from(), to = m.to();

  if (us == BLACK) --fullmove_number_;

  const Piece moved = m.is_promotion() ? make_piece(us, PAWN) : board_[to];
  remove_piece(to);
  put_piece(moved, from);

  if (m.is_castle()) {
    remove_piece(castle_rook_to(m));
    put_piece(make_piece(us, ROOK), castle_rook_from(m));
  }

  if (undo.captured != NO_PIECE) {
    const Square captured_sq = m.flag() == EN_PASSANT ? Square(to - pawn_push(us)) : to;
    put_piece(undo.captured, captured_sq);
  }

  ep_square_ = undo.ep_square;
  castling_ = undo.castling;
  halfmove_clock_ = undo.halfmove_clock;
}

}  // namespace chardonnay
