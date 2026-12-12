// smart_levers - the shift layer: which set of mappings the levers drive now

#include "shared/levers/Shift.h"

namespace sl::levers {

// To layer 1, nothing held.
void Shift::Reset_cai()
{
    mLayer = 1;
    mHeld = 0;
    mBefore = 1;
}

// The next layer, round.
void Shift::Next_cai(int layers)
{
    mHeld = 0;
    mLayer = layers > 1 ? mLayer % layers + 1 : 1;
}

// The previous layer, round.
void Shift::Previous_cai(int layers)
{
    mHeld = 0;
    mLayer = layers > 1 ? (mLayer + layers - 2) % layers + 1 : 1;
}

// Straight to `layer`.
void Shift::Set_cai(int layer, int layers)
{
    if (layer < 1 || layer > layers)
        return;
    mHeld = 0;
    mLayer = layer;
}

// Hold: `layer` while the button is down.
void Shift::HoldBegin_cai(int layer, int layers)
{
    if (layer < 1 || layer > layers)
        return;
    if (mHeld == 0)
        mBefore = mLayer;                               // a second Hold keeps the first one's way back
    mHeld = layer;
    mLayer = layer;
}

// The Hold of `layer` ends: back to the layer before it, unless something else moved the layer since.
void Shift::HoldEnd_cai(int layer)
{
    if (mHeld != layer)
        return;
    mHeld = 0;
    if (mLayer == layer)
        mLayer = mBefore;
}

// Keeps the layer inside `layers`.
void Shift::Clamp_cai(int layers)
{
    if (mLayer > layers || mLayer < 1)
        Reset_cai();
    if (mBefore > layers)
        mBefore = 1;
}

} // namespace sl::levers
