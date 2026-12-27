// Pictures for the rules: a position on the corner a1 to f6 and the text that belongs to it. White is on the move.
#pragma once
#include <string>
#include <vector>

#include "rules.h"

namespace dama {

const int LESSON_SIDE = 6;

struct Lesson {
    Board board;
    int from;         // the piece whose moves are shown, -1: the pieces that may capture
    std::string key;  // of the text
};
std::vector<Lesson> lessons(const Rules& r);
std::string promotionKey(const Rules& r);

}  // namespace dama
