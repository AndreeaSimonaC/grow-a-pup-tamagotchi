#pragma once
#include "PuppyMotion.h"
#include <array>
#include <string_view>

namespace walk
{
enum class Place { Park, Beach, Forest };
struct Trip
{
    std::string_view title, message;
    int happiness, energy, health, hygiene;
};
inline constexpr Trip trips[]={
    {"PARK","Lovely walk!",10,-6,1,0},
    {"BEACH","Beach day!",13,-10,0,-3},
    {"FOREST","Forest explorer!",12,-9,1,0}
};
inline constexpr int minimumEnergy=11;
inline constexpr unsigned lengthMs=10400, sleepyMs=2100, reactionMs=840;

enum class Gesture { Sniff, Look, Hop, Paw };
constexpr std::string_view prompts[]={"OK Sniff","OK Look","OK Hop","OK Paw"};

constexpr int stride=24, halfStride=12, stanceEnd=15;
constexpr int rearHip=20, startX=-18;

// Integrate a short speed ramp at each end with a constant middle speed.
// Camera, paw contacts and pose selection all sample the same ground path.
inline int travel(int t,int begin,int end,int distance)
{
    if (t<=begin) return 0;
    if (t>=end) return distance;
    int duration=end-begin, ramp=std::min(240,duration/4);
    int u=t-begin;
    bool braking=u>duration/2;
    if (braking) u=duration-u;
    float area=u<ramp?float(u*u)/(2*ramp):u-ramp*0.5f;
    int dx=int(std::lround(distance*area/(duration-ramp)));
    return braking?distance-dx:dx;
}
inline int route(Place place,int t)
{
    int d=travel(t,0,3000,96);
    switch(place)
    {
    case Place::Park: return d+travel(t,4130,6130,72);
    case Place::Beach: return d+travel(t,3560,4280,-24)+travel(t,4670,5850,48);
    case Place::Forest: return d+travel(t,4280,5010,24)+travel(t,7490,9490,72);
    }
    return d;
}

struct Print
{
    int x=0, direction=0;
    bool far=false;
};

struct Outing
{
    Place place=Place::Park;
    int target=0, offsetMs=0;
    std::array<Print,12> tracks{};
    int next=0;
    bool replaceGuidedHop=false;
    unsigned reaction=0;
    const Trip& trip() const { return trips[int(place)]; }
    void select(int direction) { place=Place((int(place)+3+direction)%3); }
    void begin() { target=offsetMs=next=0; reaction=0; tracks={}; replaceGuidedHop=false; }
    void steer(int direction) { target=std::clamp(target+direction*halfStride,-halfStride,halfStride); }
    Gesture gesture=Gesture::Sniff;
    Gesture context(unsigned t) const
    {
        if (place==Place::Beach) return Gesture::Hop;
        if (place==Place::Forest && t>5600 && t<7300) return Gesture::Paw;
        if (place==Place::Park && t>2300 && t<6100) return Gesture::Look;
        return Gesture::Sniff;
    }
    void react(unsigned t)
    {
        if (reaction) return;
        // One jump if the player already hopped at the same moment.
        if (place==Place::Beach && !replaceGuidedHop)
        {
            if (t>=7210 && t<7210+pup::settled) return;
            if (t<7210 && t+pup::settled>7210) replaceGuidedHop=true;
        }
        gesture=context(t);
        reaction=reactionMs;
    }
    int offset() const { return offsetMs/30; }
    int jump(int t) const
    {
        if (place!=Place::Beach) return 0;
        int guided=replaceGuidedHop?0:pup::spring(t-7210,9);
        if (!reaction || gesture!=Gesture::Hop) return guided;
        return guided?guided:pup::spring(int(reactionMs-reaction),7);
    }

    void contact(int distance,int direction)
    {
        // Hind tracks remain after the front paws have passed. Sample
        // the first planted pixel in either playback direction.
        int phase=(distance+stride)%stride;
        if (phase%halfStride!=(direction>0?0:stanceEnd-halfStride)) return;
        bool far=direction>0 ? phase>=halfStride : phase<halfStride;
        int x=startX+distance+rearHip+(direction>0?8:-7);
        for (auto& old:tracks)
            if (old.direction && old.far==far && std::abs(old.x-x)<7) old={};
        tracks[next]={x,direction,far};
        next=(next+1)%int(tracks.size());
    }

    void tick(unsigned dt,unsigned elapsed)
    {
        // Substeps keep contact history independent of the display frame rate.
        dt=std::min(dt,lengthMs-std::min(elapsed,lengthMs));
        while (dt)
        {
            int from=route(place,elapsed)+offset();
            int step=int(std::min(dt,12u));
            reaction-=std::min(unsigned(step),reaction);
            offsetMs+=std::clamp(30*target-offsetMs,-step,step);
            elapsed+=step;
            dt-=step;
            if (place!=Place::Beach || jump(elapsed)>0) continue;
            int to=route(place,elapsed)+offset();
            int dir=to>from?1:-1;
            while (from!=to) contact(from+=dir,dir);
        }
    }
};
}
