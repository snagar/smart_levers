// smart_levers - the plugin's main window

#include "app/PluginWindow.h"

#include <algorithm>
#include <string>

#include "fmt/format.h"
#include "IconsFontAwesome5.h"
#include "extensions/TimedTooltip/imgui_tooltip_ext.h"

#include "core/SharedInfo.h"
#include "levers/engine/ThrottleWriter.h"
#include "core/log/Log.h"
#include "levers/model/ProfileSet.h"
#include "shifter/engine/ButtonRunner.h"
#include "shifter/model/ButtonProfileSet.h"
#include "core/settings/Settings.h"
#include "core/ui/Clipboard.h"
#include "core/ui/Fonts.h"
#include "core/ui/Steps.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"

namespace sl {

PluginWindow::PluginWindow(profile::ProfileSet& profiles, settings::Settings& settings, engine::Axes& axes,
                           engine::ThrottleWriter& throttles, shifter::ButtonProfileSet& buttons, shifter::ButtonRunner& buttonRunner,
                           aircraft::Cockpit& cockpit,
                           std::function<void(bool)> setPaused,
                           std::function<void(int)> setSizeStep, int width, int height)
    : ImgWindow(WindowGeometry::Centered(width, height, xplm_WindowDecorationRoundRectangle), xplm_WindowDecorationRoundRectangle,
                xplm_WindowLayerFloatingWindows),
      mCtx{profiles, settings, axes, throttles, buttons, buttonRunner, cockpit, {}, std::move(setPaused), std::move(setSizeStep), {}, {}, false},
      mProfiles(mCtx),
      mLevers(mCtx),
      mMappings(mCtx),
      mLive(mCtx),
      mEvents(mCtx),
      mAbout(mCtx),
      mHome(mCtx),
      mButtonProfiles(mCtx),
      mButtonSets(mCtx),
      mButtonTest(mCtx)
{
    ui::InstallClipboard_cai();                     // Linux: Ctrl+C / Ctrl+V reach the system clipboard
    SetWindowTitle(fmt::format("{} {}.{}", info::kPluginName, info::kVersion, info::kBuild));
    SetWindowResizingLimits(info::kWindowMinWidth, info::kWindowMinHeight, info::kWindowMaxWidth, info::kWindowMaxHeight);
    auto lmbda_show = [this](Page page) { ShowPage_cai(page); };
    mCtx.show = lmbda_show;
    auto lmbda_openAbout = [this]() { mAbout.Open_cai(); };
    mProfiles.SetOpenAbout_cai(lmbda_openAbout);
    mHome.SetOpenAbout_cai(lmbda_openAbout);
    auto lmbda_openSlot = [this](int setIndex, int slot) { mButtonSets.OpenSlot_cai(setIndex, slot); };
    mButtonTest.SetOpenSlot_cai(lmbda_openSlot);
    // The ImgWindow constructor leaves this window's ImGui context current.
    ImGui::GetIO().IniFilename = nullptr;          // no imgui.ini in X-Plane's folder
    ui::theme::ApplyBaseStyle_cai();
}

// No scroll bar on the window itself: the pages scroll their own lists.
ImGuiWindowFlags_ PluginWindow::beforeBegin()
{
    return static_cast<ImGuiWindowFlags_>(ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
}

// Shows `page`.
void PluginWindow::ShowPage_cai(Page page)
{
    if (page == Page::Levers && mPage != Page::Levers)
        mLevers.Restart_cai();                      // listen from the values now
    LOG_DEBUG("page {}", static_cast<int>(page));
    mPage = page;
}

// The window's size now.
void PluginWindow::Size_cai(int& width, int& height) const
{
    if (IsInVR()) {
        GetWindowGeometryVR(width, height);
        return;
    }
    int left = 0, top = 0, right = 0, bottom = 0;
    if (IsPoppedOut())
        GetWindowGeometryOS(left, top, right, bottom);
    else
        GetWindowGeometry(left, top, right, bottom);
    width = right - left;
    height = top - bottom;
}

// Draws the step strip, the page and the status line.
void PluginWindow::buildInterface()
{
    // Every text of the window at the size step's base size (13 px, or 15 px when "larger").
    fonts::PushRole_cai(fonts::Role::Regular);
    const bool buttonStep = mPage == Page::ButtonProfiles || mPage == Page::ButtonSets || mPage == Page::ButtonTest;
    const bool leverStep = mPage != Page::Home && !buttonStep;
    if (leverStep && !mCtx.updating && mPage != Page::Profiles)
        mPage = Page::Profiles;                     // the other steps open only in update mode
    if (buttonStep && mPage != Page::ButtonProfiles && !mCtx.buttons.Active_cai())
        mPage = Page::ButtonProfiles;               // Sets and Test need a button profile in use
    if (buttonStep)
        ui_button_steps_cai();
    else if (leverStep)
        ui_steps_cai();
    const float statusH = ImGui::GetFrameHeightWithSpacing() + 2.0f;
    ImGui::BeginChild("##page", ImVec2(0.0f, -statusH));
    switch (mPage) {
        case Page::Profiles: mProfiles.ui_draw_cai(); break;
        case Page::Levers:   mLevers.ui_draw_cai();   break;
        case Page::Mappings: mMappings.ui_draw_cai(); break;
        case Page::Live:     mLive.ui_draw_cai();     break;
        case Page::Events:   mEvents.ui_draw_cai();   break;
        case Page::Home:     mHome.ui_draw_cai();     break;
        case Page::ButtonProfiles: mButtonProfiles.ui_draw_cai(); break;
        case Page::ButtonSets:     mButtonSets.ui_draw_cai();     break;
        case Page::ButtonTest:     mButtonTest.ui_draw_cai();     break;
    }
    ImGui::EndChild();
    ui_status_cai();
    mAbout.ui_draw_cai();
    fonts::PopRole_cai();
}

// The Home icon: back to Home.
void PluginWindow::ui_home_icon_cai()
{
    if (ui::ui_square_icon_button_cai("##home", ICON_FA_HOME, ImGui::GetFrameHeight()))
        ShowPage_cai(Page::Home);
    ui::ui_tip_cai("Home: Smart Levers, Button Shifter, About");
}

// The step strip.
void PluginWindow::ui_steps_cai()
{
    const profile::Profile* p = mCtx.profiles.Active_cai();
    const bool profileDone = p && mCtx.profiles.Confirmed_cai();
    const bool leversDone = p && p->AttachedLevers_cai() > 0;
    const bool mappingsDone = p && p->ActiveMappings_cai() > 0;   // unsaved changes show on the status line, not here
    const bool liveDone = mCtx.throttles.Status_cai().taking;
    // Events done: one is on, with a real command X-Plane knows (not the sim/none/none placeholder).
    const bool eventsDone = p && std::any_of(p->events.begin(), p->events.end(), [this](const profile::Event& e) {
        return e.enabled && !e.command.empty() && e.command != "sim/none/none" && mCtx.throttles.Events_cai().Find_cai(e.command);
    });
    constexpr const char* kWhy = "Pick a profile and press Update to open this step";
    const ui::Step steps[] = {
        {"Profile", profileDone, true},
        {"Levers", leversDone, mCtx.updating, kWhy},
        {"Mappings", mappingsDone, mCtx.updating, kWhy},
        {"Check live", liveDone, mCtx.updating, kWhy},
        {"Events", eventsDone, mCtx.updating, kWhy},
    };
    ui_home_icon_cai();
    ImGui::SameLine();
    const int current = static_cast<int>(mPage);
    const int clicked = ui::ui_step_strip_cai(steps, 5, current);
    if (clicked >= 0 && clicked <= 4 && clicked != current)
        ShowPage_cai(static_cast<Page>(clicked));
}

// The Button Shifter's step strip.
void PluginWindow::ui_button_steps_cai()
{
    const shifter::ButtonProfile* p = mCtx.buttons.Active_cai();
    constexpr const char* kWhy = "Pick a button profile and press Activate to open this step";
    const ui::Step steps[] = {
        {"Button profile", p != nullptr, true},
        {"Sets", p && p->UsedSlots_cai() > 0, p != nullptr, kWhy},
        {"Test", mCtx.buttonRunner.LastSlot_cai() > 0, p != nullptr, kWhy},
    };
    ui_home_icon_cai();
    ImGui::SameLine();
    const int first = static_cast<int>(Page::ButtonProfiles);
    const int current = static_cast<int>(mPage) - first;
    const int clicked = ui::ui_step_strip_cai(steps, 3, current);
    if (clicked >= 0 && clicked <= 2 && clicked != current)
        ShowPage_cai(static_cast<Page>(first + clicked));
}

// The status line: running or paused, and the last message.
// After a shift, the first cockpit lever waiting for pickup: "Lever A: move to 100 % to pick up Mixture 1" ("" none).
std::string PluginWindow::PickupHint_cai()
{
    const profile::Profile* p = mCtx.profiles.Active_cai();
    if (!p)
        return {};
    const int layer = mCtx.throttles.Layer_cai();
    for (profile::Kind kind : {profile::Kind::Throttle, profile::Kind::Prop, profile::Kind::Mixture}) {
        const engine::WriterStatus& st = mCtx.throttles.StatusOf_cai(kind);
        for (int e = 0; e < st.engines; ++e) {
            if (!st.pending[static_cast<std::size_t>(e)])
                continue;
            for (const profile::Lever& lever : p->levers)
                for (const profile::Mapping& m : lever.mappings)
                    if (m.enabled && m.layer == layer && m.kind == kind
                        && std::find(m.engines.begin(), m.engines.end(), e + 1) != m.engines.end())
                        return fmt::format("{}: move to {:.0f} % to pick up {} {}", lever.name,
                                           st.target[static_cast<std::size_t>(e)] * 100.0f,
                                           kind == profile::Kind::Prop ? "Prop" : kind == profile::Kind::Mixture ? "Mixture" : "Throttle",
                                           e + 1);
        }
    }
    return {};
}

void PluginWindow::ui_status_cai()
{
    const engine::ThrottleStatus& status = mCtx.throttles.Status_cai();
    const bool paused = mCtx.settings.paused;
    if (paused) {
        if (ui::ui_color_button_cai(ICON_FA_PLAY " Resume", ImVec2(0, 0), ui::theme::kSaved))
            mCtx.setPaused(false);
    } else if (ui::ui_color_button_cai(ICON_FA_PAUSE " Pause", ImVec2(0, 0), ui::theme::kButtonOff)) {
        mCtx.setPaused(true);
    }
    ImGui::SameLine();
    // The size button at the right end of the line.
    // It shows what a click gives: A+ (larger) on the default size, A- (default) on the larger one.
    const bool last = mCtx.settings.window.sizeStep + 1 >= info::kSizeSteps;
    const char* sizeLabel = last ? "A-##size" : "A+##size";
    const float sizeW = ImGui::CalcTextSize("A+").x + ImGui::GetStyle().FramePadding.x * 2.0f;
    const float lineEnd = ImGui::GetContentRegionMax().x;
    // The badge before it: on Smart Levers' pages the shift layer ("L2/3", profiles with 2+ layers), on the
    // Button Shifter page the set ("S2/3 ALT", button profiles with 2+ sets); a click = the next one.
    const profile::Profile* active = mCtx.profiles.Active_cai();
    const int layers = active ? active->layers : 1;
    const shifter::ButtonProfile* buttons = mCtx.buttons.Active_cai();
    const int sets = buttons ? static_cast<int>(buttons->sets.size()) : 1;
    const bool showLayer = layers > 1 && (mPage == Page::Mappings || mPage == Page::Live || mPage == Page::Events);
    const bool showSet = sets > 1 && (mPage == Page::ButtonProfiles || mPage == Page::ButtonSets || mPage == Page::ButtonTest);
    std::string badge;
    if (showLayer)
        badge = fmt::format(ICON_FA_LAYER_GROUP " L{}/{}##badge", mCtx.throttles.Layer_cai(), layers);
    else if (showSet) {
        const int set = mCtx.buttonRunner.Set_cai();
        std::string name = buttons->sets[static_cast<std::size_t>(set - 1)].name;
        if (name.size() > 8)
            name = name.substr(0, 8);
        badge = fmt::format(ICON_FA_TH_LARGE " S{}/{} {}##badge", set, sets, name);
    }
    const float badgeW = badge.empty() ? 0.0f
                                       : ImGui::CalcTextSize(showSet ? ICON_FA_TH_LARGE " S20/20 WWWWWWWW" : ICON_FA_LAYER_GROUP " L4/4").x
                                             + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x;
    const float textW = std::max(40.0f, lineEnd - ImGui::GetCursorPosX() - sizeW - badgeW - ImGui::GetStyle().ItemSpacing.x);
    const float textX = ImGui::GetCursorPosX();
    if (!badge.empty()) {
        ImGui::SetCursorPosX(lineEnd - sizeW - badgeW);
        if (ui::ui_color_button_cai(badge.c_str(), ImVec2(badgeW - ImGui::GetStyle().ItemSpacing.x, 0), ui::theme::kChanged)) {
            if (showLayer)
                mCtx.throttles.Shift_cai().Next_cai(layers);
            else
                mCtx.buttonRunner.Shift_cai().Next_cai(sets);
        }
        ui::ui_tip_cai(showLayer ? fmt::format("Shift layer {} of {}: the levers drive this layer's mappings. Click, or the command "
                                               "smart_levers/shift/next, for the next layer.",
                                               mCtx.throttles.Layer_cai(), layers)
                                 : fmt::format("Button set {} of {}: the slots run this set's actions. Click, or the command "
                                               "smart_levers/set/next, for the next set.",
                                               mCtx.buttonRunner.Set_cai(), sets));
        ImGui::SameLine();
    }
    ImGui::SetCursorPosX(lineEnd - sizeW);
    if (ui::ui_button_cai(sizeLabel, ImVec2(sizeW, 0)) && mCtx.setSizeStep)
        mCtx.setSizeStep(last ? 0 : mCtx.settings.window.sizeStep + 1);
    ui::ui_tip_cai(last ? "Default window and text" : "Larger window and text");
    ImGui::SameLine(textX);
    ImGui::AlignTextToFramePadding();
    if (mCtx.message != mShownMessage) {               // a new message: shown for 8 seconds
        mShownMessage = mCtx.message;
        mMessageSince = ImGui::GetTime();
    } else if (!mCtx.message.empty() && ImGui::GetTime() - mMessageSince > 8.0) {
        mCtx.message.clear();
        mShownMessage.clear();
    }
    if (!mCtx.message.empty()) {
        ui::ui_text_ellipsis_cai(mCtx.message, textW, mCtx.messageIsError ? &ui::theme::kErrorText : &ui::theme::kText);
        return;
    }
    // The Button Shifter's pages: the button profile and the set in use.
    if (mPage == Page::ButtonProfiles || mPage == Page::ButtonSets || mPage == Page::ButtonTest) {
        const shifter::ButtonProfile* b = mCtx.buttons.Active_cai();
        if (!b) {
            ui::ui_text_ellipsis_cai("No button profile in use: the slot buttons do nothing", textW, &ui::theme::kChangedText);
            return;
        }
        const int set = mCtx.buttonRunner.Set_cai();
        const std::string setName = set >= 1 && set <= static_cast<int>(b->sets.size()) ? b->sets[static_cast<std::size_t>(set - 1)].name : std::string();
        const bool changed = mCtx.buttons.Changed_cai();
        ui::ui_text_ellipsis_cai(fmt::format("\"{}\" in use - set {}/{} {}{}", b->name, set, b->sets.size(), setName,
                                             changed ? " - unsaved changes" : ""),
                                 textW, changed ? &ui::theme::kChangedText : &ui::theme::kSavedText);
        return;
    }
    const profile::Profile* p = mCtx.profiles.Active_cai();
    std::string line;
    if (mCtx.updating && p) {
        // Update mode: which profile, and whether it has unsaved changes (on every step).
        line = fmt::format("Updating: \"{}\"{}{}", p->name, mCtx.profiles.Changed_cai() ? " - unsaved changes" : "",
                           paused ? " (paused)" : "");
        ui::ui_text_ellipsis_cai(line, textW, mCtx.profiles.Changed_cai() ? &ui::theme::kChangedText : &ui::theme::kSavedText);
        return;
    }
    const std::string pickup = PickupHint_cai();
    if (!paused && !pickup.empty()) {
        ui::ui_text_ellipsis_cai(pickup, textW, &ui::theme::kChangedText);
        return;
    }
    if (paused)
        line = "Paused: the levers are X-Plane's";
    else if (status.taking)
        line = fmt::format("Running: \"{}\"{}", p ? p->name : std::string(), mCtx.profiles.Changed_cai() ? " (not saved)" : "");
    else if (!p)
        line = "No profile in use";
    else if (!mCtx.profiles.Confirmed_cai())
        line = fmt::format("\"{}\" waits for Update on this aircraft (step 1)", p->name);
    else
        line = fmt::format("\"{}\": no mapping on", p->name);
    ui::ui_text_ellipsis_cai(line, textW, status.taking ? &ui::theme::kSavedText : &ui::theme::kTextDim);
}

} // namespace sl
