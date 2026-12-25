// smart_levers - Button Shifter: the button profiles in memory, and the one in use
//
// One button profile is in use at a time (none is fine). It is picked by Activate, or by the aircraft: the ini
// links aircraft to profiles ([buttons] aircraft.<acf>=<file>), and a default serves the others. A profile can
// serve many aircraft. Edits are made to the profile in use and are "changed" until Save or Revert.
// Plain C++ (no X-Plane): the commands and the pages use it.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "shifter/model/ButtonProfile.h"

namespace sl::settings {
struct Settings;
}

namespace sl::shifter {

class ButtonProfileSet {
public:
    ButtonProfileSet(settings::Settings& settings, std::filesystem::path folder);

    // Reads every profile; the one in use from the ini.
    void Load_cai();
    const std::vector<ButtonProfile>& All_cai() const { return mProfiles; }
    const std::vector<std::string>& Problems_cai() const { return mProblems; }
    // The profile in use (nullptr: none) and its index (-1).
    ButtonProfile* Active_cai();
    const ButtonProfile* Active_cai() const;
    int ActiveIndex_cai() const { return mActive; }

    // Unsaved edits to the profile in use.
    bool Changed_cai() const { return mChanged; }
    void MarkChanged_cai() { mChanged = true; }
    bool SaveActive_cai(std::string& error);
    bool RevertActive_cai(std::string& error);

    // Profile `index` in use now / none in use. Remembered in the ini.
    bool Activate_cai(int index, std::string& error);
    void Release_cai();

    // New (one empty set), Duplicate, Rename, Delete: the index, or -1 / false with `error`.
    int New_cai(const std::string& name, std::string& error);
    int Duplicate_cai(int index, const std::string& name, std::string& error);
    bool Rename_cai(int index, const std::string& name, std::string& error);
    bool Delete_cai(int index, std::string& error);
    bool NameTaken_cai(const std::string& name, int except = -1) const;

    // An aircraft was loaded (`acf`: its file name): its own profile, else the default, else the one in use stays.
    // Returns true when the profile in use changed.
    bool AircraftLoaded_cai(const std::string& acf);
    // Profile `index` for aircraft `acf` (on) / no line for it (off); is it?
    void UseForAircraft_cai(int index, const std::string& acf, bool on);
    bool UsedForAircraft_cai(int index, const std::string& acf) const;
    // Profile `index` as the default for aircraft with no line (-1: no default); is it?
    void SetDefault_cai(int index);
    bool IsDefault_cai(int index) const;

private:
    // The index of the profile in file `fileName` (-1: none).
    int IndexOfFile_cai(const std::string& fileName) const;
    // The file name (no folder) of profile `index`.
    std::string FileName_cai(int index) const;
    // Writes the ini.
    void SaveSettings_cai();

    settings::Settings&        mSettings;
    std::filesystem::path      mFolder;
    std::vector<ButtonProfile> mProfiles;
    std::vector<std::string>   mProblems;
    int                        mActive = -1;
    bool                       mChanged = false;
};

} // namespace sl::shifter
