// The opponent: alpha-beta with iterative deepening, table of positions and captures played to the end.
#pragma once
#include <atomic>
#include <cstdint>
#include <random>
#include <vector>

#include "rules.h"

namespace dama {

const int LEVELS = 6;  // the first one is for children, it makes mistakes

uint64_t hashOf(const Board& b, int side);

class Engine {
public:
    Engine();
    // The chosen move, one of legalMoves(unique). history: hashes of the positions that were in the game.
    // stop ends the search early. There has to be a legal move.
    Move think(const Rules& r, const Board& b, int side, int level, const std::vector<uint64_t>& history,
               const std::atomic<bool>& stop);
    int depth() const { return depth_; }  // of the last finished search

private:
    struct Entry {
        uint64_t key = 0;
        int16_t score = 0;
        int8_t depth = -1;
        uint8_t kind = 0, best = 0;
    };
    int search(const Board& b, int side, int depth, int alpha, int beta, int ply);
    int evaluate(const Board& b, int side) const;
    bool timeOut();

    static const int MAX_PLY = 96;
    const Rules* r_ = nullptr;
    const std::atomic<bool>* stop_ = nullptr;
    bool stopped_ = false;
    long long deadline_ = 0;
    unsigned nodes_ = 0;
    int depth_ = 0;
    std::vector<Entry> table_;
    std::vector<uint64_t> line_;  // the positions of the game and of the examined line
    std::vector<Move> moves_[MAX_PLY + 1];
    std::mt19937 random_;
};

}  // namespace dama
