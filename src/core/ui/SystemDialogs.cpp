#include "SystemDialogs.hpp"
#include <cstdlib>       // For std::free, which releases osdialog's path
#include <osdialog.h>    // The Rack SDK's system file and message dialogs

namespace hi { namespace ui {
    namespace {
        // osdialog's file dialog for `action`, opening in `folder` at `name`, the system's choice for either when "",
        // and listing the files `filter` names: the path picked, or "" for a cancel
        std::string fileDialog(osdialog_file_action action, const std::string& folder, const std::string& name, const std::string& filter) {
            osdialog_filters* filters = osdialog_filters_parse(filter.c_str());
            char* chosen = osdialog_file(action, folder.empty() ? nullptr : folder.c_str(), name.empty() ? nullptr : name.c_str(), filters);
            osdialog_filters_free(filters);
            if (!chosen) return std::string();
            const std::string path = chosen;
            std::free(chosen);
            return path;
        }

        // The system's dialogs
        SystemDialogs osDialogs() {
            SystemDialogs dialogs;
            dialogs.openFile = [](const std::string& start, const std::string& filter) {
                return fileDialog(OSDIALOG_OPEN, start, std::string(), filter);
            };
            dialogs.saveFile = [](const std::string& folder, const std::string& name, const std::string& filter) {
                return fileDialog(OSDIALOG_SAVE, folder, name, filter);
            };
            dialogs.confirm = [](const std::string& question) {
                return osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK_CANCEL, question.c_str()) == 1;
            };
            dialogs.warn = [](const std::string& message) {
                osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, message.c_str());
            };
            return dialogs;
        }
    }

    SystemDialogs& systemDialogs() {
        static SystemDialogs dialogs = osDialogs();
        return dialogs;
    }
}} // namespace hi::ui
