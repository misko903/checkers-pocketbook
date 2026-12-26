// Texts of the application. A language is one file in src/core/lang and one line in i18n.cpp.
#pragma once
#include <string>
#include <vector>
namespace dama {
// The language of the reader ("sk", "en_US"...), English when there is no translation. Returns the chosen one.
std::string setLang(const std::string& code);
const char* T(const std::string& key);
std::vector<std::string> languages();
size_t textCount(const std::string& lang);
}
