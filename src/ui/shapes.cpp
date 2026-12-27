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
    Canvas(int width, int height, float scale, int background)
        : width_(width), height_(height), scale_(scale),
          data_(static_cast<size_t>(width) * height, static_cast<unsigned char>(background)) {}

    // What is drawn from now on is moved, in units.
    void move(float x, float y) { moved_ = {x, y}; }
    float pixels(int n) const { return n / scale_; }
    // The nearest place where a level or upright line of so many pixels has sharp edges.
    float snapX(float x, int line) const { return snap(x + moved_.x, line) - moved_.x; }
    float snapY(float y, int line) const { return snap(y + moved_.y, line) - moved_.y; }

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
    float snap(float v, int line) const { return (std::round(v * scale_ - line / 2.f) + line / 2.f) / scale_; }
    static float share(float d) { return std::max(0.f, std::min(1.f, .5f - d)); }
    template <class F>
    void shape(const std::vector<P>& p, float margin, F distance, int fill, float line, int ink) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (P a : p) x0 = std::min(x0, a.x), y0 = std::min(y0, a.y), x1 = std::max(x1, a.x), y1 = std::max(y1, a.y);
        const auto px = [&](float v, float moved, int end) { return std::max(0, std::min(end, static_cast<int>((v + moved) * scale_))); };
        const int top = px(y0 - margin - 1, moved_.y, height_), bottom = px(y1 + margin + 2, moved_.y, height_);
        const int left = px(x0 - margin - 1, moved_.x, width_), right = px(x1 + margin + 2, moved_.x, width_);
        for (int y = top; y < bottom; ++y)
            for (int x = left; x < right; ++x) {
                const float d = distance((x + .5f) / scale_ - moved_.x, (y + .5f) / scale_ - moved_.y);
                const float outer = share(d * scale_), inner = share((d + line) * scale_);
                if (outer <= 0) continue;
                unsigned char& v = data_[static_cast<size_t>(y) * width_ + x];
                const float colour = ink + (fill - ink) * inner;
                v = static_cast<unsigned char>(v + (colour - v) * outer + .5f);
            }
    }
    int width_, height_;
    float scale_;
    P moved_ = {0, 0};
    std::vector<unsigned char> data_;
};

const float MIDDLE = 52.5f;  // the pieces stand in a square of 105 units, as the squares of the chess have pixels
const float FOOT_MAN = 89.5f, FOOT_KING = 100.7f;

// All shapes are closed by a line that has its middle on the given points. Neighbours share the same points, so that
// every line of a piece is as thick as the others.
struct Pen {
    Canvas& c;
    bool black;
    int pixels;  // thickness of the lines
    float line() const { return c.pixels(pixels); }
    float y(float v) const { return c.snapY(v, pixels); }
    void polygon(const std::vector<P>& p) const { c.polygon(p, line() / 2, black ? 0 : 255, line(), 0); }
    void circle(P p, float r) const { c.circle(p, r + line() / 2, black ? 0 : 255, line(), 0); }
    void gap(P a, P b) const {  // parts of a black piece are separated by white lines
        if (black) c.path({a, b}, line(), 255);
    }
    void gap(float at, float half) const { gap({MIDDLE - half, at}, {MIDDLE + half, at}); }
    // A step of the foot: straight below, round corners above.
    void step(float top, float bottom, float half, float r) const {
        half = MIDDLE - c.snapX(MIDDLE - half, pixels);
        std::vector<P> p = {{MIDDLE - half, bottom}};
        for (int side : {-1, 1})
            for (int i = 0; i <= 8; ++i) {
                const float a = (side < 0 ? i : 8 - i) * 1.5708f / 8;
                p.push_back({MIDDLE + side * (half - r + r * std::cos(a)), top + r - r * std::sin(a)});
            }
        p.push_back({MIDDLE + half, bottom});
        polygon(p);
    }
};

