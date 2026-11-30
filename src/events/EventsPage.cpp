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

constexpr const char* kPlaceholder = "sim/none/none";   // a valid "no command yet": never run, not "done"

// The badge colours, one per slot 1..6 (the number is shown too: not colour alone); grey for no slot.
ImVec4 BadgeColor_cai(int slot)
{
    static const ImVec4 kColors[profile::kMaxEventsPerLever] = {
        {0.851f, 0.451f, 0.102f, 1.0f},   // 1 orange
        {0.541f, 0.435f, 0.816f, 1.0f},   // 2 purple
        {0.114f, 0.620f, 0.459f, 1.0f},   // 3 teal
        {0.216f, 0.541f, 0.867f, 1.0f},   // 4 blue
        {0.831f, 0.325f, 0.494f, 1.0f},   // 5 pink
        {0.388f, 0.600f, 0.133f, 1.0f},   // 6 green
    };
    return slot >= 1 && slot <= profile::kMaxEventsPerLever ? kColors[slot - 1] : ImVec4{0.5f, 0.52f, 0.58f, 1.0f};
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
void DrawBadge_cai(ImDrawList* draw, const ImVec2& centre, float r, int number, bool picked, bool off = false)
{
    // Off: a faded ring with a faded number (a shape cue too, not only a paler colour).
    ImVec4 c = BadgeColor_cai(number);
    if (off) {
        c.w = 0.35f;
        draw->AddCircleFilled(centre, r, ImGui::GetColorU32(ImVec4(c.x, c.y, c.z, 0.12f)));
        draw->AddCircle(centre, r - 0.75f, ImGui::GetColorU32(c), 0, 1.5f);
    } else {
        draw->AddCircleFilled(centre, r, ImGui::GetColorU32(c));
    }
    if (picked)
        draw->AddCircle(centre, r + 1.5f, ImGui::GetColorU32(ui::theme::kTextOnColor), 0, 2.0f);
    const std::string text = number > 0 ? std::to_string(number) : std::string("?");
    const float fs = ImGui::GetFontSize() * 0.8f;
    const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(fs, 1000.0f, 0.0f, text.c_str());
    draw->AddText(ImGui::GetFont(), fs, ImVec2(centre.x - ts.x * 0.5f, centre.y - ts.y * 0.5f),
                  ImGui::GetColorU32(off ? ImVec4(0.45f, 0.47f, 0.53f, 0.8f) : ui::theme::kTextOnColor), text.c_str());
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
    if (mPicked >= 0 && !ui_title_cai(*p, *lever, events)) {   // deleted: draw again next frame
        ImGui::EndChild();
        return;
    }
    ui_zone_bar_cai(*p, *lever, events);
    const float barH = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    ImGui::BeginChild("##eventsBody", ImVec2(0.0f, -barH));
    profile::Event* picked = mPicked >= 0 ? &p->events[static_cast<std::size_t>(mPicked)] : nullptr;
    if (!picked) {
        mBrowsing = false;
        ui::ui_wrapped_text_cai(events.empty() ? fmt::format("{} has no events yet. Move it where the event should fire, then "
                                                             "+ New event (under the list): it is made at that position.",
                                                             lever->name)
                                               : std::string("Pick an event in the list on the left, or + New event: it is made "
                                                             "at the lever's position now."),
                                &ui::theme::kTextDim);
    } else if (mBrowsing) {
        ui_command_line_cai(*p, *picked);
        ui_browser_cai(*p, *picked);
    } else {
        ui_editor_cai(*p, *picked, *lever);
        ui_command_line_cai(*p, *picked);
    }
    ImGui::EndChild();
    ui_save_bar_cai(*p);
    ImGui::EndChild();
}

// The levers, each with its events under it (open); + New event for the picked lever.
void EventsPage::ui_levers_cai(profile::Profile& p)
{
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Levers");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("Each lever with its events under it. Click a lever to see its zones, an event to edit it. "
                           "+ New event adds one to the picked lever, at its position now.\n\n"
                           "A lever with no axis keeps its events, but they do not fire until it has an axis again (step 2).");
    const float newH = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    ImGui::BeginChild("##eventTree", ImVec2(0.0f, -newH));
    const float r = ImGui::GetFontSize() * 0.5f;
    for (const profile::Lever& lever : p.levers) {
        ImGui::PushID(lever.id.c_str());
        fonts::PushRole_cai(fonts::Role::Tree);
        if (ImGui::Selectable(lever.name.c_str(), lever.id == mLever && mPicked < 0)) {
            mLever = lever.id;
            mPicked = -1;
            mBrowsing = false;
        }
        fonts::PopRole_cai();
        const std::vector<int> events = EventsOf_cai(p, lever.id);
        if (lever.axis < 0)
            ImGui::TextColored(ui::theme::kChangedText, "  no axis");
        else if (events.empty())
            ImGui::TextDisabled("  no events");
        // Its events: the number (as on the bar), the centre, the direction, the command.
        for (std::size_t k = 0; k < events.size(); ++k) {
            const int index = events[k];
            const profile::Event& e = p.events[static_cast<std::size_t>(index)];
            ImGui::PushID(index);
            const ImVec2 start = ImGui::GetCursorPos();
            if (ImGui::Selectable("##event", index == mPicked, ImGuiSelectableFlags_AllowOverlap)) {
                if (mPicked != index)
                    mBrowsing = false;
                mLever = lever.id;
                mPicked = index;
            }
            const bool hovered = ImGui::IsItemHovered();
            ImGui::SetCursorPos(ImVec2(start.x + ImGui::GetFontSize(), start.y));
            const ImVec2 at = ImGui::GetCursorScreenPos();
            DrawBadge_cai(ImGui::GetWindowDrawList(), ImVec2(at.x + r, at.y + ImGui::GetTextLineHeight() * 0.5f), r, e.slot, false,
                          !e.enabled || lever.axis < 0);
            ImGui::Dummy(ImVec2(r * 2.0f, ImGui::GetTextLineHeight()));
            ImGui::SameLine();
            const bool placeholder = e.command.empty() || e.command == kPlaceholder;
            const bool known = !placeholder && mCtx.throttles.Events_cai().Find_cai(e.command) != nullptr;
            const double fired = mCtx.throttles.Events_cai().LastFired_cai(static_cast<std::size_t>(index));
            const bool flash = fired >= 0.0 && XPLMGetElapsedTime() - fired < 0.6;
            const ImVec4 kFaded = {0.50f, 0.52f, 0.58f, 1.0f};   // off: lighter than the dim text
            ImGui::TextColored(e.enabled && lever.axis >= 0 ? ui::theme::kText : kFaded, "Event %d", e.slot);
            ImGui::SameLine();
            // The state: no axis, a placeholder, unknown, known (a dot while it fires).
            if (lever.axis < 0)
                ImGui::TextColored(ui::theme::kChangedText, ICON_FA_UNLINK);
            else if (placeholder)
                ImGui::TextDisabled("-");
            else if (!known)
                ImGui::TextColored(ui::theme::kErrorText, ICON_FA_TIMES);
            else
                ImGui::TextColored(ui::theme::kSavedText, "%s", flash ? ICON_FA_CIRCLE : ICON_FA_CHECK);
            if (hovered)
                ImGui::SetTooltip("%s - %s - %s\n%s%s", ZoneText_cai(e).c_str(), DirectionWord_cai(e.direction), ModeName_cai(e).c_str(),
                                  placeholder ? "no command yet" : e.command.c_str(), e.enabled ? "" : " (off)");
            ImGui::PopID();
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
    // + New event: on the picked lever, at its position now, as a point.
    const profile::Lever* lever = p.FindLever_cai(mLever);
    const bool room = lever && p.FreeEventSlot_cai(lever->id) > 0;
    if (ui::ui_color_button_cai(ICON_FA_PLUS " New event", ImVec2(ImGui::GetContentRegionAvail().x, 0), ui::theme::kSaved, room)) {
        profile::Event e;
        e.lever = lever->id;
        e.centre = 0.5f;
        e.slot = p.FreeEventSlot_cai(lever->id);
        e.command = kPlaceholder;
        if (lever->axis >= 0) {
            const std::vector<float>& axes = mCtx.axes.Values_cai();
            const float raw = lever->axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever->axis)] : 0.0f;
            e.centre = levers::LeverPosition_cai(*lever, raw);
        }
        p.events.push_back(e);
        mPicked = static_cast<int>(p.events.size()) - 1;
        mCommandFor = -2;
        mBrowsing = true;                                  // the next thing to do: pick its command
        mCtx.profiles.MarkChanged_cai();
        mCtx.Say_cai(fmt::format("New event on {} at {:.0f} %: pick its command", lever->name, e.centre * 100.0f));
    }
    ImGui::TimedTooltip::Text("%s", lever && !room ? "6 events is the most per lever."
                                                   : "A new event on the picked lever, at its position now (a point: give it L / R "
                                                     "if you want a zone).");
}

