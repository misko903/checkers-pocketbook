#include "app.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "desktop.h"
#include "files.h"
#include "i18n.h"
#include "lessons.h"
#include "platform.h"
#include "qr.h"
#include "shapes.h"

namespace dama {

namespace {

enum { LEFT, CENTER, RIGHT };
const int DARK = 150, GRID = 60;
const char* const ADDRESS = "github.com/misko903/checkers-pocketbook";
const char* const MARKET_ADDRESS = "github.com/misko903/pocketbook-market";
const int HINT_LEVEL = 4;
// what is on a square, together with the piece + 2
enum { PIECE = 7, FROM = 8, TO = 16, TAKEN = 32, TARGET = 64, CHOSEN = 128, MUST = 256, HINTED = 512 };

std::string dir() { return pf::storage() + "/system/dama"; }
std::string gameFile() { return dir() + "/game.txt"; }
std::string statsFile() { return dir() + "/stats.txt"; }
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
    if (readFile(settingsFile(), text)) {
        chosen_.parse(text);
        notes_ = text.find("\nnotes 0") == std::string::npos;
        hints_ = text.find("\nhints 1") != std::string::npos;
        const size_t at = text.find("\nboard ");
        if (at != std::string::npos) seats_ = std::max(0, std::min(text[at + 7] - '0', SEATS - 1));
    }
    if (readFile(statsFile(), text)) stats_.parse(text);
    game_ = Game(chosen_);
    hadGame_ = readFile(gameFile(), atStart_);
    if (hadGame_ && Game::load(atStart_, game_) && game_.result() == Result::Open) {
        chosen_ = game_.settings();
        begun_ = resumed_ = true;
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
    if (!save && resumedEnd_ && stats_.add(*resumedEnd_, -1)) writeFile(statsFile(), stats_.text());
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

// The dark mode of the reader turns the whole display over. A board, its pieces and a QR code keep their colours, so
// they are drawn turned over before it.
int App::shaded(int grey) const { return 255 - (255 - (kept_ ? 255 - grey : grey)) * shade_ / 100; }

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
    const bool turned = game_.settings().reader ? game_.settings().human == BLACK_SIDE : turning() && game_.side() == BLACK_SIDE;
    return turned ? row * n + n - 1 - col : (n - 1 - row) * n + col;
}

int App::signature(int col, int row) const {
    const int sq = squareAt(col, row);
    int piece = game_.boardAt(moveShown()).c[sq];
    const bool chosen = !path_.empty();
    if (chosen && path_.size() > 1) {  // in the middle of a capture the piece stands where it has jumped
        if (sq == path_[0]) piece = 0;
        if (sq == path_.back()) piece = game_.board().c[path_[0]];
    }
    int s = piece + 2;
    if (moveShown()) {
        const Move& last = game_.moves()[moveShown() - 1];
        if (last.to() == sq && piece) s |= TO;
        else if (last.from() == sq && !piece) s |= FROM;
        else if (!piece && std::count(last.cap, last.cap + last.caps, sq)) s |= TAKEN;
    }
    if (review_ >= 0 || thinking_ || game_.readersTurn() || game_.result() != Result::Open) return s;
    if (hint_.len) return std::count(hint_.path, hint_.path + hint_.len, sq) ? s | HINTED : s;
    if (chosen && sq == path_.back()) s |= CHOSEN;
    for (const Move& m : game_.legal()) {
        if (chosen) {
            if (m.len > path_.size() && std::equal(path_.begin(), path_.end(), m.path) && m.path[path_.size()] == sq) return s | TARGET;
        } else if (m.caps && m.from() == sq) {
            return s | MUST;
        }
    }
    return s;
}

void App::drawCell(int col, int row) {
    const Kept kept(*this);
    const int x = boardX_ + col * cell_, y = boardY_ + row * cell_, n = game_.rules().n;
    const int s = signature(col, row), piece = (s & PIECE) - 2;
    const bool from = s & FROM;
    const int back = from ? 0 : (col + row) % 2 ? DARK : 255;
    if (piece) {
        const bool over = piece < 0 && !game_.settings().reader && seats_ == Opposite;  // upside down
        std::vector<unsigned char>& p = sprites_[std::make_pair(piece, over ? -cell_ : cell_)];
        if (p.empty()) {
            p = shapes::piece(piece, cell_, std::max(1, (u(2000) + 500) / 1000), DARK);
            if (over) std::reverse(p.begin(), p.end());
        }
        blit(x, y, cell_, cell_, p);
    } else {
        fill(x, y, cell_, cell_, back);
    }
    fill(x, y, cell_, 1, GRID);
    fill(x, y, 1, cell_, GRID);
    if (row == n - 1) fill(x, y + cell_, cell_ + 1, 1, GRID);
    if (col == n - 1) fill(x + cell_, y, 1, cell_, GRID);
    if (s & TAKEN) {  // a cross where a captured piece stood
        const int arm = cell_ / 7, t = std::max(2, u(5));
        for (int i = -arm; i <= arm; ++i)
            for (int way : {-1, 1}) fill(x + cell_ / 2 + i - t / 2, y + cell_ / 2 + way * i - t / 2, t, t, 0);
    }
    if (s & TO) {  // corners around the piece that moved last
        const int d = u(5), t = std::max(2, u(5)), arm = cell_ / 5, x1 = x + cell_ - d, y1 = y + cell_ - d;
        for (int cx : {x + d, x1 - arm}) fill(cx, y + d, arm, t, 0), fill(cx, y1 - t, arm, t, 0);
        for (int cy : {y + d, y1 - arm}) fill(x + d, cy, t, arm, 0), fill(x1 - t, cy, t, arm, 0);
    }
    if (s & (CHOSEN | HINTED)) frame(x + 1, y + 1, cell_ - 1, cell_ - 1, u(6), 0);
    if (s & MUST) frame(x + u(4), y + u(4), cell_ - 2 * u(4), cell_ - 2 * u(4), std::max(2, u(3)), 255);
    if (s & TARGET) {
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
    const int top = notesTop(), line = u(48), h = pf::height() - top;
    fill(0, top, pf::width(), h, 255);
    noteSpots_.clear();
    if (review_ >= 0) drawReview();
    if (!notes_) return drawStatus();
    const int count = static_cast<int>(game_.moves().size()), lines = std::max(1, (h - u(review_ >= 0 ? 110 : 20)) / line);
    const int last = review_ >= 0 ? (count - 1) / 2 : count / 2;
    int first = std::max(0, last - lines + 1);
    if (review_ >= 0) first = std::max(0, std::min(first, (review_ - 1) / 2 - lines / 2));
    for (int i = first; i <= last && i < first + lines; ++i) {
        const int y = top + u(38) + (i - first) * line;
        text(u(36), y, std::to_string(i + 1) + ".", 32, LEFT);
        for (int half = 0; half < 2; ++half) {
            const int move = i * 2 + half, x = u(110 + 240 * half);
            if (move >= count) continue;
            text(x, y, moveText(game_.rules(), game_.moves()[move]), 32, LEFT, 0, u(215));
            const Rect r = {x - u(12), y - line / 2 + 1, u(236), line - 2};
            if (review_ == move + 1) frame(r.x, r.y, r.w, r.h, std::max(2, u(3)), 0);
            noteSpots_.push_back({r, move + 1});
        }
    }
    drawStatus();
}

void App::drawReview() {
    const int y = pf::height() - u(50), middle = pf::width() / 2;
    buttons_.clear();
    arrow(middle - u(330), y, -1, [this] { review(review_ - 1); });
    arrow(middle + u(330), y, 1, [this] { review(review_ + 1); });
    text(middle, y, T("review_back"), 34, CENTER, 0, u(500), true);
    buttons_.push_back({{middle - u(250), y - u(45), 2 * u(250), u(95)}, [this] { setWindow(Window::None); }});
}

std::string App::status() const {
    if (review_ >= 0) return std::to_string(review_) + " / " + std::to_string(game_.moves().size());
    switch (game_.result()) {
        case Result::White: return T("won_white");
        case Result::Black: return T("won_black");
        case Result::Draw: return T("draw");
        default: break;
    }
    if (game_.readersTurn()) return T("thinking");
    if (hinting_) return T("hint_wait");
    if (hint_.len) return std::string(T("hint")) + " " + moveText(game_.rules(), hint_);
    if (!why_.empty()) return T(why_);
    if (game_.legal()[0].caps) return T("must_capture");
    if (game_.settings().reader) return T("your_turn");
    return T(game_.side() == WHITE_SIDE ? "turn_white" : "turn_black");
}

void App::drawStatus() {
    const int y = notesTop() + u(38);
    if (notes_) text(pf::width() - u(36), y, status(), 32, RIGHT, 0, u(440));
    else text(pf::width() / 2, y, status(), 32, CENTER, 0, pf::width() - u(80));
}

void App::draw(bool full) {
    const int n = game_.rules().n;
    unit_ = std::min(pf::width() * 1000 / 1072, pf::height() * 1000 / 1448);
    cell_ = side() / n;
    boardX_ = (pf::width() - cell_ * n) / 2;
    boardY_ = notes_ ? u(112) : u(101) + (pf::height() - u(101) - cell_ * n) / 2;
    clip_ = {0, 0, pf::width(), pf::height()};
    shade_ = window_ == Window::None ? 100 : 35;
    if (window_ != Window::NewGame && window_ != Window::Splash && window_ != Window::Rules) drawBase();
    shade_ = 100;
    if (review_ < 0) buttons_.clear();  // else those of the review
    if (window_ == Window::Splash) drawSplash();
    if (window_ == Window::Menu) drawMenu();
    if (window_ == Window::NewGame) drawNewGame();
    if (window_ == Window::Over) drawOver();
    if (window_ == Window::Note) drawNote();
    if (window_ == Window::About) drawAbout();
    if (window_ == Window::Settings) drawSettings();
    if (window_ == Window::Stats) drawStats();
    if (window_ == Window::Rules) drawRules();
    if (window_ == Window::Confirm) drawConfirm();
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
    box_ = r;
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
    std::vector<Item> items = {
        {"menu_new", true, [this] { setWindow(Window::NewGame); }},
        {"menu_undo", game_.canUndo(), [this] { undo(); }},
        {"menu_hint", game_.result() == Result::Open && !game_.readersTurn(), [this] { hint(); }},
        {"menu_review", !game_.moves().empty(), [this] { review(static_cast<int>(game_.moves().size())); }},
        {"rules", true, [this] { openRules(game_.settings().variant); }},
        {"menu_settings", true, [this] { setWindow(Window::Settings); }},
        {"menu_stats", true, [this] { setWindow(Window::Stats); }},
        {"menu_save", true, [this] { leave(true); }},
        {"menu_quit", true, [this] { leave(false); }},
        {"menu_about", true, [this] {
             marketMissing_ = false;
             setWindow(Window::About);
         }},
    };
    if (!hints_) items.erase(items.begin() + 2);
    int w = u(344);
    for (const Item& i : items) w = std::max(w, pf::textWidth(T(i.key), u(35)));
    w = std::min(w + u(106), pf::width() - u(80));
    const int line = u(96), count = static_cast<int>(items.size()), h = count * line + u(30);
    const Rect r = {(pf::width() - w) / 2, u(300), w, h};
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

void App::drawPicture(bool black, int up) {
    const int w = u(733), h = u(240);
    fill(0, 0, pf::width(), pf::height(), 255);
    std::vector<unsigned char>& picture = sprites_[std::make_pair(black ? 102 : 101, w)];
    if (picture.empty()) picture = shapes::picture(w, h, std::max(1, (u(3000) + 500) / 1000), black);
    blit((pf::width() - w) / 2, (pf::height() - u(1448)) / 2 + u(725 - up) - h, w, h, picture);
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
    const int up = page_ == 2 && chosen_.reader ? 130 : 0;  // the last page has the most below the picture
    drawPicture(page_ > 0, up);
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
        int y = 792 - up;  // two players choose only the rules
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
        fill(middle - u(60), at(y + 146), 2 * u(60), 1, 60);  // opens the rules
        buttons_.push_back({{x, at(y + 98), w, u(56)}, [this] { openRules(chosen_.variant); }});
        text(middle, at(y + 190), T("handicap"), 34, CENTER, 0, w, true);
        const int fewer = chosen_.fewer;
        const std::string missing = " \xE2\x88\x92" + std::to_string(std::abs(fewer));
        text(middle, at(y + 250), fewer ? T(fewer > 0 ? "fewer_white" : "fewer_black") + missing : T("handicap_none"), 34, CENTER, 0, w - u(200));
        for (int by : {-1, 1})
            arrow(by < 0 ? x + u(60) : x + w - u(60), at(y + 250), by, [this, by] {
                chosen_.fewer = (chosen_.fewer + by + 3 * MAX_FEWER + 1) % (2 * MAX_FEWER + 1) - MAX_FEWER;
                draw(false);
            });
        button(y + 310, "start", [this] { askNewGame(); });
    }
    text(middle, at(1370), T("back"), 34, CENTER, 0, w);
    buttons_.push_back({{middle - u(200), at(1320), 2 * u(200), u(100)}, [this] { back(); }});
}

// Shows the game after so many moves, nothing is played or taken back.
void App::review(int move) {
    const bool first = review_ < 0;
    move = std::max(0, std::min(move, static_cast<int>(game_.moves().size())));
    if (move == review_) return;
    if (hinting_) stopThinking();
    hint_ = Move();
    path_.clear();
    why_.clear();
    window_ = Window::None;
    review_ = move;
    if (first) return draw(false);
    refresh();
    showNotes();
}

void App::openRules(Variant v) {
    rulesFrom_ = window_ == Window::NewGame ? Window::NewGame : Window::None;
    rulesOf_ = v;
    window_ = Window::Rules;
    draw(true);
}

void App::closeRules() {
    window_ = rulesFrom_;
    draw(true);
}

// The text in lines not wider than w; returns the place under them.
int App::paragraph(int x, int y, int w, const std::string& s, int size) {
    std::string line;
    size_t from = 0;
    while (from < s.size()) {
        const size_t to = std::min(s.find(' ', from), s.size());
        const std::string word = s.substr(from, to - from), longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && pf::textWidth(longer, u(size)) > w) {
            text(x, y, line, size, LEFT);
            y += u(size * 4 / 3);
            line = word;
        } else {
            line = longer;
        }
        from = to + 1;
    }
    text(x, y, line, size, LEFT, 0, w);
    return y + u(size * 4 / 3);
}

void App::drawLesson(int x, int y, int cell, const Rules& rules, const Lesson& lesson) {
    std::vector<Move> moves;
    legalMoves(rules, lesson.board, WHITE_SIDE, moves, false);
    const int n = LESSON_SIDE;
    const Kept kept(*this);
    for (int row = 0; row < n; ++row)
        for (int col = 0; col < n; ++col) {
            const int sq = (n - 1 - row) * rules.n + col, cx = x + col * cell, cy = y + row * cell, piece = lesson.board.c[sq];
            if (piece) {
                std::vector<unsigned char>& p = sprites_[std::make_pair(piece, cell)];
                if (p.empty()) p = shapes::piece(piece, cell, std::max(1, (u(2000) + 500) / 1000), DARK);
                blit(cx, cy, cell, cell, p);
            } else {
                fill(cx, cy, cell, cell, (col + row) % 2 ? DARK : 255);
            }
            for (const Move& m : moves) {
                if (lesson.from < 0 && m.caps && m.from() == sq) frame(cx, cy, cell, cell, std::max(2, u(4)), 0);
                if (lesson.from >= 0 && m.from() == lesson.from && m.to() == sq) {
                    const int d = cell / 7;
                    rounded({cx + cell / 2 - d, cy + cell / 2 - d, 2 * d, 2 * d}, d, 2, 0, 0);
                }
            }
        }
    frame(x - 1, y - 1, n * cell + 2, n * cell + 2, std::max(1, u(2)), GRID);
}

void App::drawRules() {
    const Rules& rules = rulesOf(rulesOf_);
    const int top = (pf::height() - u(1448)) / 2, cell = u(54), side = LESSON_SIDE * cell, left = (pf::width() - u(1072)) / 2 + u(60);
    fill(0, 0, pf::width(), pf::height(), 255);
    text(pf::width() / 2, top + u(60), std::string(T("rules")) + ": " + T("rules" + std::to_string(static_cast<int>(rulesOf_))), 40, CENTER, 0,
         pf::width() - u(80), true);
    int y = top + u(120);
    for (const Lesson& l : lessons(rules)) {
        drawLesson(left, y, cell, rules, l);
        paragraph(left + side + u(50), y + u(40), pf::width() - 2 * left - side - u(50), T(l.key), 34);
        y += side + u(36);
    }
    paragraph(left, y + u(16), pf::width() - 2 * left, std::string(T(promotionKey(rules))) + " " + T(rules.first == WHITE_SIDE ? "rule_white" : "rule_black"), 32);
    text(pf::width() / 2, top + u(1385), T("back"), 34, CENTER);
    buttons_.push_back({{pf::width() / 2 - u(200), top + u(1335), 2 * u(200), u(100)}, [this] { closeRules(); }});
}

void App::openPage(int page) {
    page_ = page;
    draw(false);
}

void App::drawOver() {
    const Rect r = {(pf::width() - u(860)) / 2, u(420), u(860), u(310)};
    const char* const why[] = {"", "end_captured", "end_blocked", "end_repeated", "end_quiet"};
    openWindow(r);
    text(r.x + r.w / 2, r.y + u(76), status(), 40, CENTER, 0, r.w - u(80), true);
    text(r.x + r.w / 2, r.y + u(145), T(why[static_cast<int>(game_.end())]), 32, CENTER, 0, r.w - u(80));
    const int foot = r.y + u(210), h = r.y + r.h - foot, w = r.w / 3;
    fill(r.x + u(30), foot, r.w - 2 * u(30), 1, 0);
    const auto button = [&](int i, const char* key, std::function<void()> action) {
        if (i) fill(r.x + i * w, foot, 1, h - u(14), 0);
        text(r.x + i * w + w / 2, foot + h / 2 - u(4), T(key), 35, CENTER, 0, w - u(40));
        buttons_.push_back({{r.x + i * w, foot, w, h}, action});
    };
    button(0, "close", [this] { setWindow(Window::None); });
    button(1, "menu_review", [this] { review(static_cast<int>(game_.moves().size())); });
    button(2, "menu_new", [this] { setWindow(Window::NewGame); });
}

void App::drawConfirm() {
    const Rect r = {(pf::width() - u(860)) / 2, u(420), u(860), u(310)};
    openWindow(r);
    text(r.x + r.w / 2, r.y + u(76), T("confirm_lost"), 38, CENTER, 0, r.w - u(80), true);
    text(r.x + r.w / 2, r.y + u(145), T("confirm_new"), 34, CENTER, 0, r.w - u(80));
    const int foot = r.y + u(210), h = r.y + r.h - foot, w = r.w / 2;
    fill(r.x + u(30), foot, r.w - 2 * u(30), 1, 0);
    fill(r.x + w, foot, 1, h - u(14), 0);
    text(r.x + w / 2, foot + h / 2 - u(4), T("back"), 35, CENTER, 0, w - u(40));
    text(r.x + w + w / 2, foot + h / 2 - u(4), T("start"), 35, CENTER, 0, w - u(40));
    buttons_.push_back({{r.x, foot, w, h}, [this] { back(); }});
    buttons_.push_back({{r.x + w, foot, w, h}, [this] { newGame(); }});
}

void App::drawAbout() {
    const Rect r = {(pf::width() - u(900)) / 2, u(300), u(900), u(850)};
    const int middle = r.x + r.w / 2, wide = r.w - u(80);
    openWindow(r);
    text(middle, r.y + u(70), std::string(T("title")) + " " + pf::version(), 40, CENTER, 0, wide, true);
    text(middle, r.y + u(130), T("about_what"), 30, CENTER, 0, wide);
    text(middle, r.y + u(215), T(marketMissing_ ? "market_missing" : "about_where"), 30, CENTER, 0, wide, marketMissing_);
    const char* const address = marketMissing_ ? MARKET_ADDRESS : ADDRESS;
    QrCode qr;
    if (makeQr(std::string("https://") + address, qr)) {
        const Kept kept(*this);
        const int dot = u(340) / (qr.size + 2 * QR_QUIET), all = dot * (qr.size + 2 * QR_QUIET);
        const int x = middle - all / 2, y = r.y + u(240);
        fill(x, y, all, all, 255);  // nothing of the board may shine through the code
        for (int j = 0; j < qr.size; ++j)
            for (int i = 0; i < qr.size; ++i)
                if (qr.at(i, j)) fill(x + (i + QR_QUIET) * dot, y + (j + QR_QUIET) * dot, dot, dot, 0);
    }
    text(middle, r.y + u(610), address, 32, CENTER, 0, wide, true);
    text(middle, r.y + u(685), T("about_market"), 30, CENTER, 0, wide);
    foot(r, u(100));
    if (marketMissing_) return;
    // Close keeps the left third
    const int y = r.y + r.h - u(100), left = r.x + r.w / 3;
    fill(r.x + u(8), y + 1, r.w - 2 * u(8), u(80), 255);
    fill(left, y, 1, u(86), 0);
    text(r.x + r.w / 6, y + u(46), T("close"), 35, CENTER, 0, r.w / 3 - u(40));
    text((left + r.x + r.w) / 2, y + u(46), T("update"), 35, CENTER, 0, r.w * 2 / 3 - u(60));
    buttons_ = {{{r.x, y, r.w / 3, u(100)}, [this] { setWindow(Window::None); }}, {{left, y, r.w * 2 / 3, u(100)}, [this] { update(); }}};
}

void App::foot(const Rect& r, int height) {
    const int y = r.y + r.h - height;
    fill(r.x + u(30), y, r.w - 2 * u(30), 1, 0);
    text(r.x + r.w / 2, y + height / 2 - u(4), T("close"), 35, CENTER, 0, r.w - u(80));
    buttons_.push_back({{r.x, y, r.w, height}, [this] { setWindow(Window::None); }});
}

void App::drawSettings() {
    const Rect r = {(pf::width() - u(860)) / 2, u(380), u(860), u(685)};
    const int middle = r.x + r.w / 2;
    openWindow(r);
    text(middle, r.y + u(65), T("menu_settings"), 40, CENTER, 0, r.w - u(80), true);
    const auto row = [&](int y, const char* name, const std::string& value, int& setting, int count) {
        text(middle, r.y + u(y), T(name), 30, CENTER, 60, r.w - u(80));
        text(middle, r.y + u(y + 55), T(value), 34, CENTER, 0, r.w - u(230), true);
        for (int by : {-1, 1})
            arrow(by < 0 ? r.x + u(60) : r.x + r.w - u(60), r.y + u(y + 55), by, [this, &setting, count, by] {
                setting = (setting + by + count) % count;
                storeSettings();
                if (!hints_) {  // one that is shown or searched for goes away
                    if (hinting_) stopThinking();
                    hint_ = Move();
                }
                draw(false);
            });
    };
    row(145, "notation", notes_ ? "notation_on" : "notation_off", notes_, 2);
    row(290, "players2", "board" + std::to_string(seats_), seats_, SEATS);
    row(435, "menu_hint", hints_ ? "on" : "off", hints_, 2);
    foot(r, u(100));
}

void App::drawStats() {
    const int line = u(66);
    const Rect r = {(pf::width() - u(980)) / 2, u(330), u(980), u(260) + LEVELS * line};
    openWindow(r);
    text(r.x + r.w / 2, r.y + u(65), T("menu_stats"), 40, CENTER, 0, r.w - u(80), true);
    const char* const heads[] = {"level", "stats_won", "stats_hinted", "stats_lost", "stats_drawn"};
    const auto x = [&](int column) { return r.x + u(column ? 215 + 165 * column : 180); };
    for (int c = 0; c <= Stats::KINDS; ++c) text(x(c), r.y + u(130), T(heads[c]), 30, CENTER, 60, u(c ? 152 : 270));
    for (int i = 0; i < LEVELS; ++i) {
        const int y = r.y + u(190) + i * line - u(6);
        text(x(0), y, std::to_string(i + 1), 34, CENTER, 0, 0, true);
        for (int c = 0; c < Stats::KINDS; ++c) text(x(c + 1), y, std::to_string(stats_.count(i, static_cast<Stats::Kind>(c))), 34, CENTER);
    }
    foot(r, u(100));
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
    review_ = -1;
    why_.clear();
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
        if (window_ != Window::NewGame && window_ != Window::Rules && !box_.has(x, y)) back();  // a tap beside a window closes it
        return;
    }
    if (review_ >= 0 || !hinting_)
        for (const auto& spot : noteSpots_)
            if (spot.first.has(x, y)) return review(spot.second);
    if (review_ >= 0 && y >= u(101)) {
        for (const Button& b : buttons_)
            if (b.r.has(x, y)) {
                const auto action = b.action;
                return action();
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
    if (review_ >= 0) return setWindow(Window::None);
    if (window_ == Window::None) return leave(true);
    if (window_ == Window::Rules) return closeRules();
    if (window_ == Window::Confirm) {  // the choices stay
        window_ = Window::NewGame;
        return draw(true);
    }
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

void App::home() {
    if (window_ == Window::Splash) endSplash();
    leave(true);
}

void App::previous() {
    if (window_ == Window::Splash) return endSplash();
    if (review_ >= 0) return review(review_ - 1);
    if (window_ == Window::None && game_.canUndo()) undo();
}

void App::next() {
    if (window_ == Window::Splash) return endSplash();
    if (review_ >= 0) return review(review_ + 1);
    if (window_ != Window::None || game_.result() != Result::Open || hinting_ || hint_.len) return;
    if (!game_.canRedo()) {
        if (hints_ && !game_.readersTurn()) hint();
        return;
    }
    stopThinking();
    path_.clear();
    why_.clear();
    game_.redo();
    played();
}

void App::tapSquare(int sq) {
    if (game_.result() != Result::Open || game_.readersTurn() || hinting_) return;
    const bool said = hint_.len || !why_.empty();
    hint_ = Move();
    why_.clear();
    if (said) showNotes();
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
    if (!same && path_.empty()) why_ = whyNot(game_.rules(), game_.board(), game_.side(), sq);
    if (!why_.empty()) showNotes();
}

void App::played() {
    store();
    hint_ = Move();
    if (stats_.add(game_, 1)) {
        writeFile(statsFile(), stats_.text());
        if (resumed_) resumedEnd_.reset(new Game(game_));
    }
    if (turning()) draw(false);
    else refresh(), showNotes();
    if (game_.result() != Result::Open) setWindow(Window::Over);
    else think();
}

void App::undo() {
    stopThinking();
    if (stats_.add(game_, -1)) {  // the end is taken back too
        writeFile(statsFile(), stats_.text());
        if (resumed_) resumedEnd_.reset();
    }
    game_.undo();
    store();
    setWindow(Window::None);
    think();
}

void App::showNotes() {
    drawNotes();
    pf::update(0, notesTop(), pf::width(), pf::height() - notesTop());
}

void App::update() {
    store();
    if (pf::openMarket()) return pf::close();
    marketMissing_ = true;
    draw(false);
}

// Kept also when the game is left without saving.
void App::storeSettings() {
    if (!writeFile(settingsFile(), chosen_.text() + (notes_ ? "\nnotes 1" : "\nnotes 0") + "\nboard " + std::to_string(seats_) + "\nhints " + std::to_string(hints_) + "\n")) logLine("cannot write the settings");
}

void App::askNewGame() {
    if (!begun_ || game_.moves().empty() || game_.result() != Result::Open) return newGame();
    window_ = Window::Confirm;
    draw(false);
}

void App::newGame() {
    stopThinking();
    game_ = Game(chosen_);
    resumed_ = false;
    storeSettings();
    begun_ = true;
    store();
    setWindow(Window::None);
    think();
}

// --- the reader's move -----------------------------------------------------------------------

void App::think() {
    if (!thinking_ && game_.readersTurn() && window_ != Window::NewGame) search(game_.settings().level);
}

void App::hint() {
    if (!thinking_) hinting_ = true, hint_ = Move();
    setWindow(Window::None);  // also takes away what was said
    if (hinting_ && !thinking_) search(HINT_LEVEL);
}

void App::search(int level) {
    thinking_ = true;
    stop_ = false;
    done_ = false;
    const Game game = game_;
    thread_ = std::thread([this, game, level] {
        answer_ = engine_.think(game.rules(), game.board(), game.side(), level, game.history(), stop_);
        done_ = true;
    });
    pf::timer(250);
}

void App::stopThinking() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
    thinking_ = hinting_ = false;
    hint_ = Move();
}

void App::tick() {
    if (window_ == Window::Splash) return endSplash();
    if (!thinking_) return;
    if (!done_ || window_ != Window::None || review_ >= 0) return pf::timer(250);  // an open window waits
    thread_.join();
    thinking_ = false;
    if (hinting_) {
        hinting_ = false;
        hint_ = answer_;
        if (game_.settings().reader) {
            game_.setHinted();
            store();
        }
        refresh();
        return showNotes();
    }
    if (game_.play(answer_)) played();
    else logLine("the move of the reader is not legal");
}

}  // namespace dama
