#pragma once
#include "SnapTurn.h"
#include <algorithm>

namespace rdrvr::engine {
// Main input thread. At one game frame per AppSW pair, scheduling jitter in
// InputSystem::Update shouldn't modulate the angle between evenly spaced pairs.
// Follow the display clock and correct slow drift without filtering stick input.
class SmoothTurnClock {
    SnapTurnIdentity id_{};
    std::int64_t errorNs_{};
public:
    bool paced() const noexcept { return bool(id_); }
    void reset() noexcept { id_={}; errorNs_=0; }
    float step(const SnapTurnIdentity& id,std::uint64_t elapsedNs,std::int64_t pairNs) noexcept {
        const auto dt=std::int64_t(std::min<std::uint64_t>(elapsedNs,50'000'000));
        if(!id || pairNs<10'000'000 || pairNs>45'000'000 ||
           dt<pairNs/2 || dt>pairNs*3/2) {
            reset();
            return float(double(dt)*1e-9);
        }
        if(id!=id_){reset();id_=id;}
        errorNs_+=dt-pairNs;
        // A sustained cadence mismatch means we no longer produce one pair
        // per display interval. Drop accumulated phase instead of catching up.
        if(std::abs(errorNs_)>pairNs/2){
            reset();
            return float(double(dt)*1e-9);
        }
        const auto correction=errorNs_/16;
        errorNs_-=correction;
        return float(double(pairNs+correction)*1e-9);
    }
};
}
