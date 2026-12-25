// smart_levers - what a writer shows on Check live (throttle, prop, mixture)

#pragma once

#include <array>

#include "core/SharedInfo.h"

namespace sl::engine {

struct WriterStatus {
    bool                                 taking = false;         // writing now
    bool                                 overrideWasOn = false;  // throttles: the override was already on (another plugin?)
    bool                                 available = true;       // the datarefs exist
    int                                  engines = 0;
    std::array<float, info::kMaxEngines> written{};              // what we wrote this frame
    std::array<bool, info::kMaxEngines>  mapped{};
    std::array<int, info::kMaxEngines>   drivers{};              // mappings on the engine (more than 1: a conflict)
    std::array<int, info::kMaxEngines>   heldPerSecond{};        // frames something else moved it, last second
    std::array<bool, info::kMaxEngines>  pending{};              // after a shift: waits for the lever to meet `target`
    std::array<float, info::kMaxEngines> target{};               // the cockpit lever's value to meet
    std::array<bool, info::kMaxEngines>  frozen{};               // driven in another layer: kept where it was left
    int                                  layer = 1;              // the layer written now
    // Prop only: how this aircraft's prop lever works (0 = not a prop writer / not known yet).
    int                                  propMode = 0;           // 1 constant speed (RPM), 2 manual pitch (degrees), 3 fixed pitch
    float                                propLo = 0.0f;          // the lever's range: RPM (rad/s) or degrees
    float                                propHi = 0.0f;
};

} // namespace sl::engine
