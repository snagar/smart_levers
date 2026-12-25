// smart_levers - Button Shifter: the button profiles on disk, one JSON file each in profiles/buttons/
//
// Like the lever profiles: the file name comes from the name, every file starts with a "_warning" key,
// comments are accepted when reading, and a file that cannot be read is skipped and reported (never
// overwritten). Only the slots with an action are written. Plain C++ (no X-Plane).

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "shifter/model/ButtonProfile.h"

namespace sl::shifter {

class ButtonStore {
public:
    ButtonStore() = delete;

    // The profile as JSON text.
    static std::string ToJson_cai(const ButtonProfile& profile);
    // A profile from JSON text; false with `error` when it cannot be read.
    static bool FromJson_cai(const std::string& text, ButtonProfile& profile, std::string& error);
    // Every profile in `folder` (created when missing), sorted by name; `problems` gets one line per skipped file.
    static std::vector<ButtonProfile> LoadAll_cai(const std::filesystem::path& folder, std::vector<std::string>& problems);
    // Writes `profile` (a new one gets a file name from its name). False with `error`.
    static bool Save_cai(ButtonProfile& profile, const std::filesystem::path& folder, std::string& error);
    // Renames `profile` and its file. False with `error`.
    static bool Rename_cai(ButtonProfile& profile, const std::string& newName, const std::filesystem::path& folder, std::string& error);
    // Deletes its file. False with `error`.
    static bool Remove_cai(const ButtonProfile& profile, std::string& error);
};

} // namespace sl::shifter
