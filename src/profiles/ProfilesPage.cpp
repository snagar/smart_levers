// smart_levers - step 1, Profiles: the named lever setups, and the one in use

#include "profiles/ProfilesPage.h"

#include <algorithm>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "shared/log/Log.h"
#include "shared/profile/ProfileSet.h"
#include "shared/ui/Fonts.h"
#include "shared/ui/Theme.h"
#include "shared/ui/Widgets.h"
#include "shared/util/Utils.h"

namespace sl::pages {

namespace {

// "2 levers - throttle - engines 1-4" for a profile.
std::string Summary_cai(const profile::Profile& p)
{
    int mappings = 0;
    int highest = 0;
    for (const profile::Lever& lever : p.levers) {
        for (const profile::Mapping& m : lever.mappings) {
            mappings += m.enabled ? 1 : 0;
            for (int e : m.engines)
                highest = std::max(highest, e);
        }
    }
    if (p.levers.empty())
        return "no levers yet";
    return fmt::format("{} lever{} - {} mapping{} on{}", p.levers.size(), p.levers.size() == 1 ? "" : "s", mappings,
                       mappings == 1 ? "" : "s", highest > 0 ? fmt::format(" - up to engine {}", highest) : std::string());
}

} // namespace

ProfilesPage::ProfilesPage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void ProfilesPage::ui_draw_cai()
{
    const auto& all = mCtx.profiles.All_cai();
    if (mPicked < 0 || mPicked >= static_cast<int>(all.size()))
        mPicked = mCtx.profiles.ActiveIndex_cai() >= 0 ? mCtx.profiles.ActiveIndex_cai() : (all.empty() ? -1 : 0);
    const float leftW = std::max(ui::Px_cai(200.0f), ImGui::GetContentRegionAvail().x * 0.44f);
    ImGui::BeginChild("##profilesLeft", ImVec2(leftW, 0.0f), ImGuiChildFlags_Borders);
    ui_list_cai();
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##profilesRight", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    ui_details_cai();
    ImGui::EndChild();
}

// The list, the name field, the buttons and the Donate / About bar.
void ProfilesPage::ui_list_cai()
{
    const auto& all = mCtx.profiles.All_cai();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("My profiles");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("A profile is a named lever setup. Any aircraft can use it: pick one and press \"Use on this "
                           "aircraft\". The aircraft it was used in are only noted, as information.\n\n"
                           "The profiles are .json files in the plugin's profiles folder.");
    const ImGuiStyle& style = ImGui::GetStyle();
    const float row = ImGui::GetFrameHeightWithSpacing();
    const bool twoButtonRows = ui::ui_fill_width_cai(4) < ImGui::CalcTextSize("Rename").x + style.FramePadding.x * 2.0f;
    const float rows = 2.0f + (mNameMode == NameMode::None ? 0.0f : 1.0f) + (twoButtonRows ? 1.0f : 0.0f);
    const float bottom = row * rows + style.ItemSpacing.y + 4.0f;
    ImGui::BeginChild("##profileList", ImVec2(0.0f, -bottom));
    if (all.empty())
        ui::ui_wrapped_text_cai("No profiles yet. Press New and give it a name, e.g. \"Concorde 2 levers\".", &ui::theme::kTextDim);
    for (int i = 0; i < static_cast<int>(all.size()); ++i) {
        const profile::Profile& p = all[static_cast<std::size_t>(i)];
        ImGui::PushID(i);
        const bool active = i == mCtx.profiles.ActiveIndex_cai();
        const ImVec2 start = ImGui::GetCursorPos();
        if (ImGui::Selectable("##pick", i == mPicked, ImGuiSelectableFlags_AllowOverlap,
                              ImVec2(0.0f, ImGui::GetTextLineHeight() * 2.0f + 2.0f))) {
            mPicked = i;
            mConfirmDelete = false;
        }
        ImGui::SetCursorPos(start);
        ui::ui_state_mark_cai(active);
        ImGui::SameLine();
        ImGui::BeginGroup();
        fonts::PushRole_cai(fonts::Role::Tree);
        ImGui::TextUnformatted(fmt::format("{}{}", p.name, active && mCtx.profiles.Changed_cai() ? " *" : "").c_str());
        fonts::PopRole_cai();
        ImGui::TextDisabled("%s", (active ? "in use - " + Summary_cai(p) : Summary_cai(p)).c_str());
        ImGui::EndGroup();
        ImGui::PopID();
    }
    for (const std::string& problem : mCtx.profiles.Problems_cai())
        ui::ui_wrapped_text_cai("Skipped: " + problem, &ui::theme::kErrorText);
    ImGui::EndChild();

    // The name field (New / Duplicate / Rename).
    if (mNameMode != NameMode::None) {
        if (mFocusName) {
            ImGui::SetKeyboardFocusHere();
            mFocusName = false;
        }
        const float okW = ImGui::CalcTextSize("OK").x + style.FramePadding.x * 2.0f;
        const float cancelW = ImGui::CalcTextSize(ICON_FA_TIMES).x + style.FramePadding.x * 2.0f;
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - okW - cancelW - style.ItemSpacing.x * 2.0f);
        const bool enter = ImGui::InputTextWithHint("##name", "Profile name", mName, sizeof(mName), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        const std::string name(Utils::Trim_cai(mName));
        const int except = mNameMode == NameMode::Rename ? mPicked : -1;
        const bool ok = !name.empty() && !mCtx.profiles.NameTaken_cai(name, except);
        if ((ui::ui_button_cai("OK", ImVec2(0, 0), ok) || (enter && ok)))
            ApplyName_cai();
        ImGui::SameLine();
        if (ui::ui_button_cai(ICON_FA_TIMES "##cancelName"))
            mNameMode = NameMode::None;
    }
    // The buttons: 4 in a row, or 2 x 2 when a label would not fit.
    const bool picked = mPicked >= 0;
    const float widest = ImGui::CalcTextSize("Rename").x + style.FramePadding.x * 2.0f;
    const bool twoRows = ui::ui_fill_width_cai(4) < widest;
    const float w = ui::ui_fill_width_cai(twoRows ? 2 : 4);
    if (ui::ui_button_cai("New", ImVec2(w, 0)))
        BeginName_cai(NameMode::New);
    ImGui::SameLine();
    if (ui::ui_button_cai("Copy", ImVec2(w, 0), picked))
        BeginName_cai(NameMode::Duplicate);
    if (!twoRows)
        ImGui::SameLine();
    if (ui::ui_button_cai("Rename", ImVec2(w, 0), picked))
        BeginName_cai(NameMode::Rename);
    ImGui::SameLine();
    if (!mConfirmDelete) {
        if (ui::ui_color_button_cai("Delete", ImVec2(w, 0), ui::theme::kError, picked))
            mConfirmDelete = true;
    } else if (ui::ui_color_button_cai("Sure?", ImVec2(w, 0), ui::theme::kError, picked)) {
        std::string error;
        const std::string name = mCtx.profiles.All_cai()[static_cast<std::size_t>(mPicked)].name;
        if (mCtx.profiles.Delete_cai(mPicked, error))
            mCtx.Say_cai(fmt::format("Deleted \"{}\"", name));
        else
            mCtx.Say_cai(error, true);
        mPicked = -1;
        mConfirmDelete = false;
    }
    // Donate and About: always in view.
    ui::ui_donate_button_cai("profiles", ImVec2(0, 0), true);
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Free");
    const char* about = ICON_FA_INFO_CIRCLE " About";
    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(about).x - style.FramePadding.x * 2.0f);
    if (ui::ui_button_cai(about) && mOpenAbout)
        mOpenAbout();
}

