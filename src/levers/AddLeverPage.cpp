// smart_levers - step 2, Add a lever: move the physical lever, the axis that moves most is picked

#include "levers/AddLeverPage.h"

#include <algorithm>
#include <cstdio>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "SharedInfo.h"
#include "shared/engine/Axes.h"
#include "shared/log/Log.h"
#include "shared/profile/ProfileSet.h"
#include "shared/ui/Theme.h"
#include "shared/ui/Widgets.h"
#include "shared/util/Utils.h"

namespace sl::pages {

AddLeverPage::AddLeverPage(PageContext& context) : mCtx(context)
{
}

// Starts listening again.
void AddLeverPage::Restart_cai()
{
    mStart = true;
    mPicked = -1;
    mReversed = false;
    const profile::Profile* p = mCtx.profiles.Active_cai();
    const int number = p ? static_cast<int>(p->levers.size()) : 0;
    std::snprintf(mName, sizeof(mName), "Lever %c", static_cast<char>('A' + std::min(number, 25)));
}

// Draws the page.
void AddLeverPage::ui_draw_cai()
{
    profile::Profile* p = mCtx.profiles.Active_cai();
    if (!p) {
        ui::ui_wrapped_text_cai("First pick a profile and press \"Activate profile on this aircraft\" (step 1).", &ui::theme::kChangedText);
        if (ui::ui_button_cai("Go to step 1"))
            mCtx.show(Page::Profiles);
        return;
    }
    const std::vector<float>& values = mCtx.axes.Values_cai();
    if (mStart) {
        mLearner.Start_cai(values);
        mStart = false;
    } else {
        mLearner.Feed_cai(values);
    }
    const int learned = mLearner.Best_cai(info::kLearnMinMove);
    const int best = mPicked >= 0 ? mPicked : learned;
    const profile::Lever* taken = nullptr;                   // the lever that already has this axis
    for (const profile::Lever& lever : p->levers)
        if (best >= 0 && lever.axis == best)
            taken = &lever;
    const std::string name(Utils::Trim_cai(mName));
    const profile::Lever* sameName = nullptr;                // another lever with this name
    for (const profile::Lever& lever : p->levers)
        if (!name.empty() && Utils::Lower_cai(lever.name) == Utils::Lower_cai(name))
            sameName = &lever;

    ImGui::TextUnformatted(fmt::format("Add a lever to \"{}\": move the physical lever", p->name).c_str());
    ImGui::SameLine();
    ui::ui_help_marker_cai("Move the lever from one end to the other. The axis that moves most is picked; or click a row. "
                           "An axis bound to the throttle in X-Plane is fine: Smart Levers takes the throttles over.\n\n"
                           "An axis that is already a lever of this profile cannot be picked again: remove that lever "
                           "on step 3 first.\n\n\"Role\" is the number X-Plane uses for the axis's binding in its joystick "
                           "settings (0 or none = not bound).");
    // The status, and Listen again on the same line.
    std::string status;
    ImVec4 statusBg = ui::theme::kPopupBg, statusText = ui::theme::kText;
    if (best < 0) {
        status = ICON_FA_DOT_CIRCLE "  Listening... move the lever all the way";
    } else if (taken) {
        status = fmt::format(ICON_FA_EXCLAMATION_TRIANGLE "  Axis {} is already \"{}\": remove it on step 3 to map it again", best,
                             taken->name);
        statusBg = ui::theme::kChanged;
        statusText = ui::theme::kTextOnColor;
    } else {
        status = mPicked >= 0 ? fmt::format(ICON_FA_CHECK "  Picked: axis {} (you clicked it)", best)
                              : fmt::format(ICON_FA_CHECK "  Found and picked: axis {} (moved {:.0f} %)", best,
                                            mLearner.Moved_cai(best) * 100.0f);
        statusBg = ui::theme::kSaved;
        statusText = ui::theme::kTextOnColor;
    }
    const char* again = ICON_FA_REDO " Listen again";
    const float againW = ImGui::CalcTextSize(again).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    ui::ui_status_strip_cai(status, statusBg, statusText, ImGui::GetContentRegionAvail().x - againW - ImGui::GetStyle().ItemSpacing.x);
    ImGui::SameLine();
    if (ui::ui_button_cai(again, ImVec2(againW, 0)))
        Restart_cai();

    const float bottom = ImGui::GetFrameHeightWithSpacing() * 2.0f + 4.0f;
    ImGui::BeginChild("##axes", ImVec2(0.0f, -bottom), ImGuiChildFlags_Borders);
    ui_axes_cai(best);
    ImGui::EndChild();

    // Name, Reversed, the log button.
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Name");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(140.0f);
    ImGui::InputText("##leverName", mName, sizeof(mName));
    ImGui::SameLine();
    ImGui::Checkbox("Reversed", &mReversed);
    ImGui::SameLine();
    ui::ui_help_marker_cai("Tick it when the hardware reads backwards (forward gives smaller numbers). It applies to "
                           "everything this lever drives. To turn one output around, use Invert on step 3.");
    ImGui::SameLine();
    if (ui::ui_button_cai("Axes to log")) {
        mCtx.axes.WriteToLog_cai();
        mCtx.Say_cai("The axes are in smart_levers.log");
    }
    ImGui::SameLine();
    ui::ui_help_marker_cai("Writes every axis that is bound or not resting at 0 to smart_levers.log: its number, value, "
                           "X-Plane role number and X-Plane's reverse setting. Only for finding problems: send the log "
                           "when a lever is not found, or to help match the role numbers to X-Plane's names.");
    // The next step: add the lever and go on to its mapping.
    std::string why;
    if (best < 0)
        why = "Move a lever first";
    else if (taken)
        why = fmt::format("Axis {} is already \"{}\"", best, taken->name);
    else if (name.empty())
        why = "Give the lever a name";
    else if (sameName)
        why = fmt::format("\"{}\" is already a lever's name", sameName->name);
    const std::string use = best >= 0 ? fmt::format("Use axis {} and continue to mapping >", best)
                                      : std::string("Use axis and continue to mapping >");
    if (why.empty()) {
        if (ui::ui_color_button_cai(use.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0), ui::theme::kChanged))
            AddLever_cai(best);
    } else {
        ui::ui_button_cai(fmt::format("{}  ({})", use, why).c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0), false);
    }
}

