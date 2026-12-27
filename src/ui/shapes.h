// The pieces, drawn from the side like those of the chess, and the icons of the header.
#pragma once
#include <vector>
namespace shapes {
// Square of size x size on the given background: 1 man, 2 king, negative for the black ones; lines of so many pixels.
std::vector<unsigned char> piece(int kind, int size, int line, int background);
// Four pieces in a row over the choices of a new game; the third one may be black.
std::vector<unsigned char> picture(int width, int height, int line, bool black);
std::vector<unsigned char> home(int size);
}
