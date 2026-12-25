// smart_levers - step 3, Mappings: what each lever drives, on which engines

#include "levers/pages/mappings/MappingsPage.h"

#include <algorithm>
#include <cstdio>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"
#include "extensions/TimedTooltip/imgui_tooltip_ext.h"

#include "core/SharedInfo.h"
#include "levers/engine/Axes.h"
#include "levers/engine/ThrottleWriter.h"
#include "levers/engine/LeverMath.h"
#include "core/log/Log.h"
#include "levers/model/ProfileSet.h"
#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"

namespace sl::pages {

namespace {

constexpr profile::Kind kDriveKinds[] = {profile::Kind::Throttle, profile::Kind::Prop, profile::Kind::Mixture};

// The type's name on screen.
const char* DriveName_cai(profile::Kind kind)
{
    return kind == profile::Kind::Prop ? "Prop" : kind == profile::Kind::Mixture ? "Mixture" : "Throttle";
}

// True for the kinds a lever drives (throttle, prop, mixture).
bool IsDrive_cai(profile::Kind kind)
{
    return kind == profile::Kind::Throttle || kind == profile::Kind::Prop || kind == profile::Kind::Mixture;
}

// The lever's drive in shift `layer`: its throttle, prop or mixture mapping there (a throttle one made when missing).
profile::Mapping& Drive_cai(int layer, profile::Lever& lever)
{
    for (profile::Mapping& m : lever.mappings)
        if (IsDrive_cai(m.kind) && m.layer == layer)
            return m;
    profile::Mapping m;
    m.layer = layer;
    m.enabled = layer == 1;                             // a new layer's drive starts off: the user picks it
    lever.mappings.push_back(m);
    return lever.mappings.back();
}

// Engines first..last (1-based).
std::vector<int> Range_cai(int first, int last)
{
    std::vector<int> engines;
    for (int e = first; e <= last; ++e)
        engines.push_back(e);
    return engines;
}

} // namespace

MappingsPage::MappingsPage(PageContext& context) : mCtx(context)
{
}

// Draws the page.
void MappingsPage::ui_draw_cai()
{
    profile::Profile* p = mCtx.profiles.Active_cai();
    if (!p) {
        ui::ui_wrapped_text_cai("First pick a profile and press Update (step 1).", &ui::theme::kChangedText);
        if (ui::ui_button_cai("Go to step 1"))
            mCtx.show(Page::Profiles);
        return;
    }
    if (!p->FindLever_cai(mCtx.selectedLever))
        mCtx.selectedLever = p->levers.empty() ? std::string() : p->levers.front().id;
    ui::ui_profile_line_cai(p->name, "What each lever drives, on which engines.");
    const float leftW = std::max(ui::Px_cai(130.0f), ImGui::GetContentRegionAvail().x * 0.24f);
    ImGui::BeginChild("##leversLeft", ImVec2(leftW, 0.0f), ImGuiChildFlags_Borders);
    ui_levers_cai(*p);
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##leverRight", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    profile::Lever* lever = p->FindLever_cai(mCtx.selectedLever);
    if (lever)
        ui_lever_cai(*p, *lever);
    else
        ui::ui_wrapped_text_cai("No levers yet: add them on step 2, Levers.", &ui::theme::kTextDim);
    ImGui::EndChild();
}

// The levers list.
void MappingsPage::ui_levers_cai(profile::Profile& p)
{
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted("Levers");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("The physical levers of this profile. Pick one to set what it drives.");
    const float bottom = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    ImGui::BeginChild("##leverList", ImVec2(0.0f, -bottom));
    for (const profile::Lever& lever : p.levers) {
        ImGui::PushID(lever.id.c_str());
        fonts::PushRole_cai(fonts::Role::Tree);
        if (ImGui::Selectable(lever.name.c_str(), lever.id == mCtx.selectedLever))
            mCtx.selectedLever = lever.id;
        fonts::PopRole_cai();
        if (lever.axis >= 0)
            ImGui::TextDisabled("  axis %d", lever.axis);
        else
            ImGui::TextColored(ui::theme::kChangedText, "  no axis");
        ImGui::PopID();
    }
    ImGui::EndChild();
    if (ui::ui_button_cai("< Levers", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
        mCtx.show(Page::Levers);
}

// The picked lever: the header, the engine split, the Drives list.
void MappingsPage::ui_lever_cai(profile::Profile& p, profile::Lever& lever)
{
    const int engines = mCtx.profiles.Aircraft_cai().engines > 0 ? mCtx.profiles.Aircraft_cai().engines : info::kMaxEngines;
    ui_header_cai(lever);
    ImGui::Separator();
    // The body scrolls; Save and the next step stay in view below it.
    const float barH = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    ImGui::BeginChild("##leverSettings", ImVec2(0.0f, -barH));
    ui_layers_cai(p);
    ui_split_cai(p, lever, engines);
    ui_conflicts_cai(p, engines);
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted(p.layers > 1 ? fmt::format("Drives in layer {}", mLayer).c_str() : "Drives");
    fonts::PopRole_cai();
    ImGui::SameLine();
    ui::ui_help_marker_cai("What this lever drives: one type per lever. Click a type's name to pick it, switch it on, then click the engine "
                           "badges it drives (filled = driven).\n\n"
                           "Throttle writes X-Plane's own throttle (ENGN_thro_use with the throttle override, and the "
                           "cockpit lever throttle_ratio). Writing an aircraft's own dataref comes in a later build.\n\n"
                           "Prop and Mixture write the cockpit handles (prop_ratio, mixture_ratio), like a hardware lever. "
                           "X-Plane has no override for them: un-bind those axes in X-Plane's joystick settings first, or "
                           "X-Plane and Smart Levers fight over the handle.");
    ui_drives_cai(lever, engines);
    ImGui::EndChild();
    ui_save_bar_cai(p, engines);
}

// How this aircraft's prop lever works: "constant speed, 1100-2700 RPM", "manual pitch, 15-35 deg", "fixed pitch".
std::string MappingsPage::PropNote_cai() const
{
    const engine::WriterStatus& st = mCtx.throttles.StatusOf_cai(profile::Kind::Prop);
    constexpr float kRadToRpm = 9.549297f;
    switch (st.propMode) {
        case 1: return fmt::format("constant speed, {:.0f}-{:.0f} RPM", st.propLo * kRadToRpm, st.propHi * kRadToRpm);
        case 2: return fmt::format("manual pitch, {:.0f}-{:.0f} deg", st.propLo, st.propHi);
        case 3: return "fixed pitch: no prop lever";
        default: return "";
    }
}

// The shift layers: how many (with Pickup), and the layer edited below.
void MappingsPage::ui_layers_cai(profile::Profile& p)
{
    if (mLayer > p.layers)
        mLayer = 1;
    const float side = ImGui::GetFrameHeight();
    ui::ui_help_marker_cai("Shift layers: the same levers drive other cockpit levers in each layer - for example the "
                           "throttles in layer 1 and the mixtures in layer 2. Move between layers with the commands "
                           "smart_levers/shift/next, previous, layer_1..4, or hold_1..4 (that layer while the button is "
                           "held). You always start in layer 1.\n\n"
                           "Pickup: after a shift, a cockpit lever stays where it is until your lever meets it, so "
                           "nothing jumps. Off: it jumps to your lever at once.\n\n"
                           "Each lever has one type per layer: pick a layer below, then its Drives.");
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Layers");
    ImGui::SameLine();
    ImGui::BeginDisabled(p.layers <= 1);
    if (ImGui::Button("-##layers", ImVec2(side, side))) {
        --p.layers;
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::EndDisabled();
    ImGui::SameLine(0.0f, 2.0f);
    ImGui::AlignTextToFramePadding();
    ImGui::Text("%d", p.layers);
    ImGui::SameLine(0.0f, 2.0f);
    ImGui::BeginDisabled(p.layers >= profile::kMaxLayers);
    if (ImGui::Button("+##layers", ImVec2(side, side))) {
        ++p.layers;
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::EndDisabled();
    if (p.layers > 1) {
        // The layer edited below, on the same line; the one flying now is marked.
        ImGui::SameLine(0.0f, ui::Px_cai(12.0f));
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Edit");
        for (int l = 1; l <= p.layers; ++l) {
            ImGui::SameLine(0.0f, l == 1 ? -1.0f : 2.0f);
            const bool live = l == mCtx.throttles.Layer_cai();
            const std::string label = fmt::format("{}{}##editLayer{}", l, live ? " " ICON_FA_PLANE : "", l);
            if (ui::ui_color_button_cai(label.c_str(), ImVec2(0, 0), l == mLayer ? ui::theme::kButton : ui::theme::kButtonOff))
                mLayer = l;
            ui::ui_tip_cai(fmt::format("Layer {}{}", l, live ? " - the levers drive this one now" : ""));
        }
        ImGui::SameLine(0.0f, ui::Px_cai(12.0f));
        if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize("Pickup (?)").x + ImGui::GetFrameHeight() * 2.0f)
            ImGui::NewLine();                                // narrow: Pickup on the next line
        if (ImGui::Checkbox("Pickup", &p.pickup))
            mCtx.profiles.MarkChanged_cai();
        ImGui::SameLine(0.0f, 0.0f);
        ui::ui_help_marker_cai("Pickup on: after a shift, a cockpit lever stays where it is until your hardware lever meets "
                               "it (comes within 2 % of it, or passes it), so nothing jumps. The status line says where to "
                               "move the lever.\n\nPickup off: after a shift, the cockpit levers jump to your hardware "
                               "levers at once.");
        // The pickup helper window, and the short layer flash.
        if (p.pickup) {
            if (ImGui::Checkbox("Pickup helper", &p.pickupHelper))
                mCtx.profiles.MarkChanged_cai();
            ImGui::SameLine(0.0f, 0.0f);
            ui::ui_help_marker_cai("A small window pops up while levers wait for pickup: each waiting lever, where its cockpit "
                                   "lever is, and which way to move. It hides once they are all picked up, or after 4 s. "
                                   "Drag it where you like (2D); in VR it shows in front of you.");
            ImGui::SameLine(0.0f, ui::Px_cai(12.0f));
        }
        if (ImGui::Checkbox("Layer flash", &p.layerFlash))
            mCtx.profiles.MarkChanged_cai();
        ImGui::SameLine(0.0f, 0.0f);
        ui::ui_help_marker_cai("After a shift with nothing to pick up, a small \"Layer N\" shows for 2 s, so you know the "
                               "shift happened. Switch it off if you don't want it.");
    }
    ImGui::Spacing();
}

// The header: name (read-only), axis, Reversed, the live position.
void MappingsPage::ui_header_cai(profile::Lever& lever)
{
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(lever.name.c_str());
    fonts::PopRole_cai();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    if (lever.axis >= 0)
        ImGui::TextDisabled("axis %d", lever.axis);
    else
        ImGui::TextColored(ui::theme::kChangedText, "no axis");
    ImGui::SameLine();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 1.0f));
    if (ImGui::Checkbox("Reversed", &lever.reversed))
        mCtx.profiles.MarkChanged_cai();
    ImGui::PopStyleVar();
    ImGui::SameLine(0.0f, 0.0f);
    ui::ui_help_marker_cai("Tick it when the hardware reads backwards (forward gives smaller numbers). For everything this "
                           "lever drives. The name, the axis and the dead zones are set on step 2, Levers.");
    if (lever.axis < 0)
        return;
    ImGui::SameLine();
    if (mCtx.axes.Assignment_cai(lever.axis) > 0) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ui::theme::kChangedText, ICON_FA_EXCLAMATION_TRIANGLE);
        ImGui::SameLine(0.0f, 0.0f);
        ui::ui_help_marker_cai("X-Plane still binds this axis in its joystick settings. Set it to none there, or X-Plane and "
                               "Smart Levers fight over the cockpit levers.");
        ImGui::SameLine();
    }
    const std::vector<float>& axes = mCtx.axes.Values_cai();
    const float raw = lever.axis < static_cast<int>(axes.size()) ? axes[static_cast<std::size_t>(lever.axis)] : 0.0f;
    ui::ui_bar_cai(levers::LeverPosition_cai(lever, raw), std::max(ui::Px_cai(40.0f), ImGui::GetContentRegionAvail().x),
                   ui::theme::kSaved, -1.0f, true);
}

