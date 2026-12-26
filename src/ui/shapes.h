// The pieces, drawn from the side like those of the chess, and the icons of the header.
#pragma once
#include <vector>
namespace shapes {
// Square of size x size on the given background: 1 man, 2 king, negative for the black ones.
std::vector<unsigned char> piece(int kind, int size, int background);
std::vector<unsigned char> home(int size);
}
