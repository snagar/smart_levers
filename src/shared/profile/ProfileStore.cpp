// smart_levers - the profiles on disk: one JSON file each in <plugin folder>/profiles/

#include "shared/profile/ProfileStore.h"

#include <algorithm>
#include <cctype>

#include "fmt/format.h"
#include "nlohmann/json.hpp"

#include "SharedInfo.h"
#include "shared/log/Log.h"
#include "shared/util/Utils.h"

namespace sl::profile {

namespace fs = std::filesystem;
using ojson = nlohmann::ordered_json;   // keeps the keys in the order written: "_warning" first
using json  = nlohmann::json;

namespace {

constexpr const char* kWarning =
    "Written by Smart Levers. Change profiles in the plugin; if you edit this file by hand, close X-Plane first and "
    "keep a copy. A file the plugin cannot read is skipped (see smart_levers.log), never overwritten.";

// A value from `j`, or `fallback` when missing or of another type.
template <class T>
T Get_cai(const json& j, const char* key, T fallback)
{
    const auto it = j.find(key);
    if (it == j.end())
        return fallback;
    try {
        return it->get<T>();
    } catch (const json::exception&) {
        return fallback;
    }
}

// The engines as written: 1..kMaxEngines, sorted, once each.
std::vector<int> CleanEngines_cai(std::vector<int> engines)
{
    auto lmbda_outside = [](int e) { return e < 1 || e > info::kMaxEngines; };
    std::erase_if(engines, lmbda_outside);
    std::sort(engines.begin(), engines.end());
    engines.erase(std::unique(engines.begin(), engines.end()), engines.end());
    return engines;
}

// The file name part for a profile name: lower case letters, digits and '_'.
std::string Slug_cai(const std::string& name)
{
    std::string slug;
    for (unsigned char c : name) {
        if (std::isalnum(c))
            slug += static_cast<char>(std::tolower(c));
        else if (!slug.empty() && slug.back() != '_')
            slug += '_';
    }
    while (!slug.empty() && slug.back() == '_')
        slug.pop_back();
    if (slug.size() > 60)
        slug.resize(60);
    return slug.empty() ? std::string("profile") : slug;
}

} // namespace

// The profile as JSON text.
std::string ProfileStore::ToJson_cai(const Profile& p)
{
    ojson root;
    root["_warning"] = kWarning;
    root["format"] = info::kProfileFormat;
    root["name"] = p.name;
    root["layers"] = p.layers;
    root["pickup"] = p.pickup;
    root["pickup_helper"] = p.pickupHelper;
    root["layer_flash"] = p.layerFlash;
    root["next_lever_id"] = p.nextLeverId;
    ojson used = ojson::array();
    for (const UsedIn& u : p.usedIn)
        used.push_back({{"aircraft", u.aircraft}, {"acf", u.acf}, {"last", u.last}});
    root["used_in"] = used;
    ojson levers = ojson::array();
    for (const Lever& l : p.levers) {
        ojson lever;
        lever["id"] = l.id;
        lever["name"] = l.name;
        lever["axis"] = l.axis;
        lever["device"] = l.device;
        lever["reversed"] = l.reversed;
        lever["idle_zone"] = l.idleZone;
        lever["end_zone"] = l.endZone;
        ojson mappings = ojson::array();
        for (const Mapping& m : l.mappings) {
            ojson mapping;
            mapping["enabled"] = m.enabled;
            mapping["kind"] = KindName_cai(m.kind);
            mapping["engines"] = m.engines;
            mapping["layer"] = m.layer;
            ojson target;
            target["type"] = m.target.custom ? "custom" : "standard";
            if (m.target.custom) {
                target["dataref"] = m.target.dataref;
                target["index"] = m.target.index;
                target["range"] = {m.target.min, m.target.max};
                target["also_standard"] = m.target.alsoStandard;
            }
            mapping["target"] = target;
            mappings.push_back(mapping);
        }
        lever["mappings"] = mappings;
        levers.push_back(lever);
    }
    root["levers"] = levers;
    ojson events = ojson::array();
    for (const Event& e : p.events) {
        events.push_back({{"enabled", e.enabled}, {"lever", e.lever}, {"slot", e.slot}, {"centre", e.centre}, {"left", e.left}, {"right", e.right},
                          {"direction", DirectionName_cai(e.direction)}, {"command", e.command},
                          {"mode", FireModeName_cai(e.mode)}, {"repeat_s", e.repeatS}});
    }
    root["events"] = events;
    return root.dump(2) + "\n";
}

// A profile from JSON text.
bool ProfileStore::FromJson_cai(const std::string& text, Profile& p, std::string& error)
{
    json root;
    try {
        root = json::parse(text, nullptr, true, true);      // allow_exceptions, ignore_comments
    } catch (const json::exception& e) {
        error = fmt::format("not valid JSON: {}", e.what());
        return false;
    }
    if (!root.is_object()) {
        error = "not a profile (no JSON object)";
        return false;
    }
    p = Profile{};
    p.format = Get_cai<int>(root, "format", 0);
    if (p.format < 1) {
        error = "not a profile (no \"format\")";
        return false;
    }
    if (p.format > info::kProfileFormat) {
        error = fmt::format("written by a newer Smart Levers (format {}, this one reads {})", p.format, info::kProfileFormat);
        return false;
    }
    p.name = Get_cai<std::string>(root, "name", "");
    if (p.name.empty()) {
        error = "the profile has no \"name\"";
        return false;
    }
    p.nextLeverId = std::max(1, Get_cai<int>(root, "next_lever_id", 1));
    p.layers = std::clamp(Get_cai<int>(root, "layers", 1), 1, kMaxLayers);     // before 0.1.31: one layer
    p.pickup = Get_cai<bool>(root, "pickup", true);
    p.pickupHelper = Get_cai<bool>(root, "pickup_helper", true);
    p.layerFlash = Get_cai<bool>(root, "layer_flash", true);
    for (const json& u : Get_cai<json>(root, "used_in", json::array()))
        if (u.is_object())
            p.usedIn.push_back(UsedIn{Get_cai<std::string>(u, "aircraft", ""), Get_cai<std::string>(u, "acf", ""),
                                      Get_cai<std::string>(u, "last", "")});
    int highest = 0;
    for (const json& lj : Get_cai<json>(root, "levers", json::array())) {
        if (!lj.is_object())
            continue;
        Lever l;
        l.id = Get_cai<std::string>(lj, "id", "");
        l.name = Get_cai<std::string>(lj, "name", "");
        l.axis = Get_cai<int>(lj, "axis", -1);
        l.device = Get_cai<std::string>(lj, "device", "");
        l.reversed = Get_cai<bool>(lj, "reversed", false);
        const float oldZone = Get_cai<float>(lj, "dead_zone", info::kDefaultDeadZone);   // before 0.1.13: one for both ends
        l.idleZone = std::clamp(Get_cai<float>(lj, "idle_zone", oldZone), 0.0f, 0.2f);
        l.endZone = std::clamp(Get_cai<float>(lj, "end_zone", oldZone), 0.0f, 0.2f);
        int number = 0;
        if (l.id.size() > 1 && l.id[0] == 'L' && Utils::ParseInt_cai(std::string_view(l.id).substr(1), number))
            highest = std::max(highest, number);
        for (const json& mj : Get_cai<json>(lj, "mappings", json::array())) {
            if (!mj.is_object())
                continue;
            Mapping m;
            m.enabled = Get_cai<bool>(mj, "enabled", true);
            if (!KindFromName_cai(Get_cai<std::string>(mj, "kind", "throttle"), m.kind))
                continue;                                    // a kind from a newer version: skipped
            m.engines = CleanEngines_cai(Get_cai<std::vector<int>>(mj, "engines", {}));
            m.layer = std::clamp(Get_cai<int>(mj, "layer", 1), 1, kMaxLayers);
            // "invert" (before 0.1.13) is ignored: Reversed on the lever does it
            const json tj = Get_cai<json>(mj, "target", json::object());
            m.target.custom = Get_cai<std::string>(tj, "type", "standard") == "custom";
            m.target.dataref = Get_cai<std::string>(tj, "dataref", "");
            m.target.index = Get_cai<std::vector<int>>(tj, "index", {});
            const std::vector<float> range = Get_cai<std::vector<float>>(tj, "range", {0.0f, 1.0f});
            if (range.size() == 2) {
                m.target.min = range[0];
                m.target.max = range[1];
            }
            m.target.alsoStandard = Get_cai<bool>(tj, "also_standard", true);
            l.mappings.push_back(std::move(m));
        }
        p.levers.push_back(std::move(l));
    }
    // Levers without an id (edited by hand): give them new ones, never one in use.
    p.nextLeverId = std::max(p.nextLeverId, highest + 1);
    for (Lever& l : p.levers)
        if (l.id.empty())
            l.id = fmt::format("L{}", p.nextLeverId++);
    for (const json& ej : Get_cai<json>(root, "events", json::array())) {
        if (!ej.is_object())
            continue;
        Event e;
        e.enabled = Get_cai<bool>(ej, "enabled", true);
        e.lever = Get_cai<std::string>(ej, "lever", "");
        e.centre = std::clamp(Get_cai<float>(ej, "centre", 0.5f), 0.0f, 1.0f);
        const float oldWidth = Get_cai<float>(ej, "width", 0.0f);   // before 0.1.27: one width, both sides
        e.left = std::clamp(Get_cai<float>(ej, "left", oldWidth), 0.0f, 0.5f);
        e.right = std::clamp(Get_cai<float>(ej, "right", oldWidth), 0.0f, 0.5f);
        e.slot = Get_cai<int>(ej, "slot", 0);
        const std::string direction = Get_cai<std::string>(ej, "direction", "either");
        e.direction = direction == "forward" ? Direction::Forward : direction == "backward" ? Direction::Backward : Direction::Either;
        e.command = Get_cai<std::string>(ej, "command", "");
        const std::string mode = Get_cai<std::string>(ej, "mode", "once");
        e.mode = mode == "hold" ? FireMode::Hold : mode == "repeat" ? FireMode::Repeat : FireMode::Once;
        e.repeatS = std::max(0.1f, Get_cai<float>(ej, "repeat_s", 0.5f));
        if (!p.FindLever_cai(e.lever))
            e.enabled = false;                               // its lever is gone
        p.events.push_back(std::move(e));
    }
    p.FixEventSlots_cai();                                  // events before 0.1.27 have no slot
    return true;
}

// A free file name for `name`.
fs::path ProfileStore::FreeFileFor_cai(const std::string& name, const fs::path& folder, const fs::path& own)
{
    const std::string slug = Slug_cai(name);
    std::error_code ec;
    for (int n = 1; n < 1000; ++n) {
        const std::string file = n == 1 ? slug : fmt::format("{}_{}", slug, n);
        const fs::path path = folder / Utils::PathFromUtf8_cai(file + std::string(info::kProfileSuffix));
        if (path == own || !fs::exists(path, ec))
            return path;
    }
    return folder / Utils::PathFromUtf8_cai(slug + "_x" + std::string(info::kProfileSuffix));
}

// Every profile in `folder`.
std::vector<Profile> ProfileStore::LoadAll_cai(const fs::path& folder, std::vector<std::string>& problems)
{
    std::vector<Profile> profiles;
    std::error_code ec;
    if (!fs::exists(folder, ec)) {
        fs::create_directories(folder, ec);
        if (ec) {
            problems.push_back(fmt::format("cannot create the profiles folder {}: {}", Utils::Utf8_cai(folder), ec.message()));
            LOG_WARN("{}", problems.back());
        } else {
            LOG_INFO("created the profiles folder {}", Utils::Utf8_cai(folder));
        }
        return profiles;
    }
    for (const fs::directory_entry& entry : fs::directory_iterator(folder, ec)) {
        if (!entry.is_regular_file(ec) || Utils::Lower_cai(Utils::Utf8_cai(entry.path().extension())) != info::kProfileSuffix)
            continue;
        Profile p;
        std::string error;
        const std::string text = Utils::ReadAll_cai(entry.path());
        if (text.empty() || !FromJson_cai(text, p, error)) {
            problems.push_back(fmt::format("{}: {}", Utils::Utf8_cai(entry.path().filename()), text.empty() ? "cannot read it" : error));
            LOG_WARN("profile skipped: {}", problems.back());
            continue;
        }
        p.file = entry.path();
        profiles.push_back(std::move(p));
    }
    auto lmbda_byName = [](const Profile& a, const Profile& b) { return Utils::Lower_cai(a.name) < Utils::Lower_cai(b.name); };
    std::sort(profiles.begin(), profiles.end(), lmbda_byName);
    LOG_INFO("{} profile(s) read from {}", profiles.size(), Utils::Utf8_cai(folder));
    return profiles;
}

// Writes `profile`.
bool ProfileStore::Save_cai(Profile& profile, const fs::path& folder, std::string& error)
{
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (profile.file.empty())
        profile.file = FreeFileFor_cai(profile.name, folder);
    if (!Utils::WriteFileSafely_cai(profile.file, ToJson_cai(profile), error)) {
        LOG_WARN("cannot save the profile \"{}\" to {}: {}", profile.name, Utils::Utf8_cai(profile.file), error);
        return false;
    }
    LOG_INFO("profile \"{}\" saved to {}", profile.name, Utils::Utf8_cai(profile.file.filename()));
    return true;
}

// Renames `profile` and its file.
bool ProfileStore::Rename_cai(Profile& profile, const std::string& newName, const fs::path& folder, std::string& error)
{
    Profile renamed = profile;
    renamed.name = newName;
    renamed.file = FreeFileFor_cai(newName, folder, profile.file);
    if (!Save_cai(renamed, folder, error))
        return false;
    if (!profile.file.empty() && profile.file != renamed.file) {
        std::error_code ec;
        fs::remove(profile.file, ec);
        if (ec)
            LOG_WARN("renamed, but the old file {} stays: {}", Utils::Utf8_cai(profile.file.filename()), ec.message());
    }
    LOG_INFO("profile \"{}\" renamed to \"{}\"", profile.name, newName);
    profile = std::move(renamed);
    return true;
}

// Deletes the profile's file.
bool ProfileStore::Remove_cai(const Profile& profile, std::string& error)
{
    if (profile.file.empty())
        return true;
    std::error_code ec;
    fs::remove(profile.file, ec);
    if (ec) {
        error = fmt::format("cannot delete {}: {}", Utils::Utf8_cai(profile.file.filename()), ec.message());
        LOG_WARN("{}", error);
        return false;
    }
    LOG_INFO("profile \"{}\" deleted ({})", profile.name, Utils::Utf8_cai(profile.file.filename()));
    return true;
}

} // namespace sl::profile
