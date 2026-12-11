#include "PresetList.hpp"
#include <algorithm>
#include <cctype>

namespace hi { namespace dsp {

// The last part of `path`, after its last `/`.
static std::string lastPart(const std::string& path) {
    const size_t slash = path.rfind('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

// `part` without its extension, from its last `.` on, as Rack's system::getStem gives it: a name starting with its
// only `.` keeps it.
static std::string stem(const std::string& part) {
    const size_t dot = part.rfind('.');
    return (dot == std::string::npos || dot == 0) ? part : part.substr(0, dot);
}

std::string presetName(const std::string& path) {
    const std::string s = stem(lastPart(path));
    // A leading number and `_`, as Rack's regex "^\d+_" drops them
    size_t digits = 0;
    while (digits < s.size() && std::isdigit((unsigned char)s[digits])) ++digits;
    return (digits > 0 && digits < s.size() && s[digits] == '_') ? s.substr(digits + 1) : s;
}

bool isListedPreset(const std::string& path) {
    const std::string part = lastPart(path);
    const size_t dot = part.rfind('.');
    return dot != std::string::npos && dot != 0 && part.substr(dot) == ".vcvm" && presetName(path) != "template";
}

// Adds the preset at `path` to `level`, the entries of the folder `prefix` names, whose path holds the rest, `rest`.
static void addPreset(std::vector<PresetEntry>& level, const std::string& prefix, const std::string& rest) {
    const size_t slash = rest.find('/');
    if (slash == std::string::npos) {
        for (const PresetEntry& e : level) if (!e.folder && e.path == prefix + rest) return;
        PresetEntry e;
        e.path = prefix + rest;
        e.name = presetName(e.path);
        level.push_back(e);
        return;
    }
    const std::string folderPath = prefix + rest.substr(0, slash);
    for (PresetEntry& e : level)
        if (e.folder && e.path == folderPath) { addPreset(e.entries, folderPath + "/", rest.substr(slash + 1)); return; }
    PresetEntry f;
    f.path = folderPath;
    f.name = presetName(folderPath);
    f.folder = true;
    addPreset(f.entries, folderPath + "/", rest.substr(slash + 1));
    level.push_back(f);
}

// Sorts `level` and every subfolder's entries by path.
static void sortLevel(std::vector<PresetEntry>& level) {
    std::sort(level.begin(), level.end(), [](const PresetEntry& a, const PresetEntry& b) { return a.path < b.path; });
    for (PresetEntry& e : level) if (e.folder) sortLevel(e.entries);
}

std::vector<PresetEntry> presetMenu(const std::vector<std::string>& files) {
    std::vector<PresetEntry> menu;
    for (const std::string& f : files) if (isListedPreset(f)) addPreset(menu, "", f);
    sortLevel(menu);
    return menu;
}

// Adds `menu`'s presets to `order`, in its order.
static void addInOrder(const std::vector<PresetEntry>& menu, std::vector<std::string>& order) {
    for (const PresetEntry& e : menu) {
        if (e.folder) addInOrder(e.entries, order);
        else order.push_back(e.path);
    }
}

std::vector<std::string> presetOrder(const std::vector<PresetEntry>& menu) {
    std::vector<std::string> order;
    addInOrder(menu, order);
    return order;
}

PresetPick stepPreset(const std::vector<PresetEntry>& user, const std::vector<PresetEntry>& factory,
                      const PresetPick& from, int direction) {
    std::vector<PresetPick> all;
    for (const std::string& f : presetOrder(user)) { PresetPick p; p.folder = kUserPresets; p.file = f; all.push_back(p); }
    for (const std::string& f : presetOrder(factory)) { PresetPick p; p.folder = kFactoryPresets; p.file = f; all.push_back(p); }
    if (all.empty()) return PresetPick();
    const int n = (int)all.size();
    for (int i = 0; i < n; ++i)
        if (all[(size_t)i].folder == from.folder && all[(size_t)i].file == from.file)
            return all[(size_t)(((i + direction) % n + n) % n)];
    return direction > 0 ? all.front() : all.back();
}

}} // namespace hi::dsp
