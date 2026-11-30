// smart_levers - step 5, Events: X-Plane commands fired at a zone of a lever's travel

#include "events/EventsPage.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"
#include "extensions/TimedTooltip/imgui_tooltip_ext.h"
#include "XPLMProcessing.h"
#include "XPLMUtilities.h"

#include "Globals.h"
#include "shared/engine/Axes.h"
#include "shared/engine/ThrottleWriter.h"
#include "shared/events/EventLogic.h"
#include "shared/levers/LeverMath.h"
#include "shared/log/Log.h"
#include "shared/profile/ProfileSet.h"
#include "shared/ui/Fonts.h"
#include "shared/ui/Theme.h"
#include "shared/ui/Widgets.h"
#include "shared/util/Utils.h"

namespace sl::pages {

namespace {

// The badge colours, by the event's number on its lever (the number is shown too: not colour alone).
ImVec4 BadgeColor_cai(int number)
{
    static const ImVec4 kColors[] = {
        {0.851f, 0.451f, 0.102f, 1.0f},   // orange
        {0.541f, 0.435f, 0.816f, 1.0f},   // purple
        {0.114f, 0.620f, 0.459f, 1.0f},   // teal
        {0.216f, 0.541f, 0.867f, 1.0f},   // blue
        {0.831f, 0.325f, 0.494f, 1.0f},   // pink
    };
    return kColors[static_cast<std::size_t>(number - 1) % (sizeof(kColors) / sizeof(kColors[0]))];
}

// "back", "fwd", "either".
const char* DirectionWord_cai(profile::Direction d)
{
    return d == profile::Direction::Forward ? "forward" : d == profile::Direction::Backward ? "back" : "either";
}

// "once", "repeat 0.5 s", "hold".
std::string ModeName_cai(const profile::Event& e)
{
    if (e.mode == profile::FireMode::Repeat)
        return fmt::format("repeat {:.1f} s", e.repeatS);
    return e.mode == profile::FireMode::Hold ? "hold" : "once";
}

// "0-3 %".
std::string ZoneText_cai(const profile::Event& e)
{
    return fmt::format("{:.0f}-{:.0f} %", events::ZoneLow_cai(e) * 100.0f, events::ZoneHigh_cai(e) * 100.0f);
}

// A small round badge with `number`, at `centre`.
void DrawBadge_cai(ImDrawList* draw, const ImVec2& centre, float r, int number, bool picked)
{
    draw->AddCircleFilled(centre, r, ImGui::GetColorU32(BadgeColor_cai(number)));
    if (picked)
        draw->AddCircle(centre, r + 1.5f, ImGui::GetColorU32(ui::theme::kTextOnColor), 0, 2.0f);
    const std::string text = std::to_string(number);
    const float fs = ImGui::GetFontSize() * 0.8f;
    const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(fs, 1000.0f, 0.0f, text.c_str());
    draw->AddText(ImGui::GetFont(), fs, ImVec2(centre.x - ts.x * 0.5f, centre.y - ts.y * 0.5f), ImGui::GetColorU32(ui::theme::kTextOnColor),
                  text.c_str());
}

// A choice button: filled when chosen.
bool Choice_cai(const char* label, bool chosen)
{
    return ui::ui_color_button_cai(label, ImVec2(0, 0), chosen ? ui::theme::kButton : ui::theme::kButtonOff);
}

} // namespace

EventsPage::EventsPage(PageContext& context) : mCtx(context)
{
}

// The events of `leverId`.
std::vector<int> EventsPage::EventsOf_cai(const profile::Profile& p, const std::string& leverId)
{
    std::vector<int> found;
    for (int i = 0; i < static_cast<int>(p.events.size()); ++i)
        if (p.events[static_cast<std::size_t>(i)].lever == leverId)
            found.push_back(i);
    return found;
}

// Draws the page.
void EventsPage::ui_draw_cai()
{
    profile::Profile* p = mCtx.profiles.Active_cai();
    if (!p) {
        ui::ui_wrapped_text_cai("First pick a profile and press Update (step 1).", &ui::theme::kChangedText);
        return;
    }
    if (!mCommandsTried) {                                 // X-Plane's Commands.txt, once
        mCommandsTried = true;
        const auto file = Globals::get_cai().xplaneFolder / "Resources" / "plugins" / "Commands.txt";
        mCommandsLoaded = mCommands.Load_cai(file);
        if (mCommandsLoaded)
            LOG_INFO("commands: {} read from {}", mCommands.All_cai().size(), file.string());
        else
            LOG_WARN("commands: {} cannot be read - the command tree is empty; type a command's name", file.string());
    }
    if (!p->FindLever_cai(mLever))
        mLever = p->levers.empty() ? std::string() : p->levers.front().id;
    if (mPicked >= static_cast<int>(p->events.size()) || (mPicked >= 0 && p->events[static_cast<std::size_t>(mPicked)].lever != mLever))
        mPicked = -1;
    if (mConfirmDelete && ImGui::GetTime() > mConfirmUntil)
        mConfirmDelete = false;
    ui::ui_profile_line_cai(p->name, "Fire a command when a lever enters a zone of its travel.");
    const float leftW = std::max(ui::Px_cai(130.0f), ImGui::GetContentRegionAvail().x * 0.24f);
    ImGui::BeginChild("##eventsLeft", ImVec2(leftW, 0.0f), ImGuiChildFlags_Borders);
    ui_levers_cai(*p);
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##eventsRight", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    const profile::Lever* lever = p->FindLever_cai(mLever);
    if (!lever) {
        ui::ui_wrapped_text_cai("No levers yet: add them on step 2, Levers.", &ui::theme::kTextDim);
        ImGui::EndChild();
        return;
    }
    const std::vector<int> events = EventsOf_cai(*p, lever->id);
    ui_zone_bar_cai(*p, *lever, events);
    const float barH = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    ImGui::BeginChild("##eventsBody", ImVec2(0.0f, -barH));
    profile::Event* picked = mPicked >= 0 ? &p->events[static_cast<std::size_t>(mPicked)] : nullptr;
    if (mBrowsing && picked) {
        ui_command_line_cai(*p, *picked);
        ui_browser_cai(*p, *picked);
    } else {
        mBrowsing = false;
        ui_list_cai(*p, *lever, events);
        picked = mPicked >= 0 ? &p->events[static_cast<std::size_t>(mPicked)] : nullptr;   // the list may add or delete
        if (picked) {
            ImGui::Separator();
            ui_editor_cai(*p, *picked, *lever);
            ui_command_line_cai(*p, *picked);
        }
    }
    ImGui::EndChild();
    ui_save_bar_cai(*p);
    ImGui::EndChild();
}

// The levers list.
void EventsPage::ui_levers_cai(profile::Profile& p)
{
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Levers");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("Pick a lever to see and edit its events. A lever with no axis keeps its events, but they do not "
                           "fire until it has an axis again (step 2).");
    for (const profile::Lever& lever : p.levers) {
        ImGui::PushID(lever.id.c_str());
        fonts::PushRole_cai(fonts::Role::Tree);
        if (ImGui::Selectable(lever.name.c_str(), lever.id == mLever)) {
            if (mLever != lever.id)
                mPicked = -1;
            mLever = lever.id;
            mBrowsing = false;
        }
        fonts::PopRole_cai();
        const std::size_t count = EventsOf_cai(p, lever.id).size();
        if (lever.axis < 0)
            ImGui::TextColored(ui::theme::kChangedText, "  no axis");
        else if (count == 0)
            ImGui::TextDisabled("  no events");
        else
            ImGui::TextDisabled("  %zu event%s", count, count == 1 ? "" : "s");
        ImGui::PopID();
    }
}

