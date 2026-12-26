// smart_levers - the lookup list, drawn

#include "core/commands/NameLookup.h"

#include <algorithm>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "core/aircraft/Cockpit.h"
#include "core/commands/NameTree.h"
#include "core/commands/XPlaneLists.h"
#include "core/log/Log.h"
#include "core/settings/Settings.h"
#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"
#include "core/util/Utils.h"

namespace sl::ui {

namespace {

constexpr std::size_t kMaxRows = 200;       // rows shown for a search
constexpr std::size_t kMaxRecent = 10;
constexpr std::size_t kMaxFavourites = 60;

} // namespace

NameLookup::NameLookup(events::LookupKind kind, settings::Settings& settings, const aircraft::Cockpit& cockpit)
    : mKind(kind), mSettings(settings), mCockpit(cockpit)
{
}

std::vector<std::string>& NameLookup::Favourites_cai()
{
    return mKind == events::LookupKind::Command ? mSettings.favouriteCommands : mSettings.favouriteDatarefs;
}

std::vector<std::string>& NameLookup::Recent_cai()
{
    return mKind == events::LookupKind::Command ? mSettings.recentCommands : mSettings.recentDatarefs;
}

// Builds the index again when needed.
void NameLookup::Refresh_cai()
{
    const bool commands = mKind == events::LookupKind::Command;
    // The datarefs that exist now: looked at every 2 seconds (plugins can make more at any time).
    const events::CommandList* live = nullptr;
    std::size_t liveRevision = mLiveRevision;
    if (!commands && (!mBuilt || ImGui::GetTime() >= mLiveCheckAt)) {
        live = &events::XPlaneLiveDatarefs_cai(liveRevision);
        mLiveCheckAt = ImGui::GetTime() + 2.0;
    }
    if (mBuilt && mCockpitRevision == mCockpit.Revision_cai() && liveRevision == mLiveRevision)
        return;
    if (!commands && !live)
        live = &events::XPlaneLiveDatarefs_cai(liveRevision);
    const events::CommandList& list = commands ? events::XPlaneCommands_cai(mListLoaded) : events::XPlaneDatarefs_cai(mListLoaded);
    mIndex.Build_cai(mKind, list, mCockpit.Controls_cai(), live);
    mBuilt = true;
    mCockpitRevision = mCockpit.Revision_cai();
    mLiveRevision = liveRevision;
    mSearched = "\x01";                                     // search again
    LOG_DEBUG("lookup: {} {} ({} from the cockpit)", mIndex.All_cai().size(), commands ? "commands" : "datarefs",
              mIndex.Cockpit_cai().size());
}

// Remembers a pick.
void NameLookup::Remember_cai(const std::string& fullName)
{
    std::vector<std::string>& recent = Recent_cai();
    std::erase(recent, fullName);
    recent.insert(recent.begin(), fullName);
    if (recent.size() > kMaxRecent)
        recent.resize(kMaxRecent);
    std::string error;
    mSettings.Save_cai(error);
}

// Favourite on / off.
void NameLookup::ToggleFavourite_cai(const std::string& fullName)
{
    std::vector<std::string>& favourites = Favourites_cai();
    if (std::erase(favourites, fullName) == 0) {
        favourites.push_back(fullName);
        std::sort(favourites.begin(), favourites.end());
        if (favourites.size() > kMaxFavourites)
            favourites.resize(kMaxFavourites);
    }
    std::string error;
    mSettings.Save_cai(error);
}

// One row.
bool NameLookup::ui_row_cai(const std::string& fullName, int entry, const std::string& current, Pick& pick)
{
    const events::LookupEntry* e = entry >= 0 ? &mIndex.All_cai()[static_cast<std::size_t>(entry)] : nullptr;
    const std::vector<std::string>& favourites = Favourites_cai();
    const bool favourite = std::find(favourites.begin(), favourites.end(), fullName) != favourites.end();
    bool picked = false;
    ImGui::PushID(fullName.c_str());
    if (ui_icon_button_cai("##fav", ICON_FA_STAR, favourite ? theme::kChanged : theme::kButtonOff, favourite))
        ToggleFavourite_cai(fullName);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", favourite ? "A favourite: click to remove it" : "Keep as a favourite (shown first)");
    ImGui::SameLine();
    const ImVec2 start = ImGui::GetCursorPos();
    if (ImGui::Selectable("##row", fullName == current, ImGuiSelectableFlags_AllowOverlap, ImVec2(0.0f, ImGui::GetFrameHeight()))) {
        std::string name;
        int index = -1;
        events::SplitIndex_cai(fullName, name, index);
        pick = Pick{name, index, e ? e->control : -1, e ? e->ref : 0};
        Remember_cai(fullName);
        picked = true;
    }
    if (ImGui::IsItemHovered()) {
        std::string tip = fullName;
        if (e && !e->label.empty())
            tip += "\nCockpit: " + e->label;
        if (e && !e->description.empty())
            tip += "\n" + e->description;
        if (e && !e->type.empty())
            tip += fmt::format("\n{}{}", e->type, e->writable ? "" : " - read-only: cannot be set");
        if (e)
            tip += e->cockpit && e->xplane ? "\nIn this cockpit and in X-Plane's list"
                 : e->cockpit             ? "\nThis aircraft's own (its cockpit)"
                 : e->live                ? "\nNot in DataRefs.txt: made by a plugin (the aircraft's or another)"
                                          : "";
        else
            tip += "\nNot in X-Plane's list or this cockpit";
        ImGui::SetTooltip("%s", tip.c_str());
    }
    ImGui::SetCursorPos(ImVec2(start.x, start.y + (ImGui::GetFrameHeight() - ImGui::GetTextLineHeight()) * 0.5f));
    // Right: a "cockpit" chip for the aircraft's own; the type of a dataref.
    std::string right;
    if (e && !e->type.empty())
        right = e->type;
    const char* chip = e && e->cockpit ? "cockpit" : e && e->live ? "plugin" : nullptr;
    const float chipW = chip ? ChipWidth_cai(chip) + 4.0f : 0.0f;
    const float rightW = (right.empty() ? 0.0f : ImGui::CalcTextSize(right.c_str()).x + 6.0f) + chipW;
    const float textW = std::max(30.0f, ImGui::GetContentRegionAvail().x - rightW);
    const bool dim = e && !e->writable;
    if (e && !e->label.empty()) {
        fonts::PushRole_cai(fonts::Role::Bold);
        const float labelW = std::min(ImGui::CalcTextSize(e->label.c_str()).x, textW * 0.5f);
        ui_text_ellipsis_cai(e->label, labelW, dim ? &theme::kTextDim : nullptr);
        fonts::PopRole_cai();
        ImGui::SameLine();
        ui_text_ellipsis_cai(fullName, std::max(20.0f, textW - labelW - ImGui::GetStyle().ItemSpacing.x), &theme::kTextDim);
    } else {
        const float nameW = std::min(ImGui::CalcTextSize(fullName.c_str()).x, textW);
        ui_text_ellipsis_cai(fullName, nameW, dim ? &theme::kTextDim : nullptr);
        if (e && !e->description.empty() && textW - nameW > 40.0f) {
            ImGui::SameLine();
            ui_text_ellipsis_cai(e->description, textW - nameW - ImGui::GetStyle().ItemSpacing.x, &theme::kTextDim);
        }
    }
    if (rightW > 0.0f) {
        ImGui::SameLine(ImGui::GetContentRegionMax().x - rightW);
        if (!right.empty()) {
            ImGui::TextDisabled("%s", right.c_str());
            ImGui::SameLine();
        }
        if (chip)
            ui_chip_cai(chip, e->cockpit ? theme::kAqua : theme::kCatNotUsed);
    }
    ImGui::SetCursorPos(ImVec2(start.x, start.y + ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.y));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    ImGui::PopID();
    return picked;
}

// A group of names.
bool NameLookup::ui_names_cai(const char* title, const std::vector<std::string>& names, const std::string& current, Pick& pick)
{
    if (names.empty())
        return false;
    bool picked = false;
    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::TreeNode(fmt::format("{} ({})###{}", title, names.size(), title).c_str())) {
        const std::vector<std::string> copy = names;       // a star may change the list while drawing
        for (const std::string& n : copy)
            picked = ui_row_cai(n, mIndex.Find_cai(n), current, pick) || picked;
        ImGui::TreePop();
    }
    return picked;
}

