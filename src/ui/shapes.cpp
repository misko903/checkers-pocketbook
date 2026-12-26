#include "shapes.h"

#include <algorithm>
#include <cmath>

namespace shapes {

namespace {

struct P {
    float x, y;
};

float toSegment(float x, float y, P a, P b) {
    const float dx = b.x - a.x, dy = b.y - a.y, px = x - a.x, py = y - a.y;
    const float t = std::max(0.f, std::min(1.f, (px * dx + py * dy) / (dx * dx + dy * dy)));
    return std::hypot(px - t * dx, py - t * dy);
}

class Canvas {
public:
    Canvas(int size, float units, int background)
        : size_(size), scale_(size / units), data_(static_cast<size_t>(size) * size, static_cast<unsigned char>(background)) {}

    // Closed shape with rounded corners and an outline inside of its edge.
    void polygon(const std::vector<P>& p, float round, int fill, float line, int ink) {
        shape(p, round, [&](float x, float y) {
            float d = 1e9f;
            bool in = false;
            for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
                d = std::min(d, toSegment(x, y, p[j], p[i]));
                if ((p[i].y > y) != (p[j].y > y) && x < (p[j].x - p[i].x) * (y - p[i].y) / (p[j].y - p[i].y) + p[i].x) in = !in;
            }
            return (in ? -d : d) - round;
        }, fill, line, ink);
    }
    void circle(P c, float r, int fill, float line, int ink) {
        shape({c}, r, [&](float x, float y) { return std::hypot(x - c.x, y - c.y) - r; }, fill, line, ink);
    }
    void path(const std::vector<P>& p, float thick, int ink) {
        shape(p, thick / 2, [&](float x, float y) {
            float d = 1e9f;
            for (size_t i = 1; i < p.size(); ++i) d = std::min(d, toSegment(x, y, p[i - 1], p[i]));
            return d - thick / 2;
        }, ink, 0, ink);
    }
    std::vector<unsigned char> take() { return std::move(data_); }

private:
    static float share(float d) { return std::max(0.f, std::min(1.f, .5f - d)); }
    template <class F>
    void shape(const std::vector<P>& p, float margin, F distance, int fill, float line, int ink) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (P a : p) x0 = std::min(x0, a.x), y0 = std::min(y0, a.y), x1 = std::max(x1, a.x), y1 = std::max(y1, a.y);
        const auto px = [&](float v) { return std::max(0, std::min(size_, static_cast<int>(v * scale_))); };
        const int top = px(y0 - margin - 1), bottom = px(y1 + margin + 2), left = px(x0 - margin - 1), right = px(x1 + margin + 2);
        for (int y = top; y < bottom; ++y)
            for (int x = left; x < right; ++x) {
                const float d = distance((x + .5f) / scale_, (y + .5f) / scale_);
                const float outer = share(d * scale_), inner = share((d + line) * scale_);
                if (outer <= 0) continue;
                unsigned char& v = data_[static_cast<size_t>(y) * size_ + x];
                const float colour = ink + (fill - ink) * inner;
                v = static_cast<unsigned char>(v + (colour - v) * outer + .5f);
            }
    }
    int size_;
    float scale_;
    std::vector<unsigned char> data_;
};

std::vector<P> box(float x0, float y0, float x1, float y1) { return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}; }

}  // namespace

std::vector<unsigned char> piece(int kind, int size, int background) {
    Canvas c(size, 105, background);
    const bool black = kind < 0;
    const int fill = black ? 0 : 255;
    const float line = 2.6f;
    if (kind == 1 || kind == -1) {
        c.polygon({{49, 38}, {56, 38}, {59, 54}, {71, 72}, {34, 72}, {46, 54}}, 2, fill, line, 0);
        c.circle({52.5f, 28}, 11.5f, fill, line, 0);
        c.polygon(box(28, 75, 77, 85), 2, fill, line, 0);
        if (black) c.path({{35, 74}, {70, 74}}, 1.8f, 255);
    } else {
        c.polygon({{42, 62}, {63, 62}, {66, 70}, {73, 79}, {32, 79}, {39, 70}}, 1.5f, fill, line, 0);
        c.polygon({{22, 30}, {35, 43}, {37, 22}, {47, 41}, {52.5f, 17}, {58, 41}, {68, 22}, {70, 43}, {83, 30}, {69, 58}, {36, 58}},
                  1, fill, line, 0);
        for (P ball : {P{22, 28}, P{37, 20}, P{52.5f, 15}, P{68, 20}, P{83, 28}}) c.circle(ball, 4.8f, fill, line, 0);
        c.polygon(box(36, 58, 69, 63), 2, fill, line, 0);
        c.polygon(box(27, 82, 78, 92), 2, fill, line, 0);
        if (black) {
            c.path({{38, 56.5f}, {67, 56.5f}}, 1.8f, 255);
            c.path({{33, 81}, {72, 81}}, 1.8f, 255);
        }
    }
    return c.take();
}

std::vector<unsigned char> home(int size) {
    Canvas c(size, 64, 255);
    c.path({{5, 61}, {5, 24}, {32, 3}, {59, 24}, {59, 61}, {41, 61}, {41, 37}, {23, 37}, {23, 61}, {5, 61}}, 3, 0);
    return c.take();
}

}  // namespace shapes
