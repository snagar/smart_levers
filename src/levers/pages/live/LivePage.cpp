// smart_levers - step 4, Check live: each lever's position, and what is written to each engine

#include "levers/pages/live/LivePage.h"

#include <algorithm>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "levers/engine/Axes.h"
#include "levers/engine/ThrottleWriter.h"
#include "levers/engine/LeverMath.h"
#include "levers/model/ProfileSet.h"
#include "core/settings/Settings.h"
#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"

namespace sl::pages {

namespace {

constexpr profile::Kind kKinds[] = {profile::Kind::Throttle, profile::Kind::Prop, profile::Kind::Mixture};

// The type's name on screen, and in a sentence.
const char* KindTitle_cai(profile::Kind kind)
{
    return kind == profile::Kind::Prop ? "Prop" : kind == profile::Kind::Mixture ? "Mixture" : "Throttle";
}
const char* KindPlural_cai(profile::Kind kind)
{
    return kind == profile::Kind::Prop ? "props" : kind == profile::Kind::Mixture ? "mixtures" : "throttles";
}

// The lever's drive (throttle, prop or mixture) in shift `layer`, nullptr = none.
const profile::Mapping* Drive_cai(const profile::Lever& lever, int layer)
{
    for (const profile::Mapping& m : lever.mappings)
        if ((m.kind == profile::Kind::Throttle || m.kind == profile::Kind::Prop || m.kind == profile::Kind::Mixture) && m.layer == layer)
            return &m;
    return nullptr;
}

// "1-2", "1 3 4": the engines, short.
std::string Engines_cai(const std::vector<int>& engines)
{
    if (engines.empty())
        return "no engines";
    bool run = true;
    for (std::size_t i = 1; i < engines.size(); ++i)
        run = run && engines[i] == engines[i - 1] + 1;
    if (run && engines.size() > 1)
        return fmt::format("eng {}-{}", engines.front(), engines.back());
    std::string text = "eng";
    for (int e : engines)
        text += fmt::format(" {}", e);
    return text;
}

} // namespace

LivePage::LivePage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void LivePage::ui_draw_cai()
{
    if (const profile::Profile* p = mCtx.profiles.Active_cai())
        ui::ui_profile_line_cai(p->name, p->layers > 1 ? fmt::format("Layer {} of {}: move each lever, its engines should follow "
                                                                     "here and in the cockpit.",
                                                                     mCtx.throttles.Layer_cai(), p->layers)
                                                       : std::string("Move each lever: its engines should follow here and in the cockpit."));
    const float leftW = std::max(ui::Px_cai(170.0f), ImGui::GetContentRegionAvail().x * 0.30f);
    ImGui::BeginChild("##liveLeft", ImVec2(leftW, 0.0f), ImGuiChildFlags_Borders);
    ui_levers_cai();
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##liveRight", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    ui_engines_cai();
    ImGui::EndChild();
}

// The levers: one bar each (position, with the raw hardware as a tick), and why nothing runs.
void LivePage::ui_levers_cai()
{
    const profile::Profile* p = mCtx.profiles.Active_cai();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Levers");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("Each lever with an axis: the bar is its position after Reversed and the dead zones; the thin "
                           "orange tick is the raw hardware. Under the name: what it drives.\n\nThe groups on the right follow the order of the levers.\n\n"
                           "Move the levers and watch the engines on the right.");
    if (!p || p->AttachedLevers_cai() == 0)
        ui::ui_wrapped_text_cai("No levers in this profile (step 2).", &ui::theme::kTextDim);
    const std::vector<float>& axes = mCtx.axes.Values_cai();
    if (p) {
        for (const profile::Lever& lever : p->levers) {
            if (lever.axis < 0)
                continue;                                     // detached: drives nothing
            const float raw = lever.axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever.axis)] : 0.0f;
            const profile::Mapping* drive = Drive_cai(lever, mCtx.throttles.Layer_cai());
            ui::ui_text_ellipsis_cai(lever.name, ImGui::GetContentRegionAvail().x);
            ui::ui_text_ellipsis_cai(drive ? fmt::format("{}{} - {}", KindTitle_cai(drive->kind), drive->enabled ? "" : " (off)",
                                                         Engines_cai(drive->engines))
                                           : std::string("nothing"),
                                     ImGui::GetContentRegionAvail().x, &ui::theme::kTextDim);
            ui::ui_bar_cai(levers::LeverPosition_cai(lever, raw), ImGui::GetContentRegionAvail().x, ui::theme::kSaved,
                           lever.reversed ? 1.0f - raw : raw, true);
            ImGui::Spacing();
        }
    }
    // Why nothing is written.
    const engine::WriterStatus& throttle = mCtx.throttles.Status_cai();
    const bool writing = throttle.taking || mCtx.throttles.StatusOf_cai(profile::Kind::Prop).taking
                         || mCtx.throttles.StatusOf_cai(profile::Kind::Mixture).taking;
    if (throttle.taking && throttle.overrideWasOn)
        ui::ui_wrapped_text_cai(ICON_FA_EXCLAMATION_TRIANGLE " The throttle override was already on: another plugin may write the "
                                "throttles too.",
                                &ui::theme::kChangedText);
    if (!throttle.available)
        ui::ui_wrapped_text_cai("This X-Plane lacks a throttle dataref: nothing is written (see the log).", &ui::theme::kErrorText);
    if (!writing) {
        const char* why = mCtx.settings.paused                ? "Paused: press Resume on the status line."
                          : !p                                ? "No profile in use (step 1)."
                          : !mCtx.profiles.Confirmed_cai()    ? "Waiting for Update on this aircraft (step 1)."
                          : p->ActiveMappings_cai() == 0      ? "No mapping is on with an engine (step 3)."
                                                              : "Not running.";
        ui::ui_wrapped_text_cai(why, &ui::theme::kChangedText);
    }
}

