#include "app.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "desktop.h"
#include "files.h"
#include "i18n.h"
#include "platform.h"
#include "shapes.h"

namespace dama {

namespace {

enum { LEFT, CENTER, RIGHT };
const int DARK = 150, GRID = 60;

std::string dir() { return pf::storage() + "/system/dama"; }
std::string gameFile() { return dir() + "/game.txt"; }
std::string settingsFile() { return dir() + "/settings.txt"; }

std::string upper(std::string s) {  // ASCII and the accented letters of Latin-1
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]), before = i ? static_cast<unsigned char>(s[i - 1]) : 0;
        if ((c >= 'a' && c <= 'z') || (before == 0xC3 && c >= 0xA0 && c <= 0xBE)) s[i] = static_cast<char>(c - 32);
    }
    return s;
}

}  // namespace

App::App() {}
App::~App() { stopThinking(); }

// --- start and end ---------------------------------------------------------------------------

void App::start() {
    setLang(pf::language());
    makeDirs(dir());
    std::string text;
    if (readFile(settingsFile(), text)) chosen_.parse(text);
    game_ = Game(chosen_);
    hadGame_ = readFile(gameFile(), atStart_);
    if (hadGame_ && Game::load(atStart_, game_) && game_.result() == Result::Open) {
        chosen_ = game_.settings();
        begun_ = true;
        logLine("game: goes on after " + std::to_string(game_.moves().size()) + " moves");
    } else {
        logLine(hadGame_ ? "game: the stored one is finished or damaged" : "game: none is stored");
        game_ = Game(chosen_);
        window_ = Window::NewGame;
    }
}

void App::show() {
    if (!started_) {
        if (prepareMenu()) afterNote_ = window_, window_ = Window::Note;
        afterSplash_ = window_;
        window_ = Window::Splash;
    }
    draw(true);
    if (!started_) pf::timer(2000);
    started_ = true;
}

void App::endSplash() {
    window_ = afterSplash_;
    draw(true);
    think();
}

void App::exit() {
    stopThinking();
    if (!discard_) store();
}

void App::leave(bool save) {
    discard_ = !save;
    stopThinking();
    if (save) store();
    else if (hadGame_) writeFile(gameFile(), atStart_);
    else std::remove(gameFile().c_str());
    pf::close();
}

void App::store() {
    if ((begun_ || !game_.moves().empty()) && !writeFile(gameFile(), game_.save())) logLine("cannot write the game");
}

// The entry among the games; view.json as it was before the first change stays as view.json.dama.bak.
bool App::prepareMenu() {
    const std::string path = pf::storage() + "/system/config/desktop/view.json", backup = path + ".dama.bak";
    std::string text, out, old;
    if (!readFile(path, text)) {
        logLine("menu: cannot read " + path);
        return false;
    }
    if (!addMenuEntry(text, T("title"), out)) {
        logLine("menu: nothing to change");
        return false;
    }
    if (!readFile(backup, old) && !writeFile(backup, text)) {
        logLine("menu: no backup, not changed");
        return false;
    }
    const bool ok = writeFile(path, out);
    logLine(ok ? "menu: changed" : "menu: write failed");
    return ok && text.find("\"U_dama\"") == std::string::npos;
}

// --- drawing ---------------------------------------------------------------------------------

void App::fill(int x, int y, int w, int h, int grey) {
    const int x1 = std::min(x + w, clip_.x + clip_.w), y1 = std::min(y + h, clip_.y + clip_.h);
    x = std::max(x, clip_.x);
    y = std::max(y, clip_.y);
    if (x < x1 && y < y1) pf::fill(x, y, x1 - x, y1 - y, shaded(grey));
}

void App::blit(int x, int y, int w, int h, const std::vector<unsigned char>& pixels) {
    const int x0 = std::max(x, clip_.x), y0 = std::max(y, clip_.y);
    const int x1 = std::min(x + w, clip_.x + clip_.w), y1 = std::min(y + h, clip_.y + clip_.h);
    if (x0 >= x1 || y0 >= y1) return;
    std::vector<unsigned char> part;
    part.reserve(static_cast<size_t>(x1 - x0) * (y1 - y0));
    for (int j = y0; j < y1; ++j)
        for (int i = x0; i < x1; ++i) part.push_back(static_cast<unsigned char>(shaded(pixels[(j - y) * w + i - x])));
    pf::blit(x0, y0, x1 - x0, y1 - y0, part.data());
}

