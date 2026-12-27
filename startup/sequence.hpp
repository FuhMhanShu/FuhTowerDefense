#pragma once
#include <algorithm>
#include <cmath>

namespace towerdefense::startup {
enum class Stage { Engine, Libraries, Trailer, Finished };
inline constexpr double engineSeconds=6.5, librariesSeconds=8., trailerSeconds=90.;
inline constexpr float logoLeft=410, logoTop=42, logoSize=460;
// Pure state machine: a delayed frame never silently skips another screen.
class Sequence {
public:
    Stage stage() const { return stage_; }
    double elapsed() const { return elapsed_; }
    bool finished() const { return stage_==Stage::Finished; }
    void next() { if (!finished()) stage_=static_cast<Stage>(int(stage_)+1); elapsed_=0; }
    void advance(double dt) {
        if(finished()||!std::isfinite(dt)||dt<=0) return;
        elapsed_+=dt;
        if(elapsed_>=(stage_==Stage::Engine?engineSeconds:stage_==Stage::Libraries?librariesSeconds:trailerSeconds)) next();
    }
private:
    Stage stage_=Stage::Engine; double elapsed_=0;
};
inline float ease(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3-2*t); }
inline float mix(float a,float b,float t) { return a+(b-a)*t; }
struct Sword {float x,y,angle,length;};
struct Pose {Sword left,right;float bodyY,ninjaAlpha,swordAlpha,logoAlpha,textAlpha;};
// End coordinates use the actual supplied 1024px logo's guard and blade tips.
inline Pose pose(double seconds) {
    constexpr float pi=3.14159265358979323846f;
    const float t=float(std::clamp(seconds,0.,engineSeconds));
    const float appear=ease(t/.35f), settle=ease((t-2.85f)/.95f), reveal=ease((t-3.72f)/.75f);
    const float swingTime=std::min(t,2.85f), swing=std::sin(swingTime*5.7f);
    const float y=346+13*std::sin(swingTime*6)-25*(1-appear);
    const float guardY=logoTop+logoSize*850/1024, lx=logoLeft+logoSize*393/1024, rx=logoLeft+logoSize*631/1024;
    const float dx=logoSize*359/1024,dy=logoSize*98/1024, angle=std::atan2(dy,dx), len=std::hypot(dx,dy);
    const float first=-1.45f+1.65f*std::sin(swingTime*5.5f+.5f);
    return {{mix(508+30*swing,lx,settle),mix(y+3-26*swing,guardY,settle),mix(first,angle,settle),mix(170,len,settle)},
            {mix(772-30*swing,rx,settle),mix(y+3+26*swing,guardY,settle),mix(pi-first,pi-angle,settle),mix(170,len,settle)},
            y,appear*(1-ease((t-2.9f)/.65f)),appear*(1-reveal),reveal,ease((t-4.12f)/.48f)};
}
struct Box {float x,y,w,h;};
inline Box fit(float w,float h,float cw,float ch) {
    if(w<=0||h<=0||cw<=0||ch<=0)return {};
    float s=std::min(w/cw,h/ch); return {(w-cw*s)/2,(h-ch*s)/2,cw*s,ch*s};
}
}
