// smart_levers - the plugin's own settings (smart_levers.ini in the plugin folder)

#include "core/settings/Settings.h"

#include <algorithm>

#include "fmt/format.h"

#include "core/SharedInfo.h"
#include "core/log/Log.h"
#include "core/util/Utils.h"

namespace sl::settings {

namespace {

// "1", "yes", "true", "on" (any case) are true.
bool IsOn_cai(std::string_view value)
{
    const std::string lower = Utils::Lower_cai(value);
    return lower == "1" || lower == "yes" || lower == "true" || lower == "on";
}

// The ini key for a size's width or height: "width", "width_larger", ...
std::string SizeKey_cai(const char* what, int step)
{
    return step == 0 ? std::string(what) : fmt::format("{}_{}", what, info::kSizeStepNames[step]);
}

} // namespace

// The width to open with at the current size.
int WindowSettings::Width_cai() const
{
    const int step = std::clamp(sizeStep, 0, info::kMaxSizeSteps - 1);
    return width[static_cast<std::size_t>(step)] > 0 ? width[static_cast<std::size_t>(step)] : info::WindowWidthFor_cai(step);
}

// The height to open with at the current size.
int WindowSettings::Height_cai() const
{
    const int step = std::clamp(sizeStep, 0, info::kMaxSizeSteps - 1);
    // Opens at least as tall as the default (a size saved by an older, shorter version grows to it).
    return std::max(height[static_cast<std::size_t>(step)], info::WindowHeightFor_cai(step));
}

// Remembers the size for the current size step.
bool WindowSettings::Remember_cai(int w, int h)
{
    const std::size_t step = static_cast<std::size_t>(std::clamp(sizeStep, 0, info::kMaxSizeSteps - 1));
    w = std::clamp(w, info::kWindowMinWidth, info::kWindowMaxWidth);
    h = std::clamp(h, info::kWindowMinHeight, info::kWindowMaxHeight);
    if (width[step] == w && height[step] == h)
        return false;
    width[step] = w;
    height[step] = h;
    return true;
}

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
            if (key == "size") {
                for (int step = 0; step < info::kSizeSteps; ++step)
                    if (Utils::Lower_cai(value) == info::kSizeStepNames[step])
                        window.sizeStep = step;
            }
            for (int step = 0; step < info::kMaxSizeSteps; ++step) {
                const std::size_t i = static_cast<std::size_t>(step);
                if (key == SizeKey_cai("width", step) && Utils::ParseInt_cai(value, number))
                    window.width[i] = std::clamp(number, info::kWindowMinWidth, info::kWindowMaxWidth);
                else if (key == SizeKey_cai("height", step) && Utils::ParseInt_cai(value, number))
                    window.height[i] = std::clamp(number, info::kWindowMinHeight, info::kWindowMaxHeight);
            }
        } else if (section == "profiles") {
            if (key == "active")
                activeProfile = value;
        } else if (section == "buttons") {
            if (key == "active")
                buttonsActive = value;
            else if (key == "default")
                buttonsDefault = value;
            else if (key.rfind("aircraft.", 0) == 0 && key.size() > 9 && !value.empty())
                buttonsByAircraft[key.substr(9)] = value;
        } else if (section == "lookup") {
            std::vector<std::string>* list = key == "recent.commands"      ? &recentCommands
                                           : key == "recent.datarefs"      ? &recentDatarefs
                                           : key == "favourites.commands"  ? &favouriteCommands
                                           : key == "favourites.datarefs"  ? &favouriteDatarefs
                                                                           : nullptr;
            if (list)
                *list = Utils::SplitWords_cai(value);
        } else if (section == "overlay") {
            if (key == "left" && Utils::ParseInt_cai(value, number)) {
                overlayLeft = number;
                overlaySaved = true;
            } else if (key == "top" && Utils::ParseInt_cai(value, number)) {
                overlayTop = number;
            }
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
    text += fmt::format("size={}               ; default | larger: text +2 px, window +12 %\n",
                        info::kSizeStepNames[std::clamp(window.sizeStep, 0, info::kMaxSizeSteps - 1)]);
    for (int step = 0; step < info::kMaxSizeSteps; ++step) {
        const std::size_t i = static_cast<std::size_t>(step);
        if (step > 0 && window.width[i] == 0 && window.height[i] == 0)
            continue;                                      // a size never used: left out
        text += fmt::format("{}={}{}\n", SizeKey_cai("width", step),
                            window.width[i] > 0 ? window.width[i] : info::WindowWidthFor_cai(step), step == 0 ? "      ; 2D and VR" : "");
        text += fmt::format("{}={}\n", SizeKey_cai("height", step),
                            window.height[i] > 0 ? window.height[i] : info::WindowHeightFor_cai(step));
    }
    text += "\n";
    text += "[profiles]\n";
    text += fmt::format("active={}\n\n", activeProfile);
    if (!buttonsActive.empty() || !buttonsDefault.empty() || !buttonsByAircraft.empty()) {
        text += "[buttons]\n";
        if (!buttonsActive.empty())
            text += fmt::format("active={}\n", buttonsActive);
        if (!buttonsDefault.empty())
            text += fmt::format("default={}\n", buttonsDefault);
        for (const auto& [acf, file] : buttonsByAircraft)
            text += fmt::format("aircraft.{}={}\n", acf, file);
        text += "\n";
    }
    if (!recentCommands.empty() || !recentDatarefs.empty() || !favouriteCommands.empty() || !favouriteDatarefs.empty()) {
        auto lmbda_join = [](const std::vector<std::string>& names) {
            std::string joined;
            for (const std::string& n : names)
                joined += (joined.empty() ? "" : " ") + n;
            return joined;
        };
        text += "[lookup]                  ; the lookup list: names picked last, and the favourites\n";
        text += fmt::format("recent.commands={}\n", lmbda_join(recentCommands));
        text += fmt::format("recent.datarefs={}\n", lmbda_join(recentDatarefs));
        text += fmt::format("favourites.commands={}\n", lmbda_join(favouriteCommands));
        text += fmt::format("favourites.datarefs={}\n\n", lmbda_join(favouriteDatarefs));
    }
    if (overlaySaved)
        text += fmt::format("[overlay]\nleft={}                  ; where the pickup helper was dragged to (2D)\ntop={}\n\n", overlayLeft, overlayTop);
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