void App::frame(int x, int y, int w, int h, int t, int grey) {
    fill(x, y, w, t, grey);
    fill(x, y + h - t, w, t, grey);
    fill(x, y + t, t, h - 2 * t, grey);
    fill(x + w - t, y + t, t, h - 2 * t, grey);
}

void App::rounded(const Rect& r, int radius, int t, int border, int inside) {
    if (inside >= 0) {
        fill(r.x + radius, r.y, r.w - 2 * radius, r.h, inside);
        fill(r.x, r.y + radius, radius, r.h - 2 * radius, inside);
        fill(r.x + r.w - radius, r.y + radius, radius, r.h - 2 * radius, inside);
    }
    fill(r.x + radius, r.y, r.w - 2 * radius, t, border);
    fill(r.x + radius, r.y + r.h - t, r.w - 2 * radius, t, border);
    fill(r.x, r.y + radius, t, r.h - 2 * radius, border);
    fill(r.x + r.w - t, r.y + radius, t, r.h - 2 * radius, border);
    for (int j = 0; j < radius; ++j)
        for (int i = 0; i < radius; ++i) {
            const int dx = 2 * (radius - i) - 1, dy = 2 * (radius - j) - 1, d = dx * dx + dy * dy;
            if (d > 4 * radius * radius) continue;
            const int grey = d > 4 * (radius - t) * (radius - t) ? border : inside;
            if (grey < 0) continue;
            for (int x : {r.x + i, r.x + r.w - 1 - i})
                for (int y : {r.y + j, r.y + r.h - 1 - j}) fill(x, y, 1, 1, grey);
        }
}

void App::text(int x, int y, const std::string& s, int size, int align, int grey, int maxWidth, bool bold) {
    if (clip_.w < pf::width()) return;  // no text shines through a window
    size = u(size);
    int w = pf::textWidth(s, size, bold);
    while (maxWidth && w > maxWidth && size > 10) w = pf::textWidth(s, --size, bold);
    pf::text(align == CENTER ? x - w / 2 : align == RIGHT ? x - w : x, y, s, size, shaded(grey), bold);
}

int App::squareAt(int col, int row) const {
    const int n = game_.rules().n;
    const bool turned = game_.settings().reader && game_.settings().human == BLACK_SIDE;
    return turned ? row * n + n - 1 - col : (n - 1 - row) * n + col;
}

// What is on a square: the piece, 10 the last move began here, 20 a target, 40 chosen, 80 it has to capture.
int App::signature(int col, int row) const {
    const int sq = squareAt(col, row);
    int piece = game_.board().c[sq];
    const bool chosen = !path_.empty();
    if (chosen && path_.size() > 1) {  // in the middle of a capture the piece stands where it has jumped
        if (sq == path_[0]) piece = 0;
        if (sq == path_.back()) piece = game_.board().c[path_[0]];
    }
    int s = piece + 2;
    if (!game_.moves().empty() && game_.moves().back().from() == sq && !piece) s += 10;
    if (thinking_ || game_.readersTurn() || game_.result() != Result::Open) return s;
    if (chosen && sq == path_.back()) s += 40;
    for (const Move& m : game_.legal()) {
        if (chosen) {
            if (m.len > path_.size() && std::equal(path_.begin(), path_.end(), m.path) && m.path[path_.size()] == sq) return s + 20;
        } else if (m.caps && m.from() == sq) {
            return s + 80;
        }
    }
    return s;
}

