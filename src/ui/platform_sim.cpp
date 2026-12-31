// The application on a computer: commands from the standard input, drawing written down for tools/sim.py.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <thread>

#include "app.h"
#include "platform.h"

namespace {
int W = 1072, H = 1448;
bool waiting = false, closed = false;
std::map<unsigned, int> advance[2];  // of the regular and of the bold letters
const char* env(const char* n, const char* d) { const char* v = std::getenv(n); return v ? v : d; }
}

namespace pf {
int width() { return W; }
int height() { return H; }
void fill(int x, int y, int w, int h, int g) { std::printf("F %d %d %d %d %d\n", x, y, w, h, g); }
void blit(int x, int y, int w, int h, const unsigned char* p) {
    std::printf("B %d %d %d %d ", x, y, w, h);
    for (int i = 0; i < w * h; ++i) std::printf("%02x", p[i]);
    std::printf("\n");
}
int textWidth(const std::string& s, int size, bool bold) {
    long sum = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : 3;
        unsigned cp = n == 1 ? c : n == 2 ? c & 31 : c & 15;
        for (int k = 1; k < n; ++k) cp = cp << 6 | (static_cast<unsigned char>(s[i + k]) & 63);
        sum += advance[bold][cp];
        i += n;
    }
    return static_cast<int>((sum * size + 999) / 1000);
}
void text(int x, int y, const std::string& s, int size, int g, bool bold) { std::printf("T %d %d %d %d %d %s\n", x, y, size, g, bold, s.c_str()); }
void update(int x, int y, int w, int h) { std::printf("U %d %d %d %d\n", x, y, w, h); }
void updateAll() { std::printf("U 0 0 %d %d full\n", W, H); }
bool inverted() { return std::getenv("SIM_DARK") != nullptr; }
void timer(int) { waiting = true; }
void close() { closed = true; std::printf("closed\n"); }
bool openMarket() {
    const bool there = std::ifstream(storage() + "/applications/market.app").good();
    if (there) std::printf("market\n");
    return there;
}
std::string version() { return "1.2.3"; }
std::string language() { return env("SIM_LANG", "sk"); }
std::string storage() { return env("SIM_STORAGE", "build/storage"); }
}

int main() {
    std::sscanf(env("SIM_SIZE", "1072x1448"), "%dx%d", &W, &H);
    std::ifstream f("build/roboto.txt");
    for (unsigned c; f >> c;) f >> advance[0][c] >> advance[1][c];
    dama::App app;
    app.start();
    app.show();
    if (!std::getenv("SIM_SPLASH")) waiting = false, app.tick();  // most scripts begin after the first picture
    std::string line;
    while (!closed && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string cmd, name;
        int x = 0, y = 0;
        in >> cmd;
        if (cmd == "tap") { in >> x >> y; app.tap(x, y); }
        else if (cmd == "back") app.back();
        else if (cmd == "pause") std::this_thread::sleep_for(std::chrono::seconds(1));
        else if (cmd == "menu") app.menu();
        else if (cmd == "home") app.home();
        else if (cmd == "previous") app.previous();
        else if (cmd == "next") app.next();
        else if (cmd == "tick") { waiting = false; app.tick(); }
        else if (cmd == "wait") while (waiting && !closed) { std::this_thread::sleep_for(std::chrono::milliseconds(50)); waiting = false; app.tick(); }
        else if (cmd == "kill") { std::fflush(stdout); std::_Exit(0); }  // as when the battery dies
        else if (cmd == "shot") { in >> name; std::printf("S %s\n", name.c_str()); }
    }
    app.exit();
}
