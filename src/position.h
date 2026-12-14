#pragma once

#include <array>
#include <string>
#include <string_view>

#include "bitboard.h"
#include "types.h"

namespace chardonnay {

// State that make_move() destroys and unmake_move() needs back.
struct UndoInfo {
  Piece captured = NO_PIECE;
  Square ep_square = NO_SQUARE;
  std::uint8_t castling = NO_CASTLING;
  int halfmove_clock = 0;
};

class Position {
 public:
  static constexpr std::string_view kStartFen =
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

  Position() { set_fen(kStartFen); }

  // Loads a FEN string. Returns false (and leaves the position empty) if it is malformed.
  bool set_fen(std::string_view fen);
  std::string fen() const;

  // ASCII board plus FEN, used by the UCI "d" command.
  std::string pretty() const;

  // --- Accessors ----------------------------------------------------------
  Piece piece_on(Square s) const { return board_[s]; }
  Bitboard pieces(Piece p) const { return by_piece_[p]; }
  Bitboard pieces(Color c, PieceType pt) const { return by_piece_[make_piece(c, pt)]; }
  Bitboard pieces(Color c) const { return by_color_[c]; }
  Bitboard occupied() const { return by_color_[WHITE] | by_color_[BLACK]; }

  Color side_to_move() const { return side_to_move_; }
  std::uint8_t castling_rights() const { return castling_; }
  Square ep_square() const { return ep_square_; }
  int halfmove_clock() const { return halfmove_clock_; }
  int fullmove_number() const { return fullmove_number_; }

  Square king_square(Color c) const { return lsb(pieces(c, KING)); }

  // --- Attack queries -----------------------------------------------------
  // Pieces of both colours attacking `s`, given the occupancy `occupied`
  // (passing a modified occupancy lets the legality check "see through" pieces).
  Bitboard attackers_to(Square s, Bitboard occupied) const;
  Bitboard attackers_to(Square s) const { return attackers_to(s, occupied()); }

  // Enemy pieces giving check to the side to move.
  Bitboard checkers() const {
    return attackers_to(king_square(side_to_move_)) & pieces(~side_to_move_);
  }
  bool in_check() const { return checkers() != 0; }

  // --- Making moves -------------------------------------------------------
  // make_move assumes `m` is legal in this position (e.g. from generate_legal_moves).
  // unmake_move must be passed the same move and the UndoInfo filled by make_move.
  void make_move(Move m, UndoInfo& undo);
  void unmake_move(Move m, const UndoInfo& undo);

 private:
  void clear();
  void put_piece(Piece p, Square s);
  void remove_piece(Square s);

  std::array<Bitboard, PIECE_NB> by_piece_{};
  std::array<Bitboard, COLOR_NB> by_color_{};
  std::array<Piece, SQUARE_NB> board_{};

  Color side_to_move_ = WHITE;
  std::uint8_t castling_ = NO_CASTLING;
  Square ep_square_ = NO_SQUARE;
  int halfmove_clock_ = 0;
  int fullmove_number_ = 1;
};

}  // namespace chardonnay