void App::drawCell(int col, int row) {
    const int x = boardX_ + col * cell_, y = boardY_ + row * cell_, n = game_.rules().n;
    int s = signature(col, row);
    const bool must = s >= 80, chosen = !must && s >= 40;
    s %= 40;
    const bool target = s >= 20, from = s % 20 >= 10;
    const int piece = s % 10 - 2;
    const int back = from ? 0 : (col + row) % 2 ? DARK : 255;
    if (piece) {
        std::vector<unsigned char>& p = sprites_[std::make_pair(piece, cell_)];
        if (p.empty()) p = shapes::piece(piece, cell_, std::max(1, (u(2000) + 500) / 1000), DARK);
        blit(x, y, cell_, cell_, p);
    } else {
        fill(x, y, cell_, cell_, back);
    }
    fill(x, y, cell_, 1, GRID);
    fill(x, y, 1, cell_, GRID);
    if (row == n - 1) fill(x, y + cell_, cell_ + 1, 1, GRID);
    if (col == n - 1) fill(x + cell_, y, 1, cell_, GRID);
    if (chosen) frame(x + 1, y + 1, cell_ - 1, cell_ - 1, u(6), 0);
    if (must) frame(x + u(4), y + u(4), cell_ - 2 * u(4), cell_ - 2 * u(4), std::max(2, u(3)), 255);
    if (target) {
        const int r = cell_ / 7;
        rounded({x + cell_ / 2 - r, y + cell_ / 2 - r, 2 * r, 2 * r}, r, 2, from ? 255 : 0, from ? 255 : 0);
    }
}

void App::drawBase() {
    const int w = pf::width(), n = game_.rules().n, side = cell_ * n;
    fill(0, 0, w, pf::height(), 255);
    std::vector<unsigned char>& icon = sprites_[std::make_pair(100, u(64))];
    if (icon.empty()) icon = shapes::home(u(64));
    blit(u(34), u(20), u(64), u(64), icon);
    text(w / 2, u(52), upper(T("title")), 34, CENTER);
    for (int y : {33, 51, 69}) fill(w - u(92), u(y) - 1, u(54), std::max(2, u(3)), 0);
    fill(0, u(101), w, std::max(1, u(2)), 0);
    for (int i = 0; i < n; ++i) {
        const int column = squareAt(i, 0) % n, row = squareAt(0, i) / n;
        text(boardX_ - u(24), boardY_ + i * cell_ + cell_ / 2, std::to_string(row + 1), 28, CENTER);
        text(boardX_ + i * cell_ + cell_ / 2, boardY_ + side + u(26), std::string(1, static_cast<char>('a' + column)), 28, CENTER);
    }
    for (int row = 0; row < n; ++row)
        for (int col = 0; col < n; ++col) drawCell(col, row);
    drawNotes();
}

void App::drawNotes() {
    const int top = boardY_ + u(840) + u(52), line = u(48), h = pf::height() - top;
    fill(0, top, pf::width(), h, 255);
    const int count = static_cast<int>(game_.moves().size()), lines = std::max(1, (h - u(20)) / line);
    const int current = count / 2, first = std::max(0, current - lines + 1);
    for (int i = first; i <= current; ++i) {
        const int y = top + u(38) + (i - first) * line;
        text(u(36), y, std::to_string(i + 1) + ".", 32, LEFT);
        for (int half = 0; half < 2; ++half)
            if (i * 2 + half < count)
                text(u(110 + 240 * half), y, moveText(game_.rules(), game_.moves()[i * 2 + half]), 32, LEFT, 0, u(225));
    }
    drawStatus();
}

std::string App::status() const {
    switch (game_.result()) {
        case Result::White: return T("won_white");
        case Result::Black: return T("won_black");
        case Result::Draw: return T("draw");
        default: break;
    }
    if (game_.readersTurn()) return T("thinking");
    if (game_.legal()[0].caps) return T("must_capture");
    if (game_.settings().reader) return T("your_turn");
    return T(game_.side() == WHITE_SIDE ? "turn_white" : "turn_black");
}

void App::drawStatus() { text(pf::width() - u(36), boardY_ + u(840) + u(90), status(), 32, RIGHT, 0, u(440)); }

void App::draw(bool full) {
    const int n = game_.rules().n;
    unit_ = std::min(pf::width() * 1000 / 1072, pf::height() * 1000 / 1448);
    cell_ = u(840) / n;
    boardX_ = (pf::width() - cell_ * n) / 2;
    boardY_ = u(112);
    clip_ = {0, 0, pf::width(), pf::height()};
    shade_ = window_ == Window::None ? 100 : 35;
    if (window_ != Window::NewGame && window_ != Window::Splash) drawBase();
    shade_ = 100;
    buttons_.clear();
    if (window_ == Window::Splash) drawSplash();
    if (window_ == Window::Menu) drawMenu();
    if (window_ == Window::NewGame) drawNewGame();
    if (window_ == Window::Over) drawOver();
    if (window_ == Window::Note) drawNote();
    shown_.clear();
    for (int i = 0; i < n * n; ++i) shown_.push_back(signature(i % n, i / n));
    if (full) pf::updateAll();
    else pf::update(0, 0, pf::width(), pf::height());
}

