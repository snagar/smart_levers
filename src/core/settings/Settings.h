// smart_levers - the plugin's own settings (smart_levers.ini in the plugin folder)
//
// Plain C++ only (no X-Plane): the test tool can use it too. The profiles are not
// here: they are JSON files in <plugin folder>/profiles/ (shared/profile/ProfileStore).
//
//   [window]
//   size=default                 ; default | larger (| largest): text +2 px and window +12 % per step
//   width=646                    ; 2D and VR: the last size used at "default" (0 or missing = the default)
//   height=450
//   width_larger=724             ; the same at "larger" (and width_largest / height_largest)
//   height_larger=504
//   [profiles]
//   active=concorde_2_levers.json ; the profile in use, by its file name in profiles/
//   [buttons]                    ; Button Shifter (file names in profiles/buttons/)
//   active=, default=            ; the profile in use; the one for aircraft with no line of their own
//   aircraft.<acf file>=         ; the profile for that aircraft (one profile can serve many aircraft)
//   [overlay]
//   left=, top=                  ; where the pickup helper was dragged to (2D, global boxels)
//   [run]
//   paused=0                     ; 1 = start with the levers given back to X-Plane
//   [debug]
//   log_level=default            ; default | info | debug

#pragma once

#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "core/SharedInfo.h"

namespace sl::settings {

struct WindowSettings {
    int                                     sizeStep = 0;   // 0 default, 1 larger, 2 largest
    std::array<int, info::kMaxSizeSteps>    width{};        // per size; 0 = info::WindowWidthFor_cai(step)
    std::array<int, info::kMaxSizeSteps>    height{};

    // The window width / height to open with at the current size.
    int Width_cai() const;
    int Height_cai() const;
    // Remembers `w` x `h` for the current size; true when it changed.
    bool Remember_cai(int w, int h);
};

struct Settings {
    WindowSettings window;
    std::string    activeProfile;   // file name in profiles/, empty = none
    bool           paused = false;
    int            logLevel = -1;   // -1 = the build's default, 0 = info, 1 = debug
    std::string    buttonsActive;          // [buttons] active: the button profile in use (its file name)
    std::string    buttonsDefault;         // [buttons] default: for aircraft with no line of their own
    std::map<std::string, std::string> buttonsByAircraft;   // [buttons] aircraft.<acf file, lower case>=<profile file>
    // [lookup]: the names picked last (newest first, at most 10) and the favourites, per kind ("name" or "name[1]").
    std::vector<std::string> recentCommands, recentDatarefs, favouriteCommands, favouriteDatarefs;
    bool           overlaySaved = false;   // [overlay] left / top: where the pickup helper was dragged (2D)
    int            overlayLeft = 0;
    int            overlayTop = 0;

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
