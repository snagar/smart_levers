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
namespace sl::shifter { class ButtonProfileSet; class ButtonRunner; }
namespace sl::aircraft { class Cockpit; }

namespace sl {

// The pages: Smart Levers' five steps (in this order: the step strip counts on it), Home, then the Button
// Shifter's three steps (in this order too).
enum class Page { Profiles, Levers, Mappings, Live, Events, Home, ButtonProfiles, ButtonSets, ButtonTest };

struct PageContext {
    profile::ProfileSet&    profiles;
    settings::Settings&     settings;
    engine::Axes&           axes;
    engine::ThrottleWriter& throttles;
    shifter::ButtonProfileSet& buttons;      // Button Shifter: the button profiles
    shifter::ButtonRunner&  buttonRunner;    // Button Shifter: the slots, the set in use
    aircraft::Cockpit&      cockpit;         // the loaded aircraft's cockpit commands and datarefs (lookup lists)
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