// The lever's travel: zones, badges above, centres below, the live position.
void EventsPage::ui_zone_bar_cai(const profile::Profile& p, const profile::Lever& lever, const std::vector<int>& events)
{
    (void)p;
    const float textH = ImGui::GetFontSize();
    const float badgeR = textH * 0.55f;
    const float badgeRow = badgeR * 2.0f + 3.0f, barH = textH + 2.0f, tickRow = textH + 3.0f;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(w, badgeRow + barH + tickRow));
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 bar0(at.x + badgeR, at.y + badgeRow);                 // the bar starts after half a badge: the 0 % badge fits
    const float barW = w - badgeR * 2.0f;
    const ImVec2 bar1(bar0.x + barW, bar0.y + barH);
    draw->AddRectFilled(bar0, bar1, ImGui::GetColorU32(ui::theme::kInputBg), 2.0f);
    // The zones, then badges (moved right when they would cover each other) and the centres' ticks.
    struct Mark { float x; int number; int index; };
    std::vector<Mark> marks;
    for (std::size_t k = 0; k < events.size(); ++k) {
        const profile::Event& e = p.events[static_cast<std::size_t>(events[k])];
        const bool picked = events[k] == mPicked;
        ImVec4 c = BadgeColor_cai(static_cast<int>(k) + 1);
        c.w = !e.enabled ? 0.25f : picked ? 0.95f : 0.6f;
        const float x0 = bar0.x + barW * events::ZoneLow_cai(e), x1 = bar0.x + barW * events::ZoneHigh_cai(e);
        draw->AddRectFilled(ImVec2(x0, bar0.y), ImVec2(std::max(x1, x0 + 2.0f), bar1.y), ImGui::GetColorU32(c));
        marks.push_back({bar0.x + barW * std::clamp(e.centre, 0.0f, 1.0f), static_cast<int>(k) + 1, events[k]});
    }
    std::sort(marks.begin(), marks.end(), [](const Mark& a, const Mark& b) { return a.x < b.x; });
    float badgeEnd = -1e9f, labelEnd = -1e9f;
    for (const Mark& m : marks) {
        const float bx = std::max(m.x, badgeEnd + badgeR + 2.0f);
        DrawBadge_cai(draw, ImVec2(bx, at.y + badgeR), badgeR, m.number, m.index == mPicked);
        badgeEnd = bx + badgeR;
        draw->AddLine(ImVec2(m.x, bar1.y), ImVec2(m.x, bar1.y + 4.0f), ImGui::GetColorU32(ui::theme::kTextDim), 1.5f);
        const std::string label = fmt::format("{:.0f} %", (m.x - bar0.x) / barW * 100.0f);
        const float lw = ImGui::CalcTextSize(label.c_str()).x;
        const float lx = std::clamp(m.x - lw * 0.5f, at.x, at.x + w - lw);
        if (lx > labelEnd + 4.0f) {                          // close centres share one label
            draw->AddText(ImVec2(lx, bar1.y + 3.0f), ImGui::GetColorU32(ui::theme::kTextDim), label.c_str());
            labelEnd = lx + lw;
        }
    }
    // The live position.
    if (lever.axis >= 0) {
        const std::vector<float>& axes = mCtx.axes.Values_cai();
        const float raw = lever.axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever.axis)] : 0.0f;
        const float pos = levers::LeverPosition_cai(lever, raw);
        const float x = bar0.x + barW * pos;
        draw->AddLine(ImVec2(x, bar0.y - 2.0f), ImVec2(x, bar1.y + 2.0f), ImGui::GetColorU32(ui::theme::kText), 2.0f);
        const std::string text = fmt::format("{:.0f} %", pos * 100.0f);
        const float tw = ImGui::CalcTextSize(text.c_str()).x;
        draw->AddText(ImVec2(x + tw + 6.0f < bar1.x ? x + 4.0f : x - tw - 4.0f, bar0.y + 1.0f), ImGui::GetColorU32(ui::theme::kText),
                      text.c_str());
    }
}

