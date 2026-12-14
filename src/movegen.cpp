#include "movegen.h"

#include "attacks.h"

namespace chardonnay {

namespace {

// Generates pseudo-legal moves and keeps only the legal ones. Legality is decided
// without making the move, using information computed once per position:
//   * checkers: enemy pieces attacking our king
//   * pinned:   our pieces that may only move along the line to our king
// Only king moves and en passant need a fresh attack lookup.
class Generator {
 public:
  Generator(const Position& pos, MoveList& list)
      : pos_(pos),
        list_(list),
        us_(pos.side_to_move()),
        them_(~us_),
        king_(pos.king_square(us_)),
        occupied_(pos.occupied()),
        ours_(pos.pieces(us_)),
        theirs_(pos.pieces(them_)),
        checkers_(pos.attackers_to(king_, occupied_) & theirs_),
        pinned_(compute_pinned()) {}

  void run() {
    // In double check only the king can move.
    if (popcount(checkers_) < 2) {
      pawn_moves();
      piece_moves(KNIGHT);
      piece_moves(BISHOP);
      piece_moves(ROOK);
      piece_moves(QUEEN);
      if (!checkers_) castling_moves();
    }
    piece_moves(KING);
  }

 private:
  Bitboard compute_pinned() const {
    const Bitboard rook_snipers =
        attacks::rook(king_, 0) & (pos_.pieces(them_, ROOK) | pos_.pieces(them_, QUEEN));
    const Bitboard bishop_snipers =
        attacks::bishop(king_, 0) & (pos_.pieces(them_, BISHOP) | pos_.pieces(them_, QUEEN));

    Bitboard pinned = 0;
    Bitboard snipers = rook_snipers | bishop_snipers;
    while (snipers) {
      const Bitboard blockers = attacks::between(king_, pop_lsb(snipers)) & occupied_;
      // Exactly one piece in between, and it is ours: it is pinned.
      if (blockers && !(blockers & (blockers - 1)) && (blockers & ours_)) pinned |= blockers;
    }
    return pinned;
  }

  bool attacked(Square s, Bitboard occupied) const {
    return pos_.attackers_to(s, occupied) & theirs_;
  }

  bool legal(Move m) const {
    const Square from = m.from(), to = m.to();

    if (from == king_) {
      // Castling was fully checked when generated. For other king moves, remove the
      // king from the board first so it cannot hide behind itself from a slider.
      return m.is_castle() || !attacked(to, occupied_ ^ square_bb(king_));
    }

    if (m.flag() == EN_PASSANT) {
      // Two pawns leave a rank at once, which can expose the king (the classic
      // "en passant discovered check"). Recompute attacks on the resulting board.
      const Square captured = Square(to + (us_ == WHITE ? -8 : 8));
      const Bitboard occupied =
          (occupied_ ^ square_bb(from) ^ square_bb(captured)) | square_bb(to);
      return !(pos_.attackers_to(king_, occupied) & theirs_ & ~square_bb(captured));
    }

    if (checkers_) {
      // Single check: capture the checker or block the line to the king.
      const Square checker = lsb(checkers_);
      if (!((attacks::between(king_, checker) | checkers_) & square_bb(to))) return false;
    }

    return !(pinned_ & square_bb(from)) || attacks::aligned(king_, from, to);
  }

  void add(Move m) {
    if (legal(m)) list_.push(m);
  }

  void add_promotions(Square from, Square to, bool capture) {
    const int base = capture ? PROMO_CAPTURE_KNIGHT : PROMO_KNIGHT;
    for (const PieceType pt : {QUEEN, ROOK, BISHOP, KNIGHT}) {
      add(Move(from, to, MoveFlag(base + (pt - KNIGHT))));
    }
  }

