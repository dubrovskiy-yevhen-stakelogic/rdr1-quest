// Host regression. Compile as C++20 with native/src on the include path.
#include "engine/SmoothTurnClock.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main(){
    using namespace rdrvr::engine;
    constexpr SnapTurnIdentity player{1,2,3,4,5};
    constexpr std::int64_t pair=27'777'778;
    SmoothTurnClock clock;
    // A steady stick and alternating early/late input callbacks at 36 fps.
    // Raw time would cross the five-degree SpaceWarp cut every other frame.
    double angle=0;
    for(int i=0;i<360;++i){
        const auto elapsed=pair+(i%2 ? -6'000'000 : 6'000'000);
        const double delta=150.*clock.step(player,elapsed,pair);
        assert(clock.paced() && std::abs(delta-150./36)<.06);
        angle+=delta;
    }
    // The alternating samples end 3 ms before their mean phase. Bound
    // the residual by that half-swing, then check that it settles.
    assert(std::abs(angle-1500.)<150.*.003);
    for(int i=0;i<72;++i)angle+=150.*clock.step(player,pair,pair);
    assert(std::abs(angle-1800.)<.01);

    // Long-term rate follows real elapsed time even with a small clock offset.
    clock.reset();
    double seconds=0;
    for(int i=0;i<360;++i)seconds+=clock.step(player,pair+50'000,pair);
    assert(std::abs(seconds-10.018)<.001);

    // No retained phase after release, an actor change or an unpaced interval.
    auto other=player;
    ++other.actorGuid;
    const auto nominal=float(pair*1e-9);
    assert(clock.step(other,pair,pair)==nominal);
    clock.step(other,pair+4'000'000,pair);
    clock.reset();
    assert(!clock.paced() && clock.step(other,pair,pair)==nominal);
    assert(clock.step(other,21'000'000,0)==.021f && !clock.paced());
    assert(clock.step({},31'000'000,pair)==.031f && !clock.paced());
    assert(clock.step(player,0,pair)==0 && !clock.paced());
    assert(clock.step(player,120'000'000,pair)==.05f && !clock.paced());
    assert(clock.step(player,pair,pair)==nominal);
    std::cout<<"smooth turn OK\n";
}
