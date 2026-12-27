#include "position.h"
#include "test.h"
using namespace dama;
static const Rules &SK = rulesOf(Variant::Slovak), &RU = rulesOf(Variant::Russian), &EN = rulesOf(Variant::English),
                   &INT = rulesOf(Variant::International);
static long perft(const Rules& r, const Board& b, int side, int d) {
    std::vector<Move> m; legalMoves(r, b, side, m, true);
    if (d == 1) return (long)m.size();
    long n = 0; for (auto& x : m) { Board c = b; apply(c, x); n += perft(r, c, -side, d - 1); } return n;
}
static std::string mv(const Rules& r, const char* p, int side = 1, bool u = true) { return movesOf(r, position(r, p), side, u); }

TEST(start) {
    for (int v = 0; v < 4; ++v) {
        const Rules& r = rulesOf((Variant)v); Board b = startBoard(r); int w = 0, k = 0;
        for (int i = 0; i < r.n * r.n; ++i) { w += b.c[i] == 1; k += b.c[i] == -1; if (b.c[i]) CHECK((i / r.n + i % r.n) % 2 == 0); }
        EQ(w, r.n == 10 ? 20 : 12); EQ(k, w);
    }
    EQ(EN.first, -1); EQ(SK.first, 1);
}
// numbers of positions published for these games
TEST(perft_international) { const long e[] = {9, 81, 658, 4265, 27117, 167140, 1049442}; for (int d = 1; d <= 7; ++d) EQ(perft(INT, startBoard(INT), 1, d), e[d - 1]); }
TEST(perft_english) { const long e[] = {7, 49, 302, 1469, 7361, 36768, 179740, 845931}; for (int d = 1; d <= 8; ++d) EQ(perft(EN, startBoard(EN), -1, d), e[d - 1]); }
TEST(perft_russian) { const long e[] = {7, 49, 302, 1469, 7482, 37986, 190146}; for (int d = 1; d <= 7; ++d) EQ(perft(RU, startBoard(RU), 1, d), e[d - 1]); }

