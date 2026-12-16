#pragma once
/*
 * DevVersion.hpp — whether a plugin version is a dev build's, one with a "-dev" suffix such as "2.1.0-dev.12", which
 * every module's menu shows its developer's tools in, such as PolyQuanta's layout export and Blank's Test components
 * (Dev-build tools in docs/design.md). Rack-free, so the core tests check it.
 */
#include <string>

namespace hi { namespace util {
    inline bool isDevVersion(const std::string& version) { return version.find("-dev") != std::string::npos; }
}} // namespace hi::util
