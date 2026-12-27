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

namespace dama {

class App {
public:
    App();
    ~App();
    void start();      // once, before the first show
    void show();       // draws everything
    void tap(int x, int y);
    void back();       // the key Back
    void menu();       // the key Menu
    void tick();
    void exit();       // the application ends

private:
    enum class Window { None, Splash, Menu, NewGame, Over, Note };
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
    int shaded(int grey) const { return 255 - (255 - grey) * shade_ / 100; }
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
    void openWindow(const Rect& r);
    void drawPicture(bool black);
    void drawSplash();
    void endSplash();
    void drawMenu();
    void drawNewGame();
    void drawOver();
    void drawNote();  // the application was added to the games of the reader
    void arrow(int x, int y, int direction, std::function<void()> action);
    void refresh();                   // the changed squares and the notes

    int squareAt(int col, int row) const;
    int signature(int col, int row) const;
    std::string status() const;
    void setWindow(Window w);
    void openPage(int page);
    void newGame();
    void tapSquare(int sq);
    void played();
    void undo();
    void think();
    void stopThinking();
    void leave(bool save);
    void store();
    bool prepareMenu();  // true when the entry is new

    Game game_;
    Settings chosen_;  // on the screens of a new game
    int page_ = 0;     // of a new game: players, colour, level with rules
    std::vector<uint8_t> path_;  // the chosen piece and where it has jumped already
    std::string atStart_;        // the stored game as it was, for leaving without saving
    bool begun_ = false;          // the player started this game, it is stored even without a move
    bool hadGame_ = false, discard_ = false, started_ = false;
    Window window_ = Window::None, afterSplash_ = Window::None, afterNote_ = Window::None;
    std::vector<Button> buttons_;
    int unit_ = 1000, cell_ = 0, boardX_ = 0, boardY_ = 0;
    int shade_ = 100;
    Rect clip_;
    std::map<std::pair<int, int>, std::vector<unsigned char>> sprites_;
    std::vector<int> shown_;  // signatures of the squares on the screen

    Engine engine_;
    std::thread thread_;
    std::atomic<bool> stop_{false}, done_{false};
    bool thinking_ = false;
    Move answer_;
};

}  // namespace dama
