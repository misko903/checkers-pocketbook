// Won, lost and drawn games against the reader on every level.
#pragma once
#include <string>

#include "ai.h"
#include "game.h"

namespace dama {

class Stats {
public:
    enum Kind { Won, Hinted, Lost, Drawn, KINDS };  // Hinted: won with a suggested move
    int count(int level, Kind kind) const { return n_[level][kind]; }
    // A finished game against the reader; by -1 takes it back. Any other game changes nothing and returns false.
    bool add(const Game& g, int by);
    std::string text() const;
    void parse(const std::string& s);

private:
    int n_[LEVELS][KINDS] = {};
};

}  // namespace dama
