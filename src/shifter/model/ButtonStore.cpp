// smart_levers - Button Shifter: the button profiles on disk, one JSON file each in profiles/buttons/

#include "shifter/model/ButtonStore.h"

#include <algorithm>
#include <cctype>

#include "fmt/format.h"
#include "nlohmann/json.hpp"

#include "core/SharedInfo.h"
#include "core/log/Log.h"
#include "core/util/Utils.h"

namespace sl::shifter {

namespace fs = std::filesystem;
using ojson = nlohmann::ordered_json;
using json  = nlohmann::json;

namespace {

constexpr const char* kWarning =
    "Written by Smart Levers (Button Shifter). Change button profiles in the plugin; if you edit this file by hand, "
    "close X-Plane first and keep a copy. A file the plugin cannot read is skipped (see smart_levers.log).";
constexpr int kFormat = 1;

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

// The file name part for a name: lower case letters, digits and '_'.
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
    return slug.empty() ? std::string("buttons") : slug;
}

// A file for `name` no other file uses.
fs::path FreeFileFor_cai(const std::string& name, const fs::path& folder, const fs::path& own = {})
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

} // namespace

// The profile as JSON text.
std::string ButtonStore::ToJson_cai(const ButtonProfile& p)
{
    ojson root;
    root["_warning"] = kWarning;
    root["format"] = kFormat;
    root["name"] = p.name;
    ojson sets = ojson::array();
    for (const ButtonSet& set : p.sets) {
        ojson s;
        s["name"] = set.name;
        ojson slots = ojson::array();
        for (int i = 0; i < kSlots; ++i) {
            const Action& a = set.slots[static_cast<std::size_t>(i)];
            if (a.kind == ActionKind::None)
                continue;                               // only the slots with an action
            ojson j;
            j["slot"] = i + 1;
            if (a.kind == ActionKind::Command) {
                j["command"] = a.command;
                j["press"] = PressName_cai(a.press);
            } else {
                j["dataref"] = a.dataref;
                if (a.index >= 0)
                    j["index"] = a.index;
                j["mode"] = DrefModeName_cai(a.mode);
                if (a.mode == DrefMode::Step) {
                    j["step"] = a.step;
                    j["min"] = a.min;
                    j["max"] = a.max;
                    j["wrap"] = a.wrap;
                } else {
                    j["values"] = a.values;
                }
            }
            slots.push_back(std::move(j));
        }
        s["slots"] = std::move(slots);
        sets.push_back(std::move(s));
    }
    root["sets"] = std::move(sets);
    return root.dump(2) + "\n";
}

// A profile from JSON text.
bool ButtonStore::FromJson_cai(const std::string& text, ButtonProfile& p, std::string& error)
{
    json root;
    try {
        root = json::parse(text, nullptr, true, true);     // comments allowed
    } catch (const json::exception& e) {
        error = fmt::format("not valid JSON: {}", e.what());
        return false;
    }
    if (!root.is_object()) {
        error = "not a button profile (no object)";
        return false;
    }
    p = ButtonProfile{};
    p.name = std::string(Utils::Trim_cai(Get_cai<std::string>(root, "name", "")));
    if (p.name.empty()) {
        error = "it has no name";
        return false;
    }
    const auto sets = root.find("sets");
    if (sets != root.end() && sets->is_array()) {
        for (const json& sj : *sets) {
            if (static_cast<int>(p.sets.size()) >= kMaxSets)
                break;
            ButtonSet set;
            set.name = Get_cai<std::string>(sj, "name", fmt::format("Set {}", p.sets.size() + 1));
            const auto slots = sj.find("slots");
            if (slots != sj.end() && slots->is_array())
                for (const json& aj : *slots) {
                    const int slot = Get_cai<int>(aj, "slot", 0);
                    if (slot < 1 || slot > kSlots)
                        continue;
                    Action a;
                    if (aj.contains("command")) {
                        a.kind = ActionKind::Command;
                        a.command = Get_cai<std::string>(aj, "command", "");
                        const std::string press = Get_cai<std::string>(aj, "press", "tap");
                        a.press = press == "repeat" ? Press::Repeat : press == "hold" ? Press::Hold : Press::Tap;
                    } else if (aj.contains("dataref")) {
                        a.kind = ActionKind::Dataref;
                        a.dataref = Get_cai<std::string>(aj, "dataref", "");
                        a.index = std::max(-1, Get_cai<int>(aj, "index", -1));
                        const std::string mode = Get_cai<std::string>(aj, "mode", "cycle");
                        a.mode = mode == "set" ? DrefMode::Set : mode == "step" ? DrefMode::Step : mode == "hold" ? DrefMode::Hold : DrefMode::Cycle;
                        a.values = Get_cai<std::vector<double>>(aj, "values", {});
                        a.step = Get_cai<double>(aj, "step", 1.0);
                        a.min = Get_cai<double>(aj, "min", 0.0);
                        a.max = Get_cai<double>(aj, "max", 1.0);
                        a.wrap = Get_cai<bool>(aj, "wrap", false);
                    }
                    set.slots[static_cast<std::size_t>(slot - 1)] = std::move(a);
                }
            p.sets.push_back(std::move(set));
        }
    }
    p.EnsureOneSet_cai();
    return true;
}

