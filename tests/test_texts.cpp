#include "desktop.h"
#include "i18n.h"
#include "test.h"
using namespace dama;
TEST(languages_are_complete) {
    EQ((int)languages().size(), 8);
    for (auto& l : languages()) EQ((int)textCount(l), (int)textCount("en"));
    EQ(setLang("sk_SK"), "sk"); EQ(std::string(T("title")), "Dáma"); EQ(setLang("CZ"), "cs"); EQ(setLang("uk"), "en"); setLang("sk");
}
TEST(menu_entry) {
    const std::string v = R"({"applications":{"PB_Chess":{"path":"x"},"UR_dama":{}},"view":{"groups":[{"title":"@General","apps":["UR_dama"]},{"title":"@Games","apps":["PB_Chess"]}]}})";
    std::string a, b; CHECK(addMenuEntry(v, "Dáma", a)); CHECK(a.find("UR_dama") == std::string::npos);
    CHECK(a.find("U_dama", a.find("@Games")) != std::string::npos); CHECK(a.find("PB_Chess") != std::string::npos);
    CHECK(!addMenuEntry(a, "Dáma", b)); CHECK(addMenuEntry(a, "Dame", b)); CHECK(!addMenuEntry("{}", "x", b)); CHECK(!addMenuEntry("", "x", b));
}
