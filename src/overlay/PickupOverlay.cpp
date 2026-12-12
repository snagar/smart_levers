// smart_levers - the pickup helper: a small window that shows where to move the levers after a shift

#include "overlay/PickupOverlay.h"

#include <algorithm>
#include <cmath>

#include "fmt/format.h"
#include "imgui.h"
#include "IconsFontAwesome5.h"
#include "XPLMDisplay.h"
#include "XPLMProcessing.h"

#include "shared/engine/Axes.h"
#include "shared/engine/ThrottleWriter.h"
#include "shared/levers/LeverMath.h"
#include "shared/log/Log.h"
#include "shared/profile/ProfileSet.h"
#include "shared/settings/Settings.h"
#include "shared/ui/Fonts.h"
#include "shared/ui/Theme.h"

namespace sl {

namespace {

constexpr double kMaxShow = 4.0;      // seconds at most while levers wait
constexpr double kFlash = 2.0;        // seconds of "Layer N" when nothing waits
constexpr int    kWidth = 300;        // boxels
constexpr int    kHeaderH = 30;
constexpr int    kRowH = 40;

// The window's height for `rows` rows.
int HeightFor_cai(int rows)
{
    return kHeaderH + std::max(0, rows) * kRowH + 8;
}

} // namespace

PickupOverlay::PickupOverlay(profile::ProfileSet& profiles, engine::ThrottleWriter& throttles, engine::Axes& axes,
                             settings::Settings& settings)
    : ImgWindow(WindowGeometry::Centered(kWidth, HeightFor_cai(1), xplm_WindowDecorationNone), xplm_WindowDecorationNone,
                xplm_WindowLayerFloatingWindows),
      mProfiles(profiles), mThrottles(throttles), mAxes(axes), mSettings(settings)
{
    // The ImgWindow constructor leaves this window's ImGui context current: its own style, half transparent.
    ImGui::GetIO().IniFilename = nullptr;
    ui::theme::ApplyBaseStyle_cai();
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w = 0.78f;
    ImGui::GetStyle().WindowRounding = 6.0f;
    SetWindowTitle("Smart Levers pickup");            // ImGui needs a window name (an empty one asserts in Begin)
    SetWindowDragArea();                              // drag it anywhere
    SetVisible(false);
}

// No scroll bar, no title.
ImGuiWindowFlags_ PickupOverlay::beforeBegin()
{
    return static_cast<ImGuiWindowFlags_>(ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
}

// The rows waiting for pickup now.
std::vector<PickupOverlay::Row> PickupOverlay::Rows_cai() const
{
    std::vector<Row> rows;
    const profile::Profile* p = mProfiles.Active_cai();
    if (!p)
        return rows;
    const int layer = mThrottles.Layer_cai();
    const std::vector<float>& axes = mAxes.Values_cai();
    for (profile::Kind kind : {profile::Kind::Throttle, profile::Kind::Prop, profile::Kind::Mixture}) {
        const engine::WriterStatus& st = mThrottles.StatusOf_cai(kind);
        for (int e = 0; e < st.engines; ++e) {
            if (!st.pending[static_cast<std::size_t>(e)])
                continue;
            for (const profile::Lever& lever : p->levers) {
                if (lever.axis < 0 || lever.axis >= static_cast<int>(axes.size()))
                    continue;
                for (const profile::Mapping& m : lever.mappings)
                    if (m.enabled && m.layer == layer && m.kind == kind
                        && std::find(m.engines.begin(), m.engines.end(), e + 1) != m.engines.end()) {
                        rows.push_back(Row{fmt::format("{} > {} {}", lever.name,
                                                       kind == profile::Kind::Prop ? "Prop" : kind == profile::Kind::Mixture ? "Mixture" : "Throttle",
                                                       e + 1),
                                           levers::LeverPosition_cai(lever, axes[static_cast<std::size_t>(lever.axis)]),
                                           st.target[static_cast<std::size_t>(e)]});
                    }
            }
        }
    }
    return rows;
}

// Every frame.
void PickupOverlay::Update_cai(bool inVr)
{
    const profile::Profile* p = mProfiles.Active_cai();
    const int layer = mThrottles.Layer_cai();
    const double now = XPLMGetElapsedTime();
    mRows = Rows_cai();
    if (layer != mLayer) {                                  // a shift
        if (mLayer != 0) {
            mSince = now;
            mFlash = mRows.empty();
        }
        mLayer = layer;
    }
    const bool layered = p && p->layers > 1;
    bool show = false;
    if (layered && !mRows.empty() && p->pickupHelper && now - mSince < kMaxShow)
        show = true;                                        // levers wait: show where to move them
    else if (layered && mFlash && p->layerFlash && now - mSince < kFlash)
        show = true;                                        // nothing waits: "Layer N" for a moment
    if (!mRows.empty())
        mFlash = false;
    Show_cai(show, inVr, static_cast<int>(mRows.size()));
}

// Shows or hides.
void PickupOverlay::Show_cai(bool show, bool inVr, int rows)
{
    ImGuiContext* previous = ImGui::GetCurrentContext();   // SetVisible may switch the ImGui context
    if (show && (!mShown || rows != mShownRows)) {
        const int h = HeightFor_cai(rows);
        if (inVr) {
            SetWindowPositioningMode(xplm_WindowVR);
            SetWindowGeometryVR(kWidth, h);
        } else {
            SetWindowPositioningMode(xplm_WindowPositionFree);
            int left = 0, top = 0;
            if (mShown) {                                   // more or fewer rows: keep the top left corner
                int r = 0, b = 0;
                GetCurrentWindowGeometry(left, top, r, b);
            } else if (mSettings.overlaySaved) {
                left = mSettings.overlayLeft;
                top = mSettings.overlayTop;
            } else {                                        // top centre of the main screen
                int l = 0, t = 0, r = 0, b = 0;
                XPLMGetScreenBoundsGlobal(&l, &t, &r, &b);
                left = (l + r - kWidth) / 2;
                top = t - 60;
            }
            SetWindowGeometry(left, top, left + kWidth, top - h);
        }
        if (!mShown)
            SetVisible(true);
        mShown = true;
        mShownRows = rows;
    } else if (!show && mShown) {
        if (!inVr)
            RememberPlace_cai();
        SetVisible(false);
        mShown = false;
        mShownRows = -1;
    }
    if (previous)
        ImGui::SetCurrentContext(previous);
}

// Remembers where it was dragged.
void PickupOverlay::RememberPlace_cai()
{
    int l = 0, t = 0, r = 0, b = 0;
    GetCurrentWindowGeometry(l, t, r, b);
    if (mSettings.overlaySaved && mSettings.overlayLeft == l && mSettings.overlayTop == t)
        return;
    mSettings.overlaySaved = true;
    mSettings.overlayLeft = l;
    mSettings.overlayTop = t;
    std::string error;
    if (!mSettings.Save_cai(error))
        LOG_WARN("pickup helper: its place was not saved: {}", error);
}

// Draws it.
void PickupOverlay::buildInterface()
{
    fonts::PushRole_cai(fonts::Role::Regular);
    const profile::Profile* p = mProfiles.Active_cai();
    fonts::PushRole_cai(fonts::Role::Title);
    ImGui::TextUnformatted(fmt::format(ICON_FA_LAYER_GROUP " Layer {} of {}", mThrottles.Layer_cai(), p ? p->layers : 1).c_str());
    fonts::PopRole_cai();
    if (!mRows.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("move to pick up");
    }
    ImDrawList* draw = ImGui::GetWindowDrawList();
    for (const Row& row : mRows) {
        // "Lever A > Prop 1", then the bar: the cockpit lever (triangle), yours (line), the way to move (arrow).
        const bool up = row.target > row.lever;
        ImGui::TextUnformatted(row.label.c_str());
        ImGui::SameLine();
        ImGui::TextColored(ui::theme::kChangedText, "%s %.0f %%", up ? ICON_FA_ARROW_RIGHT : ICON_FA_ARROW_LEFT, row.target * 100.0f);
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x, h = 8.0f;
        ImGui::Dummy(ImVec2(w, h + 8.0f));
        const ImVec2 a(at.x, at.y + 4.0f), b(at.x + w, at.y + 4.0f + h);
        draw->AddRectFilled(a, b, ImGui::GetColorU32(ui::theme::kInputBg), 3.0f);
        const float tx = a.x + w * std::clamp(row.target, 0.0f, 1.0f), lx = a.x + w * std::clamp(row.lever, 0.0f, 1.0f);
        draw->AddRectFilled(ImVec2(std::min(tx, lx), a.y), ImVec2(std::max(tx, lx), b.y),
                            ImGui::GetColorU32(ImVec4(ui::theme::kChanged.x, ui::theme::kChanged.y, ui::theme::kChanged.z, 0.45f)));
        draw->AddTriangleFilled(ImVec2(tx, b.y + 1.0f), ImVec2(tx - 5.0f, b.y + 8.0f), ImVec2(tx + 5.0f, b.y + 8.0f),
                                ImGui::GetColorU32(ui::theme::kChanged));
        draw->AddLine(ImVec2(lx, a.y - 3.0f), ImVec2(lx, b.y + 3.0f), ImGui::GetColorU32(ui::theme::kText), 2.5f);
    }
    fonts::PopRole_cai();
}

} // namespace sl
