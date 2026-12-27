#include "rules.h"

#include <algorithm>
#include <cstring>

namespace dama {

const Rules& rulesOf(Variant v) {
    static const Rules all[] = {
        // n rows back   flying queen  most   mid    first       quiet
        {8, 3, false, true, true, false, false, WHITE_SIDE, 60},
        {8, 3, true, true, false, false, true, WHITE_SIDE, 30},
        {8, 3, false, false, false, false, false, BLACK_SIDE, 80},
        {10, 4, true, true, false, true, false, WHITE_SIDE, 50},
    };
    return all[static_cast<int>(v)];
}

bool Board::operator==(const Board& o) const { return std::memcmp(c, o.c, sizeof c) == 0; }

Board startBoard(const Rules& r, int fewer) {
    Board b;
    std::memset(b.c, 0, sizeof b.c);
    for (int row = 0; row < r.n; ++row)
        for (int col = row % 2; col < r.n; col += 2)
            b.c[row * r.n + col] = row < r.rows ? 1 : row >= r.n - r.rows ? -1 : 0;
    // the middle of the first row goes first: the way to a king is open there
    for (int i = 0; i < (fewer < 0 ? -fewer : fewer); ++i) {
        const int sq = 2 * ((i + 1) % 3);  // c1, e1, a1
        b.c[fewer > 0 ? sq : r.n * r.n - 1 - sq] = 0;
    }
    return b;
}

bool Move::sameResult(const Move& o) const {
    if (caps != o.caps || from() != o.from() || to() != o.to()) return false;
    for (int i = 0; i < caps; ++i)
        if (!std::memchr(o.cap, cap[i], o.caps)) return false;
    return true;
}

namespace {

const int DR[] = {1, 1, -1, -1}, DC[] = {-1, 1, -1, 1};

struct Generator {
    const Rules& r;
    Board b;  // without the moving piece; the captured ones stay, they block the way
    int side;
    std::vector<Move>& out;
    Move m;

    bool inside(int row, int col) const { return row >= 0 && row < r.n && col >= 0 && col < r.n; }
    int lastRow() const { return side > 0 ? r.n - 1 : 0; }
    bool enemy(int sq) const { return b.c[sq] * side < 0 && !std::memchr(m.cap, sq, m.caps); }

    // Captures from sq on; false when there is none.
    bool captures(int sq, bool king) {
        const int row = sq / r.n, col = sq % r.n;
        if (m.caps >= 20) return false;
        bool any = false;
        for (int d = 0; d < 4; ++d) {
            if (!king && !r.manBack && DR[d] != side) continue;
            int y = row + DR[d], x = col + DC[d];
            if (king && r.flying)
                while (inside(y, x) && !b.c[y * r.n + x]) y += DR[d], x += DC[d];
            if (!inside(y, x) || !enemy(y * r.n + x)) continue;
            const int victim = y * r.n + x;
            int landing[10], count = 0;
            for (y += DR[d], x += DC[d]; inside(y, x) && !b.c[y * r.n + x]; y += DR[d], x += DC[d]) {
                landing[count++] = y * r.n + x;
                if (!(king && r.flying)) break;
            }
            if (!count) continue;
            any = true;
            m.cap[m.caps++] = static_cast<uint8_t>(victim);
            bool ends[10], further = false;
            for (int i = 0; i < count; ++i) {
                const int to = landing[i];
                const bool last = !king && to / r.n == lastRow();
                const bool promoted = m.promotes;
                m.path[m.len++] = static_cast<uint8_t>(to);
                if (last && r.promoteMid) m.promotes = true;
                // without capturing backwards the move of a man ends in the last row
                ends[i] = (last && !r.manBack) || !captures(to, king || (last && r.promoteMid));
                further = further || !ends[i];
                --m.len;
                m.promotes = promoted;
            }
            // the king has to stop where it can go on, if there is such a square
            for (int i = 0; i < count && !further; ++i) {
                m.path[m.len++] = static_cast<uint8_t>(landing[i]);
                const bool promoted = m.promotes;
                if (!king && landing[i] / r.n == lastRow()) m.promotes = true;
                out.push_back(m);
                m.promotes = promoted;
                --m.len;
            }
            --m.caps;
        }
        return any;
    }

