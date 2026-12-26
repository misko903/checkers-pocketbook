#include "files.h"

#include <cstdio>
#include <ctime>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define mkdir(p, m) _mkdir(p)
#define fsync _commit
#else
#include <unistd.h>
#endif

#include "platform.h"

bool readFile(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    out.clear();
    char part[4096];
    for (size_t n; (n = std::fread(part, 1, sizeof part, f)) > 0;) out.append(part, n);
    const bool ok = !std::ferror(f);
    std::fclose(f);
    return ok;
}

bool writeFile(const std::string& path, const std::string& text) {
    const std::string temp = path + ".tmp";
    std::FILE* f = std::fopen(temp.c_str(), "wb");
    if (!f) return false;
    bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size() && std::fflush(f) == 0 && fsync(fileno(f)) == 0;
    ok = std::fclose(f) == 0 && ok;
#ifdef _WIN32
    if (ok) std::remove(path.c_str());
#endif
    if (ok && std::rename(temp.c_str(), path.c_str()) == 0) return true;
    std::remove(temp.c_str());
    return false;
}

void makeDirs(const std::string& path) {
    for (size_t i = 1; i <= path.size(); ++i)
        if (i == path.size() || path[i] == '/') mkdir(path.substr(0, i).c_str(), 0755);
}

void logLine(const std::string& text) {
    const std::string path = pf::storage() + "/system/dama/log.txt";
    struct stat st;
    std::FILE* f = std::fopen(path.c_str(), stat(path.c_str(), &st) == 0 && st.st_size > 100000 ? "w" : "a");
    if (!f) return;
    const std::time_t t = std::time(nullptr);
    char stamp[32];
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    std::fprintf(f, "[%s] %s\n", stamp, text.c_str());
    std::fclose(f);
}
