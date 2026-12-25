// smart_levers - the step strip at the top of the main window: 1 Profile > 2 Levers > ...
//
// Each step is a button: done = a green tick badge, not done = its number; the page shown has a
// blue outline, the next thing to do an orange one (shapes and outlines, not colour alone).
// A step that is not available yet is dimmed and not clickable.

#pragma once

namespace sl::ui {

struct Step {
    const char* label;
    bool        done = false;
    bool        enabled = true;
    const char* whyOff = nullptr;   // a tooltip on the dimmed step: why it is not available
};

// Draws `count` steps on one line; returns the index clicked, -1 = none.
int ui_step_strip_cai(const Step* steps, int count, int current);

} // namespace sl::ui
