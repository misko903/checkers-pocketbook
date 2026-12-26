#include "test.h"
std::vector<Test>& tests() { static std::vector<Test> t; return t; }
int failures = 0;
int main(int argc, char** argv) {  // tests [part parts]
    const size_t part = argc > 2 ? std::stoul(argv[1]) : 0, parts = argc > 2 ? std::stoul(argv[2]) : 1;
    size_t index = 0, run = 0;
    for (auto& t : tests()) {
        if (index++ % parts != part) continue;
        ++run;
        int before = failures; t.run(); std::printf("%s %s\n", failures == before ? "ok  " : "FAIL", t.name); }
    std::printf("%d tests, %d failures\n", (int)run, failures);
    return failures != 0;
}
