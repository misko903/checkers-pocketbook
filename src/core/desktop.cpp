#include "desktop.h"

#include <memory>

#include "cJSON.h"

namespace dama {

namespace {
const char* const ID = "U_dama";
const char* const OWN = "UR_dama";  // the firmware's own entry of the same program

cJSON* item(const cJSON* o, const char* key) { return cJSON_GetObjectItemCaseSensitive(o, key); }
bool is(const cJSON* s, const char* value) { return cJSON_IsString(s) && std::string(value) == s->valuestring; }
int indexOf(const cJSON* array, const char* value) {
    for (int i = 0; i < cJSON_GetArraySize(array); ++i)
        if (is(cJSON_GetArrayItem(array, i), value)) return i;
    return -1;
}
cJSON* listOf(const cJSON* groups, const char* title) {
    cJSON* g = nullptr;
    cJSON_ArrayForEach(g, groups) if (is(item(g, "title"), title)) {
        if (!item(g, "apps")) cJSON_AddArrayToObject(g, "apps");
        return cJSON_IsArray(item(g, "apps")) ? item(g, "apps") : nullptr;
    }
    return nullptr;
}
cJSON* entry(const std::string& title) {
    cJSON* e = cJSON_CreateObject();
    cJSON_AddStringToObject(e, "path", "/mnt/ext1/applications/dama.app");
    cJSON_AddStringToObject(e, "title", title.c_str());
    // the icons need a relative path, the program an absolute one
    cJSON_AddStringToObject(cJSON_AddObjectToObject(e, "icon"), "path", "applications/dama/icon.bmp");
    cJSON_AddStringToObject(cJSON_AddObjectToObject(e, "focused_icon"), "path", "applications/dama/icon_f.bmp");
    return e;
}
}  // namespace

bool addMenuEntry(const std::string& json, const std::string& title, std::string& out) {
    std::unique_ptr<cJSON, void (*)(cJSON*)> root(cJSON_Parse(json.c_str()), cJSON_Delete);
    cJSON* apps = item(root.get(), "applications");
    cJSON* groups = item(item(root.get(), "view"), "groups");
    if (!cJSON_IsObject(apps) || !cJSON_IsArray(groups)) return false;
    cJSON* target = listOf(groups, "@Games");
    if (!target) target = listOf(groups, "@General");
    if (!target) return false;

    bool changed = false, listed = false;
    if (item(apps, OWN)) cJSON_DeleteItemFromObjectCaseSensitive(apps, OWN), changed = true;
    cJSON* g = nullptr;
    cJSON_ArrayForEach(g, groups) {
        cJSON* list = item(g, "apps");
        for (int i; (i = indexOf(list, OWN)) >= 0; changed = true) cJSON_DeleteItemFromArray(list, i);
        listed = listed || indexOf(list, ID) >= 0;
    }
    cJSON* wanted = entry(title);
    if (item(apps, ID) && cJSON_Compare(item(apps, ID), wanted, 1)) {
        cJSON_Delete(wanted);
    } else {
        cJSON_DeleteItemFromObjectCaseSensitive(apps, ID);
        cJSON_AddItemToObject(apps, ID, wanted);
        changed = true;
    }
    if (!listed) cJSON_AddItemToArray(target, cJSON_CreateString(ID)), changed = true;
    if (!changed) return false;
    char* s = cJSON_Print(root.get());
    if (!s) return false;
    out = s;
    cJSON_free(s);
    return true;
}

}  // namespace dama
