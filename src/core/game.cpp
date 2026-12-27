#include "game.h"

#include <algorithm>
#include <cstdio>
#include <sstream>

#include "ai.h"

namespace dama {

std::string Settings::text() const {
    std::ostringstream o;
    o << static_cast<int>(variant) << ' ' << reader << ' ' << human << ' ' << level - 1;
    if (fewer) o << ' ' << fewer;
    return o.str();
}

bool Settings::parse(const std::string& text) {
    int v, r, h, l, f = 0;
    if (std::sscanf(text.c_str(), "%d %d %d %d %d", &v, &r, &h, &l, &f) < 4) return false;
    if (v < 0 || v >= VARIANTS || (h != 1 && h != -1) || l < -1 || l >= LEVELS - 1 || f < -MAX_FEWER || f > MAX_FEWER) return false;
    variant = static_cast<Variant>(v);
    reader = r != 0;
    human = h;
    level = l + 1;
    fewer = f;
    return true;
}

Game::Game(const Settings& s) : s_(s) {
    boards_.push_back(startBoard(rules(), s.fewer));
    hashes_.push_back(hashOf(board(), side()));
    update();
}

bool Game::play(const Move& m) {
    if (result_ != Result::Open) return false;
    const auto same = [&](const Move& x) { return x.len == m.len && x.sameResult(m) && std::equal(m.path, m.path + m.len, x.path); };
    const auto it = std::find_if(legal_.begin(), legal_.end(), same);
    if (it == legal_.end()) return false;
    const Move move = *it;
    Board b = board();
    apply(b, move);
    moves_.push_back(move);
    undone_.clear();
    boards_.push_back(b);
    hashes_.push_back(hashOf(b, side()));
    update();
    return true;
}

void Game::update() {
    legalMoves(rules(), board(), side(), legal_, false);
    result_ = Result::Open;
    end_ = End::None;
    if (legal_.empty()) {
        result_ = side() == WHITE_SIDE ? Result::Black : Result::White;
        end_ = End::Captured;
        for (int8_t p : board().c)
            if (p * side() > 0) end_ = End::Blocked;
        return;
    }
    if (std::count(hashes_.begin(), hashes_.end(), hashes_.back()) >= 3) result_ = Result::Draw, end_ = End::Repeated;
    int quiet = 0;
    for (size_t i = moves_.size(); i-- > 0; ++quiet) {
        const int p = boards_[i].c[moves_[i].from()];
        if (moves_[i].caps || p == 1 || p == -1) break;
    }
    int pieces = 0;
    bool man = false;
    for (int8_t p : board().c) pieces += p != 0, man = man || p == 1 || p == -1;
    if (quiet >= rules().quietPlies || (quiet >= 10 && pieces == 2 && !man)) {
        result_ = Result::Draw;
        if (end_ == End::None) end_ = End::Quiet;
    }
}

int Game::undoCount() const {
    const int n = static_cast<int>(moves_.size());
    if (!s_.reader) return n ? 1 : 0;
    // the last own move and what the reader answered
    for (int i = n - 1; i >= 0; --i)
        if ((i % 2 ? -rules().first : rules().first) == s_.human) return n - i;
    return 0;
}

void Game::undo() {
    for (int k = undoCount(); k > 0; --k) {
        undone_.push_back(moves_.back());
        moves_.pop_back();
        boards_.pop_back();
        hashes_.pop_back();
    }
    update();
}

void Game::redo() {
    std::vector<Move> rest = undone_;
    do {
        const Move m = rest.back();
        rest.pop_back();
        if (!play(m)) return;
        undone_ = rest;
    } while (!rest.empty() && readersTurn());
}

std::string Game::save() const {
    std::ostringstream o;
    o << "dama 1\n" << s_.text() << '\n';
    for (const Move& m : moves_) {
        for (int i = 0; i < m.len; ++i) o << (i ? " " : "") << int(m.path[i]);
        o << " |";
        for (int i = 0; i < m.caps; ++i) o << ' ' << int(m.cap[i]);
        o << '\n';
    }
    if (hinted_) o << "hinted\n";
    o << "end\n";
    return o.str();
}

bool Game::load(const std::string& text, Game& out) {
    std::istringstream in(text);
    std::string line;
    Settings s;
    if (!std::getline(in, line) || line != "dama 1" || !std::getline(in, line) || !s.parse(line)) return false;
    Game g(s);
    while (std::getline(in, line)) {
        if (line == "end") {
            out = g;
            return true;
        }
        if (line == "hinted") {
            g.setHinted();
            continue;
        }
        Move m;
        std::istringstream part(line);
        std::string word;
        bool caps = false;
        while (part >> word) {
            if (word == "|") {
                caps = true;
                continue;
            }
            int v = -1;
            if (std::sscanf(word.c_str(), "%d", &v) != 1 || v < 0 || v > 99 || m.len > 20 || m.caps > 19) return false;
            if (caps) m.cap[m.caps++] = static_cast<uint8_t>(v);
            else m.path[m.len++] = static_cast<uint8_t>(v);
        }
        if (m.len < 2 || !g.play(m)) return false;
    }
    return false;
}

}  // namespace dama
