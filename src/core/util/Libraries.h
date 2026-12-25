// smart_levers - the third-party libraries in the plugin (the About popup)
//
// The ones sl_core is built with, with the versions from their own headers. The plugin adds
// those it builds itself (Dear ImGui, ImgWindow, the X-Plane SDK) in the About popup.

#pragma once

#include <string>
#include <vector>

namespace sl::util {

struct Library {
    std::string name;
    std::string version;       // empty when the library has none
    std::string license;
    std::string use;           // what we use it for
};

// fmt, loguru, nlohmann/json, Font Awesome.
std::vector<Library> CoreLibraries_cai();

} // namespace sl::util