// Every profile in `folder`.
std::vector<ButtonProfile> ButtonStore::LoadAll_cai(const fs::path& folder, std::vector<std::string>& problems)
{
    std::vector<ButtonProfile> profiles;
    std::error_code ec;
    if (!fs::exists(folder, ec)) {
        fs::create_directories(folder, ec);
        if (ec) {
            problems.push_back(fmt::format("cannot create the folder {}: {}", Utils::Utf8_cai(folder), ec.message()));
            LOG_WARN("{}", problems.back());
        }
        return profiles;
    }
    for (const fs::directory_entry& entry : fs::directory_iterator(folder, ec)) {
        if (!entry.is_regular_file(ec) || Utils::Lower_cai(Utils::Utf8_cai(entry.path().extension())) != info::kProfileSuffix)
            continue;
        ButtonProfile p;
        std::string error;
        const std::string text = Utils::ReadAll_cai(entry.path());
        if (text.empty() || !FromJson_cai(text, p, error)) {
            problems.push_back(fmt::format("{}: {}", Utils::Utf8_cai(entry.path().filename()), text.empty() ? "cannot read it" : error));
            LOG_WARN("button profile skipped: {}", problems.back());
            continue;
        }
        p.file = entry.path();
        profiles.push_back(std::move(p));
    }
    auto lmbda_byName = [](const ButtonProfile& a, const ButtonProfile& b) { return Utils::Lower_cai(a.name) < Utils::Lower_cai(b.name); };
    std::sort(profiles.begin(), profiles.end(), lmbda_byName);
    LOG_INFO("{} button profile(s) read from {}", profiles.size(), Utils::Utf8_cai(folder));
    return profiles;
}

// Writes `profile`.
bool ButtonStore::Save_cai(ButtonProfile& profile, const fs::path& folder, std::string& error)
{
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (profile.file.empty())
        profile.file = FreeFileFor_cai(profile.name, folder);
    if (!Utils::WriteFileSafely_cai(profile.file, ToJson_cai(profile), error)) {
        LOG_WARN("cannot save the button profile \"{}\": {}", profile.name, error);
        return false;
    }
    LOG_INFO("button profile \"{}\" saved to {}", profile.name, Utils::Utf8_cai(profile.file.filename()));
    return true;
}

// Renames `profile` and its file.
bool ButtonStore::Rename_cai(ButtonProfile& profile, const std::string& newName, const fs::path& folder, std::string& error)
{
    ButtonProfile renamed = profile;
    renamed.name = newName;
    renamed.file = FreeFileFor_cai(newName, folder, profile.file);
    if (!Save_cai(renamed, folder, error))
        return false;
    if (!profile.file.empty() && profile.file != renamed.file) {
        std::error_code ec;
        fs::remove(profile.file, ec);
    }
    profile = std::move(renamed);
    return true;
}

// Deletes its file.
bool ButtonStore::Remove_cai(const ButtonProfile& profile, std::string& error)
{
    if (profile.file.empty())
        return true;
    std::error_code ec;
    fs::remove(profile.file, ec);
    if (ec) {
        error = fmt::format("cannot delete {}: {}", Utils::Utf8_cai(profile.file.filename()), ec.message());
        return false;
    }
    LOG_INFO("button profile \"{}\" deleted", profile.name);
    return true;
}

} // namespace sl::shifter
