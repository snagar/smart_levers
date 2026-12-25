// smart_levers - Button Shifter: the button profiles in memory, and the one in use

#include "shifter/model/ButtonProfileSet.h"

#include <algorithm>

#include "fmt/format.h"

#include "core/log/Log.h"
#include "core/settings/Settings.h"
#include "core/util/Utils.h"
#include "shifter/model/ButtonStore.h"

namespace sl::shifter {

ButtonProfileSet::ButtonProfileSet(settings::Settings& settings, std::filesystem::path folder)
    : mSettings(settings), mFolder(std::move(folder))
{
}

// Reads every profile.
void ButtonProfileSet::Load_cai()
{
    mProblems.clear();
    mProfiles = ButtonStore::LoadAll_cai(mFolder, mProblems);
    mActive = IndexOfFile_cai(mSettings.buttonsActive);
    mChanged = false;
}

ButtonProfile* ButtonProfileSet::Active_cai()
{
    return mActive >= 0 && mActive < static_cast<int>(mProfiles.size()) ? &mProfiles[static_cast<std::size_t>(mActive)] : nullptr;
}

const ButtonProfile* ButtonProfileSet::Active_cai() const
{
    return mActive >= 0 && mActive < static_cast<int>(mProfiles.size()) ? &mProfiles[static_cast<std::size_t>(mActive)] : nullptr;
}

// The index of the profile in `fileName`.
int ButtonProfileSet::IndexOfFile_cai(const std::string& fileName) const
{
    if (fileName.empty())
        return -1;
    for (std::size_t i = 0; i < mProfiles.size(); ++i)
        if (Utils::Utf8_cai(mProfiles[i].file.filename()) == fileName)
            return static_cast<int>(i);
    return -1;
}

// The file name of profile `index`.
std::string ButtonProfileSet::FileName_cai(int index) const
{
    return index >= 0 && index < static_cast<int>(mProfiles.size()) ? Utils::Utf8_cai(mProfiles[static_cast<std::size_t>(index)].file.filename())
                                                                     : std::string();
}

// Writes the ini.
void ButtonProfileSet::SaveSettings_cai()
{
    std::string error;
    if (!mSettings.Save_cai(error))
        LOG_WARN("button profiles: the settings were not saved: {}", error);
}

// Writes the profile in use.
bool ButtonProfileSet::SaveActive_cai(std::string& error)
{
    ButtonProfile* p = Active_cai();
    if (!p)
        return true;
    if (!ButtonStore::Save_cai(*p, mFolder, error))
        return false;
    mChanged = false;
    return true;
}

// Reads the profile in use again from its file.
bool ButtonProfileSet::RevertActive_cai(std::string& error)
{
    ButtonProfile* p = Active_cai();
    if (!p || !mChanged)
        return true;
    ButtonProfile fresh;
    const std::string text = Utils::ReadAll_cai(p->file);
    if (text.empty() || !ButtonStore::FromJson_cai(text, fresh, error)) {
        if (error.empty())
            error = "cannot read the file again";
        return false;
    }
    fresh.file = p->file;
    *p = std::move(fresh);
    mChanged = false;
    return true;
}

// Profile `index` in use now.
bool ButtonProfileSet::Activate_cai(int index, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size())) {
        error = "no such button profile";
        return false;
    }
    if (mChanged && index != mActive && !SaveActive_cai(error))
        return false;                                   // the edits of the one before are saved first
    mActive = index;
    mChanged = false;
    mSettings.buttonsActive = FileName_cai(index);
    SaveSettings_cai();
    LOG_INFO("button profile \"{}\" in use", mProfiles[static_cast<std::size_t>(index)].name);
    return true;
}

// None in use.
void ButtonProfileSet::Release_cai()
{
    if (mActive < 0)
        return;
    LOG_INFO("button profile \"{}\" released: no button profile in use", mProfiles[static_cast<std::size_t>(mActive)].name);
    mActive = -1;
    mChanged = false;
    mSettings.buttonsActive.clear();
    SaveSettings_cai();
}

// True when another profile has `name`.
bool ButtonProfileSet::NameTaken_cai(const std::string& name, int except) const
{
    const std::string lower = Utils::Lower_cai(name);
    for (std::size_t i = 0; i < mProfiles.size(); ++i)
        if (static_cast<int>(i) != except && Utils::Lower_cai(mProfiles[i].name) == lower)
            return true;
    return false;
}

// A new profile with one empty set.
int ButtonProfileSet::New_cai(const std::string& name, std::string& error)
{
    if (name.empty() || NameTaken_cai(name)) {
        error = name.empty() ? "type a name" : fmt::format("\"{}\" is taken", name);
        return -1;
    }
    ButtonProfile p;
    p.name = name;
    p.EnsureOneSet_cai();
    if (!ButtonStore::Save_cai(p, mFolder, error))
        return -1;
    const std::string activeFile = FileName_cai(mActive);
    mProfiles.push_back(std::move(p));
    auto lmbda_byName = [](const ButtonProfile& a, const ButtonProfile& b) { return Utils::Lower_cai(a.name) < Utils::Lower_cai(b.name); };
    std::sort(mProfiles.begin(), mProfiles.end(), lmbda_byName);
    mActive = IndexOfFile_cai(activeFile);
    for (std::size_t i = 0; i < mProfiles.size(); ++i)
        if (mProfiles[i].name == name)
            return static_cast<int>(i);
    return -1;
}