void App::refresh() {
    const int n = game_.rules().n;
    if (window_ != Window::None || static_cast<int>(shown_.size()) != n * n) return draw(false);
    int x0 = n, y0 = n, x1 = -1, y1 = -1;
    for (int i = 0; i < n * n; ++i) {
        const int s = signature(i % n, i / n);
        if (s == shown_[i]) continue;
        shown_[i] = s;
        drawCell(i % n, i / n);
        x0 = std::min(x0, i % n), x1 = std::max(x1, i % n), y0 = std::min(y0, i / n), y1 = std::max(y1, i / n);
    }
    if (x1 >= 0) pf::update(boardX_ + x0 * cell_, boardY_ + y0 * cell_, (x1 - x0 + 1) * cell_ + 1, (y1 - y0 + 1) * cell_ + 1);
}

// --- windows ---------------------------------------------------------------------------------

// The board shines through a window as through that of the chess, only weaker than around it.
void App::openWindow(const Rect& r) {
    clip_ = r;
    shade_ = 14;
    drawBase();
    shade_ = 100;
    clip_ = {0, 0, pf::width(), pf::height()};
    rounded(r, u(14), u(7), 0, -1);
}

void App::drawMenu() {
    struct Item {
        const char* key;
        bool enabled;
        std::function<void()> action;
    };
    const std::vector<Item> items = {
        {"menu_new", true, [this] { setWindow(Window::NewGame); }},
        {"menu_continue", true, [this] { setWindow(Window::None); }},
        {"menu_undo", game_.canUndo(), [this] { undo(); }},
        {"menu_save", true, [this] { leave(true); }},
        {"menu_quit", true, [this] { leave(false); }},
    };
    int w = u(344);
    for (const Item& i : items) w = std::max(w, pf::textWidth(T(i.key), u(35)));
    w = std::min(w + u(106), pf::width() - u(80));
    const int line = u(96), count = static_cast<int>(items.size()), h = count * line + u(30);
    const Rect r = {(pf::width() - w) / 2, u(420), w, h};
    openWindow(r);
    for (int i = 0; i < count; ++i) {
        const int y = r.y + u(15) + i * line;
        if (i) fill(r.x + u(27), y, w - 2 * u(27), 1, 0);
        text(r.x + u(53), y + line / 2, T(items[i].key), 35, LEFT, items[i].enabled ? 0 : 170, w - 2 * u(53));
        if (items[i].enabled) buttons_.push_back({{r.x, y, w, line}, items[i].action});
    }
}

void App::arrow(int x, int y, int direction, std::function<void()> action) {
    const int size = u(13);
    for (int i = 0; i < 2 * size; ++i) fill(x + direction * (i - size), y - (2 * size - i) / 2, 1, 2 * size - i, 0);
    buttons_.push_back({{x - u(60), y - u(45), u(120), u(90)}, action});
}

void App::drawPicture(bool black) {
    const int w = u(733), h = u(240);
    fill(0, 0, pf::width(), pf::height(), 255);
    std::vector<unsigned char>& picture = sprites_[std::make_pair(black ? 102 : 101, w)];
    if (picture.empty()) picture = shapes::picture(w, h, std::max(1, (u(3000) + 500) / 1000), black);
    blit((pf::width() - w) / 2, (pf::height() - u(1448)) / 2 + u(725) - h, w, h, picture);
}

void App::drawSplash() {
    drawPicture(false);
    // the author's dedication, in Slovak only
    text(pf::width() / 2, (pf::height() - u(1448)) / 2 + u(800), T("dedication"), 34, CENTER, 0, pf::width() - u(80));
}