// The picked profile.
void ProfilesPage::ui_details_cai()
{
    const profile::Aircraft& aircraft = mCtx.profiles.Aircraft_cai();
    if (mPicked < 0) {
        ui::ui_wrapped_text_cai("Make a profile on the left (New), then press \"Activate profile on this aircraft\".", &ui::theme::kTextDim);
        return;
    }
    const profile::Profile& p = mCtx.profiles.All_cai()[static_cast<std::size_t>(mPicked)];
    const bool active = mPicked == mCtx.profiles.ActiveIndex_cai();
    profile::Profile* edit = active ? mCtx.profiles.Active_cai() : nullptr;   // only the profile in use is edited
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted(p.name.c_str());
    fonts::PopRole_cai();
    ImGui::TextDisabled("This aircraft:");
    ImGui::SameLine();
    ImGui::TextUnformatted(aircraft.name.empty() ? "-" : fmt::format("{} ({} engines)", aircraft.name, aircraft.engines).c_str());
    ImGui::TextDisabled("Used in:");
    ImGui::SameLine();
    if (p.usedIn.empty())
        ImGui::TextDisabled("not yet");
    ImGui::BeginGroup();
    for (std::size_t i = 0; i < p.usedIn.size() && i < 3; ++i)
        ImGui::TextUnformatted(fmt::format("{} - {}", p.usedIn[i].aircraft, p.usedIn[i].last).c_str());
    ImGui::EndGroup();
    ImGui::Separator();

    // The mappings, a switch each (only the profile in use: the others are not loaded for editing).
    const float useH = ImGui::GetFrameHeightWithSpacing() * 2.0f + 4.0f;
    ImGui::BeginChild("##mappings", ImVec2(0.0f, -useH));
    bool changed = false;
    if (p.levers.empty())
        ui::ui_wrapped_text_cai(active ? "No levers yet: step 2, Add a lever." : "No levers yet.", &ui::theme::kTextDim);
    for (std::size_t l = 0; l < p.levers.size(); ++l) {
        const profile::Lever& lever = p.levers[l];
        for (std::size_t m = 0; m < lever.mappings.size(); ++m) {
            const profile::Mapping& mapping = lever.mappings[m];
            bool on = mapping.enabled;
            ImGui::PushID(static_cast<int>(l * 100 + m));
            if (ui::ui_switch_cai("##on", on, edit != nullptr) && edit) {
                edit->levers[l].mappings[m].enabled = on;
                changed = true;
            }
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            std::string engines;
            for (int e : mapping.engines)
                engines += fmt::format("{} ", e);
            const std::string text = fmt::format("{} > {} {}", lever.name, profile::KindName_cai(mapping.kind),
                                                 engines.empty() ? std::string("(no engines)") : engines);
            if (on)
                ImGui::TextUnformatted(text.c_str());
            else
                ImGui::TextDisabled("%s", text.c_str());
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    if (changed) {
        mCtx.profiles.MarkChanged_cai();
        mCtx.Say_cai("Changed: it works now; press Save on step 3 (Mappings) to keep it");
    }
    const float half = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai("All on", ImVec2(half, 0), edit && !p.levers.empty())) {
        edit->SetAllMappings_cai(true);
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    if (ui::ui_button_cai("All off", ImVec2(half, 0), edit && !p.levers.empty())) {
        edit->SetAllMappings_cai(false);
        mCtx.profiles.MarkChanged_cai();
    }
    // Activate profile on this aircraft.
    const bool inUse = active && mCtx.profiles.Confirmed_cai();
    const bool blocked = !active && mCtx.profiles.Changed_cai();
    if (inUse) {
        // Active: say so, and the next step one click away.
        const char* next = p.AttachedLevers_cai() == 0 ? "Add levers >" : "Mappings >";
        const float nextW = ImGui::CalcTextSize(next).x + ImGui::GetStyle().FramePadding.x * 2.0f + 8.0f;
        ui::ui_status_strip_cai(ICON_FA_CHECK "  Active", ui::theme::kSaved, ui::theme::kTextOnColor,
                                ImGui::GetContentRegionAvail().x - nextW - ImGui::GetStyle().ItemSpacing.x);
        ImGui::SameLine();
        if (ui::ui_color_button_cai(next, ImVec2(nextW, 0), ui::theme::kChanged))
            mCtx.show(p.AttachedLevers_cai() == 0 ? Page::Levers : Page::Mappings);
    } else if (ui::ui_color_button_cai(blocked ? "Save the profile in use first (step 3)" : "Activate profile on this aircraft",
                                       ImVec2(ImGui::GetContentRegionAvail().x, 0), ui::theme::kChanged, !blocked && !aircraft.acf.empty())) {
        std::string error;
        const std::string name = p.name;
        if (mCtx.profiles.Use_cai(mPicked, Utils::Today_cai(), error)) {
            mCtx.Say_cai(fmt::format("\"{}\" is active on {}", name, aircraft.name));
            mPicked = mCtx.profiles.ActiveIndex_cai();
        } else {
            mCtx.Say_cai(error, true);
        }
    }
}

// Starts typing a name.
void ProfilesPage::BeginName_cai(NameMode mode)
{
    mNameMode = mode;
    mFocusName = true;
    mConfirmDelete = false;
    std::string start;
    if (mode == NameMode::Duplicate && mPicked >= 0)
        start = mCtx.profiles.All_cai()[static_cast<std::size_t>(mPicked)].name + " copy";
    else if (mode == NameMode::Rename && mPicked >= 0)
        start = mCtx.profiles.All_cai()[static_cast<std::size_t>(mPicked)].name;
    std::snprintf(mName, sizeof(mName), "%s", start.c_str());
}

// Does what the name field was opened for.
void ProfilesPage::ApplyName_cai()
{
    const std::string name(Utils::Trim_cai(mName));
    std::string error;
    int index = -1;
    if (mNameMode == NameMode::New)
        index = mCtx.profiles.New_cai(name, error);
    else if (mNameMode == NameMode::Duplicate)
        index = mCtx.profiles.Duplicate_cai(mPicked, name, error);
    else if (mNameMode == NameMode::Rename && mCtx.profiles.Rename_cai(mPicked, name, error))
        index = mPicked;
    if (index < 0 && mNameMode != NameMode::Rename) {
        mCtx.Say_cai(error, true);
        return;
    }
    if (!error.empty()) {
        mCtx.Say_cai(error, true);
        return;
    }
    if (mNameMode == NameMode::Rename) {
        // Sorting may have moved it: find it by name.
        const auto& all = mCtx.profiles.All_cai();
        for (std::size_t i = 0; i < all.size(); ++i)
            if (all[i].name == name)
                index = static_cast<int>(i);
    }
    mPicked = index;
    mNameMode = NameMode::None;
    mCtx.Say_cai(fmt::format("Saved \"{}\"", name));
}

} // namespace sl::pages
