// smart_levers - the profiles in memory: the list, the one in use, what is not saved yet
//
// Every screen works on this one object (owned by smart_levers.cpp). Edits change the profile in
// memory at once - so Check live shows them - and mark it changed; Save writes it, Revert reads the
// file again. Plain C++ (no X-Plane): the aircraft comes in from the plugin.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "shared/profile/Profile.h"

namespace sl::settings { struct Settings; }

namespace sl::profile {

// The user's aircraft, as the plugin found it.
struct Aircraft {
    std::string name;            // display name, empty = none loaded
    std::string acf;             // path under the X-Plane folder, '/' separators
    int         engines = 0;     // sim/aircraft/engine/acf_num_engines
};

class ProfileSet {
public:
    ProfileSet(settings::Settings& settings, std::filesystem::path folder);

    // Reads every profile; the active one is the settings' [profiles] active.
    void Load_cai();
    // Problems from the last Load_cai (files skipped).
    const std::vector<std::string>& Problems_cai() const { return mProblems; }

    // All profiles, sorted by name.
    const std::vector<Profile>& All_cai() const { return mProfiles; }
    // The profile in use (nullptr = none).
    Profile* Active_cai();
    const Profile* Active_cai() const;
    // Its index in All_cai(), -1 = none.
    int ActiveIndex_cai() const { return mActive; }
    // Makes profile `index` the one in use on the current aircraft: notes the aircraft, saves it
    // and the settings, and confirms it for this aircraft.
    bool Use_cai(int index, const std::string& today, std::string& error);

    // A new empty profile named `name`, saved; returns its index (-1 with `error`).
    int New_cai(const std::string& name, std::string& error);
    // A copy of profile `index` named `name` (no aircraft history), saved; returns its index.
    int Duplicate_cai(int index, const std::string& name, std::string& error);
    // Renames profile `index` (and its file).
    bool Rename_cai(int index, const std::string& name, std::string& error);
    // Deletes profile `index` and its file.
    bool Delete_cai(int index, std::string& error);
    // No profile in use any more (the levers go back to X-Plane); remembered for the next start.
    void Release_cai();
    // True when another profile has `name` (any case).
    bool NameTaken_cai(const std::string& name, int except = -1) const;

    // The active profile was edited in memory.
    void MarkChanged_cai() { mChanged = true; }
    // Edits not saved yet.
    bool Changed_cai() const { return mChanged; }
    // Writes the active profile.
    bool SaveActive_cai(std::string& error);
    // Reads the active profile from its file again (drops the edits).
    bool RevertActive_cai(std::string& error);

    // The aircraft now; a new one asks for a confirmation unless the profile was used in it before.
    void SetAircraft_cai(const Aircraft& aircraft);
    const Aircraft& Aircraft_cai() const { return mAircraft; }
    // True when the active profile may drive this aircraft (confirmed, or used in it before).
    bool Confirmed_cai() const { return mConfirmed; }

private:
    // Finds a profile by its file name, -1 = none.
    int IndexOfFile_cai(const std::string& fileName) const;
    // Sorts by name, keeping the active one active; returns the new index of `keep`.
    int Sort_cai(int keep);
    // Saves the settings' active file name.
    void SaveSettings_cai();

    settings::Settings&   mSettings;
    std::filesystem::path mFolder;
    std::vector<Profile>  mProfiles;
    std::vector<std::string> mProblems;
    int                   mActive = -1;
    bool                  mChanged = false;
    bool                  mConfirmed = false;
    Aircraft              mAircraft;
};

} // namespace sl::profile
