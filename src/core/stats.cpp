#include "stats.h"

#include <algorithm>
#include <sstream>

namespace dama {

bool Stats::add(const Game& g, int by) {
    const Settings& s = g.settings();
    if (!s.reader || g.result() == Result::Open) return false;
    const Kind kind = g.result() == Result::Draw ? Drawn : (g.result() == Result::White) == (s.human == WHITE_SIDE) ? (g.hinted() ? Hinted : Won) : Lost;
    int& n = n_[s.level][kind];
    n = std::max(0, n + by);
    return true;
}

std::string Stats::text() const {
    std::ostringstream o;
    o << "stats 2\n";
    for (const auto& level : n_) o << level[Won] << ' ' << level[Hinted] << ' ' << level[Lost] << ' ' << level[Drawn] << '\n';
    return o.str();
}

void Stats::parse(const std::string& s) {
    const std::string head = "stats 2\n";
    const bool current = s.compare(0, head.size(), head) == 0;  // version 0.1.5 had neither this line nor Hinted
    std::istringstream in(current ? s.substr(head.size()) : s);
    for (auto& level : n_)
        for (int kind = 0; kind < KINDS; ++kind) {
            level[kind] = 0;
            if ((kind != Hinted || current) && (!(in >> level[kind]) || level[kind] < 0)) level[kind] = 0;
        }
}

}  // namespace dama