// The table of axes.
void AddLeverPage::ui_axes_cai(int best)
{
    const profile::Profile* p = mCtx.profiles.Active_cai();
    const std::vector<float>& values = mCtx.axes.Values_cai();
    if (!mCtx.axes.Available_cai()) {
        ui::ui_wrapped_text_cai("X-Plane gives no joystick axes (sim/joystick/joystick_axis_values is missing).", &ui::theme::kErrorText);
        return;
    }
    if (!ImGui::BeginTable("##axisTable", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit))
        return;
    ImGui::TableSetupColumn("Axis");
    ImGui::TableSetupColumn("Role");
    ImGui::TableSetupColumn("Now", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("State");
    ImGui::TableHeadersRow();
    int shown = 0;
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
        const float value = values[static_cast<std::size_t>(i)];
        const int role = mCtx.axes.Assignment_cai(i);
        const float moved = mLearner.Moved_cai(i);
        if (role <= 0 && value == 0.0f && moved < 0.01f)
            continue;                                         // not bound, not moving: not a lever
        ++shown;
        ImGui::TableNextRow();
        ImGui::PushID(i);
        ImGui::TableSetColumnIndex(0);
        bool used = false;
        if (p)
            for (const profile::Lever& lever : p->levers)
                used = used || lever.axis == i;
        ImGui::BeginDisabled(used);
        if (ImGui::Selectable(fmt::format("{}", i).c_str(), i == best && !used, ImGuiSelectableFlags_SpanAllColumns))
            mPicked = i;
        ImGui::EndDisabled();
        ImGui::TableSetColumnIndex(1);
        if (role > 0)
            ImGui::TextUnformatted(fmt::format("role {}", role).c_str());
        else
            ImGui::TextDisabled("none");
        ImGui::TableSetColumnIndex(2);
        ui::ui_bar_cai(value, 0.0f, i == best ? ui::theme::kSaved : ui::theme::kButton);
        ImGui::TableSetColumnIndex(3);
        std::string usedBy;
        if (p)
            for (const profile::Lever& lever : p->levers)
                if (lever.axis == i)
                    usedBy = lever.name;
        if (!usedBy.empty())
            ImGui::TextDisabled("already: %s", usedBy.c_str());
        else if (i == best)
            ImGui::TextColored(ui::theme::kSavedText, "%s", ICON_FA_CHECK " picked");
        else if (moved >= 0.02f)
            ImGui::TextUnformatted(fmt::format("moved {:.0f} %", moved * 100.0f).c_str());
        else
            ImGui::TextDisabled("%.2f", value);
        ImGui::PopID();
    }
    ImGui::EndTable();
    if (shown == 0)
        ui::ui_wrapped_text_cai("No axis is bound or moving yet. Move the lever.", &ui::theme::kTextDim);
}

// Adds the lever and opens Mappings.
void AddLeverPage::AddLever_cai(int axis)
{
    profile::Profile* p = mCtx.profiles.Active_cai();
    if (!p)
        return;
    profile::Lever& lever = p->AddLever_cai(std::string(Utils::Trim_cai(mName)), axis);
    lever.reversed = mReversed;
    lever.deadZone = info::kDefaultDeadZone;
    lever.mappings.push_back(profile::Mapping{});           // a throttle, no engines yet: picked on step 3
    mCtx.profiles.MarkChanged_cai();
    mCtx.selectedLever = lever.id;
    LOG_INFO("lever {} \"{}\" added on axis {} (X-Plane role {})", lever.id, lever.name, axis, mCtx.axes.Assignment_cai(axis));
    mCtx.Say_cai(fmt::format("{} added: pick its engines, then Save", lever.name));
    mCtx.show(Page::Mappings);
}

} // namespace sl::pages
