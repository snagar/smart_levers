// smart_levers - Home: where the window opens - two large tiles, Smart Levers and Button Shifter

#include "app/home/HomePage.h"

#include <algorithm>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"

#include "core/settings/Settings.h"
#include "core/ui/Fonts.h"
#include "core/ui/Theme.h"
#include "core/ui/Widgets.h"
#include "levers/engine/ThrottleWriter.h"
#include "levers/model/ProfileSet.h"
#include "shifter/engine/ButtonRunner.h"
#include "shifter/model/ButtonProfileSet.h"

namespace sl::pages {

HomePage::HomePage(PageContext& context) : mCtx(context)
{
}

// One tile.
bool HomePage::ui_tile_cai(const char* id, const char* icon, const char* title, const char* what, const std::string& state,
                           bool stateOk, float width, float height)
{
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 end(at.x + width, at.y + height);
    draw->AddRectFilled(at, end, ImGui::GetColorU32(ui::theme::kPanelBgDark), 8.0f);
    draw->AddRect(at, end, ImGui::GetColorU32(hovered ? ui::theme::kText : ui::theme::kTextDim), 8.0f, 0, hovered ? 2.0f : 1.0f);
    // The lines, centred: icon, title, what it does, its state.
    float y = at.y + height * 0.16f;
    auto lmbda_line = [&](const char* text, float size, const ImVec4& color, ImFont* font) {
        const ImVec2 ts = font->CalcTextSizeA(size, width - 20.0f, width - 20.0f, text);
        draw->AddText(font, size, ImVec2(at.x + (width - ts.x) * 0.5f, y), ImGui::GetColorU32(color), text, nullptr, width - 20.0f);
        y += ts.y + size * 0.45f;
    };
    ImFont* font = ImGui::GetFont();
    const float base = ImGui::GetFontSize();
    lmbda_line(icon, base * 2.6f, ui::theme::kText, font);
    fonts::PushRole_cai(fonts::Role::Title);
    lmbda_line(title, ImGui::GetFontSize() * 1.25f, ui::theme::kText, ImGui::GetFont());
    fonts::PopRole_cai();
    lmbda_line(what, base, ui::theme::kTextDim, font);
    y += base * 0.4f;
    lmbda_line(fmt::format("{} {}", stateOk ? ICON_FA_CIRCLE : ICON_FA_CIRCLE_NOTCH, state).c_str(), base,
               stateOk ? ui::theme::kSavedText : ui::theme::kTextDim, font);
    return clicked;
}

// Draws the page.
void HomePage::ui_draw_cai()
{
    const float gap = ImGui::GetStyle().ItemSpacing.x * 2.0f;
    const float footer = ImGui::GetFrameHeightWithSpacing() + 8.0f;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float tileW = (avail.x - gap) * 0.5f;
    const float tileH = std::max(ui::Px_cai(120.0f), avail.y - footer - 8.0f);
    ImGui::Dummy(ImVec2(0.0f, 4.0f));
    // Smart Levers: the profile in use, running or paused, the layer.
    const profile::Profile* p = mCtx.profiles.Active_cai();
    std::string state = "no profile in use";
    bool ok = false;
    if (p) {
        state = fmt::format("{}{}", p->name, mCtx.settings.paused ? " - paused" : !mCtx.profiles.Confirmed_cai() ? " - waits for Update" : "");
        if (p->layers > 1)
            state += fmt::format(" - layer {}/{}", mCtx.throttles.Layer_cai(), p->layers);
        ok = !mCtx.settings.paused && mCtx.profiles.Confirmed_cai();
    }
    if (ui_tile_cai("##tileLevers", ICON_FA_SLIDERS_H, "Smart Levers", "Hardware levers to throttles, props and mixtures", state, ok,
                    tileW, tileH))
        mCtx.show(Page::Profiles);
    ImGui::SameLine(0.0f, gap);
    // Button Shifter: the button profile in use and its set.
    const shifter::ButtonProfile* b = mCtx.buttons.Active_cai();
    std::string bstate = "no button profile in use";
    if (b) {
        const int set = mCtx.buttonRunner.Set_cai();
        bstate = fmt::format("{} - set {}/{}", b->name, set, b->sets.size());
        if (set >= 1 && set <= static_cast<int>(b->sets.size()) && !b->sets[static_cast<std::size_t>(set - 1)].name.empty())
            bstate += " " + b->sets[static_cast<std::size_t>(set - 1)].name;
    }
    if (ui_tile_cai("##tileShifter", ICON_FA_TH_LARGE, "Button Shifter", "One button, many jobs: sets of commands", bstate,
                    b != nullptr, tileW, tileH))
        mCtx.show(Page::ButtonProfiles);
    // Donate and About, centred under the tiles.
    ImGui::Dummy(ImVec2(0.0f, 4.0f));
    const char* about = ICON_FA_INFO_CIRCLE " About";
    const float aboutW = ImGui::CalcTextSize(about).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    const float donateW = ui::Px_cai(110.0f);
    ImGui::SetCursorPosX(std::max(0.0f, (ImGui::GetContentRegionAvail().x - donateW - aboutW - gap) * 0.5f));
    ui::ui_donate_button_cai("home", ImVec2(donateW, 0.0f), true);
    ImGui::SameLine(0.0f, gap);
    if (ui::ui_button_cai(about) && mOpenAbout)
        mOpenAbout();
}

} // namespace sl::pages