void man(const Pen& pen) {
    const float upper = pen.y(68), lower = pen.y(76.1f);
    pen.polygon({{48.3f, 35}, {56.7f, 35}, {66.8f, upper}, {38.2f, upper}});
    pen.circle({MIDDLE, 26.7f}, 9.6f);
    pen.step(upper, lower, 21.3f, 5);
    pen.step(lower, pen.y(FOOT_MAN), 28, 7);
    pen.gap(pen.y(37), 4.5f);
    pen.gap(upper, 17);
    pen.gap(lower, 22);
}

void king(const Pen& pen) {
    const float collar = pen.y(55.7f), neck = pen.y(61.7f), foot = pen.y(88);
    const P ball = {MIDDLE, 37.9f};
    const float r = 23.7f;
    std::vector<P> dome = {{66, 50}, {39, 50}};  // of the ball only the part over the crown is seen
    for (int i = 0; i <= 24; ++i) {
        const float a = 3.0f - (3.0f - .14f) * i / 24;
        dome.push_back({ball.x + r * std::cos(a), ball.y - r * std::sin(a)});
    }
    pen.polygon(dome);
    const std::vector<P> top = {{21.4f, 23.1f}, {33.7f, 35.4f}, {31.3f, 13.9f}, {44.3f, 32.6f}, {52.5f, 9.4f},
                                {60.7f, 32.6f}, {73.7f, 13.9f}, {71.3f, 35.4f}, {83.6f, 23.1f}};
    std::vector<P> crown = top;
    crown.push_back({67.4f, collar});
    crown.push_back({37.6f, collar});
    pen.polygon(crown);
    for (size_t i = 1; i < top.size(); ++i) {  // a black crown is seen against the ball by its white edge
        std::vector<P> inside;
        for (int k = 0; k <= 60; ++k) {
            const P p = {top[i - 1].x + (top[i].x - top[i - 1].x) * k / 60, top[i - 1].y + (top[i].y - top[i - 1].y) * k / 60};
            if (std::hypot(p.x - ball.x, p.y - ball.y) < r) inside.push_back(p);
        }
        if (inside.size() > 1) pen.gap(inside.front(), inside.back());
    }
    std::vector<P> body;
    for (int i = 0; i <= 10; ++i) {
        const float t = i / 10.f;
        body.push_back({MIDDLE + 11.3f + 1.6f * t + 5.3f * t * t, neck + (foot - neck) * t});
    }
    for (int i = 10; i >= 0; --i) body.push_back({2 * MIDDLE - body[i].x, body[i].y});
    pen.polygon(body);
    pen.polygon({{37.6f, collar}, {67.4f, collar}, {66.5f, collar + 3.3f}, {63.8f, neck}, {41.2f, neck}, {38.5f, collar + 3.3f}});
    pen.step(foot, pen.y(FOOT_KING), 27.8f, 9);
    pen.gap(collar, 15);
    pen.gap(neck, 12);
    pen.gap(foot, 20);
}

}  // namespace

std::vector<unsigned char> piece(int kind, int size, int line, int background) {
    Canvas c(size, size, size / 105.f, background);
    const Pen pen = {c, kind < 0, line};
    if (kind == 1 || kind == -1) man(pen);
    else king(pen);
    return c.take();
}

std::vector<unsigned char> picture(int width, int height, int line, bool black) {
    const float scale = width / 298.f, ground = (height - line / 2.f) / scale;
    Canvas c(width, height, scale, 255);
    for (int i = 0; i < 4; ++i) {
        const Pen pen = {c, black && i == 2, line};
        const float middle = std::round(width / 2.f + (i - 1.5f) * 66.7f * scale) / scale;  // whole pixels: both sides alike
        c.move(middle - MIDDLE, ground - (i % 2 ? FOOT_MAN : FOOT_KING));
        if (i % 2) man(pen);
        else king(pen);
    }
    c.move(0, 0);
    c.path({{line / scale, ground}, {(width - line) / scale, ground}}, line / scale, 0);
    return c.take();
}

std::vector<unsigned char> home(int size) {
    Canvas c(size, size, size / 64.f, 255);
    c.path({{5, 61}, {5, 24}, {32, 3}, {59, 24}, {59, 61}, {41, 61}, {41, 37}, {23, 37}, {23, 61}, {5, 61}}, 3, 0);
    return c.take();
}

}  // namespace shapes
