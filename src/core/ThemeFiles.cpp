#include "ThemeFiles.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace hi { namespace ui {
    namespace {
        // The word a paint or "match" names the arch by, and the arch's one shape's
        const char* const kArchWord = "arch";
        // Each corner's key under "screwCorners", in ScrewCorner's order, and its name in a reason
        const char* const kCornerKeys[kScrewCornerCount] = {"topLeft", "topRight", "bottomLeft", "bottomRight"};
        const char* const kCornerNames[kScrewCornerCount] = {"top left", "top right", "bottom left", "bottom right"};
        // A theme file's extension, which its id leaves out
        const std::string kThemeExtension = ".json";

        // `word` in quotes, for a reason
        std::string quoted(const char* word) { return std::string("\"") + word + "\""; }

        // Reads the color `value` names into `color`, or gives why not in `reason`, `what` naming where it is, such as
        // "its Dark look's knobs' color"
        bool readColor(const json_t* value, const std::string& what, PanelColor& color, std::string& reason) {
            const char* word = json_string_value(value);
            if (panelColorFromWord(word, color)) return true;
            reason = word ? what + " names " + quoted(word) + ", which isn't one of the nine colors"
                          : what + " isn't a color's name";
            return false;
        }

        // Reads the pick under `key` of `object`, if it has one, into `pick`, `what` naming it as readColor's does
        bool readPick(const json_t* object, const char* key, const std::string& what, PartColor& pick, std::string& reason) {
            const json_t* value = json_object_get(object, key);
            if (!value) return true;
            PanelColor color;
            if (!readColor(value, what, color, reason)) return false;
            pick = PartColor(color);
            return true;
        }

        // Reads paint `key`, "panel" or "silkscreen", of look `look`, named `lookName`, such as "Dark", into `paint`: a
        // color, or the arch of `theme`
        bool readPaint(const json_t* look, const char* key, const std::string& lookName, const ThemeFile& theme,
                       Paint& paint, std::string& reason) {
            const std::string what = "its " + lookName + " look's " + key + " color";
            const json_t* value = json_object_get(look, key);
            if (!value) {
                reason = "its " + lookName + " look has no " + key + " color";
                return false;
            }
            const char* word = json_string_value(value);
            if (word && std::strcmp(word, kArchWord) == 0) {
                if (!theme.hasArch) {
                    reason = what + " is the arch, but it has no arch";
                    return false;
                }
                paint = Paint(theme.archBands);
                return true;
            }
            PanelColor color;
            if (!readColor(value, what, color, reason)) return false;
            paint = Paint(color);
            return true;
        }

        // Reads look `key`, "light" or "dark", of `root`, named `lookName`, into `look`
        bool readLook(const json_t* root, const char* key, const std::string& lookName, const ThemeFile& theme,
                      ThemeLook& look, std::string& reason) {
            const json_t* object = json_object_get(root, key);
            if (!json_is_object(object)) {
                reason = "it has no " + lookName + " look";
                return false;
            }
            ThemeLook read;
            if (!readPaint(object, "panel", lookName, theme, read.paints.panel, reason) ||
                !readPaint(object, "silkscreen", lookName, theme, read.paints.silkscreen, reason))
                return false;
            const std::string its = "its " + lookName + " look's ";
            if (!readPick(object, "knobs", its + "knobs' color", read.picks.knobs, reason) ||
                !readPick(object, "inputs", its + "inputs' color", read.picks.inputs, reason) ||
                !readPick(object, "outputs", its + "outputs' color", read.picks.outputs, reason) ||
                !readPick(object, "screws", its + "screws' color", read.picks.screws, reason))
                return false;
            const json_t* corners = json_object_get(object, "screwCorners");
            if (corners && !json_is_object(corners)) {
                reason = its + "screw corners aren't a list of corners";
                return false;
            }
            for (int c = 0; c < kScrewCornerCount && corners; ++c)
                if (!readPick(corners, kCornerKeys[c], its + kCornerNames[c] + " screw's color", read.picks.screwCorners[c], reason))
                    return false;
            const json_t* modules = json_object_get(object, "modules");
            if (modules && !json_is_object(modules)) {
                reason = its + "modules aren't a list of modules";
                return false;
            }
            const char* slug;
            const json_t* parts;
            json_object_foreach(const_cast<json_t*>(modules), slug, parts) {
                if (!json_is_object(parts)) {
                    reason = its + slug + " parts aren't a list of parts";
                    return false;
                }
                const char* label;
                const json_t* value;
                json_object_foreach(const_cast<json_t*>(parts), label, value) {
                    PanelColor color;
                    if (!readColor(value, its + "color for " + slug + "'s " + label, color, reason)) return false;
                    read.picks.modules[slug][label] = color;
                }
            }
            look = read;
            return true;
        }

        // Reads "arch" of `root`, if it has one, into `theme`
        bool readArch(const json_t* root, ThemeFile& theme, std::string& reason) {
            const json_t* arch = json_object_get(root, "arch");
            if (!arch) return true;
            const char* shape = json_string_value(json_object_get(arch, "shape"));
            if (!shape || std::strcmp(shape, kArchWord) != 0) {
                reason = shape ? "its arch's shape is " + quoted(shape) + ", which isn't the arch" : "its arch has no shape";
                return false;
            }
            const json_t* bands = json_object_get(arch, "bands");
            if (!json_is_array(bands) || json_array_size(bands) != (size_t)kArchBands) {
                reason = "its arch doesn't have seven bands";
                return false;
            }
            for (int b = 0; b < kArchBands; ++b) {
                const std::string what = "its arch's band " + std::to_string(b + 1);
                if (!readColor(json_array_get(bands, b), what, theme.archBands[b], reason)) return false;
                if (theme.archBands[b] == PanelColor::Black) {
                    reason = what + " is black, which no band can be";
                    return false;
                }
            }
            theme.hasArch = true;
            return true;
        }

        // Reads "match" of `root` into `theme`
        bool readMatch(const json_t* root, ThemeFile& theme, std::string& reason) {
            const char* word = json_string_value(json_object_get(root, "match"));
            if (!word) {
                reason = "it has no Match theme color";
                return false;
            }
            if (std::strcmp(word, kArchWord) == 0) {
                if (!theme.hasArch) {
                    reason = "its Match theme color is the arch, but it has no arch";
                    return false;
                }
                theme.match.arch = true;
                return true;
            }
            if (litColorFromWord(word, theme.match.color)) return true;
            reason = "its Match theme color names " + quoted(word) + ", which isn't one of the eight display colors";
            return false;
        }

        // The word paint `paint` is saved as
        const char* paintWord(const Paint& paint) { return paint.isArch() ? kArchWord : panelColorWord(paint.color); }

        // Adds pick `pick` to `object` under `key`, if it's picked
        void addPick(json_t* object, const char* key, const PartColor& pick) {
            if (pick.picked) json_object_set_new(object, key, json_string(panelColorWord(pick.color)));
        }

        // Look `look` as its file holds it
        json_t* lookToJson(const ThemeLook& look) {
            json_t* object = json_object();
            json_object_set_new(object, "panel", json_string(paintWord(look.paints.panel)));
            json_object_set_new(object, "silkscreen", json_string(paintWord(look.paints.silkscreen)));
            addPick(object, "knobs", look.picks.knobs);
            addPick(object, "inputs", look.picks.inputs);
            addPick(object, "outputs", look.picks.outputs);
            addPick(object, "screws", look.picks.screws);
            json_t* corners = json_object();
            for (int c = 0; c < kScrewCornerCount; ++c) addPick(corners, kCornerKeys[c], look.picks.screwCorners[c]);
            if (json_object_size(corners) > 0) json_object_set_new(object, "screwCorners", corners);
            else json_decref(corners);
            if (!look.picks.modules.empty()) {
                json_t* modules = json_object();
                for (const auto& module : look.picks.modules) {
                    json_t* parts = json_object();
                    for (const auto& part : module.second)
                        json_object_set_new(parts, part.first.c_str(), json_string(panelColorWord(part.second)));
                    json_object_set_new(modules, module.first.c_str(), parts);
                }
                json_object_set_new(object, "modules", modules);
            }
            return object;
        }
    }

    bool ComponentPicks::operator==(const ComponentPicks& o) const {
        return knobs == o.knobs && inputs == o.inputs && outputs == o.outputs && screws == o.screws &&
               std::equal(screwCorners, screwCorners + kScrewCornerCount, o.screwCorners) && modules == o.modules;
    }

    LitColor ThemeFile::matchColor(int band) const {
        return match.arch ? litColorOf(archBands[band < 0 ? 0 : band >= kArchBands ? kArchBands - 1 : band]) : match.color;
    }

    bool ThemeFile::operator==(const ThemeFile& o) const {
        return id == o.id && name == o.name && light == o.light && dark == o.dark && hasArch == o.hasArch &&
               (!hasArch || std::equal(archBands, archBands + kArchBands, o.archBands)) && match == o.match;
    }

    std::string fileNameOf(const std::string& path) {
        const size_t slash = path.find_last_of("/\\");
        return slash == std::string::npos ? path : path.substr(slash + 1);
    }

    bool isThemeFile(const std::string& path) {
        const std::string file = fileNameOf(path);
        const size_t n = kThemeExtension.size();
        return file.size() > n && file.compare(file.size() - n, n, kThemeExtension) == 0;
    }

    std::string themeIdOf(const std::string& path) {
        const std::string file = fileNameOf(path);
        return isThemeFile(file) ? file.substr(0, file.size() - kThemeExtension.size()) : file;
    }

    bool themeFromJson(const json_t* root, const std::string& id, ThemeFile& theme, std::string& reason) {
        if (!json_is_object(root)) {
            reason = "it isn't a theme";
            return false;
        }
        ThemeFile read;
        read.id = id;
        const char* name = json_string_value(json_object_get(root, "name"));
        if (!name || !*name) {
            reason = "it has no name";
            return false;
        }
        read.name = name;
        if (!readArch(root, read, reason) || !readLook(root, "light", "Light", read, read.light, reason) ||
            !readLook(root, "dark", "Dark", read, read.dark, reason) || !readMatch(root, read, reason))
            return false;
        theme = read;
        return true;
    }

    bool themeFromText(const std::string& text, const std::string& id, ThemeFile& theme, std::string& reason) {
        json_error_t error;
        json_t* root = json_loads(text.c_str(), 0, &error);
        if (!root) {
            reason = "it isn't JSON: " + std::string(error.text) + " on line " + std::to_string(error.line);
            return false;
        }
        const bool read = themeFromJson(root, id, theme, reason);
        json_decref(root);
        return read;
    }

    json_t* themeToJson(const ThemeFile& theme) {
        json_t* root = json_object();
        json_object_set_new(root, "name", json_string(theme.name.c_str()));
        json_object_set_new(root, "light", lookToJson(theme.light));
        json_object_set_new(root, "dark", lookToJson(theme.dark));
        if (theme.hasArch) {
            json_t* arch = json_object();
            json_object_set_new(arch, "shape", json_string(kArchWord));
            json_t* bands = json_array();
            for (PanelColor band : theme.archBands) json_array_append_new(bands, json_string(panelColorWord(band)));
            json_object_set_new(arch, "bands", bands);
            json_object_set_new(root, "arch", arch);
        }
        json_object_set_new(root, "match", json_string(theme.match.arch ? kArchWord : litColorWord(theme.match.color)));
        return root;
    }

    std::string themeToText(const ThemeFile& theme) {
        json_t* root = themeToJson(theme);
        char* dumped = json_dumps(root, JSON_INDENT(2));
        json_decref(root);
        const std::string text = dumped ? dumped : "";
        std::free(dumped);
        return text;
    }
}} // namespace hi::ui
