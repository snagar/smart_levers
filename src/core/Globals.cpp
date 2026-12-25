// smart_levers - runtime values shared by the whole plugin

#include "core/Globals.h"

#include "core/SharedInfo.h"

namespace sl {

// The one instance of the shared values (created on first use).
Globals& Globals::get_cai()
{
    static Globals globals;
    return globals;
}

// The folder that holds the lever profiles (profiles/levers/).
std::filesystem::path Globals::profilesFolder_cai() const
{
    return pluginFolder / std::string(info::kProfilesFolder) / std::string(info::kLeverProfiles);
}

// The folder of the Button Shifter profiles (profiles/buttons/).
std::filesystem::path Globals::buttonProfilesFolder_cai() const
{
    return pluginFolder / std::string(info::kProfilesFolder) / std::string(info::kButtonProfiles);
}

// Moves the lever profiles left in profiles/ (before 0.2) into profiles/levers/. One already there is not overwritten.
int Globals::MoveOldProfiles_cai() const
{
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path old = pluginFolder / std::string(info::kProfilesFolder);
    if (!fs::is_directory(old, ec))
        return 0;
    const fs::path target = profilesFolder_cai();
    fs::create_directories(target, ec);
    int moved = 0;
    for (const fs::directory_entry& entry : fs::directory_iterator(old, ec)) {
        if (!entry.is_regular_file(ec) || entry.path().extension() != std::string(info::kProfileSuffix))
            continue;
        const fs::path to = target / entry.path().filename();
        if (fs::exists(to, ec))
            continue;
        fs::rename(entry.path(), to, ec);
        if (!ec)
            ++moved;
    }
    return moved;
}

} // namespace sl