// Draws the list.
bool NameLookup::ui_draw_cai(const std::string& filter, const std::string& current, const std::vector<std::string>& inProfile,
                             const std::function<bool(const std::string&)>& knows, Pick& pick)
{
    Refresh_cai();
    bool picked = false;
    const bool commands = mKind == events::LookupKind::Command;
    // The cockpit: being read, or how many it gave.
    if (mCockpit.Scanning_cai()) {
        ImGui::TextDisabled("%s", mCockpit.Status_cai().c_str());
        ui_bar_cai(mCockpit.Fraction_cai(), 0.0f);
    }
    // A full name typed that X-Plane knows (an aircraft's own, added by its plugin): one click to use it.
    if (filter.find('/') != std::string::npos && filter.find(' ') == std::string::npos && filter != current && knows && knows(filter)) {
        if (ImGui::Selectable(fmt::format(ICON_FA_CHECK " use {} (typed)", filter).c_str())) {
            events::SplitIndex_cai(filter, pick.name, pick.index);
            pick.control = -1;
            Remember_cai(filter);
            return true;
        }
    }
    if (filter.empty()) {
        picked = ui_names_cai("Favourites", Favourites_cai(), current, pick) || picked;
        picked = ui_names_cai("Recent", Recent_cai(), current, pick) || picked;
        picked = ui_names_cai("In this profile", inProfile, current, pick) || picked;
        // The cockpit's own, by label.
        const std::vector<int> cockpit = mIndex.Cockpit_cai();
        const std::string cockpitTitle = mCockpit.Aircraft_cai().empty() ? std::string("This cockpit")
                                                                         : fmt::format("This cockpit: {}", mCockpit.Aircraft_cai());
        if (ImGui::TreeNode(fmt::format("{} ({})###cockpit", cockpitTitle, cockpit.size()).c_str())) {
            if (cockpit.empty())
                ImGui::TextDisabled("%s", mCockpit.Scanning_cai() ? "Being read..." : mCockpit.Status_cai().c_str());
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(cockpit.size()));
            while (clipper.Step())
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    const int entry = cockpit[static_cast<std::size_t>(i)];
                    picked = ui_row_cai(mIndex.All_cai()[static_cast<std::size_t>(entry)].FullName_cai(), entry, current, pick) || picked;
                }
            ImGui::TreePop();
        }
        // X-Plane's own list as a tree.
        if (ImGui::TreeNode(commands ? "X-Plane's commands###xplane" : "X-Plane's datarefs###xplane")) {
            if (!mListLoaded) {
                ui_wrapped_text_cai(fmt::format("X-Plane's {} could not be read (see the log): type the full name above.",
                                                commands ? "Commands.txt" : "DataRefs.txt"),
                                    &theme::kChangedText);
            } else {
                bool loaded = false;
                const events::CommandList& list = commands ? events::XPlaneCommands_cai(loaded) : events::XPlaneDatarefs_cai(loaded);
                std::string name;
                if (ui_name_tree_cai(list, "", current, name)) {
                    pick = Pick{name, -1, -1, 0};
                    Remember_cai(name);
                    picked = true;
                }
            }
            ImGui::TreePop();
        }
        ImGui::TextDisabled("Type words above to search everything (e.g. %s).", commands ? "heading up" : "landing light");
        return picked;
    }
    // Words typed: one ranked list.
    if (mSearched != filter) {
        mResult = mIndex.Search_cai(filter, kMaxRows);
        mSearched = filter;
    }
    if (mResult.total == 0) {
        ImGui::TextDisabled("Nothing matches \"%s\".", filter.c_str());
        return picked;
    }
    ImGui::TextDisabled("%s", mResult.total > mResult.hits.size()
                                  ? fmt::format("{} match - the best {} shown; more words narrow it", mResult.total, mResult.hits.size()).c_str()
                                  : fmt::format("{} match", mResult.total).c_str());
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(mResult.hits.size()));
    while (clipper.Step())
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
            const int entry = mResult.hits[static_cast<std::size_t>(i)];
            picked = ui_row_cai(mIndex.All_cai()[static_cast<std::size_t>(entry)].FullName_cai(), entry, current, pick) || picked;
        }
    return picked;
}

} // namespace sl::ui
