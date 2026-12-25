// smart_levers - fonts shared by all windows

#include "core/ui/Fonts.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>

#include "XPLMUtilities.h"

#include "ImgWindow.h"
#include "ImgFontAtlas.h"
#include "core/SharedInfo.h"
#include "core/log/Log.h"

// Compressed Font Awesome 5 Solid TTF (fa_solid_900_compressed_data / _size).
#include "fa-solid-900.inc"

namespace sl::fonts {

ImFont* regular    = nullptr;
ImFont* bold       = nullptr;
ImFont* fontawsome = nullptr;

namespace {

// Glyph range for the icons listed in IconsFontAwesome5.h (must outlive the atlas).
const ImWchar kFontAwesomeRanges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };

// Full path of a font in X-Plane's Resources/fonts folder.
std::string XPlaneFontPath_cai(const char* fileName)
{
    char sysPath[1024] = {};
    XPLMGetSystemPath(sysPath);                       // native path, ends with a separator
    return std::string(sysPath) + "Resources/fonts/" + fileName;
}

} // namespace

// Merges the Font Awesome icons into the font added last.
static void MergeIcons_cai()
{
    ImFontConfig merge;
    merge.MergeMode            = true;
    merge.PixelSnapH           = true;
    merge.GlyphMinAdvanceX     = kFontSize;
    merge.FontDataOwnedByAtlas = false;
    if (!ImgWindow::sFontAtlas->AddFontFromMemoryCompressedTTF(
            fa_solid_900_compressed_data, static_cast<int>(fa_solid_900_compressed_size),
            kFontSize, &merge, kFontAwesomeRanges))
        LOG_WARN("could not merge the icons into a font");
}

namespace {
int gSizeStep = 0;   // 0 default, 1 larger, 2 largest
} // namespace

// Sets the size step.
void SetSizeStep_cai(int step)
{
    gSizeStep = std::clamp(step, 0, sl::info::kMaxSizeSteps - 1);
}

// The size step.
int SizeStep_cai()
{
    return gSizeStep;
}

// The text size of `role`.
float Size_cai(Role role)
{
    const float add = StepAdd_cai();
    switch (role) {
        case Role::Regular: return kFontSize + add;
        case Role::Tree:    return kTreeSize + add;
        case Role::Title:   return kTitleSize + add;
        case Role::Small:   return kSmallSize + add;
        case Role::Bold:    return kFontSize + add;
    }
    return kFontSize + add;
}

// What the size step adds to every text size (px).
float StepAdd_cai()
{
    return kStepPx * static_cast<float>(gSizeStep);
}

// The help popups' text size.
float HelpSize_cai()
{
    return kHelpSize + StepAdd_cai();
}

// Pushes the font and size of `role`.
void PushRole_cai(Role role)
{
    ImGui::PushFont((role == Role::Title || role == Role::Bold) && bold ? bold : regular, Size_cai(role));
}

// Pops what PushRole_cai pushed.
void PopRole_cai()
{
    ImGui::PopFont();
}

// Creates the shared font atlas: DejaVu Sans with the icons merged, Roboto Bold with the icons
// merged, and the icons alone.
void Initialize_cai()
{
    ImgWindow::sFontAtlas = std::make_shared<ImgFontAtlas>();

    const std::string dejaVu = XPlaneFontPath_cai("DejaVuSans.ttf");
    std::error_code ec;
    if (std::filesystem::exists(dejaVu, ec))
        regular = ImgWindow::sFontAtlas->AddFontFromFileTTF(dejaVu.c_str(), kFontSize);
    if (!regular) {
        LOG_WARN("{} not found, using the ImGui default font", dejaVu);
        regular = ImgWindow::sFontAtlas->AddFontDefault();
    }
    MergeIcons_cai();
    // Bold: Roboto Bold from X-Plane, the icons merged in too; without it, titles use the regular font.
    const std::string roboto = XPlaneFontPath_cai("Roboto-Bold.ttf");
    if (std::filesystem::exists(roboto, ec))
        bold = ImgWindow::sFontAtlas->AddFontFromFileTTF(roboto.c_str(), kTitleSize);
    if (bold)
        MergeIcons_cai();
    else
        LOG_WARN("{} not found, titles use the regular font", roboto);
    ImFontConfig cfg;
    cfg.PixelSnapH           = true;
    cfg.GlyphMinAdvanceX     = kFontSize;
    cfg.FontDataOwnedByAtlas = false;
    std::snprintf(cfg.Name, sizeof(cfg.Name), "fontawsome");
    fontawsome = ImgWindow::sFontAtlas->AddFontFromMemoryCompressedTTF(
        fa_solid_900_compressed_data, static_cast<int>(fa_solid_900_compressed_size),
        kFontSize, &cfg, kFontAwesomeRanges);
    if (!fontawsome)
        LOG_ERROR("failed to load the Font Awesome icon font");
    LOG_INFO("fonts loaded: regular={}, bold={}, fontawsome={}", regular ? "ok" : "missing", bold ? "ok" : "missing",
             fontawsome ? "ok" : "missing");
}

// Releases the atlas (after all windows are gone).
void Shutdown_cai()
{
#if defined(IMGUI_VERSION_NUM) && (IMGUI_VERSION_NUM >= 19200)
    if (ImGui::GetCurrentContext() != nullptr)
        ImGui::GetIO().Fonts = nullptr;
#endif
    regular    = nullptr;
    bold       = nullptr;
    fontawsome = nullptr;
    ImgWindow::sFontAtlas.reset();
    ImgWindow::Shutdown();                            // flush deferred texture deletions
}

} // namespace sl::fonts
