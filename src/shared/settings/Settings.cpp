// smart_levers - the plugin's own settings (smart_levers.ini in the plugin folder)

#include "shared/settings/Settings.h"

#include <algorithm>

#include "fmt/format.h"

#include "SharedInfo.h"
#include "shared/log/Log.h"
#include "shared/util/Utils.h"

namespace sl::settings {

namespace {

// "1", "yes", "true", "on" (any case) are true.
bool IsOn_cai(std::string_view value)
{
    const std::string lower = Utils::Lower_cai(value);
    return lower == "1" || lower == "yes" || lower == "true" || lower == "on";
}

} // namespace

// Reads the file (missing = defaults).
bool Settings::Load_cai(const std::filesystem::path& file, std::string& error)
{
    mFile = file;
    std::error_code ec;
    if (!std::filesystem::exists(file, ec)) {
        LOG_INFO("no settings file yet ({}), using the defaults", Utils::Utf8_cai(file));
        return true;
    }
    const std::string text = Utils::ReadAll_cai(file);
    if (text.empty()) {
        error = fmt::format("cannot read {}", Utils::Utf8_cai(file));
        LOG_WARN("{}", error);
        return false;
    }
    FromText_cai(text);
    LOG_INFO("settings read from {}", Utils::Utf8_cai(file));
    return true;
}

// Reads settings from ini text.
void Settings::FromText_cai(const std::string& text)
{
    std::string section;
    for (const std::string& raw : Utils::Split_cai(text, '\n')) {
        std::string_view line = Utils::Trim_cai(raw);
        if (const std::size_t comment = line.find(';'); comment != std::string_view::npos)
            line = Utils::Trim_cai(line.substr(0, comment));
        if (line.empty() || line[0] == '#')
            continue;
        if (line.front() == '[' && line.back() == ']') {
            section = Utils::Lower_cai(line.substr(1, line.size() - 2));
            continue;
        }
        const std::size_t equal = line.find('=');
        if (equal == std::string_view::npos)
            continue;
        const std::string key = Utils::Lower_cai(Utils::Trim_cai(line.substr(0, equal)));
        const std::string value(Utils::Trim_cai(line.substr(equal + 1)));
        int number = 0;
        if (section == "window") {
            if (key == "width" && Utils::ParseInt_cai(value, number))
                window.width = std::clamp(number, info::kWindowMinWidth, info::kWindowMaxWidth);
            else if (key == "height" && Utils::ParseInt_cai(value, number))
                window.height = std::clamp(number, info::kWindowMinHeight, info::kWindowMaxHeight);
        } else if (section == "profiles") {
            if (key == "active")
                activeProfile = value;
        } else if (section == "run") {
            if (key == "paused")
                paused = IsOn_cai(value);
        } else if (section == "debug") {
            if (key == "log_level") {
                const std::string level = Utils::Lower_cai(value);
                logLevel = level == "debug" ? 1 : level == "info" ? 0 : -1;
            }
        }
    }
}

// The text Save_cai writes, with the warning header.
std::string Settings::ToText_cai() const
{
    std::string text;
    text += fmt::format("; {} settings - written by the plugin ({} {}.{}).\n", info::kPluginName, info::kPluginName,
                        info::kVersion, info::kBuild);
    text += "; WARNING: change these in the plugin when you can. If you edit this file by hand,\n";
    text += ";          close X-Plane first: the plugin writes it again when it stops.\n";
    text += "; The profiles are not here: they are the .json files in the profiles folder.\n\n";
    text += "[window]\n";
    text += fmt::format("width={}                 ; 2D and VR\n", window.width > 0 ? window.width : info::kWindowWidth);
    text += fmt::format("height={}\n\n", window.height > 0 ? window.height : info::kWindowHeight);
    text += "[profiles]\n";
    text += fmt::format("active={}\n\n", activeProfile);
    text += "[run]\n";
    text += fmt::format("paused={}                  ; 1 = start with the levers given back to X-Plane\n\n", paused ? 1 : 0);
    text += "[debug]\n";
    text += fmt::format("log_level={}           ; default | info | debug\n",
                        logLevel == 1 ? "debug" : logLevel == 0 ? "info" : "default");
    return text;
}

// Writes the file.
bool Settings::Save_cai(std::string& error) const
{
    if (mFile.empty()) {
        error = "no settings file name (Load_cai was not called)";
        return false;
    }
    if (!Utils::WriteFileSafely_cai(mFile, ToText_cai(), error)) {
        LOG_WARN("cannot write {}: {}", Utils::Utf8_cai(mFile), error);
        return false;
    }
    LOG_DEBUG("settings saved to {}", Utils::Utf8_cai(mFile));
    return true;
}

} // namespace sl::settings