// The lever's events, one row each; + New event and Delete under them.
void EventsPage::ui_list_cai(profile::Profile& p, const profile::Lever& lever, const std::vector<int>& events)
{
    const float rowH = ImGui::GetFrameHeight();
    const float listH = std::min(static_cast<float>(std::max<std::size_t>(events.size(), 1)), 3.0f) * (rowH + 2.0f) + 6.0f;
    ImGui::BeginChild("##eventList", ImVec2(0.0f, listH), ImGuiChildFlags_Borders);
    if (events.empty())
        ImGui::TextDisabled("No events on %s yet: + New event.", lever.name.c_str());
    for (std::size_t k = 0; k < events.size(); ++k) {
        const int index = events[k];
        profile::Event& e = p.events[static_cast<std::size_t>(index)];
        ImGui::PushID(index);
        const ImVec2 start = ImGui::GetCursorPos();
        if (ImGui::Selectable("##row", index == mPicked, ImGuiSelectableFlags_AllowOverlap, ImVec2(0.0f, rowH)))
            mPicked = index;
        ImGui::SetCursorPos(start);
        // The number, as on the bar.
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const float r = ImGui::GetFontSize() * 0.55f;
        DrawBadge_cai(ImGui::GetWindowDrawList(), ImVec2(at.x + r, at.y + rowH * 0.5f), r, static_cast<int>(k) + 1, false);
        ImGui::Dummy(ImVec2(r * 2.0f, rowH));
        ImGui::SameLine();
        if (ui::ui_switch_cai("##on", e.enabled))
            mCtx.profiles.MarkChanged_cai();
        ImGui::TimedTooltip::Text("%s", e.enabled ? "On: this event fires." : "Off: kept, but does not fire.");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        const ImVec4* ink = !e.enabled || lever.axis < 0 ? &ui::theme::kTextDim : &ui::theme::kText;
        ImGui::TextColored(*ink, "%s", ZoneText_cai(e).c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("%s - %s", DirectionWord_cai(e.direction), ModeName_cai(e).c_str());
        ImGui::SameLine();
        // The command, and whether X-Plane knows it; a dot while it has just fired.
        const bool known = mCtx.throttles.Events_cai().Find_cai(e.command) != nullptr;
        const double fired = mCtx.throttles.Events_cai().LastFired_cai(static_cast<std::size_t>(index));
        const bool flash = fired >= 0.0 && XPLMGetElapsedTime() - fired < 0.6;
        const float markW = ImGui::CalcTextSize(ICON_FA_CIRCLE " " ICON_FA_TIMES).x + 6.0f;
        ui::ui_text_ellipsis_cai(e.command.empty() ? std::string("(no command)") : e.command,
                                 std::max(20.0f, ImGui::GetContentRegionAvail().x - markW), e.command.empty() ? &ui::theme::kChangedText : ink);
        ImGui::SameLine();
        if (lever.axis < 0)
            ImGui::TextColored(ui::theme::kChangedText, ICON_FA_UNLINK);
        else if (e.command.empty() || !known)
            ImGui::TextColored(ui::theme::kErrorText, ICON_FA_TIMES);
        else
            ImGui::TextColored(ui::theme::kSavedText, flash ? ICON_FA_CIRCLE : ICON_FA_CHECK);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", lever.axis < 0 ? "The lever has no axis: this event does not fire."
                                    : e.command.empty() ? "Pick a command."
                                    : !known ? "X-Plane does not know this command (now)."
                                             : "X-Plane knows this command. A dot shows when it fires.");
        ImGui::PopID();
    }
    ImGui::EndChild();
    // + New event, Delete.
    if (ui::ui_color_button_cai(ICON_FA_PLUS " New event", ImVec2(0, 0), ui::theme::kSaved)) {
        profile::Event e;
        e.lever = lever.id;
        e.centre = 0.5f;
        e.width = 0.02f;
        p.events.push_back(e);
        mPicked = static_cast<int>(p.events.size()) - 1;
        mCommandFor = -2;
        mBrowsing = true;                                  // the next thing to do: pick its command
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    const bool canDelete = mPicked >= 0;
    if (ui::ui_color_button_cai(mConfirmDelete ? ICON_FA_CHECK " Sure?" : ICON_FA_TRASH " Delete", ImVec2(0, 0),
                                mConfirmDelete ? ui::theme::kError : ui::theme::kButtonOff, canDelete)) {
        if (!mConfirmDelete) {
            mConfirmDelete = true;
            mConfirmUntil = ImGui::GetTime() + 3.0;
        } else {
            p.events.erase(p.events.begin() + mPicked);
            mPicked = -1;
            mConfirmDelete = false;
            mCtx.profiles.MarkChanged_cai();
            mCtx.Say_cai("Event deleted");
        }
    }
    ImGui::TimedTooltip::Text("%s", canDelete ? "Delete the picked event (click twice)." : "Pick an event first.");
}

// The picked event's zone, direction, mode.
void EventsPage::ui_editor_cai(profile::Profile& p, profile::Event& event, const profile::Lever& lever)
{
    (void)p;
    bool changed = false;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 1.0f));
    // Zone: centre +- width, in percent.
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Zone");
    ImGui::SameLine();
    float centre = event.centre * 100.0f, width = event.width * 100.0f;
    ImGui::SetNextItemWidth(ui::Px_cai(58.0f));
    if (ImGui::InputFloat("##centre", &centre, 0.0f, 0.0f, "%.1f %%")) {
        event.centre = std::clamp(centre, 0.0f, 100.0f) / 100.0f;
        changed = true;
    }
    ImGui::SameLine();
    ImGui::TextUnformatted("+-");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ui::Px_cai(52.0f));
    if (ImGui::InputFloat("##width", &width, 0.0f, 0.0f, "%.1f %%")) {
        event.width = std::clamp(width, 0.1f, 50.0f) / 100.0f;
        changed = true;
    }
    ImGui::SameLine(0.0f, 0.0f);
    ui::ui_help_marker_cai("The zone is the centre +- the width, in percent of the lever's travel (after Reversed and the dead "
                           "zones). The event fires when the lever enters it. Set from lever: the lever's position now "
                           "becomes the centre.");
    ImGui::SameLine();
    if (ui::ui_button_cai("Set from lever", ImVec2(0, 0), lever.axis >= 0)) {
        const std::vector<float>& axes = mCtx.axes.Values_cai();
        const float raw = lever.axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever.axis)] : 0.0f;
        event.centre = levers::LeverPosition_cai(lever, raw);
        changed = true;
    }
    // Direction.
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Direction");
    ImGui::SameLine();
    const profile::Direction dirs[] = {profile::Direction::Backward, profile::Direction::Forward, profile::Direction::Either};
    const char* dirNames[] = {"Back", "Forward", "Either"};
    for (int d = 0; d < 3; ++d) {
        ImGui::PushID(d);
        if (Choice_cai(dirNames[d], event.direction == dirs[d])) {
            event.direction = dirs[d];
            changed = true;
        }
        ImGui::PopID();
        ImGui::SameLine(0.0f, 2.0f);
    }
    ImGui::SameLine(0.0f, 0.0f);
    ui::ui_help_marker_cai("Back: the lever enters the zone coming from above it (pulled back). Forward: coming from below "
                           "(pushed). Either: both. A zone at an end of the travel can only be entered from one side.");
    if (events::ZoneUnreachable_cai(event)) {
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE " can't be entered %s",
                           event.direction == profile::Direction::Forward ? "forward" : "back");
    }
    // Mode.
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Mode");
    ImGui::SameLine();
    const profile::FireMode modes[] = {profile::FireMode::Once, profile::FireMode::Repeat, profile::FireMode::Hold};
    const char* modeNames[] = {"Once", "Repeat", "Hold"};
    for (int m = 0; m < 3; ++m) {
        ImGui::PushID(10 + m);
        if (Choice_cai(modeNames[m], event.mode == modes[m])) {
            event.mode = modes[m];
            changed = true;
        }
        ImGui::PopID();
        ImGui::SameLine(0.0f, 2.0f);
    }
    ImGui::SameLine(0.0f, 0.0f);
    ui::ui_help_marker_cai("Once: the command runs once when the lever enters the zone.\n"
                           "Repeat: once on entry, then every N seconds while the lever stays inside.\n"
                           "Hold: the command is held while the lever is inside (X-Plane's \"hold\" commands), and let go when "
                           "it leaves - also on Pause, or when the event is switched off.");
    if (event.mode == profile::FireMode::Repeat) {
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("every");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ui::Px_cai(52.0f));
        float every = event.repeatS;
        if (ImGui::InputFloat("##every", &every, 0.0f, 0.0f, "%.1f s")) {
            event.repeatS = std::clamp(every, 0.05f, 60.0f);
            changed = true;
        }
    }
    ImGui::PopStyleVar();
    if (changed)
        mCtx.profiles.MarkChanged_cai();
}

