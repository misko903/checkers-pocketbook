// Boards, moves and the four sets of rules. Squares are row * n + column, row 0 is the one of White, a1 is dark.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace dama {

enum class Variant { Slovak, Russian, English, International };
const int VARIANTS = 4;

const int WHITE_SIDE = 1, BLACK_SIDE = -1;

struct Rules {
    int n;              // squares on a side of the board
    int rows;           // rows of men at the start
    bool manBack;       // men capture backwards too
    bool flying;        // kings move any distance
    bool queenFirst;    // a king that can capture goes before a man
    bool most;          // as many pieces as possible must be captured
    bool promoteMid;    // a man that reaches the last row goes on capturing as a king
    int first;          // who begins
    int quietPlies;     // a draw after so many moves of kings without a capture
};
const Rules& rulesOf(Variant v);

struct Board {
    int8_t c[100];  // 0 empty, 1 man, 2 king, negative for Black
    bool operator==(const Board& o) const;
};
// fewer: so many men are missing in the first row of White, of Black when negative; at most MAX_FEWER.
const int MAX_FEWER = 3;
Board startBoard(const Rules& r, int fewer = 0);

struct Move {
    uint8_t len = 0, caps = 0;
    bool promotes = false;
    uint8_t path[22];  // from the first to the last square
    uint8_t cap[21];
    int from() const { return path[0]; }
    int to() const { return path[len - 1]; }
    bool sameResult(const Move& o) const;  // from, to and the captured pieces
};

// All legal moves. With unique only one of those that differ just in the way.
void legalMoves(const Rules& r, const Board& b, int side, std::vector<Move>& out, bool unique);
void apply(Board& b, const Move& m);
// The key of the text why an own piece cannot move now, empty when it can or when there is no such piece.
std::string whyNot(const Rules& r, const Board& b, int side, int sq);

std::string squareName(const Rules& r, int sq);
std::string moveText(const Rules& r, const Move& m);

}  // namespace dama
