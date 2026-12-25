// smart_levers - step 5, Events: X-Plane commands fired at a zone of a lever's travel
//
// Left: the profile's levers, each with its events under it (open: number, centre, direction, command, known
// or not) and + New event, made on the picked lever at its position now, as a point. Right: the lever's travel as
// a bar - every event's zone, a numbered badge above it, its centre below, the ends (back 0 %, 100 % forward) and
// the live position - and, for the picked event, its title with a switch and Delete, the zone centre +- width
// ("Set to lever"), Direction, Mode (Repeat: every N s), the command with Test, and Browse: the command tree from
// X-Plane's Commands.txt with a filter (inside the panel: no popup, VR safe). Save / Revert at the bottom.

#pragma once

#include <string>
#include <vector>

#include "app/PageContext.h"
#include "core/commands/CommandList.h"
#include "levers/model/Profile.h"

namespace sl::pages {

class EventsPage {
public:
    explicit EventsPage(PageContext& context);

    // Draws the page.
    void ui_draw_cai();

private:
    // The levers, each with its events under it; + New event.
    void ui_levers_cai(profile::Profile& p);
    // The lever's travel: zones, numbered badges, centres, the live position.
    void ui_zone_bar_cai(const profile::Profile& p, const profile::Lever& lever, const std::vector<int>& events);
    // The picked event's title: "Event 2 on Throttles", its switch, Delete. False when it was deleted.
    bool ui_title_cai(profile::Profile& p, const profile::Lever& lever, const std::vector<int>& events);
    // The picked event's zone, direction, mode.
    void ui_editor_cai(profile::Profile& p, profile::Event& event, const profile::Lever& lever);
    // The command line: the name (the filter while browsing), known or not, Browse, Test.
    void ui_command_line_cai(profile::Profile& p, profile::Event& event);
    // The command tree (Browse).
    void ui_browser_cai(profile::Profile& p, profile::Event& event);
    // One folder or command of the tree.
    void ui_tree_node_cai(const events::CommandNode& node, profile::Event& event, bool open, const std::vector<std::string>& words);
    // Revert / Save.
    void ui_save_bar_cai(profile::Profile& p);
    // The events of `leverId` (indices in p.events).
    static std::vector<int> EventsOf_cai(const profile::Profile& p, const std::string& leverId);
    // Sets `event`'s command and says so.
    void UseCommand_cai(profile::Event& event, const std::string& name);

    PageContext&        mCtx;
    std::string         mLever;               // the lever picked on the left (its id)
    int                 mPicked = -1;         // the event picked (index in profile.events)
    bool                mBrowsing = false;    // the command tree is shown
    char                mCommand[256] = {};   // the command field (the filter while browsing)
    int                 mCommandFor = -2;     // the event mCommand belongs to
    bool                mConfirmDelete = false;
    double              mConfirmUntil = 0.0;
    events::CommandList mCommands;            // X-Plane's Commands.txt
    bool                mCommandsTried = false;
    bool                mCommandsLoaded = false;
};

} // namespace sl::pages
