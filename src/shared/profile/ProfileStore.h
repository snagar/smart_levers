// smart_levers - the profiles on disk: one JSON file each in <plugin folder>/profiles/
//
// The file name comes from the profile's name ("Concorde 2 levers" -> concorde_2_levers.json).
// Every file starts with a "_warning" key (JSON has no comments); reading ignores it, and also
// accepts // and /* */ comments a user may have added. A file that cannot be read is skipped
// and reported, never overwritten. Plain C++ (no X-Plane): the test tool uses it too.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "shared/profile/Profile.h"

namespace sl::profile {

class ProfileStore {
public:
    ProfileStore() = delete;

    // The profile as JSON text (what Save_cai writes).
    static std::string ToJson_cai(const Profile& profile);
    // A profile from JSON text; false with `error` when it cannot be read.
    static bool FromJson_cai(const std::string& text, Profile& profile, std::string& error);

    // Every profile in `folder` (created when missing), sorted by name. Files that cannot be read
    // are skipped; `problems` gets one line each.
    static std::vector<Profile> LoadAll_cai(const std::filesystem::path& folder, std::vector<std::string>& problems);
    // Writes `profile` (a new one gets a file name from its name). False with `error`.
    static bool Save_cai(Profile& profile, const std::filesystem::path& folder, std::string& error);
    // Renames `profile` and its file. False with `error` (nothing changed then).
    static bool Rename_cai(Profile& profile, const std::string& newName, const std::filesystem::path& folder,
                           std::string& error);
    // Deletes the profile's file. False with `error`.
    static bool Remove_cai(const Profile& profile, std::string& error);
    // A file name for `name` that no other file in `folder` uses ("concorde_2_levers.json", "..._2.json").
    static std::filesystem::path FreeFileFor_cai(const std::string& name, const std::filesystem::path& folder,
                                                 const std::filesystem::path& own = {});
};

} // namespace sl::profile
