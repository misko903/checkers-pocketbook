// The screens: the game, its menu, a new game and the result.
#pragma once
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "ai.h"
#include "game.h"
#include "lessons.h"
#include "platform.h"
#include "stats.h"

namespace dama {

class App {
public:
    App();
    ~App();
    void start();      // once, before the first show
    void show();       // draws everything
    void redraw() { if (started_) draw(true); }  // the dark mode was turned on or off
    void tap(int x, int y);
    void back();       // the key Back
    void menu();       // the key Menu
    void home();       // the key Home
    void previous();   // the keys for turning pages: takes a move back
    void next();       // plays it again, without one suggests a move
    void tick();
    void exit();       // the application ends

private:
    enum class Window { None, Splash, Menu, NewGame, Over, Note, About, Settings, Stats, Rules, Confirm };
    struct Rect {
        int x = 0, y = 0, w = 0, h = 0;
        bool has(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    };
    struct Button {
        Rect r;
        std::function<void()> action;
    };

    // drawing; all of it goes through shade_ and clip_
    int u(int v) const { return v * unit_ / 1000; }
    int shaded(int grey) const;
    struct Kept {  // while it lives, colours look the same in the dark mode
        explicit Kept(App& a) : app(a) { app.kept_ = pf::inverted(); }
        ~Kept() { app.kept_ = false; }
        App& app;
    };
    void fill(int x, int y, int w, int h, int grey);
    void blit(int x, int y, int w, int h, const std::vector<unsigned char>& pixels);
    void frame(int x, int y, int w, int h, int thick, int grey);
    void rounded(const Rect& r, int radius, int thick, int border, int inside);  // inside -1: left as it is
    void text(int x, int y, const std::string& s, int size, int align, int grey = 0, int maxWidth = 0, bool bold = false);
    void draw(bool full);
    void drawBase();
    void drawCell(int col, int row);  // on the screen, from the top left
    void drawNotes();
    void drawStatus();
    int side() const { return u(notes_ ? 840 : 960); }  // of the board
    int notesTop() const { return boardY_ + side() + u(52); }  // everything under the board
    void openWindow(const Rect& r);
    void drawPicture(bool black, int up = 0);
    void drawSplash();
    void endSplash();
    void drawMenu();
    void drawNewGame();
    void drawOver();
    void drawAbout();
    void drawSettings();
    void drawStats();
    void drawRules();
    void drawLesson(int x, int y, int cell, const dama::Rules& rules, const Lesson& lesson);
    int paragraph(int x, int y, int w, const std::string& s, int size);
    void drawConfirm();
    void drawReview();  // its buttons under the moves
    void foot(const Rect& r, int height);  // the button Close at the bottom of a window
    void drawNote();  // the application was added to the games of the reader
    void arrow(int x, int y, int direction, std::function<void()> action);
    void refresh();                   // the changed squares and the notes

    int squareAt(int col, int row) const;
    int signature(int col, int row) const;
    std::string status() const;
    void setWindow(Window w);
    void openPage(int page);
    void review(int move);
    size_t moveShown() const { return review_ >= 0 ? static_cast<size_t>(review_) : game_.moves().size(); }
    void openRules(Variant v);
    void closeRules();
    void askNewGame();  // when another one would be lost
    void newGame();
    void tapSquare(int sq);
    void played();
    void undo();
    void hint();
    void search(int level);
    void showNotes();
    void update();  // the application, through the market
    void storeSettings();
    bool turning() const { return !game_.settings().reader && seats_ == Turning; }
    void think();
    void stopThinking();
    void leave(bool save);
    void store();
    bool prepareMenu();  // true when the entry is new

    Game game_;
    enum Seats { Fixed, Turning, Opposite, SEATS };  // two players: the board stays, turns, or black pieces face the other side
    int seats_ = Fixed;
    Stats stats_;
    bool resumed_ = false;             // the game is the stored one
    std::unique_ptr<Game> resumedEnd_;  // its counted end; leaving without saving opens that game again
    bool marketMissing_ = false;
    int hints_ = 0;  // the player may ask for a move
    int notes_ = 1;  // the moves are written under the board, else it stands in the middle
    Settings chosen_;  // on the screens of a new game
    int page_ = 0;     // of a new game: players, colour, level with rules
    std::vector<uint8_t> path_;  // the chosen piece and where it has jumped already
    std::string atStart_;        // the stored game as it was, for leaving without saving
    bool begun_ = false;          // the player started this game, it is stored even without a move
    bool hadGame_ = false, discard_ = false, started_ = false;
    Window window_ = Window::None, afterSplash_ = Window::None, afterNote_ = Window::None;
    std::vector<Button> buttons_;
    int review_ = -1;                                // the game is shown after so many moves
    std::vector<std::pair<Rect, int>> noteSpots_;    // the written moves on the screen
    Window rulesFrom_ = Window::None;
    Variant rulesOf_ = Variant::Slovak;
    int unit_ = 1000, cell_ = 0, boardX_ = 0, boardY_ = 0;
    int shade_ = 100;
    bool kept_ = false;
    Rect clip_, box_;  // box_: the open window
    std::string why_;  // the key of the text why the tapped piece cannot move
    std::map<std::pair<int, int>, std::vector<unsigned char>> sprites_;
    std::vector<int> shown_;  // signatures of the squares on the screen

    Engine engine_;
    std::thread thread_;
    std::atomic<bool> stop_{false}, done_{false};
    bool thinking_ = false, hinting_ = false;  // hinting: the search is for the player
    Move hint_;                                // shown when it has a length
    Move answer_;
};

}  // namespace dama
