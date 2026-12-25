// smart_levers - the plugin's main window
//
// One ImgWindow: the step strip on top (1 Profile > 2 Levers > 3 Mappings > 4 Check live >
// 5 Events), the page of the step in the middle, and a status line at the bottom (running or
// paused, the last message). The size comes from smart_levers.ini ([window], 2D and VR alike),
// resizable between info::kWindowMin* and info::kWindowMax*.

#pragma once

#include "ImgWindow.h"

#include "app/PageContext.h"
#include "app/about/AboutPopup.h"
#include "levers/pages/levers/LeversPage.h"
#include "levers/pages/events/EventsPage.h"
#include "levers/pages/live/LivePage.h"
#include "levers/pages/mappings/MappingsPage.h"
#include "levers/pages/profiles/ProfilesPage.h"

namespace sl {

class PluginWindow : public ImgWindow {
public:
    PluginWindow(profile::ProfileSet& profiles, settings::Settings& settings, engine::Axes& axes,
                 engine::ThrottleWriter& throttles, std::function<void(bool)> setPaused, std::function<void(int)> setSizeStep,
                 int width, int height);
    ~PluginWindow() override = default;

    PluginWindow(const PluginWindow&)            = delete;
    PluginWindow& operator=(const PluginWindow&) = delete;

    // Shows `page`.
    void ShowPage_cai(Page page);
    // The window's size now (2D or VR), to save it.
    void Size_cai(int& width, int& height) const;
    // A line for the status bar (e.g. from a command).
    void Say_cai(const std::string& text) { mCtx.Say_cai(text); }

protected:
    ImGuiWindowFlags_ beforeBegin() override;
    void buildInterface() override;

private:
    // The step strip.
    void ui_steps_cai();
    // The status line.
    void ui_status_cai();
    // After a shift, the first cockpit lever waiting for pickup, as a status line ("" none).
    std::string PickupHint_cai();

    PageContext         mCtx;
    Page                mPage = Page::Profiles;
    pages::ProfilesPage mProfiles;
    pages::LeversPage   mLevers;
    pages::MappingsPage mMappings;
    pages::LivePage     mLive;
    pages::EventsPage   mEvents;
    pages::AboutPopup   mAbout;
    std::string         mShownMessage;      // the message on the status line, and since when
    double              mMessageSince = 0.0;
};

} // namespace sl