    void steps(int sq, bool king) {
        for (int d = 0; d < 4; ++d) {
            if (!king && DR[d] != side) continue;
            for (int y = sq / r.n + DR[d], x = sq % r.n + DC[d]; inside(y, x) && !b.c[y * r.n + x]; y += DR[d], x += DC[d]) {
                m.path[1] = static_cast<uint8_t>(y * r.n + x);
                m.len = 2;
                m.promotes = !king && y == lastRow();
                out.push_back(m);
                if (!(king && r.flying)) break;
            }
        }
    }
};

}  // namespace

void legalMoves(const Rules& r, const Board& board, int side, std::vector<Move>& out, bool unique) {
    out.clear();
    Generator g{r, board, side, out, Move()};
    const int count = r.n * r.n;
    for (int pass = 0; pass < 2; ++pass) {  // kings, then men
        for (int sq = 0; sq < count; ++sq) {
            const int p = board.c[sq] * side;
            if (p != 2 - pass) continue;
            g.m = Move();
            g.m.path[g.m.len++] = static_cast<uint8_t>(sq);
            g.b.c[sq] = 0;
            g.captures(sq, p == 2);
            g.b.c[sq] = board.c[sq];
        }
        if (r.queenFirst && !out.empty()) break;
    }
    if (!out.empty()) {
        if (r.most) {
            int most = 0;
            for (const Move& m : out) most = std::max<int>(most, m.caps);
            out.erase(std::remove_if(out.begin(), out.end(), [most](const Move& m) { return m.caps < most; }), out.end());
        }
        if (unique && out.size() > 1) {
            size_t kept = 0;
            for (size_t i = 0; i < out.size(); ++i) {
                bool known = false;
                for (size_t j = 0; j < kept && !known; ++j) known = out[j].sameResult(out[i]);
                if (!known) out[kept++] = out[i];
            }
            out.resize(kept);
        }
        return;
    }
    for (int sq = 0; sq < count; ++sq) {
        const int p = board.c[sq] * side;
        if (p <= 0) continue;
        g.m = Move();
        g.m.path[0] = static_cast<uint8_t>(sq);
        g.steps(sq, p == 2);
    }
}

void apply(Board& b, const Move& m) {
    int8_t p = b.c[m.from()];
    b.c[m.from()] = 0;
    for (int i = 0; i < m.caps; ++i) b.c[m.cap[i]] = 0;
    if (m.promotes && (p == 1 || p == -1)) p = static_cast<int8_t>(p * 2);
    b.c[m.to()] = p;
}

std::string whyNot(const Rules& r, const Board& b, int side, int sq) {
    if (b.c[sq] * side <= 0) return "";
    const auto from = [sq](const std::vector<Move>& moves) {
        for (const Move& m : moves)
            if (m.from() == sq) return true;
        return false;
    };
    std::vector<Move> moves;
    legalMoves(r, b, side, moves, true);
    if (moves.empty() || from(moves)) return "";
    if (!moves[0].caps) return "why_blocked";
    if (r.queenFirst && b.c[sq] == side && b.c[moves[0].from()] == 2 * side) return "why_king";
    Rules any = r;
    any.most = false;
    legalMoves(any, b, side, moves, true);
    return from(moves) ? "why_most" : "why_other";
}

std::string squareName(const Rules& r, int sq) {
    return std::string(1, static_cast<char>('a' + sq % r.n)) + std::to_string(sq / r.n + 1);
}

std::string moveText(const Rules& r, const Move& m) {
    std::string s;
    for (int i = 0; i < m.len; ++i) s += (i ? (m.caps ? ":" : "-") : "") + squareName(r, m.path[i]);
    return s;
}

}  // namespace dama
