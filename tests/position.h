#pragma once
#include <algorithm>
#include <cstring>
#include <sstream>
#include "rules.h"
// "w a1 c3 Kd4 b f6": the pieces of White, then of Black, K before a king
inline dama::Board position(const dama::Rules& r, const std::string& text) {
    dama::Board b; std::memset(b.c, 0, sizeof b.c);
    std::istringstream in(text); std::string t; int side = 1;
    while (in >> t) {
        if (t == "w") { side = 1; continue; }
        if (t == "b") { side = -1; continue; }
        int kind = 1; if (t[0] == 'K') { kind = 2; t = t.substr(1); }
        b.c[(std::stoi(t.substr(1)) - 1) * r.n + (t[0] - 'a')] = static_cast<int8_t>(side * kind);
    }
    return b;
}
inline std::string movesOf(const dama::Rules& r, const dama::Board& b, int side, bool unique = true) {
    std::vector<dama::Move> m; dama::legalMoves(r, b, side, m, unique);
    std::vector<std::string> s; for (auto& x : m) s.push_back(dama::moveText(r, x));
    std::sort(s.begin(), s.end()); std::string out; for (auto& x : s) out += (out.empty() ? "" : " ") + x; return out;
}
