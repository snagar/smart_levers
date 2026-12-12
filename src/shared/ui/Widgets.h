// smart_levers - reusable ImGui widgets and popups (taken from vrconfig_helper)
//
// Functions that draw UI start with "ui_", popups with "ui_popup_". They work on
// the current ImGui context, so any ImgWindow can use them.

#pragma once

#include <string>
#include <vector>

#include "imgui.h"

#include "shared/ui/Theme.h"

namespace sl::ui {

// Disabled "(?)" marker; hovering it shows `desc`, wrapped inside the window.
// `textSize` 0 = the help size (14 px, +2 per size step). A size given is also raised per step.
void ui_help_marker_cai(const char* desc, float textSize = 0.0f);
// `px` pixels at the 13 px base font, scaled to the font in use (the window's size step).
float Px_cai(float px);
// A small square button that is just its icon, a row high: a background
// on hover / press, or always when `lit`; grey and not clickable when not `enabled`.
bool ui_icon_button_cai(const char* id, const char* icon, const ImVec4& color = theme::kButton, bool lit = false,
                        bool enabled = true);
// An on / off icon button with a tick / cross badge. True when switched (`on` is flipped).
bool ui_icon_toggle_cai(const char* id, const char* icon, bool& on);
// "— Title (?) ———": a SeparatorText with a help marker after the title.
void ui_separator_help_cai(const char* title, const char* help);

// Button with its own background colour (hover / pressed shades derived from it), white
// caption. Disabled = grey, not clickable. Returns true when pressed.
bool ui_color_button_cai(const char* label, const ImVec2& size, const ImVec4& color, bool enabled = true);

// The standard blue button, which can be disabled.
bool ui_button_cai(const char* label, const ImVec2& size = ImVec2(0, 0), bool enabled = true);
// The Donate button: a Ko-fi / PayPal choice that opens the page in the browser;
// copies the link when it cannot.
// `small`: one text line high (the Connect page). `id` keeps two buttons on one page apart.
void ui_donate_button_cai(const char* id, const ImVec2& size = ImVec2(0, 0), bool small = false);

// Full-width coloured strip with wrapped text (status line). `height` 0 = fit the text.
void ui_status_strip_cai(const std::string& text, const ImVec4& bg, const ImVec4& textColor, float width = 0.0f,
                         float height = 0.0f);

// Text centred in the remaining width.
void ui_centered_text_cai(const char* text);

// Text wrapped at the window edge, optionally coloured.
void ui_wrapped_text_cai(const std::string& text, const ImVec4* color = nullptr);

// Pulsing for what needs an answer now: a soft fade, about once a second - not a
// hard blink. Off ([alerts] pulse=0): steady colours.
void ui_set_pulse_cai(bool on);
// 0..1, the same phase everywhere (0 while off).
float ui_pulse_cai();
// `color` brightened by the pulse (`strength`: how much at the top).
ImVec4 ui_pulse_color_cai(const ImVec4& color, float strength = 0.45f);

// One line of text no wider than `maxWidth`, shortened in the middle when needed.
void ui_text_ellipsis_cai(const std::string& text, float maxWidth, const ImVec4* color = nullptr);
// A step's top line: the profile's name in bold, then `text` (cut with "..." to the width left).
void ui_profile_line_cai(const std::string& profile, const std::string& text);
// A timed tooltip on the last item that stays long enough to read: about 10 s, more for longer text.
void ui_tip_cai(const std::string& text);

// `text` shortened in the middle ("Cessna_172SP_G1...n_v2.acf") to fit `maxWidth`.
std::string EllipsisMiddle_cai(const std::string& text, float maxWidth);

// A numbered step: round badge (blue = now, green check = done, grey = not yet),
// the title, an optional help marker and a separator.
void ui_step_title_cai(int number, const char* title, bool done, bool current, const char* help = nullptr);

// Width that makes `count` items fill the rest of the line.
float ui_fill_width_cai(int count, float reserve = 0.0f);

// A small rounded label with a coloured background (category / grade chip).
void ui_chip_cai(const char* text, const ImVec4& bg);

// Width of ui_chip_cai(text).
float ChipWidth_cai(const char* text);

// Three-state checkbox: all ticked, none, or some (drawn with a dash, orange).
// `locked` draws it grey and not clickable. Returns true when clicked.
enum class TriState { None, Some, All };
bool ui_tristate_box_cai(const char* id, TriState state, bool locked);

// An on / off switch: a pill with the knob left (off, grey, cross) or right (on, green, tick); the
// state shows by shape and position, not colour alone. Pointed at: an outline. True when switched.
bool ui_switch_cai(const char* id, bool& on, bool enabled = true);
// A square engine badge with its number: on = filled green, off = an outline. Clickable when `enabled`;
// pointed at: an outline only. True when clicked.
bool ui_engine_badge_cai(const char* id, int number, bool on, bool enabled = true);
// A round state mark a text line high: a green tick (ok) or a grey cross (not), drawn as shapes.
void ui_state_mark_cai(bool ok);
// A horizontal bar `value` (0..1) full, `width` wide (0 = the rest of the line), with an optional mark.
// With `percent`, the value is written in the middle of the bar ("61 %").
void ui_bar_cai(float value, float width = 0.0f, const ImVec4& color = theme::kButton, float mark = -1.0f, bool percent = false);
// A square button with `icon` drawn in its exact centre; `side` 0 = the frame height. True when clicked.
bool ui_square_icon_button_cai(const char* id, const char* icon, float side = 0.0f, bool enabled = true,
                               const ImVec4& color = theme::kButton);

// Positions and sizes the next popup inside the current window (call before BeginPopupModal).
void ui_popup_center_next_cai();

// A message with a single Close button. Open it with ImGui::OpenPopup(id), call every frame.
void ui_popup_message_cai(const char* id, const std::string& message, const char* closeLabel = "Close");

} // namespace sl::ui
