#pragma once
// PresetList: a module's presets as Rack's own Preset menu lists them, and the one picked, which the PRESET box shows
// (Presets of its own in docs/design.md). A module's presets are Rack's `.vcvm` files in two folders: the user's, Rack's preset
// folder for the module, and the factory's, shipped in the plugin's `presets/<module slug>/`. Each folder lists its
// presets but Rack's default preset, `template.vcvm`, each subfolder as a submenu, every level sorted by path and each
// shown by its file's name without a leading number and `_`, as Rack's appendPresetItems lists them
// (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ModuleWidget.cpp). PresetMenus (src/core/ui/PresetMenus.hpp)
// lists each folder's files, and this sorts and names them, so the core tests test the lists without a file system. Rack-free.
#include <cstdint>
#include <string>
#include <vector>

namespace hi { namespace dsp {

// A module's preset folders, as a pick names them.
enum PresetFolder { kNoPresetFolder = -1, kUserPresets = 0, kFactoryPresets = 1 };

// The preset picked, which the PRESET box shows and a patch saves while one is picked, under the keys beside each
// field: its folder, kNoPresetFolder for none, its file's path within the folder, with `/` between folders, and the
// fingerprint of what the module held of it just after it was recalled or saved (presetFingerprint in SettingsJson), so
// the box marks it changed while the module's differs. The fingerprint is saved with the pick, so an undo, which loads
// an older pick, compares the module with that pick's fingerprint, and a patch reloads with its mark as it was.
struct PresetPick {
    int folder = kNoPresetFolder;   // "presetFolder": "user" or "factory"
    std::string file;               // "presetFile", such as "02_Chords/01_Major triad.vcvm"
    uint64_t fingerprint = 0;       // "presetFingerprint", as 16 hexadecimal digits
    bool picked() const { return folder != kNoPresetFolder; }
};
// Whether two picks name the same preset with the same fingerprint.
inline bool operator==(const PresetPick& a, const PresetPick& b) {
    return a.folder == b.folder && a.file == b.file && a.fingerprint == b.fingerprint;
}
inline bool operator!=(const PresetPick& a, const PresetPick& b) { return !(a == b); }

// The name a menu shows for the preset file or folder at `path`: its last part without its extension and without a
// leading number and `_`, such as "Major triad" for "02_Chords/01_Major triad.vcvm" and "Chords" for "02_Chords".
std::string presetName(const std::string& path);

// Whether the file at `path` is a preset a menu lists: a `.vcvm` file other than Rack's default, `template.vcvm`.
bool isListedPreset(const std::string& path);

// One entry of a preset folder's menu: a preset, or a subfolder holding presets, whose entries are its submenu.
struct PresetEntry {
    std::string path;                    // within the folder, such as "02_Chords/01_Major triad.vcvm" or "02_Chords"
    std::string name;                    // as the menu shows it (presetName)
    bool folder = false;                 // a subfolder, whose entries follow
    std::vector<PresetEntry> entries;    // a subfolder's, sorted
};

// A folder's menu, from the paths of its files within it, with `/` between folders, in any order: its listed presets
// (isListedPreset), and each subfolder that holds one, every level sorted by path, byte by byte, as Rack sorts a
// folder's entries.
std::vector<PresetEntry> presetMenu(const std::vector<std::string>& files);

// The presets of a folder's menu, in its order, a subfolder's in its place.
std::vector<std::string> presetOrder(const std::vector<PresetEntry>& menu);

// The preset PRESET's ▶ (`direction` 1) or ◀ (-1) goes to from `from`: the next or previous of the user's presets,
// `user`, then the factory's, `factory`, each in its menu's order, wrapping at the ends, with no fingerprint yet, since
// the recall gives it one. From none picked, or a preset no longer in its folder, ▶ goes to the first and ◀ to the last;
// with no presets at all, to none.
PresetPick stepPreset(const std::vector<PresetEntry>& user, const std::vector<PresetEntry>& factory,
                      const PresetPick& from, int direction);

}} // namespace hi::dsp
