// smart_levers - X-Plane's Commands.txt and DataRefs.txt, read once

#include "core/commands/XPlaneLists.h"

#include "core/Globals.h"
#include "core/log/Log.h"

#include <vector>

#include "fmt/format.h"
#include "XPLMDataAccess.h"
#include "XPLMPlugin.h"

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

// The datarefs that exist now.
const CommandList& XPlaneLiveDatarefs_cai(std::size_t& revision)
{
    static CommandList live;
    static int read = 0;
    static std::size_t changes = 0;
    const int count = XPLMCountDataRefs();
    if (count > read) {
        std::vector<XPLMDataRef> refs(static_cast<std::size_t>(count - read));
        XPLMGetDataRefsByIndex(read, count - read, refs.data());
        for (XPLMDataRef ref : refs) {
            XPLMDataRefInfo_t info{};
            info.structSize = sizeof(info);
            XPLMGetDataRefInfo(ref, &info);
            if (!info.name || !*info.name)
                continue;
            const XPLMDataTypeID t = info.type;
            const char* type = (t & xplmType_Double) ? "double" : (t & xplmType_Float) ? "float" : (t & xplmType_Int) ? "int"
                             : (t & xplmType_FloatArray) ? "float[]" : (t & xplmType_IntArray) ? "int[]" : (t & xplmType_Data) ? "data" : "";
            std::string made;
            if (info.owner != XPLM_NO_PLUGIN_ID) {
                char name[256] = {};
                XPLMGetPluginInfo(info.owner, name, nullptr, nullptr, nullptr);
                if (*name)
                    made = fmt::format("made by {}", name);
            }
            live.Add_cai(CommandInfo{info.name, std::move(made), type, info.writable != 0});
        }
        LOG_DEBUG("live datarefs: {} (was {})", count, read);
        read = count;
        ++changes;
    }
    revision = changes;
    return live;
}

} // namespace sl::events
