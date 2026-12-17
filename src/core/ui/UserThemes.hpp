#pragma once
/*
 * UserThemes.hpp — the user's theme files, in their themes folder in Rack's user folder,
 * <user folder>/FUNmodules/themes/, beside the layout export's FUNmodules/overlays/ (Themes users build in
 * docs/design.md): reading them, which the plugin's start does after its own themes, before Rack loads its settings,
 * a module's panel asks for again as it's made, for a patch opened or a module added, and the module menu's Panel
 * section does again as the menu opens (hi::ui::appendPanelSection), so a file put there or taken out shows on the
 * panels without a menu opening, and in "Theme ▸" as the menu opens; and "Import theme file…",
 * which copies a theme file into the folder and picks it for a module. Rack's system functions list and make
 * the folder and RackFiles reads and writes its files, while ThemeLibrary, which can't list a folder without Rack,
 * checks, holds and orders the themes read. UI thread only.
 */
#include "MenuHelpers.hpp"
#include <functional>
#include <string>
#include <vector>

namespace hi { namespace ui {
    // The user's themes folder, <Rack user folder>/FUNmodules/themes.
    std::string userThemesFolder();
    // Reads the user's themes from their folder, in place of those read before (hi::ui::loadUserThemes), and returns
    // why each file left out was, naming it. A folder that isn't there holds none.
    std::vector<std::string> readUserThemes();
    // Asks for the user's themes folder to be read again before the next panel steps: a module's panel asks as it's made
    // (hi::ui::layout::ThemedPanel), for a module added or each module of a patch opened, so its theme's file, put in
    // the folder or taken out since the last read, shows from its first frame.
    void askToReadUserThemes();
    // Reads the user's themes folder again if anything asked since it was last read (askToReadUserThemes), which each
    // panel's step calls before it compares the theme it draws, so however many modules a patch adds, the folder is read
    // once, at the first panel's step of the next frame, and never while nothing asks.
    void readUserThemesIfAsked();

    // What importing a theme file did: the theme it imported, or why it failed, or neither when the user kept the file
    // already there.
    struct ThemeImport {
        std::string id;         // the id of the theme imported, or ""
        std::string failure;    // why the import failed, naming the file and what to do, or ""
    };
    // Imports the theme file at `path` into the user's themes folder, making the folder if it's missing: refuses a file
    // whose id is reserved (hi::ui::reservedThemeReason), can't be read, or isn't a theme (hi::ui::themeFromText);
    // asks `confirm` before replacing a file of its name there, a file already there not being replaced by itself;
    // copies its bytes as they are, as <id>.json; and reads the folder again, so the theme is listed and drawn.
    ThemeImport importThemeFile(const std::string& path, const std::function<bool(const std::string& question)>& confirm);

    // "Import theme file…"'s action for the module whose theme the pick `themeId` names: the system's file dialog
    // (hi::ui::systemDialogs), opening in the folder of the last file picked for import since Rack started (Imports
    // start in the last folder in docs/design.md), filtered to theme files, then the import (importThemeFile), asking
    // its question in the system's dialog, and the theme picked through `record`, as the menu's undo step, or why it
    // failed in a warning dialog. The dialog's wait and the copy are no
    // part of the step, which a cancelled dialog, a refusal or a replace declined leave unrecorded.
    void importThemeFromDialog(std::string* themeId, const menu::RecordStep& record);
}} // namespace hi::ui
