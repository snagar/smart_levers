// smart_levers - the profiles in memory: the list, the one in use, what is not saved yet

#include "shared/profile/ProfileSet.h"

#include <algorithm>

#include "shared/log/Log.h"
#include "shared/profile/ProfileStore.h"
#include "shared/settings/Settings.h"
#include "shared/util/Utils.h"

namespace sl::profile {

ProfileSet::ProfileSet(settings::Settings& settings, std::filesystem::path folder)
    : mSettings(settings), mFolder(std::move(folder))
{
}

// Reads every profile.
void ProfileSet::Load_cai()
{
    mProblems.clear();
    mProfiles = ProfileStore::LoadAll_cai(mFolder, mProblems);
    mActive = mSettings.activeProfile.empty() ? -1 : IndexOfFile_cai(mSettings.activeProfile);
    if (mActive < 0 && !mSettings.activeProfile.empty())
        LOG_WARN("the active profile {} is not in the profiles folder any more", mSettings.activeProfile);
    mChanged = false;
    mConfirmed = Active_cai() && Active_cai()->WasUsedIn_cai(mAircraft.acf);
}

// The profile in use.
Profile* ProfileSet::Active_cai()
{
    return mActive >= 0 && mActive < static_cast<int>(mProfiles.size()) ? &mProfiles[static_cast<std::size_t>(mActive)] : nullptr;
}

// The profile in use (const).
const Profile* ProfileSet::Active_cai() const
{
    return mActive >= 0 && mActive < static_cast<int>(mProfiles.size()) ? &mProfiles[static_cast<std::size_t>(mActive)] : nullptr;
}

// Uses profile `index` on this aircraft.
bool ProfileSet::Use_cai(int index, const std::string& today, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size())) {
        error = "no such profile";
        return false;
    }
    if (mChanged && index != mActive) {
        error = "save or revert the changes to the profile in use first";
        return false;
    }
    mActive = index;
    Profile& p = mProfiles[static_cast<std::size_t>(index)];
    if (!mAircraft.acf.empty())
        p.NoteUsedIn_cai(mAircraft.name, mAircraft.acf, today);
    if (!ProfileStore::Save_cai(p, mFolder, error))
        return false;
    mChanged = false;
    mConfirmed = true;
    SaveSettings_cai();
    LOG_INFO("profile \"{}\" in use on {}", p.name, mAircraft.name.empty() ? std::string("(no aircraft)") : mAircraft.name);
    return true;
}

// A new empty profile.
int ProfileSet::New_cai(const std::string& name, std::string& error)
{
    Profile p;
    p.name = name;
    if (!ProfileStore::Save_cai(p, mFolder, error))
        return -1;
    mProfiles.push_back(std::move(p));
    return Sort_cai(static_cast<int>(mProfiles.size()) - 1);
}

// A copy of profile `index`.
int ProfileSet::Duplicate_cai(int index, const std::string& name, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size())) {
        error = "no such profile";
        return -1;
    }
    Profile p = mProfiles[static_cast<std::size_t>(index)];
    p.name = name;
    p.file.clear();
    p.usedIn.clear();
    if (!ProfileStore::Save_cai(p, mFolder, error))
        return -1;
    mProfiles.push_back(std::move(p));
    return Sort_cai(static_cast<int>(mProfiles.size()) - 1);
}

// Renames profile `index`.
bool ProfileSet::Rename_cai(int index, const std::string& name, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size())) {
        error = "no such profile";
        return false;
    }
    if (!ProfileStore::Rename_cai(mProfiles[static_cast<std::size_t>(index)], name, mFolder, error))
        return false;
    Sort_cai(index);
    SaveSettings_cai();                                      // the active file name may have changed
    return true;
}

// Deletes profile `index`.
bool ProfileSet::Delete_cai(int index, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size())) {
        error = "no such profile";
        return false;
    }
    if (!ProfileStore::Remove_cai(mProfiles[static_cast<std::size_t>(index)], error))
        return false;
    mProfiles.erase(mProfiles.begin() + index);
    if (index == mActive) {
        mActive = -1;
        mChanged = false;
        mConfirmed = false;
    } else if (index < mActive) {
        --mActive;
    }
    SaveSettings_cai();
    return true;
}

