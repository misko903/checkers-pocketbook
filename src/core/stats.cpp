#include "stats.h"

#include <algorithm>
#include <sstream>

namespace dama {

bool Stats::add(const Game& g, int by) {
    const Settings& s = g.settings();
    if (!s.reader || g.result() == Result::Open) return false;
    const Kind kind = g.result() == Result::Draw ? Drawn : (g.result() == Result::White) == (s.human == WHITE_SIDE) ? Won : Lost;
    int& n = n_[s.level][kind];
    n = std::max(0, n + by);
    return true;
}

std::string Stats::text() const {
    std::ostringstream o;
    for (const auto& level : n_) o << level[Won] << ' ' << level[Lost] << ' ' << level[Drawn] << '\n';
    return o.str();
}

void Stats::parse(const std::string& s) {
    std::istringstream in(s);
    for (auto& level : n_)
        for (int& n : level)
            if (!(in >> n) || n < 0) n = 0;
}

}  // namespace dama