// A copy of profile `index`.
int ButtonProfileSet::Duplicate_cai(int index, const std::string& name, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size())) {
        error = "no such button profile";
        return -1;
    }
    const ButtonProfile copy = mProfiles[static_cast<std::size_t>(index)];
    const int at = New_cai(name, error);
    if (at < 0)
        return -1;
    ButtonProfile& p = mProfiles[static_cast<std::size_t>(at)];
    p.sets = copy.sets;
    if (!ButtonStore::Save_cai(p, mFolder, error))
        return -1;
    return at;
}

// Renames profile `index` (and its file; the ini follows).
bool ButtonProfileSet::Rename_cai(int index, const std::string& name, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size()) || name.empty() || NameTaken_cai(name, index)) {
        error = name.empty() ? "type a name" : "that name is taken";
        return false;
    }
    const std::string before = FileName_cai(index);
    if (!ButtonStore::Rename_cai(mProfiles[static_cast<std::size_t>(index)], name, mFolder, error))
        return false;
    const std::string after = FileName_cai(index);
    // The ini names files: follow the rename.
    if (mSettings.buttonsActive == before)
        mSettings.buttonsActive = after;
    if (mSettings.buttonsDefault == before)
        mSettings.buttonsDefault = after;
    for (auto& [acf, file] : mSettings.buttonsByAircraft)
        if (file == before)
            file = after;
    SaveSettings_cai();
    return true;
}

// Deletes profile `index` (and the ini lines that name it).
bool ButtonProfileSet::Delete_cai(int index, std::string& error)
{
    if (index < 0 || index >= static_cast<int>(mProfiles.size())) {
        error = "no such button profile";
        return false;
    }
    const std::string file = FileName_cai(index);
    if (!ButtonStore::Remove_cai(mProfiles[static_cast<std::size_t>(index)], error))
        return false;
    const std::string activeFile = index == mActive ? std::string() : FileName_cai(mActive);
    mProfiles.erase(mProfiles.begin() + index);
    mActive = IndexOfFile_cai(activeFile);
    if (mActive < 0)
        mChanged = false;
    if (mSettings.buttonsActive == file)
        mSettings.buttonsActive.clear();
    if (mSettings.buttonsDefault == file)
        mSettings.buttonsDefault.clear();
    std::erase_if(mSettings.buttonsByAircraft, [&file](const auto& entry) { return entry.second == file; });
    SaveSettings_cai();
    return true;
}

// An aircraft was loaded.
bool ButtonProfileSet::AircraftLoaded_cai(const std::string& acf)
{
    const auto it = mSettings.buttonsByAircraft.find(Utils::Lower_cai(acf));
    const int want = it != mSettings.buttonsByAircraft.end() ? IndexOfFile_cai(it->second) : IndexOfFile_cai(mSettings.buttonsDefault);
    if (want < 0 || want == mActive)
        return false;
    std::string error;
    if (!Activate_cai(want, error)) {
        LOG_WARN("button profile for {} not taken: {}", acf, error);
        return false;
    }
    LOG_INFO("button profile \"{}\" in use for {} ({})", mProfiles[static_cast<std::size_t>(want)].name, acf,
             it != mSettings.buttonsByAircraft.end() ? "its own" : "the default");
    return true;
}

// Profile `index` for aircraft `acf`.
void ButtonProfileSet::UseForAircraft_cai(int index, const std::string& acf, bool on)
{
    const std::string key = Utils::Lower_cai(acf);
    if (key.empty())
        return;
    if (on)
        mSettings.buttonsByAircraft[key] = FileName_cai(index);
    else if (const auto it = mSettings.buttonsByAircraft.find(key); it != mSettings.buttonsByAircraft.end() && it->second == FileName_cai(index))
        mSettings.buttonsByAircraft.erase(it);
    SaveSettings_cai();
}

bool ButtonProfileSet::UsedForAircraft_cai(int index, const std::string& acf) const
{
    const auto it = mSettings.buttonsByAircraft.find(Utils::Lower_cai(acf));
    return it != mSettings.buttonsByAircraft.end() && it->second == FileName_cai(index);
}

// Profile `index` as the default.
void ButtonProfileSet::SetDefault_cai(int index)
{
    mSettings.buttonsDefault = FileName_cai(index);
    SaveSettings_cai();
}

bool ButtonProfileSet::IsDefault_cai(int index) const
{
    return !mSettings.buttonsDefault.empty() && mSettings.buttonsDefault == FileName_cai(index);
}

} // namespace sl::shifter
