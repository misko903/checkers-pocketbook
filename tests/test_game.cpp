#include "ai.h"
#include "game.h"
#include "position.h"
#include "stats.h"
#include "test.h"
using namespace dama;
static std::atomic<bool> go{false};
static Move best(Variant v, const char* p, int side, int level) {
    Engine e; const Rules& r = rulesOf(v); return e.think(r, position(r, p), side, level, {}, go);
}
TEST(engine_wins_a_piece) {
    // d4-e5 or d4-c5 give a man; the trap f2-g3 is a loss too: the engine must keep everything
    Move m = best(Variant::Slovak, "w a1 c1 b e7 h8 g5", 1, 4); CHECK(m.len == 2);
    // two for one: e3-d4 c5:e3 f2:d4:... 
    m = best(Variant::Slovak, "w e3 f2 b c5 e7 a7", 1, 4); CHECK(m.len >= 2);
}
TEST(engine_wins_at_once) {
    // a man on b4 leaves Black without a move
    EQ(best(Variant::Slovak, "w a3 c3 b a5", 1, 3).to(), 3 * 8 + 1);
}
static Result match(Variant v, int white, int black) {
    Engine e; Settings s; s.variant = v; s.reader = false; Game g(s);
    while (g.result() == Result::Open && g.moves().size() < 400)
        if (!g.play(e.think(g.rules(), g.board(), g.side(), g.side() > 0 ? white : black, g.history(), go))) { CHECK(false); break; }
    CHECK(g.result() != Result::Open);
    Game copy; CHECK(Game::load(g.save(), copy)); CHECK(copy.board() == g.board()); CHECK(copy.result() == g.result());
    return g.result();
}
static void levels(int v) {
    int strong = 0, weak = 0;
    for (int i = 0; i < 6; ++i) {
        Result r = match((Variant)v, i % 2 ? 3 : i % 4 / 2, i % 2 ? i / 2 % 2 : 3);
        if (r == Result::Draw) continue;
        ((r == Result::White) == (i % 2 == 1) ? strong : weak)++;
    }
    std::printf("  rules %d: level 4 won %d, levels 1 and 2 won %d of 6\n", v, strong, weak);
    CHECK(strong > weak);
}
TEST(whole_games_slovak) { levels(0); }
TEST(whole_games_russian) { levels(1); }
TEST(whole_games_english) { levels(2); }
TEST(whole_games_international) { levels(3); }
TEST(undo) {
    Settings s; Game g(s); CHECK(!g.canUndo());
    g.play(g.legal()[0]); CHECK(g.readersTurn()); g.undo(); EQ((int)g.moves().size(), 0);
    g.play(g.legal()[0]); g.play(g.legal()[0]); CHECK(!g.readersTurn()); g.undo(); EQ((int)g.moves().size(), 0);
    s.human = -1; Game h(s); CHECK(h.readersTurn()); h.play(h.legal()[0]); CHECK(!h.canUndo());
    h.play(h.legal()[0]); h.play(h.legal()[0]); h.undo(); EQ((int)h.moves().size(), 1);
    s.reader = false; Game t(s); t.play(t.legal()[0]); t.play(t.legal()[0]); t.undo(); EQ((int)t.moves().size(), 1);
}
TEST(damaged_save) {
    Game g; g.play(g.legal()[0]); std::string t = g.save(); Game o; CHECK(Game::load(t, o));
    CHECK(!Game::load(t.substr(0, t.size() - 5), o)); CHECK(!Game::load("", o)); CHECK(!Game::load("dama 1\n9 1 1 1\nend\n", o));
    CHECK(!Game::load("dama 1\n0 1 1 1\n0 99 |\nend\n", o));
}
TEST(english_black_begins) { Settings s; s.variant = Variant::English; Game g(s); CHECK(g.readersTurn()); }
TEST(level_is_stored_as_before) {
    Settings s; CHECK(s.parse("0 1 1 1")); EQ(s.level, 2); EQ(s.text(), "0 1 1 1");
    CHECK(s.parse("0 1 1 -1")); EQ(s.level, 0); CHECK(s.parse("0 1 1 4")); EQ(s.level, 5); CHECK(!s.parse("0 1 1 5")); CHECK(!s.parse("0 1 1 -2"));
}
TEST(statistics) {
    Settings s; s.level = 1; Game g(s); Stats st; CHECK(!st.add(g, 1)); Engine e;
    while (g.result() == Result::Open) g.play(e.think(g.rules(), g.board(), g.side(), 2, g.history(), go));
    CHECK(st.add(g, 1)); CHECK(st.add(g, 1));
    const auto kind = g.result() == Result::Draw ? Stats::Drawn : g.result() == Result::White ? Stats::Won : Stats::Lost;
    EQ(st.count(1, kind), 2); Stats o; o.parse(st.text()); EQ(o.text(), st.text());
    o.add(g, -1); o.add(g, -1); o.add(g, -1); EQ(o.text(), Stats().text()); o.parse("x"); EQ(o.text(), Stats().text());
}
TEST(redo) {
    Settings s; Game g(s); CHECK(!g.canRedo());
    g.play(g.legal()[0]); g.play(g.legal()[0]); g.play(g.legal()[1]); g.play(g.legal()[0]); const std::string whole = g.save();
    g.undo(); g.undo(); EQ((int)g.moves().size(), 0); g.redo(); EQ((int)g.moves().size(), 2); CHECK(g.canRedo()); g.redo(); EQ(g.save(), whole); CHECK(!g.canRedo());
    g.undo(); g.play(g.legal()[0]); CHECK(!g.canRedo());
}
