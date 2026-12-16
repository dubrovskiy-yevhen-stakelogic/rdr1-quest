// Host regression: run with a temporary directory for vr.cfg as argv[1]. Build without NDEBUG, with native/src, native/src/vr and the
// tools/gamecode.py output folder on the include path, plus a stub sys/system_properties.h. MSVC also needs stubs of clock_gettime and __builtin_return_address.
// HAMMER REALISTIC: a cocked single-action revolver stays cocked when the same gun moves to the other hand (holsters OpTransfer); a new
// hold (redraw, put-away + draw) starts with the hammer down. holsters::hammerThumbRest follows the mode and the held revolver.
#include "vr/VrControls.h"
#include "vr/VrHammer.h"
#include <cassert>
#include <filesystem>
#include <iostream>
namespace V=rdrvr::vr;
namespace H=V::holsters;
namespace K=V::hammer;
namespace R=rdrvr::runtime;
int main(int argc,char** argv) {
    assert(argc==2);
    assert(V::vrSettings.configurePath((std::filesystem::absolute(argv[1])/"vr.cfg").string()));
    assert(V::vrSettings.loadOnce());
    assert(V::vrSettings.applyWeaponPreset(V::PresetRealistic));
    K::startup();assert(K::started.load());
    H::handName.store("base_pistol_REVOLVER_Cattleman");
    R::ControllerSample in{};in.sequence=1;in.epoch=in.continuity=in.referenceSpace=1;in.active=in.focused=true;
    std::uint64_t now=1'000'000'000ull;
    auto frame=[&](int hold){
        now+=28'000'000;in.publishedNs=now;++in.sequence;
        H::HammerFrame f{};f.now=now;f.in=&in;f.hold=hold;K::brain.frameBegin(f);};
    auto step=[&](int hold,float stickY){
        in.sticks[3]=stickY;H::HammerIn hi{};hi.now=now;hi.hold=hold;H::HammerOut out{};K::brain.step(in,hi,out);in.sticks[3]=0.f;};
    auto cock=[&](int hold){frame(hold);step(hold,-1.f);assert(K::saStateWord.load()==K::SaCocked);frame(hold);step(hold,0.f);};
    auto draw=[&](int hand){H::holdHand=hand;++H::holdGeneration;};
    auto transfer=[&](int hand){H::holdHand=hand;++H::holdGeneration;H::transferGeneration=H::holdGeneration.load();};
    draw(1);frame(1);
    assert(K::heldAction.load()==K::ActionSingle&&K::mode()==K::ModeSingle);
    assert(H::hammerThumbRest.load());
    assert(K::saStateWord.load()==K::SaDown);
    // the right stick cocks; the transfer to the left hand keeps it cocked (both directions)
    cock(1);
    const auto kept0=K::ctr.saTransferKept.load();
    transfer(0);frame(0);step(0,0.f);assert(K::saStateWord.load()==K::SaCocked);
    transfer(1);frame(1);step(1,0.f);assert(K::saStateWord.load()==K::SaCocked);
    assert(K::ctr.saTransferKept.load()==kept0+2);
    // a down hammer moved to the other hand stays down
    draw(1);frame(1);assert(K::saStateWord.load()==K::SaDown);
    transfer(0);frame(0);assert(K::saStateWord.load()==K::SaDown);
    // a redraw into the same hand lowers the hammer
    cock(0);draw(0);frame(0);assert(K::saStateWord.load()==K::SaDown);
    // put away + draw into the other hand lowers it, even when the draw's generation is stale-marked as a transfer
    cock(0);draw(-1);frame(-1);draw(1);H::transferGeneration=H::holdGeneration.load();frame(1);assert(K::saStateWord.load()==K::SaDown);
    // two hold changes between frames (the last one a transfer) are a new hold
    cock(1);draw(-1);transfer(0);frame(0);assert(K::saStateWord.load()==K::SaDown);
    // the thumb rest: revolvers under HAMMER only
    H::handName.store("WEAPON_REVOLVER_DOUBLEACTION");frame(0);assert(K::mode()==K::ModeFan&&H::hammerThumbRest.load());
    H::handName.store("base_pistol_SEMIAUTO");frame(0);assert(!H::hammerThumbRest.load());
    H::handName.store("base_pistol_REVOLVER_Cattleman");frame(0);assert(H::hammerThumbRest.load());
    draw(-1);frame(-1);assert(!H::hammerThumbRest.load());
    draw(0);frame(0);assert(H::hammerThumbRest.load());
    assert(V::vrSettings.applyWeaponPreset(V::PresetCasual));frame(0);assert(K::mode()==K::ModeOff&&!H::hammerThumbRest.load());
    std::cout<<"Hammer transfer and thumb rest tests passed\n";
}
