#pragma once
// A file's text read through the standard library: the reader the core tests give ThemeLibrary's loadShippedThemes, in
// place of the plugin's, which reads through Rack (src/core/ui/RackFiles.hpp).
#include <fstream>
#include <iterator>
#include <string>

namespace pqtests {
// Reads the whole file at `path` into `text`, and whether it could.
inline bool readTestFile(const std::string& path, std::string& text) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}
} // namespace pqtests
