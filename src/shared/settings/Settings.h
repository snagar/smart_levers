// smart_levers - the plugin's own settings (smart_levers.ini in the plugin folder)
//
// Plain C++ only (no X-Plane): the test tool can use it too. The profiles are not
// here: they are JSON files in <plugin folder>/profiles/ (shared/profile/ProfileStore).
//
//   [window]
//   width=587                    ; 2D and VR, the size the window opens with (the last size used)
//   height=373
//   [profiles]
//   active=concorde_2_levers.json ; the profile in use, by its file name in profiles/
//   [run]
//   paused=0                     ; 1 = start with the levers given back to X-Plane
//   [debug]
//   log_level=default            ; default | info | debug

#pragma once

#include <filesystem>
#include <string>

namespace sl::settings {

struct WindowSettings {
    int width  = 0;               // 0 = info::kWindowWidth
    int height = 0;               // 0 = info::kWindowHeight
};

struct Settings {
    WindowSettings window;
    std::string    activeProfile;   // file name in profiles/, empty = none
    bool           paused = false;
    int            logLevel = -1;   // -1 = the build's default, 0 = info, 1 = debug

    // Reads `file` (missing = defaults) and remembers it for Save_cai. False with `error` when unreadable.
    bool Load_cai(const std::filesystem::path& file, std::string& error);
    // Writes the file Load_cai read (with the warning header). False with `error` when it fails.
    bool Save_cai(std::string& error) const;
    // The text Save_cai writes.
    std::string ToText_cai() const;
    // Reads settings from ini text (unknown keys are ignored).
    void FromText_cai(const std::string& text);

private:
    std::filesystem::path mFile;
};

} // namespace sl::settings
