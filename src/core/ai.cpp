#include "ai.h"

#include <algorithm>
#include <chrono>

namespace dama {

namespace {

const int MATE = 20000, INF = 30000;
const size_t TABLE = 1 << 17;

long long nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

struct Keys {
    uint64_t piece[100][5], black;
    Keys() {
        std::mt19937_64 g(20261226);
        for (auto& sq : piece)
            for (auto& k : sq) k = g();
        black = g();
    }
};

struct Level {
    int depth, ms, noise, slips;  // slips: so many moves of a hundred are any legal ones
};
const Level LEVEL[LEVELS] = {{1, 500, 90, 30}, {1, 500, 70, 0}, {3, 800, 25, 0}, {5, 1500, 0, 0}, {9, 2500, 0, 0}, {60, 5000, 0, 0}};

}  // namespace

uint64_t hashOf(const Board& b, int side) {
    static const Keys keys;
    uint64_t h = side < 0 ? keys.black : 0;
    for (int i = 0; i < 100; ++i)
        if (b.c[i]) h ^= keys.piece[i][b.c[i] + 2];
    return h;
}

Engine::Engine() : table_(TABLE), random_(std::random_device()()) {}

bool Engine::timeOut() {
    if (!stopped_ && (++nodes_ & 255) == 0) stopped_ = stop_->load() || nowMs() > deadline_;
    return stopped_;
}

int Engine::evaluate(const Board& b, int side) const {
    const int n = r_->n;
    const int king = r_->flying ? 320 : 140;
    int score = 0;
    for (int row = 0; row < n; ++row)
        for (int col = row % 2; col < n; col += 2) {
            const int p = b.c[row * n + col];
            if (!p) continue;
            const int s = p > 0 ? 1 : -1;
            const int edge = std::min(std::min(col, n - 1 - col), 2);
            if (p == s) {
                const int far = s > 0 ? row : n - 1 - row;
                score += s * (100 + 3 * far + 2 * edge + (far == 0 ? 9 : 0));
            } else {
                score += s * (king + 2 * edge + 2 * std::min(std::min(row, n - 1 - row), 2));
            }
        }
    return score * side;
}

int Engine::search(const Board& b, int side, int depth, int alpha, int beta, int ply) {
    if (timeOut()) return 0;
    const uint64_t key = hashOf(b, side);
    if (std::find(line_.begin(), line_.end(), key) != line_.end()) return 0;
    std::vector<Move>& moves = moves_[ply];
    legalMoves(*r_, b, side, moves, true);
    if (moves.empty()) return -MATE + ply;
    if ((depth <= 0 && !moves[0].caps) || ply >= MAX_PLY - 1) return evaluate(b, side);

    Entry& e = table_[key & (TABLE - 1)];
    size_t first = 0;
    if (e.key == key) {
        if (e.depth >= depth && e.score > -MATE + 200 && e.score < MATE - 200) {
            if (e.kind == 0 || (e.kind == 1 && e.score >= beta) || (e.kind == 2 && e.score <= alpha)) return e.score;
        }
        if (e.best < moves.size()) first = e.best;
    }
    const int startAlpha = alpha;
    const int next = moves.size() == 1 && ply < 40 && depth > 0 ? depth : depth - 1;  // a forced move costs nothing
    int best = -INF;
    size_t bestIndex = first;
    line_.push_back(key);
    for (size_t k = 0; k < moves.size(); ++k) {
        const size_t i = k == 0 ? first : k <= first ? k - 1 : k;
        Board c = b;
        apply(c, moves[i]);
        const int score = -search(c, -side, next, -beta, -alpha, ply + 1);
        if (stopped_) break;
        if (score > best) best = score, bestIndex = i;
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;
    }
    line_.pop_back();
    if (stopped_) return 0;
    e.key = key;
    e.score = static_cast<int16_t>(best);
    e.depth = static_cast<int8_t>(std::max(depth, -100));
    e.kind = best >= beta ? 1 : best <= startAlpha ? 2 : 0;
    e.best = static_cast<uint8_t>(std::min<size_t>(bestIndex, 255));
    return best;
}

Move Engine::think(const Rules& r, const Board& b, int side, int level, const std::vector<uint64_t>& history,
                   const std::atomic<bool>& stop) {
    const Level& l = LEVEL[std::max(0, std::min(level, LEVELS - 1))];
    r_ = &r;
    stop_ = &stop;
    stopped_ = false;
    nodes_ = 0;
    depth_ = 0;
    deadline_ = nowMs() + l.ms;
    std::fill(table_.begin(), table_.end(), Entry());  // the rules may be other ones
    line_ = history;
    const uint64_t key = hashOf(b, side);
    if (line_.empty() || line_.back() != key) line_.push_back(key);

    std::vector<Move> root;
    legalMoves(r, b, side, root, true);
    std::shuffle(root.begin(), root.end(), random_);  // not the same game every time
    if (root.size() == 1 || static_cast<int>(random_() % 100) < l.slips) return root[0];
    Move best = root[0];
    for (int depth = 1; depth <= l.depth; ++depth) {
        int alpha = -INF;
        size_t bestIndex = 0;
        for (size_t i = 0; i < root.size(); ++i) {
            Board c = b;
            apply(c, root[i]);
            const bool noisy = l.noise && depth == l.depth;  // weak levels need the exact value of every move
            int score = -search(c, -side, depth - 1, -INF, noisy ? INF : -alpha, 1);
            if (stopped_) break;
            if (noisy) score += static_cast<int>(random_() % static_cast<unsigned>(l.noise));
            if (score > alpha) alpha = score, bestIndex = i;
        }
        if (stopped_ && bestIndex == 0) break;
        best = root[bestIndex];
        std::rotate(root.begin(), root.begin() + static_cast<long>(bestIndex), root.begin() + static_cast<long>(bestIndex) + 1);
        if (stopped_) break;
        depth_ = depth;
        if (alpha > MATE - 200 || alpha < -MATE + 200) break;
    }
    return best;
}

}  // namespace dama
