// smart_levers - X-Plane's Commands.txt and DataRefs.txt, read once (on first use) for every page
//
// Both files are in <X-Plane>/Resources/plugins/. When one cannot be read its list stays empty (logged once):
// the pages then let the user type the full name. The live list comes from X-Plane itself (XPLM400).

#pragma once

#include "core/commands/CommandList.h"

namespace sl::events {

// The commands / the datarefs; `loaded` false when the file could not be read.
const CommandList& XPlaneCommands_cai(bool& loaded);
const CommandList& XPlaneDatarefs_cai(bool& loaded);
// The datarefs that exist now (X-Plane's and every plugin's, the aircraft's too), read again when more were made;
// `revision` grows with every change. A dataref not in DataRefs.txt says which plugin made it.
const CommandList& XPlaneLiveDatarefs_cai(std::size_t& revision);

} // namespace sl::events