// The command line.
void EventsPage::ui_command_line_cai(profile::Profile& p, profile::Event& event)
{
    if (mCommandFor != mPicked) {
        std::snprintf(mCommand, sizeof(mCommand), "%s", event.command.c_str());
        mCommandFor = mPicked;
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(mBrowsing ? "Find" : "Command");
    ImGui::SameLine();
    const ImGuiStyle& style = ImGui::GetStyle();
    const char* browse = mBrowsing ? ICON_FA_TIMES " Close" : ICON_FA_SEARCH " Browse";
    const float buttonsW = ImGui::CalcTextSize(ICON_FA_SEARCH " Browse").x + ImGui::CalcTextSize(ICON_FA_PLAY " Test").x +
                           style.FramePadding.x * 4.0f + style.ItemSpacing.x * 3.0f + ImGui::GetFontSize();
    ImGui::SetNextItemWidth(std::max(ui::Px_cai(80.0f), ImGui::GetContentRegionAvail().x - buttonsW));
    const bool edited = ImGui::InputTextWithHint("##command", mBrowsing ? "words of the command, e.g. reverse toggle" : "sim/...",
                                                 mCommand, sizeof(mCommand));
    if (edited && !mBrowsing) {                            // typed in place: the command itself
        event.command = std::string(Utils::Trim_cai(mCommand));
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    const bool known = mCtx.throttles.Events_cai().Find_cai(event.command) != nullptr;
    if (known)
        ImGui::TextColored(ui::theme::kSavedText, ICON_FA_CHECK);
    else
        ImGui::TextColored(ui::theme::kErrorText, ICON_FA_TIMES);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", known ? fmt::format("X-Plane knows {}", event.command).c_str()
                                      : event.command.empty() ? "No command yet" : "X-Plane does not know this command (now)");
    ImGui::SameLine();
    if (ui::ui_button_cai(browse)) {
        mBrowsing = !mBrowsing;
        // Browse starts with the filter empty; Close puts the command back in the field.
        std::snprintf(mCommand, sizeof(mCommand), "%s", mBrowsing ? "" : event.command.c_str());
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai(ICON_FA_PLAY " Test", ImVec2(0, 0), ui::theme::kSaved, known)) {
        XPLMCommandOnce(mCtx.throttles.Events_cai().Find_cai(event.command));
        mCtx.Say_cai(fmt::format("Test: {} sent once", event.command));
    }
    ImGui::TimedTooltip::Text("%s", "Run the command once now, to see what it does.");
    (void)p;
}

// The command tree.
void EventsPage::ui_browser_cai(profile::Profile& p, profile::Event& event)
{
    ImGui::BeginChild("##commandTree", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    const std::string filter(Utils::Trim_cai(mCommand));
    const std::vector<std::string> words = events::CommandList::Words_cai(filter);
    // A full name typed that X-Plane knows (an aircraft's own command): one click to use it.
    if (filter.find('/') != std::string::npos && filter.find(' ') == std::string::npos
        && mCtx.throttles.Events_cai().Find_cai(filter) != nullptr && filter != event.command) {
        if (ImGui::Selectable(fmt::format(ICON_FA_CHECK " use {} (typed)", filter).c_str()))
            UseCommand_cai(event, filter);
    }
    // The commands this profile uses already.
    std::vector<std::string> used;
    for (const profile::Event& e : p.events)
        if (!e.command.empty() && std::find(used.begin(), used.end(), e.command) == used.end())
            used.push_back(e.command);
    if (!used.empty()) {
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        if (ImGui::TreeNode("In this profile")) {
            for (const std::string& name : used)
                if (ImGui::Selectable(name.c_str(), name == event.command))
                    UseCommand_cai(event, name);
            ImGui::TreePop();
        }
    }
    if (!mCommandsLoaded) {
        ui::ui_wrapped_text_cai("X-Plane's Commands.txt could not be read (see the log): type the command's full name above.",
                                &ui::theme::kChangedText);
    } else {
        const events::CommandNode tree = mCommands.Tree_cai(filter);
        if (tree.children.empty())
            ImGui::TextDisabled("No command matches \"%s\".", filter.c_str());
        for (const events::CommandNode& child : tree.children)
            ui_tree_node_cai(child, event, !words.empty(), words);
    }
    ImGui::EndChild();
}

// One folder or command of the tree; `open`: folders open (a filter is set).
void EventsPage::ui_tree_node_cai(const events::CommandNode& node, profile::Event& event, bool open,
                                  const std::vector<std::string>& words)
{
    if (node.command < 0) {
        if (open)
            ImGui::SetNextItemOpen(true);
        if (ImGui::TreeNode(node.label.c_str())) {
            for (const events::CommandNode& child : node.children)
                ui_tree_node_cai(child, event, open, words);
            ImGui::TreePop();
        }
        return;
    }
    const events::CommandInfo& info = mCommands.All_cai()[static_cast<std::size_t>(node.command)];
    ImGui::PushID(node.command);
    const ImVec2 start = ImGui::GetCursorPos();
    if (ImGui::Selectable("##cmd", info.name == event.command, ImGuiSelectableFlags_AllowOverlap))
        UseCommand_cai(event, info.name);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", info.name.c_str());
    ImGui::SetCursorPos(start);
    // The label, the parts that match the filter in bold.
    std::string lower = node.label;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::vector<bool> bold(lower.size(), false);
    for (const std::string& w : words)
        for (std::size_t at = lower.find(w); !w.empty() && at != std::string::npos; at = lower.find(w, at + 1))
            std::fill(bold.begin() + static_cast<long>(at), bold.begin() + static_cast<long>(std::min(lower.size(), at + w.size())), true);
    std::size_t i = 0;
    while (i < lower.size()) {
        std::size_t j = i;
        while (j < lower.size() && bold[j] == bold[i])
            ++j;
        if (i > 0)
            ImGui::SameLine(0.0f, 0.0f);
        if (bold[i])
            fonts::PushRole_cai(fonts::Role::Bold);
        ImGui::TextUnformatted(node.label.c_str() + i, node.label.c_str() + j);
        if (bold[i])
            fonts::PopRole_cai();
        i = j;
    }
    if (!info.description.empty()) {
        ImGui::SameLine();
        ui::ui_text_ellipsis_cai(info.description, std::max(20.0f, ImGui::GetContentRegionAvail().x), &ui::theme::kTextDim);
    }
    ImGui::PopID();
}

// Sets `event`'s command.
void EventsPage::UseCommand_cai(profile::Event& event, const std::string& name)
{
    event.command = name;
    mCtx.profiles.MarkChanged_cai();
    mBrowsing = false;
    std::snprintf(mCommand, sizeof(mCommand), "%s", name.c_str());
    mCtx.Say_cai(fmt::format("Command: {}", name));
}

// Revert / Save.
void EventsPage::ui_save_bar_cai(profile::Profile& p)
{
    const bool changed = mCtx.profiles.Changed_cai();
    const float half = ui::ui_fill_width_cai(2);
    if (ui::ui_button_cai("Revert", ImVec2(half, 0), changed)) {
        std::string error;
        if (mCtx.profiles.RevertActive_cai(error))
            mCtx.Say_cai("Changes dropped");
        else
            mCtx.Say_cai(error, true);
        mPicked = -1;
        mCommandFor = -2;
        mBrowsing = false;
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai(changed ? "Save profile" : ICON_FA_CHECK " Saved", ImVec2(half, 0),
                                changed ? ui::theme::kChanged : ui::theme::kSaved, changed)) {
        std::string error;
        if (mCtx.profiles.SaveActive_cai(error))
            mCtx.Say_cai(fmt::format("Saved \"{}\"", p.name));
        else
            mCtx.Say_cai(error, true);
    }
}

} // namespace sl::pages
