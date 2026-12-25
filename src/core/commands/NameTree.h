// smart_levers - the command / dataref tree, drawn (shared by Events and the Button Shifter)
//
// Draws a CommandList as folders (sim > engines > ...) inside the caller's child window: with a filter, the folders
// open and the parts of a name that match are bold. A click on an entry picks it. Datarefs show their type, and a
// read-only one is dimmed. No popup (VR safe).

#pragma once

#include <string>

#include "core/commands/CommandList.h"

namespace sl::ui {

// Draws `list` filtered by `filter`; `current` is highlighted. True when an entry was clicked (its name in `picked`).
bool ui_name_tree_cai(const events::CommandList& list, const std::string& filter, const std::string& current, std::string& picked);

} // namespace sl::ui