// As in the chess: a picture and below it one question after another.
void App::drawNewGame() {
    const int w = u(733), x = (pf::width() - w) / 2, middle = pf::width() / 2;
    const int top = (pf::height() - u(1448)) / 2;  // in the middle of a longer display
    const auto at = [&](int v) { return top + u(v); };
    const auto button = [&](int y, const char* key, std::function<void()> action) {
        const Rect r = {x, at(y), w, u(101)};
        frame(r.x, r.y, r.w, r.h, std::max(1, u(2)), 60);
        text(middle, r.y + r.h / 2, T(key), 34, CENTER, 0, w - u(40), true);
        buttons_.push_back({r, action});
    };
    drawPicture(page_ > 0);
    if (page_ == 0) {
        button(855, "players1", [this] {
            chosen_.reader = true;
            openPage(1);
        });
        button(972, "players2", [this] {
            chosen_.reader = false;
            openPage(2);
        });
    } else if (page_ == 1) {
        text(middle, at(792), T("you_play"), 34, CENTER, 0, w, true);
        button(855, "white", [this] {
            chosen_.human = WHITE_SIDE;
            openPage(2);
        });
        button(972, "black", [this] {
            chosen_.human = BLACK_SIDE;
            openPage(2);
        });
    } else {
        int y = 792;  // two players choose only the rules
        if (chosen_.reader) {
            text(middle, at(y), T("level"), 34, CENTER, 0, w, true);
            for (int i = 0; i < LEVELS; ++i) {
                const int cx = middle + (2 * i - LEVELS + 1) * u(120) / 2;
                text(cx, at(y + 90), std::to_string(i + 1), 36, CENTER, 0, 0, true);
                if (chosen_.level == i) fill(cx - u(18), at(y + 118), 2 * u(18), std::max(2, u(4)), 0);
                buttons_.push_back({{cx - u(60), at(y + 40), 2 * u(60), u(110)}, [this, i] {
                                        chosen_.level = i;
                                        draw(false);
                                    }});
            }
            y += 208;
        }
        const int variant = static_cast<int>(chosen_.variant);
        const auto turn = [this, variant](int by) {
            return [this, variant, by] {
                chosen_.variant = static_cast<Variant>((variant + by) % VARIANTS);
                draw(false);
            };
        };
        text(middle, at(y), T("rules"), 34, CENTER, 0, w, true);
        text(middle, at(y + 64), T("rules" + std::to_string(variant)), 34, CENTER, 0, w - u(200));
        arrow(x + u(60), at(y + 64), -1, turn(VARIANTS - 1));
        arrow(x + w - u(60), at(y + 64), 1, turn(1));
        text(middle, at(y + 124), T("about" + std::to_string(variant)), 28, CENTER, 60, pf::width() - u(80));
        button(y + 180, "start", [this] { newGame(); });
    }
    text(middle, at(1370), T("back"), 34, CENTER, 0, w);
    buttons_.push_back({{middle - u(200), at(1320), 2 * u(200), u(100)}, [this] { back(); }});
}

void App::openPage(int page) {
    page_ = page;
    draw(false);
}

void App::drawOver() {
    const Rect r = {(pf::width() - u(620)) / 2, u(420), u(620), u(250)};
    openWindow(r);
    text(r.x + r.w / 2, r.y + u(76), status(), 40, CENTER, 0, r.w - u(80));
    const int foot = r.y + u(150), h = r.y + r.h - foot;
    fill(r.x + u(30), foot, r.w - 2 * u(30), 1, 0);
    fill(r.x + r.w / 2, foot, 1, h - u(14), 0);
    text(r.x + r.w / 4, foot + h / 2 - u(4), T("close"), 35, CENTER, 0, r.w / 2 - u(40));
    text(r.x + r.w * 3 / 4, foot + h / 2 - u(4), T("menu_new"), 35, CENTER, 0, r.w / 2 - u(40));
    buttons_.push_back({{r.x, foot, r.w / 2, h}, [this] { setWindow(Window::None); }});
    buttons_.push_back({{r.x + r.w / 2, foot, r.w / 2, h}, [this] { setWindow(Window::NewGame); }});
}

void App::drawNote() {
    const Rect r = {(pf::width() - u(860)) / 2, u(420), u(860), u(290)};
    openWindow(r);
    text(r.x + r.w / 2, r.y + u(70), T("menu_added"), 36, CENTER, 0, r.w - u(80));
    text(r.x + r.w / 2, r.y + u(135), T("menu_restart"), 30, CENTER, 0, r.w - u(80));
    const int foot = r.y + u(190), h = r.y + r.h - foot;
    fill(r.x + u(30), foot, r.w - 2 * u(30), 1, 0);
    text(r.x + r.w / 2, foot + h / 2 - u(4), T("close"), 35, CENTER, 0, r.w - u(80));
    buttons_.push_back({{r.x, foot, r.w, h}, [this] { back(); }});
}

