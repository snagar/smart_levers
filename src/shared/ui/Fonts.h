// smart_levers - fonts shared by all windows (taken from vrconfig_helper)
//
//   fonts::regular     DejaVu Sans from X-Plane (fallback: ImGui default font),
//                      with the Font Awesome icons merged in: ICON_FA_* work in any label
//   fonts::bold        Roboto Bold from X-Plane, icons merged (fallback: regular)
//   fonts::fontawsome  Font Awesome 5 Solid icons on their own
//
// One shared atlas; each font file is loaded once. ImGui 1.92 draws any size from it, so the
// size is picked while drawing, by role (PushRole_cai / PopRole_cai):
//   Role::Regular  13 px  everything by default
//   Role::Tree     14 px  the names in the left lists (profiles, levers)
//   Role::Title    15 px  bold: panel titles, the picked item's name
//   Role::Small    12 px  compact buttons (the engine split presets)
//   Role::Bold     13 px  bold at the base size (the profile name on the steps' top line)
// Each size step adds kStepPx to every size (Larger: 13 -> 15).

#pragma once

#include "imgui.h"
#include "IconsFontAwesome5.h"

namespace sl::fonts {

inline constexpr float kFontSize  = 13.0f;   // the base size (Role::Regular)
inline constexpr float kTreeSize  = 14.0f;
inline constexpr float kTitleSize = 15.0f;
inline constexpr float kSmallSize = 12.0f;
inline constexpr float kStepPx    = 2.0f;    // added per size step
inline constexpr float kHelpSize  = 14.0f;   // the text of the (?) help popups

extern ImFont* regular;
extern ImFont* bold;
extern ImFont* fontawsome;

// What a piece of text is: picks the font and the size.
enum class Role { Regular, Tree, Title, Small, Bold };

// The size step: 0 default, 1 larger (every size +2 px), 2 largest (+4 px).
void SetSizeStep_cai(int step);
int SizeStep_cai();
// The text size of `role` at the current size step.
float Size_cai(Role role);
// What the size step adds to every text size (px).
float StepAdd_cai();
// The help popups' text size at the current step.
float HelpSize_cai();

// Pushes the font and size of `role` (pair with PopRole_cai).
void PushRole_cai(Role role);
// Pops what PushRole_cai pushed.
void PopRole_cai();

// Creates the shared ImgWindow font atlas and loads the fonts. Call from
// XPluginEnable, before any window is created.
void Initialize_cai();
// Releases the atlas. Call from XPluginDisable, after all windows are gone.
void Shutdown_cai();

} // namespace sl::fonts