// No profile in use any more.
void ProfileSet::Release_cai()
{
    if (mActive < 0)
        return;
    LOG_INFO("profile \"{}\" released: no profile in use", mProfiles[static_cast<std::size_t>(mActive)].name);
    mActive = -1;
    mChanged = false;
    mConfirmed = false;
    SaveSettings_cai();
}

// True when another profile has `name`.
bool ProfileSet::NameTaken_cai(const std::string& name, int except) const
{
    const std::string lower = Utils::Lower_cai(Utils::Trim_cai(name));
    for (std::size_t i = 0; i < mProfiles.size(); ++i)
        if (static_cast<int>(i) != except && Utils::Lower_cai(mProfiles[i].name) == lower)
            return true;
    return false;
}

// Writes the active profile.
bool ProfileSet::SaveActive_cai(std::string& error)
{
    Profile* p = Active_cai();
    if (!p) {
        error = "no profile in use";
        return false;
    }
    if (!ProfileStore::Save_cai(*p, mFolder, error))
        return false;
    mChanged = false;
    return true;
}

// Reads the active profile again.
bool ProfileSet::RevertActive_cai(std::string& error)
{
    Profile* p = Active_cai();
    if (!p) {
        error = "no profile in use";
        return false;
    }
    Profile back;
    const std::string text = Utils::ReadAll_cai(p->file);
    if (text.empty() || !ProfileStore::FromJson_cai(text, back, error)) {
        if (error.empty())
            error = "cannot read the file";
        return false;
    }
    back.file = p->file;
    *p = std::move(back);
    mChanged = false;
    LOG_INFO("profile \"{}\": changes dropped", p->name);
    return true;
}

// The aircraft now.
void ProfileSet::SetAircraft_cai(const Aircraft& aircraft)
{
    const bool other = aircraft.acf != mAircraft.acf;
    mAircraft = aircraft;
    if (other) {
        mConfirmed = Active_cai() && Active_cai()->WasUsedIn_cai(aircraft.acf);
        LOG_INFO("aircraft {} ({} engines): profile {}", aircraft.name, aircraft.engines,
                 !Active_cai() ? std::string("none") : mConfirmed ? "\"" + Active_cai()->name + "\" (used here before)"
                                                                  : "\"" + Active_cai()->name + "\" waits for Update on this aircraft (step 1)");
    }
}

// Finds a profile by its file name.
int ProfileSet::IndexOfFile_cai(const std::string& fileName) const
{
    for (std::size_t i = 0; i < mProfiles.size(); ++i)
        if (Utils::Utf8_cai(mProfiles[i].file.filename()) == fileName)
            return static_cast<int>(i);
    return -1;
}

// Sorts by name; returns the new index of `keep`.
int ProfileSet::Sort_cai(int keep)
{
    const std::filesystem::path keepFile = keep >= 0 ? mProfiles[static_cast<std::size_t>(keep)].file : std::filesystem::path();
    const std::filesystem::path activeFile = Active_cai() ? Active_cai()->file : std::filesystem::path();
    auto lmbda_byName = [](const Profile& a, const Profile& b) { return Utils::Lower_cai(a.name) < Utils::Lower_cai(b.name); };
    std::sort(mProfiles.begin(), mProfiles.end(), lmbda_byName);
    int found = -1;
    mActive = -1;
    for (std::size_t i = 0; i < mProfiles.size(); ++i) {
        if (!keepFile.empty() && mProfiles[i].file == keepFile)
            found = static_cast<int>(i);
        if (!activeFile.empty() && mProfiles[i].file == activeFile)
            mActive = static_cast<int>(i);
    }
    return found;
}

// Saves the active file name in the settings.
void ProfileSet::SaveSettings_cai()
{
    mSettings.activeProfile = Active_cai() ? Utils::Utf8_cai(Active_cai()->file.filename()) : std::string();
    std::string error;
    mSettings.Save_cai(error);
}

} // namespace sl::profile
