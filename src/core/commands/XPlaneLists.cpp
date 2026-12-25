// smart_levers - X-Plane's Commands.txt and DataRefs.txt, read once

#include "core/commands/XPlaneLists.h"

#include "core/Globals.h"
#include "core/log/Log.h"

namespace sl::events {

namespace {

struct Loaded {
    CommandList list;
    bool        tried = false;
    bool        ok = false;
};

// Reads `name` from Resources/plugins once.
const CommandList& Read_cai(Loaded& loaded, const char* name, CommandList::Datarefs datarefs, bool& ok)
{
    if (!loaded.tried) {
        loaded.tried = true;
        const auto file = Globals::get_cai().xplaneFolder / "Resources" / "plugins" / name;
        loaded.ok = loaded.list.Load_cai(file, datarefs);
        if (loaded.ok)
            LOG_INFO("{}: {} read from {}", name, loaded.list.All_cai().size(), file.string());
        else
            LOG_WARN("{}: {} cannot be read - the tree is empty; type the full name", name, file.string());
    }
    ok = loaded.ok;
    return loaded.list;
}

} // namespace

// The commands.
const CommandList& XPlaneCommands_cai(bool& loaded)
{
    static Loaded commands;
    return Read_cai(commands, "Commands.txt", CommandList::Datarefs::No, loaded);
}

// The datarefs.
const CommandList& XPlaneDatarefs_cai(bool& loaded)
{
    static Loaded datarefs;
    return Read_cai(datarefs, "DataRefs.txt", CommandList::Datarefs::Yes, loaded);
}

} // namespace sl::events