// The right side: one group per type, in the levers' order.
void LivePage::ui_engines_cai()
{
    // The groups in the order of the levers on the left; the types no lever drives come last.
    std::vector<profile::Kind> order;
    if (const profile::Profile* p = mCtx.profiles.Active_cai())
        for (const profile::Lever& lever : p->levers)
            if (const profile::Mapping* drive = lever.axis >= 0 ? Drive_cai(lever, mCtx.throttles.Layer_cai()) : nullptr;
                drive && std::find(order.begin(), order.end(), drive->kind) == order.end())
                order.push_back(drive->kind);
    for (profile::Kind kind : kKinds)
        if (std::find(order.begin(), order.end(), kind) == order.end())
            order.push_back(kind);
    ImGui::BeginChild("##groups", ImVec2(0.0f, 0.0f));
    bool held = false;
    for (std::size_t k = 0; k < order.size(); ++k)
        held = ui_group_cai(order[k], k == 0) || held;
    if (held)
        ui::ui_wrapped_text_cai(ICON_FA_EXCLAMATION_TRIANGLE " Something else moves a lever back: the aircraft's own plugin, or an "
                                "axis still bound in X-Plane.",
                                &ui::theme::kChangedText);
    ImGui::EndChild();
}

// One type: its title, then a bar per engine, 4 to a row (2 when narrow); true when one is held.
bool LivePage::ui_group_cai(profile::Kind kind, bool first)
{
    const engine::WriterStatus& status = mCtx.throttles.StatusOf_cai(kind);
    fonts::PushRole_cai(fonts::Role::Bold);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(KindTitle_cai(kind));
    fonts::PopRole_cai();
    if (first) {                                        // the marks' legend, once, by the first title
        ImGui::SameLine();
        ui::ui_help_marker_cai("Per type, what Smart Levers writes to each engine this frame:\n"
                               ICON_FA_CHECK " X-Plane keeps it;\n"
                               ICON_FA_EXCLAMATION_TRIANGLE " N: something else moved it back N times in the last second - "
                               "the aircraft's own plugin, or an axis still bound in X-Plane;\n"
                               ICON_FA_EXCLAMATION_TRIANGLE " 2: two levers drive this engine (the last one wins);\n"
                               "- : no lever drives it, X-Plane keeps it;\n"
                               ICON_FA_ARROWS_ALT_H " : after a shift, it waits until your lever meets it (pickup);\n"
                               ICON_FA_LOCK " : driven in another shift layer, held where it was left.\n"
                               "Hover a bar to see which lever drives it.\n\n"
                               "Throttles use X-Plane's throttle override; prop and mixture write the cockpit handles.");
    }
    if (kind == profile::Kind::Prop && status.propMode > 0) {     // how this aircraft's prop lever works
        constexpr float kRadToRpm = 9.549297f;
        const std::string note = status.propMode == 1 ? fmt::format("constant speed, {:.0f}-{:.0f} RPM", status.propLo * kRadToRpm, status.propHi * kRadToRpm)
                                 : status.propMode == 2 ? fmt::format("manual pitch, {:.0f}-{:.0f} deg", status.propLo, status.propHi)
                                                        : std::string("fixed pitch: no prop lever");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", note.c_str());
    }
    ImGui::Separator();
    if (!status.taking) {
        ImGui::TextDisabled("- X-Plane: no lever drives the %s", KindPlural_cai(kind));
        ImGui::Spacing();
        return false;
    }
    const profile::Profile* p = mCtx.profiles.Active_cai();
    const int engines = std::max(1, status.engines);
    int columns = std::min(engines, 4);
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    if (columns > 2 && (ImGui::GetContentRegionAvail().x - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns) < ui::Px_cai(80.0f))
        columns = 2;                                        // narrow: 2 to a row
    bool held = false;
    if (ImGui::BeginTable("##engines", columns, ImGuiTableFlags_SizingStretchSame)) {
        const float stateW = ImGui::CalcTextSize(ICON_FA_EXCLAMATION_TRIANGLE " 99").x;
        for (int i = 0; i < engines; ++i) {
            const std::size_t e = static_cast<std::size_t>(i);
            ImGui::TableNextColumn();
            ImGui::PushID(i);
            const bool mapped = status.mapped[e];
            const float value = std::clamp(status.written[e], 0.0f, 1.0f);
            ImGui::TextDisabled("Eng %d", i + 1);
            const float barW = std::max(ui::Px_cai(30.0f), ImGui::GetContentRegionAvail().x - stateW - gap);
            const bool isHeld = mapped && status.heldPerSecond[e] > 0;
            held = held || isHeld;
            const bool pending = status.pending[e], frozen = status.frozen[e];
            ui::ui_bar_cai(value, barW, pending ? ui::theme::kChanged : !mapped ? ui::theme::kButtonOff : isHeld ? ui::theme::kChanged : ui::theme::kSaved,
                           -1.0f, barW > ui::Px_cai(50.0f));
            if (ImGui::IsItemHovered() && p) {
                std::string by;
                for (const profile::Lever& lever : p->levers) {
                    const profile::Mapping* drive = Drive_cai(lever, mCtx.throttles.Layer_cai());
                    if (lever.axis >= 0 && drive && drive->enabled && drive->kind == kind
                        && std::find(drive->engines.begin(), drive->engines.end(), i + 1) != drive->engines.end())
                        by += fmt::format("{}{}", by.empty() ? "" : ", ", lever.name);
                }
                ImGui::SetTooltip("%s %d: %s", KindTitle_cai(kind), i + 1,
                                  pending  ? fmt::format("waits at {:.0f} % until {} meets it (pickup)", value * 100.0f, by).c_str()
                                  : frozen ? fmt::format("held at {:.0f} %: driven in another layer", value * 100.0f).c_str()
                                  : by.empty() ? "no lever, X-Plane keeps it"
                                               : fmt::format("{} > {:.0f} %", by, value * 100.0f).c_str());
            }
            ImGui::SameLine();
            if (pending)
                ImGui::TextColored(ui::theme::kChangedText, ICON_FA_ARROWS_ALT_H);
            else if (frozen)
                ImGui::TextDisabled(ICON_FA_LOCK);
            else if (!mapped)
                ImGui::TextDisabled("-");
            else if (isHeld)
                ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE " %d", status.heldPerSecond[e]);
            else if (status.drivers[e] > 1)
                ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE " 2");
            else
                ImGui::TextColored(ui::theme::kSavedText, ICON_FA_CHECK);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::Spacing();
    return held;
}

} // namespace sl::pages
