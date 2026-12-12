// smart_levers - the shift layer: which set of mappings the levers drive now
//
// A profile has 1..kMaxLayers layers; each mapping works in one of them. The user moves between them with
// commands: Next / Previous (cycling: 2 layers = a toggle, 3 = three presses round), straight to a layer, or a
// layer held only while a button is held (Hold: on release, back to the layer before). Always starts in
// layer 1. Plain C++: the commands and the writers use it.

#pragma once

namespace sl::levers {

class Shift {
public:
    // The layer now (1-based).
    int Layer_cai() const { return mLayer; }
    // To layer 1, nothing held.
    void Reset_cai();
    // The next / the previous layer of `layers`, round.
    void Next_cai(int layers);
    void Previous_cai(int layers);
    // Straight to `layer` (ignored past `layers`). A Hold in progress is forgotten.
    void Set_cai(int layer, int layers);
    // Hold: `layer` while the button is down; HoldEnd_cai goes back to the layer before.
    void HoldBegin_cai(int layer, int layers);
    void HoldEnd_cai(int layer);
    // Keeps the layer inside `layers` (a profile with fewer layers: back to 1).
    void Clamp_cai(int layers);

private:
    int mLayer = 1;
    int mHeld = 0;          // the layer a Hold put us in (0: none)
    int mBefore = 1;        // the layer before that Hold
};

} // namespace sl::levers