  void pawn_moves() {
    const int up = us_ == WHITE ? 8 : -8;
    const Bitboard promotion_rank = us_ == WHITE ? RANK_8_BB : RANK_1_BB;
    const Bitboard double_push_rank = us_ == WHITE ? rank_bb(2) : rank_bb(5);  // after 1 step
    const Bitboard empty = ~occupied_;
    const Square ep = pos_.ep_square();

    Bitboard pawns = pos_.pieces(us_, PAWN);
    while (pawns) {
      const Square from = pop_lsb(pawns);

      // Pushes. A pawn is never on its last rank, so from + up stays on the board.
      const Square one = Square(from + up);
      if (empty & square_bb(one)) {
        if (square_bb(one) & promotion_rank) {
          add_promotions(from, one, false);
        } else {
          add(Move(from, one, QUIET));
          const Square two = Square(one + up);
          if ((square_bb(one) & double_push_rank) && (empty & square_bb(two))) {
            add(Move(from, two, DOUBLE_PUSH));
          }
        }
      }

      // Captures.
      Bitboard captures = attacks::pawn(us_, from) & theirs_;
      while (captures) {
        const Square to = pop_lsb(captures);
        if (square_bb(to) & promotion_rank) add_promotions(from, to, true);
        else add(Move(from, to, CAPTURE));
      }

      if (ep != NO_SQUARE && (attacks::pawn(us_, from) & square_bb(ep))) {
        add(Move(from, ep, EN_PASSANT));
      }
    }
  }

  Bitboard piece_attacks(PieceType pt, Square s) const {
    switch (pt) {
      case KNIGHT: return attacks::knight(s);
      case BISHOP: return attacks::bishop(s, occupied_);
      case ROOK: return attacks::rook(s, occupied_);
      case QUEEN: return attacks::queen(s, occupied_);
      case KING: return attacks::king(s);
      default: return 0;
    }
  }

  void piece_moves(PieceType pt) {
    Bitboard pieces = pos_.pieces(us_, pt);
    while (pieces) {
      const Square from = pop_lsb(pieces);
      Bitboard targets = piece_attacks(pt, from) & ~ours_;
      while (targets) {
        const Square to = pop_lsb(targets);
        add(Move(from, to, (theirs_ & square_bb(to)) ? CAPTURE : QUIET));
      }
    }
  }

  // Only called when not in check. The squares the king crosses and lands on must be
  // empty and unattacked; on the queen side b1/b8 must be empty but may be attacked.
  void castling_moves() {
    const bool white = us_ == WHITE;
    const Square king_home = white ? E1 : E8;
    const std::uint8_t rights = pos_.castling_rights();
    if (king_ != king_home) return;

    const Piece rook = make_piece(us_, ROOK);
    const Square f = white ? F1 : F8, g = white ? G1 : G8, h = white ? H1 : H8;
    const Square d = white ? D1 : D8, c = white ? C1 : C8, b = white ? B1 : B8;
    const Square a = white ? A1 : A8;

    if ((rights & (white ? WHITE_OO : BLACK_OO)) && pos_.piece_on(h) == rook &&
        !(occupied_ & (square_bb(f) | square_bb(g))) && !attacked(f, occupied_) &&
        !attacked(g, occupied_)) {
      list_.push(Move(king_, g, KING_CASTLE));
    }

    if ((rights & (white ? WHITE_OOO : BLACK_OOO)) && pos_.piece_on(a) == rook &&
        !(occupied_ & (square_bb(d) | square_bb(c) | square_bb(b))) &&
        !attacked(d, occupied_) && !attacked(c, occupied_)) {
      list_.push(Move(king_, c, QUEEN_CASTLE));
    }
  }

  const Position& pos_;
  MoveList& list_;
  const Color us_, them_;
  const Square king_;
  const Bitboard occupied_, ours_, theirs_;
  const Bitboard checkers_, pinned_;
};

}  // namespace

void generate_legal_moves(const Position& pos, MoveList& list) { Generator(pos, list).run(); }

}  // namespace chardonnay
