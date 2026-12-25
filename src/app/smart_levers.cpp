// smart_levers - X-Plane plugin entry points
//
// Registers the commands smart_levers/toggle_main_window, smart_levers/pause_toggle and
// smart_levers/vr/bring_window_to_me, with Plugins > Smart Levers menu items, and the shift commands
// smart_levers/shift/next, previous, layer_1..4, hold_1..4 with the dataref smart_levers/shift/layer. A flight loop reads
// the axes and writes the throttles every frame, so the levers work while the window is closed.
// The XPlugin* names are required by X-Plane, so they keep their names.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "XPLMDefs.h"
#include "XPLMDisplay.h"
#include "XPLMMenus.h"
#include "XPLMPlugin.h"
#include "XPLMProcessing.h"
#include "XPLMDataAccess.h"
#include "XPLMUtilities.h"

#include "fmt/format.h"
#include "imgui.h"
#include "ImgWindow.h"

#include "core/Globals.h"
#include "app/PluginWindow.h"
#include "app/overlay/PickupOverlay.h"
#include "core/aircraft/Cockpit.h"
#include "shifter/engine/ButtonRunner.h"
#include "shifter/model/ButtonProfileSet.h"
#include "core/SharedInfo.h"
#include "levers/engine/Axes.h"
#include "levers/engine/ThrottleWriter.h"
#include "core/log/Log.h"
#include "levers/model/ProfileSet.h"
#include "core/settings/Settings.h"
#include "core/ui/Fonts.h"
#include "core/util/Utils.h"
#include "core/xp/XPlane.h"

