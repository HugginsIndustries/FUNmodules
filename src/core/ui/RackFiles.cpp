#include "RackFiles.hpp"
#include <rack.hpp>
#include <cstdint>
#include <vector>

namespace hi { namespace ui {
    bool readText(const std::string& path, std::string& text) {
        try {
            const std::vector<uint8_t> bytes = rack::system::readFile(path);
            text.assign(bytes.begin(), bytes.end());
            return true;
        } catch (const rack::Exception&) {
            return false;
        }
    }

    bool writeText(const std::string& path, const std::string& text) {
        try {
            rack::system::writeFile(path, std::vector<uint8_t>(text.begin(), text.end()));
            return true;
        } catch (const rack::Exception&) {
            return false;
        }
    }
}} // namespace hi::ui
