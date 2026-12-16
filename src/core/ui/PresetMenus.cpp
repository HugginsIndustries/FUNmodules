#include "PresetMenus.hpp"
#include "RackFiles.hpp"
#include "../SettingsJson.hpp"
#include <algorithm>
#include <cstdlib>

namespace hi { namespace ui {

// `path` with `/` between its folders, as Rack's system::getEntries gives its entries, so paths from the system's
// dialogs compare with them on every system.
static std::string forwardSlashes(std::string path) {
    std::replace(path.begin(), path.end(), '\\', '/');
    return path;
}

// The path of the file at `path` within the folder `folder`, with `/` between folders, or "" when it isn't in it.
static std::string fileWithin(const std::string& folder, const std::string& path) {
    std::string prefix = forwardSlashes(folder);
    if (prefix.empty()) return "";
    if (prefix.back() != '/') prefix += '/';
    const std::string p = forwardSlashes(path);
    return (p.size() > prefix.size() && p.compare(0, prefix.size(), prefix) == 0) ? p.substr(prefix.size()) : "";
}

// Takes from `moduleJ`, a module's JSON, what a preset never holds: its ids, as Rack's ModuleWidget::save and load strip
// them (Module::jsonStripIds), its bypass, its pick, and its panel's look, its theme, the global display colors and the
// readouts' units (hi::dsp::dropNonPresetKeys).
static void stripNonPreset(json_t* moduleJ) {
    for (const char* key : {"id", "leftModuleId", "rightModuleId", "bypass"}) json_object_del(moduleJ, key);
    if (json_t* data = json_object_get(moduleJ, "data")) hi::dsp::dropNonPresetKeys(data);
}

// The fingerprint of what `module` holds of a preset now (hi::dsp::presetFingerprint).
static uint64_t fingerprintOf(rack::engine::Module* module) {
    json_t* moduleJ = APP->engine->moduleToJson(module);
    const uint64_t print = hi::dsp::presetFingerprint(moduleJ);
    json_decref(moduleJ);
    return print;
}

std::string presetFolderPath(rack::plugin::Model* model, int folder) {
    if (!model) return "";
    if (folder == hi::dsp::kUserPresets) return model->getUserPresetDirectory();
    if (folder == hi::dsp::kFactoryPresets) return model->getFactoryPresetDirectory();
    return "";
}

std::vector<hi::dsp::PresetEntry> readPresetMenu(rack::plugin::Model* model, int folder) {
    const std::string dir = presetFolderPath(model, folder);
    std::vector<std::string> files;
    try {
        if (!dir.empty() && rack::system::isDirectory(dir))
            for (const std::string& entry : rack::system::getEntries(dir, -1)) {
                if (!rack::system::isFile(entry)) continue;
                const std::string within = fileWithin(dir, entry);
                if (!within.empty()) files.push_back(within);
            }
    } catch (const rack::Exception&) {
        // A folder that can't be read lists nothing, as one that doesn't exist
    }
    return hi::dsp::presetMenu(files);
}

std::string recallPreset(rack::engine::Module* module, hi::dsp::PresetPick& pick, int folder, const std::string& file) {
    const std::string path = rack::system::join(presetFolderPath(module->model, folder), file);
    const std::string name = rack::system::getFilename(path);
    std::string text;
    json_error_t error;
    json_t* moduleJ = readText(path, text) ? json_loads(text.c_str(), 0, &error) : nullptr;
    if (!moduleJ) return "Couldn't read " + name + ".";
    std::string failure;
    const char* pluginSlug = json_string_value(json_object_get(moduleJ, "plugin"));
    const char* modelSlug = json_string_value(json_object_get(moduleJ, "model"));
    if (!pluginSlug || !modelSlug || module->model->plugin->slug != pluginSlug || module->model->slug != modelSlug) {
        failure = "Couldn't load " + name + ": it isn't a " + module->model->name + " preset.";
    } else {
        stripNonPreset(moduleJ);
        try {
            APP->engine->moduleFromJson(module, moduleJ);
        } catch (const rack::Exception& e) {
            failure = "Couldn't load " + name + ": " + e.what();
        }
    }
    json_decref(moduleJ);
    if (!failure.empty()) return failure;
    hi::dsp::PresetPick picked;
    picked.folder = folder;
    picked.file = file;
    picked.fingerprint = fingerprintOf(module);
    pick = picked;
    return "";
}

std::string savePreset(rack::engine::Module* module, hi::dsp::PresetPick& pick, const std::string& path) {
    json_t* moduleJ = APP->engine->moduleToJson(module);
    stripNonPreset(moduleJ);
    const uint64_t print = hi::dsp::presetFingerprint(moduleJ);
    try {
        rack::system::createDirectories(rack::system::getDirectory(path));
    } catch (const rack::Exception&) {
        // The write below fails and says so
    }
    char* dumped = json_dumps(moduleJ, JSON_INDENT(2));
    json_decref(moduleJ);
    const bool written = dumped && writeText(path, dumped);
    std::free(dumped);
    if (!written) return "Couldn't save " + rack::system::getFilename(path) + ".";
    const std::string within = fileWithin(presetFolderPath(module->model, hi::dsp::kUserPresets), path);
    if (!within.empty()) {
        pick.folder = hi::dsp::kUserPresets;
        pick.file = within;
        pick.fingerprint = print;
    }
    return "";
}

bool presetChanged(rack::engine::Module* module, const hi::dsp::PresetPick& pick) {
    return pick.picked() && fingerprintOf(module) != pick.fingerprint;
}

SaveAsStart saveAsStart(rack::engine::Module* module, const hi::dsp::PresetPick& pick) {
    const std::string userFolder = presetFolderPath(module->model, hi::dsp::kUserPresets);
    try {
        rack::system::createDirectories(userFolder);
    } catch (const rack::Exception&) {
        // The dialog opens where it can
    }
    const bool user = pick.folder == hi::dsp::kUserPresets;
    SaveAsStart start;
    start.folder = user ? rack::system::getDirectory(rack::system::join(userFolder, pick.file)) : userFolder;
    start.name = user ? rack::system::getFilename(pick.file)
               : pick.picked() ? hi::dsp::presetName(pick.file) + ".vcvm" : std::string("Untitled.vcvm");
    return start;
}

std::string presetSavePath(const std::string& chosen) {
    return rack::system::getExtension(chosen) == ".vcvm" ? chosen : chosen + ".vcvm";
}

std::string presetStepName(const std::string& file) {
    std::string name = kPresetTitle;
    size_t from = 0;
    while (from <= file.size()) {
        const size_t slash = file.find('/', from);
        const size_t to = slash == std::string::npos ? file.size() : slash;
        name += " " + hi::dsp::presetName(file.substr(from, to - from));
        if (slash == std::string::npos) break;
        from = slash + 1;
    }
    return name;
}

// Adds to `into` the rows of `entries`, the presets of `folder` in one level of its menu: each preset a row that recalls
// it, each subfolder a submenu of its own rows, or "(None)" when there are none, as Rack's Preset menu lists a folder.
static void appendPresetRows(Menu* into, rack::engine::Module* module, hi::dsp::PresetPick* pick, int folder,
                             const std::vector<hi::dsp::PresetEntry>& entries, const ShowFailure& showFailure) {
    if (entries.empty()) {
        into->addChild(rack::createMenuLabel("(None)"));
        return;
    }
    for (const hi::dsp::PresetEntry& e : entries) {
        if (e.folder) {
            const std::vector<hi::dsp::PresetEntry> inner = e.entries;
            into->addChild(menu::createSubmenuItem(e.name, [module, pick, folder, inner, showFailure](Menu* sub) {
                appendPresetRows(sub, module, pick, folder, inner, showFailure);
            }));
            continue;
        }
        const std::string file = e.path;
        into->addChild(menu::createCheckItem(e.name, "",
            [pick, folder, file]{ return pick->folder == folder && pick->file == file; },
            [module, pick, folder, file, showFailure]{
                // A failure changes nothing, so its step records nothing, dialog and all
                const std::string failure = recallPreset(module, *pick, folder, file);
                if (!failure.empty() && showFailure) showFailure(failure);
            }));
    }
}

menu::StayOpenItem* createPresetItem(rack::engine::Module* module, hi::dsp::PresetPick& pick, ShowFailure showFailure,
                                     std::function<void(const menu::RecordStep&)> saveAs) {
    hi::dsp::PresetPick* p = &pick;
    return menu::createSubmenuItem(kPresetTitle, [module, p, showFailure, saveAs](Menu* sub) {
        rack::plugin::Model* model = module->model;
        sub->addChild(rack::createMenuLabel("User presets"));
        appendPresetRows(sub, module, p, hi::dsp::kUserPresets, readPresetMenu(model, hi::dsp::kUserPresets), showFailure);
        menu::addSection(sub, "Factory presets");
        appendPresetRows(sub, module, p, hi::dsp::kFactoryPresets, readPresetMenu(model, hi::dsp::kFactoryPresets), showFailure);
        sub->addChild(new rack::ui::MenuSeparator);
        sub->addChild(menu::createClosingItem("Save", "", [module, p, showFailure](const menu::RecordStep& record) {
            const std::string path = rack::system::join(presetFolderPath(module->model, hi::dsp::kUserPresets), p->file);
            std::string failure;
            record([module, p, &path, &failure]{ failure = savePreset(module, *p, path); });
            if (!failure.empty() && showFailure) showFailure(failure);
        })->enabledWhen([p]{ return p->folder == hi::dsp::kUserPresets; }, "Needs a user preset"));
        sub->addChild(menu::createClosingItem("Save as…", "", saveAs));
        sub->addChild(rack::createMenuItem("Open presets folder", "", [model]{
            const std::string dir = presetFolderPath(model, hi::dsp::kUserPresets);
            try {
                rack::system::createDirectories(dir);
            } catch (const rack::Exception&) {
                // The file manager says the folder is missing
            }
            rack::system::openDirectory(dir);
        }));
    });
}

void PresetView::read() {
    if (!module || !pick) return;
    user = readPresetMenu(module->model, hi::dsp::kUserPresets);
    factory = readPresetMenu(module->model, hi::dsp::kFactoryPresets);
    changed = presetChanged(module, *pick);
    seen = *pick;
}

void PresetView::update(double now) {
    if (!module || !pick) return;
    if (readAt >= 0.0 && now - readAt < kPresetReadSec && seen == *pick) return;
    read();
    readAt = now;
}

std::string PresetView::text() const {
    if (!pick || !pick->picked()) return prompt;
    return (changed ? "*" : "") + hi::dsp::presetName(pick->file);
}

bool PresetView::canStep(int direction) const {
    if (!module || !pick) return false;
    const hi::dsp::PresetPick to = hi::dsp::stepPreset(user, factory, *pick, direction);
    return to.picked() && (changed || to.folder != pick->folder || to.file != pick->file);
}

void PresetView::step(int direction, const ShowFailure& showFailure) {
    if (!module || !pick) return;
    read();
    const hi::dsp::PresetPick to = hi::dsp::stepPreset(user, factory, *pick, direction);
    if (!to.picked()) return;
    std::string failure;
    rack::engine::Module* m = module;
    hi::dsp::PresetPick* p = pick;
    menu::recordChange(menu::MenuModule(m), presetStepName(to.file), [m, p, &to, &failure]{
        failure = recallPreset(m, *p, to.folder, to.file);
    });
    if (!failure.empty() && showFailure) showFailure(failure);
}

void fillPresetArrow(layout::ArrowButton& arrow, const std::shared_ptr<PresetView>& view, ShowFailure showFailure) {
    const int direction = arrow.stepDirection();
    arrow.enabled = [view, direction]{
        view->update(rack::system::getTime());
        return view->canStep(direction);
    };
    arrow.reason = []{ return std::string("No other preset"); };
    arrow.stepBox = [view, direction, showFailure]{ view->step(direction, showFailure); };
}

}} // namespace hi::ui
