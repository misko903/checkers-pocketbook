// What the application needs from the reader: platform_inkview.cpp, on a computer platform_sim.cpp.
// Colours are grey, 0 black to 255 white.
#pragma once
#include <string>
namespace pf {
int width();
int height();
void fill(int x, int y, int w, int h, int grey);
void blit(int x, int y, int w, int h, const unsigned char* pixels);
int textWidth(const std::string& s, int size, bool bold = false);
void text(int x, int y, const std::string& s, int size, int grey, bool bold = false);  // left edge and vertical middle
void update(int x, int y, int w, int h);                            // shows the changed part
void updateAll();                                                   // with the full refresh of e-ink
bool inverted();  // the reader shows everything turned over: its dark mode
void timer(int ms);  // calls App::tick once
void close();
bool openMarket();  // starts PB Community Market; false when it is not installed
std::string version();  // of the application
std::string language();
std::string storage();  // root of the storage of the reader
}  // namespace pf