// The picked event's title line: "Event 2 on Throttles", its switch, Delete. False when it was deleted.
bool EventsPage::ui_title_cai(profile::Profile& p, const profile::Lever& lever, const std::vector<int>& events)
{
    profile::Event& e = p.events[static_cast<std::size_t>(mPicked)];
    (void)events;
    const int number = e.slot;
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(fmt::format("Event {} on {}", number, lever.name).c_str());
    fonts::PopRole_cai();
    ImGui::SameLine();
    if (ui::ui_switch_cai("##on", e.enabled))
        mCtx.profiles.MarkChanged_cai();
    ImGui::TimedTooltip::Text("%s", e.enabled ? "On: this event fires." : "Off: kept, but does not fire.");
    const float icon = ImGui::GetFrameHeight();
    ImGui::SameLine(ImGui::GetContentRegionMax().x - icon);
    if (ui::ui_square_icon_button_cai("##delete", mConfirmDelete ? ICON_FA_CHECK : ICON_FA_TRASH, icon, true,
                                      mConfirmDelete ? ui::theme::kError : ui::theme::kButtonOff)) {
        if (!mConfirmDelete) {
            mConfirmDelete = true;
            mConfirmUntil = ImGui::GetTime() + 3.0;
        } else {
            p.events.erase(p.events.begin() + mPicked);
            mPicked = -1;
            mConfirmDelete = false;
            mBrowsing = false;
            mCtx.profiles.MarkChanged_cai();
            mCtx.Say_cai("Event deleted");
            return false;
        }
    }
    ImGui::TimedTooltip::Text("%s", mConfirmDelete ? "Click again to delete this event." : "Delete this event (click twice).");
    return true;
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
    struct Mark { float x; int number; int index; bool off; };
    std::vector<Mark> marks;
    for (std::size_t k = 0; k < events.size(); ++k) {
        const profile::Event& e = p.events[static_cast<std::size_t>(events[k])];
        const bool picked = events[k] == mPicked;
        ImVec4 c = BadgeColor_cai(e.slot);
        c.w = !e.enabled ? 0.15f : picked ? 0.95f : 0.6f;
        const float x0 = bar0.x + barW * events::ZoneLow_cai(e), x1 = bar0.x + barW * events::ZoneHigh_cai(e);
        draw->AddRectFilled(ImVec2(x0, bar0.y), ImVec2(std::max(x1, x0 + 2.0f), bar1.y), ImGui::GetColorU32(c));
        marks.push_back({bar0.x + barW * std::clamp(e.centre, 0.0f, 1.0f), e.slot, events[k], !e.enabled});
    }
    std::sort(marks.begin(), marks.end(), [](const Mark& a, const Mark& b) { return a.x < b.x; });
    float badgeEnd = -1e9f, labelEnd = -1e9f;
    for (const Mark& m : marks) {
        const float bx = std::max(m.x, badgeEnd + badgeR + 2.0f);
        DrawBadge_cai(draw, ImVec2(bx, at.y + badgeR), badgeR, m.number, m.index == mPicked, m.off);
        badgeEnd = bx + badgeR;
        const ImU32 ink = ImGui::GetColorU32(m.off ? ImVec4(0.50f, 0.52f, 0.58f, 0.6f) : ui::theme::kTextDim);
        draw->AddLine(ImVec2(m.x, bar1.y), ImVec2(m.x, bar1.y + 4.0f), ink, 1.5f);
        const float pct = std::round((m.x - bar0.x) / barW * 100.0f);
        if (pct <= 0.0f || pct >= 100.0f)
            continue;                                        // at an end: the end's label says it
        const std::string label = fmt::format("{:.0f} %", pct);
        const float lw = ImGui::CalcTextSize(label.c_str()).x;
        const float lx = std::clamp(m.x - lw * 0.5f, at.x, at.x + w - lw);
        if (lx > labelEnd + 4.0f) {                          // close centres share one label
            draw->AddText(ImVec2(lx, bar1.y + 3.0f), ink, label.c_str());
            labelEnd = lx + lw;
        }
    }
    // The ends: back (0 %) on the left, forward (100 %) on the right - after Reversed.
    {
        const std::string left = lever.reversed ? "back 0 % (reversed)" : "back 0 %", right = "100 % forward";
        const float rw = ImGui::CalcTextSize(right.c_str()).x;
        // Hidden only when an event's own centre label (not one at the end) would cover it.
        const float lw = ImGui::CalcTextSize(left.c_str()).x, cw = ImGui::CalcTextSize("100 %").x;
        bool leftFree = true, rightFree = true;
        for (const Mark& m : marks) {
            const float pct = std::round((m.x - bar0.x) / barW * 100.0f);
            if (pct <= 0.0f || pct >= 100.0f)
                continue;
            leftFree = leftFree && m.x - cw > at.x + lw;
            rightFree = rightFree && m.x + cw < at.x + w - rw;
        }
        if (leftFree)
            draw->AddText(ImVec2(at.x, bar1.y + 3.0f), ImGui::GetColorU32(ui::theme::kTextDim), left.c_str());
        if (rightFree)
            draw->AddText(ImVec2(at.x + w - rw, bar1.y + 3.0f), ImGui::GetColorU32(ui::theme::kTextDim), right.c_str());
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

// The picked event's zone, direction, mode.
void EventsPage::ui_editor_cai(profile::Profile& p, profile::Event& event, const profile::Lever& lever)
{
    (void)p;
    bool changed = false;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 1.0f));
    // Zone: centre, left and right, whole percent, with [-] [+] on each side (big targets in VR; held, they repeat).
    auto lmbda_stepper = [](const char* id, int& value, int lo, int hi) {
        bool moved = false;
        const float side = ImGui::GetFrameHeight();
        ImGui::PushID(id);
        ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
        ImGui::BeginDisabled(value <= lo);
        const bool down = ImGui::Button("-", ImVec2(side, side));
        ImGui::EndDisabled();
        if (down && value > lo) {
            --value;
            moved = true;
        }
        ImGui::SameLine(0.0f, 2.0f);
        ImGui::SetNextItemWidth(ImGui::CalcTextSize("000").x + ImGui::GetStyle().FramePadding.x * 2.0f);
        int typed = value;
        if (ImGui::InputInt("##v", &typed, 0, 0, ImGuiInputTextFlags_CharsDecimal)) {
            value = std::clamp(typed, lo, hi);
            moved = true;
        }
        ImGui::SameLine(0.0f, 2.0f);
        ImGui::BeginDisabled(value >= hi);
        const bool up = ImGui::Button("+", ImVec2(side, side));
        ImGui::EndDisabled();
        if (up && value < hi) {
            ++value;
            moved = true;
        }
        ImGui::PopItemFlag();
        ImGui::PopID();
        return moved;
    };
    int centre = static_cast<int>(std::lround(event.centre * 100.0f));
    int left = static_cast<int>(std::lround(event.left * 100.0f)), right = static_cast<int>(std::lround(event.right * 100.0f));
    // The heading, with Set to lever at its right end (green: an action, not a step).
    fonts::PushRole_cai(fonts::Role::Bold);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Position and optional zone");
    fonts::PopRole_cai();
    ImGui::SameLine(0.0f, 0.0f);
    ui::ui_help_marker_cai("Set the event's centre by hand with - and +, or move the lever and press Set to lever. L and R "
                           "widen it into a zone: from the centre - L to the centre + R, in whole percent of the lever's "
                           "travel (after Reversed and the dead zones). L and R both 0: a point. The event fires when the "
                           "lever reaches it, even moving fast across it.");
    const char* setLabel = ICON_FA_CROSSHAIRS " Set to lever";
    const float setW = ImGui::CalcTextSize(setLabel).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    ImGui::SameLine(std::max(ImGui::GetCursorPosX() + 8.0f, ImGui::GetContentRegionMax().x - setW));
    if (ui::ui_color_button_cai(setLabel, ImVec2(setW, 0), ui::theme::kSaved, lever.axis >= 0)) {
        const std::vector<float>& axes = mCtx.axes.Values_cai();
        const float raw = lever.axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever.axis)] : 0.0f;
        centre = static_cast<int>(std::lround(levers::LeverPosition_cai(lever, raw) * 100.0f));
        event.centre = static_cast<float>(centre) / 100.0f;
        changed = true;
    }
    ImGui::TimedTooltip::Text("%s", lever.axis >= 0 ? "The event's centre moves to the lever's position now."
                                                    : "The lever has no axis.");
    // The numbers: L and R never past the ends of the travel.
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Centre %");
    ImGui::SameLine();
    if (lmbda_stepper("centre", centre, 0, 100)) {
        event.centre = static_cast<float>(centre) / 100.0f;
        changed = true;
    }
    if (left > centre || right > 100 - centre) {           // the centre moved: the sides shrink to fit
        left = std::min(left, centre);
        right = std::min(right, 100 - centre);
        event.left = static_cast<float>(left) / 100.0f;
        event.right = static_cast<float>(right) / 100.0f;
        changed = true;
    }
    ImGui::SameLine(0.0f, ui::Px_cai(10.0f));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("L");
    ImGui::SameLine();
    if (lmbda_stepper("left", left, 0, std::min(50, centre))) {
        event.left = static_cast<float>(left) / 100.0f;
        changed = true;
    }
    ImGui::SameLine(0.0f, ui::Px_cai(10.0f));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("R");
    ImGui::SameLine();
    if (lmbda_stepper("right", right, 0, std::min(50, 100 - centre))) {
        event.right = static_cast<float>(right) / 100.0f;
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
        ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE " can't be entered %s: use %s or Either",
                           event.direction == profile::Direction::Forward ? "forward" : "back",
                           event.direction == profile::Direction::Forward ? "Back" : "Forward");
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
    const bool placeholder = event.command.empty() || event.command == kPlaceholder;
    const bool known = !placeholder && mCtx.throttles.Events_cai().Find_cai(event.command) != nullptr;
    if (placeholder)
        ImGui::TextDisabled("-");
    else if (known)
        ImGui::TextColored(ui::theme::kSavedText, ICON_FA_CHECK);
    else
        ImGui::TextColored(ui::theme::kErrorText, ICON_FA_TIMES);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", placeholder ? "No command yet (a placeholder: it never runs)"
                                : known     ? fmt::format("X-Plane knows {}", event.command).c_str()
                                            : "X-Plane does not know this command (now)");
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