// The engine split presets, for every attached lever (shown with 2+ of them).
void MappingsPage::ui_split_cai(profile::Profile& p, profile::Lever& lever, int engines)
{
    // The levers with an axis that drive the same type as this one.
    const profile::Kind kind = Drive_cai(mLayer, lever).kind;
    std::vector<profile::Lever*> attached;
    for (profile::Lever& l : p.levers)
        if (l.axis >= 0 && Drive_cai(mLayer, l).kind == kind)
            attached.push_back(&l);
    const int count = static_cast<int>(attached.size());
    if (count < 2)
        return;
    // The groups each preset makes, for its label.
    std::string split, each;
    for (int k = 0; k < count; ++k) {
        const int first = k * engines / count + 1, last = (k + 1) * engines / count;
        split += fmt::format("{}{}", k ? " | " : "", first == last ? fmt::format("{}", first) : fmt::format("{}-{}", first, last));
        each += fmt::format("{}{}", k ? " | " : "", k < engines ? fmt::format("{}", k + 1) : std::string("-"));
    }
    ui::ui_help_marker_cai("Shares the engines among the levers with an axis that drive the same type (throttle, prop or "
                           "mixture), in their order on the left:\n"
                           "- Split: in groups (2 levers, 4 engines: 1-2 | 3-4);\n"
                           "- One each: lever 1 > engine 1, lever 2 > engine 2...;\n"
                           "- All on: the picked lever drives every engine, the others none.\n"
                           "Click the badges to change any group afterwards.");
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Engine split:");
    // The buttons on the same line, small; one wraps only when it does not fit.
    fonts::PushRole_cai(fonts::Role::Small);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 1.0f));
    auto lmbda_fit = [](const std::string& label) {
        const float w = ImGui::CalcTextSize(label.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f;
        ImGui::SameLine();
        if (ImGui::GetContentRegionAvail().x < w)
            ImGui::NewLine();
    };
    const std::string splitLabel = fmt::format("Split  {}", split), eachLabel = fmt::format("One each  {}", each),
                      allLabel = fmt::format("All on {}", lever.name);
    lmbda_fit(splitLabel);
    if (ui::ui_button_cai(splitLabel.c_str())) {
        for (int k = 0; k < count; ++k) {
            profile::Mapping& m = Drive_cai(mLayer, *attached[static_cast<std::size_t>(k)]);
            m.engines = Range_cai(k * engines / count + 1, (k + 1) * engines / count);
            m.enabled = !m.engines.empty();
        }
        mCtx.profiles.MarkChanged_cai();
    }
    lmbda_fit(eachLabel);
    if (ui::ui_button_cai(eachLabel.c_str())) {
        for (int k = 0; k < count; ++k) {
            profile::Mapping& m = Drive_cai(mLayer, *attached[static_cast<std::size_t>(k)]);
            m.engines = k < engines ? std::vector<int>{k + 1} : std::vector<int>{};
            m.enabled = !m.engines.empty();
        }
        mCtx.profiles.MarkChanged_cai();
    }
    lmbda_fit(allLabel);
    if (ui::ui_button_cai(allLabel.c_str(), ImVec2(0, 0), lever.axis >= 0)) {
        for (profile::Lever* other : attached)
            Drive_cai(mLayer, *other).engines.clear();
        profile::Mapping& m = Drive_cai(mLayer, lever);
        m.engines = Range_cai(1, engines);
        m.enabled = true;
        mCtx.profiles.MarkChanged_cai();
    }
    ImGui::PopStyleVar();
    fonts::PopRole_cai();
    ImGui::Spacing();
}