void App::setWindow(Window w) {
    window_ = w;
    path_.clear();
    if (w == Window::NewGame) chosen_ = game_.settings(), page_ = 0;
    draw(w == Window::None || w == Window::NewGame);
}

// --- control ---------------------------------------------------------------------------------

void App::tap(int x, int y) {
    if (window_ == Window::Splash) return endSplash();
    if (window_ != Window::None) {
        for (const Button& b : buttons_)
            if (b.r.has(x, y)) {
                const auto action = b.action;  // the action draws and changes the list
                action();
                return;
            }
        return;
    }
    if (y < u(101)) {
        if (x < u(140)) leave(true);
        else if (x > pf::width() - u(140)) setWindow(Window::Menu);
        return;
    }
    const int n = game_.rules().n;
    if (x < boardX_ || y < boardY_ || x >= boardX_ + n * cell_ || y >= boardY_ + n * cell_) return;
    tapSquare(squareAt((x - boardX_) / cell_, (y - boardY_) / cell_));
}

void App::back() {
    if (window_ == Window::Splash) return endSplash();
    if (window_ == Window::None) return leave(true);
    if (window_ == Window::NewGame) {
        if (page_) return openPage(page_ == 2 && !chosen_.reader ? 0 : page_ - 1);
        if (!begun_) return leave(true);  // there is no game to return to
        chosen_ = game_.settings();
    }
    setWindow(window_ == Window::Note ? afterNote_ : Window::None);
}

void App::menu() {
    if (window_ == Window::None) setWindow(Window::Menu);
    else back();
}

void App::tapSquare(int sq) {
    if (game_.result() != Result::Open || game_.readersTurn()) return;
    const Move *next = nullptr, *whole = nullptr;
    const Move* direct = nullptr;  // the last square of a capture was tapped at once
    int results = 0;
    if (!path_.empty())
        for (const Move& m : game_.legal()) {
            if (m.len <= path_.size() || !std::equal(path_.begin(), path_.end(), m.path)) continue;
            if (m.path[path_.size()] == sq) (m.len == path_.size() + 1 ? whole : next) = &m;
            if (m.to() == sq) {
                if (!direct || !direct->sameResult(m)) ++results;
                direct = &m;
            }
        }
    if (!whole && !next && results == 1) whole = direct;
    if (whole) {
        const Move m = *whole;
        path_.clear();
        game_.play(m);
        return played();
    }
    if (next) {
        path_.push_back(static_cast<uint8_t>(sq));
        return refresh();
    }
    const bool same = !path_.empty() && path_.back() == sq;
    path_.clear();
    if (!same)
        for (const Move& m : game_.legal())
            if (m.from() == sq) {
                path_.push_back(static_cast<uint8_t>(sq));
                break;
            }
    refresh();
}

void App::played() {
    store();
    refresh();
    drawNotes();
    const int top = boardY_ + u(840) + u(52);
    pf::update(0, top, pf::width(), pf::height() - top);
    if (game_.result() != Result::Open) setWindow(Window::Over);
    else think();
}

void App::undo() {
    stopThinking();
    game_.undo();
    store();
    setWindow(Window::None);
    think();
}

void App::newGame() {
    stopThinking();
    game_ = Game(chosen_);
    writeFile(settingsFile(), chosen_.text() + "\n");
    begun_ = true;
    store();
    setWindow(Window::None);
    think();
}

// --- the reader's move -----------------------------------------------------------------------

void App::think() {
    if (thinking_ || !game_.readersTurn() || window_ == Window::NewGame) return;
    thinking_ = true;
    stop_ = false;
    done_ = false;
    const Game game = game_;
    thread_ = std::thread([this, game] {
        answer_ = engine_.think(game.rules(), game.board(), game.side(), game.settings().level, game.history(), stop_);
        done_ = true;
    });
    pf::timer(250);
}

void App::stopThinking() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
    thinking_ = false;
}

void App::tick() {
    if (window_ == Window::Splash) return endSplash();
    if (!thinking_) return;
    if (!done_ || window_ != Window::None) return pf::timer(250);  // an open window waits
    thread_.join();
    thinking_ = false;
    if (game_.play(answer_)) played();
    else logLine("the move of the reader is not legal");
}

}  // namespace dama
