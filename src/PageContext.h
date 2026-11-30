// smart_levers - what every screen of the main window shares
//
// Owned by PluginWindow; each page keeps a reference. The objects it points to are owned by
// smart_levers.cpp and outlive the window.

#pragma once

#include <functional>
#include <string>

namespace sl::profile { class ProfileSet; }
namespace sl::settings { struct Settings; }
namespace sl::engine { class Axes; class ThrottleWriter; }

namespace sl {

// The steps of the work, one page each (Events comes in a later build).
enum class Page { Profiles, Levers, Mappings, Live };

struct PageContext {
    profile::ProfileSet&    profiles;
    settings::Settings&     settings;
    engine::Axes&           axes;
    engine::ThrottleWriter& throttles;
    std::function<void(Page)> show;          // goes to a page
    std::function<void(bool)> setPaused;     // pauses (true) or resumes the levers
    std::function<void(int)>  setSizeStep;   // 0 default, 1 larger: text and window size
    std::string             selectedLever;   // the lever id the Mappings page edits
    std::string             message;         // one line for the status bar (an error, "Saved")
    bool                    messageIsError = false;
    bool                    updating = false;  // the active profile is being updated: the other steps are open

    // Shows `text` in the status bar.
    void Say_cai(std::string text, bool error = false)
    {
        message = std::move(text);
        messageIsError = error;
    }
};

} // namespace sl
