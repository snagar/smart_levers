// smart_levers - runtime values shared by the whole plugin
//
// One object, filled once in XPluginStart, read everywhere through
// sl::Globals::get_cai(). Only plain values here: no X-Plane calls, so any
// file (and the test tool) can include it.

#pragma once

#include <filesystem>
#include <string>

namespace sl {

class Globals {
public:
    // The one instance of the shared values.
    static Globals& get_cai();

    std::filesystem::path pluginFolder;     // .../Resources/plugins/smart_levers/
    std::filesystem::path xplaneFolder;     // X-Plane's root folder
    std::string           xplaneVersion;    // e.g. "12.40"
    bool                  inVr = false;     // X-Plane is in VR now

    // <plugin folder>/profiles/
    std::filesystem::path profilesFolder_cai() const;
    // The folder of the Button Shifter profiles (profiles/buttons/).
    std::filesystem::path buttonProfilesFolder_cai() const;
    // 0.2: lever profiles moved from profiles/ to profiles/levers/. Moves any left in profiles/ (once); returns how many.
    int MoveOldProfiles_cai() const;

private:
    Globals() = default;
};

} // namespace sl
