#include "lessons.h"

#include <cstring>

namespace dama {

namespace {
int at(const Rules& r, const char* name) { return (name[1] - '1') * r.n + name[0] - 'a'; }

Board place(const Rules& r, std::vector<const char*> men, std::vector<const char*> kings, std::vector<const char*> black) {
    Board b;
    std::memset(b.c, 0, sizeof b.c);
    for (const char* s : men) b.c[at(r, s)] = 1;
    for (const char* s : kings) b.c[at(r, s)] = 2;
    for (const char* s : black) b.c[at(r, s)] = -1;
    return b;
}
}  // namespace

std::vector<Lesson> lessons(const Rules& r) {
    return {
        {place(r, {"c3"}, {}, {"d4", "d2"}), at(r, "c3"), r.manBack ? "rule_man_back" : "rule_man_forward"},
        {place(r, {}, {"c3"}, {}), at(r, "c3"), r.flying ? "rule_king_far" : "rule_king_near"},
        r.most ? Lesson{place(r, {"a1", "c5"}, {}, {"b2", "d4"}), -1, "rule_most"}
               : Lesson{place(r, {"a3"}, {"a1"}, {"b2", "b4"}), -1, r.queenFirst ? "rule_king_first" : "rule_free"},
    };
}

std::string promotionKey(const Rules& r) { return r.promoteMid ? "rule_last_on" : r.most ? "rule_last_end" : "rule_last_stop"; }

}  // namespace dama
