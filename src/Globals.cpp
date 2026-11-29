// smart_levers - runtime values shared by the whole plugin

#include "Globals.h"

#include "SharedInfo.h"

namespace sl {

// The one instance of the shared values (created on first use).
Globals& Globals::get_cai()
{
    static Globals globals;
    return globals;
}

// The folder that holds the profiles.
std::filesystem::path Globals::profilesFolder_cai() const
{
    return pluginFolder / std::string(info::kProfilesFolder);
}

} // namespace sl
