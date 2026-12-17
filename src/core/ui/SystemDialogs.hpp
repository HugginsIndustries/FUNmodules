#pragma once
/*
 * SystemDialogs.hpp — the system's file and message dialogs the plugin asks the user through, from the Rack SDK's
 * osdialog, as Rack's own Open and Save as dialogs and its load errors are: the Scala import's and the theme file
 * import's file dialogs, the preset's "Save as…", the theme import's question before it replaces a file, and the
 * warnings that say why an import, a recall or a save failed. They're one set the module harness swaps for its own,
 * since a dialog opens a window. UI thread only.
 */
#include <functional>
#include <string>

namespace hi { namespace ui {
    struct SystemDialogs {
        // The file the user picks to open, the dialog opening in folder `start`, or the system's choice for "", and
        // listing the files `filter` names, in osdialog's form, such as "Scala scale (.scl):scl", or "" when the user
        // cancels
        std::function<std::string(const std::string& start, const std::string& filter)> openFile;
        // The path the user picks to save to, the dialog opening in folder `folder` at the name `name`, and listing the
        // files `filter` names, or "" when the user cancels. The system's dialog asks before replacing a file.
        std::function<std::string(const std::string& folder, const std::string& name, const std::string& filter)> saveFile;
        // Whether the user answers `question` OK
        std::function<bool(const std::string& question)> confirm;
        // Shows `message`, such as why an import failed, in a warning dialog
        std::function<void(const std::string& message)> warn;
    };
    // The dialogs, the system's until swapped.
    SystemDialogs& systemDialogs();
}} // namespace hi::ui
