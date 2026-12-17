#include "UserThemes.hpp"
#include "RackFiles.hpp"
#include "SystemDialogs.hpp"
#include "../ThemeLibrary.hpp"

namespace hi { namespace ui {
    namespace {
        // The folder of the last theme file picked for import in this Rack session, whether it imported or not, where
        // the next import's dialog opens. Never saved.
        std::string lastImportFolder;
        // Whether anything asked for the user's themes folder to be read again since it was last read
        bool readAsked = false;

        // Whether `a` and `b` are one file, by their paths with every link and "." and ".." resolved, the same file
        // reached through another path included
        bool sameFile(const std::string& a, const std::string& b) {
            try {
                if (!rack::system::exists(a) || !rack::system::exists(b)) return false;
                return rack::system::getCanonical(a) == rack::system::getCanonical(b);
            } catch (const rack::Exception&) {
                return false;
            }
        }
    }

    std::string userThemesFolder() { return rack::asset::user(::pluginInstance->slug + "/themes"); }

    std::vector<std::string> readUserThemes() {
        readAsked = false;
        const std::string folder = userThemesFolder();
        std::vector<std::string> files;
        try {
            if (rack::system::isDirectory(folder))
                for (const std::string& entry : rack::system::getEntries(folder))
                    if (rack::system::isFile(entry)) files.push_back(entry);
        } catch (const rack::Exception&) {
            files.clear();
        }
        return loadUserThemes(files, readText);
    }

    void askToReadUserThemes() { readAsked = true; }

    void readUserThemesIfAsked() {
        if (readAsked) readUserThemes();
    }

    ThemeImport importThemeFile(const std::string& path, const std::function<bool(const std::string& question)>& confirm) {
        ThemeImport result;
        const std::string file = rack::system::getFilename(path);
        const std::string id = themeIdOf(path);
        const std::string folder = userThemesFolder();
        const std::string target = rack::system::join(folder, id + ".json");
        std::string text, reason;
        ThemeFile theme;
        const std::string reserved = reservedThemeReason(id);
        if (!reserved.empty()) reason = reserved + ". Rename the file and import it again";
        else if (!readText(path, text)) reason = kUnreadableThemeReason;
        else themeFromText(text, id, theme, reason);
        if (!reason.empty()) {
            result.failure = "Couldn't import " + file + ": " + reason + ".";
            return result;
        }
        if (!sameFile(path, target)) {
            if (rack::system::exists(target) &&
                !confirm("A theme file named " + id + ".json is already in your themes folder. Replace it with the one you're importing?"))
                return result;
            rack::system::createDirectories(folder);
            if (!writeText(target, text)) {
                result.failure = "Couldn't import " + file + ": it can't be copied into your themes folder, " + folder + ".";
                return result;
            }
        }
        readUserThemes();
        result.id = id;
        return result;
    }

    void importThemeFromDialog(std::string* themeId, const menu::RecordStep& record) {
        SystemDialogs& dialogs = systemDialogs();
        const std::string path = dialogs.openFile(lastImportFolder, "Theme file (.json):json");
        if (path.empty()) return;      // cancelled
        lastImportFolder = rack::system::getDirectory(path);
        const ThemeImport imported = importThemeFile(path, dialogs.confirm);
        if (!imported.failure.empty()) dialogs.warn(imported.failure);
        if (imported.id.empty()) return;
        record([themeId, &imported]{ *themeId = imported.id; });
    }
}} // namespace hi::ui
