#include "i18n.h"

#include <map>

namespace dama {

namespace {
typedef std::map<std::string, const char*> Texts;
const std::map<std::string, Texts>& all() {
    static const std::map<std::string, Texts> texts = {
        {"en", {
#include "lang/en.inc"
        }},
        {"sk", {
#include "lang/sk.inc"
        }},
        {"cs", {
#include "lang/cs.inc"
        }},
        {"de", {
#include "lang/de.inc"
        }},
        {"pl", {
#include "lang/pl.inc"
        }},
        {"fr", {
#include "lang/fr.inc"
        }},
        {"es", {
#include "lang/es.inc"
        }},
        {"it", {
#include "lang/it.inc"
        }},
    };
    return texts;
}
std::string current = "en";
}  // namespace

std::string setLang(const std::string& code) {
    std::string two = code.substr(0, 2);
    for (char& c : two) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    if (two == "cz") two = "cs";  // the firmware may use the code of the country
    current = all().count(two) ? two : "en";
    return current;
}

const char* T(const std::string& key) {
    for (const std::string& lang : {current, std::string("en")}) {
        const Texts& t = all().at(lang);
        const auto it = t.find(key);
        if (it != t.end()) return it->second;
    }
    return "?";
}

std::vector<std::string> languages() {
    std::vector<std::string> v;
    for (const auto& l : all()) v.push_back(l.first);
    return v;
}
size_t textCount(const std::string& lang) { return all().at(lang).size(); }

}  // namespace dama
