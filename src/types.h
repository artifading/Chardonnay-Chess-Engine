#pragma once

#include <cstdint>
#include <string>

namespace chardonnay {

using Bitboard = std::uint64_t;

// ---------------------------------------------------------------------------
// Colors, piece types, pieces
// ---------------------------------------------------------------------------
enum Color : int { WHITE, BLACK, COLOR_NB = 2 };

constexpr Color operator~(Color c) { return Color(c ^ 1); }

enum PieceType : int { PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, PIECE_TYPE_NB = 6 };

enum Piece : int {
  W_PAWN, W_KNIGHT, W_BISHOP, W_ROOK, W_QUEEN, W_KING,
  B_PAWN, B_KNIGHT, B_BISHOP, B_ROOK, B_QUEEN, B_KING,
  NO_PIECE,
  PIECE_NB = 12
};

constexpr Piece make_piece(Color c, PieceType pt) { return Piece(c * 6 + pt); }
constexpr Color color_of(Piece p) { return Color(p / 6); }
constexpr PieceType type_of(Piece p) { return PieceType(p % 6); }

// ---------------------------------------------------------------------------
// Squares (little-endian rank-file mapping: A1 = 0, H1 = 7, A8 = 56, H8 = 63)
// ---------------------------------------------------------------------------
// clang-format off
enum Square : int {
  A1, B1, C1, D1, E1, F1, G1, H1,
  A2, B2, C2, D2, E2, F2, G2, H2,
  A3, B3, C3, D3, E3, F3, G3, H3,
  A4, B4, C4, D4, E4, F4, G4, H4,
  A5, B5, C5, D5, E5, F5, G5, H5,
  A6, B6, C6, D6, E6, F6, G6, H6,
  A7, B7, C7, D7, E7, F7, G7, H7,
  A8, B8, C8, D8, E8, F8, G8, H8,
  NO_SQUARE,
  SQUARE_NB = 64
};
// clang-format on

constexpr Square make_square(int file, int rank) { return Square(rank * 8 + file); }
constexpr int file_of(Square s) { return s & 7; }
constexpr int rank_of(Square s) { return s >> 3; }

std::string square_to_string(Square s);  // e.g. E4 -> "e4"

// ---------------------------------------------------------------------------
// Castling rights (bit flags)
// ---------------------------------------------------------------------------
enum CastlingRight : std::uint8_t {
  NO_CASTLING = 0,
  WHITE_OO = 1,
  WHITE_OOO = 2,
  BLACK_OO = 4,
  BLACK_OOO = 8,
  ALL_CASTLING = 15
};

// ---------------------------------------------------------------------------
// Move: 16 bits = from (6) | to (6) | flags (4)
//
// Flag layout follows the common "from-to-flags" scheme:
//   bit 3 = promotion, bit 2 = capture, bits 0-1 = special
// ---------------------------------------------------------------------------
enum MoveFlag : std::uint16_t {
  QUIET = 0,
  DOUBLE_PUSH = 1,
  KING_CASTLE = 2,
  QUEEN_CASTLE = 3,
  CAPTURE = 4,
  EN_PASSANT = 5,
  PROMO_KNIGHT = 8,
  PROMO_BISHOP = 9,
  PROMO_ROOK = 10,
  PROMO_QUEEN = 11,
  PROMO_CAPTURE_KNIGHT = 12,
  PROMO_CAPTURE_BISHOP = 13,
  PROMO_CAPTURE_ROOK = 14,
  PROMO_CAPTURE_QUEEN = 15
};

class Move {
 public:
  constexpr Move() = default;
  constexpr Move(Square from, Square to, MoveFlag flag = QUIET)
      : data_(static_cast<std::uint16_t>(from | (to << 6) | (flag << 12))) {}

  constexpr Square from() const { return Square(data_ & 0x3F); }
  constexpr Square to() const { return Square((data_ >> 6) & 0x3F); }
  constexpr MoveFlag flag() const { return MoveFlag(data_ >> 12); }

  constexpr bool is_capture() const { return flag() & CAPTURE; }
  constexpr bool is_promotion() const { return flag() & 8; }
  constexpr bool is_castle() const { return flag() == KING_CASTLE || flag() == QUEEN_CASTLE; }
  constexpr PieceType promotion_type() const { return PieceType(KNIGHT + (flag() & 3)); }

  constexpr bool is_null() const { return data_ == 0; }
  constexpr std::uint16_t raw() const { return data_; }
  constexpr bool operator==(const Move&) const = default;

  // UCI long algebraic notation, e.g. "e2e4", "e7e8q". Null move -> "0000".
  std::string to_uci() const;

 private:
  std::uint16_t data_ = 0;
};

}  // namespace chardonnay