TEST(men_go_forward) { EQ(mv(SK, "w c3 b h8"), "c3-b4 c3-d4"); EQ(mv(SK, "w a1 b c5", -1), "c5-b4 c5-d4"); }
TEST(capture_is_mandatory) { EQ(mv(SK, "w c3 g1 b d4"), "c3:e5"); }
TEST(men_capture_backwards_only_in_two_variants) {
    const char* p = "w e5 b d4 h8";
    EQ(mv(SK, p), "e5-d6 e5-f6"); EQ(mv(EN, p), "e5-d6 e5-f6"); EQ(mv(RU, p), "e5:c3"); EQ(mv(INT, p), "e5:c3");
}
TEST(king_has_priority_in_slovak) {
    const char* p = "w c3 Kh2 b d4 f4";  // the king can capture f4, the man d4
    EQ(mv(SK, p), "h2:b8 h2:c7 h2:d6 h2:e5"); EQ(mv(RU, p), "c3:e5:g3 h2:b8 h2:c7 h2:d6 h2:e5");
}
TEST(sequence_must_be_finished) {
    EQ(mv(SK, "w a1 b b2 d4"), "a1:c3:e5"); EQ(mv(SK, "w c1 b d2 d4 f4"), "c1:e3:c5 c1:e3:g5");
}
TEST(most_pieces_in_international) { EQ(mv(INT, "w c3 g3 b d4 h4 f6"), "c3:e5:g7"); EQ(mv(RU, "w c3 g3 b d4 h4 f6"), "c3:e5:g7"); }
TEST(flying_king) {
    EQ(mv(SK, "w Ka1 b d4 h2"), "a1:e5 a1:f6 a1:g7 a1:h8"); EQ(mv(EN, "w Ka1 b d4 h2"), "a1-b2");
    EQ(mv(SK, "w Ka1 b d4 e5"), "a1-b2 a1-c3");
}
TEST(king_lands_where_it_can_go_on) { EQ(mv(SK, "w Ka1 b c3 f4"), "a1:e5:g3 a1:e5:h2"); EQ(mv(RU, "w Ka1 b c3 f4"), "a1:e5:g3 a1:e5:h2"); }
TEST(captured_piece_stays_until_the_end) {
    // the king may not jump over the same piece twice and is stopped by it
    std::vector<Move> m; Board b = position(SK, "w Ka1 b b2 b4 d4 d2"); legalMoves(SK, b, 1, m, true);
    for (auto& x : m) for (int i = 0; i < x.caps; ++i) for (int j = 0; j < i; ++j) CHECK(x.cap[i] != x.cap[j]);
    CHECK(!m.empty());
}
TEST(promotion) {
    Board b = position(RU, "w c7 b h2"); std::vector<Move> m; legalMoves(RU, b, 1, m, true); apply(b, m[0]);
    EQ((int)b.c[m[0].to()], 2);
    // captures into the last row with another piece to capture from there
    const char* p = "w c5 b d6 f6 h2";  // c5:e7, not the last row
    EQ(mv(SK, p), "c5:e7"); EQ(mv(RU, p), "c5:e7:g5");
    const char* q = "w a6 b b7 e7 h2";  // a6:c8, from c8 a king would see d7, e6
    EQ(mv(SK, q), "a6:c8"); EQ(mv(RU, q), "a6:c8");
    const char* s = "w a6 b b7 e6 h2";
    EQ(mv(SK, s), "a6:c8"); EQ(mv(EN, s), "a6:c8"); EQ(mv(RU, s), "a6:c8:f5 a6:c8:g4 a6:c8:h3");
}
TEST(international_no_promotion_on_the_way) {
    Board b = position(INT, "w b8 b c9 e9 h2"); std::vector<Move> m; legalMoves(INT, b, 1, m, true);
    EQ((int)m.size(), 1); EQ(moveText(INT, m[0]), "b8:d10:f8"); apply(b, m[0]); EQ((int)b.c[m[0].to()], 1);
}
TEST(all_ways_are_kept_for_the_player) {
    CHECK(mv(SK, "w Ka1 b c3 g7", 1, false) != ""); 
    const char* p = "w Ka1 b b2 f6"; EQ(mv(SK, p, 1, true), "a1:c3:g7 a1:c3:h8");
    EQ(mv(SK, p, 1, false), "a1:c3:g7 a1:c3:h8 a1:d4:g7 a1:d4:h8 a1:e5:g7 a1:e5:h8");
}
TEST(approved_picture) { EQ(mv(SK, "w c1 e1 g1 b2 d2 h2 a3 b4 e3 g3 Kh6 b b8 d8 f8 h8 a7 c7 g7 b6 f6 d4"), "e3:c5"); }
TEST(why_a_piece_cannot_move) {
    const auto why = [](Variant v, const char* p, const char* sq) { const Rules& r = rulesOf(v); return whyNot(r, position(r, p), 1, (sq[1] - '1') * r.n + sq[0] - 'a'); };
    EQ(why(Variant::Slovak, "w c1 b2 d2 b h8", "c1"), "why_blocked"); EQ(why(Variant::Slovak, "w c1 b2 d2 b h8", "b2"), "");
    EQ(why(Variant::Slovak, "w c1 b2 d2 b h8", "h8"), ""); EQ(why(Variant::Slovak, "w c1 b2 d2 b h8", "e5"), "");
    EQ(why(Variant::Slovak, "w c3 g1 b d4", "g1"), "why_other"); EQ(why(Variant::Slovak, "w c3 g1 b d4", "c3"), "");
    EQ(why(Variant::International, "w a1 c5 g1 b b2 d4", "c5"), "why_most"); EQ(why(Variant::International, "w a1 c5 g1 b b2 d4", "g1"), "why_other");
    const Rules& r = rulesOf(Variant::Slovak); Board b = position(r, "w a1 a3 b b2 b4"); b.c[0] = 2; EQ(whyNot(r, b, 1, 2 * 8), "why_king"); EQ(whyNot(r, b, 1, 0), "");
}
