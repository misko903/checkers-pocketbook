// The entry of the application in the menu of the firmware (system/config/desktop/view.json), after PB Community Market.
#pragma once
#include <string>
namespace dama {
// Adds or corrects the entry; it is listed in the games unless the user moved it elsewhere. True and the new text in
// out when something changed; false when all is in place or the file does not have the expected shape.
bool addMenuEntry(const std::string& viewJson, const std::string& title, std::string& out);
}
