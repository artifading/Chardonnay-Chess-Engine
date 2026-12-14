#include "bitboard.h"

namespace chardonnay {

std::string square_to_string(Square s) {
  if (s == NO_SQUARE) return "-";
  return {char('a' + file_of(s)), char('1' + rank_of(s))};
}

std::string Move::to_uci() const {
  if (is_null()) return "0000";
  std::string s = square_to_string(from()) + square_to_string(to());
  if (is_promotion()) s += "nbrq"[promotion_type() - KNIGHT];
  return s;
}

std::string bitboard_to_string(Bitboard b) {
  std::string out;
  for (int rank = 7; rank >= 0; --rank) {
    out += char('1' + rank);
    out += ' ';
    for (int file = 0; file < 8; ++file) {
      out += (b & square_bb(make_square(file, rank))) ? " X" : " .";
    }
    out += '\n';
  }
  out += "   a b c d e f g h\n";
  return out;
}

}  // namespace chardonnay
