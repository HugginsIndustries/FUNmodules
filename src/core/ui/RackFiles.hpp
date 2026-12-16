#pragma once
/*
 * RackFiles.hpp — a file's text read and written through Rack (rack::system::readFile and writeFile), which take a path
 * as UTF-8 on every system, as Rack gives its own folders and the user's, so a plugin or user folder whose path has a
 * character outside Windows's code page, such as an accented letter in the user's name, reads and writes too.
 * - Rack's two functions open the file with the C library's open, which Rack's common.hpp redirects on Windows, in
 *   code built with Rack's headers, to a wrapper that converts the path from UTF-8 to UTF-16 and opens it with
 *   Windows's wide open
 *   (https://github.com/VCVRack/Rack/blob/v2.6.6/src/system.cpp,
 *   https://github.com/VCVRack/Rack/blob/v2.6.6/include/common.hpp and
 *   https://github.com/VCVRack/Rack/blob/v2.6.6/src/common.cpp).
 * - Jansson's file functions are built without them and call the C library's own open, which takes a path in
 *   Windows's code page
 *   (https://github.com/akheron/jansson/blob/v2.12/src/load.c and
 *   https://github.com/akheron/jansson/blob/v2.12/src/dump.c, 2.12 being the Rack SDK's), as the C++ library's file
 *   streams do.
 * - So the plugin opens files only through these, which module_check's checkFilesOpenThroughRack keeps to. The JSON in
 *   a file is parsed from its text, with jansson's json_loads, and written as text, with json_dumps.
 */
#include <string>

namespace hi { namespace ui {
    // Reads the whole file at `path` into `text`, and whether it could, leaving `text` as it was when it couldn't.
    bool readText(const std::string& path, std::string& text);
    // Writes `text` to the file at `path`, in place of any file there, and whether it could.
    bool writeText(const std::string& path, const std::string& text);
}} // namespace hi::ui
