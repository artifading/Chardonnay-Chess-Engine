// Unit tests: types, bitboards, FEN, UCI, make/unmake and move generation basics.

#include <sstream>

#include "bitboard.h"
#include "movegen.h"
#include "position.h"
#include "test.h"
#include "types.h"
#include "uci.h"

using namespace chardonnay;

// --- Types & bitboards ------------------------------------------------------

TEST(square_helpers) {
  CHECK_EQ(make_square(4, 3), E4);
  CHECK_EQ(file_of(E4), 4);
  CHECK_EQ(rank_of(E4), 3);
  CHECK_EQ(square_to_string(A1), "a1");
  CHECK_EQ(square_to_string(H8), "h8");
  CHECK_EQ(square_to_string(NO_SQUARE), "-");
}

TEST(piece_helpers) {
  CHECK_EQ(make_piece(BLACK, QUEEN), B_QUEEN);
  CHECK_EQ(color_of(B_KNIGHT), BLACK);
  CHECK_EQ(type_of(W_ROOK), ROOK);
  CHECK_EQ(~WHITE, BLACK);
}

TEST(bitboard_operations) {
  Bitboard b = square_bb(C3) | square_bb(F7) | square_bb(H8);
  CHECK_EQ(popcount(b), 3);
  CHECK_EQ(lsb(b), C3);
  CHECK_EQ(pop_lsb(b), C3);
  CHECK_EQ(pop_lsb(b), F7);
  CHECK_EQ(pop_lsb(b), H8);
  CHECK_EQ(b, 0ULL);
  CHECK_EQ(popcount(file_bb(0) | rank_bb(0)), 15);
}

TEST(move_encoding) {
  const Move quiet(E2, E4, DOUBLE_PUSH);
  CHECK_EQ(quiet.from(), E2);
  CHECK_EQ(quiet.to(), E4);
  CHECK(!quiet.is_capture());
  CHECK_EQ(quiet.to_uci(), "e2e4");

  const Move promo(B7, A8, PROMO_CAPTURE_KNIGHT);
  CHECK(promo.is_capture());
  CHECK(promo.is_promotion());
  CHECK_EQ(promo.promotion_type(), KNIGHT);
  CHECK_EQ(promo.to_uci(), "b7a8n");

  CHECK(Move(E1, G1, KING_CASTLE).is_castle());
  CHECK_EQ(Move{}.to_uci(), "0000");
}

// --- FEN ----------------------------------------------------------------------

TEST(fen_round_trip) {
  const char* fens[] = {
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
      "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
      "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
      "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3",
      "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
  };
  for (const char* fen : fens) {
    Position pos;
    CHECK(pos.set_fen(fen));
    CHECK_EQ(pos.fen(), std::string(fen));
  }
}

TEST(fen_fields_parsed) {
  Position pos;
  CHECK(pos.set_fen("rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQk f6 0 3"));
  CHECK_EQ(pos.side_to_move(), WHITE);
  CHECK_EQ(pos.castling_rights(), WHITE_OO | WHITE_OOO | BLACK_OO);
  CHECK_EQ(pos.ep_square(), F6);
  CHECK_EQ(pos.fullmove_number(), 3);
  CHECK_EQ(pos.piece_on(E5), W_PAWN);
  CHECK_EQ(pos.piece_on(D8), B_QUEEN);
  CHECK_EQ(popcount(pos.occupied()), 32);
  CHECK_EQ(popcount(pos.pieces(BLACK, PAWN)), 8);
}

TEST(fen_counters_optional) {
  Position pos;
  CHECK(pos.set_fen("8/8/8/8/8/8/8/K6k b - -"));
  CHECK_EQ(pos.halfmove_clock(), 0);
  CHECK_EQ(pos.fullmove_number(), 1);
}

TEST(fen_rejects_malformed) {
  const char* bad[] = {
      "",
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP w KQkq - 0 1",            // 7 ranks
      "rnbqkbnr/pppppppp/9/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",   // rank too long
      "rnbqkbnr/ppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",    // rank too short
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1",   // bad side
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkX - 0 1",   // bad castling
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e4 0 1",  // bad ep square
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQ1BNR w kq - 0 1",     // no white king
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - x 1",   // bad counter
  };
  for (const char* fen : bad) {
    Position pos;
    CHECK(!pos.set_fen(fen));
  }
}

// --- UCI ----------------------------------------------------------------------

TEST(uci_handshake) {
  std::istringstream in("uci\nisready\nquit\n");
  std::ostringstream out;
  Uci(in, out).loop();
  const std::string s = out.str();
  CHECK(s.find("id name Chardonnay") != std::string::npos);
  CHECK(s.find("uciok") != std::string::npos);
  CHECK(s.find("readyok") != std::string::npos);
}

TEST(uci_position_fen) {
  std::istringstream in("position fen 8/8/8/4k3/8/8/8/4K3 b - - 5 40\nd\n");
  std::ostringstream out;
  Uci(in, out).loop();
  CHECK(out.str().find("Fen: 8/8/8/4k3/8/8/8/4K3 b - - 5 40") != std::string::npos);
}

TEST(uci_position_moves) {
  // Includes a capture, castling and a pawn double push.
  std::istringstream in(
      "position startpos moves e2e4 d7d5 e4d5 g8f6 g1f3 f6d5 f1c4 e7e6 e1g1 c7c5\nd\n");
  std::ostringstream out;
  Uci(in, out).loop();
  CHECK(out.str().find("Fen: rnbqkb1r/pp3ppp/4p3/2pn4/2B5/5N2/PPPP1PPP/RNBQ1RK1 w kq c6 0 6") !=
        std::string::npos);
}

TEST(uci_rejects_illegal_move) {
  std::istringstream in("position startpos moves e2e5\n");
  std::ostringstream out;
  Uci(in, out).loop();
  CHECK(out.str().find("illegal move: e2e5") != std::string::npos);
}

// --- Make / unmake --------------------------------------------------------------

TEST(make_unmake_restores_position) {
  Position pos;
  CHECK(pos.set_fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"));
  const std::string before = pos.fen();
  MoveList moves;
  generate_legal_moves(pos, moves);
  CHECK_EQ(moves.size(), 48);
  for (const Move m : moves) {
    UndoInfo undo;
    pos.make_move(m, undo);
    CHECK(pos.fen() != before);
    pos.unmake_move(m, undo);
    CHECK_EQ(pos.fen(), before);
  }
}

TEST(checkmate_and_stalemate_have_no_moves) {
  Position mate, stalemate;
  CHECK(mate.set_fen("rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3"));
  CHECK(stalemate.set_fen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"));
  MoveList a, b;
  generate_legal_moves(mate, a);
  generate_legal_moves(stalemate, b);
  CHECK(a.empty() && mate.in_check());
  CHECK(b.empty() && !stalemate.in_check());
}

int main() { return test::run_all_tests(); }