// The Drives list: one row per type, its switch first; the lever's type is highlighted, another row's switch or name picks it.
void MappingsPage::ui_drives_cai(profile::Lever& lever, int engines)
{
    ImGui::BeginChild("##drives", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    profile::Mapping& m = Drive_cai(mLayer, lever);
    for (profile::Kind kind : kDriveKinds) {
        const char* name = DriveName_cai(kind);
        ImGui::PushID(name);
        if (kind != m.kind) {
            // Another type: its switch (off) or its name picks it, switched on.
            const char* what = kind == profile::Kind::Throttle ? "throttles" : kind == profile::Kind::Prop ? "props" : "mixtures";
            const bool fixed = kind == profile::Kind::Prop && mCtx.throttles.StatusOf_cai(profile::Kind::Prop).propMode == 3;
            bool off = false;
            bool pick = ui::ui_switch_cai("##on", off, !fixed);
            ui::ui_tip_cai(fixed ? std::string("This aircraft has a fixed-pitch prop: there is no prop lever to drive.")
                                 : fmt::format("Switch on to make this lever drive the {} instead (one type per lever; the engines stay).", what));
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            if (fixed)
                ImGui::TextDisabled("%s", name);
            else
                pick = ImGui::Selectable(name, false, 0, ImVec2(ImGui::CalcTextSize(name).x, 0.0f)) || pick;
            if (!fixed)
                ui::ui_tip_cai(fmt::format("Click to make this lever drive the {} instead (one type per lever; the engines stay).", what));
            if (kind == profile::Kind::Prop) {
                ImGui::SameLine();
                ImGui::TextDisabled("%s", PropNote_cai().c_str());
            }
            if (pick) {
                m.kind = kind;
                m.enabled = true;
                std::erase_if(lever.mappings, [&m](const profile::Mapping& other) {
                    return &other != &m && other.layer == m.layer && IsDrive_cai(other.kind);   // one type per lever per layer
                });
                mCtx.profiles.MarkChanged_cai();
                ImGui::PopID();
                break;                                     // m moved: draw again next frame
            }
            ImGui::PopID();
            continue;
        }
        // The lever's type: highlighted, with its switch and engines.
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->ChannelsSplit(2);
        draw->ChannelsSetCurrent(1);
        if (ui::ui_switch_cai("##on", m.enabled))
            mCtx.profiles.MarkChanged_cai();
        ui::ui_tip_cai(m.enabled ? "On: Smart Levers drives these engines from this lever."
                                                  : "Off: kept in the profile, but not driven (X-Plane keeps them).");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(name);
        if (kind == profile::Kind::Prop)
            ui::ui_tip_cai(PropNote_cai());
        ImGui::SameLine(ImGui::GetFrameHeight() * 1.9f + ImGui::CalcTextSize("Mixture").x + ui::Px_cai(24.0f));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("Engines");
        int highest = engines;
        for (int e : m.engines)
            highest = std::max(highest, e);
        for (int e = 1; e <= highest; ++e) {
            const bool on = std::find(m.engines.begin(), m.engines.end(), e) != m.engines.end();
            ImGui::SameLine(0.0f, 4.0f);
            if (ImGui::GetContentRegionAvail().x < ImGui::GetFrameHeight() + 4.0f)
                ImGui::NewLine();
            ImGui::PushID(e);
            if (ui::ui_engine_badge_cai("##engine", e, on, e <= engines || on)) {
                if (on)
                    std::erase(m.engines, e);
                else {
                    m.engines.push_back(e);
                    std::sort(m.engines.begin(), m.engines.end());
                }
                mCtx.profiles.MarkChanged_cai();
            }
            ImGui::PopID();
        }
        const float indent = ImGui::GetFrameHeight() * 1.9f + ImGui::GetStyle().ItemSpacing.x;
        ImGui::Indent(indent);
        if (m.enabled && m.engines.empty())
            ImGui::TextColored(ui::theme::kChangedText, "Click the engines it drives");
        ImGui::Unindent(indent);
        const ImVec2 rowEnd(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2.0f, ImGui::GetCursorScreenPos().y - 1.0f);
        draw->ChannelsSetCurrent(0);
        draw->AddRectFilled(ImVec2(rowStart.x - 4.0f, rowStart.y - 2.0f), rowEnd, ImGui::GetColorU32(ImGuiCol_FrameBg), 3.0f);
        draw->ChannelsMerge();
        ImGui::PopID();
    }
    ImGui::EndChild();
}

// Engines driven by two levers: an orange line above Drives (nothing when none).
void MappingsPage::ui_conflicts_cai(const profile::Profile& p, int engines)
{
    // Engines driven by two levers: the last one wins - say so.
    for (profile::Kind kind : kDriveKinds) {
        const levers::EngineOutputs out = levers::Compute_cai(p, kind, std::vector<float>(1000, 0.0f), engines, mLayer);
        std::string twice;
        for (int e = 0; e < engines; ++e)
            if (out.drivers[static_cast<std::size_t>(e)] > 1)
                twice += fmt::format(" {}", e + 1);
        if (!twice.empty())
            ui::ui_text_ellipsis_cai(fmt::format(ICON_FA_EXCLAMATION_TRIANGLE " {}: engine{} driven by two levers:{} (the last wins)",
                                                 DriveName_cai(kind), twice.size() > 2 ? "s" : "", twice),
                                     ImGui::GetContentRegionAvail().x, &ui::theme::kChangedText);
    }
}

// Save / Revert and the next step.
void MappingsPage::ui_save_bar_cai(profile::Profile& p, int)
{
    const bool changed = mCtx.profiles.Changed_cai();
    const float third = ui::ui_fill_width_cai(3);
    if (ui::ui_button_cai("Revert", ImVec2(third, 0), changed)) {
        std::string error;
        if (mCtx.profiles.RevertActive_cai(error))
            mCtx.Say_cai("Changes dropped");
        else
            mCtx.Say_cai(error, true);
    }
    ImGui::SameLine();
    if (ui::ui_color_button_cai(changed ? "Save profile" : ICON_FA_CHECK " Saved", ImVec2(third, 0),
                                changed ? ui::theme::kChanged : ui::theme::kSaved, changed)) {
        std::string error;
        if (mCtx.profiles.SaveActive_cai(error))
            mCtx.Say_cai(fmt::format("Saved \"{}\"", p.name));
        else
            mCtx.Say_cai(error, true);
    }
    ImGui::SameLine();
    // The next step: orange once there is something to check.
    const bool ready = p.ActiveMappings_cai() > 0;
    if (ui::ui_color_button_cai("Check live >", ImVec2(third, 0), ready ? ui::theme::kChanged : ui::theme::kButton))
        mCtx.show(Page::Live);
}

} // namespace sl::pages
