// smart_levers - X-Plane's Commands.txt and DataRefs.txt, read once (on first use) for every page
//
// Both files are in <X-Plane>/Resources/plugins/. When one cannot be read its list stays empty (logged once):
// the pages then let the user type the full name.

#pragma once

#include "core/commands/CommandList.h"

namespace sl::events {

// The commands / the datarefs; `loaded` false when the file could not be read.
const CommandList& XPlaneCommands_cai(bool& loaded);
const CommandList& XPlaneDatarefs_cai(bool& loaded);

} // namespace sl::events
