// smart_levers - the About popup

#include "about/AboutPopup.h"

#include <algorithm>
#include <string>
#include <vector>

#include "fmt/format.h"
#include "imgui.h"
#include "ImgWindow.h"
#include "IconsFontAwesome5.h"
#include "XPLMDefs.h"

#include "Globals.h"
#include "SharedInfo.h"
#include "shared/log/Log.h"
#include "shared/settings/Settings.h"
#include "shared/ui/Fonts.h"
#include "shared/ui/Clipboard.h"
#include "shared/ui/Theme.h"
#include "shared/ui/Widgets.h"
#include "shared/util/Libraries.h"
#include "shared/util/Utils.h"

namespace sl::pages {

namespace {

constexpr const char* kPopupAbout = "About Smart Levers";

} // namespace

AboutPopup::AboutPopup(PageContext& context) : mCtx(context)
{
}

// Draws the popup while open.
void AboutPopup::ui_draw_cai()
{
    if (mOpen) {
        ImGui::OpenPopup(kPopupAbout);
        mOpen = false;
    }
    // Inside the window (VR: a popup cannot go past its edges), no taller than it: the content scrolls.
    const ImVec2 winPos = ImGui::GetWindowPos(), winSize = ImGui::GetWindowSize();
    const ImVec2 size(std::min(winSize.x - 30.0f, ui::Px_cai(460.0f)), winSize.y - 30.0f);
    ImGui::SetNextWindowPos(ImVec2(winPos.x + winSize.x * 0.5f, winPos.y + winSize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    if (!ImGui::BeginPopupModal(kPopupAbout, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
        return;
    const float closeH = ImGui::GetFrameHeightWithSpacing() + 4.0f;
    ImGui::BeginChild("##aboutBody", ImVec2(0.0f, -closeH));
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted(info::kPluginName.data());
    fonts::PopRole_cai();
    ImGui::TextDisabled("Version %s.%s - profile format %d", info::kVersion.data(), info::kBuild.data(), info::kProfileFormat);
    ImGui::Separator();
    // The plugin log's detail: saved in [debug], applies at once.
    {
        const bool detailed = log::IsEnabled_cai(log::Level::Debug);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Plugin log:");
        ImGui::SameLine();
        int choice = detailed ? 1 : 0;
        bool picked = ImGui::RadioButton("Normal##loglevel", &choice, 0);
        ImGui::SameLine();
        picked |= ImGui::RadioButton("Detailed##loglevel", &choice, 1);
        if (picked && (choice == 1) != detailed) {
            mCtx.settings.logLevel = choice;
            log::SetLevel_cai(choice == 1 ? log::Level::Debug : log::Level::Info);
            std::string error;
            mCtx.settings.Save_cai(error);
            LOG_INFO("log level: {} (About box)", choice == 1 ? "debug" : "info");
        }
        ImGui::SameLine();
        ui::ui_help_marker_cai("Detailed adds more to smart_levers.log (larger file). Saved; applies at once.");
    }
    // Text and window size.
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Text size:");
        ImGui::SameLine();
        int step = mCtx.settings.window.sizeStep;
        bool picked = ImGui::RadioButton("Default##size", &step, 0);
        ImGui::SameLine();
        picked |= ImGui::RadioButton("Larger##size", &step, 1);
        if (picked && mCtx.setSizeStep)
            mCtx.setSizeStep(step);
        ImGui::SameLine();
        ui::ui_help_marker_cai("Larger: every text 1 px bigger and the window about 12 % bigger, in 2D and VR. Each size "
                               "remembers its own window size. Also the A / A+ button at the bottom right, and the command "
                               "smart_levers/toggle_text_size.");
    }
    // The profiles folder.
    const std::string folder = Utils::Utf8_cai(Globals::get_cai().profilesFolder_cai());
    ImGui::TextUnformatted("Profiles folder:");
    ui::ui_wrapped_text_cai(folder, &ui::theme::kTextDim);
    if (ui::ui_button_cai(ICON_FA_COPY " Copy the path", ImVec2(0, 0), ui::CanCopy_cai()))
        mCtx.Say_cai(ui::Copy_cai(folder) ? "Copied the profiles folder" : "Could not copy", !ui::CanCopy_cai());
    ImGui::Separator();
    ImGui::TextUnformatted(fmt::format("Designed by {}", info::kDesignedBy).c_str());
    ImGui::TextUnformatted(fmt::format("Coded by {}", info::kCodedBy).c_str());
    ui::ui_donate_button_cai("about", ImVec2(ui::Px_cai(140.0f), 0.0f));
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Smart Levers is free. A donation helps.");
    // The libraries we build with (versions from their headers).
    if (ImGui::CollapsingHeader("Libraries")) {
        std::vector<util::Library> libraries = {
            {"Dear ImGui", IMGUI_VERSION, "MIT", "the windows"},
            {"ImgWindow", IMGWINDOW_VERSION, "BSD-2-Clause", "ImGui in X-Plane windows"},
            {"X-Plane SDK", fmt::format("{}.{}.{}", kXPLM_Version / 100, kXPLM_Version / 10 % 10, kXPLM_Version % 10),
             "Laminar Research", "the X-Plane plugin API"},
        };
        for (auto& library : util::CoreLibraries_cai())
            libraries.push_back(std::move(library));
        if (ImGui::BeginTable("##libraries", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
            for (const util::Library& library : libraries) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(library.name.c_str());
                ImGui::TableSetColumnIndex(1);
                ImGui::TextDisabled("%s", library.version.empty() ? "-" : library.version.c_str());
                ImGui::TableSetColumnIndex(2);
                ImGui::TextDisabled("%s - %s", library.license.c_str(), library.use.c_str());
            }
            ImGui::EndTable();
        }
        ui::ui_wrapped_text_cai(std::string(info::kIconCredit), &ui::theme::kTextDim);
    }
    ImGui::EndChild();
    if (ui::ui_button_cai("Close", ImVec2(ImGui::GetContentRegionAvail().x, 0.0f)))
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

} // namespace sl::pages
