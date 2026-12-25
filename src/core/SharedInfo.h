// smart_levers - fixed information about the plugin, shared by all its files
//
// The one place to change the version, the names, the About texts, the log
// limits, the window sizes and the names of the files the plugin writes.
// Runtime values (folders found at start-up, ...) live in Globals.h.
//
// All texts are string literals, so .data() is a valid C string for the X-Plane API.

#pragma once

#include <cstdint>
#include <string_view>

namespace sl::info {

// --- The plugin --------------------------------------------------------------------
inline constexpr std::string_view kVersion      = "0.2";     // change before a release
inline constexpr std::string_view kBuild        = "5";       // iteration, the zip is smart_levers_<version>.<build>.zip
inline constexpr std::string_view kPluginId     = "smart_levers";   // must match project() in CMakeLists.txt
inline constexpr std::string_view kPluginName   = "Smart Levers";
inline constexpr std::string_view kPluginDesc   = "Maps physical levers to one or more X-Plane engine levers";
inline constexpr std::string_view kMenuToggle   = "Toggle Window";
inline constexpr std::string_view kCmdToggle    = "smart_levers/toggle_main_window";
inline constexpr std::string_view kCmdToggleDesc = "Smart Levers: show/hide the window";
inline constexpr std::string_view kCmdBringWindow     = "smart_levers/vr/bring_window_to_me";
inline constexpr std::string_view kCmdBringWindowDesc = "Smart Levers: bring the window in front of me (VR; opens it when closed)";
inline constexpr std::string_view kMenuPause    = "Pause / resume the levers";
inline constexpr std::string_view kCmdPause     = "smart_levers/pause_toggle";
inline constexpr std::string_view kCmdPauseDesc = "Smart Levers: pause (give the levers back to X-Plane) or resume";
inline constexpr std::string_view kMenuTextSize = "Text size: default / larger";
inline constexpr std::string_view kCmdTextSize  = "smart_levers/toggle_text_size";
inline constexpr std::string_view kCmdTextSizeDesc = "Smart Levers: switch the window between default and larger text";

// --- About box -----------------------------------------------------------------------
inline constexpr std::string_view kDesignedBy   = "Snagar.Dev";
inline constexpr std::string_view kCodedBy      = "Claude.Ai";
inline constexpr std::string_view kLicense      = "MIT"; //"Free";
inline constexpr std::string_view kDonatePayPal = "https://www.paypal.com/donate/?hosted_button_id=7PLEBGEGTQUXY";
inline constexpr std::string_view kDonateKofi   = "https://ko-fi.com/snagardev";
inline constexpr std::string_view kIconCredit   = "Icons: Font Awesome Free 5 (fa-solid-900) by Fonticons, Inc. - "
                                                  "icons CC BY 4.0, font SIL OFL 1.1 (fontawesome.com).";

// --- Log file ------------------------------------------------------------------------
inline constexpr bool           kLogToXPlaneDefault = true;                 // mirror to X-Plane's Log.txt (warnings and errors only)
inline constexpr std::uintmax_t kLogMaxFileSize     = 5u * 1024u * 1024u;   // a new file is started past this size
inline constexpr int            kLogKeptCopies      = 2;                    // <plugin>.log.1 .. .2

// --- Window --------------------------------------------------------------------------
// The defaults only: [window] width / height in smart_levers.ini override them (for testing
// sizes), and the size the user resizes to is saved there. 2D and VR use the same size.
inline constexpr int kWindowWidth     = 646;    // 2/3 of Shared Cockpit's 880 x 560, + 10 %
inline constexpr int kWindowHeight    = 480;    // 0.1.32: +30 for the shift layers
inline constexpr int kWindowMinWidth  = 480;    // the user may resize between these
inline constexpr int kWindowMinHeight = 320;
inline constexpr int kWindowMaxWidth  = 1600;
inline constexpr int kWindowMaxHeight = 1100;

// Sizes: "default" (the sizes above, text 13 px) and "larger" (window +12 %, every text +2 px).
// Ready for a third ("largest": +24 %, +2 px): raise kSizeSteps to 3 to offer it.
inline constexpr int         kSizeSteps      = 2;     // offered to the user
inline constexpr int         kMaxSizeSteps   = 3;     // the settings and fonts handle this many
inline constexpr float       kSizeStepGrowth = 1.12f; // window size per step
inline constexpr const char* kSizeStepNames[kMaxSizeSteps] = {"default", "larger", "largest"};

// The default window width / height of size `step` (0 = default).
constexpr int WindowWidthFor_cai(int step)
{
    float w = static_cast<float>(kWindowWidth);
    for (int i = 0; i < step; ++i)
        w *= kSizeStepGrowth;
    return static_cast<int>(w + 0.5f);
}
constexpr int WindowHeightFor_cai(int step)
{
    float h = static_cast<float>(kWindowHeight);
    for (int i = 0; i < step; ++i)
        h *= kSizeStepGrowth;
    return static_cast<int>(h + 0.5f);
}

// --- Files the plugin writes -----------------------------------------------------------
inline constexpr std::string_view kSettingsFile    = "smart_levers.ini";   // in the plugin folder
inline constexpr std::string_view kProfilesFolder  = "profiles";           // <plugin folder>/profiles/, created when missing
inline constexpr std::string_view kLeverProfiles   = "levers";             // profiles/levers/: Smart Levers profiles
inline constexpr std::string_view kButtonProfiles  = "buttons";            // profiles/buttons/: Button Shifter profiles
inline constexpr std::string_view kManipTypesFile = "sl_manip_types.ini";   // cockpit switch types (from Shared Cockpit's)
inline constexpr int              kManipTypesVersion = 1;
inline constexpr std::string_view kCacheFolder    = "cache";               // <plugin>/cache: the cockpit scans
inline constexpr std::string_view kProfileSuffix   = ".json";
inline constexpr int              kProfileFormat   = 1;                    // "format" in a profile

// --- Levers --------------------------------------------------------------------------
inline constexpr int   kMaxEngines       = 16;      // X-Plane's per-engine arrays
inline constexpr float kDefaultDeadZone  = 0.0f;    // at each end of the travel
inline constexpr float kLearnMinMove     = 0.15f;   // Add a lever: the axis must move this much to be picked
inline constexpr int   kMaxLeverName     = 20;      // characters in a lever's name

} // namespace sl::info