namespace {

using sl::PluginWindow;

sl::settings::Settings                   gSettings;      // smart_levers.ini
std::unique_ptr<sl::profile::ProfileSet> gProfiles;      // the profiles (made in XPluginStart, once the folder is known)
sl::engine::Axes                         gAxes;          // the joystick axes, read every frame
std::unique_ptr<sl::engine::ThrottleWriter> gThrottles;  // writes the throttles while enabled
std::unique_ptr<PluginWindow>            gWindow;
std::unique_ptr<sl::PickupOverlay>       gOverlay;       // the pickup helper (after a shift)
std::unique_ptr<sl::shifter::ButtonProfileSet> gButtons;          // Button Shifter: the button profiles
std::unique_ptr<sl::shifter::ButtonRunner>     gButtonRunner;     // Button Shifter: its commands, the set in use
sl::aircraft::Cockpit                          gCockpit;          // the loaded aircraft's cockpit names (lookup lists)
XPLMCommandRef                           gCmdToggle = nullptr;
XPLMCommandRef                           gCmdBringWindow = nullptr;
XPLMCommandRef                           gCmdPause = nullptr;
XPLMCommandRef                           gCmdTextSize = nullptr;
XPLMMenuID                               gMenu = nullptr;
XPLMDataRef                              gLayerRef = nullptr;   // smart_levers/shift/layer (read-only)

// The shift commands: refcon = what it does.
enum ShiftAction : int { kShiftNext = 1, kShiftPrevious, kShiftLayer, kShiftHold };
struct ShiftCommand {
    XPLMCommandRef ref = nullptr;
    int            action = 0;
    int            layer = 0;      // kShiftLayer / kShiftHold: which layer
};
std::vector<ShiftCommand> gShiftCommands;   // made once, in XPluginStart; never moved after
int                                      gReshowMain = 0;   // VR: frames until the window shows again

// Pauses (true: the levers back to X-Plane) or resumes; saved in [run].
void SetPaused_cai(bool paused)
{
    if (gSettings.paused == paused)
        return;
    gSettings.paused = paused;
    std::string error;
    gSettings.Save_cai(error);
    if (paused && gThrottles)
        gThrottles->Release_cai("paused");
    LOG_INFO("levers {}", paused ? "paused: given back to X-Plane" : "resumed");
    if (gWindow)
        gWindow->Say_cai(paused ? "Paused: the levers are X-Plane's" : "Resumed");
}

// Remembers the window's size for the current size step (2D and VR share it).
void RememberSize_cai()
{
    if (!gWindow)
        return;
    int width = 0, height = 0;
    gWindow->Size_cai(width, height);
    if (width >= sl::info::kWindowMinWidth && height >= sl::info::kWindowMinHeight && gSettings.window.Remember_cai(width, height)) {
        std::string error;
        gSettings.Save_cai(error);
        LOG_DEBUG("window size {} x {} saved ({})", width, height, sl::info::kSizeStepNames[gSettings.window.sizeStep]);
    }
}

// Switches the text and window size: 0 default, 1 larger. The open window is resized at once.
void SetSizeStep_cai(int step)
{
    step = std::clamp(step, 0, sl::info::kSizeSteps - 1);
    if (step == gSettings.window.sizeStep)
        return;
    RememberSize_cai();                       // the size used at the old step
    gSettings.window.sizeStep = step;
    sl::fonts::SetSizeStep_cai(step);
    std::string error;
    gSettings.Save_cai(error);
    LOG_INFO("text size: {}", sl::info::kSizeStepNames[step]);
    if (!gWindow)
        return;
    ImGuiContext* prevContext = ImGui::GetCurrentContext();
    const int width = gSettings.window.Width_cai(), height = gSettings.window.Height_cai();
    if (gWindow->IsInVR()) {
        gWindow->SetWindowGeometryVR(width, height);
    } else if (gWindow->IsPoppedOut()) {
        int left = 0, top = 0, right = 0, bottom = 0;
        gWindow->GetWindowGeometryOS(left, top, right, bottom);
        gWindow->SetWindowGeometryOS(left, top, left + width, top - height);
    } else {
        int left = 0, top = 0, right = 0, bottom = 0;      // the top-left corner stays
        gWindow->GetWindowGeometry(left, top, right, bottom);
        gWindow->SetWindowGeometry(left, top, left + width, top - height);
    }
    gWindow->Say_cai(step == 0 ? "Text size: default" : "Text size: larger");
    if (prevContext)
        ImGui::SetCurrentContext(prevContext);
}

// Shows or hides the window (created on first use).
void ToggleWindow_cai()
{
    ImGuiContext* prevContext = ImGui::GetCurrentContext();
    if (!gWindow) {
        const int width = gSettings.window.Width_cai(), height = gSettings.window.Height_cai();
        gWindow = std::make_unique<PluginWindow>(*gProfiles, gSettings, gAxes, *gThrottles, *gButtons, *gButtonRunner, gCockpit, SetPaused_cai,
                                                 SetSizeStep_cai, width, height);
        gWindow->SetVisible(true);          // moves itself into VR when VR is on
        gWindow->BringWindowToFront();
        LOG_DEBUG("window created {} x {} (in VR: {})", width, height, gWindow->IsInVR());
    } else {
        const bool show = !gWindow->GetVisible();
        if (!show)
            RememberSize_cai();
        gWindow->SetVisible(show);
        if (show && !gWindow->IsPoppedOut())
            gWindow->BringWindowToFront();
        LOG_DEBUG("window {}", show ? "shown" : "hidden");
    }
    if (prevContext)
        ImGui::SetCurrentContext(prevContext);
}

// Brings the window in front of me: closed, it opens; in VR it closes and opens again on the
// next frames, where X-Plane places it in front of me; in 2D it comes to the front.
void BringWindow_cai()
{
    if (!gWindow || !gWindow->GetVisible()) {
        ToggleWindow_cai();
        return;
    }
    ImGuiContext* prevContext = ImGui::GetCurrentContext();
    if (gWindow->IsInVR()) {
        gWindow->SetVisible(false);
        gReshowMain = 2;
    } else if (!gWindow->IsPoppedOut()) {
        gWindow->BringWindowToFront();
    }
    if (prevContext)
        ImGui::SetCurrentContext(prevContext);
}

// Reads the user's aircraft and tells the profiles (a new one waits for a confirmation).
void ReadAircraft_cai()
{
    sl::profile::Aircraft aircraft;
    if (const auto user = sl::xp::GetUserAircraft_cai()) {
        aircraft.name = user->displayName;
        std::error_code ec;
        const std::filesystem::path relative = std::filesystem::relative(user->acfFile, sl::Globals::get_cai().xplaneFolder, ec);
        std::string acf = sl::Utils::Utf8_cai(ec || relative.empty() ? user->acfFile : relative);
        for (char& c : acf)
            if (c == '\\')
                c = '/';
        aircraft.acf = acf;
        gCockpit.AircraftLoaded_cai(user->acfFile, user->displayName);   // read in the background, or from the cache
    }
    aircraft.engines = gThrottles ? gThrottles->Engines_cai() : 0;
    gProfiles->SetAircraft_cai(aircraft);
    if (gButtons && !aircraft.acf.empty())
        gButtons->AircraftLoaded_cai(aircraft.acf);     // its own button profile, or the default
}

// Every frame: the axes, then the throttles; then window actions asked for while it drew.
float FlightLoop_cai(float, float, int, void*)
{
    sl::log::FlushMirror_cai();
    gAxes.Refresh_cai();
    if (gThrottles && gProfiles) {
        const bool run = !gSettings.paused && gProfiles->Confirmed_cai();
        gThrottles->Tick_cai(gProfiles->Active_cai(), gAxes.Values_cai(), run);
        if (gOverlay)
            gOverlay->Update_cai(sl::Globals::get_cai().inVr);
    }
    if (gButtonRunner)
        gButtonRunner->Tick_cai(XPLMGetElapsedTime());
    gCockpit.Poll_cai();                           // a finished cockpit scan     // held buttons repeat (not stopped by Pause: that is for the levers)
    if (gReshowMain > 0 && --gReshowMain == 0 && gWindow) {
        ImGuiContext* prevContext = ImGui::GetCurrentContext();
        gWindow->SetVisible(true);             // shown again, X-Plane places it in front of me (VR)
        if (prevContext)
            ImGui::SetCurrentContext(prevContext);
    }
    return -1.0f;                              // again next frame
}

// The commands' handler.
int CommandHandler_cai(XPLMCommandRef cmd, XPLMCommandPhase phase, void*)
{
    if (phase != xplm_CommandBegin)
        return 0;
    if (cmd == gCmdToggle)
        ToggleWindow_cai();
    else if (cmd == gCmdBringWindow)
        BringWindow_cai();
    else if (cmd == gCmdPause)
        SetPaused_cai(!gSettings.paused);
    else if (cmd == gCmdTextSize)
        SetSizeStep_cai((gSettings.window.sizeStep + 1) % sl::info::kSizeSteps);
    return 0;   // consumed
}

// The shift commands' handler: next / previous / a layer / hold a layer.
int ShiftHandler_cai(XPLMCommandRef, XPLMCommandPhase phase, void* refcon)
{
    const auto* command = static_cast<const ShiftCommand*>(refcon);
    if (!command || !gThrottles)
        return 0;
    const sl::profile::Profile* p = gProfiles ? gProfiles->Active_cai() : nullptr;
    const int layers = p ? p->layers : 1;
    sl::Shift& shift = gThrottles->Shift_cai();
    const int before = shift.Layer_cai();
    if (phase == xplm_CommandBegin) {
        switch (command->action) {
            case kShiftNext:     shift.Next_cai(layers); break;
            case kShiftPrevious: shift.Previous_cai(layers); break;
            case kShiftLayer:    shift.Set_cai(command->layer, layers); break;
            case kShiftHold:     shift.HoldBegin_cai(command->layer, layers); break;
            default: break;
        }
    } else if (phase == xplm_CommandEnd && command->action == kShiftHold) {
        shift.HoldEnd_cai(command->layer);
    }
    if (shift.Layer_cai() != before)
        LOG_INFO("shift: layer {} of {}", shift.Layer_cai(), layers);
    return 0;   // consumed
}

// smart_levers/shift/layer: the layer the levers drive now.
int LayerDataref_cai(void*)
{
    return gThrottles ? gThrottles->Layer_cai() : 1;
}

// Makes the shift commands and the layer dataref.
void RegisterShift_cai()
{
    gShiftCommands.reserve(2 + 2 * sl::profile::kMaxLayers);     // refcons point into it: no reallocation
    auto lmbda_make = [](const std::string& name, const std::string& desc, int action, int layer) {
        gShiftCommands.push_back(ShiftCommand{XPLMCreateCommand(name.c_str(), desc.c_str()), action, layer});
        XPLMRegisterCommandHandler(gShiftCommands.back().ref, ShiftHandler_cai, 1, &gShiftCommands.back());
    };
    lmbda_make("smart_levers/shift/next", "Smart Levers: next shift layer (round)", kShiftNext, 0);
    lmbda_make("smart_levers/shift/previous", "Smart Levers: previous shift layer (round)", kShiftPrevious, 0);
    for (int l = 1; l <= sl::profile::kMaxLayers; ++l)
        lmbda_make(fmt::format("smart_levers/shift/layer_{}", l), fmt::format("Smart Levers: shift to layer {}", l), kShiftLayer, l);
    for (int l = 1; l <= sl::profile::kMaxLayers; ++l)
        lmbda_make(fmt::format("smart_levers/shift/hold_{}", l),
                   fmt::format("Smart Levers: layer {} while held, then back", l), kShiftHold, l);
    gLayerRef = XPLMRegisterDataAccessor("smart_levers/shift/layer", xplmType_Int, 0, LayerDataref_cai, nullptr, nullptr, nullptr,
                                         nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
}

// Keeps the window usable when X-Plane enters / leaves VR.
void FollowVr_cai(int msg)
{
    sl::Globals::get_cai().inVr = msg == XPLM_MSG_ENTERED_VR;
    if (!gWindow || !gWindow->GetVisible())
        return;
    if (msg == XPLM_MSG_ENTERED_VR) {
        if (!gWindow->IsPoppedOut())
            gWindow->SetWindowPositioningMode(xplm_WindowVR);
    } else if (msg == XPLM_MSG_EXITING_VR && gWindow->IsInVR()) {
        // The 2D geometry is lost while in VR: back to the middle of the screen, the same size.
        const int width = gSettings.window.Width_cai(), height = gSettings.window.Height_cai();
        const WindowGeometry centered = WindowGeometry::Centered(width, height);
        gWindow->SetWindowPositioningMode(xplm_WindowPositionFree);
        gWindow->SetWindowGeometry(centered.left, centered.top, centered.right, centered.bottom);
    }
}

} // namespace

// --- X-Plane plugin interface (names required by X-Plane) ------------------------------

PLUGIN_API int XPluginStart(char* outName, char* outSig, char* outDesc)
{
    std::snprintf(outName, 256, "%s %s.%s", sl::info::kPluginName.data(), sl::info::kVersion.data(), sl::info::kBuild.data());
    std::snprintf(outSig, 256, "%s", sl::info::kPluginId.data());
    std::snprintf(outDesc, 256, "%s", sl::info::kPluginDesc.data());

    XPLMEnableFeature("XPLM_USE_NATIVE_PATHS", 1);

    sl::Globals& globals  = sl::Globals::get_cai();
    globals.pluginFolder  = sl::xp::GetPluginFolder_cai();
    globals.xplaneFolder  = sl::xp::GetXPlaneFolder_cai();
    globals.xplaneVersion = sl::xp::GetXPlaneVersion_cai();

    sl::log::SetMirrorSink_cai(XPLMDebugString, true);    // X-Plane's Log.txt: warnings, errors and the start line
    sl::log::SetMirrorLevel_cai(sl::log::Level::Warning);
    sl::log::Init_cai(sl::info::kPluginId, globals.pluginFolder);
    LOG_INFO("{} version {}.{} starting in X-Plane {}, log file: {}", sl::info::kPluginName, sl::info::kVersion, sl::info::kBuild,
             globals.xplaneVersion, sl::Utils::Utf8_cai(sl::log::GetLogFilePath_cai()));
    sl::log::Mirror_cai(fmt::format("version {}.{}, its log: {}", sl::info::kVersion, sl::info::kBuild,
                                    sl::Utils::Utf8_cai(sl::log::GetLogFilePath_cai())));

    std::string settingsError;
    gSettings.Load_cai(globals.pluginFolder / std::string(sl::info::kSettingsFile), settingsError);
    if (gSettings.logLevel >= 0)                           // [debug] log_level: info or debug, in any build
        sl::log::SetLevel_cai(gSettings.logLevel == 1 ? sl::log::Level::Debug : sl::log::Level::Info);
    LOG_INFO("log level: {}{}", sl::log::IsEnabled_cai(sl::log::Level::Debug) ? "debug" : "info",
             gSettings.logLevel < 0 ? " (the build's default)" : "");
    gSettings.window.sizeStep = std::clamp(gSettings.window.sizeStep, 0, sl::info::kSizeSteps - 1);
    sl::fonts::SetSizeStep_cai(gSettings.window.sizeStep);
    if (const int moved = globals.MoveOldProfiles_cai(); moved > 0)
        LOG_INFO("{} lever profile(s) moved to {} (0.2 layout)", moved, globals.profilesFolder_cai().string());
    gProfiles = std::make_unique<sl::profile::ProfileSet>(gSettings, globals.profilesFolder_cai());
    gProfiles->Load_cai();
    gButtons = std::make_unique<sl::shifter::ButtonProfileSet>(gSettings, globals.buttonProfilesFolder_cai());
    gButtons->Load_cai();
    gButtonRunner = std::make_unique<sl::shifter::ButtonRunner>(*gButtons);
    gButtonRunner->Register_cai();
    gCockpit.SetFolders_cai(globals.pluginFolder, globals.pluginFolder / std::string(sl::info::kCacheFolder));                      // smart_levers/button/01..16, smart_levers/set/...
    XPLMRegisterFlightLoopCallback(FlightLoop_cai, -1.0f, nullptr);

    gCmdToggle = XPLMCreateCommand(sl::info::kCmdToggle.data(), sl::info::kCmdToggleDesc.data());
    XPLMRegisterCommandHandler(gCmdToggle, CommandHandler_cai, 1, nullptr);
    gCmdBringWindow = XPLMCreateCommand(sl::info::kCmdBringWindow.data(), sl::info::kCmdBringWindowDesc.data());
    XPLMRegisterCommandHandler(gCmdBringWindow, CommandHandler_cai, 1, nullptr);
    gCmdPause = XPLMCreateCommand(sl::info::kCmdPause.data(), sl::info::kCmdPauseDesc.data());
    XPLMRegisterCommandHandler(gCmdPause, CommandHandler_cai, 1, nullptr);
    gCmdTextSize = XPLMCreateCommand(sl::info::kCmdTextSize.data(), sl::info::kCmdTextSizeDesc.data());
    XPLMRegisterCommandHandler(gCmdTextSize, CommandHandler_cai, 1, nullptr);
    RegisterShift_cai();

    const int slot = XPLMAppendMenuItem(XPLMFindPluginsMenu(), sl::info::kPluginName.data(), nullptr, 0);
    gMenu = XPLMCreateMenu(sl::info::kPluginName.data(), XPLMFindPluginsMenu(), slot, nullptr, nullptr);
    XPLMAppendMenuItemWithCommand(gMenu, sl::info::kMenuToggle.data(), gCmdToggle);
    XPLMAppendMenuItemWithCommand(gMenu, sl::info::kMenuPause.data(), gCmdPause);
    XPLMAppendMenuItemWithCommand(gMenu, sl::info::kMenuTextSize.data(), gCmdTextSize);

    LOG_INFO("started");
    return 1;
}

PLUGIN_API void XPluginStop(void)
{
    XPLMUnregisterFlightLoopCallback(FlightLoop_cai, nullptr);
    gCockpit.Stop_cai();                                // no scan thread left running (joined here, not at unload)
    gButtonRunner.reset();                              // its commands and dataref go with it
    gButtons.reset();
    for (XPLMCommandRef* cmd : {&gCmdToggle, &gCmdBringWindow, &gCmdPause, &gCmdTextSize}) {
        if (*cmd) {
            XPLMUnregisterCommandHandler(*cmd, CommandHandler_cai, 1, nullptr);
            *cmd = nullptr;
        }
    }
    for (ShiftCommand& command : gShiftCommands)
        XPLMUnregisterCommandHandler(command.ref, ShiftHandler_cai, 1, &command);
    gShiftCommands.clear();
    if (gLayerRef) {
        XPLMUnregisterDataAccessor(gLayerRef);
        gLayerRef = nullptr;
    }
    if (gMenu) {
        XPLMDestroyMenu(gMenu);
        gMenu = nullptr;
    }
    if (gProfiles && gProfiles->Changed_cai())
        LOG_WARN("the profile in use had changes that were not saved; they are dropped");
    gProfiles.reset();
    LOG_INFO("stopped");
    sl::log::FlushMirror_cai();
    sl::log::SetMirrorSink_cai(nullptr);   // nothing reaches the SDK after XPluginStop (e.g. from static destructors)
    sl::log::Shutdown_cai();
}

PLUGIN_API int XPluginEnable(void)
{
    sl::fonts::Initialize_cai();
    gThrottles = std::make_unique<sl::engine::ThrottleWriter>();
    {
        ImGuiContext* previous = ImGui::GetCurrentContext();   // the window makes its own ImGui context
        gOverlay = std::make_unique<sl::PickupOverlay>(*gProfiles, *gThrottles, gAxes, gSettings);
        if (previous)
            ImGui::SetCurrentContext(previous);
    }
    ReadAircraft_cai();
    LOG_INFO("enabled{}", gSettings.paused ? " (paused: [run] paused=1)" : "");
    return 1;
}

PLUGIN_API void XPluginDisable(void)
{
    // No drawing happens while disabled, so the window can be deleted directly.
    gOverlay.reset();                               // it refers to the writer: gone first
    if (gButtonRunner)
        gButtonRunner->StopAll_cai();               // no button command stays held
    if (gThrottles)
        gThrottles->Release_cai("the plugin was disabled");
    gThrottles.reset();
    RememberSize_cai();
    gWindow.reset();
    sl::fonts::Shutdown_cai();
    LOG_INFO("disabled");
}

PLUGIN_API void XPluginReceiveMessage(XPLMPluginID, int msg, void* param)
{
    switch (msg) {
        case XPLM_MSG_ENTERED_VR:
        case XPLM_MSG_EXITING_VR:
            LOG_DEBUG("{} VR", msg == XPLM_MSG_ENTERED_VR ? "entered" : "exiting");
            FollowVr_cai(msg);
            break;
        case XPLM_MSG_PLANE_LOADED:
            // param is the plane index; 0 = the user's aircraft.
            if (reinterpret_cast<intptr_t>(param) == 0 && gProfiles) {
                if (gThrottles) {
                    gThrottles->Release_cai("an aircraft was loaded");
                    gThrottles->Shift_cai().Reset_cai();     // a new flight starts in layer 1
                }
                ReadAircraft_cai();
            }
            break;
        default:
            break;
    }
}
