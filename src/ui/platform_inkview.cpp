// The application on the reader.
#include <dlfcn.h>
#include <inkview.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <map>

#include "app.h"
#include "files.h"
#include "platform.h"

namespace {

dama::App* app = nullptr;

const int INVERTED = 268;  // EVT_SCREEN_INVERSION_MODE_CHANGED, not in the SDK used here

int colour(int grey) { return grey * 0x010101; }

ifont* font(int size, bool bold) {
    static std::map<std::pair<int, bool>, ifont*> fonts;
    ifont*& f = fonts[std::make_pair(size, bold)];
    if (!f) f = OpenFont(bold ? DEFAULTFONTB : DEFAULTFONT, size, 1);
    return f;
}

// Firmware 6.8 and newer turns the display over in the dark mode, but only for applications that say they can bear it.
// Looked up at run time: older firmware does not have these functions.
void allowDarkMode() {
    const auto allow = reinterpret_cast<void (*)(int)>(dlsym(RTLD_DEFAULT, "IvSetAppCapability"));
    if (allow && dlsym(RTLD_DEFAULT, "IvGetScreenModeInversion")) allow(1 << 0);  // APP_CAPABILITY_SUPPORT_SCREEN_INVERSION
}

void timerProc() {
    if (app) app->tick();
}

int handler(int type, int par1, int par2) {
    if (type == EVT_INIT) {
        allowDarkMode();
        SetPanelType(PANEL_DISABLED);  // the whole display, as the chess
        app = new dama::App();
        app->start();
        logLine("start " + pf::version() + ", " + std::to_string(ScreenWidth()) + "x" + std::to_string(ScreenHeight()) + ", " + pf::language() + (pf::inverted() ? ", dark" : ""));
    }
    if (!app) return 0;
    switch (type) {
        case EVT_SHOW: app->show(); break;
        case INVERTED: app->redraw(); break;
        case EVT_POINTERUP: app->tap(par1, par2); break;
        case EVT_KEYPRESS:
            switch (par1) {
                case IV_KEY_BACK: app->back(); return 1;
                case IV_KEY_MENU: app->menu(); return 1;
                case IV_KEY_HOME: app->home(); return 1;
                case IV_KEY_PREV: case IV_KEY_PREV2: case IV_KEY_LEFT: app->previous(); return 1;
                case IV_KEY_NEXT: case IV_KEY_NEXT2: case IV_KEY_RIGHT: app->next(); return 1;
                default: return 0;
            }
        case EVT_EXIT:
            ClearTimer(timerProc);
            app->exit();  // not deleted: CloseApp may come here from inside of its own function
            break;
        default: break;
    }
    return 0;
}

}  // namespace

namespace pf {
int width() { return ScreenWidth(); }
int height() { return ScreenHeight(); }
void fill(int x, int y, int w, int h, int grey) { FillArea(x, y, w, h, colour(grey)); }
void blit(int x, int y, int w, int h, const unsigned char* pixels) {
    static std::vector<unsigned char> memory;
    memory.resize(sizeof(ibitmap) + static_cast<size_t>(w) * h);
    ibitmap* b = reinterpret_cast<ibitmap*>(memory.data());
    b->width = b->scanline = static_cast<unsigned short>(w);
    b->height = static_cast<unsigned short>(h);
    b->depth = 8;
    std::memcpy(b->data, pixels, static_cast<size_t>(w) * h);
    DrawBitmap(x, y, b);
}
int textWidth(const std::string& s, int size, bool bold) {
    SetFont(font(size, bold), BLACK);
    return StringWidth(s.c_str());
}
void text(int x, int y, const std::string& s, int size, int grey, bool bold) {
    const int w = textWidth(s, size, bold);
    SetFont(font(size, bold), colour(grey));
    DrawTextRect(x, y - size, w + size, 2 * size, s.c_str(), ALIGN_LEFT | VALIGN_MIDDLE);
}
void update(int x, int y, int w, int h) { PartialUpdate(x, y, w, h); }
void updateAll() { FullUpdate(); }
bool inverted() {
    static const auto get = reinterpret_cast<bool (*)()>(dlsym(RTLD_DEFAULT, "IvGetScreenModeInversion"));
    return get && get();
}
void timer(int ms) { SetHardTimer("dama", timerProc, ms); }
void close() { CloseApp(); }
bool openMarket() {
    const std::string path = storage() + "/applications/market.app";
    if (access(path.c_str(), F_OK) != 0) return false;
    // looked up at run time, as the market itself does it
    using NewTaskFn = int (*)(const char*, const char* const[], const char*, const char*, const ibitmap*, unsigned int);
    const auto newTask = reinterpret_cast<NewTaskFn>(dlsym(RTLD_DEFAULT, "NewTask"));
    const char* const args[] = {path.c_str(), nullptr};
    const int rc = newTask ? newTask(path.c_str(), args, "market", "PB Community Market", nullptr, TASK_MAKEACTIVE) : -1;
    logLine("market: " + std::to_string(rc));
    return rc >= 0;
}
std::string version() {
    // a string of its own: the market reads the installed version from the program
    static const char* const volatile text = DAMA_VERSION;
    return text;
}
std::string language() {
    const char* l = currentLang();
    return l ? l : "en";
}
std::string storage() { return "/mnt/ext1"; }
}  // namespace pf

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--check")) return 0;  // the launcher asks if the libraries load
    InkViewMain(handler);
    return 0;
}
